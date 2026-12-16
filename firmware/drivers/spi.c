/* SPI2 driver (RM0090 sections 28.3 and 28.5). */
#include "spi.h"
#include "gpio.h"

#include "FreeRTOS.h"
#include "semphr.h"

static SemaphoreHandle_t s_bus_mutex;

void spi_init(void)
{
    gpio_enable_clock(GPIOB);
    RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;
    (void)RCC->APB1ENR;

    gpio_config(GPIOB, 13, GPIO_MODE_AF, GPIO_PUSH_PULL, GPIO_NO_PULL, 5);  /* SCK  */
    gpio_config(GPIOB, 14, GPIO_MODE_AF, GPIO_PUSH_PULL, GPIO_PULL_UP, 5);  /* MISO */
    gpio_config(GPIOB, 15, GPIO_MODE_AF, GPIO_PUSH_PULL, GPIO_NO_PULL, 5);  /* MOSI */

    /* Master, fPCLK/4, mode 0. SSM + SSI: software NSS held high. */
    SPI2->CR1 = SPI_CR1_MSTR | (1UL << SPI_CR1_BR_POS) | SPI_CR1_SSM | SPI_CR1_SSI;
    SPI2->CR2 = 0;
    SPI2->CR1 |= SPI_CR1_SPE;

    s_bus_mutex = xSemaphoreCreateMutex();
    configASSERT(s_bus_mutex);
}

void spi_device_init(const spi_device_t *dev)
{
    gpio_enable_clock(dev->cs_port);
    gpio_write(dev->cs_port, dev->cs_pin, 1);        /* deselected before output */
    gpio_config(dev->cs_port, dev->cs_pin, GPIO_MODE_OUTPUT, GPIO_PUSH_PULL, GPIO_NO_PULL, 0);
}

static uint8_t transfer_byte(uint8_t out)
{
    while ((SPI2->SR & SPI_SR_TXE) == 0) { }
    SPI2->DR = out;
    while ((SPI2->SR & SPI_SR_RXNE) == 0) { }
    return (uint8_t)SPI2->DR;
}

void spi_transfer(const spi_device_t *dev, const uint8_t *tx, uint8_t *rx, size_t len)
{
    xSemaphoreTake(s_bus_mutex, portMAX_DELAY);

    gpio_write(dev->cs_port, dev->cs_pin, 0);
    for (size_t i = 0; i < len; i++) {
        uint8_t in = transfer_byte(tx ? tx[i] : 0x00);
        if (rx) {
            rx[i] = in;
        }
    }
    while (SPI2->SR & SPI_SR_BSY) { }
    gpio_write(dev->cs_port, dev->cs_pin, 1);

    xSemaphoreGive(s_bus_mutex);
}
