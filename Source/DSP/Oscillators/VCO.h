#pragma once
#include "../Components/Circuit.h"
namespace lab {
struct VCO {
  double volts = 0;
  static double blep(double x, double d) {
    if (x < d) {
      x /= d;
      return 2 * x - x * x - 1;
    }
    if (x > 1 - d) {
      x = (x - 1) / d;
      return x * x + 2 * x + 1;
    }
    return 0;
  }
  double tick(double hz, double fs, int wave, double pwm = 0) {
    double current = cal.timingC * cal.threshold * clamp(hz, .01, .42 * fs);
    double change = current / (cal.timingC * fs);
    double p = volts / cal.threshold, d = change / cal.threshold;
    volts += change;
    if (volts >= cal.threshold)
      volts -= cal.threshold;
    if (wave == 0)
      return 1 - 4 * std::abs(p - .5);
    if (wave == 1)
      return 2 * p - 1 - blep(p, d);
    double duty = clamp((wave == 2 ? .5 : .15) + pwm, .05, .95);
    double shifted = p - duty + (p < duty ? 1 : 0);
    return (p < duty ? 1 : -1) + blep(p, d) - blep(shifted, d);
  }
};
} // namespace lab
