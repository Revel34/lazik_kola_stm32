// Test krzyżowy: firmware (can_proto.c) <-> ROS 2 (stm_protocol.hpp z rover_ws), bez kopii wektorów.
// make compat ROVER_WS=~/gemini_plan/rover_ws
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "pds_control/stm_protocol.hpp"
extern "C" {
#include "can_proto.h"
}

static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::fprintf(stderr, "FAIL %d: %s\n", __LINE__, #c); } } while (0)

int main()
{
    using namespace stm_protocol;
    // 1. ROS encodeCommand -> firmware decode, dla siatki wartości i wszystkich trybów
    const Mode modes[3] = {MODE_OPEN_LOOP, MODE_PID, MODE_X_STOP};
    const drive_mode_t fw_modes[3] = {DRIVE_MODE_OPEN_LOOP, DRIVE_MODE_PID, DRIVE_MODE_X_STOP};
    for (int m = 0; m < 3; ++m)
        for (float v = -3.0f; v <= 3.0f; v += 0.37f)
            for (float w = -5.0f; w <= 5.0f; w += 0.91f) {
                StmCommand c; c.linear_x = v; c.angular_z = w; c.mode = modes[m];
                auto b = encodeCommand(c);
                drive_cmd_t d;
                CHECK(can_proto_decode_cmd(b.data(), (uint8_t)b.size(), &d));
                CHECK(d.mode == fw_modes[m]);
                CHECK(std::fabs(d.lin_x - v) <= 0.0005f + 1e-6f);
                CHECK(std::fabs(d.ang_z - w) <= 0.0005f + 1e-6f);
            }

    // 2. firmware encode_state -> ROS decodeState (32 B i bufor CANdle 64 B)
    can_state_t s; std::memset(&s, 0, sizeof s);
    const int32_t pos[4] = {15000, -1, INT32_MIN, INT32_MAX};
    const int16_t vel[4] = {1235, -2500, INT16_MIN, INT16_MAX};
    for (int i = 0; i < 4; ++i) { s.pos_raw[i] = pos[i]; s.vel_raw[i] = vel[i]; }
    for (int en = 0; en < 2; ++en)
        for (int flags = 0; flags < 4; ++flags) {
            s.outputs_enabled = en; s.fault = flags & 1; s.cmd_timeout = flags & 2;
            s.diag[0] = 0xFF; s.diag[6] = 0xFF;
            uint8_t buf[32];
            can_proto_encode_state(&s, buf);
            std::vector<uint8_t> v32(buf, buf + 32), v64(buf, buf + 32);
            v64.resize(64, 0);
            for (auto *v : {&v32, &v64}) {
                auto st = decodeState(*v);
                CHECK(st.has_value());
                if (!st) continue;
                CHECK(st->status == (en ? STATUS_ENABLED : 0));
                for (int i = 0; i < 4; ++i) { CHECK(st->pos_raw[i] == pos[i]); CHECK(st->vel_raw[i] == vel[i]); }
            }
        }
    // Ramka wszystkich zer (jak wyśle firmware bez enkoderów) też jest poprawna
    std::memset(&s, 0, sizeof s);
    uint8_t z[32]; can_proto_encode_state(&s, z);
    auto st0 = decodeState(std::vector<uint8_t>(z, z + 32));
    CHECK(st0.has_value() && st0->status == 0);

    // 3. firmware feedback 0x101..0x104 -> ROS decodeFeedback
    for (uint8_t wheel = 1; wheel <= 4; ++wheel) {
        uint8_t fb[8];
        can_proto_encode_feedback(can_proto_pos_to_raw(-1.2345 * wheel), can_proto_vel_to_raw(0.5f * wheel), fb);
        auto f = decodeFeedback(static_cast<uint16_t>(0x100 + wheel), std::vector<uint8_t>(fb, fb + 8));
        CHECK(f.has_value() && f->wheel_no == wheel);
        if (f) {
            CHECK(std::fabs(f->position_rad() + 1.2345 * wheel) < 1e-4);
            CHECK(std::fabs(f->velocity_rad_s() - 0.5 * wheel) < 1e-3);
            CHECK(f->steering_raw == 0);
        }
        CHECK(can_proto_wheel_from_id(0x100u + wheel) == wheel);
    }
    std::printf("ros_compat: %d checks, %d failures\n", checks, fails);
    return fails ? 1 : 0;
}
