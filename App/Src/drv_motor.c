#include "drv_motor.h"
#include "app_config.h"
#include "hbridge.h"
#include "main.h"
#include "motor_map.h"
#include "tim.h"

static const bool s_invert[4] = MOTOR_DIR_INVERT_INIT;

/* Kolejność = MOTOR_MAP (mostki 1..4). Piny przypisane etykietami w .ioc (sprawdza tools/check_pinout.py). */
static GPIO_TypeDef *const s_nsleep_port[4] = {
    H1_nSLEEP_GPIO_Port, H2_nSLEEP_GPIO_Port, H3_nSLEEP_GPIO_Port, H4_nSLEEP_GPIO_Port };
static const uint16_t s_nsleep_pin[4] = { H1_nSLEEP_Pin, H2_nSLEEP_Pin, H3_nSLEEP_Pin, H4_nSLEEP_Pin };

static TIM_HandleTypeDef *tim_of(pwm_timer_t t)
{
    switch (t) {
    case PWM_TIM1: return &htim1;
    case PWM_TIM5: return &htim5;
    case PWM_TIM8: return &htim8;
    default:       return 0;
    }
}

static uint32_t hal_channel(uint8_t ch)
{
    switch (ch) {
    case 1:  return TIM_CHANNEL_1;
    case 2:  return TIM_CHANNEL_2;
    case 3:  return TIM_CHANNEL_3;
    default: return TIM_CHANNEL_4;
    }
}

static void set_ccr(const pwm_out_t *o, uint32_t ccr)
{
    __HAL_TIM_SET_COMPARE(tim_of(o->tim), hal_channel(o->ch), ccr);
}

static void set_nsleep(bool level)
{
    for (int b = 0; b < 4; ++b) {
        HAL_GPIO_WritePin(s_nsleep_port[b], s_nsleep_pin[b], level ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }
}

bool drv_motor_init(void)
{
    set_nsleep(false);
    for (int b = 0; b < 4; ++b) {
        set_ccr(&MOTOR_MAP[b].in1, 0U);
        set_ccr(&MOTOR_MAP[b].in2, 0U);
    }
    for (int b = 0; b < 4; ++b) {
        const pwm_out_t *o[2] = { &MOTOR_MAP[b].in1, &MOTOR_MAP[b].in2 };
        for (int k = 0; k < 2; ++k) {
            /* HAL_TIM_PWM_Start włącza też MOE w TIM1/TIM8 */
            if (HAL_TIM_PWM_Start(tim_of(o[k]->tim), hal_channel(o[k]->ch)) != HAL_OK) {
                return false;
            }
        }
    }
    return true;
}

void drv_motor_apply(bool nsleep, bool pwm_allowed, const float duty_bridge[4])
{
    if (!nsleep) {
        /* ACTIVE -> SLEEP: najpierw wyzeruj PWM, potem uśpij */
        for (int b = 0; b < 4; ++b) {
            set_ccr(&MOTOR_MAP[b].in1, 0U);
            set_ccr(&MOTOR_MAP[b].in2, 0U);
        }
        set_nsleep(false);
        return;
    }
    set_nsleep(true);
    for (int b = 0; b < 4; ++b) {
        hbridge_ccr_t r = { 0U, 0U };
        if (pwm_allowed) {
            r = hbridge_duty_to_ccr(duty_bridge[b], s_invert[b], PWM_PERIOD_COUNTS, DRV8701_DECAY_MODE);
        }
        set_ccr(&MOTOR_MAP[b].in1, r.in1);
        set_ccr(&MOTOR_MAP[b].in2, r.in2);
    }
}
