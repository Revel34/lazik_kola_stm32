#include "test.h"
#include "status_led.h"

void test_status_led(void)
{
    /* Zegar z kwarcu: 1 Hz, 50% */
    CHECK(status_led1(0, true) && status_led1(499, true) && !status_led1(500, true) && !status_led1(999, true) && status_led1(1000, true));
    /* Zegar wewnętrzny HSI (kwarc nie ruszył): podwójne mrugnięcie co sekundę */
    CHECK(status_led1(0, false) && status_led1(99, false));
    CHECK(!status_led1(100, false) && !status_led1(199, false));
    CHECK(status_led1(200, false) && status_led1(299, false));
    CHECK(!status_led1(300, false) && !status_led1(999, false));
    CHECK(status_led1(1000, false));
    CHECK(status_led2(LINK_OK, 0) && status_led2(LINK_OK, 777));
    CHECK(status_led2(LINK_NO_CMD, 0) && status_led2(LINK_NO_CMD, 99));
    CHECK(!status_led2(LINK_NO_CMD, 100) && !status_led2(LINK_NO_CMD, 999));
    CHECK(status_led2(LINK_ERROR, 0) && !status_led2(LINK_ERROR, 100) && status_led2(LINK_ERROR, 200));
}
