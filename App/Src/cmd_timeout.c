#include "cmd_timeout.h"

void cmd_timeout_init(cmd_timeout_t *t, uint32_t timeout_ms)
{
    t->last_ms = 0;
    t->timeout_ms = timeout_ms;
    t->seen = false;
}

void cmd_timeout_kick(cmd_timeout_t *t, uint32_t now_ms)
{
    t->last_ms = now_ms;
    t->seen = true;
}

void cmd_timeout_expire(cmd_timeout_t *t)
{
    t->seen = false;
}

bool cmd_timeout_expired(const cmd_timeout_t *t, uint32_t now_ms)
{
    return !t->seen || (uint32_t)(now_ms - t->last_ms) >= t->timeout_ms;
}
