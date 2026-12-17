#include "Presets/Bank.h"
#include "Presets/Format.h"
#include <iostream>

namespace {
using namespace native;
using Fields = std::initializer_list<std::pair<const char *, var>>;
var object(Fields fields) {
  var v(new DynamicObject());
  for (auto &[key, val] : fields)
    v.getDynamicObject()->setProperty(key, val);
  return v;
}
var constant(const var &v) { return object({{"const", v}}); }
var string(int max, bool required = true) {
  auto v = object({{"type", "string"}, {"maxLength", max}});
  if (required)
    v.getDynamicObject()->setProperty("pattern", R"(\S)");
  return v;
}
var closed(var props) {
  Array<var> required;
  for (auto &field : props.getDynamicObject()->getProperties())
    required.add(field.name.toString());
  return object({{"type", "object"},
                 {"additionalProperties", false},
                 {"properties", props},
                 {"required", required}});
}
var schema(bool bank) {
  auto controls = object({});
  for (const auto &spec : lab::specs) {
    auto rule = object({{"type", spec.step ? "integer" : "number"},
                        {"minimum", spec.low},
                        {"maximum", spec.high}});
    controls.getDynamicObject()->setProperty(spec.id, rule);
  }
  // Infer the panel, signal and ID fields from the exact graph seen by the
  // codec.
  Array<var> sources, targets, limits;
  for (int i = 0; i < lab::sources; i++) {
    auto props =
        object({{"source", constant(lab::outputs[i])},
                {"sourcePanel", constant(native::detail::sourcePanel(i))},
                {"signal", constant(native::detail::signal(i))}});
    sources.add(object({{"properties", props}}));
  }
  for (int i = 0; i < lab::targets; i++) {
    auto destination = constant(lab::inputs[i]);
    auto props = object(
        {{"destination", destination},
         {"destinationPanel", constant(native::detail::destinationPanel(i))},
         {"id", constant(native::detail::cableID(i))}});
    targets.add(object({{"properties", props}}));
    auto match =
        object({{"properties", object({{"destination", destination}})}});
    limits.add(
        object({{"contains", match}, {"minContains", 0}, {"maxContains", 1}}));
  }
  auto wire = closed(object(
      {{"id", true},
       {"source", true},
       {"destination", true},
       {"sourcePanel", true},
       {"destinationPanel", true},
       {"signal", true},
       {"color",
        object({{"type", "integer"}, {"minimum", 0}, {"maximum", 8}})}}));
  wire.getDynamicObject()->setProperty(
      "allOf",
      Array<var>{object({{"oneOf", sources}}), object({{"oneOf", targets}})});
  auto name = string(60);
  name.getDynamicObject()->setProperty(
      "pattern", R"(^(?![.\s])(?!.*\s$)[^/\\:\x00-\x1f\x7f]+$)");
  auto cables = object({{"type", "array"},
                        {"items", wire},
                        {"maxItems", lab::targets},
                        {"allOf", limits}});
  auto tags =
      object({{"type", "array"}, {"items", string(64)}, {"maxItems", 32}});
  auto version = constant(native::detail::formatVersion);
  auto schema =
      closed(object({{"format", constant("matriarch")},
                     {"formatVersion", version},
                     {"pluginVersion", string(32)},
                     {"unitAlgorithm", constant(native::detail::unitAlgorithm)},
                     {"name", name},
                     {"category", string(64)},
                     {"description", string(2048, false)},
                     {"author", string(128, false)},
                     {"tags", tags},
                     {"parameters", closed(controls)},
                     {"cables", cables}}));
  if (bank) {
    auto list = object({{"type", "array"},
                        {"items", schema},
                        {"minItems", 1},
                        {"maxItems", native::detail::bankLimit}});
    schema = closed(object({{"format", constant("matriarchbank")},
                            {"formatVersion", version},
                            {"pluginVersion", string(32)},
                            {"name", name},
                            {"presets", list}}));
  }
  schema.getDynamicObject()->setProperty(
      "$schema", "https://json-schema.org/draft/2020-12/schema");
  return schema;
}

bool same(const Preset &s, const Preset &t) {
  if (s.name != t.name || s.category != t.category || s.author != t.author ||
      s.tags != t.tags || s.description != t.description ||
      s.patch.wires != t.patch.wires)
    return false;
  for (int d = 0; d < lab::targets; d++)
    if (s.patch.wires[d] && s.patch.colors[d] != t.patch.colors[d])
      return false;
  for (int i = 0; i < lab::count; ++i)
    if (std::abs(s.patch.value[i] - t.patch.value[i]) > 1e-9)
      return false;
  return true;
}
bool same(const Bank &a, const Bank &b) {
  if (a.name != b.name || a.presets.size() != b.presets.size())
    return false;
  for (size_t i = 0; i < a.presets.size(); ++i)
    if (!same(a.presets[i], b.presets[i]))
      return false;
  return true;
}
template <typename T>
bool roundTrip(const File &dir, const T &original, const char *ext) {
  auto f = dir.getChildFile(original.name + ext);
  T loaded;
  auto r = native::write(f, original);
  if (r.wasOk())
    r = native::read(f, loaded);
  if (r.failed() || !same(original, loaded)) {
    std::cerr << original.name << " round trip failed. " << r.getErrorMessage()
              << "\n";
    return false;
  }
  return true;
}
Preset program(int index) {
  auto name = String::fromUTF8(lab::names[index]);
  String description;
  if (index >= lab::factoryCount)
    description =
        "Ref. " +
        String::fromUTF8(lab::classics[index - lab::factoryCount].artist);
  return {name,
          lab::category(index),
          "Matriarch Lab",
          description,
          {index >= lab::factoryCount ? "Classics" : "Factory"},
          lab::preset(index)};
}
Bank examples() {
  Bank b{"Example Bank", {}};
  auto add = [&](int index, String name, String description) -> lab::Patch & {
    auto &p = b.presets.emplace_back(program(index));
    p.name = name;
    p.description = description;
    p.tags = {"Example", p.category};
    return p.patch;
  };
  auto cable = [](lab::Patch &p, const char *source, const char *destination,
                  int colour) {
    auto src = native::detail::findPort(lab::outputs, source);
    auto d = native::detail::findPort(lab::inputs, destination);
    if (src < 0 || d < 0)
      throw std::runtime_error("Unknown patch point");
    p.wires[d] = src + 1;
    p.colors[d] = colour;
  };
  add(0, "Init", "Starting point with all jacks normalled.");
  add(1, "Analog Bass", "Low saw with fast filter decay.");
  add(3, "Classic Lead", "Lead with portamento and vibrato.");
  auto &m =
      add(11, "Complex Modular",
          "VCO2 modulates pitch via Att1. Aux modulates cutoff via Att2.");
  m.value[lab::atten2] = .11;
  cable(m, "Aux", "AttIn2", 2);
  cable(m, "Att2", "Cut1", 3);
  auto &seq = add(6, "Paraphonic Sequence",
                  "Hold a chord. Pattern 1 transposes all four oscillators.");
  seq.value[lab::voices] = 2;
  seq.value[lab::ties1] = 4;
  seq.value[lab::ratchets1] = 32;
  auto &rear = add(12, "Rear Patched Example",
                   "MIDI CC11 controls feedback of the second delay line.");
  rear.value[lab::feedback] = .12;
  rear.value[lab::ping] = 0;
  cable(rear, "Expression", "Feedback2", 5);
  auto &both = add(9, "Front Rear Routing",
                   "Pressure feeds the cutoff pair. A slow LFO modulates "
                   "feedback on delay 2.");
  both.value[lab::mix] = .38;
  both.value[lab::atten1] = .26;
  both.value[lab::atten3] = .18;
  cable(both, "Pressure", "AttIn1", 4);
  cable(both, "Att1", "Cut1", 2);
  cable(both, "Att1", "Cut2", 2);
  cable(both, "LFO", "AttIn3", 6);
  cable(both, "Att3", "Feedback2", 5);
  add(12, "Stereo BBD Atmosphere",
      "Sustained stereo echoes with cross feedback.");
  auto &drift = add(0, "Analog Drift Test",
                    "Hold a note. Slow drift with component spread and note "
                    "variance disabled.");
  drift.value[lab::analogAmount] = drift.value[lab::pitchDrift] = 1;
  drift.value[lab::pitchVariance] = drift.value[lab::tolerance] =
      drift.value[lab::circuitNoise] = 0;
  auto &unit = add(0, "Component Tolerance Test",
                   "Restore the reference unit to compare static differences.");
  unit.value[lab::analogAmount] = unit.value[lab::tolerance] = 1;
  unit.value[lab::unitSeed] = 931;
  unit.value[lab::pitchDrift] = unit.value[lab::pitchVariance] =
      unit.value[lab::circuitNoise] = 0;
  auto &repeat = add(6, "Deterministic Render Test",
                     "Restore the reference unit, start a clean render and "
                     "send the same MIDI events.");
  repeat.value[lab::unitSeed] = 177;
  repeat.value[lab::dynamicSeed] = 58567;
  repeat.value[lab::deterministic] = 1;
  return b;
}

bool checkStepRounding() {
  juce::TemporaryFile tmp(".matriarch");
  auto f = tmp.getFile();
  auto p = program(0);
  p.patch.value[lab::step4] = 3.000001907348633;
  p.patch.value[lab::step2] = 6.999999523162842;
  p.patch.value[lab::step1] = -2.384185791015625e-7;
  native::Preset loaded;
  if (!write(f, p) || !read(f, loaded) || !same(loaded, program(0)))
    return false;
  auto good = f.loadFileAsString();
  p.patch.value[lab::step4] = 3.5;
  if (!write(f, p).getErrorMessage().contains("step4") ||
      f.loadFileAsString() != good)
    return false;
  // Never round untrusted fractional values during import.
  auto obj = JSON::parse(good);
  obj["parameters"].getDynamicObject()->setProperty("step4", 3.0000019);
  return f.replaceWithText(JSON::toString(obj)) && read(f, loaded).failed();
}

bool rejectInvalidFiles(const Bank &b) {
  juce::TemporaryFile tmp(".matriarchbank");
  auto &f = tmp.getFile();
  Bank copy = b;
  auto corrupt = [&](const String &json) {
    return f.replaceWithData(json.toRawUTF8(), json.getNumBytesAsUTF8()) &&
           read(f, copy).failed() && same(copy, b);
  };
  var obj;
  if (native::detail::encode(b, obj).failed())
    return false;
  auto good = JSON::toString(obj, true);
  if (!corrupt(good + " trailing") ||
      !corrupt("{\"name\":\"X\"," + good.substring(1)) ||
      !corrupt(good.dropLastCharacters(1) + ",}") ||
      !corrupt(String::repeatedString("[", 1000)))
    return false;
  for (auto pair :
       {std::pair{"Pressure", "NotAnOutput"}, {"Feedback2", "UnknownInput"}})
    if (!corrupt(good.replace(pair.first, pair.second)))
      return false;
  auto bad = b;
  bad.presets.back().patch.value[lab::wave3] = 1.5;
  if (!write(f, bad).getErrorMessage().contains("wave3"))
    return false;
  auto &last =
      obj.getDynamicObject()->getProperty("presets").getArray()->getReference(
          int(b.presets.size()) - 1);
  last["parameters"].getDynamicObject()->setProperty("unitSeed", 0);
  if (!corrupt(JSON::toString(obj)))
    return false;
  auto &edges = obj["presets"].getArray()->getReference(5)["cables"];
  auto duplicate = edges.getArray()->getReference(0);
  edges.getArray()->add(duplicate);
  last["parameters"].getDynamicObject()->setProperty("unitSeed", 1);
  return corrupt(JSON::toString(obj));
}
} // namespace
int main(int argc, char **argv) {
  if (argc != 2)
    return 1;
  auto dir = juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]);
  if (dir.createDirectory().failed())
    return 2;
  if (!checkStepRounding())
    return 9;
  auto refs = examples();
  for (auto &p : refs.presets)
    if (!roundTrip(dir, p, ".matriarch"))
      return 3;
  if (!roundTrip(dir, refs, ".matriarchbank") || !rejectInvalidFiles(refs))
    return 4;
  for (bool isBank : {false, true}) {
    auto path = dir.getParentDirectory().getChildFile(
        isBank ? "BANK_SCHEMA.json" : "PRESET_SCHEMA.json");
    if (!path.replaceWithText(juce::JSON::toString(schema(isBank)) + "\n",
                              false, false, "\n"))
      return 5;
  }
  Bank factory{"Factory", {}}, classics{"Classics", {}};
  for (int i = 1; i < lab::bankSize; i++) {
    auto p = program(i);
    var obj;
    if (native::detail::encode(p, obj).failed() ||
        !native::detail::validName(p.name)) {
      std::cerr << "Invalid program " << p.name << "\n";
      return 6;
    }
    (i < lab::factoryCount ? factory : classics)
        .presets.push_back(std::move(p));
  }
  if (!roundTrip(dir, factory, ".matriarchbank") ||
      !roundTrip(dir, classics, ".matriarchbank"))
    return 7;
  std::cout << refs.presets.size() << " examples, " << factory.presets.size()
            << " factory, " << classics.presets.size()
            << " classics and 3 banks passed. Malformed files rejected.\n";
  return factory.presets.size() == 128 && classics.presets.size() == 128 ? 0
                                                                         : 8;
}
