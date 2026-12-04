/**
 * hbridge.h — logika DRV8701P (interfejs PWM IN1/IN2), bez HAL.
 *
 * Tabela prawdy (datasheet SLVSCX5B, Table 2): nSLEEP=0 -> sleep; 00 coast; 10 forward; 01 reverse; 11 brake.
 * Maszyna stanów (wspólna dla 4 mostków): SLEEP -> (want_active) -> WAKING (nSLEEP=1, PWM=0, DRV8701_WAKE_MS)
 *   -> ACTIVE. !want_active w dowolnym stanie -> SLEEP natychmiast (najpierw PWM=0, potem nSLEEP=0).
 */
#ifndef HBRIDGE_H
#define HBRIDGE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t in1;   /* CCR kanału IN1 (0..period) */
    uint32_t in2;   /* CCR kanału IN2 */
} hbridge_ccr_t;

/* duty w [-1, 1] (już nasycone), invert = odwróć kierunek mostka. */
hbridge_ccr_t hbridge_duty_to_ccr(float duty, bool invert, uint32_t period, int decay_mode);

typedef enum { HB_SLEEP = 0, HB_WAKING = 1, HB_ACTIVE = 2 } hb_state_t;

typedef struct {
    hb_state_t state;
    uint32_t   wake_start_ms;
} hbridge_sm_t;

void       hbridge_sm_init(hbridge_sm_t *sm);
hb_state_t hbridge_sm_update(hbridge_sm_t *sm, bool want_active, uint32_t now_ms);
bool       hbridge_sm_nsleep(const hbridge_sm_t *sm);         /* poziom pinu nSLEEP */
bool       hbridge_sm_pwm_allowed(const hbridge_sm_t *sm);    /* tylko w ACTIVE */

#endif
