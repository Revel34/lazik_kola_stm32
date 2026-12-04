/**
 * can_proto.h — kodowanie/dekodowanie ramek CAN-FD (czysty C, bez HAL).
 * Binarnie zgodne z rover_ws/src/pds_control/include/pds_control/stm_protocol.hpp.
 *
 * RX 0x100 (8 B, LE): int16 lin_x [m/s*1000], int16 lin_y [ignorowane], int16 mode, int16 ang_z [rad/s*1000]
 *   mode: 0 +/-100 = OPEN_LOOP, 1000 +/-100 = PID, 2000 +/-100 = X_STOP, inne = nieprawidłowy.
 * TX 0x100 (32 B): koło i (0=RF,1=RR,2=LF,3=LR) pod offsetem 6*i: int32 pos [rad*1e4], int16 vel [rad/s*1e3];
 *   bajt 24 = 0xA0 | enabled | fault<<1 | timeout<<2; bajty 25..31 diagnostyka (ROS je ignoruje).
 * TX 0x101..0x104 (8 B): int16 steering (0), int32 pos [rad*1e4], int16 vel [rad/s*1e3].
 */
#ifndef CAN_PROTO_H
#define CAN_PROTO_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    DRIVE_MODE_OPEN_LOOP = 0,
    DRIVE_MODE_PID       = 1,
    DRIVE_MODE_X_STOP    = 2,
    DRIVE_MODE_INVALID   = 0xFF,
} drive_mode_t;

typedef struct {
    float        lin_x;     /* [m/s] */
    float        ang_z;     /* [rad/s] */
    int16_t      lin_y_raw; /* ignorowane, tylko diagnostyka */
    int16_t      mode_raw;
    drive_mode_t mode;
} drive_cmd_t;

#define CAN_STATUS_MAGIC     0xA0U
#define CAN_STATUS_ENABLED   0x01U
#define CAN_STATUS_FAULT     0x02U
#define CAN_STATUS_TIMEOUT   0x04U

typedef struct {
    int32_t pos_raw[4];     /* rad*1e4, już ze znakiem do wysłania */
    int16_t vel_raw[4];     /* rad/s*1e3, już ze znakiem do wysłania */
    bool    outputs_enabled;
    bool    fault;
    bool    cmd_timeout;
    uint8_t diag[7];        /* bajty 25..31 */
} can_state_t;

drive_mode_t can_proto_classify_mode(int16_t mode_raw);

/* false, gdy len < 8. */
bool can_proto_decode_cmd(const uint8_t *data, uint8_t len, drive_cmd_t *out);

void can_proto_encode_state(const can_state_t *s, uint8_t out[32]);
void can_proto_encode_feedback(int32_t pos_raw, int16_t vel_raw, uint8_t out[8]);

/* Konwersje fizyczne -> surowe (z zawijaniem pozycji i nasyceniem prędkości). */
int32_t can_proto_pos_to_raw(double pos_rad);
int16_t can_proto_vel_to_raw(float vel_rad_s);

/* Numer koła 1..4 z ID ramki poll/feedback, 0 gdy ID spoza zakresu. */
uint8_t can_proto_wheel_from_id(uint32_t id);

/* DLC CAN-FD (0..15) <-> długość w bajtach. len_to_dlc zaokrągla w górę (np. 25 -> DLC 13 = 32 B). */
uint8_t can_dlc_to_len(uint8_t dlc);
uint8_t can_len_to_dlc(uint8_t len);

#endif
