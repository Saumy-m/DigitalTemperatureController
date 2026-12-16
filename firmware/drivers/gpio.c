#include "gpio.h"

void gpio_enable_clock(GPIO_TypeDef *port)
{
    /* Ports are 0x400 apart; their AHB1ENR enable bits follow the same order. */
    uint32_t index = ((uint32_t)port - GPIOA_BASE) / 0x400UL;
    RCC->AHB1ENR |= (1UL << index);
    (void)RCC->AHB1ENR;   /* read back: delay after enabling the clock */
}

void gpio_config(GPIO_TypeDef *port, uint8_t pin, gpio_mode_t mode,
                 gpio_otype_t otype, gpio_pull_t pull, uint8_t af)
{
    const uint32_t shift2 = pin * 2U;

    /* Set the alternate function before switching the pin to AF mode. */
    if (mode == GPIO_MODE_AF) {
        const uint32_t reg    = pin / 8U;
        const uint32_t shift4 = (pin % 8U) * 4U;
        port->AFR[reg] = (port->AFR[reg] & ~(0xFUL << shift4))
                       | ((uint32_t)(af & 0xFU) << shift4);
    }

    port->OTYPER  = (port->OTYPER & ~(1UL << pin)) | ((uint32_t)otype << pin);
    port->OSPEEDR = (port->OSPEEDR & ~(3UL << shift2)) | (2UL << shift2);
    port->PUPDR   = (port->PUPDR & ~(3UL << shift2)) | ((uint32_t)pull << shift2);
    port->MODER   = (port->MODER & ~(3UL << shift2)) | ((uint32_t)mode << shift2);
}
