/** drv_motor.h — 4x DRV8701P: 8 kanałów PWM (TIM8, TIM5, TIM1, 20 kHz) + 4x nSLEEP. Mapowanie w motor_map.c. */
#ifndef DRV_MOTOR_H
#define DRV_MOTOR_H

#include <stdbool.h>

/* CCR = 0 na wszystkich kanałach, start PWM, nSLEEP = LOW. false = błąd HAL. */
bool drv_motor_init(void);

/* nsleep: poziom nSLEEP dla wszystkich mostków; pwm_allowed: false -> CCR = 0.
 * duty_bridge[b] w [-1, 1] dla mostka b (0..3), przed odwróceniem kierunku. */
void drv_motor_apply(bool nsleep, bool pwm_allowed, const float duty_bridge[4]);

#endif
