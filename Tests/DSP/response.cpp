#include "DSP/Filters/Ladder.h"
#include "DSP/Mixer/Mixer.h"
#include <iostream>
using namespace lab;
double response(int hz, bool hp) {
  Ladder ladder;
  double in = 0, out = 0;
  constexpr double fs = 96000;
  for (int i = 0; i < 96000; i++) {
    double x = 1e-3 * std::sin(2 * pi * i * hz / fs);
    double y = ladder.tick(x, 1000, 0, fs, hp);
    if (i >= 48000) {
      in += x * x;
      out += y * y;
    }
  }
  return 10 * std::log10(out / in);
}
int main() {
  for (bool high : {false, true}) {
    for (int hz : {125, 500, 1000, 2000, 4000, 8000}) {
      double db = response(hz, high);
      double ratio = std::tan(pi * hz / 96000) / std::tan(pi * 1000 / 96000);
      if (high)
        ratio = 1 / ratio;
      double expected = -40 * std::log10(1 + ratio * ratio);
      std::cout << (high ? "HP " : "LP ") << hz << " " << db << " expected "
                << expected << "\n";
      if (!(std::abs(db - expected) < .001))
        return 1;
    }
  }
  Ladder osc;
  double power = 0;
  for (int i = 0; i < 48000; i++) {
    double y = osc.tick(i == 0 ? .001 : 0., 1000, 1, 48000);
    if (i > 24000)
      power += y * y;
  }
  std::cout << "Self oscillation RMS " << std::sqrt(power / 24000) << "\n";
  if (!(power > 1 && power < 24000))
    return 2;
  Mixer a, b;
  auto small = a.tick(.01, 1, 48000);
  auto large = b.tick(1, 1, 48000);
  if (!(large > small && large < 100 * small))
    return 3;
}
