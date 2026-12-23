# Validation report

## 0.2.4

The host test checks for a 1712-unit width (100%, height 752) at startup and after loading a legacy state without a width over a 1284-unit setting. The existing round-trip test checks that a saved width of 2140 (125%) takes precedence.

## 0.2.3

- The Linux host test exercised the initial processor before the first preset load, then Init and all 256 built-in sounds. It saved to a temporary User library, exported to a separate test folder and reloaded both copies. It also checked an edited import after removal of its source file and re-exported a user sound.
- The codec test recovered steps 0, 7 and 3 from float residues of approximately −0.00000024, −0.00000048 and +0.00000191. A 3.5 step failed without replacing an existing file. An external JSON file with a fractional step was rejected. The eleven examples and three bank round trips passed.
- These checks use actual files without automating the native Finder dialog. Individual DAW permissions for Desktop access require testing on the user's Mac.

## 0.2.2

All eight Linux CTest checks passed. The Linux VST3 passed pluginval 1.0.4 at level 10 with seed 7351 and the GUI checks disabled. The project host exercised the editor separately.

- The [top preset strip](Documentation/Panel.png) sits at y = 25. The [open browser](Documentation/Browser.png) ends above the keys. All front control centers moved down by 44 logical pixels. The keyboard and rear control coordinates stayed fixed. Editor checks covered seven scales from 50% to 200%.
- [Tempo entry](Documentation/Tempo.png) accepted 127.5 and 142,25 BPM. Empty text, multiple decimal points, 29 and 301 were rejected. Escape and undo restored the expected state. JUCE requests editor keyboard focus for typed input. Actual DAW keyboard handling remains host-dependent.
- Full negative and positive bend produced frequency ratios of 0.5 and 2 across the four VCOs with analog variation disabled. Center restored the unbent frequencies. The host checked values 0, 8192 and 16383 from the wheel and MIDI. Existing pitch bend automation now spans ±12 semitones.
- Compared with 0.2.1, all three bank files and eleven individual examples matched after excluding the plugin version field. The schema and generated map checks passed.

## 0.2.1

The English build passed all eight CTest checks in 33.42 seconds on Linux x86_64, plus the tone regression and pluginval 1.0.4 at level 10 with seed 7351 and GUI tests disabled. The separate host test exercised the editor. Review the [browser](Documentation/Browser.png) and [rear panel](Documentation/Rear.png) for the updated labels and cable instructions.

The export test regenerated both 128-sound banks, the example bank and 11 individual files. All passed the JSON Schema 2020-12 checks. Removing the plugin version field before comparing to 4794d14 yielded identical JSON content for each file, both schemas and all five maps. The DSP and parameter definitions are unchanged.

## 0.2.0

On Linux x86_64, `bash Scripts/Build/verify.sh` built VST3 and Standalone. All eight CTest tests passed in 33.43 s with GCC and `-O1`. The previous version had six tests and 25 programs including Init. The tone regression `python3 Tests/Regression/tones.py` passed, reporting 5.00035 cents and 10.00039% THD.

| Check | Result |
|---|---|
| components, modules, response and routing | Component, sample rate, ladder response and routing regressions passed. |
| analog | Tests covered tuning, waveforms, mixer, filters, ADSR, VCA, BBD and reproducibility. [Numerical results and performance](Research/Analog.md). |
| render | 257 unique names and distinct audio signatures, positive energy and finite, bounded output. [Ranges by bank](Research/Sources/BANKS.md). |
| host | Tests covered legacy and current state, files, favorites and unit isolation. The original upper seed limit caused precision loss in JUCE. The range was reduced to 1–4,194,305 and the test repeated with consecutive values. |
| exchange | Eleven files and three banks passed round-trip tests. The reader rejected malformed files. The files also passed validation with jsonschema Draft 2020-12, and the example in the guide ran successfully. |
| pluginval 1.0.4 | Linux VST3, strictness level 5, seed 7351, GUI disabled. Result SUCCESS. |
| Editor | The graphical host test simulated gestures and produced the screenshots below. Review covered all four positions on each of the four VCOs and clearance between the wheels and labels. |
| Maps | The generator in `--check` mode confirmed 111 sound settings, 235 host parameters, 90 jacks, 23 waveform positions and 49 deviations. |

[50%](Documentation/Panel856.png) · [100%](Documentation/Panel.png) · [200%](Documentation/Panel3424.png) · [Waveforms](Documentation/Waveforms.png) · [Library](Documentation/Browser.png) · [Connections](Documentation/Rear.png) · [Settings](Documentation/Settings.png)

