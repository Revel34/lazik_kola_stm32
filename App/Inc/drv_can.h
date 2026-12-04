/** drv_can.h — FDCAN2 (PB5 RX / PB6 TX): filtry, start, RX z przerwania do ring_buf, TX, bus-off. */
#ifndef DRV_CAN_H
#define DRV_CAN_H

#include <stdbool.h>
#include <stdint.h>
#include "ring_buf.h"

/* Konfiguruje filtry (tylko 0x100..0x104), BRS/TDC wg CAN_DATA_RATE_KBPS i uruchamia FDCAN2.
 * Odebrane ramki trafiają do rx (wypełniane w przerwaniu). false = błąd HAL. */
bool drv_can_init(ring_buf_t *rx);

/* Wysyła ramkę (len zaokrąglany w górę do DLC CAN-FD, dopełnienie zerami). false = brak miejsca/błąd. */
bool drv_can_send(uint32_t id, const uint8_t *data, uint8_t len);

/* Wywoływać w pętli głównej. Zwraca true, jeśli od ostatniego wywołania wystąpił bus-off
 * (kontroler został już zrestartowany). */
bool drv_can_service(void);

/* Poprawna ramka odebrana -> zeruje licznik kolejnych bus-off. */
void drv_can_note_rx_ok(void);

/* false po CAN_BUSOFF_MAX_RESTARTS bus-off z rzędu: aplikacja przestaje karmić IWDG. */
bool drv_can_is_healthy(void);

uint32_t drv_can_busoff_count(void);
uint32_t drv_can_tx_dropped(void);

#endif
