/* Pilnuje tabeli pinów PCB: każdy z 8 kanałów PWM dokładnie raz, zgodnie z arkuszem pinów. */
#include <string.h>
#include "test.h"
#include "motor_map.h"

void test_motor_map(void)
{
    int used[PWM_TIM_COUNT][5] = {{0}};
    for (int b = 0; b < 4; ++b) {
        const pwm_out_t *o[2] = {&MOTOR_MAP[b].in1, &MOTOR_MAP[b].in2};
        for (int k = 0; k < 2; ++k) {
            CHECK(o[k]->tim < PWM_TIM_COUNT);
            CHECK(o[k]->ch >= 1 && o[k]->ch <= 4);
            if (o[k]->tim < PWM_TIM_COUNT && o[k]->ch <= 4) used[o[k]->tim][o[k]->ch]++;
        }
    }
    int total = 0;
    for (int t = 0; t < PWM_TIM_COUNT; ++t)
        for (int c = 1; c <= 4; ++c) { CHECK(used[t][c] <= 1); total += used[t][c]; }
    CHECK_EQ_INT(total, 8);

    /* Zgodność z tabelą pinów (~/gemini_plan/piny stm - Arkusz1.pdf, 2026-12-06) */
    static const struct { const char *in1, *in2, *ns; pwm_timer_t t; int c1, c2; } exp[4] = {
        {"PC8", "PC9", "PB9", PWM_TIM8, 3, 4},
        {"PC6", "PC7", "PB1", PWM_TIM8, 1, 2},
        {"PA0", "PA1", "PB0", PWM_TIM5, 1, 2},
        {"PA8", "PA9", "PB2", PWM_TIM1, 1, 2},
    };
    for (int b = 0; b < 4; ++b) {
        CHECK(strcmp(MOTOR_MAP[b].in1.pin, exp[b].in1) == 0);
        CHECK(strcmp(MOTOR_MAP[b].in2.pin, exp[b].in2) == 0);
        CHECK(strcmp(MOTOR_MAP[b].nsleep_pin, exp[b].ns) == 0);
        CHECK_EQ_INT(MOTOR_MAP[b].in1.tim, exp[b].t);
        CHECK_EQ_INT(MOTOR_MAP[b].in2.tim, exp[b].t);
        CHECK_EQ_INT(MOTOR_MAP[b].in1.ch, exp[b].c1);
        CHECK_EQ_INT(MOTOR_MAP[b].in2.ch, exp[b].c2);
    }
}
