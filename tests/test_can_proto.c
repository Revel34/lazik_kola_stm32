/* Wektory bajtowe 1:1 z rover_ws/src/pds_control/test/test_stm_protocol.cpp */
#include <string.h>
#include "test.h"
#include "can_proto.h"

static void decode_cmd_vector(void)
{
    /* ROS encodeCommand(lin_x 1.234, ang_z -2.0, MODE_PID) */
    const uint8_t f[8] = {0xD2, 0x04, 0x00, 0x00, 0xE8, 0x03, 0x30, 0xF8};
    drive_cmd_t c;
    CHECK(can_proto_decode_cmd(f, 8, &c));
    CHECK_NEAR(c.lin_x, 1.234, 1e-6);
    CHECK_NEAR(c.ang_z, -2.0, 1e-6);
    CHECK_EQ_INT(c.mode_raw, 1000);
    CHECK_EQ_INT(c.mode, DRIVE_MODE_PID);
    CHECK_EQ_INT(c.lin_y_raw, 0);
    CHECK(!can_proto_decode_cmd(f, 7, &c));

    /* Nasycenie po stronie ROS: INT16_MAX / INT16_MIN */
    const uint8_t s[8] = {0xFF, 0x7F, 0, 0, 0, 0, 0x00, 0x80};
    CHECK(can_proto_decode_cmd(s, 8, &c));
    CHECK_NEAR(c.lin_x, 32.767, 1e-5);
    CHECK_NEAR(c.ang_z, -32.768, 1e-5);
    CHECK_EQ_INT(c.mode, DRIVE_MODE_OPEN_LOOP);

    /* X_STOP = 2000 = 0x07D0 */
    const uint8_t x[8] = {0, 0, 0, 0, 0xD0, 0x07, 0, 0};
    CHECK(can_proto_decode_cmd(x, 8, &c));
    CHECK_EQ_INT(c.mode, DRIVE_MODE_X_STOP);
}

static void classify_mode(void)
{
    CHECK_EQ_INT(can_proto_classify_mode(0), DRIVE_MODE_OPEN_LOOP);
    CHECK_EQ_INT(can_proto_classify_mode(-100), DRIVE_MODE_OPEN_LOOP);
    CHECK_EQ_INT(can_proto_classify_mode(100), DRIVE_MODE_OPEN_LOOP);
    CHECK_EQ_INT(can_proto_classify_mode(101), DRIVE_MODE_INVALID);
    CHECK_EQ_INT(can_proto_classify_mode(900), DRIVE_MODE_PID);
    CHECK_EQ_INT(can_proto_classify_mode(1100), DRIVE_MODE_PID);
    CHECK_EQ_INT(can_proto_classify_mode(1500), DRIVE_MODE_INVALID);
    CHECK_EQ_INT(can_proto_classify_mode(1900), DRIVE_MODE_X_STOP);
    CHECK_EQ_INT(can_proto_classify_mode(2100), DRIVE_MODE_X_STOP);
    CHECK_EQ_INT(can_proto_classify_mode(-32768), DRIVE_MODE_INVALID);
    CHECK_EQ_INT(can_proto_classify_mode(32767), DRIVE_MODE_INVALID);
}

