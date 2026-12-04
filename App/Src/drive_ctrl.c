#include "drive_ctrl.h"
#include <math.h>
#include "app_config.h"
#include "kinematics.h"

void drive_ctrl_init(drive_ctrl_t *c)
{
    for (int i = 0; i < 4; ++i) {
        c->duty[i] = 0.0f;
    }
}

float drive_ctrl_sanitize(float duty)
{
    if (isnan(duty)) {
        return 0.0f;
    }
    if (duty > MOTOR_MAX_DUTY)  return MOTOR_MAX_DUTY;
    if (duty < -MOTOR_MAX_DUTY) return -MOTOR_MAX_DUTY;
    return duty;
}

float drive_ctrl_slew(float current, float target, float max_step)
{
    const float d = target - current;
    if (d > max_step)  return current + max_step;
    if (d < -max_step) return current - max_step;
    return target;
}

static void stop_all(drive_ctrl_t *c, drive_out_t *out)
{
    drive_ctrl_init(c);
    for (int i = 0; i < 4; ++i) {
        out->duty[i] = 0.0f;
    }
    out->want_active = false;
}

void drive_ctrl_step(drive_ctrl_t *c, const drive_cmd_t *cmd, bool cmd_fresh, drive_out_t *out)
{
    out->fault = false;

    if (!cmd_fresh) {
        stop_all(c, out);
        return;
    }

    switch (cmd->mode) {
    case DRIVE_MODE_OPEN_LOOP:
        break;
    case DRIVE_MODE_X_STOP:
        stop_all(c, out);
        return;
    case DRIVE_MODE_PID:
#if HAS_ENCODERS
        break;  /* (brak implementacji PI — płytka nie ma enkoderów) */
#else
        /* Pętla PI bez pomiaru uciekłaby na 100% PWM: nigdy nie wykonujemy. */
        stop_all(c, out);
        out->fault = true;
        return;
#endif
    case DRIVE_MODE_INVALID:
    default:
        stop_all(c, out);
        out->fault = true;
        return;
    }

    float v[4];
    kinematics_skid_steer(cmd->lin_x, cmd->ang_z, ROVER_WIDTH_M, v);
    for (int i = 0; i < 4; ++i) {
        const float target = drive_ctrl_sanitize(v[i] / OPEN_LOOP_V_MAX_MPS);
        c->duty[i] = drive_ctrl_sanitize(drive_ctrl_slew(c->duty[i], target, DUTY_SLEW_PER_STEP));
        out->duty[i] = c->duty[i];
    }
    out->want_active = true;
}
