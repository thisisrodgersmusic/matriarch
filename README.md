# Matriarch Lab 0.2.4

Matriarch Lab is a paraphonic software synthesizer built with C++20 and JUCE 8.0.6. The unbranded front panel follows the supplied photograph. This independent project has no manufacturer affiliation. Measurements against a physical instrument are still pending.

![Main panel](Documentation/Panel.png)

## Play and edit

Connect a MIDI keyboard or play the 49 on-screen keys from MIDI 36 to 84. The pitch wheel bends up or down one octave (±12 semitones) and returns to center on release. MIDI pitch bend has the same range. The modulation wheel retains its position. Start at low volume, especially with high resonance, feedback or Drone mode. **Dark Drone** produces sound as soon as you load it.

- Drag a knob vertically. Hold Shift for fine adjustment. Double-click resets most knobs. The blue strip at the top shows the current value. Use ⌘Z and ⇧⌘Z to undo and redo the last edit.
- Double-click **RATE / DIV** in the ARP/SEQ section to [type a tempo](Documentation/Tempo.png) from 30 to 300 BPM. You can enter decimals with a period or comma. Press Enter to apply or Escape to cancel. Dragging the knob and tapping the tempo still work.
- Hold Option or Alt while adjusting Rate/Div for gate length, Pitch Amt for velocity sensitivity, Octave 1 for oscillator 1 tuning, Noise for drive or Main Volume for oversampling quality.
- Try **Modular FM**. VCO2 feeds the first attenuator, which modulates VCO1 pitch. Drag between an output and an input to connect them. Click an input to unplug it or drag the connected input to a different destination. The input on each multiple is at the top left. Click **REAR** to display the [rear connections](Documentation/Rear.png) in the keyboard area. Right-click a cable to change its color. **HIDE** keeps the routing active and **CLEAR** disconnects every cable.
- **Paraphonic Chords** distributes notes across four oscillators that share envelopes. Voice Mode selects one, two or four groups.
- Cycle Mode through KEYS, ARP, SEQ and REC. In REC, play eight notes on screen relative to middle C. Sequence selects one of four patterns. Rest inserts silence, Tie extends the gate and Ratchet repeats a step. Press Mode to exit. For **Acid Sequence**, hold a key or press Play. Hold sustains the virtual keys. Tap twice on Tap to set tempo or on Sync/Tap to set delay time.

## Browse and save sounds

**Factory** and **Classics** each contain 128 sounds. **Init** is separate. Classics combines twelve musical and educational references with 116 original synthesis studies. See the [listening guide and sources](Research/Sources/BANKS.md).

1. Click the preset name in the top strip to open the [library](Documentation/Browser.png). The keyboard remains available while you browse. Select a bank or category and search by name, author, tag or bank. Use the arrow keys to browse, Enter to load and Escape to close.
2. Click the star to add a preset to **Favorites**. An asterisk indicates unsaved changes. Click **Save** to store a user preset. Choose **Replace** to confirm an overwrite. You can duplicate presets and rename or delete editable files in the browser.
3. Choose **Export Preset** to save the current sound, including edits, as a portable `.matriarch` file. The dialog starts on the Desktop. You can choose another folder. A valid new filename becomes the preset name on import.
4. Click **Import** or drop a .matriarch or .matriarchbank file into the browser. **Export Bank** saves the filtered list. Both built-in banks are available immediately. To create sounds outside the plugin, follow the [Python example](Documentation/PRESET_FORMAT.md) and explore the [sample files](Documentation/Examples).
5. On macOS, click **Open Folder** to find `~/Library/Matriarch Lab/Presets/`. The User folder holds your sounds, Imported holds individual imports and Banks holds imported banks. Legacy .mlab files remain at the root. Favorites are stored in `~/Library/Matriarch Lab/Favorites`.
6. New instances open at 100% (1712 × 752) when space permits. The editor fits smaller screens and recalls the size saved in each project. Open [Settings](Documentation/Settings.png) to select a scale from 50% to 200% and adjust component tolerance, drift, noise and unit identity. Changing presets preserves the current unit and calibration. **Restore reference** recalls the unit stored in the preset. Projects also save the editor view, including the rear panel. Presets omit instantaneous phases and delay tails.

## Install on macOS

Sign in to GitHub and open the [Universal macOS build](https://github.com/thisisrodgersmusic/matriarch/actions/workflows/mac.yml) for your revision. Download **universal-lab**, unzip it and open **Matriarch-Lab-unsigned.pkg**. It contains the AU, VST3 and standalone app for Apple Silicon and Intel, targeting macOS 11 or later. The installer has no distribution signature or notarization. macOS may block it.

## Build from source

Use CMake 3.22 or newer, Git and a C++20 compiler. The initial configuration downloads a pinned JUCE revision. To use a local checkout, add `-DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE`. The instrument runs offline. On Linux install development headers for ALSA, FreeType, Fontconfig, X11, Xrandr, Xinerama, Xcursor and OpenGL. On macOS use Xcode and add `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0` when configuring.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
build/demo build/demo.wav
```

With a multi-configuration generator, look for demo in build/Release. Choose a new output file. The DSP renders three seconds each of Analog Bass, Acid Sequence, Paraphonic Chords, Modular FM and BBD Atmospheres.

For DSP-only work configure a separate directory with `-DPLUGIN=OFF`. On the Debian 13 Codex machine run `bash Scripts/Build/cloud.sh` once and `bash Scripts/Build/verify.sh` to build and test in build-cloud. Find the binaries in Matriarch_artefacts/Release under the build directory.

The standard build uses the bundled panel PNG and control map. To regenerate them, install Inkscape and Nimbus Sans Narrow and run `node Scripts/Build/panel.mjs` from the project root. Run `build-cloud/host Documentation/Panel.png` to test gestures and capture the editor.

See the [build status](BUILD_STATUS.md), [validation results](VALIDATION_REPORT.md), [model limitations](ASSUMPTIONS.md) and [development log](DEVELOPMENT_PROGRESS.md).
