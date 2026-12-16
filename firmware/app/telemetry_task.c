/*
 * Prints controller records, e.g.
 *   [   12.000] T=58.75C sp=60.00C duty=42% state=HEATING amb=22.0C p=101324Pa
 */
#include "app.h"
#include "app_config.h"
#include "log.h"
#include "mini_printf.h"

static volatile bool s_stream = true;
static telemetry_t   s_last;
static bool          s_have_last;

void telemetry_set_stream(bool on)   { s_stream = on; }
bool telemetry_stream_enabled(void)  { return s_stream; }

bool telemetry_last(telemetry_t *out)
{
    taskENTER_CRITICAL();
    bool ok = s_have_last;
    if (ok) {
        *out = s_last;
    }
    taskEXIT_CRITICAL();
    return ok;
}

void telemetry_print_status(const telemetry_t *t)
{
    char ts[16], tc[16], sp[16], amb[16];
    const sensor_sample_t *s = &t->sample;

    fmt_fixed(ts, sizeof ts, (int32_t)s->timestamp_ms, 3);
    fmt_fixed(sp, sizeof sp, t->setpoint_c100, 2);
    if (s->tc_status == MAX31855_OK) {
        fmt_fixed(tc, sizeof tc, s->tc_c100, 2);
    } else {
        mini_snprintf(tc, sizeof tc, "ERR");
    }

    if (s->ambient_valid) {
        fmt_fixed(amb, sizeof amb, s->ambient_c10, 1);
        log_printf("[%10s] T=%sC sp=%sC duty=%u%% state=%s amb=%sC p=%ldPa\r\n",
                   ts, tc, sp, t->duty_pct, ctrl_state_str(t->state),
                   amb, (long)s->pressure_pa);
    } else {
        log_printf("[%10s] T=%sC sp=%sC duty=%u%% state=%s amb=n/a\r\n",
                   ts, tc, sp, t->duty_pct, ctrl_state_str(t->state));
    }
}

void telemetry_task(void *arg)
{
    uint32_t count = 0;
    ctrl_state_t prev_state = CTRL_OFF;

    for (;;) {
        telemetry_t t;
        xQueueReceive(g_telemetry_queue, &t, portMAX_DELAY);

        taskENTER_CRITICAL();
        s_last = t;
        s_have_last = true;
        taskEXIT_CRITICAL();

        /* State changes are reported immediately. */
        if (t.state != prev_state) {
            log_printf("# state %s -> %s%s%s\r\n", ctrl_state_str(prev_state),
                       ctrl_state_str(t.state),
                       t.state == CTRL_FAULT ? ": " : "",
                       t.state == CTRL_FAULT ? control_fault_reason() : "");
            prev_state = t.state;
        }

        if (s_stream && (count++ % TELEMETRY_DECIMATION) == 0) {
            telemetry_print_status(&t);
        }
    }
}
