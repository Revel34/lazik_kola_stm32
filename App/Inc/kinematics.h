/** kinematics.h — kinematyka 4WD skid-steer. Konwencja pojazdu: v > 0 = koło jedzie do przodu (+X). */
#ifndef KINEMATICS_H
#define KINEMATICS_H

/* Indeksy kół protokołu */
enum { WHEEL_RF = 0, WHEEL_RR = 1, WHEEL_LF = 2, WHEEL_LR = 3 };

/* v_wheel[i] [m/s] dla kół RF, RR, LF, LR. Bez żadnego odwracania znaków (to robi warstwa sprzętowa). */
void kinematics_skid_steer(float lin_x, float ang_z, float width_m, float v_wheel[4]);

#endif
