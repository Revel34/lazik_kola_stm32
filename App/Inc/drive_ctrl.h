/**
 * drive_ctrl.h — decyzja co robić z komendą: tryby, nasycenie, NaN, rampa duty.
 * Wynik w konwencji pojazdu (duty > 0 = koło do przodu), indeks = koło protokołu (RF, RR, LF, LR).
 */
#ifndef DRIVE_CTRL_H
#define DRIVE_CTRL_H

#include <stdbool.h>
#include "can_proto.h"

typedef struct {
    float duty[4];          /* aktualne duty po rampie */
} drive_ctrl_t;

typedef struct {
    float duty[4];          /* duty do podania na mostki (po rampie) */
    bool  want_active;      /* mostki mają być wybudzone */
    bool  fault;            /* komenda odrzucona: PID bez enkoderów lub nieprawidłowy tryb */
} drive_out_t;

void drive_ctrl_init(drive_ctrl_t *c);

/* Jeden krok sterowania (co 20 ms). cmd_fresh = przyszła poprawna 0x100 w ciągu CMD_TIMEOUT_MS. */
void drive_ctrl_step(drive_ctrl_t *c, const drive_cmd_t *cmd, bool cmd_fresh, drive_out_t *out);

/* Pomocnicze (eksportowane do testów) */
float drive_ctrl_sanitize(float duty);                       /* NaN -> 0, nasycenie +/-MOTOR_MAX_DUTY */
float drive_ctrl_slew(float current, float target, float max_step);

#endif
