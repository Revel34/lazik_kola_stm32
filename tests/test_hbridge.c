#include "test.h"
#include "app_config.h"
#include "hbridge.h"

void test_hbridge(void)
{
    const uint32_t P = 8000;
    hbridge_ccr_t r;

    /* FAST decay: IN1 = PWM, IN2 = 0 do przodu; odwrotnie do tyłu; 0 = coast (00) */
    r = hbridge_duty_to_ccr(0.5f, false, P, DRV8701_DECAY_FAST);
    CHECK_EQ_INT(r.in1, 4000); CHECK_EQ_INT(r.in2, 0);
    r = hbridge_duty_to_ccr(-0.25f, false, P, DRV8701_DECAY_FAST);
    CHECK_EQ_INT(r.in1, 0); CHECK_EQ_INT(r.in2, 2000);
    r = hbridge_duty_to_ccr(0.0f, false, P, DRV8701_DECAY_FAST);
    CHECK_EQ_INT(r.in1, 0); CHECK_EQ_INT(r.in2, 0);
    r = hbridge_duty_to_ccr(0.5f, true, P, DRV8701_DECAY_FAST);     /* odwrócony mostek */
    CHECK_EQ_INT(r.in1, 0); CHECK_EQ_INT(r.in2, 4000);
    r = hbridge_duty_to_ccr(1.5f, false, P, DRV8701_DECAY_FAST);    /* nasycenie do okresu */
    CHECK_EQ_INT(r.in1, P); CHECK_EQ_INT(r.in2, 0);
    r = hbridge_duty_to_ccr(NAN, false, P, DRV8701_DECAY_FAST);
    CHECK_EQ_INT(r.in1, 0); CHECK_EQ_INT(r.in2, 0);
    r = hbridge_duty_to_ccr(0.00001f, false, P, DRV8701_DECAY_FAST);
    CHECK_EQ_INT(r.in1, 0); CHECK_EQ_INT(r.in2, 0);

    /* SLOW decay: do przodu IN1 = 1, IN2 = !PWM; 0 = brake (11) */
    r = hbridge_duty_to_ccr(0.25f, false, P, DRV8701_DECAY_SLOW);
    CHECK_EQ_INT(r.in1, P); CHECK_EQ_INT(r.in2, 6000);
    r = hbridge_duty_to_ccr(-0.25f, false, P, DRV8701_DECAY_SLOW);
    CHECK_EQ_INT(r.in1, 6000); CHECK_EQ_INT(r.in2, P);
    r = hbridge_duty_to_ccr(0.0f, false, P, DRV8701_DECAY_SLOW);
    CHECK_EQ_INT(r.in1, P); CHECK_EQ_INT(r.in2, P);

    /* Maszyna nSLEEP: SLEEP -> WAKING (DRV8701_WAKE_MS) -> ACTIVE -> SLEEP */
    hbridge_sm_t sm;
    hbridge_sm_init(&sm);
    CHECK_EQ_INT(sm.state, HB_SLEEP);
    CHECK(!hbridge_sm_nsleep(&sm) && !hbridge_sm_pwm_allowed(&sm));
    CHECK_EQ_INT(hbridge_sm_update(&sm, false, 100), HB_SLEEP);
    CHECK_EQ_INT(hbridge_sm_update(&sm, true, 1000), HB_WAKING);
    CHECK(hbridge_sm_nsleep(&sm) && !hbridge_sm_pwm_allowed(&sm));
    CHECK_EQ_INT(hbridge_sm_update(&sm, true, 1000 + DRV8701_WAKE_MS - 1), HB_WAKING);
    CHECK_EQ_INT(hbridge_sm_update(&sm, true, 1000 + DRV8701_WAKE_MS), HB_ACTIVE);
    CHECK(hbridge_sm_nsleep(&sm) && hbridge_sm_pwm_allowed(&sm));
    CHECK_EQ_INT(hbridge_sm_update(&sm, true, 5000), HB_ACTIVE);
    CHECK_EQ_INT(hbridge_sm_update(&sm, false, 5001), HB_SLEEP);
    CHECK(!hbridge_sm_nsleep(&sm));
    /* Przerwane budzenie wraca do SLEEP; zawijanie czasu */
    hbridge_sm_update(&sm, true, 0xFFFFFFFFu);
    CHECK_EQ_INT(hbridge_sm_update(&sm, true, 0u), HB_WAKING);
    CHECK_EQ_INT(hbridge_sm_update(&sm, true, DRV8701_WAKE_MS), HB_ACTIVE);
    hbridge_sm_init(&sm);
    hbridge_sm_update(&sm, true, 10);
    CHECK_EQ_INT(hbridge_sm_update(&sm, false, 11), HB_SLEEP);
}
