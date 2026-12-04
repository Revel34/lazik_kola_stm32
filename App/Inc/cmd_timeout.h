/** cmd_timeout.h — watchdog komend, odporny na przepełnienie uint32 ms. */
#ifndef CMD_TIMEOUT_H
#define CMD_TIMEOUT_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t last_ms;
    uint32_t timeout_ms;
    bool     seen;
} cmd_timeout_t;

void cmd_timeout_init(cmd_timeout_t *t, uint32_t timeout_ms);
void cmd_timeout_kick(cmd_timeout_t *t, uint32_t now_ms);
void cmd_timeout_expire(cmd_timeout_t *t);           /* wymuś stan "brak komend" (np. bus-off) */
bool cmd_timeout_expired(const cmd_timeout_t *t, uint32_t now_ms);

#endif
