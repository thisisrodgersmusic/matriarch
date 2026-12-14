#pragma once
#include "../Components/Circuit.h"
namespace lab {
// Lazy charge transfer: identical stages, constant efficiency.
// Advance one stage per half clock, applying cumulative loss on read.
struct BBD {
  static constexpr int stages = 4096;
  std::array<double, stages> cells{};
  int cursor = 0;
  double phase = 0, hold = 0, wet = 0;
  double efficiency = std::pow(cal.loss, stages);
  RC input, output;
  double tick(double x, double seconds, double fs, double noise,
              double transfer = 1, double bandwidth = 1, double leak = 1) {
    double rate = stages / clamp(seconds, .02, 1.5);
    double bw = std::min(.35 * rate * bandwidth, .4 * fs);
    double before = input.v;
    input.low(x, bw, fs);
    double delta = rate / fs;
    phase += delta;
    while (phase >= 1) {
      phase -= 1;
      hold = cells[cursor] * efficiency * transfer + noise * cal.transferNoise;
      cells[cursor] = std::tanh(std::lerp(before, input.v, 1 - phase / delta));
      cursor = (cursor + 1) % stages;
    }
    return wet = output.low(hold + leak * cal.bleed * ((cursor & 1) ? 1 : -1),
                            bw, fs);
  }
};
} // namespace lab
