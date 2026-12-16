/*
 *  Task       Prio  Trigger                 Job
 *  heater       4   1 s window              on/off heater output
 *  control      3   each sample (queue)     safety, PID, LEDs
 *  sensor       3   250 ms                  MAX31855 (SPI) + BMP180 (I2C)
 *  telemetry    2   each record (queue)     status lines at 1 Hz
 *  cli          1   each UART character     command line
 */
#include "app.h"
#include "app_config.h"
#include "button.h"
#include "gpio.h"
#include "i2c.h"
#include "max31855.h"
#include "spi.h"
#include "uart.h"

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "timers.h"

QueueHandle_t g_sample_queue;
QueueHandle_t g_telemetry_queue;

static void heartbeat_cb(TimerHandle_t t)
{
    /* Toggle through BSRR: an ODR read-modify-write could race with the heater task. */
    gpio_write(LED_PORT, PIN_LED_HEARTBEAT, !gpio_read_output(LED_PORT, PIN_LED_HEARTBEAT));
}

static void create_task(TaskFunction_t fn, const char *name, uint16_t stack,
                        UBaseType_t prio, TaskHandle_t *handle)
{
    BaseType_t ok = xTaskCreate(fn, name, stack, NULL, prio, handle);
    configASSERT(ok == pdPASS);
}

int main(void)
{
    heater_init();      /* heater pin low as early as possible */
    gpio_config(LED_PORT, PIN_LED_HEARTBEAT, GPIO_MODE_OUTPUT, GPIO_PUSH_PULL, GPIO_NO_PULL, 0);
    uart_init(UART_BAUD);
    i2c_init();
    spi_init();
    max31855_init();
    control_init();

    g_sample_queue    = xQueueCreate(4, sizeof(sensor_sample_t));
    g_telemetry_queue = xQueueCreate(4, sizeof(telemetry_t));
    configASSERT(g_sample_queue && g_telemetry_queue);
    vQueueAddToRegistry(g_sample_queue, "samples");
    vQueueAddToRegistry(g_telemetry_queue, "telemetry");

    TaskHandle_t control_handle;
    create_task(heater_task,    "heater",    STACK_HEATER,    PRIO_HEATER,    NULL);
    create_task(control_task,   "control",   STACK_CONTROL,   PRIO_CONTROL,   &control_handle);
    create_task(sensor_task,    "sensor",    STACK_SENSOR,    PRIO_SENSOR,    NULL);
    create_task(telemetry_task, "telemetry", STACK_TELEMETRY, PRIO_TELEMETRY, NULL);
    create_task(cli_task,       "cli",       STACK_CLI,       PRIO_CLI,       NULL);

    button_init(control_handle, NOTIFY_BUTTON);

    TimerHandle_t hb = xTimerCreate("heartbeat", pdMS_TO_TICKS(HEARTBEAT_PERIOD_MS),
                                    pdTRUE, NULL, heartbeat_cb);
    configASSERT(hb);
    xTimerStart(hb, 0);

    vTaskStartScheduler();

    for (;;) { }   /* only reached if the scheduler could not start */
}
