# Development log

## Initial prototype

1. The inventory listed nine families and eighteen reported references. An accessible manual, photographs, board revision and a verified map of the 90 sockets were missing.
2. The SPICE test bench reproduced the RC and diode circuits. We corrected a nominal temperature mismatch in the bench. Module-level SPICE circuits remained outstanding.
3. The independent double-precision audio engine included a mixer, two filters and two transfer lines. Parameter identification, stronger antialiasing and real-time performance measurements remained open.
4. Control processing used sample-accurate MIDI and block-rate automation. We corrected priority after sustain release. The first version had 22 outputs, 27 inputs, three attenuators, an arpeggiator and an eight-step pattern. It lacked twelve 256-step memories, recording, external sync, ratchets, ties, priority modes, sample and hold, and additional LFO shapes.
5. The vector panel had 64 controls, persistent patches, 12 presets and an on-screen keyboard. The rear panel, wheel graphics, undo and redo, global settings and Classic geometry checks were pending.
6. Reference tones and a synthetic test bench made the analysis reproducible. There were no hardware recordings or components classified as CALIBRATED.
7. Linux binaries and local tests passed. See [build status](BUILD_STATUS.md) for Apple formats.

## Supplied panel

The original 1648 × 928 coordinates in Assets/Graphics/Panel.svg were preserved. We removed the two brand labels. Inkscape rendered the 3296 × 1856 image to keep fonts and gradients consistent across platforms. At that stage the previous editor remained available as an advanced view. The engine and state identifiers stayed unchanged.

## 0.1.2

One front panel replaced the two views. It included 49 keys, wheels, 74 sockets, two faders and performance controls. The unbranded SVG remains as a historical reference. The artwork generator also produces the editor coordinates.

The engine expanded to 28 sources and 46 destinations with VCO sync and more modulation options. Four eight-step patterns support on-screen recording, rests, ties and ratchets. Additional selectors for new sources preserve original parameter order and cable automation ranges.

The strip added bank selection, category filtering, favorites and inline saving. Twelve sounds joined the original twelve factory sounds and Init. The [validation report](VALIDATION_REPORT.md) covers compatibility and gesture tests.

## 0.2.0

The [audit](Documentation/AUDIT.md) records the starting point. The engine added per-unit tolerances, independent fluctuations and routing across both panels. Both banks together contain 256 sounds. The same code generates their exports and renders them. The codec generates the JSON schemas and instrument definitions supply the maps.

This version introduced the browser, dynamic wheels, corrected selector angles, scaling and unit controls. It retains host IDs and migrates older selections. [Validation](VALIDATION_REPORT.md) records the initial seed precision issue, the fix and final tests.

## 0.2.1

The preset browser, file dialogs, validation errors, patching instructions and project documentation now use English. Browser categories share the preset library's names. DSP, patch settings, parameter identifiers, preset schema and user files are unchanged. The 0.2.0 measurements still describe this engine.

## 0.2.2

Moved the preset strip above the modules. The generated control map and artwork move the front controls down 44 logical pixels. The keyboard and rear patch bay stay in place. Double-clicking ARP/SEQ Rate opens a numeric editor for the existing tempo parameter. Pitch bend uses the full 14-bit MIDI travel for ±12 semitones on all four oscillators. Existing pitch-bend performances recorded with the former ±2 range will have a wider pitch sweep. Preset values, parameter IDs and modulation wheel behavior are unchanged.

## 0.2.3

Save and Export Preset now round float residue within 0.00001 of an integer for stepped controls when writing files. File import remains strict. Both paths read the temporary JSON file back before replacing an existing file. Errors now distinguish invalid parameters, names, versions, routing and unit algorithms. Export captures the live sound before showing the file dialog and can recover it if the original file is gone. The default export location is the Desktop. DSP, automation IDs, factory data and file format version 1 remain unchanged.

## 0.2.4

New instances and sessions without a stored width start at the panel's native 1712 × 752 size. The editor retains its display limits and saved widths. The host regression covers both default paths and explicit project sizes.
