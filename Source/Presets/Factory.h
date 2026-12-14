#pragma once
#include "Voices.h"
namespace lab::voiceset {
// Sound / stops / articulation / cutoff Hz / resonance % / envelope octaves /
// movement / echo / phrase
// clang-format off
inline constexpr Group factory[] = {
  {"Bass","","Start in the second octave. Leave space for the filter to close.",{
    {"Molten Core",Sub,Bite,241,14,1.8,Crush,Dry},
    {"Crosswalk",Growl,Snap,178,48,4.3,Strike,Small},
    {"Blue Rubber",Round,Glide,197,26,2.4,Bend,Dry},
    {"Below Deck",Thunder,Gate,185,9,1.9,Plain,Dry}}},
  {"Bass","","Try short syncopations followed by a long note.",{
    {"Circuit Funk",Reed,Snap,321,49,3.7,FastPWM,Dry},
    {"Roundabout",Dirt,Bite,247,31,2.8,SoftPWM,Slap},
    {"Short Fuse",Nasal,Tap,404,38,4.1,Strike,Small},
    {"Night Freight",Viola,Gate,290,22,1.3,Crush,Dry}}},
  {"Bass","","Hold a note and move the wheel to add vibrato.",{
    {"Ink Tank",Sub,Glide,184,12,1.6,Wheel,Small},
    {"Hydraulic",Dirt,Bite,361,59,3.4,Sync,Dry},
    {"Magma Slide",Growl,Glide,205,29,2.7,Bend,Wide},
    {"Boot Print",Bow,Snap,360,43,2.9,Crush,Dry}}},
  {"Bass","","Try the lowest register with a steady pulse.",{
    {"Pylon",Twin,Bite,440,74,2.8,Sweep,Dry},
    {"Concrete Tide",Viola,Gate,316,18,1.7,HollowSweep,Wide},
    {"Undercurrent",Sub,Sing,212,32,1.1,Pan,Tape},
    {"Brass Knuckle",Growl,Snap,198,46,4.4,Cross,Small}}},
  {"Lead","","Play legato lines and alternate the length of each phrase.",{
    {"Coastline",Twin,Sing,1390,17,1.6,Lilt,Tape},
    {"Soft Focus",Flute,Glide,1150,16,1.9,Wind,Hall},
    {"Canyon Call",Bow,Glide,1940,26,1.2,Bend,Dub},
    {"Fire Escape",Upper,Bite,1660,32,2.4,Crush,Slap}}},
  {"Lead","","Use quick octaves or hold a long, bright note.",{
    {"Overdrive",Dirt,Gate,1980,18,1.5,Crush,Small},
    {"Chrome Arrow",Steel,Bite,1520,37,2.8,Sync,Wide},
    {"Carbon Copy",Solo,Sing,2450,14,1.3,Flange,Wide},
    {"Lift Off",Stack,Horn,780,35,3.9,Sync,Dotted}}},
  {"Lead","","Play above middle C and let the echoes fill the pauses.",{
    {"Cobalt",Nasal,Sing,1130,41,1.8,SoftPWM,Slap},
    {"Heat Mirage",Reed,Glide,760,28,2.7,Shiver,Dub},
    {"Skyline",Pipe,Bite,1740,13,1.2,Lilt,Ripple},
    {"Open Circuit",Spark,Sing,960,21,2.1,Pressure,Bath}}},
  {"Keys","","Strike a chord, then release early for the stereo tail.",{
    {"Transit Keys",Muted,Key,740,21,2.6,Strike,Tape},
    {"Sugar Glass",Glass,Chime,1240,31,1.7,Flange,Hall},
    {"Night School",Organ,Key,630,27,2.2,Cycle,Wide},
    {"Frosted Ivory",Strings,Key,1060,26,3.4,Warble,Slap}}},
  {"Keys","","Use alternating hands. Shared envelopes articulate the chords.",{
    {"Stairwell",Choir,Wood,790,28,3.1,SoftPWM,Dotted},
    {"Pink Arcade",Hollow,Gate,1540,14,1.8,FastPWM,Wide},
    {"Paper Lanterns",Rotor,Pick,680,19,2.4,Wheel,Tape},
    {"Parlor",March,Bite,1220,25,1.9,Strike,Small}}},
  {"Brass","","Play staccato chords with emphasis on the first beat.",{
    {"Parade Route",March,Horn,1390,23,2.2,Plain,Small},
    {"Street Horns",Stack,Bite,920,34,3.3,Crush,Slap},
    {"Tilt Shift",Strings,Gate,1810,22,1.4,SoftPWM,Wide},
    {"Copper Bell",High,Horn,1570,17,1.8,Lilt,Tape}}},
  {"Brass","","Hold wide voicings for a slow opening of the filter.",{
    {"Harbor Lights",Stack,Bowed,680,23,3.1,Pressure,Hall},
    {"Airship",March,Swell,490,32,3.2,Cycle,Dub},
    {"Glass Trumpets",Choir,Sing,1140,21,2.6,Wind,Wide},
    {"Fog Signal",Rotor,Breathe,790,35,2.3,Buzz,Tape}}},
  {"Pad","","Let a chord sustain through at least one LFO cycle.",{
    {"Sun Dogs",Strings,Swell,625,26,2.7,HollowSweep,Wide},
    {"Slow Current",Hollow,Mist,860,29,1.5,Pan,Bath},
    {"April Ice",Glass,Fade,1900,41,-1.2,Warble,Dub},
    {"Aerial",High,Swell,1420,23,1.7,Flange,Hall}}},
  {"Pad","","Pressure and wheel gestures change the tone of sustained chords.",{
    {"First Snow",Choir,Mist,890,17,1.9,Pressure,Tape},
    {"Velvet Screen",Muted,Bowed,620,22,2.4,Wheel,Wide},
    {"Swallowtail",Stack,Swell,1770,32,-1.1,Lilt,Hall},
    {"Lantern Sky",March,Mist,561,27,2.7,Slowly,Bath}}},
  {"Pad","","Leave a full bar between chord changes.",{
    {"Northern Rain",Strings,Fade,1570,39,-1.45,Step,Ripple},
    {"Ocean Glass",Glass,Mist,1150,43,1.4,Cycle,Hall},
    {"Tide Pools",Hollow,Swell,420,29,2.3,SoftPWM,Dotted},
    {"Magnetic Field",Stack,Mist,695,22,2.4,Warble,Bath}}},
  {"Pluck","","Accent the downbeat and let the delay answer.",{
    {"Raindrop",Pipe,Wood,850,57,3.7,Strike,Dub},
    {"Tack Wire",Steel,Pick,1520,27,2.2,Strum,Slap},
    {"Paper Clip",Spark,Tap,1320,39,2.9,FM,Dotted},
    {"Wicker",Reed,Wood,790,31,3.1,SoftPWM,Small}}},
  {"Pluck","","Try broken chords from the middle to high register.",{
    {"Wet Stone",Bell,Pick,1010,29,2.5,Ring,Ripple},
    {"Pinwheel",Upper,Tap,720,45,3.5,Sync,Tape},
    {"Amber Drop",Round,Pick,570,53,3.3,Plain,Hall},
    {"Birdsong",Nasal,Wood,1650,42,2.7,Shiver,Dotted}}},
  {"Paraphonic","","Add one note at a time to a held chord.",{
    {"Antiphon",Strings,Bowed,810,24,2.1,Pan,Wide},
    {"Chalk Lines",Muted,Bite,980,33,2.4,Strike,Small},
    {"Water Tower",Stack,Chime,680,27,2.7,Warble,Dub},
    {"Four Seasons",Hollow,Sing,1260,20,1.7,HollowSweep,Hall}}},
  {"Paraphonic","","Try two-note inversions then a wide chord.",{
    {"Glass Balcony",Glass,Key,940,25,1.4,Flange,Wide},
    {"Double Loom",Rotor,Sing,860,32,2.9,FastPWM,Tape},
    {"Two Rivers",Organ,Gate,1720,19,1.1,Shiver,Small},
    {"Chorus Line",Choir,Bowed,1020,21,2.8,Pressure,Ripple}}},
  {"Sequence","","Sustain a bass note. Try shifting the root by a fourth.",{
    {"Train Yard",Dirt,Snap,277,53,3.7,Crush,Small,0},
    {"Lime Circuit",Solo,Bite,339,82,4.4,Strike,Dry,1},
    {"Underpass",Sub,Gate,366,35,2.3,SoftPWM,Tape,2},
    {"Matchbox",Reed,Tap,492,61,3.6,Scan,Slap,3}}},
  {"Sequence","","Transpose with single keys. Listen for ties and repeated steps.",{
    {"Rooftop Run",Twin,Pick,730,34,2.7,Pan,Dotted,4},
    {"Tunnel Light",Growl,Bite,287,46,3.9,Sync,Wide,5},
    {"Radar Rain",Spark,Wood,1120,35,2.7,FM,Dub,6},
    {"Roller Rink",Hollow,Tap,595,47,3.1,FastPWM,Tape,7}}},
  {"Arpeggio","","Hold three or more notes and change their order.",{
    {"Neon Steps",Bow,Snap,850,32,2.4,Wheel,Wide,0},
    {"Hourglass",Pipe,Wood,1190,23,2.7,Plain,Dotted,1},
    {"Rooftop Birds",Steel,Tap,1730,41,3.1,Shiver,Dub,2},
    {"Turnstile",Reed,Gate,732,29,1.7,Scan,Small,3}}},
  {"Arpeggio","","Use Hold to keep the pattern playing while changing cutoff.",{
    {"Copper Rain",Nasal,Pick,1110,31,3.5,HollowSweep,Ripple,4},
    {"Pinball",Bell,Tap,1180,29,3.2,Ring,Slap,5},
    {"Satellites",Glass,Pick,1650,41,2.7,Flange,Hall,6},
    {"Mirror Chase",Stack,Snap,940,42,3.1,Cycle,Dotted,7}}},
  {"Drone","","Free running. Lower monitor volume before selecting.",{
    {"Distant Reef",Viola,Swell,427,36,1.8,Slowly,Bath},
    {"Beacon",Twin,Sing,614,31,2.1,Pan,Dub},
    {"Granite",Dirt,Bowed,265,27,1.4,Crush,Wide},
    {"Coal Seam",Growl,Mist,176,38,2.7,Buzz,Tape}}},
  {"Drone","","Free running. Play keys to transpose the texture.",{
    {"Polar Night",Hollow,Fade,530,33,2.6,HollowSweep,Ripple},
    {"Space Debris",Spark,Bowed,1050,48,1.4,Step,Bath},
    {"Humming Wires",Metal,Swell,760,29,2.3,Warble,Hall},
    {"Salt Flats",Strings,Mist,1390,42,-1.2,SoftPWM,Dub}}},
  {"FX","","Tap a short note and let the echoes fade.",{
    {"Glass Impact",Metal,Drum,1170,37,3.7,Ring,Hall},
    {"Static Bloom",Hiss,Fade,2900,27,-2.1,Tin,Bath},
    {"Bottle Rocket",Bow,Tail,420,59,4.6,Kick,Dub},
    {"Game Over",Steel,Tail,820,32,3.8,Stairs,Dotted}}},
  {"FX","","Hold a key for evolving tones. Listen in stereo.",{
    {"Pulsar",Nasal,Fade,1270,51,2.7,Scan,Ripple},
    {"Transformer",Growl,Sing,730,43,1.9,Cross,Wide},
    {"Green Laser",High,Chime,2490,67,-2.6,Sync,Dub},
    {"White Water",Hiss,Swell,2210,36,1.6,Brush,Hall}}},
  {"Experimental","","Explore audio-rate modulation with Attenuator 1.",{
    {"Alloy",Steel,Key,1970,24,2.2,FM,Dotted},
    {"Cold Forge",Metal,Pick,1760,28,2.9,Cross,Slap},
    {"Iron Filings",Bell,Chime,1810,17,2.7,Ring,Hall},
    {"Hot Wire",Rotor,Gate,1140,23,2.5,FM,Wide}}},
  {"Experimental","","Explore the motion of the filter on held notes.",{
    {"Voice Box",Reed,Breathe,451,54,1.7,Choke,Wide},
    {"Moth",Choir,Swell,580,46,2.9,Flutter,Tape},
    {"Binary Cloud",Muted,Sing,1020,41,2.4,Step,Ripple},
    {"Ramp Test",Upper,Tail,1690,33,-1.5,Stairs,Small}}},
  {"Experimental","","Change the delay spacing slowly while you play.",{
    {"Tunnel Choir",Strings,Bowed,871,27,3.1,Warble,Bath},
    {"Heat Map",Hollow,Pick,1310,38,2.8,Flange,Ripple},
    {"Soft Collision",Round,Tail,730,48,2.7,Pan,Hall},
    {"Open Water",Organ,Swell,1680,17,-1.2,Slowly,Dub}}}
};
// clang-format on
static_assert(std::size(factory) == 29);
} // namespace lab::voiceset
