#pragma once
#include "../../Parameters/Params.h"
#include "../Components/Circuit.h"
#include <cstdint>

namespace lab {
// Manufacturing algorithm v1. Counter hashing gives each physical group a
// stable address. Adding a component to a module cannot shift another stream.
struct Unit {
  static constexpr unsigned version = 1;
  static uint32_t mixBits(uint32_t h) {
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    h *= 0x846ca68bu;
    return h ^ (h >> 16);
  }
  static uint32_t stream(uint32_t seed, unsigned address) {
    return mixBits(seed ^ (0x9e3779b9u * address)) | 1u;
  }
  // Symmetric triangular distribution in [-1,1]. All limits provisional.
  static double deviation(uint32_t seed, unsigned address) {
    auto n = stream(seed, address);
    return (double(n & 65535) - double(n >> 16)) / 65535.;
  }
  struct Noise {
    uint32_t state = 1;
    double draw() {
      state ^= state << 13;
      state ^= state >> 17;
      state ^= state << 5;
      return state * (1. / 2147483648.) - 1;
    }
  };
  struct Wander {
    Noise noise;
    int countdown = 0;
    double target = 0, value = 0, alpha = 0;
    double tick(double fs, double seconds) {
      if (--countdown <= 0) {
        target = noise.draw();
        countdown = std::max(1, int(fs * seconds * (.9 + .5 * noise.draw())));
        alpha = 1 - std::exp(-1 / (fs * seconds));
      }
      return value += alpha * (target - value);
    }
  };
  // All manufacturing deviations are interpolated together during a swap.
  enum Slot {
    offset,
    tracking,
    duty,
    amplitude,
    symmetry, // four VCOs
    mixerBias = 20,
    mixerGain,
    coupling,
    envRC,
    envScale,
    envCurve, // two envelopes
    ladderCut = 29,
    ladderLoop,
    ladderPair, // two filters
    vcaSlope = 35,
    vcaScale,
    bbdRate,
    bbdLoss,
    bbdBW,
    outScale,
    outPole, // two channels
    slots = 49
  };
  std::array<double, slots> current{}, target{};
  uint32_t serial = 0, performance = 0;
  double calibration = 0;
  int left = 0;
  Wander slow[4], fast[4], common, clock[2];
  Noise attack[4], mixer, amplifier[2], bucket[2], musical, sequence, hold;
  uint32_t strike[4]{};
  int assigned[4]{-1, -1, -1, -1};
  double pitchTarget[4]{}, pitchOffset[4]{}, drift[4]{};
  double amount = 0, spread = 0, hiss = 0;

  void prepare(const Patch &p, double fs) {
    auto id = uint32_t(p.value[unitSeed]);
    if (serial != id) {
      for (int k = 0; k < slots; ++k)
        target[k] = deviation(id, k + 1);
      if (!serial) {
        current = target;
        calibration = p.value[recalibrate];
      } else
        left = std::max(1, int(.05 * fs));
      serial = id;
    }
    if (left > 0) {
      double a = 1. / left--;
      for (int k = 0; k < slots; ++k)
        current[k] += a * (target[k] - current[k]);
    }
    calibration += (p.value[recalibrate] - calibration) * std::min(1., 50 / fs);
    auto seed = uint32_t(p.value[dynamicSeed]);
    if (performance != seed) {
      musical.state = stream(seed, 100);
      sequence.state = stream(seed, 101);
      hold.state = stream(seed, 102);
      common.noise.state = stream(seed, 103);
      mixer.state = stream(seed, 104);
      for (int i = 0; i < 4; i++) {
        slow[i].noise.state = stream(seed, 110 + i);
        fast[i].noise.state = stream(seed, 120 + i);
        attack[i].state = stream(seed, 130 + i);
      }
      for (int i = 0; i < 2; i++) {
        amplifier[i].state = stream(seed, 200 + i);
        bucket[i].state = stream(seed, 210 + i);
        clock[i].noise.state = stream(seed, 220 + i);
      }
      performance = seed;
    }
    amount = p.value[analogAmount];
    spread = amount * p.value[tolerance];
    hiss = amount * p.value[circuitNoise];
    auto shared = .45 * common.tick(fs, 1.9);
    for (int i = 0; i < 4; ++i)
      drift[i] = amount * p.value[pitchDrift] *
                 (shared + 2.5 * slow[i].tick(fs, .64 + i * .173) +
                  .16 * fast[i].tick(fs, .031 + i * .011));
  }

  double dev(int id) const { return spread * current[id]; }

  double cents(int i, int n, uint32_t noteId, double octaves, double fs,
               const Patch &p) {
    if (assigned[i] != n || strike[i] != noteId) {
      assigned[i] = n;
      strike[i] = noteId;
      pitchTarget[i] = attack[i].draw();
    }
    pitchOffset[i] +=
        (pitchTarget[i] - pitchOffset[i]) * std::min(1., 250 / fs);
    return (1. - calibration) * (3 * dev(offset + 5 * i) +
                                 .7 * octaves * dev(tracking + 5 * i)) +
           drift[i] + 2 * amount * p.value[pitchVariance] * pitchOffset[i];
  }
};
} // namespace lab
