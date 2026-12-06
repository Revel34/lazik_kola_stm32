#include "motor_map.h"

/* Tabela pinów PCB (~/gemini_plan/piny stm - Arkusz1.pdf, 2026-12-06): "INT1/INT2" = IN1/IN2 DRV8701P,
 * nSLEEP aktywne wysokim. Nóżki LQFP64: mostek 1 = 40/41/62, 2 = 38/39/25, 3 = 12/13/24, 4 = 42/43/26. */
const bridge_map_t MOTOR_MAP[4] = {
    { "1. hbridge", { PWM_TIM8, 3, "PC8" }, { PWM_TIM8, 4, "PC9" }, "PB9" },
    { "2. hbridge", { PWM_TIM8, 1, "PC6" }, { PWM_TIM8, 2, "PC7" }, "PB1" },
    { "3. hbridge", { PWM_TIM5, 1, "PA0" }, { PWM_TIM5, 2, "PA1" }, "PB0" },
    { "4. hbridge", { PWM_TIM1, 1, "PA8" }, { PWM_TIM1, 2, "PA9" }, "PB2" },
};
