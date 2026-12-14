#pragma once
#include "../Components/Circuit.h"
namespace lab {
struct Mixer {
  RC dc;
  double tick(double sum, double drive, double fs) {
    double v =
        pairCurrent(2 * thermal() * (cal.bias + cal.drive * drive * sum), 1);
    return v - dc.low(v, cal.couplingHz, fs);
  }
  Mixer() { dc.v = std::tanh(cal.bias); }
};
} // namespace lab
