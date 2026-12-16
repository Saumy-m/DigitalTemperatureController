/*
 * Time-proportioning heater output: duty % of a HEATER_WINDOW_MS window
 * (e.g. 30 % = 300 ms on, 700 ms off), suitable for a solid-state relay.
 */
#include "app.h"
#include "app_config.h"
#include "gpio.h"

/* Single byte: atomic on Cortex-M, so no mutex is needed. */
static volatile uint8_t s_duty_pct;

void heater_init(void)
{
    gpio_enable_clock(LED_PORT);
    gpio_write(LED_PORT, PIN_HEATER, 0);
    gpio_config(LED_PORT, PIN_HEATER, GPIO_MODE_OUTPUT, GPIO_PUSH_PULL, GPIO_NO_PULL, 0);
}

void heater_set_duty(uint8_t percent)
{
    s_duty_pct = percent > 100 ? 100 : percent;
}

uint8_t heater_get_duty(void)
{
    return s_duty_pct;
}

void heater_emergency_off(void)
{
    s_duty_pct = 0;
    gpio_write(LED_PORT, PIN_HEATER, 0);
}

void heater_task(void *arg)
{
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        const uint32_t duty   = s_duty_pct;
        const uint32_t on_ms  = duty * HEATER_WINDOW_MS / 100U;
        const uint32_t off_ms = HEATER_WINDOW_MS - on_ms;

        if (on_ms > 0) {
            gpio_write(LED_PORT, PIN_HEATER, 1);
            xTaskDelayUntil(&last_wake, pdMS_TO_TICKS(on_ms));
        }
        if (off_ms > 0) {
            gpio_write(LED_PORT, PIN_HEATER, 0);
            xTaskDelayUntil(&last_wake, pdMS_TO_TICKS(off_ms));
        }
    }
}
