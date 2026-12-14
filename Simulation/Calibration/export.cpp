#include "DSP/AnalogEngine/Engine.h"
#include "Presets/Bank.h"
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace lab;
int main(int argc, char **argv) {
  if (argc != 2) {
    std::cerr << "Specify a new WAV file\n";
    return 1;
  }
  if (std::filesystem::exists(argv[1]))
    return 2;
  std::ofstream out(argv[1], std::ios::binary);
  auto put = [&](uint32_t x, int bytes) {
    for (int i = 0; i < bytes; i++)
      out.put(char(x >> (8 * i)));
  };
  constexpr int rateHz = 48000, frames = 3 * rateHz;
  constexpr int patches[] = {1, 6, 8, 11, 12};
  constexpr int bytes = frames * 4 * std::size(patches);
  out << "RIFF";
  put(36 + bytes, 4);
  out << "WAVEfmt ";
  put(16, 4);
  put(1, 2);
  put(2, 2);
  put(rateHz, 4);
  put(rateHz * 4, 4);
  put(4, 2);
  put(16, 2);
  out << "data";
  put(bytes, 4);
  for (auto index : patches) {
    Engine e;
    auto patch = preset(index);
    for (int i = 0; i < frames; i++) {
      int notes[] = {45, 52, 55, 60};
      if (index == 8) {
        for (int n : notes)
          if (i == 0 || i == 96000)
            e.keys.note(n, i == 0 ? .9 : 0);
      } else if (index == 6) {
        if (i == 0 || i == 120000)
          e.keys.note(45, i == 0 ? 1 : 0);
      } else if (i < 96000) {
        if (i % 24000 == 0 || i % 24000 == 18000)
          e.keys.note(notes[i / 24000], i % 24000 == 0 ? .95 : 0);
      }
      auto frame = e.tick(patch);
      for (auto x : frame) {
        double y = x * std::min(1., (frames - i) / 4800.);
        if (!std::isfinite(y) || std::abs(y) > 1)
          return 3;
        put(uint16_t(std::lround(y * 32767)), 2);
      }
    }
  }
  out.close();
  return !out;
}
