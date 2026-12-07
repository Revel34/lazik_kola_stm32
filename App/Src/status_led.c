#include "status_led.h"

bool status_led1(uint32_t now_ms, bool clock_hse)
{
    const uint32_t t = now_ms % 1000u;
    if (clock_hse) {
        return t < 500u;
    }
    return t < 100u || (t >= 200u && t < 300u);   /* podwójne mrugnięcie */
}

bool status_led2(link_state_t s, uint32_t now_ms)
{
    switch (s) {
    case LINK_OK:    return true;
    case LINK_ERROR: return (now_ms % 200u) < 100u;
    case LINK_NO_CMD:
    default:         return (now_ms % 1000u) < 100u;
    }
}
