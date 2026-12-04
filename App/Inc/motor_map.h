/**
 * motor_map.h — JEDYNE miejsce z przypisaniem mostków do timerów/kanałów/pinów (tabela pinów PCB).
 * Czyste dane: używa ich drv_motor.c (HAL) i testy hosta (każdy z 8 kanałów PWM użyty dokładnie raz).
 */
#ifndef MOTOR_MAP_H
#define MOTOR_MAP_H

#include <stdint.h>

typedef enum { PWM_TIM1 = 0, PWM_TIM5 = 1, PWM_TIM8 = 2, PWM_TIM_COUNT = 3 } pwm_timer_t;

typedef struct {
    pwm_timer_t tim;
    uint8_t     ch;         /* 1..4 */
    const char *pin;        /* np. "PC8" — dokumentacja/testy */
} pwm_out_t;

typedef struct {
    const char *name;       /* "1. hbridge" */
    pwm_out_t   in1;
    pwm_out_t   in2;
    const char *nsleep_pin;
} bridge_map_t;

extern const bridge_map_t MOTOR_MAP[4];

#endif
