# Factory and Classics · 256 sounds

Each bank contains 128 programs. **Init** sits outside both banks and gives you a clean starting point. This guide numbers programs from 1 in each full bank. The filtered list may use different numbers.

- **Factory** retains the plugin’s twelve original sounds and adds 116 new patches for music production. Try *Ink Tank* with the modulation wheel, *First Snow* with MIDI channel pressure and *Paper Clip* with attenuator 1 to adjust the FM depth.
- **Classics** retains the [original twelve musical and educational references](CLASSICS.md). It adds 116 original studies in classic synthesis, organized into 29 groups of four. Alongside sounds inspired by songs, the bank covers oscillator-based interpretations of acoustic instruments, synthesized percussion and modulation techniques.
- In both banks, **Drone** programs can sound as soon as you load them. Start at low volume. Hold a key for **Sequence** or play a chord for **Arpeggio**.

|Category|Factory|Classics|
|---|---:|---:|
|Bass|18|15|
|Lead|13|30|
|Brass|8|6|
|Keys|8|14|
|Pad|13|14|
|Pluck|9|12|
|Paraphonic|9|4|
|Sequence|9|5|
|Arpeggio|10|4|
|Drone|9|4|
|FX|9|16|
|Experimental|13|4|
|**Total**|**128**|**128**|

## Sources and programming

Each patch was programmed for Matriarch Lab. Each row in [Factory.h](../../Source/Presets/Factory.h) and [Studies.h](../../Source/Presets/Studies.h) specifies sources, articulation, cutoff in Hz, resonance, envelope depth in octaves, modulation, echo and an optional pattern. [Voices.h](../../Source/Presets/Voices.h) translates these choices into engine parameters and connections. The banks share oscillator, envelope and delay tables. The sound selection is fixed and reproducible. You can configure the active Analog Unit separately.

