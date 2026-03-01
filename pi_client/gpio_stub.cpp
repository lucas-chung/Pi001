#include "gpio_stub.h"
#include <algorithm>
#include <cmath>

static double clamp01(double x) { return std::max(0.0, std::min(1.0, x)); }

MotorCmd DriveSim(double u, double base, double turn_gain) {
  u = std::max(-1.0, std::min(1.0, u));
  base = clamp01(base);
  turn_gain = clamp01(turn_gain);

  MotorCmd cmd{};

  if (base < 1e-6) {
    cmd.left_pwm = 0.0;
    cmd.right_pwm = 0.0;
    cmd.tag = "STOP";
    return cmd;
  }

  double turn = u * turn_gain;
  cmd.left_pwm  = clamp01(base - turn);
  cmd.right_pwm = clamp01(base + turn);

  if (std::abs(u) < 0.10) cmd.tag = "STRAIGHT";
  else if (u > 0) cmd.tag = "RIGHT";
  else cmd.tag = "LEFT";

  return cmd;
}