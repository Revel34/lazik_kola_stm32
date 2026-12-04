#include "test.h"
#include "app_config.h"
#include "drive_ctrl.h"

static drive_cmd_t mk(float v, float w, drive_mode_t m)
{
    drive_cmd_t c = {0};
    c.lin_x = v; c.ang_z = w; c.mode = m;
    return c;
}

void test_drive_ctrl(void)
{
    drive_ctrl_t c;
    drive_out_t o;

    CHECK_NEAR(drive_ctrl_sanitize(NAN), 0.0, 0);
    CHECK_NEAR(drive_ctrl_sanitize(INFINITY), MOTOR_MAX_DUTY, 1e-6);
    CHECK_NEAR(drive_ctrl_sanitize(-5.0f), -MOTOR_MAX_DUTY, 1e-6);
    CHECK_NEAR(drive_ctrl_sanitize(0.3f), 0.3, 1e-6);
    CHECK_NEAR(drive_ctrl_slew(0.0f, 1.0f, 0.08f), 0.08, 1e-6);
    CHECK_NEAR(drive_ctrl_slew(0.5f, -1.0f, 0.08f), 0.42, 1e-6);
    CHECK_NEAR(drive_ctrl_slew(0.5f, 0.52f, 0.08f), 0.52, 1e-6);

    /* OPEN_LOOP: rampa do celu, wszystkie koła ten sam znak przy jeździe prosto */
    drive_ctrl_init(&c);
    drive_cmd_t cmd = mk(0.4f * OPEN_LOOP_V_MAX_MPS, 0.0f, DRIVE_MODE_OPEN_LOOP);
    drive_ctrl_step(&c, &cmd, true, &o);
    CHECK(o.want_active && !o.fault);
    for (int i = 0; i < 4; ++i) CHECK_NEAR(o.duty[i], DUTY_SLEW_PER_STEP, 1e-6);
    for (int k = 0; k < 20; ++k) drive_ctrl_step(&c, &cmd, true, &o);
    for (int i = 0; i < 4; ++i) CHECK_NEAR(o.duty[i], 0.4, 1e-5);

    /* Nasycenie */
    cmd = mk(10.0f, 0.0f, DRIVE_MODE_OPEN_LOOP);
    for (int k = 0; k < 50; ++k) drive_ctrl_step(&c, &cmd, true, &o);
    for (int i = 0; i < 4; ++i) CHECK_NEAR(o.duty[i], MOTOR_MAX_DUTY, 1e-6);

    /* Nagły nawrót idzie rampą, nie skokiem */
    cmd = mk(-10.0f, 0.0f, DRIVE_MODE_OPEN_LOOP);
    drive_ctrl_step(&c, &cmd, true, &o);
    CHECK_NEAR(o.duty[0], MOTOR_MAX_DUTY - DUTY_SLEW_PER_STEP, 1e-6);

    /* Timeout komend: natychmiast 0 i uśpienie */
    drive_ctrl_step(&c, &cmd, false, &o);
    CHECK(!o.want_active);
    for (int i = 0; i < 4; ++i) CHECK_NEAR(o.duty[i], 0.0, 0);
    /* ...i po powrocie komend start od zera (rampa zresetowana) */
    drive_ctrl_step(&c, &cmd, true, &o);
    CHECK_NEAR(o.duty[0], -DUTY_SLEW_PER_STEP, 1e-6);

    /* X_STOP: natychmiast 0, mostki uśpione, bez błędu */
    cmd = mk(1.0f, 0.0f, DRIVE_MODE_X_STOP);
    drive_ctrl_step(&c, &cmd, true, &o);
    CHECK(!o.want_active && !o.fault);
    for (int i = 0; i < 4; ++i) CHECK_NEAR(o.duty[i], 0.0, 0);

    /* PID bez enkoderów: zawsze 0 + flaga błędu */
#if !HAS_ENCODERS
    cmd = mk(1.0f, 0.0f, DRIVE_MODE_PID);
    for (int k = 0; k < 5; ++k) drive_ctrl_step(&c, &cmd, true, &o);
    CHECK(!o.want_active && o.fault);
    for (int i = 0; i < 4; ++i) CHECK_NEAR(o.duty[i], 0.0, 0);
#endif

    /* Nieprawidłowy tryb: 0 + błąd */
    cmd = mk(1.0f, 0.0f, DRIVE_MODE_INVALID);
    drive_ctrl_step(&c, &cmd, true, &o);
    CHECK(!o.want_active && o.fault);

    /* NaN w komendzie nie przechodzi na mostki */
    drive_ctrl_init(&c);
    cmd = mk(NAN, NAN, DRIVE_MODE_OPEN_LOOP);
    drive_ctrl_step(&c, &cmd, true, &o);
    for (int i = 0; i < 4; ++i) CHECK(o.duty[i] == 0.0f);

    /* Skręt w miejscu: prawe > 0, lewe < 0 */
    drive_ctrl_init(&c);
    cmd = mk(0.0f, 1.0f, DRIVE_MODE_OPEN_LOOP);
    drive_ctrl_step(&c, &cmd, true, &o);
    CHECK(o.duty[0] > 0 && o.duty[1] > 0 && o.duty[2] < 0 && o.duty[3] < 0);
}
