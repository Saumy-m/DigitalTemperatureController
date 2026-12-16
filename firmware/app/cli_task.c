/* UART command line. Type "help" for the command list. */
#include <stdbool.h>
#include <string.h>

#include "app.h"
#include "app_config.h"
#include "i2c.h"
#include "log.h"
#include "mini_printf.h"
#include "uart.h"

#define CLI_LINE_MAX 64
#define CLI_MAX_ARGS 4

/* Parses "60", "-3.5", "0.25" without pulling in strtof(). */
static bool parse_float(const char *s, float *out)
{
    bool neg = false, any = false;
    float v = 0.0f, scale = 1.0f;

    if (*s == '-' || *s == '+') {
        neg = (*s == '-');
        s++;
    }
    for (; *s >= '0' && *s <= '9'; s++) {
        v = v * 10.0f + (float)(*s - '0');
        any = true;
    }
    if (*s == '.') {
        for (s++; *s >= '0' && *s <= '9'; s++) {
            scale /= 10.0f;
            v += (float)(*s - '0') * scale;
            any = true;
        }
    }
    if (!any || *s != '\0') {
        return false;
    }
    *out = neg ? -v : v;
    return true;
}

static const char *ffmt(char *buf, size_t n, float v, unsigned decimals)
{
    int32_t scale = 1;
    for (unsigned i = 0; i < decimals; i++) scale *= 10;
    float scaled = v * (float)scale;
    return fmt_fixed(buf, n, (int32_t)(scaled + (scaled >= 0.0f ? 0.5f : -0.5f)), decimals);
}

static int split_args(char *line, char *argv[], int max)
{
    int argc = 0;
    char *p = line;
    while (*p && argc < max) {
        while (*p == ' ') *p++ = '\0';
        if (!*p) break;
        argv[argc++] = p;
        while (*p && *p != ' ') p++;
    }
    return argc;
}

static void cmd_help(void)
{
    static const char text[] =
        "commands:\r\n"
        "  status             one-line controller status\r\n"
        "  set <degC>         change setpoint (0..110)\r\n"
        "  pid <kp> <ki> <kd> change PID gains\r\n"
        "  on | off           enable / disable the heater\r\n"
        "  clear              acknowledge a latched fault\r\n"
        "  stream on|off      1 Hz telemetry lines\r\n"
        "  tasks              FreeRTOS task list + free stack\r\n"
        "  stats              error counters + heap usage\r\n";
    uart_write(text, sizeof text - 1);
}

static void cmd_status(void)
{
    telemetry_t t;
    if (telemetry_last(&t)) {
        telemetry_print_status(&t);
    } else {
        log_printf("no data yet\r\n");
    }
    ctrl_settings_t cfg;
    settings_get(&cfg);
    char kp[12], ki[12], kd[12];
    log_printf("  enabled=%s kp=%s ki=%s kd=%s%s%s\r\n", cfg.enabled ? "yes" : "no",
               ffmt(kp, sizeof kp, cfg.kp, 2), ffmt(ki, sizeof ki, cfg.ki, 3),
               ffmt(kd, sizeof kd, cfg.kd, 2),
               control_state() == CTRL_FAULT ? " fault=" : "",
               control_state() == CTRL_FAULT ? control_fault_reason() : "");
}

static void cmd_set(int argc, char *argv[])
{
    float sp;
    if (argc != 2 || !parse_float(argv[1], &sp) || sp < SETPOINT_MIN_C || sp > SETPOINT_MAX_C) {
        log_printf("usage: set <degC>   (0..110)\r\n");
        return;
    }
    ctrl_settings_t cfg;
    settings_get(&cfg);
    cfg.setpoint_c = sp;
    settings_set(&cfg);
    char b[12];
    log_printf("setpoint = %s C\r\n", ffmt(b, sizeof b, sp, 2));
}

static void cmd_pid(int argc, char *argv[])
{
    float kp, ki, kd;
    if (argc != 4 || !parse_float(argv[1], &kp) || !parse_float(argv[2], &ki) ||
        !parse_float(argv[3], &kd) || kp < 0 || ki < 0 || kd < 0) {
        log_printf("usage: pid <kp> <ki> <kd>   (all >= 0)\r\n");
        return;
    }
    ctrl_settings_t cfg;
    settings_get(&cfg);
    cfg.kp = kp;
    cfg.ki = ki;
    cfg.kd = kd;
    settings_set(&cfg);
    log_printf("pid gains updated\r\n");
}

