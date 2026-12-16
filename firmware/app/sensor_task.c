/* Samples the MAX31855 (SPI) and BMP180 (I2C) every SENSOR_PERIOD_MS. */
#include "app.h"
#include "app_config.h"
#include "bmp180.h"
#include "log.h"
#include "max31855.h"

static uint32_t s_dropped;

uint32_t sensor_dropped_samples(void)
{
    return s_dropped;
}

void sensor_task(void *arg)
{
    bool bmp_ready  = false;
    bool bmp_warned = false;

    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        sensor_sample_t s = { 0 };
        s.timestamp_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);

        max31855_reading_t tc;
        s.tc_status = max31855_read(&tc);
        if (s.tc_status == MAX31855_OK) {
            s.tc_c100 = tc.thermocouple_c100;
        }
        s.cj_c100 = tc.internal_c100;

        /* The ambient sensor is optional: (re)initialise it lazily, warn once. */
        if (!bmp_ready) {
            i2c_status_t st = bmp180_init();
            bmp_ready = (st == I2C_OK);
            if (!bmp_ready && !bmp_warned) {
                log_printf("# bmp180 not responding (%s), will keep retrying\r\n",
                           i2c_status_str(st));
                bmp_warned = true;
            } else if (bmp_ready) {
                bmp_warned = false;
            }
        }
        if (bmp_ready) {
            bmp180_reading_t amb;
            if (bmp180_read(&amb) == I2C_OK) {
                s.ambient_valid = true;
                s.ambient_c10   = amb.temperature_c10;
                s.pressure_pa   = amb.pressure_pa;
            } else {
                bmp_ready = false;
            }
        }

        /* Never block: a full queue means the control task is stuck. */
        if (xQueueSend(g_sample_queue, &s, 0) != pdTRUE) {
            s_dropped++;
        }

        xTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SENSOR_PERIOD_MS));
    }
}
