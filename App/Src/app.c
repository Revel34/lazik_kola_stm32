/**
 * app.c — pętla główna płytki kół (bare-metal, bez RTOS, bez malloc).
 *
 *  - FDCAN2 RX (przerwanie) -> ring_buf -> pętla: komenda 0x100 -> natychmiastowa odpowiedź 32 B
 *    (CANdle słucha tylko ~2 ms po własnej ramce), poll 0x101..0x104 -> odpowiedź 8 B.
 *  - TIM6 co 10 ms; krok sterowania co 20 ms (drive_ctrl: tryby, rampa, nasycenie).
 *  - Mostki: SLEEP -> WAKING (2 ms) -> ACTIVE; brak komend przez 500 ms / bus-off -> SLEEP.
 *  - IWDG karmiony tylko, gdy pętla działa, TIM6 tyka i CAN nie utknął w bus-off.
 */
#include "app.h"
#include "app_clock.h"
#include <string.h>
#include "app_config.h"
#include "can_proto.h"
#include "cmd_timeout.h"
#include "drive_ctrl.h"
#include "drv_can.h"
#include "drv_led.h"
#include "drv_motor.h"
#include "hbridge.h"
#include "iwdg.h"
#include "main.h"
#include "ring_buf.h"
#include "status_led.h"
#include "tim.h"

#define BUSOFF_LED_HOLD_MS  2000U

/* Bajt diagnostyczny 28: przyczyna ostatniego resetu */
#define RESET_IWDG   0x01U
#define RESET_SW     0x02U
#define RESET_PIN    0x04U
#define RESET_POWER  0x08U
#define RESET_OTHER  0x10U
#define CLOCK_ON_HSI 0x80U   /* nie przyczyna resetu: kwarc nie wystartował, zegar z wewnętrznego HSI */

static const uint8_t s_bridge_of_wheel[4] = MOTOR_BRIDGE_OF_WHEEL_INIT;

static ring_buf_t        s_rx;
static volatile uint32_t s_tick_count;
static volatile uint32_t s_last_tick_ms;
static uint32_t          s_ctrl_tick;

static drive_cmd_t   s_cmd;
static cmd_timeout_t s_timeout;
static drive_ctrl_t  s_ctrl;
static drive_out_t   s_out;
static hbridge_sm_t  s_sm;
static bool          s_fault;
static uint32_t      s_last_busoff_ms;
static bool          s_had_busoff;
static uint8_t       s_reset_cause;
static uint8_t       s_rx_cmd_count;
static bool          s_can_ok;

static uint8_t sat_u8(uint32_t v) { return v > 255U ? 255U : (uint8_t)v; }

static bool cmd_fault(const drive_cmd_t *c)
{
    return c->mode == DRIVE_MODE_INVALID || (c->mode == DRIVE_MODE_PID && !HAS_ENCODERS);
}

static void send_state_reply(uint32_t now)
{
    can_state_t st;
    memset(&st, 0, sizeof st);
    /* Brak enkoderów (HAS_ENCODERS 0): pozycja i prędkość kół = 0 (memset). Gdy dojdą enkodery,
     * wartości mnożyć przez FEEDBACK_SIGN_INIT z app_config.h. */
    st.outputs_enabled = hbridge_sm_nsleep(&s_sm);
    st.fault = s_fault || cmd_fault(&s_cmd);
    st.cmd_timeout = cmd_timeout_expired(&s_timeout, now);
    st.diag[0] = 0U;                                    /* 25: nFAULT/SNSOUT (diag wyłączona) */
    st.diag[1] = (uint8_t)s_cmd.mode;                   /* 26: tryb ostatniej komendy */
    st.diag[2] = sat_u8(drv_can_busoff_count());        /* 27: licznik bus-off */
    st.diag[3] = (uint8_t)(s_reset_cause | (app_clock_is_hse() ? 0U : CLOCK_ON_HSI)); /* 28: reset + zegar */
    st.diag[4] = s_rx_cmd_count;                        /* 29: licznik komend (mod 256) */
    st.diag[5] = (uint8_t)s_sm.state;                   /* 30: 0 SLEEP, 1 WAKING, 2 ACTIVE */
    st.diag[6] = sat_u8(s_rx.dropped + drv_can_tx_dropped()); /* 31: zgubione ramki */
    uint8_t buf[CAN_STATE_FRAME_LEN];
    can_proto_encode_state(&st, buf);
    (void)drv_can_send(CAN_ID_STATE_REPLY, buf, (uint8_t)CAN_STATE_FRAME_LEN);
}

static void send_wheel_feedback(uint8_t wheel_no)
{
    uint8_t buf[CAN_FB_FRAME_LEN];
    can_proto_encode_feedback(0, 0, buf);   /* brak enkoderów */
    (void)drv_can_send(CAN_ID_FB_BASE + wheel_no, buf, (uint8_t)CAN_FB_FRAME_LEN);
}

