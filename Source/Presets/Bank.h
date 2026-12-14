#pragma once
#include "Classics.h"
#include "Factory.h"
namespace lab {
inline constexpr const char *originalNames[] = {"Init",
                                                "Analog Bass",
                                                "Saturated Bass",
                                                "Classic Analog Lead",
                                                "Indie Dance Bass",
                                                "Melodic Techno Lead",
                                                "Acid Sequence",
                                                "Analog Pluck",
                                                "Paraphonic Chords",
                                                "Stereo Pads",
                                                "Dark Drone",
                                                "Modular FM",
                                                "BBD Atmospheres"};
// Init is available on its own, outside the two 128-slot banks.
inline constexpr int originalCount = std::size(originalNames);
inline constexpr int factoryCount =
    originalCount + 4 * std::size(voiceset::factory);
static_assert(factoryCount == 129);
inline constexpr auto factoryNames = [] {
  std::array<const char *, factoryCount> bank{};
  int i = 0;
  for (auto title : originalNames)
    bank[i++] = title;
  for (auto &set : voiceset::factory)
    for (auto &sound : set.sounds)
      bank[i++] = sound.name;
  return bank;
}();
inline constexpr int bankSize = factoryCount + std::size(classics);
inline constexpr auto names = [] {
  std::array<const char *, bankSize> all{};
  for (int i = 0; i < bankSize; i++)
    all[i] =
        i < factoryCount ? factoryNames[i] : classics[i - factoryCount].title;
  return all;
}();
inline const char *category(int i) {
  constexpr const char *factoryCategories[] = {
      "Init",     "Bass",         "Bass",  "Lead",       "Arpeggio",
      "Arpeggio", "Sequence",     "Pluck", "Paraphonic", "Pad",
      "Drone",    "Experimental", "FX"};
  static_assert(std::size(factoryCategories) == originalCount);
  if (i < 0 || i >= bankSize)
    return "Other";
  if (i < originalCount)
    return factoryCategories[i];
  return i < factoryCount ? voiceset::factory[(i - originalCount) / 4].category
                          : classics[i - factoryCount].category;
}
inline const char *tip(int i) {
  if (i < originalCount || i >= bankSize)
    return "";
  return i < factoryCount ? voiceset::factory[(i - originalCount) / 4].tip
                          : classics[i - factoryCount].tip;
}
inline Patch preset(int index) {
  if (index >= factoryCount)
    return classic(index - factoryCount);
  if (index >= originalCount) {
    int i = index - originalCount;
    return voiceset::make(voiceset::factory[i / 4], i % 4);
  }
  Patch p;
  auto &v = p.value;
  switch (index) {
  case 1:
    v[oct1] = -1;
    v[cutoff] = 280;
    v[contour] = 3;
    v[fDecay] = .18;
    break;
  case 2:
    v[oct1] = -1;
    v[drive] = 3.8;
    v[wave2] = 2;
    v[cutoff] = 460;
    break;
  case 3:
    v[glide] = .035;
    v[vibrato] = .1;
    v[cutoff] = 2700;
    v[oct3] = 1;
    break;
  case 4:
    v[mode] = 1;
    v[oct2] = -1;
    v[wave1] = 3;
    v[tempo] = 116;
    v[gate] = .52;
    break;
  case 5:
    v[mode] = 1;
    v[tempo] = 125;
    v[spread] = .5;
    v[mix] = .34;
    v[spacing] = 1;
    break;
  case 6:
    v[mode] = 2;
    v[cutoff] = 220;
    v[contour] = 4;
    v[fSustain] = 0;
    v[fDecay] = .22;
    v[res1] = v[res2] = .88;
    break;
  case 7:
    v[aSustain] = 0;
    v[aDecay] = .22;
    v[aAttack] = .002;
    v[wave1] = 0;
    break;
  case 8:
    v[voices] = 2;
    v[spacing] = .6;
    v[wave3] = 2;
    v[aRelease] = 1;
    break;
  case 9:
    v[voices] = 2;
    v[aAttack] = 1.2;
    v[aRelease] = 3;
    v[spacing] = 1;
    v[mix] = .32;
    v[modDepth] = .6;
    v[rate] = .3;
    break;
  case 10:
    v[ampMode] = 2;
    v[oct1] = -2;
    v[cutoff] = 170;
    v[modDepth] = 1;
    v[rate] = .12;
    break;
  case 11:
    p.wires[19] = 10;
    p.wires[0] = 20;
    v[atten1] = .12;
    v[level2] = 0;
    v[wave2] = 0;
    v[oct2] = 1;
    break;
  case 12:
    v[mix] = .64;
    v[feedback] = .86;
    v[ping] = 1;
    v[time] = .44;
    v[spread] = .45;
    v[aRelease] = 1.8;
    break;
  }
  return p;
}
} // namespace lab
