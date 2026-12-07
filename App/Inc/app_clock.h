/**
 * app_clock.h — wybór źródła zegara przy starcie.
 *
 * SystemClock_Config() (CubeMX) startuje zawsze z wewnętrznego HSI 16 MHz -> PLL 160 MHz (to nie może zawieść).
 * app_clock_try_hse() próbuje potem przełączyć PLL na kwarc HSE 16 MHz (PF0/PF1). Jeśli kwarc nie wystartuje
 * (test 2026-12-07: na tej płytce nie startuje ani jako kwarc, ani w trybie bypass), zostaje HSI.
 * W obu przypadkach SYSCLK = 160 MHz, FDCAN = PLLQ = 80 MHz, timery 160 MHz — te same nastawy.
 */
#ifndef APP_CLOCK_H
#define APP_CLOCK_H

#include <stdbool.h>

/* Wywołać raz, zaraz po SystemClock_Config(), przed inicjalizacją peryferiów. */
void app_clock_try_hse(void);

/* true = PLL z kwarcu HSE, false = PLL z wewnętrznego HSI (dokładność ok. +/-1%). */
bool app_clock_is_hse(void);

#endif
