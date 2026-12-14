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
  unsigned step = 0, index = 0;
  unsigned randomStep = 0;
  double sampleHold = 0;
  double endPulse[2]{};
  bool resetHigh = false;
  unsigned patternIndex(unsigned length) const {
    if (length < 2)
      return 0;
    if (smooth.value[direction] == 1) {
      auto at = step % (length * 2 - 2);
      return at < length ? at : 2 * length - 2 - at;
    }
    if (smooth.value[direction] == 2)
      return randomStep % length;
    return step % length;
  }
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
    if (play && v[mode] && clock >= 1) {
      clock -= 1;
      ++step;
      pulse = true;
    }
    if (pulse)
      randomStep = seed >> 8;
    int bank = int(v[sequencer]);
    unsigned cycle = v[mode] == 1 ? std::max(keys.size, 1) : 8;
    unsigned part = patternIndex(cycle * int(v[arpOct]));
    index = part % cycle;
    int offset = 0;
    bool tie = false;
    if (play && v[mode]) {
      offset = 12 * int(part / cycle);
      bool seq = v[mode] == 2;
      int note = seq ? int(v[firstStep(bank) + index]) : 0;
      offset += note;
      auto mask = seq ? (1u << index) : 0u;
      tie = seq && (int(v[ties1 + bank - 1]) & mask);
      bool repeat = seq && (int(v[ratchets1 + bank - 1]) & mask);
      double speed = v[tempo] * std::exp2(clamp(cv(27), -5., 5.)) / (30 * fs);
      double local = repeat ? 2 * clock : clock;
      if (repeat && local >= 1 && local - 2 * speed < 1)
        pulse = true;
      play = note != -25 && (tie || local - std::floor(local) < v[gate]);
      clock += speed;
    }
    bool trig = (keys.trigger && v[retrig]) || (v[mode] && pulse && !tie);
    keys.trigger = false;
    double eg[2];
    for (int i = 0; i < 2; i++) {
      int j = fAttack + 4 * i;
      auto last = env[i].cap.v;
      eg[i] = env[i].tick(cv(25 + i, play ? 5 : 0) > 1, trig, 1 / fs, v[j],
                          v[j + 1], v[j + 2], v[j + 3]);
      if (last > .001 && eg[i] <= .001)
        endPulse[i] = .005;
      else
        endPulse[i] = std::max(0., endPulse[i] - 1 / fs);
    }
    bool reset = cv(29) > 1;
    if (reset && !resetHigh)
      phase = 0;
    resetHigh = reset;
    phase += v[rate] * std::exp2(clamp(cv(28), -5., 5.)) / fs;
    if (phase >= 1 || init)
      sampleHold = double(seed) / 2147483648. - 1;

    phase -= std::floor(phase);
    aux += v[auxRate] * std::exp2(clamp(cv(37), -5., 5.)) / fs;
    aux -= std::floor(aux);
    double lfo = std::sin(2 * pi * phase), noiseSample = random();
    switch (int(v[lfoShape])) {
    case 1:
      lfo = 1 - 4 * std::abs(phase - .5);
      break;
    case 2:
      lfo = 2 * phase - 1;
      break;
    case 3:
      lfo = 1 - 2 * phase;
      break;
    case 4:
      lfo = phase < .5 ? 1 : -1;
      break;
    case 5:
      lfo = std::floor(phase * 8) / 3.5 - 1;
      break;
    case 6:
      lfo = sampleHold;
      break;
    }
    double ampVelocity = keys.velocity[keys.last];
    std::array<double, sources> next{(keys.last - 60) / 12.,
                                     play ? 5. : 0.,
                                     5 * ampVelocity,
                                     5 * wheel,
                                     5 * pressure,
                                     5 * lfo,
                                     5 * std::sin(2 * pi * aux),
                                     5 * noiseSample};
    next[22] = sampleHold * 5;
    next[23] = aux < .5 ? 5 : -5;
    for (int i = 0; i < 2; i++) {
      next[24 + i] = endPulse[i] > 0 ? 5 : 0;
      next[26 + i] = cv(44 + i);
    }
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
      int n = v[mode] == 1 && keys.size ? keys.order[index]
                                        : keys.pitch(i, 1 << int(v[voices]));
      double note = n + offset + bend * 2;
      if (init || v[glide] == 0)
        pitch[i].v = note;
      else
        pitch[i].charge(note, 1 / fs, v[glide]);
      bool assigned = v[pitchAssign] == 1 ||
                      (v[pitchAssign] == 0 ? i % 2 == 0 : i % 2 != 0);
      freq[i] = 440 * std::exp2((pitch[i].v - 69 + v[j + 2] * .01 +
                                 (assigned ? lfo : 0) * (v[vibrato] + wheel)) /
                                    12 +
                                v[j + 1] + cv(i));
      freq[i] *= std::max(.001, 1 + cv(30 + i) * .2);
      levels[i] = v[j + 3] *
                  gain[i].charge(std::lerp(1., keys.velocity[n], v[velocity]),
                                 1 / fs, .002);
    }
    double hz = v[cutoff] * std::exp2((v[contour] + cv(36)) * eg[0] +
                                      (keys.last - 60) * v[tracking] / 12 +
                                      v[modDepth] * lfo);
    double fc[] = {hz * std::exp2(cv(13)),
                   hz * (1 + cal.mismatch) * std::exp2(v[spacing] + cv(14))};
    double sum[2]{};
    for (int sub = 0; sub < factor; sub++) {
      double bus = cv(34, 5 * noiseSample) * .2 * v[noise];
      bool wrapped = false;
      for (int i = 0; i < 4; i++) {
        if (wrapped && v[sync])
          osc[i].volts = 0;
        double previous = osc[i].volts;
        next[8 + i] = 5 * osc[i].tick(freq[i], sr, int(v[wave1 + i * 4]),
                                      v[pwm] * lfo + cv(4 + i) / 10);
        if (!i)
          wrapped = osc[i].volts < previous;
        bus += levels[i] * cv(8 + i, next[8 + i]) / 5;
      }
      next[12] = 5 * mixer.tick(bus, v[drive], sr);
      double in = cv(12, next[12]) / 5;
      double left = filter[0].tick(in, fc[0], v[res1], sr, v[topology] != 2);
      double right = filter[1].tick(
          cv(35, 5 * (v[topology] == 0 ? left : in)) / 5, fc[1], v[res2], sr);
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
      double dry = vca(cv(42 + i, next[15 + i]) / 5,
                       -20 * std::log10(std::max(level, 1e-8)) / cal.dbVolt);
      double wet =
          delay[i].tick(cv(17 + i, 5 * dry) / 5 +
                            clamp(v[feedback] + cv(38) * .2, -1.15, 1.15) *
                                old[v[ping] ? 1 - i : i],
                        v[time] * (i ? 1 + v[spread] : 1) *
                            std::exp2(clamp(cv(40 + i), -5., 5.)),
                        fs, random());
      next[17 + i] = 5 * wet;
      frame[i] = output[i].low(
          v[volume] * std::lerp(dry, wet, clamp(v[mix] + cv(39) * .2, 0., 1.)),
          cal.outputHz, fs);
    }
    volts = next;
    init = false;
    return frame;
  }
};
} // namespace lab
