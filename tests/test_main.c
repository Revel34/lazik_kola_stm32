#include "test.h"
int g_checks = 0, g_fails = 0;
int main(void)
{
    test_can_proto();
    test_kinematics();
    test_cmd_timeout();
    test_ring_buf();
    test_drive_ctrl();
    test_hbridge();
    test_motor_map();
    test_status_led();
    printf("%d checks, %d failures\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
