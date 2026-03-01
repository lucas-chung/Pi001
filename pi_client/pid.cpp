#include "pid.h"
#include <algorithm>

PID::PID(double kp, double ki, double kd,
         double out_min, double out_max,
         double i_min, double i_max)
  : kp_(kp), ki_(ki), kd_(kd),
    out_min_(out_min), out_max_(out_max),
    i_min_(i_min), i_max_(i_max),
    integral_(0.0), prev_error_(0.0), has_prev_(false) {}

void PID::reset() {
  integral_ = 0.0;
  prev_error_ = 0.0;
  has_prev_ = false;
}

double PID::update(double error, double dt) {
  if (dt <= 0.0) dt = 1e-3;

  integral_ += error * dt;
  integral_ = std::clamp(integral_, i_min_, i_max_);

  double deriv = 0.0;
  if (has_prev_) deriv = (error - prev_error_) / dt;
  prev_error_ = error;
  has_prev_ = true;

  double u = kp_ * error + ki_ * integral_ + kd_ * deriv;
  return std::clamp(u, out_min_, out_max_);
}