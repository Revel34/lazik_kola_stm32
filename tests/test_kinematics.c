#include "test.h"
#include "app_config.h"
#include "kinematics.h"

void test_kinematics(void)
{
    float v[4];
    /* Prosto: wszystkie 4 koła ten sam znak (brak odwracania prawej strony w kinematyce) */
    kinematics_skid_steer(0.5f, 0.0f, ROVER_WIDTH_M, v);
    for (int i = 0; i < 4; ++i) CHECK_NEAR(v[i], 0.5, 1e-6);

    /* Obrót w lewo (ang_z > 0): prawe koła do przodu, lewe do tyłu */
    kinematics_skid_steer(0.0f, 1.0f, ROVER_WIDTH_M, v);
    CHECK_NEAR(v[WHEEL_RF], ROVER_WIDTH_M / 2, 1e-6);
    CHECK_NEAR(v[WHEEL_RR], ROVER_WIDTH_M / 2, 1e-6);
    CHECK_NEAR(v[WHEEL_LF], -ROVER_WIDTH_M / 2, 1e-6);
    CHECK_NEAR(v[WHEEL_LR], -ROVER_WIDTH_M / 2, 1e-6);

    kinematics_skid_steer(0.2f, -0.5f, 0.42f, v);
    CHECK_NEAR(v[WHEEL_RF], 0.2 - 0.105, 1e-6);
    CHECK_NEAR(v[WHEEL_LF], 0.2 + 0.105, 1e-6);
}
