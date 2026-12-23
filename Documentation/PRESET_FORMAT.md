# Create and share sounds with Matriarch Lab 0.2.4

Start with [Init](Examples/Init.matriarch). You can also download [Factory](Examples/Factory.matriarchbank), [Classics](Examples/Classics.matriarchbank) or the [bank of eleven examples](Examples/Example%20Bank.matriarchbank). To transcribe a hardware patch diagram, see the [patchbook guide](../Research/Hardware.md). The instrument reads JSON data and never executes instructions from a file.

## Create a preset and a bank

Save the following Python script and run it from the Documentation directory. It requires Python 3 and the `jsonschema` package for the two validation checks. This patch uses MIDI channel pressure to open the filter through the first attenuator. If your keyboard lacks aftertouch, replace `Pressure` with `Wheel` to use CC1.

```python
from pathlib import Path
import json
from jsonschema import Draft202012Validator

def read_json(path):
    return json.loads(Path(path).read_text(encoding="utf-8"))

p = read_json("Examples/Init.matriarch")
p.update(pluginVersion="0.2.4", name="Pressure", category="Lead", author="Studio",
         description="Play with channel pressure", tags=["CV", "Lead"])
p["parameters"].update(wave1=2, cutoff=680, atten1=0.42)
p["cables"] = [
    dict(id="to-AttIn1", source="Pressure", destination="AttIn1",
         sourcePanel="rear", destinationPanel="front", signal="CV", color=4),
    dict(id="to-Cut1", source="Att1", destination="Cut1",
         sourcePanel="front", destinationPanel="front", signal="CV/audio", color=6)
]
b = dict(format="matriarchbank", formatVersion=1, pluginVersion="0.2.4",
         name="Leads", presets=[p])
for path, schema, data in [("Pressure.matriarch", "PRESET", p),
                           ("Leads.matriarchbank", "BANK", b)]:
    Draft202012Validator(read_json(schema + "_SCHEMA.json")).validate(data)
    Path(path).write_text(json.dumps(data, ensure_ascii=False, allow_nan=False,
                                    indent=2) + "\n", encoding="utf-8")
```

Click the preset name, choose **Import** and select the file, or drag it into the browser. The local copy appears under **Imported**. **Save As** creates a version under **User**. **Export Preset** writes the current sound and edits to a standalone `.matriarch` file, starting on the Desktop. A valid new filename also names the exported preset. **Export Bank** exports the filtered list. Clear the filters first to export an entire collection. Each preset in a bank needs a unique name.

## File format

Use UTF-8 JSON without a byte order mark. Include every field listed below, with unique, case-sensitive keys. Write finite decimal numbers with a period as the decimal separator. Use integers for selectors and switches. Avoid unknown keys, null fields and syntax extensions. See the [reference implementation](../Source/Presets/Format.h).

| Shared field | Type and meaning |
|---|---|
| format | String `matriarch` for a preset up to 65,536 bytes or `matriarchbank` for a bank up to 32 MiB |
| formatVersion | Integer 1. The format is unchanged in 0.2.4 |
| pluginVersion | String of 1–32 characters identifying the originating editor version |
| name | Valid filename of 1–60 characters without leading or trailing whitespace, a leading period, control characters, slashes, backslashes or colons |

The only additional bank field is `presets`, an ordered list of 1–512 complete preset objects. The reader rejects duplicate names regardless of case. List order determines the position in the bank. Each built-in bank contains 128 entries. Init loads separately.

| Additional preset field | Type and meaning |
|---|---|
| category | String of 1–64 characters. Visible categories include Bass, Lead, Brass, Keys, Pad, Sequence, FX, Other, Pluck, Paraphonic, Arpeggio, Drone and Experimental |
| author, description | Strings of up to 128 and 2,048 characters respectively. Either can be empty |
| tags | List of up to 32 strings of 1–64 characters each |
| unitAlgorithm | Integer 1, the version of the component tolerance algorithm |
| parameters | Object containing all 111 sound settings in engine units |
| cables | List of 0–51 connections. An empty list restores internal routing |

## Parameters, tuning and cables

In [PARAMETER_MAP](PARAMETER_MAP.json), select entries whose `persistence` field includes `parameters`. The remaining host parameters automate routing. Store cutoff and rate in Hz, envelope times and delay in seconds, tuning in cents, tempo in BPM and normalized levels as fractions from 0 to 1. Follow each ID’s `minimum`, `maximum`, `increment`, `unit` and `enum`. The display curve applies only when converting control travel. [WAVEFORM_MAP](WAVEFORM_MAP.json) associates each index with its angle and symbol. For VCOs, 0 selects triangle, 1 sawtooth, 2 square and 3 pulse. Each of the four patterns has eight steps with semitone offsets, −25 for a rest and eight-bit masks for ties and ratchets.

Look up each endpoint by its logical ID in [PATCH_POINTS](PATCH_POINTS.json). Each cable requires the seven properties shown in the example. Form the ID by appending the destination to `to-`. Panel values are `front` and `rear`. The `signal` field describes the source and accepts `CV`, `audio`, `CV/audio` or `gate`. The color index is an integer from 0 to 8. An output can feed multiple destinations. Each input accepts one source. The output jacks of each multiple share the same signal. The editor manages coordinates. Each cable adds one sample of delay, including in feedback loops. See [HARDWARE_CONTROL_MAP](HARDWARE_CONTROL_MAP.json) for control positions and approximations.

## Instrument identity and project state

The defaults for `analogAmount`, `tolerance`, `pitchDrift`, `pitchVariance` and `circuitNoise` are 0.45, 0.5, 0.35, 0.3 and 0.18 respectively. Each ranges from 0 to 1. Musical noise has a separate control. The [engine map](ANALOG_ENGINE_MAP.json) documents individual deviations. Both seeds are integers from 1 to 4,194,305. This range keeps adjacent values distinct in JUCE.

- `unitSeed` sets the virtual component variations. `recalibrate` takes 0 or 1. Changing presets preserves both settings for the active unit. **Restore Unit** applies the reference stored in the preset. **Randomize Unit** requests a new unit.
- With `deterministic` set to 1, `dynamicSeed` controls the sequence of random variations. With 0, the processor uses a performance seed. To compare results, reset the engine and use the same executable, unit, sample rate and events at the same sample positions.
- Project state preserves the parameters, unit, reference, selection and view. **Favorites** and library paths remain local. Presets omit instantaneous phase, filter charge and the BBD tail.

## Migration and validation

The initial JSON format version is 1. The reader rejects unknown versions and algorithms. The [preset schema](PRESET_SCHEMA.json) and [bank schema](BANK_SCHEMA.json) use JSON Schema 2020-12. The reader also checks file sizes, syntax, port identities and conflicts before applying data. To regenerate the examples and schemas, run `build-cloud/export_presets Documentation/Examples` from the repository root. Verify the maps with `python3 Scripts/Build/maps.py --check`.

JUCE project state has its own format. When reading states older than version 3, the loader maps legacy Classics indices 13–24 to 129–140. Additional cable selectors preserve earlier ranges. The browser lists binary `.mlab` files from the root of the Presets folder under **User**. Use **Save As** to create JSON. If you keep the same name, the new copy takes precedence and the original remains intact.
