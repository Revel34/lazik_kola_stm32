#include "can_proto.h"
#include <math.h>
#include "app_config.h"

#define CMD_SCALE   1000.0f
#define ANGLE_SCALE 10000.0
#define VEL_SCALE   1000.0f
#define MODE_TOL    100

static int16_t get_i16(const uint8_t *p) { return (int16_t)(uint16_t)(p[0] | (p[1] << 8)); }

static void put_i16(uint8_t *p, int16_t v)
{
    const uint16_t u = (uint16_t)v;
    p[0] = (uint8_t)(u & 0xFFu);
    p[1] = (uint8_t)(u >> 8);
}

static void put_i32(uint8_t *p, int32_t v)
{
    const uint32_t u = (uint32_t)v;
    p[0] = (uint8_t)(u & 0xFFu);
    p[1] = (uint8_t)((u >> 8) & 0xFFu);
    p[2] = (uint8_t)((u >> 16) & 0xFFu);
    p[3] = (uint8_t)(u >> 24);
}

drive_mode_t can_proto_classify_mode(int16_t mode_raw)
{
    const int32_t m = mode_raw;
    if (m >= 0 - MODE_TOL && m <= 0 + MODE_TOL)       return DRIVE_MODE_OPEN_LOOP;
    if (m >= 1000 - MODE_TOL && m <= 1000 + MODE_TOL) return DRIVE_MODE_PID;
    if (m >= 2000 - MODE_TOL && m <= 2000 + MODE_TOL) return DRIVE_MODE_X_STOP;
    return DRIVE_MODE_INVALID;
}

bool can_proto_decode_cmd(const uint8_t *data, uint8_t len, drive_cmd_t *out)
{
    if (data == 0 || out == 0 || len < 8u) {
        return false;
    }
    out->lin_x     = (float)get_i16(&data[0]) / CMD_SCALE;
    out->lin_y_raw = get_i16(&data[2]);
    out->mode_raw  = get_i16(&data[4]);
    out->ang_z     = (float)get_i16(&data[6]) / CMD_SCALE;
    out->mode      = can_proto_classify_mode(out->mode_raw);
    return true;
}

void can_proto_encode_state(const can_state_t *s, uint8_t out[32])
{
    for (int i = 0; i < 4; ++i) {
        put_i32(&out[6 * i], s->pos_raw[i]);
        put_i16(&out[6 * i + 4], s->vel_raw[i]);
    }
    out[24] = (uint8_t)(CAN_STATUS_MAGIC
                        | (s->outputs_enabled ? CAN_STATUS_ENABLED : 0u)
                        | (s->fault ? CAN_STATUS_FAULT : 0u)
                        | (s->cmd_timeout ? CAN_STATUS_TIMEOUT : 0u));
    for (int i = 0; i < 7; ++i) {
        out[25 + i] = s->diag[i];
    }
}

void can_proto_encode_feedback(int32_t pos_raw, int16_t vel_raw, uint8_t out[8])
{
    put_i16(&out[0], 0);    /* steering: koła stałe */
    put_i32(&out[2], pos_raw);
    put_i16(&out[6], vel_raw);
}

int32_t can_proto_pos_to_raw(double pos_rad)
{
    if (!isfinite(pos_rad)) {
        return 0;
    }
    /* Zawijanie modulo 2^32 (jak licznik), bez UB przy rzutowaniu. */
    const double r = round(pos_rad * ANGLE_SCALE);
    const double m = fmod(r, 4294967296.0);
    const int64_t w = (int64_t)(m < 0 ? m + 4294967296.0 : m);
    return (int32_t)(uint32_t)w;
}

int16_t can_proto_vel_to_raw(float vel_rad_s)
{
    if (isnan(vel_rad_s)) {
        return 0;
    }
    const float r = roundf(vel_rad_s * VEL_SCALE);
    if (r >= 32767.0f)  return INT16_MAX;
    if (r <= -32768.0f) return INT16_MIN;
    return (int16_t)r;
}

uint8_t can_proto_wheel_from_id(uint32_t id)
{
    if (id > CAN_ID_FB_BASE && id <= CAN_ID_FB_BASE + (uint32_t)NUM_WHEELS) {
        return (uint8_t)(id - CAN_ID_FB_BASE);
    }
    return 0;
}

static const uint8_t DLC_LEN[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 20, 24, 32, 48, 64};

uint8_t can_dlc_to_len(uint8_t dlc)
{
    return DLC_LEN[dlc & 0x0Fu];
}

uint8_t can_len_to_dlc(uint8_t len)
{
    for (uint8_t d = 0; d < 16u; ++d) {
        if (DLC_LEN[d] >= len) {
            return d;
        }
    }
    return 15u;
}
