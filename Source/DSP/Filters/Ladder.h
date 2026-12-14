#pragma once
#include "../Components/Circuit.h"
namespace lab {
struct Ladder {
  double z[4]{};
  double tick(double x, double hz, double resonance, double fs, bool hp = false,
              double pair = 1.) {
    const double g = std::tan(pi * clamp(hz, 10., .43 * fs) / fs);
    const double a = g / (1 + g), k = cal.feedback * resonance;
    // Each trapezoidal cell limits its differential current. The factor
    // (1-a) refers the voltage across the pair to its midpoint estimate.
    double c = .12 * pair * (1 - a) * (1 - a);
    double mid[4]{}, hist = 0;
    for (double s : z)
      hist = a * hist + (1 - a) * s;
    double lo = -1, hi = 1;
    double u = k ? clamp((x - k * hist) / (1 + k * a * a * a * a), lo, hi)
                 : std::tanh(x);
    for (int iteration = 0;; ++iteration) {
      double y = u, slope = 1;
      for (int j = 0; j < 4; ++j) {
        const double d = y - z[j], t = 1 / std::sqrt(1 + c * d * d);
        y = mid[j] = z[j] + a * d * t;
        slope *= a * t * t * t;
      }
      if (!k || iteration == 9)
        break;
      double t = std::tanh(x - k * y), err = u - t;
      if (std::abs(err) < 1e-10)
        break;
      if (err > 0)
        hi = u;
      else
        lo = u;
      u -= err / (1 + k * slope * (1 - t * t));
      if (u < lo || u > hi)
        u = (lo + hi) * .5;
    }
    for (int i = 0; i < 4; ++i)
      z[i] = 2 * mid[i] - z[i];
    return hp ? u - 4 * mid[0] + 6 * mid[1] - 4 * mid[2] + mid[3] : mid[3];
  }
};
} // namespace lab
