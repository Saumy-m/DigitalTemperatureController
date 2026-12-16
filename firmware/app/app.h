/*
 * Shared types and inter-task interfaces.
 *
 *   sensor --sample_queue--> control --telemetry_queue--> telemetry --> UART
 *                               |  ^
 *                   heater duty v  | settings (mutex)
 *                            heater    cli <-- UART RX
 */
#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include "max31855.h"

typedef struct {
    uint32_t          timestamp_ms;
    max31855_status_t tc_status;
    int32_t           tc_c100;          /* heater, 0.01 degC         */
    int32_t           cj_c100;          /* MAX31855 die, 0.01 degC   */
    bool              ambient_valid;
    int32_t           ambient_c10;      /* BMP180, 0.1 degC          */
    int32_t           pressure_pa;
} sensor_sample_t;

typedef enum {
    CTRL_OFF = 0,
    CTRL_HEATING,
    CTRL_AT_SETPOINT,
    CTRL_FAULT,                         /* latched until cleared     */
} ctrl_state_t;

typedef struct {
    sensor_sample_t sample;
    int32_t         setpoint_c100;
    uint8_t         duty_pct;
    ctrl_state_t    state;
} telemetry_t;

typedef struct {
    float setpoint_c;
    float kp, ki, kd;
    bool  enabled;
} ctrl_settings_t;

extern QueueHandle_t g_sample_queue;
extern QueueHandle_t g_telemetry_queue;

/* Task entry points */
void sensor_task(void *arg);
void control_task(void *arg);
void heater_task(void *arg);
void telemetry_task(void *arg);
void cli_task(void *arg);

/* control_task.c */
void         control_init(void);
void         settings_get(ctrl_settings_t *out);
void         settings_set(const ctrl_settings_t *in);
void         control_request_fault_clear(void);
ctrl_state_t control_state(void);
const char  *control_fault_reason(void);
const char  *ctrl_state_str(ctrl_state_t s);
uint32_t     control_sensor_errors(void);

/* sensor_task.c */
uint32_t sensor_dropped_samples(void);

/* heater_task.c */
void    heater_init(void);
void    heater_set_duty(uint8_t percent);
uint8_t heater_get_duty(void);
void    heater_emergency_off(void);

/* telemetry_task.c */
void telemetry_set_stream(bool on);
bool telemetry_stream_enabled(void);
void telemetry_print_status(const telemetry_t *t);
bool telemetry_last(telemetry_t *out);

#endif /* APP_H */
