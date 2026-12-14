#include "DSP/AnalogEngine/Engine.h"
#include "Presets/Bank.h"
#include <iostream>
#include <set>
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
  {
    Patch p;
    Engine e;
    p.value[mode] = 2;
    p.value[direction] = 1;
    p.value[sequencer] = 4;
    p.value[seq4Step7] = -25;
    e.keys.note(48, 1);
    e.step = 8;
    e.tick(p);
    if (e.index != 6 || e.volts[1] != 0)
      return 7;
    e.step = 4;
    e.clock = .83;
    p.value[ties4] = 1 << 4;
    e.tick(p);
    if (e.volts[1] != 5)
      return 8;
    p.value[ties4] = 0;
    e.tick(p);
    if (e.volts[1] != 0)
      return 9;
    p.value[ratchets4] = 1 << 4;
    e.tick(p);
    if (e.volts[1] != 5)
      return 10;
    for (int n = 0; n < 60; ++n)
      e.keys.note(n, 1);
    p.value[mode] = 1;
    e.step = 45;
    e.tick(p);
    if (e.index != 45)
      return 11;
  }
  std::set<std::string> uniqueNames;
  std::set<uint64_t> signatures;
  for (int n = 0; n < int(std::size(names)); n++) {
    if (!uniqueNames.insert(names[n]).second)
      return 12;
    uint64_t signature = 17;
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
        signature = signature * 1712691667u + uint64_t(std::lround(x * 32767));
      }
    }
    std::cout << names[n] << " rms " << std::sqrt(energy / 96000) << "\n";
    if (!signatures.insert(signature).second)
      return 13;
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
