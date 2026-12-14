#pragma once
#include "../Components/Circuit.h"
namespace lab {
struct Ladder {
  double z[4]{};
  double tick(double x, double hz, double resonance, double fs,
              bool hp = false) {
    double g = std::tan(pi * clamp(hz, 10., .43 * fs) / fs);
    double a = g / (1 + g), k = cal.feedback * resonance;
    // The current output is a^4*u + history. Solve u=tanh(x-k*y)
    // with a bracketed Newton iteration (strictly positive derivative).
    double hist = 0;
    for (double s : z)
      hist = a * hist + (1 - a) * s;
    double slope = k * a * a * a * a, b = x - k * hist;
    double lo = -1, hi = 1, u = clamp(b / (1 + slope), lo, hi);
    for (int i = 0; i < 10; i++) {
      double t = std::tanh(b - slope * u), err = u - t;
      if (std::abs(err) < 1e-11)
        break;
      if (err > 0)
        hi = u;
      else
        lo = u;
      u -= err / (1 + slope * (1 - t * t));
      if (u < lo || u > hi)
        u = (lo + hi) * .5;
    }
    double y = u, h = u;
    constexpr int weights[] = {-4, 6, -4, 1};
    for (int i = 0; i < 4; i++) {
      double v = (y - z[i]) * a;
      y = z[i] + v;
      z[i] = y + v;
      h += weights[i] * y;
    }
    return hp ? h : y;
  }
};
} // namespace lab
