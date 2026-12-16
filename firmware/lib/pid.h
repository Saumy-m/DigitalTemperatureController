/*
 * PID controller with derivative on measurement (no setpoint kick)
 * and conditional-integration anti-windup.
 */
#ifndef PID_H
#define PID_H

#include <stdbool.h>

typedef struct {
    float kp, ki, kd;
    float out_min, out_max;
    float integral;
    float prev_measurement;
    bool  has_prev;
} pid_ctrl_t;

void  pid_init(pid_ctrl_t *pid, float kp, float ki, float kd, float out_min, float out_max);
void  pid_reset(pid_ctrl_t *pid);
float pid_update(pid_ctrl_t *pid, float setpoint, float measurement, float dt_s);

#endif /* PID_H */
