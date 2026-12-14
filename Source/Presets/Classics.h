#pragma once
#include "Studies.h"

namespace lab {
// Original patches. These are performance references, not transcriptions.
struct Classic {
  const char *title;
  const char *category;
  const char *artist;
  const char *tip;
};
inline constexpr Classic originals[] = {
    {"Flash Light", "Bass", "Parliament",
     "Three layers, a square sub and a sliding attack. Play single notes "
     "around C2."},
    {"Chameleon", "Bass", "Herbie Hancock",
     "Short filter snap over a hollow pulse. Leave a gap between low notes."},
    {"Jump", "Brass", "Van Halen",
     "Bright detuned saws with a short swell. Strike a three or four note "
     "chord together."},
    {"Blade Runner", "Pad", "Vangelis",
     "Long brass swell with stereo echoes. Channel pressure opens both filter "
     "paths."},
    {"Acid Tracks", "Sequence", "Phuture",
     "Hold one low note. Sweep cutoff against the resonant decay. The pattern "
     "is original."},
    {"Thriller", "Keys", "Michael Jackson",
     "Tight octave stabs with a brief, bright attack. Play clipped chords."},
    {"Take On Me", "Pad", "a-ha",
     "Backing pad with slowly moving pulses and a wide delay. Sustain an open "
     "chord."},
    {"Everything in Its Right Place", "Keys", "Radiohead",
     "Dark rounded keys. Hold close voicings and let the releases overlap."},
    {"I Can't Go for That", "Bass", "Hall & Oates",
     "Soft sub under a restrained pulse. Play short, syncopated notes low on "
     "the keyboard."},
    {"Axel F", "Lead", "Harold Faltermeyer",
     "Bright solo with a pulsed octave and a short slap. Use the wheel for "
     "vibrato."},
    {"Popcorn", "Lead", "Hot Butter",
     "A very short triangle and a resonant chirp. Play staccato above C4."},
    {"Reid Trumpet", "Brass", "Gordon Reid / Synth Secrets",
     "Single saw at 4 ft. Hold a note to hear the slow increase in "
     "brightness."}};
inline constexpr auto classics = [] {
  std::array<Classic, 128> bank{};
  int i = 0;
  for (auto &sound : originals)
    bank[i++] = sound;
  for (auto &set : voiceset::studies)
    for (auto &sound : set.sounds)
      bank[i++] = {sound.name, set.category, set.reference, set.tip};
  return bank;
}();
static_assert(std::size(originals) + 4 * std::size(voiceset::studies) ==
              classics.size());
inline Patch classic(int index) {
  if (index < 0 || index >= int(classics.size()))
    return {};
  if (index >= int(std::size(originals))) {
    auto i = index - int(std::size(originals));
    return voiceset::make(voiceset::studies[i / 4], i % 4);
  }

  Patch p;
  auto &v = p.value;
  auto osc = [&](int n, int shape, int octave, double cents, double gain) {
    int i = wave1 + n * 4;
    v[i] = shape;
    v[i + 1] = octave;
    v[i + 2] = cents;
    v[i + 3] = gain;
  };
  auto filter = [&](double hz, double res, double depth, double a, double d,
                    double s) {
    v[cutoff] = hz;
    v[res1] = v[res2] = res;
    v[contour] = depth;
    v[fAttack] = a;
    v[fDecay] = d;
    v[fSustain] = s;
  };
  auto amp = [&](double a, double d, double s, double r) {
    v[aAttack] = a;
    v[aDecay] = d;
    v[aSustain] = s;
    v[aRelease] = r;
    v[fRelease] = r;
  };
  auto echo = [&](double seconds, double regeneration, double wet,
                  double width) {
    v[time] = seconds;
    v[feedback] = regeneration;
    v[mix] = wet;
    v[spread] = width;
  };
  v[level2] = v[level3] = v[level4] = 0;
  v[spacing] = v[mix] = 0;
  v[retrig] = 1;
  v[tracking] = .5;
  switch (index) {
  case 0:
    osc(0, 1, 0, 0, .75);
    osc(1, 1, 0, -7, .5);
    osc(2, 2, -1, 2, .64);
    v[drive] = 1.65;
    v[glide] = .043;
    v[retrig] = 0;
    filter(380, .31, 2.55, .007, .29, .23);
    amp(.006, .43, .81, .14);
    break;
  case 1:
    osc(0, 2, 0, 0, .73);
    osc(1, 1, 0, 3, .27);
    v[pwm] = .055;
    v[rate] = 2.2;
    filter(205, .58, 3.9, .003, .34, .12);
    amp(.002, .3, .65, .075);
    break;
  case 2:
    v[voices] = 2;
    for (int i = 0; i < 4; i++)
      osc(i, 1, 0, i * 5 - 7, .48);
    filter(1180, .14, 2.65, .038, .46, .49);
    amp(.018, .7, .78, .26);
    v[spacing] = .24;
    echo(.024, .09, .14, .26);
    break;
  case 3:
    v[voices] = 2;
    v[retrig] = 0;
    for (int i = 0; i < 4; i++)
      osc(i, i == 2 ? 2 : 1, 0, i * 6 - 10, .54);
    filter(365, .23, 3.2, 1.6, 2.9, .74);
    amp(.7, 2.2, .88, 4.7);
    v[rate] = .17;
    v[pwm] = .22;
    v[spacing] = .45;
    v[ping] = 1;
    echo(.48, .61, .38, .43);
    // Pressure (0-5 V) through attenuator 1 into both cutoff inputs.
    p.wires[19] = 5;
    p.wires[13] = p.wires[14] = 20;
    v[atten1] = .31;
    break;
  case 4:
    osc(0, 1, 0, 0, .94);
    v[mode] = 2;
    v[tempo] = 123;
    v[gate] = .54;
    v[drive] = 1.9;
    v[glide] = .012;
    v[tracking] = .88;
    filter(275, .89, 4.2, .002, .31, .02);
    amp(.002, .23, .62, .065);
    {
      constexpr int pattern[] = {0, 12, -25, 7, 0, 3, 10, -5};
      for (int i = 0; i < 8; i++)
        v[step1 + i] = pattern[i];
    }
    break;
  case 5:
    v[voices] = 1;
    osc(0, 1, 0, 0, .61);
    osc(1, 1, 0, 5, .61);
    osc(2, 2, 1, -7, .3);
    osc(3, 2, 1, -4, .3);
    filter(735, .21, 3.6, .014, .31, .23);
    amp(.005, .27, .49, .28);
    echo(.115, .16, .14, .28);
    break;
  case 6:
    v[voices] = 2;
    v[retrig] = 0;
    for (int i = 0; i < 4; i++)
      osc(i, 2, 0, 7 - i * 5, .4);
    v[rate] = .32;
    v[pwm] = .28;
    v[spacing] = .52;
    filter(850, .18, 1.75, .46, 1.8, .72);
    amp(.25, 1.4, .8, 1.9);
    echo(.31, .32, .29, .36);
    break;
  case 7:
    v[voices] = 2;
    for (int i = 0; i < 4; i++)
      osc(i, i % 2 ? 0 : 2, 0, i - 2, .43);
    v[tracking] = .92;
    v[spacing] = -.19;
    filter(530, .18, 1.2, .022, .76, .27);
    amp(.035, .82, .64, .87);
    echo(.22, .18, .13, .13);
    break;
  case 8:
    osc(0, 0, -1, 0, .84);
    osc(1, 2, 0, -3, .37);
    filter(290, .15, 1.8, .014, .25, .2);
    amp(.012, .33, .4, .088);
    break;
  case 9:
    osc(0, 1, 0, -4, .73);
    osc(1, 2, 0, 4, .47);
    osc(2, 3, 1, 0, .19);
    v[glide] = .018;
    v[rate] = 5.4;
    v[pwm] = .07;
    filter(930, .37, 2.8, .008, .41, .4);
    amp(.004, .3, .75, .16);
    echo(.134, .24, .18, .16);
    break;
  case 10:
    osc(0, 0, 0, 0, .86);
    osc(1, 2, 1, 0, .16);
    v[tracking] = 1;
    filter(620, .77, 2.7, .001, .108, .04);
    amp(.002, .19, 0, .09);
    echo(.092, .19, .12, .45);
    break;
  case 11:
    osc(0, 1, 1, 0, .85);
    v[tracking] = 1;
    filter(760, .2, 3.6, .6, .8, .5);
    amp(.1, .1, 1, .004);
    break;
  }
  return p;
}
} // namespace lab
