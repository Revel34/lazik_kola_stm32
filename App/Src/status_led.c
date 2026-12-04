#include "status_led.h"

bool status_led1(uint32_t now_ms)
{
    return (now_ms % 1000u) < 500u;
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
