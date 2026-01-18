#include "omni_kinematics.h"

void calc_wheel_speed(float vx, float vy, float w, float* n1, float* n2, float* n3, float* n4) {
    // Based on Mecanum Kinematics
    // 1: Left Front
    // 2: Right Front
    // 3: Right Rear
    // 4: Left Rear
    
    // Formula:
    // v_fl = vx - vy - L*w
    // v_fr = vx + vy + L*w
    // v_rr = vx - vy + L*w
    // v_rl = vx + vy - L*w
    
    float v1 = vx - vy - w * ROBOT_L;
    float v2 = vx + vy + w * ROBOT_L;
    float v3 = vx - vy + w * ROBOT_L;
    float v4 = vx + vy - w * ROBOT_L;
    
    // Convert to angular velocity rad/s
    *n1 = (2.0f * v1) / WHEEL_D;
    *n2 = (2.0f * v2) / WHEEL_D;
    *n3 = (2.0f * v3) / WHEEL_D;
    *n4 = (2.0f * v4) / WHEEL_D;
}
