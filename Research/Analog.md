# Engine research and modeling decisions

## Evidence before implementation

The starting revision was 9c5b817. The [inventory](../COMPONENT_BOM.csv) records third-party reports. The board revision, full schematics and laboratory captures needed to identify the component values in this instrument are unavailable. The reported 1.2 nF values for C348 and C355 cannot establish a pole without the equivalent resistance. The proposed TL074 JFET amplifier, LM393 comparator, CD4066 switch, 1N4148 diode, SSI2164 VCA, bipolar transistors and MN3005 BBD remain unconfirmed. The project's SPICE test bench checks an ideal RC network and an isolated diode. It cannot establish the identity of these parts.

- The [MoogLadders technical comparison](https://github.com/ddiakopoulos/MoogLadders/tree/a968ec6ddfe1cf9b228faea277cb0e66a060639a) describes four poles with negative feedback and identifies families of solutions. Stability at all extremes remains unproven. The design retains trapezoidal discretization and a bounded iterative solver for the implicit loop. The proposed change limits each cell's differential current and propagates the derivative through all four cells to the solver. Small-signal and self-oscillation tests check this simplification.
- [Synth Secrets 22](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-22.md) describes sample transfer and clock-controlled timing. [ChowDSP documentation](https://github.com/Chowdhury-DSP/chowdsp_utils/blob/e97b826ef3de0b0fd92b15cb2e286076f678d8b9/modules/dsp/chowdsp_dsp_utils/Delay/BBD/chowdsp_BBDDelayLine.h) supports input and output filtering with a variable transfer rate as a modeling strategy. The project retains its own equivalent chain of 4096 cells and Td = N / (2 Fclock). Each channel models cumulative loss, bandwidth, saturation, coupling and clock variation. The physical stage count still needs verification.
- The [original notes](../RESEARCH.md) support retaining the resetting VCO integrator, biased bipolar mixer with RC coupling, two RC envelopes and exponential VCA. The proposed changes include tracking and amplitude errors per VCO, an effective slew limit, antialiasing at corners and resets, variations in mixer bias and current scaling, RC time constant dispersion and VCA control and level differences. Each stage contributes its own circuit noise.
- The [independent patch map](https://github.com/jewelbox81/matriarch-patch-app/blob/0c6d47e8af8e00523028b931acb35c108e24a937/index.html) and [global settings](https://github.com/mreid/matriarch-editor/blob/06ed1f4c80c80903ce8566caa8440b654526b3c8/js/parameters.js) identify control inputs and outputs. Scales and priorities need verification on hardware.

The design calls for a repeatable unit profile with fixed tolerances, separate dynamic seeds, variation tied to actual note allocation and smooth filtered drift. All proposed limits are conservative test assumptions. The model has no environmental variables. The thermal voltage in the bipolar equation is constant.

## Version 0.2 implementation and experimental limits

Manufacturing algorithm version 1 gives each of 49 component groups a stable address. Subtracting two uniform 16-bit values and dividing by 65535 gives a triangular distribution bounded by −1 and 1 that favors small errors. Analog Amount and Component Tolerance scale this deviation. The table gives **design limits with both controls at maximum**, chosen to preserve the musical settings of each patch. Each deviation remains fixed until the unit changes. The engine interpolates between profiles over 50 ms.

|Group|Provisional limits in either direction|
|---|---|
|Each VCO|3 cents of offset, 0.7 cents per octave of tracking error, 1.4 percentage points of duty cycle, 2.5% of amplitude and 0.8 percentage points of triangle symmetry|
|Mixer|0.024 normalized bias, 3.5% of input gain and 5% of coupling frequency|
|Each ADSR|3.5% of the timing shared by charging and discharging branches, 0.8% of level and 0.006 of charging headroom|
|Each ladder|2.4% of cutoff, 1.8% of feedback and 4% of the cell nonlinearity coefficient|
|Each VCA|1.2% of slope and 1.6% of level|
|Each BBD|0.2% of nominal delay, 0.8% of cumulative transfer efficiency and 3% of bandwidth|
|Each output|1.2% of level and 2.5% of output pole frequency|

Recalibrate gradually cancels VCO offset and scaling error with a 20 ms time constant while preserving the profile. Randomize Unit picks a different manufacturing seed. Reinitializing the engine resets phases, generators and stored charge. During normal playing all four integrators keep running even when no key is down. Saw and pulse waves use PolyBLEP correction. The triangle uses PolyBLAMP at its corners, and the slave oscillator resets at the master's fractional crossing time. These finite-length approximations have limitations, particularly with fast PWM and extreme sync settings.

The performance seed initializes separate dynamic streams for mixer, amplifier and BBD noise, the musical noise generator, sample and hold, and pattern generation. Drift uses filtered aperiodic targets with a shared 1.9 s component and two individual components per VCO. The theoretical drift limit is 3.11 cents at maximum intensity. Pitch Variance adds up to 2 cents per assignment with a 4 ms transition. An attack counter per note preserves the variation on a VCO that holds its note when another voice enters.

The four-pole solver uses a smooth algebraic function to limit the differential current in each stage. It updates the chain's slope and solves the input feedback loop with up to ten bounded Newton evaluations. The delay interpolates the input during charge transfer and applies cumulative efficiency when reading the final cell. BBD gain, poles, clock coupling and the output limit still need calibration. The Eurorack sources carry the mix before the volume control and output filter. Each cable adds one sample of delay. Continuous signals crossfade between routes over 2 ms, and triggers respond to edges. Continuous panel values use a 5 ms smoothing time constant.

## Local regression and performance

The test ran on Linux x86_64 using `g++ -O2 -std=c++20 -I Source Tests/DSP/analog.cpp -o /tmp/analog-finish && /tmp/analog-finish` and again with `-O3 -ffp-contract=fast -march=native`. Both builds passed all assertions. The following measurements apply to the software at 48 kHz unless otherwise specified.

|Test|Result|
|---|---|
|VCO at 5 kHz|Spectral projection gave peak fundamental amplitudes of 0.7820, 0.6142, 1.2284 and 0.5577 for triangle, saw, square and pulse. The saw's folded component at 23 kHz fell by 8.75 dB relative to a direct ramp. This measures a single bin. Total aliasing remains unquantified.|
|Tuning|Unit 1 at default settings ranged from −0.210 to +0.062 cents over one second of A4. With Analog Amount at zero the test verified 440 and 880 Hz and linear FM up to 1320 Hz.|
|Mixer|One, two and four coherent 200 Hz sources at 0.2 amplitude and drive 2 gave peak fundamentals of 0.5734, 0.9291 and 1.1752. With four sources H2 and H3 measured 0.0496 and 0.2453. Two sine waves at 200 and 670 Hz with amplitude 0.7 gave a 270 Hz intermodulation product of 0.1877.|
|Ladder|The additional `Tests/DSP/response.cpp` test passed at 96 kHz with less than 0.001 dB error against the small-signal bilinear model. Self-oscillation at 48 kHz measured 0.09777 RMS.|
|ADSR, VCA and stereo|Retrigger preserved charge. The test checked legato, ENV, SPLIT and DRONE modes, −20 dB gain and closure at −160 dB. With matched settings, zero circuit noise and Analog Amount at 0.45, the dry stereo difference in DRONE measured −48.02 dB relative to the left channel.|
|BBD|At 250 ms and feedback 0.65, the three sums of squares were 15.15, 4.95 and 1.63. Energy at 5500 Hz fell by 9.34 dB when delay increased from 100 to 500 ms. Isolated noise and clock leakage at unit scale measured 4.56 × 10⁻⁵ and 2.33 × 10⁻⁵ RMS. At feedback 1.15 and 20 ms the tail grew to 0.0277 RMS over the final 100 ms of a 2 s test.|
|Reproducibility|Groups of 127 and 512 samples produced identical samples in the same binary with identical events. Changing either seed separately changed the render. With Analog Amount at zero, the musical noise generator muted and the sequencer idle, both seed combinations yielded the same signal.|
|Execution time|One stereo engine pass over 48,000 samples at 2× internal oversampling took 0.105 s with GCC -O2 and 0.087 s with -O3 on this machine. Timing includes test vector allocation and reading the left channel. It excludes the interface, DAW and other instances.|

These timings are indicative. Bitwise identity across architectures and transient behavior for all discrete changes remain unverified. The grouping test schedules events and control changes at the same sample indices. The host's automated parameters are read at the start of each block, so their effective timing can change if the DAW changes its block boundaries. Further work requires measuring tolerances, saturation, CV levels, control laws, noise and stereo response across several physical instruments.