static void encode_state_vector(void)
{
    /* Ten sam układ, który ROS testDecodeState dekoduje */
    can_state_t s;
    memset(&s, 0, sizeof s);
    s.pos_raw[2] = -10000; s.vel_raw[2] = -2500;    /* koło 3 (LF) */
    s.pos_raw[0] = 15000;  s.vel_raw[0] = 1235;     /* koło 1 (RF) */
    s.outputs_enabled = true;
    uint8_t b[32];
    memset(b, 0x55, sizeof b);
    can_proto_encode_state(&s, b);
    const uint8_t exp_lf[6] = {0xF0, 0xD8, 0xFF, 0xFF, 0x3C, 0xF6};
    CHECK(memcmp(&b[12], exp_lf, 6) == 0);
    CHECK(b[0] == 0x98 && b[1] == 0x3A && b[2] == 0 && b[3] == 0);
    CHECK(b[4] == 0xD3 && b[5] == 0x04);
    CHECK_EQ_INT(b[24], 0xA1);
    for (int i = 25; i < 32; ++i) CHECK_EQ_INT(b[i], 0);

    /* Bity statusu: górny półbajt zawsze 0xA, bit0 = enabled (jedyny czytany przez ROS) */
    memset(&s, 0, sizeof s);
    s.fault = true; s.cmd_timeout = true;
    s.diag[0] = 0x11; s.diag[6] = 0x77;
    can_proto_encode_state(&s, b);
    CHECK_EQ_INT(b[24], 0xA6);
    CHECK_EQ_INT(b[24] & 0xF0, 0xA0);
    CHECK_EQ_INT(b[24] & 0x01, 0);
    CHECK_EQ_INT(b[25], 0x11);
    CHECK_EQ_INT(b[31], 0x77);
}

static void encode_feedback_vector(void)
{
    /* ROS testDecodeFeedback: koło 3, pos 1.5 rad, vel -2.5 rad/s */
    uint8_t f[8];
    can_proto_encode_feedback(can_proto_pos_to_raw(1.5), can_proto_vel_to_raw(-2.5f), f);
    const uint8_t e3[8] = {0x00, 0x00, 0x98, 0x3A, 0x00, 0x00, 0x3C, 0xF6};
    CHECK(memcmp(f, e3, 8) == 0);
    can_proto_encode_feedback(can_proto_pos_to_raw(-1.0), can_proto_vel_to_raw(0.0f), f);
    const uint8_t e1[8] = {0x00, 0x00, 0xF0, 0xD8, 0xFF, 0xFF, 0x00, 0x00};
    CHECK(memcmp(f, e1, 8) == 0);
}

static void conversions(void)
{
    CHECK_EQ_INT(can_proto_vel_to_raw(100.0f), 32767);
    CHECK_EQ_INT(can_proto_vel_to_raw(-100.0f), -32768);
    CHECK_EQ_INT(can_proto_vel_to_raw(NAN), 0);
    /* Pozycja zawija się modulo 2^32: 214748.3648 rad -> INT32_MIN */
    CHECK_EQ_INT(can_proto_pos_to_raw(214748.3648), INT32_MIN);
    CHECK_EQ_INT(can_proto_pos_to_raw(-0.00004), 0);
    CHECK_EQ_INT(can_proto_pos_to_raw(NAN), 0);
}

static void wheel_ids_and_dlc(void)
{
    CHECK_EQ_INT(can_proto_wheel_from_id(0x100), 0);
    CHECK_EQ_INT(can_proto_wheel_from_id(0x101), 1);
    CHECK_EQ_INT(can_proto_wheel_from_id(0x104), 4);
    CHECK_EQ_INT(can_proto_wheel_from_id(0x105), 0);
    CHECK_EQ_INT(can_proto_wheel_from_id(0x064), 0);

    CHECK_EQ_INT(can_dlc_to_len(8), 8);
    CHECK_EQ_INT(can_dlc_to_len(9), 12);
    CHECK_EQ_INT(can_dlc_to_len(13), 32);
    CHECK_EQ_INT(can_dlc_to_len(15), 64);
    CHECK_EQ_INT(can_len_to_dlc(32), 13);
    CHECK_EQ_INT(can_len_to_dlc(25), 13);
    CHECK_EQ_INT(can_len_to_dlc(8), 8);
    CHECK_EQ_INT(can_len_to_dlc(0), 0);
    CHECK_EQ_INT(can_len_to_dlc(64), 15);
    for (uint8_t d = 0; d < 16; ++d) CHECK_EQ_INT(can_len_to_dlc(can_dlc_to_len(d)), d);
}

void test_can_proto(void)
{
    decode_cmd_vector();
    classify_mode();
    encode_state_vector();
    encode_feedback_vector();
    conversions();
    wheel_ids_and_dlc();
}
