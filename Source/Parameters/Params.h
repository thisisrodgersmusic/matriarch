#pragma once
#include <array>
namespace lab {
enum Key {
  mode,
  tempo,
  gate,
  voices,
  glide,
  retrig,
  rate,
  vibrato,
  wave1,
  oct1,
  tune1,
  level1,
  wave2,
  oct2,
  tune2,
  level2,
  wave3,
  oct3,
  tune3,
  level3,
  wave4,
  oct4,
  tune4,
  level4,
  noise,
  drive,
  atten1,
  atten2,
  atten3,
  modDepth,
  pwm,
  auxRate,
  cutoff,
  res1,
  res2,
  spacing,
  topology,
  contour,
  tracking,
  velocity,
  fAttack,
  fDecay,
  fSustain,
  fRelease,
  aAttack,
  aDecay,
  aSustain,
  aRelease,
  time,
  feedback,
  mix,
  spread,
  ping,
  ampMode,
  volume,
  quality,
  step1,
  step2,
  step3,
  step4,
  step5,
  step6,
  step7,
  step8,
  count
};
struct Spec {
  const char *id;
  double low, high, initial, step;
};
inline constexpr Spec specs[] = {
    {"mode", 0, 2, 0, 1},          {"tempo", 30, 300, 120, 0},
    {"gate", 0.05, 1, .7, 0},      {"voices", 0, 2, 0, 1},
    {"glide", 0, 2, 0, 0},         {"retrig", 0, 1, 0, 1},
    {"rate", .05, 30, 4, 0},       {"vibrato", 0, 2, 0, 0},
    {"wave1", 0, 3, 1, 1},         {"oct1", -2, 2, 0, 1},
    {"tune1", -100, 100, 0, 0},    {"level1", 0, 1, 0.7, 0},
    {"wave2", 0, 3, 1, 1},         {"oct2", -2, 2, 0, 1},
    {"tune2", -100, 100, 3, 0},    {"level2", 0, 1, 0.5, 0},
    {"wave3", 0, 3, 1, 1},         {"oct3", -2, 2, 0, 1},
    {"tune3", -100, 100, 6, 0},    {"level3", 0, 1, 0.3, 0},
    {"wave4", 0, 3, 1, 1},         {"oct4", -2, 2, 0, 1},
    {"tune4", -100, 100, 9, 0},    {"level4", 0, 1, 0.3, 0},
    {"noise", 0, 1, 0, 0},         {"drive", .1, 4, 1, 0},
    {"atten1", -1, 1, 1, 0},       {"atten2", -1, 1, 1, 0},
    {"atten3", -1, 1, 1, 0},       {"modDepth", 0, 5, 0, 0},
    {"pwm", 0, .45, 0, 0},         {"auxRate", .05, 40, 1, 0},
    {"cutoff", 20, 20000, 900, 0}, {"res1", 0, 1, .3, 0},
    {"res2", 0, 1, .3, 0},         {"spacing", -3, 3, .1, 0},
    {"topology", 0, 2, 2, 1},      {"contour", -6, 6, 2, 0},
    {"tracking", 0, 1, .3, 0},     {"velocity", 0, 1, .6, 0},
    {"fAttack", .001, 8, .01, 0},  {"fDecay", .001, 8, .3, 0},
    {"fSustain", 0, 1, .5, 0},     {"fRelease", .001, 8, .4, 0},
    {"aAttack", .001, 8, .01, 0},  {"aDecay", .001, 8, .3, 0},
    {"aSustain", 0, 1, .5, 0},     {"aRelease", .001, 8, .4, 0},
    {"time", .02, 1.5, .32, 0},    {"feedback", 0, 1.15, .35, 0},
    {"mix", 0, 1, .1, 0},          {"spread", -.8, .8, .15, 0},
    {"ping", 0, 1, 0, 1},          {"ampMode", 0, 2, 0, 1},
    {"volume", 0, 1, .55, 0},      {"quality", 0, 2, 1, 1},
    {"step1", -25, 24, 0, 1},      {"step2", -25, 24, 7, 1},
    {"step3", -25, 24, 12, 1},     {"step4", -25, 24, 3, 1},
    {"step5", -25, 24, 0, 1},      {"step6", -25, 24, 10, 1},
    {"step7", -25, 24, 7, 1},      {"step8", -25, 24, 3, 1}};
inline constexpr const char *panels[] = {"ARP / SEQ",
                                         "OSCILLATORS 1 \u00b7 2",
                                         "OSCILLATORS 3 \u00b7 4",
                                         "MIXER",
                                         "FILTERS",
                                         "ENVELOPES",
                                         "STEREO DELAY",
                                         "SEQUENCE"};
inline constexpr const char *outputs[] = {
    "Pitch",  "Gate",     "Velocity", "Wheel",   "Pressure", "LFO",
    "Aux",    "Noise",    "VCO1",     "VCO2",    "VCO3",     "VCO4",
    "Mixer",  "FilterEG", "AmpEG",    "FilterL", "FilterR",  "DelayL",
    "DelayR", "Att1",     "Att2",     "Att3"};
inline constexpr const char *inputs[] = {
    "Pitch1", "Pitch2", "Pitch3", "Pitch4", "PWM1",   "PWM2",     "PWM3",
    "PWM4",   "Mix1",   "Mix2",   "Mix3",   "Mix4",   "FilterIn", "Cut1",
    "Cut2",   "Amp1",   "Amp2",   "Delay1", "Delay2", "AttIn1",   "AttIn2",
    "AttIn3", "AttCV1", "AttCV2", "AttCV3", "FGate",  "AGate"};
constexpr int sources = std::size(outputs), targets = std::size(inputs);
struct Patch {
  std::array<double, count> value{};
  std::array<int, targets> wires{};
  Patch() {
    for (int i = 0; i < count; i++)
      value[i] = specs[i].initial;
  }
};
} // namespace lab