static void handle_frame(const can_frame_t *f, uint32_t now)
{
    if (f->id == CAN_ID_DRIVE_CMD) {
        drive_cmd_t c;
        if (!can_proto_decode_cmd(f->data, f->len, &c)) {
            return;
        }
        s_cmd = c;
        s_rx_cmd_count++;
        cmd_timeout_kick(&s_timeout, now);
        drv_can_note_rx_ok();
        send_state_reply(now);
        return;
    }
    const uint8_t wheel = can_proto_wheel_from_id(f->id);
    if (wheel != 0U) {
        drv_can_note_rx_ok();
        send_wheel_feedback(wheel);
    }
}

static link_state_t link_state(uint32_t now)
{
    if (s_fault || cmd_fault(&s_cmd) || !s_can_ok ||
        (s_had_busoff && (uint32_t)(now - s_last_busoff_ms) < BUSOFF_LED_HOLD_MS)) {
        return LINK_ERROR;
    }
    return cmd_timeout_expired(&s_timeout, now) ? LINK_NO_CMD : LINK_OK;
}

void app_early_init(void)
{
    __HAL_DBGMCU_FREEZE_IWDG();
    __HAL_DBGMCU_FREEZE_TIM6();
    __HAL_DBGMCU_FREEZE_TIM1();
    __HAL_DBGMCU_FREEZE_TIM5();
    __HAL_DBGMCU_FREEZE_TIM8();

    if (__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST))      s_reset_cause |= RESET_IWDG;
    else if (__HAL_RCC_GET_FLAG(RCC_FLAG_SFTRST))  s_reset_cause |= RESET_SW;
    else if (__HAL_RCC_GET_FLAG(RCC_FLAG_BORRST))  s_reset_cause |= RESET_POWER;
    else if (__HAL_RCC_GET_FLAG(RCC_FLAG_PINRST))  s_reset_cause |= RESET_PIN;
    else                                           s_reset_cause |= RESET_OTHER;
    __HAL_RCC_CLEAR_RESET_FLAGS();
}

void app_init(void)
{
    ring_buf_init(&s_rx);
    cmd_timeout_init(&s_timeout, CMD_TIMEOUT_MS);
    drive_ctrl_init(&s_ctrl);
    hbridge_sm_init(&s_sm);
    memset(&s_out, 0, sizeof s_out);
    memset(&s_cmd, 0, sizeof s_cmd);
    s_cmd.mode = DRIVE_MODE_X_STOP;

    drv_led_set(true, true);                    /* krótki błysk obu diod = start */
    if (!drv_motor_init()) {
        Error_Handler();
    }
    s_can_ok = drv_can_init(&s_rx);             /* błąd: LED2 mruga szybko, IWDG zresetuje MCU */
    if (HAL_TIM_Base_Start_IT(&htim6) != HAL_OK) {
        Error_Handler();
    }
}

void app_loop_once(void)
{
    const uint32_t now = HAL_GetTick();

    /* 1. Bus-off: mostki natychmiast do SLEEP (jak brak komend), kontroler już zrestartowany */
    if (drv_can_service()) {
        cmd_timeout_expire(&s_timeout);
        s_had_busoff = true;
        s_last_busoff_ms = now;
    }

    /* 2. Ramki CAN — odpowiedź od razu */
    can_frame_t f;
    while (ring_buf_pop(&s_rx, &f)) {
        handle_frame(&f, now);
    }

    const bool fresh = !cmd_timeout_expired(&s_timeout, now);

    /* 3. Krok sterowania co CTRL_PERIOD_TICKS (20 ms) */
    const uint32_t ticks = s_tick_count;
    if ((uint32_t)(ticks - s_ctrl_tick) >= CTRL_PERIOD_TICKS) {
        s_ctrl_tick = ticks;
        drive_ctrl_step(&s_ctrl, &s_cmd, fresh, &s_out);
        s_fault = s_out.fault;
    }

    /* 4. Mostki (co obieg pętli: rozdzielczość 1 ms dla tWAKE i natychmiastowe wyłączenie) */
    const bool want = s_out.want_active && fresh;
    hbridge_sm_update(&s_sm, want, now);
    float duty_bridge[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    if (want) {
        for (int w = 0; w < 4; ++w) {
            duty_bridge[s_bridge_of_wheel[w] & 3U] = s_out.duty[w];
        }
    } else {
        drive_ctrl_init(&s_ctrl);
    }
    drv_motor_apply(hbridge_sm_nsleep(&s_sm), hbridge_sm_pwm_allowed(&s_sm), duty_bridge);

    /* 5. Diody */
    drv_led_set(status_led1(now, app_clock_is_hse()), status_led2(link_state(now), now));

    /* 6. Watchdog sprzętowy */
    if ((uint32_t)(now - s_last_tick_ms) < TICK_ALIVE_MS && s_can_ok && drv_can_is_healthy()) {
        (void)HAL_IWDG_Refresh(&hiwdg);
    }
}

/* TIM6: tylko licznik (bez float, bez HAL poza odczytem ticka). */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6) {
        s_tick_count++;
        s_last_tick_ms = HAL_GetTick();
    }
}
