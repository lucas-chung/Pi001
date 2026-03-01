#pragma once
class PID {
public:
  PID(double kp, double ki, double kd,
      double out_min=-1.0, double out_max=1.0,
      double i_min=-0.3, double i_max=0.3);

  void reset();
  double update(double error, double dt);

private:
  double kp_, ki_, kd_;
  double out_min_, out_max_;
  double i_min_, i_max_;

  double integral_;
  double prev_error_;
  bool has_prev_;
};