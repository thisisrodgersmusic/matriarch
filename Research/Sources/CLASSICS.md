# Classics bank

These twelve patches were programmed for this engine. Their titles identify musical and educational references. The patches are original interpretations and contain no audio, melodies or program files from the artists. The artists have not endorsed them. Chord parts were adapted to a four-oscillator paraphonic architecture with shared envelopes. See [Classics.h](../../Source/Presets/Classics.h) for the settings.

|Preset|Reference studied|Sound design and playing tips|
|---|---|---|
|Flash Light|Parliament, three layered Minimoogs according to an account attributed to Bernie Worrell [1]|Two sawtooths, a square-wave sub and a short glide. Play a monophonic line in the low register.|
|Chameleon|Herbie Hancock, ARP Odyssey bass [1]|A pulse with width modulation, a quieter sawtooth and a fast filter decay. Leave gaps between notes.|
|Jump|Van Halen, OB-Xa brass [1, 2]|Four slightly detuned sawtooths, a brief swell and a short echo. Strike all the notes of each chord together.|
|Blade Runner|Vangelis, Yamaha CS-80 [1]|Slow attack, ping-pong delay and MIDI channel pressure routed through attenuator 1 to both filters. Hold a chord and increase the pressure.|
|Acid Tracks|Phuture, Roland TB-303 [1]|Sawtooth, high resonance and an original pattern at 123 BPM. Hold a low key and sweep Cutoff.|
|Thriller|Michael Jackson, opening chords associated with the Prophet-5 [1]|A sharp attack and octave reinforcement. Play short chords.|
|Take On Me|a-ha, backing pad associated with the Prophet-5 [1]|Four pulse waves with slow PWM and a wide stereo image. Sustain an open chord.|
|Everything in Its Right Place|Radiohead, keyboard sounds associated with the Prophet-5 [1]|Filtered triangles and square waves with a soft attack and a long release. Try close chord voicings.|
|I Can't Go for That|Hall & Oates, Prophet-5 reference [1]|A low triangle wave with a restrained pulse layer. Play syncopated bass notes.|
|Axel F|Harold Faltermeyer, stylistic reference in the Surge catalog [3]|Sawtooth, square wave and high pulse with a short echo. Try adding vibrato with the wheel.|
|Popcorn|Hot Butter, stylistic reference in the Surge catalog [3]|A triangle with a subtle octave layer and a resonant filter that decays quickly. Play high staccato notes.|
|Reid Trumpet|Gordon Reid’s technical example [4]|A 4-foot sawtooth with full key tracking and a 100 ms amplitude attack. The filter contour uses 600 ms attack, 800 ms decay and 50% sustain. Cutoff, depth, gain and release were adapted to the model.|

## Sources and scope

1. [Historical overview in subtractive-synthesizers.js, lines 298–303](https://github.com/keunwoochoi/subtractive-synthesizers.js/blob/b9a43a7437027bde2e820dc180b51955869d3d6a/README.md#L298-L303). This secondary source provides the historical attributions for the first nine tracks. Its linked interviews and manufacturer pages remain independently unverified. The parameter settings reflect sound design choices for this implementation.
2. [Bristol, Oberheim OB-Xa section](https://github.com/nomadbyte/bristol-fixes/blob/116fb8a2d21727676e21db5f1efe295c1ea22d61/README#L1368-L1376). A second reference for the instrument used on Jump.
3. [Surge XT patch catalog](https://github.com/surge-synthesizer/surge/tree/cd2962fefa93194be81684a3a281aeef0b29a390/resources/data/patches_3rdparty). The research covered names and categories only, particularly John Valentine’s *Axel's Brassy Lead* and Vospi’s *Popcorn Pluck*. No FXP files were examined. The catalog suggests a sound type and provides no information about the original recording sessions.
4. Gordon Reid, [Synth Secrets, part 26](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-26.md), *Sound On Sound*, June 2001. The research used the transcript of this article on brass synthesis.

The automated test checks that each program produces a finite, bounded signal. Similarity to the original recordings remains unmeasured.
