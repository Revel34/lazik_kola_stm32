/**
 * status_led.h — wzory mrugania diod (bez HAL).
 * LED1 (PB11): heartbeat pętli głównej:
 *   1 Hz (500 ms on / 500 ms off)        = zegar z kwarcu HSE,
 *   podwójne mrugnięcie co 1 s           = zegar z wewnętrznego HSI (kwarc nie wystartował).
 * LED2 (PB12): stan komunikacji:
 *   wolne mruganie (100 ms co 1 s) = brak komend 0x100,
 *   świeci ciągle                 = komendy przychodzą,
 *   szybkie mruganie (5 Hz)        = błąd (bus-off w ostatnich 2 s, PID bez enkoderów, zły tryb).
 */
#ifndef STATUS_LED_H
#define STATUS_LED_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { LINK_NO_CMD = 0, LINK_OK = 1, LINK_ERROR = 2 } link_state_t;

bool status_led1(uint32_t now_ms, bool clock_hse);
bool status_led2(link_state_t s, uint32_t now_ms);

#endif
