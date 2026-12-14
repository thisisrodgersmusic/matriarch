#pragma once
#include "../Components/Circuit.h"
namespace lab {
struct VCO {
  double volts = 0;
  double wrapAt = -1, correction = 0, lastIncrement = 0;
  bool synced = false;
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
  // Integral of the two half-step polynomial corrections.
  static double blamp(double phase, double step) {
    double u = std::max(0., 1 - std::min(phase, 1 - phase) / step);
    return step * u * u * u / 6;
  }
  static double triangle(double p, double pivot) {
    return p < pivot ? 2 * p / pivot - 1 : 2 * (1 - p) / (1 - pivot) - 1;
  }
  double tick(double hz, double fs, int wave, double pwm = 0,
              double symmetry = 0, double syncAt = -1) {
    double current = cal.timingC * cal.threshold * clamp(hz, .01, .42 * fs);
    double change = current / (cal.timingC * fs);
    double p = volts / cal.threshold, d = change / cal.threshold;
    lastIncrement = d;
    volts += change;
    wrapAt = -1;
    if (volts >= cal.threshold) {
      wrapAt = clamp((1 - p) / d, 0., 1.);
      volts -= cal.threshold;
    }
    const bool reset = syncAt >= 0;
    // Suppress an ordinary edge already handled by hard sync, including a
    // natural wrap that would have occurred after the master edge.
    const bool suppress = (synced && p < d) || (reset && wrapAt > syncAt);
    double edge = suppress ? 0 : blep(p, d);
    double result = correction;
    double duty = clamp((wave == 2 ? .5 : .15) + pwm, .05, .95);
    double pivot = .5 + symmetry;
    if (wave == 0) {
      double corner = p - pivot + (p < pivot ? 1 : 0);
      result += triangle(p, pivot) +
                (2 / pivot + 2 / (1 - pivot)) *
                    ((suppress ? 0 : blamp(p, d)) - blamp(corner, d));
    } else if (wave == 1) {
      result += 2 * p - 1 - edge;
    } else {
      double shifted = p - duty + (p < duty ? 1 : 0);
      result += (p < duty ? 1 : -1) + edge - blep(shifted, d);
    }
    correction = 0;
    synced = reset;
    if (reset) {
      // Place a BLEP at the fractional crossing of the master ramp.
      double prior = p + d * syncAt;
      prior -= std::floor(prior);
      double jump = wave == 0      ? -1 - triangle(prior, pivot)
                    : wave == 1    ? -2 * prior
                    : prior < duty ? 0
                                   : 2;
      result += jump * .5 * (1 - syncAt) * (1 - syncAt);
      correction = -jump * .5 * syncAt * syncAt;
      volts = change * (1 - syncAt);
    }
    return result;
  }
};
} // namespace lab
