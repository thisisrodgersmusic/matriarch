#include "DSP/AnalogEngine/Engine.h"
#include <iostream>
using namespace lab;
int main() {
  for (int fs : {44100, 48000, 96000, 192000}) {
    Engine e;
    e.fs = fs;
    Patch p;
    e.keys.note(43, .9);
    for (int src = 1; src <= sources; src++) {
      p.wires.fill(src);
      for (int i = 0; i < count; i++) {
        p.value[i] = specs[i].high;
        for (int j = 0; j < 64; j++) {
          auto frame = e.tick(p);
          for (double x : frame)
            if (!(std::abs(x) <= 1))
              return 1;
          for (double x : e.volts)
            if (!std::isfinite(x))
              return 2;
        }
        p.value[i] = specs[i].low;
      }
    }
    std::cout << fs << " bounded with all sources and parameter extremes\n";
  }
}
