/**
 * app_config.h — WSZYSTKIE stałe firmware'u płytki kół (STM32G474RET3 + 4x DRV8701P).
 *
 * Zmieniaj wartości tylko tutaj. Plik jest czysty (bez HAL), więc kompiluje się też w testach hosta.
 * Znaczniki:
 *   VERIFY ON HARDWARE — wartość niepotwierdzona na sprzęcie, sprawdzić przy uruchamianiu.
 *   PLACEHOLDER        — wartość tymczasowa do dostrojenia.
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>

/* ── Funkcje sprzętu ─────────────────────────────────────────────────────── */
/* Płytka nie ma enkoderów (decyzja 2026-12-04). Tylko tryb OPEN_LOOP; komenda PID = stop + flaga błędu.
 * Pozycja i prędkość kół w ramkach CAN są zawsze 0. */
#define HAS_ENCODERS                0
/* Diagnostyka DRV8701P (nFAULT / SNSOUT / SO) wyłączona: piny zostają w stanie po resecie.
 * Błąd mostka pokazuje dioda na płytce DRV. */
#define ENABLE_DRV8701_DIAG         0
/* Rezystor pomiarowy prądu na płytce DRV (na przyszły odczyt SO: V_SO = V_OFF + 20 * I * R). */
#define R_SENSE_OHM                 0.005f

/* ── Zegar ───────────────────────────────────────────────────────────────── */
/* 1 = przy starcie spróbuj kwarcu HSE 16 MHz (PF0/PF1); gdy nie wystartuje w 100 ms, zostaje wewnętrzny HSI.
 * Test 2026-12-07: na płytce kwarc nie startuje (ani jako kwarc, ani bypass) -> firmware pracuje na HSI.
 * Na HSI LED1 mruga podwójnie, a bajt 28 ramki stanu ma ustawiony bit 0x80. */
#define CLOCK_TRY_HSE               1

/* ── CAN-FD (FDCAN2, PB5 = RX, PB6 = TX) ─────────────────────────────────── */
/* 1000 = 1 Mbit/s nominal / 1 Mbit/s data, bez BRS (domyślne MAB PDS i rover_can.yaml).
 * 2000 = 1M / 2M z BRS i TDC (wtedy w rover_can.yaml can_datarate_kbps: 2000 i PDS na 2M). */
#ifndef CAN_DATA_RATE_KBPS
#define CAN_DATA_RATE_KBPS          1000
#endif
#define CAN_ID_DRIVE_CMD            0x100U  /* RX: komenda jazdy (8 B) */
#define CAN_ID_STATE_REPLY          0x100U  /* TX: zbiorcza odpowiedź stanu (32 B) na każdą komendę */
#define CAN_ID_FB_BASE              0x100U  /* RX poll / TX feedback koła n na ID 0x100 + n (n = 1..4) */
#define CAN_STATE_FRAME_LEN         32U     /* DLC 13 */
#define CAN_FB_FRAME_LEN            8U
/* Po tylu bus-off z rzędu (bez żadnej poprawnej ramki pomiędzy) firmware przestaje karmić IWDG
 * i MCU się resetuje. */
#define CAN_BUSOFF_MAX_RESTARTS     10U

/* ── Czasy ───────────────────────────────────────────────────────────────── */
#define TICK_MS                     10U     /* TIM6 */
#define CTRL_PERIOD_TICKS           2U      /* krok sterowania co 20 ms (50 Hz) */
#define CMD_TIMEOUT_MS              500U    /* brak poprawnej 0x100 -> mostki uśpione */
#define DRV8701_WAKE_MS             2U      /* datasheet: tWAKE <= 1 ms */
/* IWDG jest karmiony tylko, jeśli TIM6 tyknął w tym czasie (dowód, że przerwania działają). */
#define TICK_ALIVE_MS               50U

/* ── Mechanika (CAD, rover_bringup/config/controllers.yaml) ──────────────── */
#define ROVER_WIDTH_M               0.42f
#define WHEEL_RADIUS_M              0.0955f

/* ── Sterowanie w otwartej pętli ─────────────────────────────────────────── */
/* Prędkość liniowa koła [m/s] przy duty = 1.0. duty = v_koła / OPEN_LOOP_V_MAX_MPS.
 * PLACEHOLDER — zmierzyć (obroty koła przy pełnym PWM * 2*pi*R) i wpisać. */
#define OPEN_LOOP_V_MAX_MPS         1.0f
#define MOTOR_MAX_DUTY              0.85f   /* nasycenie (start testów przy 24 V) */
#define DUTY_SLEW_PER_STEP          0.08f   /* max zmiana duty na krok 20 ms (0 -> 1 w 250 ms) */

/* ── DRV8701P (interfejs PWM IN1/IN2) ────────────────────────────────────── */
#define DRV8701_DECAY_FAST          0       /* IN1 = PWM, IN2 = 0 (jazda / wybieg) */
#define DRV8701_DECAY_SLOW          1       /* IN1 = 1, IN2 = !PWM (jazda / hamowanie) */
#ifndef DRV8701_DECAY_MODE
#define DRV8701_DECAY_MODE          DRV8701_DECAY_FAST
#endif

#define PWM_TIMER_CLOCK_HZ          160000000UL
#define PWM_FREQ_HZ                 20000UL
#define PWM_PERIOD_COUNTS           (PWM_TIMER_CLOCK_HZ / PWM_FREQ_HZ)  /* 8000 => ARR = 7999 */

#define NUM_WHEELS                  4

/* Który mostek (0..3 = "1. hbridge".."4. hbridge" z tabeli pinów) napędza które koło protokołu.
 * Indeks = koło w protokole: 0 = RF (koło 1), 1 = RR (2), 2 = LF (3), 3 = LR (4).
 * VERIFY ON HARDWARE */
#define MOTOR_BRIDGE_OF_WHEEL_INIT  { 0, 1, 2, 3 }
/* 1 = odwróć kierunek mostka (indeks = mostek 0..3), tak by duty > 0 kręciło koło do przodu (+X).
 * VERIFY ON HARDWARE */
#define MOTOR_DIR_INVERT_INIT       { 0, 0, 0, 0 }

/* Znak feedbacku przy pakowaniu ramek CAN (Opcja A): prawe koła x -1, zgodnie z
 * wheel_feedback_sign: [1, -1, 1, -1] w rover_can.yaml. Indeks = koło protokołu (RF, RR, LF, LR). */
#define FEEDBACK_SIGN_INIT          { -1, -1, 1, 1 }

/* ── Diody statusu (PB11 = LED1, PB12 = LED2) ────────────────────────────── */
#define LED_ACTIVE_HIGH             1       /* VERIFY ON HARDWARE */

#endif /* APP_CONFIG_H */
