#pragma once
#include "Voices.h"
namespace lab::voiceset {
// Reference numbers identify the synthesis technique, not a claim of fidelity
// to a particular recording or a transcription of third-party patch settings.
// clang-format off
inline constexpr Group studies[] = {
  {"Bass","Synth Secrets 18","Alternate overlapping and separated notes to hear the priority and glide.",{
    {"Legato Sub",Sub,Glide,213,15,1.9,Bend,Dry},
    {"Priority Bass",Solo,Bite,307,39,3.7,Crush,Small},
    {"Portamento Funk",Twin,Glide,419,51,2.7,Plain,Slap},
    {"Last Note Bass",Viola,Snap,190,27,4.2,Strike,Dry}}},
  {"Bass","Synth Secrets 10","Try low syncopated lines. Hold a long note to hear the modulation.",{
    {"Pulse Bass",Reed,Bite,351,32,2.9,SoftPWM,Dry},
    {"Rubber Octaves",Growl,Gate,233,19,1.8,FastPWM,Small},
    {"Wah Funk",Dirt,Snap,382,55,3.1,Sweep,Slap},
    {"Sweep Bass",Bow,Sing,432,39,1.5,Wheel,Wide}}},
  {"Bass","Synth Secrets 14","Compare the octave layers with the individual oscillator levels.",{
    {"Organ Pedals",Thunder,Bite,260,9,1.7,Crush,Small},
    {"Double Stop",Round,Gate,330,17,1.3,Plain,Dry},
    {"Deep Register",Pipe,Sing,383,21,1.5,Cycle,Tape},
    {"Four Foot Bass",Organ,Snap,471,31,2.4,Strike,Dry}}},
  {"Lead","Synth Secrets 18","Try a connected phrase, then accent with a detached note.",{
    {"Prog Portamento",Twin,Glide,1720,21,1.6,Bend,Tape},
    {"Monosynth Solo",Upper,Sing,1320,29,2.7,Wheel,Slap},
    {"Ribbon Lead",Solo,Glide,2750,16,1.1,Lilt,Hall},
    {"Square Solo",Reed,Gate,1510,22,1.5,Bend,Small}}},
  {"Lead","Synth Secrets 51","Shape held notes with the wheel and finger pressure.",{
    {"Theremin",Flute,Glide,1870,9,1.2,Bend,Hall},
    {"Singing Reed",Nasal,Breathe,1230,31,2.2,Pressure,Tape},
    {"Slide Trombone",Viola,Glide,510,21,3.2,Bend,Wide},
    {"Steel Vibrato",Steel,Glide,1500,23,2.8,Lilt,Dotted}}},
  {"Lead","Synth Secrets 12-13","Adjust the attenuator for sidebands from audio-rate linear FM.",{
    {"Electric Reed",Reed,Sing,1160,27,2.1,FM,Tape},
    {"Fusion Lead",Dirt,Glide,1730,19,1.4,Cross,Wide},
    {"Brass FM",Upper,Horn,1230,23,2.9,Ring,Slap},
    {"Glass Harmonics",Bell,Bite,2580,16,1.7,FM,Hall}}},
  {"Lead","Synth Secrets 25-27","Compare harmonic growth during soft attacks and short stabs.",{
    {"Muted Cornet",Solo,Horn,615,31,3.2,Wind,Small},
    {"Orchestral Horn",Bow,Bowed,380,19,3.9,Lilt,Hall},
    {"Trumpet Section",Twin,Horn,840,25,3.8,Strike,Wide},
    {"Tuba",Viola,Breathe,290,21,2.4,Wind,Small}}},
  {"Brass","Synth Secrets 27","Play short chords followed by a sustained final chord.",{
    {"Synth Fanfare",High,Bite,1880,22,2.9,Strike,Wide},
    {"Pulse Brass",Hollow,Horn,940,28,2.7,SoftPWM,Small},
    {"Arena Horns",March,Sing,1330,14,2.5,Crush,Hall},
    {"Resonant Brass",Strings,Horn,695,48,3.7,Pressure,Tape}}},
  {"Lead","Synth Secrets 24","Separate low and high registers with small pauses for the breath.",{
    {"Chalumeau",Reed,Breathe,730,24,1.6,Wind,Small},
    {"Bassoon",Viola,Bite,580,39,2.7,Lilt,Hall},
    {"Double Reed",Nasal,Sing,1090,37,1.8,Shiver,Small},
    {"English Horn",Steel,Breathe,860,29,2.1,Wind,Wide}}},
  {"Lead","Synth Secrets 52-54","Use short breath attacks for pipes and high soft notes for flutes.",{
    {"Pan Pipes",Flute,Key,1780,13,1.3,Wind,Slap},
    {"Concert Flute",Flute,Breathe,1910,18,1.6,Lilt,Hall},
    {"Bamboo Breath",Pipe,Breathe,1230,26,1.4,Wind,Dub},
    {"Recorder",Reed,Sing,1460,17,1.2,Wind,Small}}},
  {"Pad","Synth Secrets 46","Sustain an open chord to hear the beating between oscillators.",{
    {"Vintage Ensemble",Stack,Swell,1570,14,1.6,Flange,Wide},
    {"Orchestra Swell",Strings,Mist,830,18,2.4,Shiver,Hall},
    {"String Section",High,Bowed,1710,21,1.7,Warble,Wide},
    {"Mellow Strings",Muted,Swell,915,16,1.2,Cycle,Tape}}},
  {"Lead","Synth Secrets 48-51","Use legato phrasing with a gradual increase in vibrato.",{
    {"Solo Cello",Viola,Bowed,647,21,2.4,Shiver,Hall},
    {"Rosin",Bow,Breathe,1060,19,2.1,Wind,Small},
    {"Fiddle",Twin,Sing,2150,21,1.7,Lilt,Wide},
    {"Double Bass",Growl,Bowed,396,24,1.8,Shiver,Small}}},
  {"Keys","Synth Secrets 42-45","Vary velocity to change the attack of the shared filter.",{
    {"Parlor Piano",Glass,Key,1180,18,2.3,Strike,Small},
    {"Honky Tonk",Stack,Key,830,22,3.2,Strike,Slap},
    {"Stage Grand",Muted,Chime,745,18,3.7,Strike,Hall},
    {"Upright",Organ,Key,684,26,2.8,Strum,Small}}},
  {"Keys","Synth Secrets 43-45","Listen for short, octave-rich attacks and a slowly fading body.",{
    {"Electric Tines",Organ,Chime,981,21,3.1,Warble,Wide},
    {"Worn Felt",Muted,Key,549,29,2.8,Plain,Dry},
    {"Harpsichord",Choir,Pick,1910,19,1.6,Strum,Small},
    {"Octave Piano",March,Key,960,25,3.5,Strike,Tape}}},
  {"Keys","Synth Secrets 55-57","Play two notes. Adjust the upper pair of levels like octave drawbars.",{
    {"Jazz Drawbars",Organ,Gate,3210,13,.75,Lilt,Wide},
    {"Church Organ",Rotor,Gate,2210,18,.94,Plain,Hall},
    {"Rock Organ",Rotor,Bite,1490,23,1.9,Crush,Small},
    {"Tremulant",Organ,Gate,1570,21,1.1,Flutter,Tape}}},
  {"Paraphonic","Synth Secrets 19","Sustain a lower note while moving the upper voice.",{
    {"Dual Saw Octaves",March,Horn,1160,27,2.1,Cycle,Small},
    {"Double Manual",Organ,Sing,1740,15,1.1,Pan,Hall},
    {"Two Reeds",Rotor,Breathe,1020,29,1.7,SoftPWM,Wide},
    {"Split Register",March,Bowed,840,23,2.6,Shiver,Dub}}},
  {"Pluck","Synth Secrets 28-30","Play as a picked instrument with rests to damp each note.",{
    {"Nylon Guitar",Pipe,Pick,710,19,3.2,Strum,Small},
    {"Steel String",Steel,Pick,1180,23,3.6,Strum,Wide},
    {"Pizzicato",Viola,Wood,590,34,3.2,Strike,Dry},
    {"Mandolin",Upper,Pick,1490,16,2.9,Strum,Dotted}}},
  {"Pluck","Synth Secrets 40","Let the partials decay. Vary attenuator 1 on the first two patches.",{
    {"Tubular Bells",Bell,Chime,1780,21,3.1,FM,Hall},
    {"Temple Chime",Spark,Tail,2390,14,2.6,Ring,Tape},
    {"Celesta",Pipe,Chime,1640,28,2.3,Strike,Small},
    {"Handbells",Bell,Pick,2140,26,2.7,Plain,Wide}}},
  {"Pad","Synth Secrets 47","Hold long chords while trimming pulse width depth.",{
    {"String Machine",Hollow,Bowed,1470,16,1.7,SoftPWM,Wide},
    {"PWM Choir",Choir,Swell,754,28,1.9,HollowSweep,Hall},
    {"Silk Strings",Strings,Swell,1190,17,1.8,SoftPWM,Tape},
    {"Low Ensemble",Rotor,Mist,671,23,2.7,HollowSweep,Bath}}},
  {"Pad","Synth Secrets 61-62","Compare the stereo image with the delay mix turned down.",{
    {"Tape Orchestra",Stack,Bowed,1030,25,1.7,Warble,Hall},
    {"Analog Chorus",Strings,Sing,1420,21,1.2,Flange,Wide},
    {"Echo Chamber",Glass,Swell,1130,19,2.1,Pan,Dub},
    {"String Halo",High,Fade,1910,28,-1.5,Flange,Bath}}},
  {"FX","Synth Secrets 33-34","Play around C4. The filter envelope sweeps the low oscillator pitch.",{
    {"Boom Kick",Thunder,Drum,315,17,3.5,Kick,Dry},
    {"Disco Kick",Round,Drum,268,37,4.1,Kick,Small},
    {"Click Kick",Sub,Tap,416,23,3.9,Kick,Dry},
    {"Electro Tom",Pipe,Drum,542,43,2.8,Kick,Hall}}},
  {"FX","Synth Secrets 35-36","Trigger detached notes and trim the noise against the pitched sound.",{
    {"Roll Snare",Round,Drum,2650,29,2.1,Brush,Small},
    {"Wire Snare",Reed,Tap,1740,17,2.7,Brush,Dry},
    {"Noise Burst",Hiss,Drum,1600,38,2.5,Brush,Hall},
    {"Brush Kit",Hiss,Wood,1100,21,1.6,Brush,Slap}}},
  {"FX","Synth Secrets 38-39","Use higher keys to shift the metallic partials.",{
    {"Closed Hat",Metal,Hat,3970,21,1.9,Tin,Dry},
    {"Open Hat",Hiss,Pick,3200,24,2.4,Tin,Small},
    {"Ride Bell",Metal,Chime,4410,29,1.9,Ring,Small},
    {"Crash",Hiss,Tail,3800,19,2.2,Tin,Hall}}},
  {"Pluck","Synth Secrets 41","Use the upper register for bells, the middle for wood blocks.",{
    {"Cowbell",Metal,Wood,1620,31,1.5,Plain,Dry},
    {"Tuned Claves",Pipe,Hat,1490,73,2.1,Plain,Small},
    {"Agogo",Bell,Wood,2540,28,1.7,Cross,Slap},
    {"Wood Block",Round,Tap,940,57,3.1,Strike,Dry}}},
  {"FX","Synth Secrets 31-32","Play isolated notes and listen for the body after the impact.",{
    {"Kettle Drum",Thunder,Tail,410,22,2.8,Strum,Hall},
    {"Floor Tom",Sub,Drum,531,35,2.2,Strum,Small},
    {"Low Gong",Bell,Tail,895,34,3.5,Ring,Bath},
    {"Orchestra Hit",March,Drum,1440,29,2.6,Brush,Hall}}},
  {"Sequence","Synth Secrets 16-17","Hold a key. The clocked sample and hold moves timbre independently.",{
    {"Stepped Pulse",Reed,Gate,537,53,1.8,Scan,Dry,8},
    {"Random Filter",Solo,Snap,436,68,3.5,Step,Small,9},
    {"Modular Bells",Spark,Pick,1230,25,1.7,Step,Dotted,10},
    {"Shifting Width",Hollow,Tap,953,34,2.6,Scan,Wide,11}}},
  {"Arpeggio","Synth Secrets 61-62","Play three-note shapes and adjust the stereo delay feedback.",{
    {"Motorik",Dirt,Bite,536,37,2.9,SoftPWM,Dotted,8},
    {"Clock Divider",Twin,Gate,770,51,1.4,Warble,Slap,9},
    {"Cathedral Arp",Organ,Chime,1730,16,1.6,Flange,Bath,10},
    {"Disco Octaves",Growl,Snap,410,32,3.9,Crush,Tape,11}}},
  {"Drone","Synth Secrets 10","Free running. Start at low volume and vary the LFO rate.",{
    {"Tambura",Steel,Key,862,29,2.1,HollowSweep,Hall},
    {"Pedal Pipe",Pipe,Breathe,716,19,1.4,Flutter,Wide},
    {"Space Organ",Rotor,Swell,1050,33,1.7,Cycle,Bath},
    {"Voltage Choir",Choir,Bowed,680,48,1.9,Stairs,Dub}}},
  {"Experimental","Synth Secrets 12-13","Explore audio-rate FM by reducing and restoring the attenuator.",{
    {"Sci-Fi Scanner",Metal,Fade,1300,37,2.1,FM,Dub},
    {"Glass Marimba",Spark,Pick,2130,32,2.7,Cross,Small},
    {"Space Gong",Bell,Swell,1530,41,1.7,Ring,Bath},
    {"Electric Kalimba",Pipe,Wood,960,36,2.3,FM,Wide}}}
};
// clang-format on
static_assert(std::size(studies) == 29);
} // namespace lab::voiceset
