/*
 * I2C1 master driver. Event sequences follow RM0090 section 27.3.3,
 * including the 1-byte and 2-byte read cases, where ACK/NACK must be set
 * before the last byte arrives.
 */
#include "i2c.h"
#include "gpio.h"
#include "stm32f407_regs.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#define I2C_TIMEOUT_MS   10U

static SemaphoreHandle_t s_bus_mutex;
static uint32_t          s_error_count;

static void i2c_hw_setup(void)
{
    I2C1->CR1 = I2C_CR1_SWRST;                       /* clears a stuck peripheral */
    I2C1->CR1 = 0;

    I2C1->CR2   = APB1_CLOCK_HZ / 1000000UL;         /* FREQ = 16 MHz            */
    I2C1->CCR   = APB1_CLOCK_HZ / (2UL * 100000UL);  /* 100 kHz standard mode    */
    I2C1->TRISE = APB1_CLOCK_HZ / 1000000UL + 1UL;   /* 1000 ns max rise time    */
    I2C1->CR1   = I2C_CR1_PE;
}

void i2c_init(void)
{
    gpio_enable_clock(GPIOB);
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
    (void)RCC->APB1ENR;

    gpio_config(GPIOB, 6, GPIO_MODE_AF, GPIO_OPEN_DRAIN, GPIO_PULL_UP, 4);  /* SCL */
    gpio_config(GPIOB, 9, GPIO_MODE_AF, GPIO_OPEN_DRAIN, GPIO_PULL_UP, 4);  /* SDA */

    i2c_hw_setup();

    s_bus_mutex = xSemaphoreCreateMutex();
    configASSERT(s_bus_mutex);
}

/* Wait for an SR1 flag; fail on NACK, bus error or timeout. */
static i2c_status_t wait_sr1(uint32_t flag, TickType_t deadline)
{
    for (;;) {
        uint32_t sr1 = I2C1->SR1;
        if (sr1 & flag) {
            return I2C_OK;
        }
        if (sr1 & I2C_SR1_AF) {
            I2C1->SR1 = ~I2C_SR1_AF;                 /* rc_w0: write 0 to clear */
            return I2C_ERR_NACK;
        }
        if (sr1 & (I2C_SR1_BERR | I2C_SR1_ARLO)) {
            I2C1->SR1 = ~(I2C_SR1_BERR | I2C_SR1_ARLO);
            return I2C_ERR_BUS;
        }
        if ((int32_t)(xTaskGetTickCount() - deadline) >= 0) {
            return I2C_ERR_TIMEOUT;
        }
    }
}

/* ADDR is cleared by reading SR1 then SR2. This also releases clock stretching. */
static inline void clear_addr_flag(void)
{
    (void)I2C1->SR1;
    (void)I2C1->SR2;
}

static i2c_status_t start_and_address(uint8_t addr7, int read, TickType_t deadline)
{
    I2C1->CR1 |= I2C_CR1_START;
    i2c_status_t st = wait_sr1(I2C_SR1_SB, deadline);
    if (st != I2C_OK) {
        return st;
    }
    I2C1->DR = (uint32_t)((addr7 << 1) | (read ? 1U : 0U));
    return wait_sr1(I2C_SR1_ADDR, deadline);
}

static i2c_status_t write_phase(const uint8_t *data, size_t len, TickType_t deadline)
{
    clear_addr_flag();
    for (size_t i = 0; i < len; i++) {
        i2c_status_t st = wait_sr1(I2C_SR1_TXE, deadline);
        if (st != I2C_OK) {
            return st;
        }
        I2C1->DR = data[i];
    }
    return wait_sr1(I2C_SR1_BTF, deadline);          /* last byte sent and ACKed */
}

