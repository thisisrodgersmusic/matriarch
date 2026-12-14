#pragma once
#include "../Components/Circuit.h"
namespace lab {
struct Envelope {
  RC cap;
  bool rising = false, held = false;
  double tick(bool gate, bool trigger, double dt, double attack, double decay,
              double sustain, double release) {
    if (gate && (!held || trigger))
      rising = true;
    held = gate;
    if (!gate)
      cap.charge(0, dt, release / 5);
    else if (rising) {
      if (cap.charge(1.1, dt, attack / std::log(11.)) >= 1) {
        cap.v = 1;
        rising = false;
      }
    } else
      cap.charge(sustain, dt, decay / 5);
    return cap.v;
  }
};
} // namespace lab
