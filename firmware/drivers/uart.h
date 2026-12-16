/*
 * Interrupt-driven USART2 driver: PA2 = TX, PA3 = RX (AF7), 8N1.
 * TX: stream buffer drained by the TXE interrupt. RX: queue filled by RXNE.
 */
#ifndef UART_H
#define UART_H

#include <stdbool.h>
#include <stddef.h>
#include "FreeRTOS.h"

/* Call before vTaskStartScheduler(). */
void uart_init(uint32_t baud);

/* Thread-safe; blocks while the TX buffer is full. */
void uart_write(const char *data, size_t len);

bool uart_read_char(char *out, TickType_t timeout);

/* Busy-wait output for fatal-error paths where the scheduler may be dead. */
void uart_write_polled(const char *s);

uint32_t uart_rx_overruns(void);

#endif /* UART_H */