The studies draw on Gordon Reid’s *Synth Secrets* series in *Sound On Sound*. The research used [transcripts of the series](https://github.com/micjamking/synth-secrets/tree/2bf08cffdfe4b1ac6d1d0d539bf274329515f409). The table links to the relevant articles at that revision. In each study’s metadata, “Synth Secrets” identifies the source of the technique. The article authors neither programmed nor endorsed these banks.

The library uses original synthesis without third-party samples or commercial bank conversions. Each adaptation works within the instrument’s capabilities. For example, *Jazz Drawbars* blends registers across all four VCOs, *Tubular Bells* creates partials by routing VCO2 through the attenuator to FM1, and *Boom Kick* sends the filter envelope to the pitch inputs of two oscillators. The string patches combine pulse-width and delay modulation with the engine’s shared paraphonic articulation. The knob positions and cable connections were designed for this plugin. They do not claim to reproduce patch sheets for a physical Matriarch.

## Listening guide to the studies

|Classics|Chapters|Programs in order|What to play or listen for|
|---|---|---|---|
|013–016|[18](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-18.md)|Legato Sub, Priority Bass, Portamento Funk, Last Note Bass|Alternate legato and detached notes. Listen for the portamento.|
|017–020|[10](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-10.md)|Pulse Bass, Rubber Octaves, Wah Funk, Sweep Bass|Compare PWM and filter sweeps in the low register.|
|021–024|[14](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-14.md)|Organ Pedals, Double Stop, Deep Register, Four Foot Bass|Vary the level of layers in different octaves.|
|025–028|[18](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-18.md)|Prog Portamento, Monosynth Solo, Ribbon Lead, Square Solo|Alternate a legato phrase with individually articulated notes.|
|029–032|[51](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-51.md)|Theremin, Singing Reed, Slide Trombone, Steel Vibrato|Vary channel pressure on Singing Reed.|
|033–036|[12](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-12.md) · [13](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-13.md)|Electric Reed, Fusion Lead, Brass FM, Glass Harmonics|Adjust the attenuator and listen for changes in the FM partials.|
|037–040|[25](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-25.md) · [26](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-26.md) · [27](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-27.md)|Muted Cornet, Orchestral Horn, Trumpet Section, Tuba|Hold a note as the filter opens.|
|041–044|[27](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-27.md)|Synth Fanfare, Pulse Brass, Arena Horns, Resonant Brass|Play short chords followed by one sustained chord.|
|045–048|[24](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-24.md)|Chalumeau, Bassoon, Double Reed, English Horn|Leave gaps between notes to suggest breathing.|
|049–052|[52](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-52.md) · [53](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-53.md) · [54](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-54.md)|Pan Pipes, Concert Flute, Bamboo Breath, Recorder|Try high notes and compare the breathy attacks.|
|053–056|[46](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-46.md)|Vintage Ensemble, Orchestra Swell, String Section, Mellow Strings|Hold a chord and listen for beating between the voices.|
|057–060|[48](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-48.md) · [49](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-49.md) · [50](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-50.md) · [51](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-51.md)|Solo Cello, Rosin, Fiddle, Double Bass|Combine legato phrases with changes in vibrato.|
|061–064|[42](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-42.md) · [43](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-43.md) · [44](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-44.md) · [45](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-45.md)|Parlor Piano, Honky Tonk, Stage Grand, Upright|Compare soft and hard attacks on Parlor Piano.|
|065–068|[43](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-43.md) · [44](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-44.md) · [45](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-45.md)|Electric Tines, Worn Felt, Harpsichord, Octave Piano|Listen to the body of the sound decay after the attack.|
|069–072|[55](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-55.md) · [56](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-56.md) · [57](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-57.md)|Jazz Drawbars, Church Organ, Rock Organ, Tremulant|Play two notes and blend in the upper registers.|
|073–076|[19](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-19.md)|Dual Saw Octaves, Double Manual, Two Reeds, Split Register|Hold a low note while moving the upper voice.|
|077–080|[28](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-28.md) · [29](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-29.md) · [30](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-30.md)|Nylon Guitar, Steel String, Pizzicato, Mandolin|Leave rests to shorten each pluck.|
|081–084|[40](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-40.md)|Tubular Bells, Temple Chime, Celesta, Handbells|Vary attenuator 1 on the first two bell patches.|
|085–088|[47](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-47.md)|String Machine, PWM Choir, Silk Strings, Low Ensemble|Change the PWM depth while holding a chord.|
|089–092|[61](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-61.md) · [62](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-62.md)|Tape Orchestra, Analog Chorus, Echo Chamber, String Halo|Turn down the delay mix and compare the stereo width.|
|093–096|[33](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-33.md) · [34](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-34.md)|Boom Kick, Disco Kick, Click Kick, Electro Tom|Listen for the pitch drop after the hit.|
|097–100|[35](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-35.md) · [36](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-36.md)|Roll Snare, Wire Snare, Noise Burst, Brush Kit|Balance the noise against the pitched body of the sound.|
|101–104|[38](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-38.md) · [39](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-39.md)|Closed Hat, Open Hat, Ride Bell, Crash|Change registers to shift the metallic partials.|
|105–108|[41](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-41.md)|Cowbell, Tuned Claves, Agogo, Wood Block|Compare high bells with midrange woodblock strikes.|
|109–112|[31](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-31.md) · [32](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-32.md)|Kettle Drum, Floor Tom, Low Gong, Orchestra Hit|Separate the notes to hear the resonance after each attack.|
|113–116|[16](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-16.md) · [17](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-17.md)|Stepped Pulse, Random Filter, Modular Bells, Shifting Width|Hold a key. Sample and hold changes the timbre.|
|117–120|[61](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-61.md) · [62](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-62.md)|Motorik, Clock Divider, Cathedral Arp, Disco Octaves|Play three notes and vary the delay feedback.|
|121–124|[10](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-10.md)|Tambura, Pedal Pipe, Space Organ, Voltage Choir|Start at low volume and adjust the LFO rate.|
|125–128|[12](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-12.md) · [13](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-13.md)|Sci-Fi Scanner, Glass Marimba, Space Gong, Electric Kalimba|Explore the FM index with the first attenuator.|

## Testing both banks

The Linux test used the pattern from [render.cpp](../../Tests/Integration/render.cpp) with a fresh engine instance for each sound. At 48 kHz, MIDI notes 57 and 64 started together at normalized velocities of 0.8 and 1. Both notes were released at sample 35,000. The analysis covered 48,000 stereo frames per program. Bank counts exclude Init.

|Measurement|Factory|Classics|
|---|---:|---:|
|Minimum and maximum RMS, linear scale|0.010928–0.148867|0.006517–0.150929|
|Peak absolute sample value|0.286947|0.295124|
|Programs with patch cables|59|54|
|Saved connections|153|140|
|Connections originating on the rear panel|8|5|

An additional check compared program names, parameter vectors with connections, and rendered audio. All 256 configurations remained distinct even after excluding the master volume and all nine Analog Unit settings. All 256 renders produced distinct fingerprints. The check rounded each sample to 16-bit PCM, started the hash at 17 and multiplied it by 1,712,691,667 before adding each sample using 64-bit modular arithmetic. All controls stayed within their ranges and every sample was finite.

The test checks the generated material for exact duplicates. RMS depends on articulation and the length of the observation window, especially for percussion and slow attacks. Listening tests for timbral similarity and measurements against hardware or reference recordings remain pending.
