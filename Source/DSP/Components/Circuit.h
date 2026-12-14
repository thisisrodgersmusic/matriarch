#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
namespace lab {
using std::clamp;
constexpr double pi = std::numbers::pi;
struct Calibration {
  double timingC = 1e-9, threshold = 1, bias = .13, drive = 1.6,
         couplingHz = 12, mismatch = .004, feedback = 4.35, loss = .99997,
         bleed = .00004, transferNoise = .0001, outputHz = 18000, dbVolt = 30;
};
inline constexpr Calibration cal{};
inline double thermal(double kelvin = 300) { return 8.617333262e-5 * kelvin; }
inline double diode(double v, double is = 1e-12, double n = 1.5,
                    double temp = 300) {
  return is * std::expm1(clamp(v / (n * thermal(temp)), -80., 80.));
}
inline double pairCurrent(double differential, double tail, double temp = 300) {
  return tail * std::tanh(differential / (2 * thermal(temp)));
}
struct RC {
  double v = 0;
  double charge(double target, double dt, double tau) {
    return v += (target - v) * (-std::expm1(-dt / tau));
  }
  double low(double x, double hz, double fs) {
    return charge(x, 1 / fs, 1 / (2 * pi * hz));
  }
};
struct OpAmp {
  double out = 0;
  double tick(double target, double fs, double rail = 12, double slew = 13e6) {
    return out +=
           clamp(clamp(target, -rail, rail) - out, -slew / fs, slew / fs);
  }
};
struct Comparator {
  bool high = false;
  bool tick(double diff, double hyst = .001) {
    if (std::abs(diff) > hyst)
      high = diff > 0;
    return high;
  }
};
inline double switchCurrent(double voltage, bool closed, double ron = 120,
                            double roff = 1e9) {
  return voltage / (closed ? ron : roff);
}
inline double vca(double x, double cv) {
  return std::tanh(x) * std::pow(10., -cv * cal.dbVolt / 20);
}
} // namespace lab
