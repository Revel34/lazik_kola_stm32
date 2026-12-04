#include "hbridge.h"
#include <math.h>
#include "app_config.h"

hbridge_ccr_t hbridge_duty_to_ccr(float duty, bool invert, uint32_t period, int decay_mode)
{
    hbridge_ccr_t r = {0u, 0u};
    if (isnan(duty)) {
        duty = 0.0f;
    }
    if (invert) {
        duty = -duty;
    }
    float mag = fabsf(duty);
    if (mag > 1.0f) {
        mag = 1.0f;
    }
    const uint32_t on = (uint32_t)lroundf(mag * (float)period);

    if (decay_mode == DRV8701_DECAY_SLOW) {
        /* jazda (10/01) w fazie "on", hamowanie (11) w fazie "off" */
        r.in1 = period;
        r.in2 = period;
        if (on > 0u && duty > 0.0f) {
            r.in2 = period - on;
        } else if (on > 0u && duty < 0.0f) {
            r.in1 = period - on;
        }
    } else {
        /* jazda (10/01) w fazie "on", wybieg (00) w fazie "off" */
        if (on > 0u && duty > 0.0f) {
            r.in1 = on;
        } else if (on > 0u && duty < 0.0f) {
            r.in2 = on;
        }
    }
    return r;
}

void hbridge_sm_init(hbridge_sm_t *sm)
{
    sm->state = HB_SLEEP;
    sm->wake_start_ms = 0;
}

hb_state_t hbridge_sm_update(hbridge_sm_t *sm, bool want_active, uint32_t now_ms)
{
    if (!want_active) {
        sm->state = HB_SLEEP;
        return sm->state;
    }
    switch (sm->state) {
    case HB_SLEEP:
        sm->state = HB_WAKING;
        sm->wake_start_ms = now_ms;
        break;
    case HB_WAKING:
        if ((uint32_t)(now_ms - sm->wake_start_ms) >= DRV8701_WAKE_MS) {
            sm->state = HB_ACTIVE;
        }
        break;
    case HB_ACTIVE:
    default:
        break;
    }
    return sm->state;
}

bool hbridge_sm_nsleep(const hbridge_sm_t *sm)
{
    return sm->state != HB_SLEEP;
}

bool hbridge_sm_pwm_allowed(const hbridge_sm_t *sm)
{
    return sm->state == HB_ACTIVE;
}
