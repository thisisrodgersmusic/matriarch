#include "DSP/Components/Circuit.h"
#include <iostream>
using namespace lab;
int main() {
  RC rc;
  for (int i = 0; i < 48; i++)
    rc.charge(1, 1. / 48000, 10000 * 100e-9);
  Comparator cmp;
  OpAmp amp;
  std::cout << rc.v << " " << diode(.55) << "\n";
  return !(std::abs(rc.v - .6321204) < 1e-6 &&
           std::abs(diode(.55) - 1.444544e-6) < 1e-10 && cmp.tick(.01) &&
           cmp.tick(-.0001) && !cmp.tick(-.01) && amp.tick(18, 48000) == 12 &&
           switchCurrent(1, true) > switchCurrent(1, false) * 1e6 &&
           pairCurrent(.1, 1) < 1 && vca(1, 1) < .03);
}
