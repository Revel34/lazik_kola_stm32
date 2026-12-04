#include "test.h"
#include "cmd_timeout.h"

void test_cmd_timeout(void)
{
    cmd_timeout_t t;
    cmd_timeout_init(&t, 500);
    CHECK(cmd_timeout_expired(&t, 0));          /* przed pierwszą komendą: wygaszone */
    cmd_timeout_kick(&t, 1000);
    CHECK(!cmd_timeout_expired(&t, 1000));
    CHECK(!cmd_timeout_expired(&t, 1499));
    CHECK(cmd_timeout_expired(&t, 1500));
    cmd_timeout_kick(&t, 2000);
    cmd_timeout_expire(&t);
    CHECK(cmd_timeout_expired(&t, 2001));

    /* Przepełnienie uint32 (po ~49.7 dnia) */
    cmd_timeout_kick(&t, 0xFFFFFF00u);
    CHECK(!cmd_timeout_expired(&t, 0x00000010u));      /* 272 ms później */
    CHECK(cmd_timeout_expired(&t, 0x00000200u));       /* 768 ms później */
}