See [universal build status](BUILD_STATUS.md). These measurements describe the software. Comparison with a physical instrument and interactive testing in Logic Pro remain pending.

## Historical archive

### 0.1.2 validation and calibration

Linux x86_64, GCC 14.2, Release with `-O1`. All six CTest tests passed in `build-cloud`. Each result describes the 0.1.2 software model. No hardware measurements were taken.

| Test | Result |
|---|---|
| components | A 10 kΩ, 100 nF RC circuit reached 0.632121 V after 1 ms at 48 kHz. The generic diode drew 1.44454 µA at 550 mV. Comparator, limiting, switch, differential pair and VCA assertions passed. |
| modules | Tested at 44.1, 48, 96 and 192 kHz. At 440 Hz the accumulated phase error over one second stayed below 0.000001 cycles. With delay set to 250 ms, the signal crossed the 0.01 threshold at samples 11027, 12002, 24005 and 48011 respectively. Tests also covered sustain, discharge and a resonant sweep. |
| render | Init, 12 Factory presets and 12 Classics presets produced finite output with RMS between 0.00989 and 0.12978 at 48 kHz. Tests covered round trips, a rest, a tie and a ratchet in the fourth pattern, a 60-note arpeggio, note priority, sustain, feedback and note release. |
| host | The test instantiated the JUCE processor directly and sent a MIDI note at sample 127. With delay mix at zero, the preceding maximum was 4.51e−10, the initial value was 0.000149806 and the subsequent peak was 0.199916. Tests used blocks of 512 and 79 samples in double and float precision. Parameter, pattern and cable state were restored. |
| response | LP and HP at 96 kHz across six frequencies from 125 to 8000 Hz. Error stayed below 0.001 dB relative to the ideal four-pole bilinear transfer function at an input amplitude of 0.001. LP response at 4 and 8 kHz was −49.39 and −73.30 dB respectively. An impulse at maximum resonance produced self-oscillation with RMS 0.09759. Mixer compression was checked at two levels. |
| routing | Each source drove all inputs simultaneously while parameters varied between extremes at four sample rates. Output stayed finite and within full scale. Physical routing equivalence remains unverified. |

### Independent references

Run `ngspice -b Simulation/SPICE/reference.cir`. With ngspice 44.2, the results were 0.6321204 V and −1.444544 µA through the source. Nominal and operating temperatures were both 26.85 °C. The SPICE sign reflects source orientation. The local tool reported a missing `spinit` file and completed the measurements using the netlist models. The C++ test compares against these fixed values.

Run `python3 Tests/Regression/tones.py` with NumPy. A 440 Hz reference signal with a 10% second harmonic and a second signal at +5 cents yielded +5.00035 cents and 10.00039% THD. Two local builds produced identical demos as verified by `cmp`.

### Pending hardware comparison

Record the hardware revision, warm-up time, global settings, every knob position, patch connections, interface level and sample rate. Record the same sustained note on both systems without normalization or effects. Trim both recordings to equivalent steady-state segments excluding the attack and export in PCM16. Run the comparison separately for each channel. For A4 on channel 0, use the following command.

```sh
python3 Simulation/Python/compare.py hardware.wav model.wav 440 --channel 0
```

The comparison uses a Hann window, parabolic peak interpolation and projection onto ten harmonics. THD includes H2 through H10. Avoid chords and sweeps for this test. Also measure impulses, PWM, hard sync, FM, envelopes and delay repeat decay. The targets of 1 cent for pitch, 0.5 dB for response, 1 dB for harmonics and 3% for duration remain unverified against a physical Matriarch.

### 0.1.2 editor and files

The team ran `bash Scripts/Build/verify.sh` on Linux. The host test covers legacy parameter indices, restoration of state from before 0.1.2, preservation of normalized cable ranges, banks, categories, persistent favorites, saving, overwrite protection and recovery in another library instance. The test state includes a new connection and a step from the third pattern.

Running `build-cloud/host Documentation/Panel.png` simulated sliding from a white key to a black key, releasing it, connecting and disconnecting a cable, selecting an alternate output, moving a fader, toggling Sync, changing banks, filtering by category and canceling a name edit. The test checked module and key pixels at widths of 856, 1284 and 1712 pixels. The 1712 × 752 screenshot also underwent visual review. These tests run directly in the JUCE editor. Manual testing in Logic and comparison with the physical instrument remain pending.
