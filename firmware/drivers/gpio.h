/* GPIO driver (RM0090 chapter 8). */
#ifndef GPIO_H
#define GPIO_H

#include <stdbool.h>
#include <stdint.h>
#include "stm32f407_regs.h"

typedef enum {
    GPIO_MODE_INPUT  = 0,
    GPIO_MODE_OUTPUT = 1,
    GPIO_MODE_AF     = 2,
    GPIO_MODE_ANALOG = 3,
} gpio_mode_t;

typedef enum {
    GPIO_PUSH_PULL  = 0,
    GPIO_OPEN_DRAIN = 1,
} gpio_otype_t;

typedef enum {
    GPIO_NO_PULL   = 0,
    GPIO_PULL_UP   = 1,
    GPIO_PULL_DOWN = 2,
} gpio_pull_t;

void gpio_enable_clock(GPIO_TypeDef *port);

/* `af` is used only when mode == GPIO_MODE_AF. */
void gpio_config(GPIO_TypeDef *port, uint8_t pin, gpio_mode_t mode,
                 gpio_otype_t otype, gpio_pull_t pull, uint8_t af);

/* BSRR writes are atomic, so they are safe from any task or ISR. */
static inline void gpio_write(GPIO_TypeDef *port, uint8_t pin, bool high)
{
    port->BSRR = high ? (1UL << pin) : (1UL << (pin + 16U));
}

static inline bool gpio_read(GPIO_TypeDef *port, uint8_t pin)
{
    return (port->IDR >> pin) & 1UL;
}

static inline bool gpio_read_output(GPIO_TypeDef *port, uint8_t pin)
{
    return (port->ODR >> pin) & 1UL;
}

#endif /* GPIO_H */
