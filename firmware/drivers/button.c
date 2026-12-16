/* EXTI0 button driver (RM0090 sections 9 and 12). */
#include <stdbool.h>
#include "button.h"
#include "gpio.h"
#include "stm32f407_regs.h"
#include "app_config.h"

#define DEBOUNCE_MS 200U

static TaskHandle_t s_task;
static uint32_t     s_bits;

void button_init(TaskHandle_t task_to_notify, uint32_t notify_bits)
{
    s_task = task_to_notify;
    s_bits = notify_bits;

    /* External pull-down on the Discovery board: a press is a rising edge. */
    gpio_enable_clock(GPIOA);
    gpio_config(GPIOA, 0, GPIO_MODE_INPUT, GPIO_PUSH_PULL, GPIO_NO_PULL, 0);

    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    (void)RCC->APB2ENR;
    SYSCFG->EXTICR[0] &= ~0xFUL;                     /* EXTI0 <- port A */

    EXTI->RTSR |= 1UL;
    EXTI->FTSR &= ~1UL;
    EXTI->PR    = 1UL;
    EXTI->IMR  |= 1UL;

    nvic_set_priority(EXTI0_IRQn, IRQ_PRIO_BUTTON);
    nvic_enable_irq(EXTI0_IRQn);
}

void EXTI0_IRQHandler(void)
{
    static TickType_t last_press;
    static bool       pressed_before;
    BaseType_t woken = pdFALSE;

    EXTI->PR = 1UL;

    TickType_t now = xTaskGetTickCountFromISR();
    bool debounced = !pressed_before || (now - last_press) >= pdMS_TO_TICKS(DEBOUNCE_MS);
    if (debounced && s_task != NULL) {
        last_press = now;
        pressed_before = true;
        xTaskNotifyFromISR(s_task, s_bits, eSetBits, &woken);
    }
    portYIELD_FROM_ISR(woken);
}
