#pragma once
#include "../../Parameters/Params.h"
#include "../Delay/BBD.h"
#include "../Envelopes/Envelope.h"
#include "../Filters/Ladder.h"
#include "../Mixer/Mixer.h"
#include "../Oscillators/VCO.h"
#include "../VoiceAllocation/Keys.h"
#include <cstdint>
namespace lab {
struct Engine {
  double fs = 48000, wheel = 0, bend = 0, pressure = 0;
  Keys keys;
  Patch smooth;
  bool init = true;
  double phase = 0, aux = 0, clock = 0;
  unsigned step = 0;
  uint32_t seed = 7351;
  VCO osc[4];
  Envelope env[2];
  Mixer mixer;
  Ladder filter[2];
  BBD delay[2];
  RC pitch[4], output[2], gain[4];
  std::array<double, sources> volts{};
  double random() {
    seed = 1664525u * seed + 1013904223u;
    return double(seed) / 2147483648. - 1;
  }
  std::array<double, 2> tick(const Patch &p) {
    auto &v = smooth.value;
    double alpha = 1 - std::exp(-1 / (.005 * fs));
    for (int i = 0; i < count; i++)
      v[i] = init || specs[i].step ? p.value[i]
                                   : std::lerp(v[i], p.value[i], alpha);
    auto cv = [&](int i, double normal = 0.) {
      int src = p.wires[i];
      return src > 0 && src <= sources ? volts[src - 1] : normal;
    };
    bool play = keys.size > 0;
    if (!play) {
      clock = 0;
      step = 0;
    }
    bool pulse = clock == 0;
    if (play && v[mode]) {
      if (clock >= 1) {
        clock -= 1;
        ++step;
        pulse = true;
      }
      play = clock < v[gate];
      clock += v[tempo] / (30 * fs);
    }
    int offset = v[mode] == 2 ? int(v[step1 + step % 8]) : 0;
    play = play && offset != -25;
    bool trig = (keys.trigger && v[retrig]) || (v[mode] && pulse);
    keys.trigger = false;
    double eg[2];
    for (int i = 0; i < 2; i++) {
      int j = fAttack + 4 * i;
      eg[i] = env[i].tick(cv(25 + i, play ? 5 : 0) > 1, trig, 1 / fs, v[j],
                          v[j + 1], v[j + 2], v[j + 3]);
    }
    phase += v[rate] / fs;
    phase -= std::floor(phase);
    aux += v[auxRate] / fs;
    aux -= std::floor(aux);
    double lfo = std::sin(2 * pi * phase), noiseSample = random();
    double ampVelocity = keys.velocity[keys.last];
    std::array<double, sources> next{(keys.last - 60) / 12.,
                                     play ? 5. : 0.,
                                     5 * ampVelocity,
                                     5 * wheel,
                                     5 * pressure,
                                     5 * lfo,
                                     5 * std::sin(2 * pi * aux),
                                     5 * noiseSample};
    for (int i = 0; i < 3; i++)
      next[19 + i] =
          clamp(cv(19 + i) * clamp(v[atten1 + i] + cv(22 + i) / 5, -1., 1.),
                -10., 10.);
    int factor =
        1 << std::max(0, int(v[quality]) - (fs >= 88200) - (fs >= 176400));
    double sr = fs * factor;
    double freq[4], levels[4];
    for (int i = 0; i < 4; i++) {
      int j = wave1 + 4 * i;
      int n = v[mode] == 1 && keys.size ? keys.order[step % keys.size]
                                        : keys.pitch(i, 1 << int(v[voices]));
      double note = n + offset + bend * 2;
      if (init || v[glide] == 0)
        pitch[i].v = note;
      else
        pitch[i].charge(note, 1 / fs, v[glide]);
      freq[i] = 440 * std::exp2((pitch[i].v - 69 + v[j + 2] * .01 +
                                 lfo * (v[vibrato] + wheel)) /
                                    12 +
                                v[j + 1] + cv(i));
      levels[i] = v[j + 3] *
                  gain[i].charge(std::lerp(1., keys.velocity[n], v[velocity]),
                                 1 / fs, .002);
    }
    double hz = v[cutoff] * std::exp2(v[contour] * eg[0] +
                                      (keys.last - 60) * v[tracking] / 12 +
                                      v[modDepth] * lfo);
    double fc[] = {hz * std::exp2(cv(13)),
                   hz * (1 + cal.mismatch) * std::exp2(v[spacing] + cv(14))};
    double sum[2]{};
    for (int sub = 0; sub < factor; sub++) {
      double bus = noiseSample * v[noise];
      for (int i = 0; i < 4; i++) {
        next[8 + i] = 5 * osc[i].tick(freq[i], sr, int(v[wave1 + i * 4]),
                                      v[pwm] * lfo + cv(4 + i) / 10);
        bus += levels[i] * cv(8 + i, next[8 + i]) / 5;
      }
      next[12] = 5 * mixer.tick(bus, v[drive], sr);
      double in = cv(12, next[12]) / 5;
      double left = filter[0].tick(in, fc[0], v[res1], sr, v[topology] != 2);
      double right =
          filter[1].tick(v[topology] == 0 ? left : in, fc[1], v[res2], sr);
      sum[0] += v[topology] == 0 ? right : left;
      sum[1] += right;
    }
    next[13] = 5 * eg[0];
    next[14] = 5 * eg[1];
    double old[] = {delay[0].wet, delay[1].wet};
    std::array<double, 2> frame{};
    for (int i = 0; i < 2; i++) {
      next[15 + i] = 5 * sum[i] / factor;
      double control = v[ampMode] == 2 ? 1 : eg[v[ampMode] == 1 ? i : 1];
      double level = clamp(cv(15 + i, control * 5) / 5, 0., 1.);
      double dry = vca(sum[i] / factor,
                       -20 * std::log10(std::max(level, 1e-8)) / cal.dbVolt);
      double wet = delay[i].tick(
          cv(17 + i, 5 * dry) / 5 + v[feedback] * old[v[ping] ? 1 - i : i],
          v[time] * (i ? 1 + v[spread] : 1), fs, random());
      next[17 + i] = 5 * wet;
      frame[i] = output[i].low(v[volume] * std::lerp(dry, wet, v[mix]),
                               cal.outputHz, fs);
    }
    volts = next;
    init = false;
    return frame;
  }
};
} // namespace lab
