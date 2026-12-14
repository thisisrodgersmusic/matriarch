# Baseline audit of 0.1.2

The starting revision was 9c5b817. The JUCE processor exposes an instrument with no audio input and one stereo output. CMake builds VST3 and Standalone, plus AU on macOS. The universal build workflow checks both architectures with lipo, inspects the installer payload and runs auval. Product and parameter IDs are preserved.

| Area | Observed behavior | Work identified |
|---|---|---|
| Sound generation and control | Four free-running VCO integrators, PolyBLEP on sawtooth and pulse waves, abrupt sync. One MIDI priority queue, 1/2/4-note allocation and shared envelopes. No manufacturing profiles. | Preserve paraphony and separate continuous drift, note-triggered variation and component tolerance. |
| Signal chain | Differential pair and RC coupling ahead of two trapezoidal ladder filters. Implicit nonlinear feedback. ADSR based on charging and discharging, static VCA transfer curve. Two reduced BBD models and output filters. Provisional bill of materials with no physical verification. | Retain the models, distinguish the channels and test sensitivity and stability. |
| Routing | 28 sources, 46 destinations. One sample per cable, 74 front jacks including multiples. Alt provides access to four sources. No rear view. Auxiliary selectors preserve the v1 range. | Extend the existing graph while preserving v1 and v2 indices and normalized ranges. |
| State | MatriarchV1 APVTS and binary XML in `.mlab` files. Two banks of 12 presets each, plus Init. Favorites keyed by index or hash. JUCE user directory at `Matriarch Lab/Presets`. No bank exchange format or unit settings. | Version the JSON format, migrate legacy indices and keep the originals accessible. |
| Editor | 2× PNG and JSON geometry, continuous scaling from 50% to 200%, uniform knob travel and white wheels. The bar lacks a list, search and Settings. | Align pointers with symbol centers, follow the supplied wheel crop and integrate the list and settings. |
| Tests | Six tests and an optional screenshot. Sample-accurate MIDI and block-level parameter changes. The DAW does not deliver automation curves to the engine at sample resolution. | Test seeds, block size changes, 256 sounds and round trips. Logic, physical measurements and pluginval require separate checks. |