static void cmd_enable(bool on)
{
    ctrl_settings_t cfg;
    settings_get(&cfg);
    cfg.enabled = on;
    settings_set(&cfg);
    log_printf("controller %s\r\n", on ? "enabled" : "disabled");
}

static void cmd_tasks(void)
{
    TaskStatus_t list[10];
    UBaseType_t n = uxTaskGetSystemState(list, 10, NULL);
    static const char state_ch[] = { 'X', 'R', 'B', 'S', 'D', 'I' };   /* eTaskState order */

    log_printf("%-10s %5s %4s %10s\r\n", "name", "state", "prio", "free stack");
    for (UBaseType_t i = 0; i < n; i++) {
        eTaskState st = list[i].eCurrentState;
        log_printf("%-10s %5c %4u %5u words\r\n", list[i].pcTaskName,
                   (unsigned)st < sizeof state_ch ? state_ch[st] : '?',
                   (unsigned)list[i].uxCurrentPriority,
                   (unsigned)list[i].usStackHighWaterMark);
    }
    log_printf("(X=running R=ready B=blocked S=suspended)\r\n");
}

static void cmd_stats(void)
{
    log_printf("uptime        %lu ms\r\n", (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS));
    log_printf("heap free     %u bytes (min ever %u)\r\n",
               (unsigned)xPortGetFreeHeapSize(), (unsigned)xPortGetMinimumEverFreeHeapSize());
    log_printf("i2c errors    %lu\r\n", (unsigned long)i2c_error_count());
    log_printf("tc errors     %lu\r\n", (unsigned long)control_sensor_errors());
    log_printf("dropped       %lu samples\r\n", (unsigned long)sensor_dropped_samples());
    log_printf("uart overruns %lu\r\n", (unsigned long)uart_rx_overruns());
}

static void execute(char *line)
{
    char *argv[CLI_MAX_ARGS];
    int argc = split_args(line, argv, CLI_MAX_ARGS);
    if (argc == 0) {
        return;
    }

    if      (!strcmp(argv[0], "help"))   cmd_help();
    else if (!strcmp(argv[0], "status")) cmd_status();
    else if (!strcmp(argv[0], "set"))    cmd_set(argc, argv);
    else if (!strcmp(argv[0], "pid"))    cmd_pid(argc, argv);
    else if (!strcmp(argv[0], "on"))     cmd_enable(true);
    else if (!strcmp(argv[0], "off"))    cmd_enable(false);
    else if (!strcmp(argv[0], "clear"))  { control_request_fault_clear(); log_printf("fault clear requested\r\n"); }
    else if (!strcmp(argv[0], "tasks"))  cmd_tasks();
    else if (!strcmp(argv[0], "stats"))  cmd_stats();
    else if (!strcmp(argv[0], "stream") && argc == 2) {
        telemetry_set_stream(!strcmp(argv[1], "on"));
        log_printf("stream %s\r\n", telemetry_stream_enabled() ? "on" : "off");
    }
    else log_printf("unknown command '%s' (try help)\r\n", argv[0]);
}

void cli_task(void *arg)
{
    char line[CLI_LINE_MAX];
    size_t len = 0;

    log_printf("\r\n=== STM32 FreeRTOS sensor node (temperature controller) ===\r\n"
               "type 'help' for commands\r\n");

    for (;;) {
        char c;
        uart_read_char(&c, portMAX_DELAY);

        if (c == '\r' || c == '\n') {
            if (len == 0) {
                continue;
            }
            log_printf("\r\n");
            line[len] = '\0';
            execute(line);
            len = 0;
        } else if (c == '\b' || c == 0x7F) {
            if (len > 0) {
                len--;
                log_printf("\b \b");
            }
        } else if (c >= ' ' && len < CLI_LINE_MAX - 1) {
            line[len++] = c;
            uart_write(&c, 1);
        }
    }
}
