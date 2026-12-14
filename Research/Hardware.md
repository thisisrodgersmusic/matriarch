# From instrument to preset

## Evidence and limits

The supplied front photograph guided the layout and labels. We checked all 90 identifiers against an [independent patch diagram](https://github.com/jewelbox81/matriarch-patch-app/blob/0c6d47e8af8e00523028b931acb35c108e24a937/index.html). [ports.csv](ports.csv) links each `reference_id` to a graphical point. The directions match for all 82 jacks classified as inputs or outputs. The remaining eight belong to two passive multiples. The coordinates describe the virtual drawing. We could not consult the [official manual](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf), verify a dimensioned rear drawing or check schematics for a specific revision.

[Third-party global settings documentation](https://github.com/mreid/matriarch-editor/blob/06ed1f4c80c80903ce8566caa8440b654526b3c8/js/parameters.js#L106-L168) describes clock settings, bipolar or unipolar CV and 5 or 10 V gates. The plugin uses its own fixed configuration. [Independent tests of firmware 1.3.0](https://github.com/benjamindehli/matriarch-firmware-fixes/blob/1dba2ea9d7eb6afbfdbf48a48463aa4ab1c6c773/README.md) report release delays of about 125 ms in paraphonic mode while other notes are held. This third-party observation depends on firmware. Check legato, staccato and pedal behavior separately when comparing a transcription.

### Components

The [inventory](../COMPONENT_BOM.csv) lists hypotheses that need board-level verification. The hardware revision is unknown. [Analog.md](Analog.md) covers circuit modeling references and the limits of SPICE testing.

| Evidence | Reference and implications |
|---|---|
| Component data | The [Xvive MN3005 data sheet, p. 2](https://github.com/modularev/BBD-Delay/blob/59b89c1f31b34522ee40fcb6d498e9ee9cb7cf17/Datasheets/XVIVE%20AUDIO%20MN3005.pdf) specifies 4096 stages and 20.48–204.8 ms. With two transfers per clock cycle, 4096 / (2 × 10000) = 204.8 ms. The model uses 4096 equivalent stages per channel and extends the range to 20–1500 ms. The physical chip type and count remain unconfirmed. |
| Reported parts | TL074 at U5/U13 for CV and FM, LM393 for pulses, CD4066 for switching, SSI2164 for gain, BJTs in the mixer and ladder, 1N4148 at D4 for protection. D8/D12/D16 and op-amps U39A/B and U40 remain unidentified. |
| Reported values | C348/C355 at 1.2 nF, C347/C354 at 270 pF and C301/C302/C15/C18/C19/C24 at 470 pF. The positions using C0G are unknown. Equivalent resistances are needed to calculate poles using 1/(2πRC), gains and bias. |
| Reduced model | [ANALOG_ENGINE_MAP](../Documentation/ANALOG_ENGINE_MAP.json) details tolerances, correlations, seeds and per-instance deviations. Their magnitudes are experimental. |

## Rear panel and routing

The panel groups the 16 rear points in the order shown in the unfolded diagram. Spacing fits the available area. Switching panels preserves the graph. Each cable stores the panel at both ends even if they match. Visibility and color have no electrical effect.

| Group from left to right | Virtual function |
|---|---|
| ClockOut, Reset, Run, ClockIn | ARP/SEQ step pulse, rising-edge reset, level-sensitive enable and rising-edge advance. The front Clock jack modulates the internal rate at 1 V/oct. |
| KBGate, Pressure, KBVelocity, KBCV, Wheel, Expression | Keyboard gate, channel pressure, velocity, last note relative to MIDI 60 at 1 V/oct clamped to ±5 V, CC1 and CC11. The front Pitch, Gate and Velocity outputs follow the active pattern. |
| Feedback2, DelaySync, DelayR, DelayL | Right-channel CV replaces the common CV and adds to the feedback control at 0.2/V. Sync measures the period between edges. R and L carry only the wet signal. |
| EuroR, EuroL | Stereo mix after the delay and before volume and output filtering. |

The instrument sends stereo audio to the host and receives MIDI. Its patch graph omits external audio input, physical main, headphone and Eurorack outputs, pedals, MIDI DIN IN/OUT/THRU, USB and power. The DAW manages external devices. CC64 represents the sustain pedal. EuroR/L are internal signals.

[PATCH_POINTS](../Documentation/PATCH_POINTS.json) identifies 51 destinations and 35 logical sources. Each destination accepts one source and each source can feed multiple destinations. Each MULT has one fixed input and three copies of its signal. The model omits loading and connections between two generators. Each attenuator multiplies its input by the knob setting plus CV/5, with the multiplier clamped to ±1. The Aux output labeled TRI OUT currently generates a sine wave.

Patching Mix1–4 replaces the corresponding VCO. FilterIn replaces the mix and feeds the second filter as well, except in series mode, where the second filter normally receives the first filter's output. Filter2 overrides that normal connection. Pitch1–4, PWM, cutoff and FM modulate the existing path. Removing a cable restores the normal signal listed in the table.

Each cable reads the previous sample, including feedback paths. At 48 kHz this adds 20.83 µs per hop. Sources crossfade over 2 ms except on logic inputs, which trigger above 1 V. The engine clamps virtual sources to ±10 V and replaces nonfinite values with zero. The nominal scales are DSP conventions. Do not use them as wiring instructions for physical equipment.

## Transcribing patchbooks by hand

1. Work on a copy of [Init](../Documentation/Examples/Init.matriarch). Record the title, author, page, revision, global settings and illegible fields in the description. Keep initial values for missing information and list those fields as unresolved. This workflow accommodates lawfully obtained material from Exploration Patch Book, Lisa Bella Donna, Lightbath, Patching with Intention, RobeMusic and Anton Anru. Access to those collections is not assumed.
2. Look up each label in [HARDWARE_CONTROL_MAP](../Documentation/HARDWARE_CONTROL_MAP.json). Measure clockwise from twelve o'clock, using negative angles on the left. Three o'clock is +90°. For continuous knobs, convert the angle to a fraction of the travel and apply the inverse mapping from [PARAMETER_MAP](../Documentation/PARAMETER_MAP.json). Store the physical value in `parameters`. Actual control curves and calibration can differ.
3. For selectors use the discrete position and index from [WAVEFORM_MAP](../Documentation/WAVEFORM_MAP.json). Read switch positions in physical order. Record tuning in cents and octaves with 8′ = 0. Note any frequency, sequence, assignment or mode outside the plugin's range.
4. Trace only visible cables from output to input. Use each endpoint's `id`, direction and panel from the map, the source signal type and a color from 0 to 8. Identify a cable with `to-` followed by its destination. For branches repeat the source with different destinations. Leave automation selectors and coordinates out of `cables`.
5. Compare against [Front Rear Routing](../Documentation/Examples/Front%20Rear%20Routing.matriarch). Pressure feeds AttIn1, and Att1 modulates Cut1 and Cut2. Apply channel pressure to a held note and check both cutoffs after saving and reimporting. To reproduce a particular unit, explicitly restore its reference. Compare with a recording when available and document any differences before distributing authorized material.

Regenerate with `python3 Scripts/Build/maps.py` and verify with `python3 Scripts/Build/maps.py --check`. Changes to engine scales or normal connections also require reviewing the notes in ports.csv.
