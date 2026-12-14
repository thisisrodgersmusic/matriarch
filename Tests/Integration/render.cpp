#include "DSP/AnalogEngine/Engine.h"
#include "Presets/Bank.h"
#include <iostream>
using namespace lab;
int main() {
  Keys k;
  for (int i = 60; i < 65; i++)
    k.note(i, 1);
  if (k.pitch(0, 4) != 61 || k.pitch(1, 2) != 64 || k.pitch(0, 1) != 64)
    return 1;
  k.sustain(true);
  k.note(64, 0);
  if (k.size != 5)
    return 2;
  k.sustain(false);
  if (k.last != 63)
    return 3;
  for (int n = 0; n < int(std::size(names)); n++) {
    Engine e;
    auto p = preset(n);
    e.keys.note(57, .8);
    e.keys.note(64, 1);
    double energy = 0;
    for (int i = 0; i < 48000; i++) {
      if (i == 35000) {
        e.keys.note(57, 0);
        e.keys.note(64, 0);
      }
      auto f = e.tick(p);
      for (double x : f) {
        if (!std::isfinite(x) || std::abs(x) > 1)
          return 4;
        energy += x * x;
      }
    }
    std::cout << names[n] << " rms " << std::sqrt(energy / 96000) << "\n";
    if (energy < .001)
      return 5;
  }
  Engine e;
  Patch p;
  p.wires[19] = 20;
  p.wires[12] = 16;
  p.value[res1] = 1;
  p.value[feedback] = 1.15;
  for (int i = 0; i < 96000; i++)
    if (!std::isfinite(e.tick(p)[0]))
      return 6;
}
