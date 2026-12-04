#include "test.h"
#include "status_led.h"

void test_status_led(void)
{
    CHECK(status_led1(0) && status_led1(499) && !status_led1(500) && !status_led1(999) && status_led1(1000));
    CHECK(status_led2(LINK_OK, 0) && status_led2(LINK_OK, 777));
    CHECK(status_led2(LINK_NO_CMD, 0) && status_led2(LINK_NO_CMD, 99));
    CHECK(!status_led2(LINK_NO_CMD, 100) && !status_led2(LINK_NO_CMD, 999));
    CHECK(status_led2(LINK_ERROR, 0) && !status_led2(LINK_ERROR, 100) && status_led2(LINK_ERROR, 200));
}
