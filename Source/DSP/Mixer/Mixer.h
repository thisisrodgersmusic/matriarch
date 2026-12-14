#pragma once
#include "../Components/Circuit.h"
namespace lab {
struct Mixer {
  RC dc;
  double tick(double sum, double drive, double fs, double bias = cal.bias,
              double gain = cal.drive, double pole = cal.couplingHz) {
    double v = pairCurrent(2 * thermal() * (bias + gain * drive * sum), 1);
    return v - dc.low(v, pole, fs);
  }
  Mixer() { dc.v = std::tanh(cal.bias); }
};
} // namespace lab
