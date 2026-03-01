#pragma once
#include <string>

struct MotorCmd {
  double left_pwm;   // 0..1
  double right_pwm;  // 0..1
  std::string tag;   // LEFT/RIGHT/STRAIGHT/STOP
};

MotorCmd DriveSim(double steer_u, double base=0.45, double turn_gain=0.35);