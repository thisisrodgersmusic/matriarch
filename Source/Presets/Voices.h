#pragma once
#include "../Parameters/Params.h"
#include <string_view>

namespace lab::voiceset {
// One row per voicing. Pitch is an octave offset and fine tuning in cents.
// Shapes use the four physical selector positions, in panel order.
enum Colour {
  Sub,
  Reed,
  Growl,
  Twin,
  Stack,
  Hollow,
  Nasal,
  Glass,
  Bell,
  Pipe,
  High,
  Bow,
  Strings,
  Choir,
  Flute,
  Steel,
  Dirt,
  Metal,
  Hiss,
  Organ,
  Rotor,
  Round,
  Solo,
  Viola,
  Upper,
  Muted,
  Spark,
  Thunder,
  March
};
struct Stop {
  int shape, octave, cents;
  double gain;
};
inline constexpr Stop stops[][4] = {
    {{0, -1, 0, .90}, {2, 0, 0, .28}, {1, 0, -2, .13}},
    {{2, 0, 0, .71}, {0, 0, 3, .34}, {3, 1, 0, .09}},
    {{1, -1, 0, .75}, {2, -1, 7, .54}, {1, 0, -6, .33}, {3, 1, 3, .19}},
    {{1, 0, 0, .65}, {1, 0, 8, .50}},
    {{1, 0, -8, .46}, {1, 0, 6, .46}, {1, 0, -3, .46}, {1, 0, 11, .46}},
    {{2, 0, -6, .47}, {2, 0, 7, .47}, {2, 0, 3, .47}, {2, 0, -2, .47}},
    {{3, 0, 0, .63}, {1, 0, -5, .27}, {2, 1, 2, .16}},
    {{0, 0, -2, .56}, {0, 0, 3, .56}, {0, 0, 1, .56}, {0, 0, -3, .56}},
    {{0, 0, 0, .68}, {0, 1, 0, .35}, {0, 2, 17, .25}, {0, 1, -73, .25}},
    {{0, 0, 0, .72}, {0, 1, 0, .27}, {0, 2, 1, .17}},
    {{1, 1, -4, .43}, {1, 1, 3, .43}, {1, 1, -1, .43}, {1, 1, 7, .43}},
    {{1, 0, 0, .73}, {1, 0, -6, .3}, {3, -1, 1, .15}},
    {{2, 0, 2, .39}, {1, 0, -9, .39}, {2, 0, 8, .39}, {1, 0, -3, .39}},
    {{3, 0, -6, .42}, {3, 0, 3, .42}, {3, 0, 8, .42}, {3, 0, -2, .42}},
    {{0, 0, 0, .88}, {2, 0, -2, .10}, {0, 1, 0, .16}},
    {{3, 0, 0, .61}, {2, 0, 6, .35}, {1, 1, 4, .23}, {1, 2, -11, .08}},
    {{1, 0, 0, .79}, {2, 0, -12, .42}, {0, -1, 0, .72}, {3, 0, 5, .27}},
    {{2, 1, 0, .50}, {3, 1, 76, .33}, {2, 2, -42, .25}, {3, 2, 36, .31}},
    {{3, 2, 12, .15}, {3, 1, -81, .08}, {1, 2, 53, .08}},
    {{0, 0, -1, .55}, {0, 0, 1, .55}, {0, 1, -1, .28}, {0, 1, 1, .28}},
    {{2, 0, 1, .44}, {2, 0, -1, .44}, {3, 1, -2, .25}, {3, 1, 2, .25}},
    {{0, 0, 0, .92}, {0, -1, 0, .34}},
    {{1, 0, 0, .85}},
    {{1, -1, 0, .76}, {3, -1, 3, .31}, {1, 0, -4, .29}},
    {{1, 0, 0, .56}, {2, 1, 3, .33}, {1, 1, -5, .33}, {3, 2, 7, .12}},
    {{0, 0, -1, .45}, {2, 0, 2, .45}, {0, 0, 4, .45}, {2, 0, -1, .45}},
    {{0, 0, 0, .7}, {0, 2, 0, .31}, {0, 1, -3, .22}, {3, 1, 2, .13}},
    {{0, -2, 0, .86}, {0, -1, 1, .19}, {0, 0, -1, .05}},
    {{2, 0, -4, .36}, {1, 0, 0, .36}, {2, 1, 3, .36}, {1, 1, -1, .36}}};
static_assert(std::size(stops) == March + 1);

enum Shape {
  Snap,
  Bite,
  Glide,
  Sing,
  Horn,
  Bowed,
  Swell,
  Mist,
  Pick,
  Wood,
  Key,
  Chime,
  Gate,
  Tap,
  Drum,
  Hat,
  Tail,
  Fade,
  Breathe
};
struct Contour {
  double attack, decay, sustain, release;
  double filterAttack, filterDecay, filterSustain;
};
inline constexpr Contour contours[] = {{.003, .25, .61, .08, .001, .14, .08},
                                       {.005, .42, .78, .13, .009, .28, .21},
                                       {.014, .63, .87, .24, .015, .52, .34},
                                       {.035, .74, .85, .36, .096, .67, .49},
                                       {.023, .47, .81, .19, .07, .31, .38},
                                       {.15, .68, .87, .72, .24, .89, .59},
                                       {.49, 1.6, .79, 1.9, .91, 1.75, .67},
                                       {1.1, 2.6, .87, 3.7, 1.6, 3.4, .72},
                                       {.002, .62, .03, .26, .001, .26, .07},
                                       {.003, .33, 0, .13, .001, .105, 0},
                                       {.007, 1.4, .22, .48, .003, .47, .11},
                                       {.001, 2.7, .07, 1.3, .002, .63, .13},
                                       {.008, .21, .94, .045, .004, .15, .62},
                                       {.002, .208, .055, .06, .001, .075, .09},
                                       {.001, .48, 0, .14, .001, .059, 0},
                                       {.001, .14, 0, .066, .001, .051, .03},
                                       {.001, 2.1, 0, 1.7, .006, 1.43, .05},
                                       {.24, 3.1, .26, 2, .003, 2.7, .15},
                                       {.083, .45, .83, .28, .061, .32, .55}};
static_assert(std::size(contours) == Breathe + 1);

enum Motion {
  Plain,
  Crush,
  Bend,
  Lilt,
  Cycle,
  Flange,
  Sweep,
  Slowly,
  SoftPWM,
  FastPWM,
  Wind,
  Pressure,
  Wheel,
  Strike,
  Step,
  FM,
  Ring,
  Kick,
  Brush,
  Tin,
  Sync,
  Pan,
  Shiver,
  Choke,
  Stairs,
  Flutter,
  Strum,
  HollowSweep,
  Scan,
  Cross,
  Warble,
  Buzz
};
enum Room { Dry, Small, Slap, Dub, Wide, Tape, Dotted, Bath, Ripple, Hall };
struct Echo {
  double seconds, regen, blend, spread;
  int ping;
};
inline constexpr Echo echoes[] = {
    {.19, .1, 0, 0, 0},        {.053, .21, .13, .2, 0},
    {.108, .14, .21, -.17, 0}, {.397, .58, .31, .5, 1},
    {.022, .085, .19, .57, 0}, {.32, .37, .2, .09, 0},
    {.253, .46, .26, .5, 1},   {.59, .66, .41, .22, 1},
    {.186, .58, .32, -.34, 1}, {.083, .58, .29, .73, 1}};
static_assert(std::size(echoes) == Hall + 1);

// Each phrase is original. -25 is a rest. Ties and ratchets are bit masks.
struct Phrase {
  int bpm;
  double duty;
  int notes[8];
  int ties, repeats;
};
inline constexpr Phrase phrases[] = {
    {107, .59, {0, 12, 7, 0, -25, 3, 7, 10}, 1, 32},
    {126, .43, {0, -25, 0, 3, 0, 12, 10, 7}, 8, 4},
    {93, .72, {0, 7, 14, 15, 12, 10, -25, 3}, 4, 1},
    {132, .33, {0, 12, 0, 7, 0, 10, 12, -25}, 32, 8},
    {118, .62, {0, -12, 7, 4, 12, 11, 7, 2}, 16, 0},
    {134, .82, {0, -25, 3, 2, 7, 12, 10, -5}, 4, 64},
    {82, .77, {0, 0, 7, 12, -25, 19, 14, 12}, 2, 128},
    {150, .29, {0, 7, 3, 0, -25, 2, 0, 12}, 0, 68},
    {112, .71, {0, 7, 12, 4, 2, 7, 4, 12}, 0, 0},
    {122, .54, {0, 0, -25, 12, 7, 0, 3, -25}, 8, 64},
    {97, .66, {0, 12, 19, 12, 14, 19, 10, 7}, 5, 0},
    {128, .41, {0, 2, 3, 7, -25, 12, 15, 14}, 32, 2}};
struct Sound {
  const char *name;
  Colour source;
  Shape contourType;
  double hz;
  int resonance;
  double sweep;
  Motion motion;
  Room room;
  int phrase = 0; // sequence/arp index only
};
struct Group {
  const char *category, *reference, *tip;
  Sound sounds[4];
};

inline Patch make(const Group &group, int slot) {
  const auto &s = group.sounds[slot];
  std::string_view kind(group.category);
  Patch p;
  auto &v = p.value;
  for (int i = 0; i < 4; ++i) {
    auto stop = stops[s.source][i];
    int k = wave1 + 4 * i;
    v[k] = stop.shape;
    v[k + 1] = stop.octave;
    v[k + 2] = stop.cents;
    v[k + 3] = stop.gain;
  }
  auto a = contours[s.contourType];
  v[aAttack] = a.attack;
  v[aDecay] = a.decay;
  v[aSustain] = a.sustain;
  v[aRelease] = a.release;
  v[fAttack] = a.filterAttack;
  v[fDecay] = a.filterDecay;
  v[fSustain] = a.filterSustain;
  v[fRelease] = a.release * .86;
  v[cutoff] = s.hz;
  v[res1] = v[res2] = s.resonance * .01;
  v[contour] = s.sweep;
  v[tracking] = kind == "Bass" ? .37 : .72;
  v[spacing] = 0;
  v[retrig] = 1;
  v[volume] = .50;
  if (kind == "Keys" || kind == "Paraphonic" || kind == "Pad" ||
      kind == "Brass") {
    v[voices] =
        s.source == Organ || s.source == Rotor || s.source == March ? 1 : 2;
    v[spacing] = .18;
  }
  if (kind == "Pad" || s.contourType == Glide || s.contourType == Bowed)
    v[retrig] = 0;
  if (s.contourType == Glide)
    v[glide] = .054;
  if (kind == "Drone") {
    v[ampMode] = 2;
    v[volume] = .29;
  }
  if (kind == "Sequence" || kind == "Arpeggio") {
    const auto &phrase = phrases[s.phrase];
    v[mode] = kind == "Sequence" ? 2 : 1;
    v[tempo] = phrase.bpm;
    v[gate] = phrase.duty;
    if (v[mode] == 2) {
      for (int i = 0; i < 8; ++i)
        v[step1 + i] = phrase.notes[i];
      v[ties1] = phrase.ties;
      v[ratchets1] = phrase.repeats;
    } else {
      v[direction] = s.phrase % 3;
      v[arpOct] = 1 + (s.phrase / 3) % 3;
    }
  }
  auto echo = echoes[s.room];
  v[time] = echo.seconds;
  v[feedback] = echo.regen;
  v[mix] = echo.blend;
  v[spread] = echo.spread;
  v[ping] = echo.ping;
  // Port names, not panel coordinates. The engine uses 1-based output IDs.
  auto route = [&](std::string_view source, double gain, std::string_view dest,
                   std::string_view dest2 = "") {
    for (int i = 0; i < sources; ++i)
      if (source == outputs[i])
        p.wires[19] = i + 1;
    v[atten1] = gain;
    for (int i = 0; i < targets; ++i)
      if (dest == inputs[i] || dest2 == inputs[i])
        p.wires[i] = 20;
  };
  switch (s.motion) {
  case Plain:
    break;
  case Crush:
    v[drive] = 2.47;
    v[volume] = .43;
    break;
  case Bend:
    v[glide] = .12;
    v[retrig] = 0;
    v[drive] = 1.42;
    break;
  case Lilt:
    v[rate] = 5.08;
    v[vibrato] = .103;
    break;
  case Cycle:
    v[rate] = .36;
    v[modDepth] = .59;
    v[spacing] = .47;
    break;
  case Flange:
    v[auxRate] = .29;
    route("Aux", .015, "Time2");
    break;
  case Sweep:
    v[rate] = 1.93;
    v[modDepth] = 1.26;
    v[lfoShape] = 1;
    break;
  case Slowly:
    v[rate] = .085;
    v[modDepth] = 1.7;
    v[spacing] = -.71;
    break;
  case SoftPWM:
    v[rate] = .24;
    v[pwm] = .14;
    v[spacing] = .32;
    break;
  case FastPWM:
    v[rate] = 3.2;
    v[pwm] = .24;
    break;
  case Wind:
    v[rate] = 5.4;
    v[noise] = .081;
    v[vibrato] = .069;
    break;
  case Pressure:
    route("Pressure", .42, "Cut1", "Cut2");
    v[rate] = 5.2;
    break;
  case Wheel:
    route("Wheel", .31, "Cut1", "Cut2");
    v[rate] = 4.8;
    break;
  case Strike:
    route("Velocity", .28, "EnvAmt");
    v[velocity] = .91;
    break;
  case Step:
    route("Hold", .29, "Cut1", "Cut2");
    v[rate] = 6.21;
    break;
  case FM:
    route("VCO2", .28, "FM1");
    v[level2] = 0;
    break;
  case Ring:
    route("VCO3", .67, "FM1", "FM2");
    v[level3] = 0;
    break;
  case Kick:
    route("FilterEG", .38, "Pitch1", "Pitch2");
    v[noise] = .035;
    break;
  case Brush:
    v[noise] = .51;
    v[drive] = 1.44;
    break;
  case Tin:
    v[noise] = .35;
    v[topology] = 1;
    v[spacing] = 1.72;
    break;
  case Sync:
    v[sync] = 1;
    route("FilterEG", .35, "Pitch2", "Pitch3");
    break;
  case Pan:
    v[auxRate] = .61;
    route("Aux", -.18, "Cut2");
    v[spacing] = .43;
    break;
  case Shiver:
    v[rate] = 6.3;
    v[vibrato] = .14;
    v[pitchAssign] = 0;
    v[pwm] = .08;
    break;
  case Choke:
    v[topology] = 0;
    v[spacing] = 1.64;
    v[modDepth] = .24;
    v[rate] = 1.4;
    break;
  case Stairs:
    v[lfoShape] = 5;
    v[modDepth] = 1.88;
    v[rate] = .65;
    break;
  case Flutter:
    v[rate] = 7.4;
    v[modDepth] = .38;
    v[pwm] = .067;
    break;
  case Strum:
    route("FilterEG", .018, "Pitch1", "Pitch2");
    v[noise] = .043;
    break;
  case HollowSweep:
    v[rate] = .175;
    v[pwm] = .22;
    v[modDepth] = .93;
    break;
  case Scan:
    route("Hold", .47, "PWM1", "PWM2");
    v[rate] = 3.85;
    break;
  case Cross:
    route("VCO1", .22, "FM2", "FM3");
    break;
  case Warble:
    v[auxRate] = .48;
    route("Aux", .005, "Time1", "Time2");
    break;
  case Buzz:
    v[rate] = .29;
    v[modDepth] = .45;
    v[drive] = 1.92;
    v[noise] = .021;
    break;
  }
  return p;
}
} // namespace lab::voiceset
