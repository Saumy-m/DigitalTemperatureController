#include "pid.h"

static float clampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

void pid_init(pid_ctrl_t *pid, float kp, float ki, float kd, float out_min, float out_max)
{
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;
    pid->out_min = out_min;
    pid->out_max = out_max;
    pid_reset(pid);
}

void pid_reset(pid_ctrl_t *pid)
{
    pid->integral = 0.0f;
    pid->prev_measurement = 0.0f;
    pid->has_prev = false;
}

float pid_update(pid_ctrl_t *pid, float setpoint, float measurement, float dt_s)
{
    const float error = setpoint - measurement;

    float derivative = 0.0f;
    if (pid->has_prev && dt_s > 0.0f) {
        derivative = (measurement - pid->prev_measurement) / dt_s;
    }
    pid->prev_measurement = measurement;
    pid->has_prev = true;

    const float p = pid->kp * error;
    const float d = -pid->kd * derivative;

    /* Keep the new integral only if it doesn't push further into saturation. */
    const float candidate = pid->integral + error * dt_s;
    const float unclamped = p + pid->ki * candidate + d;
    const bool pushing_high = unclamped > pid->out_max && error > 0.0f;
    const bool pushing_low  = unclamped < pid->out_min && error < 0.0f;
    if (!pushing_high && !pushing_low) {
        pid->integral = candidate;
    }

    return clampf(p + pid->ki * pid->integral + d, pid->out_min, pid->out_max);
}
