#ifndef OMNI_KINEMATICS_H
#define OMNI_KINEMATICS_H

#include "omni_config.h"
#include <cmath>

// Calculate wheel speeds
// Input: vx (cm/s), vy (cm/s), w (rad/s)
// Output: n1, n2, n3, n4 (rad/s)
void calc_wheel_speed(float vx, float vy, float w, float* n1, float* n2, float* n3, float* n4);

#endif // OMNI_KINEMATICS_H
