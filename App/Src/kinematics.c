#include "kinematics.h"

void kinematics_skid_steer(float lin_x, float ang_z, float width_m, float v_wheel[4])
{
    const float half = ang_z * width_m * 0.5f;
    v_wheel[WHEEL_RF] = lin_x + half;
    v_wheel[WHEEL_RR] = lin_x + half;
    v_wheel[WHEEL_LF] = lin_x - half;
    v_wheel[WHEEL_LR] = lin_x - half;
}
