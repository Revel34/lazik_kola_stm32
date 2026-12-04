/* Minimalny framework testów hosta. */
#ifndef TEST_H
#define TEST_H
#include <math.h>
#include <stdio.h>

extern int g_checks, g_fails;

#define CHECK(cond) do { g_checks++; if (!(cond)) { g_fails++; \
    fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)
#define CHECK_EQ_INT(a, b) do { long long _a = (long long)(a), _b = (long long)(b); g_checks++; \
    if (_a != _b) { g_fails++; fprintf(stderr, "FAIL %s:%d: %s == %s (%lld != %lld)\n", \
    __FILE__, __LINE__, #a, #b, _a, _b); } } while (0)
#define CHECK_NEAR(a, b, eps) do { double _a = (a), _b = (b); g_checks++; \
    if (!(fabs(_a - _b) <= (eps))) { g_fails++; fprintf(stderr, "FAIL %s:%d: %s ~= %s (%g != %g)\n", \
    __FILE__, __LINE__, #a, #b, _a, _b); } } while (0)

void test_can_proto(void);
void test_kinematics(void);
void test_cmd_timeout(void);
void test_ring_buf(void);
void test_drive_ctrl(void);
void test_hbridge(void);
void test_motor_map(void);
void test_status_led(void);
#endif