static i2c_status_t read_phase(uint8_t *buf, size_t len, TickType_t deadline)
{
    i2c_status_t st = I2C_OK;

    if (len == 1) {
        I2C1->CR1 &= ~I2C_CR1_ACK;                   /* NACK the only byte */
        clear_addr_flag();
        I2C1->CR1 |= I2C_CR1_STOP;
        st = wait_sr1(I2C_SR1_RXNE, deadline);
        if (st == I2C_OK) {
            buf[0] = (uint8_t)I2C1->DR;
        }
        return st;
    }

    if (len == 2) {
        /* POS: the ACK bit applies to the next (second) byte. */
        I2C1->CR1 = (I2C1->CR1 & ~I2C_CR1_ACK) | I2C_CR1_POS;
        clear_addr_flag();
        st = wait_sr1(I2C_SR1_BTF, deadline);
        if (st == I2C_OK) {
            I2C1->CR1 |= I2C_CR1_STOP;
            buf[0] = (uint8_t)I2C1->DR;
            buf[1] = (uint8_t)I2C1->DR;
        }
        I2C1->CR1 &= ~I2C_CR1_POS;
        return st;
    }

    /* len >= 3: ACK all bytes except the last. */
    I2C1->CR1 |= I2C_CR1_ACK;
    clear_addr_flag();
    size_t i = 0;
    while (len - i > 3) {
        st = wait_sr1(I2C_SR1_RXNE, deadline);
        if (st != I2C_OK) {
            return st;
        }
        buf[i++] = (uint8_t)I2C1->DR;
    }

    /* Three left: N-2 in DR, N-1 in the shift register. */
    st = wait_sr1(I2C_SR1_BTF, deadline);
    if (st != I2C_OK) {
        return st;
    }
    I2C1->CR1 &= ~I2C_CR1_ACK;                       /* byte N will be NACKed */
    buf[i++] = (uint8_t)I2C1->DR;
    st = wait_sr1(I2C_SR1_BTF, deadline);
    if (st != I2C_OK) {
        return st;
    }
    I2C1->CR1 |= I2C_CR1_STOP;
    buf[i++] = (uint8_t)I2C1->DR;
    st = wait_sr1(I2C_SR1_RXNE, deadline);
    if (st == I2C_OK) {
        buf[i] = (uint8_t)I2C1->DR;
    }
    return st;
}

/* Common exit: release the bus, recover the peripheral if needed, unlock. */
static i2c_status_t finish(i2c_status_t st)
{
    if (st != I2C_OK) {
        s_error_count++;
        I2C1->CR1 |= I2C_CR1_STOP;
        if (st == I2C_ERR_TIMEOUT || st == I2C_ERR_BUS) {
            i2c_hw_setup();
        }
    }
    xSemaphoreGive(s_bus_mutex);
    return st;
}

i2c_status_t i2c_write(uint8_t addr7, const uint8_t *data, size_t len)
{
    xSemaphoreTake(s_bus_mutex, portMAX_DELAY);
    TickType_t deadline = xTaskGetTickCount() + pdMS_TO_TICKS(I2C_TIMEOUT_MS);

    i2c_status_t st = start_and_address(addr7, 0, deadline);
    if (st == I2C_OK) {
        st = write_phase(data, len, deadline);
    }
    if (st == I2C_OK) {
        I2C1->CR1 |= I2C_CR1_STOP;
    }
    return finish(st);
}

i2c_status_t i2c_write_read(uint8_t addr7, const uint8_t *wdata, size_t wlen,
                            uint8_t *rdata, size_t rlen)
{
    xSemaphoreTake(s_bus_mutex, portMAX_DELAY);
    TickType_t deadline = xTaskGetTickCount() + pdMS_TO_TICKS(I2C_TIMEOUT_MS);

    i2c_status_t st = start_and_address(addr7, 0, deadline);
    if (st == I2C_OK) {
        st = write_phase(wdata, wlen, deadline);
    }
    if (st == I2C_OK) {
        st = start_and_address(addr7, 1, deadline);  /* repeated START */
    }
    if (st == I2C_OK) {
        st = read_phase(rdata, rlen, deadline);
    }
    return finish(st);
}

i2c_status_t i2c_reg_write(uint8_t addr7, uint8_t reg, uint8_t value)
{
    uint8_t buf[2] = { reg, value };
    return i2c_write(addr7, buf, sizeof buf);
}

i2c_status_t i2c_reg_read(uint8_t addr7, uint8_t reg, uint8_t *data, size_t len)
{
    return i2c_write_read(addr7, &reg, 1, data, len);
}

const char *i2c_status_str(i2c_status_t s)
{
    switch (s) {
    case I2C_OK:          return "ok";
    case I2C_ERR_TIMEOUT: return "timeout";
    case I2C_ERR_NACK:    return "nack";
    case I2C_ERR_BUS:     return "bus error";
    default:              return "?";
    }
}

uint32_t i2c_error_count(void)
{
    return s_error_count;
}
