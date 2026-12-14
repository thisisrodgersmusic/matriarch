#pragma once
#include "../../Parameters/Params.h"
#include "../Delay/BBD.h"
#include "../Envelopes/Envelope.h"
#include "../Filters/Ladder.h"
#include "../Mixer/Mixer.h"
#include "../Oscillators/VCO.h"
#include "../VoiceAllocation/Keys.h"
#include "Unit.h"
#include <cstdint>
namespace lab {
struct Engine {
  double fs = 48000, wheel = 0, bend = 0, pressure = 0, expression = 0;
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
  Unit unit;
  struct PulseMeter {
    bool high = false, started = false;
    double elapsed = 0, period = 0;
    bool tick(double voltage, double fs, double minimum, double maximum) {
      bool now = voltage > 1, edge = now && !high;
      high = now;
      if (edge) {
        if (started && elapsed >= minimum && elapsed <= maximum)
          period = elapsed;
        started = true;
        elapsed = 0;
      }
      elapsed = std::min(elapsed + 1 / fs, maximum + 1);
      return edge;
    }
  } externalClock, echoClock;
  bool seqReset = false, wasPlaying = false;
  double delayPeriod = 0;
  std::array<int, targets> previousWire{};
  std::array<double, targets> cableBlend{};
  double previousControl[2]{};

