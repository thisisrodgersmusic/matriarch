#include "DSP/Delay/BBD.h"
#include "DSP/Envelopes/Envelope.h"
#include "DSP/Filters/Ladder.h"
#include "DSP/Mixer/Mixer.h"
#include "DSP/Oscillators/VCO.h"
#include <iostream>
using namespace lab;
int main() {
  for (int fs : {44100, 48000, 96000, 192000}) {
    VCO osc;
    Ladder f;
    BBD b;
    Envelope e;
    Mixer mixer;
    int cycles = 0, arrival = -1;
    double peak = 0;
    for (int i = 0; i < fs; i++) {
      double before = osc.volts;
      double x = osc.tick(440, fs, 1);
      cycles += before > osc.volts;
      double y =
          f.tick(mixer.tick(x, 2, fs), 20 * std::exp2(i * 10. / fs), 1, fs);
      if (!std::isfinite(y) || std::abs(y) > 1.01)
        return 1;
      peak = std::max(peak, std::abs(y));
      if (b.tick(i < fs / 100 ? 1 : 0, .25, fs, 0) > .01 && arrival < 0)
        arrival = i;
      double level = e.tick(i < fs / 2, false, 1. / fs, .01, .05, .6, .1);
      if (i == fs / 4 && std::abs(level - .6) > .001)
        return 2;
    }
    std::cout << fs << " cycles " << cycles << " phase " << osc.volts
              << " arrival " << arrival << " peak " << peak << "\n";
    if (std::abs(cycles + osc.volts - 440) > 1e-6 ||
        std::abs(arrival - fs / 4) > 16 || peak < .01 || e.cap.v > 1e-6)
      return 3;
  }
}
