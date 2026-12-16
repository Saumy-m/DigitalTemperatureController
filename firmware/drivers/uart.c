/* USART2 driver (RM0090 section 30.6). */
#include "uart.h"
#include "gpio.h"
#include "stm32f407_regs.h"
#include "app_config.h"

#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "stream_buffer.h"
#include "task.h"

#define UART_TX_BUFFER_SIZE  1024U
#define UART_RX_QUEUE_LEN    64U

static StreamBufferHandle_t s_tx_stream;
static QueueHandle_t        s_rx_queue;
static SemaphoreHandle_t    s_tx_mutex;
static volatile uint32_t    s_rx_overruns;

void uart_init(uint32_t baud)
{
    gpio_enable_clock(GPIOA);
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    (void)RCC->APB1ENR;

    gpio_config(GPIOA, 2, GPIO_MODE_AF, GPIO_PUSH_PULL, GPIO_NO_PULL, 7);
    gpio_config(GPIOA, 3, GPIO_MODE_AF, GPIO_PUSH_PULL, GPIO_PULL_UP, 7);

    /* 16x oversampling: BRR = fPCLK / baud (16 MHz / 115200 -> 139). */
    USART2->BRR = (APB1_CLOCK_HZ + baud / 2U) / baud;

    s_tx_stream = xStreamBufferCreate(UART_TX_BUFFER_SIZE, 1);
    s_rx_queue  = xQueueCreate(UART_RX_QUEUE_LEN, sizeof(char));
    s_tx_mutex  = xSemaphoreCreateMutex();
    configASSERT(s_tx_stream && s_rx_queue && s_tx_mutex);

    USART2->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE | USART_CR1_UE;

    nvic_set_priority(USART2_IRQn, IRQ_PRIO_UART);
    nvic_enable_irq(USART2_IRQn);
}

void uart_write(const char *data, size_t len)
{
    xSemaphoreTake(s_tx_mutex, portMAX_DELAY);
    while (len > 0) {
        size_t sent = xStreamBufferSend(s_tx_stream, data, len, portMAX_DELAY);
        data += sent;
        len  -= sent;

        /* DR is already empty, so enabling TXEIE fires the interrupt at once. */
        taskENTER_CRITICAL();
        USART2->CR1 |= USART_CR1_TXEIE;
        taskEXIT_CRITICAL();
    }
    xSemaphoreGive(s_tx_mutex);
}

bool uart_read_char(char *out, TickType_t timeout)
{
    return xQueueReceive(s_rx_queue, out, timeout) == pdTRUE;
}

void uart_write_polled(const char *s)
{
    while (*s) {
        while ((USART2->SR & USART_SR_TXE) == 0) { }
        USART2->DR = (uint8_t)*s++;
    }
    while ((USART2->SR & USART_SR_TC) == 0) { }
}

uint32_t uart_rx_overruns(void)
{
    return s_rx_overruns;
}

void USART2_IRQHandler(void)
{
    BaseType_t higher_prio_woken = pdFALSE;
    uint32_t sr = USART2->SR;

    if (sr & (USART_SR_RXNE | USART_SR_ORE)) {
        /* Reading DR after SR clears RXNE and ORE. */
        char c = (char)(USART2->DR & 0xFFU);
        if (sr & USART_SR_ORE) {
            s_rx_overruns++;
        }
        if (xQueueSendFromISR(s_rx_queue, &c, &higher_prio_woken) != pdTRUE) {
            s_rx_overruns++;
        }
    }

    if ((sr & USART_SR_TXE) && (USART2->CR1 & USART_CR1_TXEIE)) {
        uint8_t byte;
        if (xStreamBufferReceiveFromISR(s_tx_stream, &byte, 1, &higher_prio_woken) == 1) {
            USART2->DR = byte;
        } else {
            USART2->CR1 &= ~USART_CR1_TXEIE;
        }
    }

    portYIELD_FROM_ISR(higher_prio_woken);
}
