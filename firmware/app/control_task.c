/* Safety checks, PID control and status LEDs, run once per sensor sample. */
#include <math.h>

#include "app.h"
#include "app_config.h"
#include "gpio.h"
#include "pid.h"

#include "semphr.h"

static SemaphoreHandle_t s_settings_mutex;
static ctrl_settings_t   s_settings;

static volatile ctrl_state_t s_state = CTRL_OFF;
static const char           *s_fault_reason = "";
static volatile bool         s_clear_fault_request;
static uint32_t              s_sensor_errors;

void control_init(void)
{
    s_settings_mutex = xSemaphoreCreateMutex();
    configASSERT(s_settings_mutex);

    s_settings.setpoint_c = DEFAULT_SETPOINT_C;
    s_settings.kp = PID_DEFAULT_KP;
    s_settings.ki = PID_DEFAULT_KI;
    s_settings.kd = PID_DEFAULT_KD;
    s_settings.enabled = true;

    gpio_enable_clock(LED_PORT);
    gpio_config(LED_PORT, PIN_LED_AT_SP, GPIO_MODE_OUTPUT, GPIO_PUSH_PULL, GPIO_NO_PULL, 0);
    gpio_config(LED_PORT, PIN_LED_ALARM, GPIO_MODE_OUTPUT, GPIO_PUSH_PULL, GPIO_NO_PULL, 0);
}

void settings_get(ctrl_settings_t *out)
{
    xSemaphoreTake(s_settings_mutex, portMAX_DELAY);
    *out = s_settings;
    xSemaphoreGive(s_settings_mutex);
}

void settings_set(const ctrl_settings_t *in)
{
    xSemaphoreTake(s_settings_mutex, portMAX_DELAY);
    s_settings = *in;
    xSemaphoreGive(s_settings_mutex);
}

void control_request_fault_clear(void)  { s_clear_fault_request = true; }
ctrl_state_t control_state(void)        { return s_state; }
const char *control_fault_reason(void)  { return s_fault_reason; }
uint32_t control_sensor_errors(void)    { return s_sensor_errors; }

const char *ctrl_state_str(ctrl_state_t s)
{
    switch (s) {
    case CTRL_OFF:         return "OFF";
    case CTRL_HEATING:     return "HEATING";
    case CTRL_AT_SETPOINT: return "AT_SETPOINT";
    case CTRL_FAULT:       return "FAULT";
    default:               return "?";
    }
}

static void enter_fault(const char *reason)
{
    heater_emergency_off();
    s_fault_reason = reason;
    s_state = CTRL_FAULT;
}

void control_task(void *arg)
{
    pid_ctrl_t pid;
    ctrl_settings_t cfg;
    settings_get(&cfg);
    pid_init(&pid, cfg.kp, cfg.ki, cfg.kd, 0.0f, 100.0f);

    int consecutive_bad = 0;
    uint32_t last_ts = 0;
    s_state = cfg.enabled ? CTRL_HEATING : CTRL_OFF;

    for (;;) {
        sensor_sample_t s;

        /* No data for 1 s: the sensor task is stuck, so stop heating. */
        if (xQueueReceive(g_sample_queue, &s, pdMS_TO_TICKS(1000)) != pdTRUE) {
            enter_fault("no sensor data");
            continue;
        }

        /* Button: acknowledge a fault, otherwise toggle the heater on/off. */
        uint32_t events = 0;
        xTaskNotifyWait(0, UINT32_MAX, &events, 0);
        settings_get(&cfg);
        if (events & NOTIFY_BUTTON) {
            if (s_state == CTRL_FAULT) {
                s_clear_fault_request = true;
            } else {
                cfg.enabled = !cfg.enabled;
                settings_set(&cfg);
            }
        }

        pid.kp = cfg.kp;
        pid.ki = cfg.ki;
        pid.kd = cfg.kd;

        const float temp_c = (float)s.tc_c100 / 100.0f;
        const float dt_s = last_ts ? (float)(s.timestamp_ms - last_ts) / 1000.0f
                                   : (float)SENSOR_PERIOD_MS / 1000.0f;
        last_ts = s.timestamp_ms;

        /* Safety */
        if (s.tc_status != MAX31855_OK) {
            s_sensor_errors++;
            if (++consecutive_bad >= SENSOR_FAIL_LIMIT && s_state != CTRL_FAULT) {
                enter_fault(max31855_status_str(s.tc_status));
            }
        } else {
            consecutive_bad = 0;
            if (temp_c > OVERTEMP_LIMIT_C && s_state != CTRL_FAULT) {
                enter_fault("over-temperature");
            }
        }

        /* A cleared fault returns to OFF; the user re-enables the heater. */
        if (s_state == CTRL_FAULT && s_clear_fault_request) {
            s_clear_fault_request = false;
            if (consecutive_bad == 0 && temp_c <= OVERTEMP_LIMIT_C) {
                s_fault_reason = "";
                s_state = CTRL_OFF;
                cfg.enabled = false;
                settings_set(&cfg);
            }
        }

        /* Control */
        uint8_t duty = 0;
        if (s_state != CTRL_FAULT) {
            if (!cfg.enabled) {
                s_state = CTRL_OFF;
                pid_reset(&pid);
            } else if (consecutive_bad == 0) {
                duty = (uint8_t)(pid_update(&pid, cfg.setpoint_c, temp_c, dt_s) + 0.5f);

                /* Hysteresis: enter inside +/-band, leave outside +/-2*band. */
                const float abs_err = fabsf(cfg.setpoint_c - temp_c);
                if (s_state == CTRL_AT_SETPOINT) {
                    s_state = (abs_err > 2.0f * AT_SETPOINT_BAND_C) ? CTRL_HEATING : CTRL_AT_SETPOINT;
                } else {
                    s_state = (abs_err < AT_SETPOINT_BAND_C) ? CTRL_AT_SETPOINT : CTRL_HEATING;
                }
            }
            heater_set_duty(duty);
        }

        gpio_write(LED_PORT, PIN_LED_ALARM, s_state == CTRL_FAULT);
        gpio_write(LED_PORT, PIN_LED_AT_SP, s_state == CTRL_AT_SETPOINT);

        telemetry_t t = {
            .sample        = s,
            .setpoint_c100 = (int32_t)(cfg.setpoint_c * 100.0f),
            .duty_pct      = heater_get_duty(),
            .state         = s_state,
        };
        xQueueSend(g_telemetry_queue, &t, 0);   /* drop rather than block */
    }
}
