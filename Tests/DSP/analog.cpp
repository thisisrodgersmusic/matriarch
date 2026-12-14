#include "DSP/AnalogEngine/Engine.h"
#include <chrono>
#include <iostream>
#include <vector>

namespace {
using namespace lab;
constexpr int sr = 48000;
#define REQUIRE(test)                                                          \
  do {                                                                         \
    if (!(test)) {                                                             \
      std::cerr << "line " << __LINE__ << ": " << #test << "\n";               \
      return false;                                                            \
    }                                                                          \
  } while (false)

double bin(const std::vector<double> &v, double hz) {
  double a = 0, b = 0;
  for (size_t i = 0; i < v.size(); i++) {
    a += v[i] * std::sin(2 * pi * i * hz / sr);
    b += v[i] * std::cos(2 * pi * i * hz / sr);
  }
  return 2 * std::hypot(a, b) / v.size();
}

bool oscillators() {
  VCO osc;
  std::vector<double> wave(sr), reference(sr);
  for (int shape = 0; shape < 4; ++shape) {
    osc = {};
    for (int t = 0; t < sr; ++t) {
      reference[t] = 2 * osc.volts - 1;
      wave[t] = osc.tick(5000, sr, shape);
    }
    auto fundamental = bin(wave, 5000);
    REQUIRE(fundamental > .35);
    std::cout << "wave " << shape << " fundamental " << fundamental << " H2 "
              << bin(wave, 10000) << "\n";
    if (shape == 1) {
      // At 5 kHz the fifth harmonic folds to 23 kHz at this sample rate.
      auto attenuation =
          20 * std::log10(bin(wave, 23000) / bin(reference, 23000));
      std::cout << "saw 23 kHz fold vs direct ramp " << attenuation << " dB\n";
      REQUIRE(attenuation < -5);
    }
  }
  osc = {};
  double sum = 0;
  for (int t = 0; t < sr; t++)
    sum += osc.tick(300, sr, 2, .2);
  REQUIRE(std::abs(sum / sr - .4) < 1e-6);

  Patch p;
  Engine e;
  p.value[analogAmount] = 0;
  p.value[quality] = 0;
  for (int t = 0; t < 137; t++)
    e.tick(p);
  double prior = e.osc[0].volts;
  REQUIRE(prior > .05);
  e.keys.note(69, 1.);
  e.tick(p);
  REQUIRE(std::abs((e.osc[0].volts - prior) - 440. / sr) < 1e-10);
  double center[4];
  for (int i = 0; i < 4; ++i)
    center[i] = e.osc[i].lastIncrement;
  for (double bend : {-1., -.5, 0., .5, 1., 0.}) {
    e.bend = bend;
    e.tick(p);
    for (int i = 0; i < 4; ++i)
      REQUIRE(std::abs(e.osc[i].lastIncrement / center[i] - std::exp2(bend)) <
              1e-10);
  }
  e.keys.note(81, 1.);
  e.tick(p);
  REQUIRE(std::abs(e.osc[0].lastIncrement * sr - 880) < 1e-6);
  p.wires[30] = 33; // Expression to FM1
  e.expression = .5;
  p.value[lab::sync] = 1;
  p.value[oct2] = 1;
  int resets = 0;
  for (int i = 0; i < 1000; i++) {
    e.tick(p);
    if (e.osc[0].wrapAt >= 0) {
      ++resets;
      REQUIRE(std::abs(e.osc[1].volts -
                       e.osc[1].lastIncrement * (1 - e.osc[0].wrapAt)) < 1e-8);
    }
  }
  REQUIRE(resets > 15 && std::abs(e.osc[0].lastIncrement * sr - 1320) < 1e-6);
  return true;
}
bool dynamics() {
  Mixer m;
  std::vector<double> out(sr);
  for (int i = 0; i < 2 * sr; i++) {
    auto x = .7 * (std::sin(2 * pi * 200 * i / sr) +
                   std::sin(2 * pi * 670 * i / sr));
    out[i % sr] = m.tick(x, 2, sr);
  }
  double im = bin(out, 270);
  auto drive = [&](int voices) {
    Mixer solo;
    for (int i = 0; i < 2 * sr; ++i)
      out[i % sr] =
          solo.tick(.2 * voices * std::sin(2 * pi * 200 * i / sr), 2, sr);
    return bin(out, 200);
  };
  auto one = drive(1), two = drive(2), four = drive(4);
  REQUIRE(one < two && two < four && two < 2 * one && four < 2 * two);
  std::cout << "mixer 200 Hz x1/x2/x4 " << one << " " << two << " " << four
            << "\n";
  double even = bin(out, 400), odd = bin(out, 600);
  std::cout << "mixer 270 Hz IM " << im << ", 400 Hz " << even << ", 600 Hz "
            << odd << "\n";
  REQUIRE(im > .001 && even > .001 && odd > .001);
  for (int i = 0; i < sr; ++i)
    out[i] = vca(1.2 * std::sin(2 * pi * 300 * i / sr), 0);
  REQUIRE(bin(out, 900) > .01);
  REQUIRE(std::abs(vca(1, 20 / cal.dbVolt) / vca(1, 0) - .1) < 1e-10);
  REQUIRE(vca(1, 160 / cal.dbVolt) < 1e-8);
  Ladder soft, hard;
  REQUIRE(hard.tick(1, 2000, .4, sr) < 100 * soft.tick(.01, 2000, .4, sr));
  Envelope env;
  auto adsr = [&](bool trig) {
    return env.tick(true, trig, 1. / sr, .01, .03, .4, .1);
  };
  for (int i = 0; i < 2000; i++)
    adsr(false);
  double before = adsr(false), after = adsr(true);
  REQUIRE(before > .39 && before < .41 && after > before &&
          after - before < .01);
  return true;
}
bool delayTest() {
  BBD b;
  double energy[3]{};
  for (int i = 0; i < sr; i++) {
    auto y = b.tick((i < 500 ? .2 : 0) + .65 * b.wet, .25, sr, 0, 1, 1, 0);
    if (i >= sr / 4)
      energy[i / (sr / 4) - 1] += y * y;
  }
  REQUIRE(energy[2] > .001 && energy[2] < energy[1] && energy[1] < energy[0]);
  std::cout << "BBD echoes " << energy[0] << " " << energy[1] << " "
            << energy[2] << "\n";
  auto power = [](int hz, double seconds) {
    BBD delay;
    double sum = 0;
    for (int i = 0; i < sr; i++) {
      auto y = delay.tick(.2 * std::sin(2 * pi * i * hz / sr), seconds, sr, 0,
                          1, 1, 0);
      if (i > sr * 3 / 4)
        sum += y * y;
    }
    return sum;
  };
  const double bass = power(200, .5), treble = power(5500, .5),
               shorter = power(5500, .1);
  REQUIRE(bass > treble && shorter > treble);
  std::cout << "BBD .5 s vs .1 s, 5500 Hz: "
            << 10 * std::log10(treble / shorter) << " dB\n";
  // Noise and clock leakage are independently gated at the BBD itself.
  BBD quiet, noisy, clocked;
  Unit::Noise stream;
  double signal = 0, bleed = 0;
  for (int i = 0; i < sr; ++i) {
    REQUIRE(quiet.tick(0, .25, sr, 0, 1, 1, 0) == 0.);
    double y = noisy.tick(0, .25, sr, stream.draw(), 1, 1, 0);
    double c = clocked.tick(0, .25, sr, 0, 1, 1, 1);
    signal += y * y;
    bleed += c * c;
  }
  std::cout << "BBD noise / clock RMS " << std::sqrt(signal / sr) << " "
            << std::sqrt(bleed / sr) << "\n";
  REQUIRE(signal > 0 && bleed > 0 && signal < 1e-3 && bleed < 1e-3);
  BBD regen;
  double tail = 0;
  for (int i = 0; i < sr * 2; i++) {
    regen.tick((i < 600 ? .008 : 0) + 1.15 * regen.wet, .02, sr, 0, 1, 1, 0);
    REQUIRE(std::abs(regen.wet) < 1);
    if (i >= 2 * sr - 4800)
      tail += regen.wet * regen.wet;
  }
  tail = std::sqrt(tail / 4800);
  std::cout << "BBD tail " << tail << "\n";
  REQUIRE(tail > .01);
  int cursor = regen.cursor;
  regen.tick(0, .5, sr, 0);
  REQUIRE(regen.cursor == cursor || regen.cursor == (cursor + 1) % BBD::stages);
  return true;
}
bool rear() {
  Patch p;
  Engine e;
  e.keys.note(72, .8);
  e.expression = .4;
  p.value[mode] = 2;
  p.wires[47] = 30; // gated by KBGate
  p.wires[48] = 5;  // channel pressure
  p.wires[46] = 4;  // mod wheel
  p.wires[50] = 5;
  e.tick(p);
  REQUIRE(e.volts[29] == 5 && e.volts[30] == 4 && e.volts[31] == 1 &&
          e.volts[32] == 2);
  e.tick(p);
  REQUIRE(e.volts[28] == 5);
  for (int i = 0; i < 2401; i++) {
    e.pressure = (i % 2400 < 20);
    e.tick(p);
  }
  e.tick(p);
  REQUIRE(e.step == 2 && std::abs(e.echoClock.period - .05) < 1e-8);
  REQUIRE(e.volts[33] != 0 && e.volts[34] != 0);
  e.wheel = 1;
  e.tick(p);
  e.tick(p);
  REQUIRE(e.step == 0);
  return true;
}
bool channels() {
  // Matched settings feed the same dry signal to both VCA paths.
  Patch p;
  p.value[spacing] = 0;
  p.value[mix] = 0;
  p.value[circuitNoise] = 0;
  p.value[fSustain] = .25;
  p.value[aSustain] = .75;
  p.value[fDecay] = p.value[aDecay] = .02;
  p.value[fAttack] = p.value[aAttack] = .005;
  p.value[retrig] = 0;
  p.value[analogAmount] = 0;
  Engine e;
  e.keys.note(61, 1);
  for (int i = 0; i < 4000; i++) {
    auto out = e.tick(p);
    REQUIRE(std::abs(out[0] - out[1]) < 1e-12);
  }
  e.keys.note(63, .8);
  e.tick(p);
  REQUIRE(!e.env[0].rising && !e.env[1].rising);
  REQUIRE(std::abs(e.previousControl[0] - .75) < 1.e-5);
  p.value[ampMode] = 1;
  e.tick(p);
  REQUIRE(std::abs(e.previousControl[0] - .25) < 1.e-5 &&
          std::abs(e.previousControl[1] - .75) < 1.e-5);
  p.value[ampMode] = 2;
  p.value[retrig] = 1;
  e.keys.note(65, 1);
  e.tick(p);
  REQUIRE(e.env[0].rising && e.env[1].rising);
  REQUIRE(e.previousControl[0] == 1. && e.previousControl[1] == 1.);
  p.value[analogAmount] = .45;
  double difference = 0, amplitude = 0;
  for (int i = 0; i < sr / 4; ++i) {
    auto out = e.tick(p);
    difference += std::pow(out[0] - out[1], 2);
    amplitude += out[0] * out[0];
  }
  REQUIRE(difference > 0 && difference < amplitude * .01);
  std::cout << "Matched controls, stereo difference RMS relative to left "
            << 10 * std::log10(difference / amplitude) << " dB\n";
  return true;
}
bool units() {
  Patch p;
  Engine e;
  p.value[voices] = 2;
  e.keys.note(69, 1);
  e.tick(p);
  auto held = e.unit.pitchTarget[0];
  auto manufacture = e.unit.current;
  auto alternative = e.unit;
  alternative.mixer.draw();
  alternative.bucket[0].draw();
  REQUIRE(alternative.musical.draw() == e.unit.musical.draw());
  REQUIRE(alternative.bucket[1].draw() == e.unit.bucket[1].draw());
  REQUIRE(alternative.attack[1].draw() == e.unit.attack[1].draw());
  REQUIRE(manufacture[Unit::offset] != manufacture[Unit::offset + 5]);
  e.keys.note(64, 1);
  e.tick(p);
  REQUIRE(held == e.unit.pitchTarget[0]);
  e.keys.note(69, 0);
  e.keys.note(64, 0);
  e.keys.note(69, 1);
  e.tick(p);
  REQUIRE(held != e.unit.pitchTarget[0]);
  double low = 10, high = -10;
  for (int i = 0; i < sr; i++) {
    e.tick(p);
    auto cents = 1200 * std::log2(2 * sr * e.osc[0].lastIncrement / 440);
    low = std::min(low, cents);
    high = std::max(high, cents);
  }
  std::cout << "A4 cents range " << low << " " << high << "\n";
  REQUIRE(low > -3 && high < 3 && high - low > .001 &&
          e.unit.current == manufacture);
  auto first = e.unit.current;
  p.value[unitSeed] = 4;
  e.tick(p);
  REQUIRE(std::abs(first[0] - e.unit.current[0]) < .001);
  for (int i = 0; i < 2500; i++)
    e.tick(p);
  REQUIRE(e.unit.current != first && e.unit.left == 0);
  first = e.unit.current;
  p.value[recalibrate] = 1;
  p.value[pitchDrift] = p.value[pitchVariance] = 0;
  for (int i = 0; i < sr / 2; i++)
    e.tick(p);
  REQUIRE(e.unit.current == first &&
          std::abs(2 * sr * e.osc[0].lastIncrement - 440) < 1e-6);
  return true;
}
std::vector<double> run(int batch, int id, int dynamic, double amount) {
  Patch p;
  Engine e;
  p.value[unitSeed] = id;
  p.value[dynamicSeed] = dynamic;
  p.value[analogAmount] = amount;
  std::vector<double> y(sr);
  for (int i = 0; i < sr; i += batch) {
    for (int j = i; j < std::min(i + batch, sr); j++) {
      if (j == 25 || j == 12345)
        e.keys.note(60, .9);
      if (j == 11000 || j == 38000)
        e.keys.note(60, 0);
      if (j == 24999)
        p.value[cutoff] = 300;
      y[j] = e.tick(p)[0];
    }
  }
  return y;
}
bool repeat() {
  auto start = std::chrono::steady_clock::now();
  auto a = run(127, 1, 21, .45);
  std::cout << "48k render seconds "
            << std::chrono::duration<double>(std::chrono::steady_clock::now() -
                                             start)
                   .count()
            << "\n";
  REQUIRE(a == run(512, 1, 21, .45));
  REQUIRE(a != run(512, 2, 21, .45));
  REQUIRE(a != run(512, 1, 22, .45));
  REQUIRE(run(64, 1, 21, 0) == run(64, 2, 22, 0));
  return true;
}
} // namespace
int main() {
  return oscillators() && dynamics() && delayTest() && rear() && channels() &&
                 units() && repeat()
             ? 0
             : 1;
}
