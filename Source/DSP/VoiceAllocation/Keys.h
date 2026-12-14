#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
namespace lab {
struct Keys {
  std::array<int, 128> order{};
  std::array<bool, 128> down{};
  std::array<uint32_t, 128> strike{};
  std::array<double, 128> velocity{};
  int size = 0, last = 60;
  bool pedal = false, trigger = false;
  void remove(int n) {
    for (int i = 0; i < size; i++)
      if (order[i] == n) {
        for (int j = i + 1; j < size; j++)
          order[j - 1] = order[j];
        --size;
        break;
      }
  }
  void note(int n, double v) {
    down[n] = v > 0;
    if (v > 0) {
      remove(n);
      trigger = true;
      ++strike[n];
      velocity[n] = v;
      order[size++] = n;
    } else if (!pedal)
      remove(n);
    if (size)
      last = order[size - 1];
  }
  void sustain(bool on) {
    pedal = on;
    if (!on)
      for (int i = 0; i < 128; i++)
        if (!down[i])
          remove(i);
    if (size)
      last = order[size - 1];
  }
  int pitch(int slot, int voices) const {
    if (!size)
      return last;
    int used = std::min(voices, size);
    return order[size - used + slot % used];
  }
};
} // namespace lab