  VCO osc[4];
  Envelope env[2];
  Mixer mixer;
  Ladder filter[2];
  BBD delay[2];
  RC pitch[4], output[2], gain[4];
  std::array<double, sources> volts{};
  std::array<double, 2> tick(const Patch &p) {
    auto &v = smooth.value;
    double alpha = 1 - std::exp(-1 / (.005 * fs));
    for (int i = 0; i < count; i++) {
      auto next = std::isfinite(p.value[i]) ? p.value[i] : specs[i].initial;
      v[i] = init || specs[i].step ? next : v[i] + alpha * (next - v[i]);
    }
    unit.prepare(smooth, fs);
    // Cable changes crossfade the signals, not the modulation itself.
    // Keep logic ports edge-sensitive. Physical normals have no unit delay.
    for (int i = 0; i < targets; ++i) {
      if (init || p.wires[i] != smooth.wires[i]) {
        previousWire[i] = smooth.wires[i];
        smooth.wires[i] = p.wires[i];
        cableBlend[i] =
            init || i == 25 || i == 26 || i == 29 || (i >= 46 && i != 49) ? 1.
                                                                          : 0.;
      }
      if (cableBlend[i] < 1)
        cableBlend[i] = std::min(1., cableBlend[i] + 500 / fs);
    }
    auto cv = [&](int i, double normal = 0.) {
      auto read = [&](int src) {
        return src > 0 && src <= sources ? volts[src - 1] : normal;
      };
      double signal = read(p.wires[i]);
      return cableBlend[i] >= 1
                 ? signal
                 : std::lerp(read(previousWire[i]), signal, cableBlend[i]);
    };
    bool play = keys.size && (!v[mode] || cv(47, 5) > 1);
    bool resetSeq = cv(46) > 1, restart = resetSeq && !seqReset;
    seqReset = resetSeq;
    bool external = p.wires[48] != 0;
    if (!external)
      externalClock = {};
    bool rising = externalClock.tick(cv(48), fs, .001, 10);
    if (!play || restart) {
      clock = 0;
      step = 0;
    }
    bool pulse = play && v[mode] && (!wasPlaying || restart);
    if (play && v[mode] && !restart &&
        (external ? rising && wasPlaying : clock >= 1)) {
      clock = external ? 0 : clock - 1;
      ++step;
      pulse = true;
    }
    wasPlaying = play && v[mode];
    bool clockPulse = pulse;
    if (pulse) {
      unit.sequence.draw();
      randomStep = unit.sequence.state >> 8;
    }
    if (!p.wires[50])
      echoClock = {};
    echoClock.tick(cv(50), fs, .02, 1.5);
    double delayTarget = echoClock.period > 0 ? echoClock.period : v[time];
    delayPeriod =
        init ? delayTarget : delayPeriod + alpha * (delayTarget - delayPeriod);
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
      if (external && externalClock.period > 0)
        speed = 1 / (externalClock.period * fs);
      double local = repeat ? 2 * clock : clock;
      if (repeat && local >= 1 && local - 2 * speed < 1)
        pulse = true;
      play = note != -25 && (tie || local - std::floor(local) < v[gate]);
      clock = external ? std::min(.999999999, clock + speed) : clock + speed;
    }
    bool trig = (keys.trigger && v[retrig]) || (pulse && !tie);
    keys.trigger = false;
    double eg[2];
    for (int i = 0; i < 2; i++) {
      int j = fAttack + 4 * i;
      auto last = env[i].cap.v;
      // One capacitor shared by the attack, decay and release branches.
      double scale = 1 + .035 * unit.dev(Unit::envRC + 3 * i);
      eg[i] = env[i].tick(cv(25 + i, play ? 5 : 0) > 1,
                          trig && !p.wires[25 + i], 1 / fs, v[j] * scale,
                          v[j + 1] * scale, v[j + 2], v[j + 3] * scale,
                          1.1 + .006 * unit.dev(Unit::envCurve + 3 * i));
      eg[i] *= 1 + .008 * unit.dev(Unit::envScale + 3 * i);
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
      sampleHold = unit.hold.draw();

    phase -= std::floor(phase);
    aux += v[auxRate] * std::exp2(clamp(cv(37), -5., 5.)) / fs;
    aux -= std::floor(aux);
    double lfo = std::sin(2 * pi * phase), noiseSample = unit.musical.draw();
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
    next[28] = clockPulse ? 5. : 0.;
    next[29] = keys.size ? 5. : 0.;
    next[30] = 5 * ampVelocity;
    next[31] = clamp((keys.last - 60) / 12., -5., 5.);
    next[32] = 5 * expression;
    if (v[mode] && keys.size) {
      int base = v[mode] == 1 ? keys.order[index] : keys.last;
      next[0] = (base + offset - 60) / 12.;
      next[2] = 5 * keys.velocity[base];
    }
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
      double note = n + offset + bend * 12;
      if (init || v[glide] == 0)
        pitch[i].v = note;
      else
        pitch[i].charge(note, 1 / fs, v[glide]);
      bool assigned = v[pitchAssign] == 1 ||
                      (v[pitchAssign] == 0 ? i % 2 == 0 : i % 2 != 0);
      double octaves =
          (pitch[i].v - 69 + (assigned ? lfo : 0) * (v[vibrato] + wheel)) / 12 +
          v[j + 1] + cv(i);
      double cents = unit.cents(i, n, keys.strike[n], octaves, fs, smooth);
      freq[i] = 440 * std::exp2(octaves + (cents + v[j + 2]) / 1200);
      freq[i] *= std::max(.001, 1 + cv(30 + i) * .2);
      levels[i] = v[j + 3] *
                  gain[i].charge(std::lerp(1., keys.velocity[n], v[velocity]),
                                 1 / fs, .002);
    }
    double hz = v[cutoff] * std::exp2((v[contour] + cv(36)) * eg[0] +
                                      (keys.last - 60) * v[tracking] / 12 +
                                      v[modDepth] * lfo);
    double fc[] = {hz * std::exp2(cv(13)) *
                       (1 + .024 * unit.dev(Unit::ladderCut)),
                   hz * std::exp2(v[spacing] + cv(14)) *
                       (1 + .024 * unit.dev(Unit::ladderCut + 3))};
    double circuit = unit.hiss * 2e-5 * unit.mixer.draw();
    double sum[2]{};
    for (int sub = 0; sub < factor; sub++) {
      double bus = cv(34, 5 * noiseSample) * .2 * v[noise] + circuit;
      for (int i = 0; i < 4; i++) {
        int j = wave1 + 4 * i;
        next[8 + i] = 5 * (1 + .025 * unit.dev(Unit::amplitude + 5 * i)) *
                      osc[i].tick(freq[i], sr, int(v[j]),
                                  v[pwm] * lfo + cv(4 + i) / 10 +
                                      .014 * unit.dev(Unit::duty + 5 * i),
                                  .008 * unit.dev(Unit::symmetry + 5 * i),
                                  i && v[sync] ? osc[0].wrapAt : -1.);
        bus += levels[i] * cv(8 + i, next[8 + i]) / 5;
      }
      next[12] =
          5 * mixer.tick(bus, v[drive], sr,
                         cal.bias + .024 * unit.dev(Unit::mixerBias),
                         cal.drive * (1 + .035 * unit.dev(Unit::mixerGain)),
                         cal.couplingHz * (1 + .05 * unit.dev(Unit::coupling)));
      double in = cv(12, next[12]) / 5;
      double left = filter[0].tick(
          in, fc[0], v[res1] * (1 + .018 * unit.dev(Unit::ladderLoop)), sr,
          v[topology] != 2, 1 + .04 * unit.dev(Unit::ladderPair));
      double right =
          filter[1].tick(cv(35, 5 * (v[topology] == 0 ? left : in)) / 5, fc[1],
                         v[res2] * (1 + .018 * unit.dev(Unit::ladderLoop + 3)),
                         sr, false, 1 + .04 * unit.dev(Unit::ladderPair + 3));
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
      int j = 7 * i;
      double input = cv(42 + i, next[15 + i]) / 5 +
                     unit.amplifier[i].draw() * unit.hiss * 1.5e-5;
      double dry = vca(input, -20 * std::log10(std::max(level, 1e-8)) *
                                  (1 + .012 * unit.dev(Unit::vcaSlope + j)) /
                                  cal.dbVolt) *
                   (1 + .016 * unit.dev(Unit::vcaScale + j));
      dry += unit.hiss * 2e-4 * (level - previousControl[i]);
      previousControl[i] = level;
      double regen =
          clamp(v[feedback] + (i ? cv(49, cv(38)) : cv(38)) * .2, -1.15, 1.15);
      double delayTime = delayPeriod * (i ? 1 + v[spread] : 1) *
                         std::exp2(clamp(cv(40 + i), -5., 5.));
      delayTime *= 1 + .002 * unit.dev(Unit::bbdRate + j) +
                   .00045 * unit.amount * unit.clock[i].tick(fs, .29 + i * .13);
      double wet = delay[i].tick(
          cv(17 + i, 5 * dry) / 5 + regen * old[v[ping] ? 1 - i : i], delayTime,
          fs, unit.hiss * unit.bucket[i].draw(),
          1 + .008 * unit.dev(Unit::bbdLoss + j),
          1 + .03 * unit.dev(Unit::bbdBW + j), unit.hiss);
      next[17 + i] = 5 * wet;
      double blend = std::lerp(dry, wet, clamp(v[mix] + cv(39) * .2, 0., 1.));
      next[34 - i] = 5 * blend;
      frame[i] = clamp(
          output[i].low(
              v[volume] * (1 + .012 * unit.dev(Unit::outScale + j)) * blend,
              cal.outputHz * (1 + .025 * unit.dev(Unit::outPole + j)), fs),
          -1., 1.);
    }
    // Bounds for virtual rails in cyclic audio/CV networks.
    for (auto &vout : next)
      vout = std::isfinite(vout) ? clamp(vout, -10., 10.) : 0.;
    volts = next;
    init = false;
    return frame;
  }
};
} // namespace lab
