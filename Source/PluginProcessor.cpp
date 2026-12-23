#include "PluginProcessor.h"
#include "Presets/Format.h"
#include <set>
#include <sstream>
static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
  juce::AudioProcessorValueTreeState::ParameterLayout result;
  auto control = [&](lab::Spec s, int version) {
    // A 2^22 span keeps adjacent seed values distinct across JUCE float
    // normalization and the parameter tree’s relative equality threshold.
    if (s.high == 4194305 && s.step == 1) {
      result.add(std::make_unique<juce::AudioParameterInt>(
          juce::ParameterID{s.id, version}, s.id, 1, int(s.high),
          int(s.initial)));
      return;
    }
    juce::NormalisableRange<float> range(float(s.low), float(s.high),
                                         float(s.step));
    if (s.step == 0 && s.low > 0 && s.high / s.low >= 100)
      range.setSkewForCentre(float(std::sqrt(s.low * s.high)));
    result.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{s.id, version}, s.id, range, float(s.initial)));
  };
  auto cable = [&](int i, int version) {
    auto name = Processor::id(lab::count + i);
    result.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{name, version}, name, 0,
        version == 1   ? lab::oldSources
        : version == 2 ? lab::v2Sources
                       : lab::sources,
        0));
  };
  for (int i = 0; i < lab::oldCount; i++)
    control(lab::specs[i], 1);
  for (int i = 0; i < lab::oldTargets; i++)
    cable(i, 1);
  for (int i = lab::oldCount; i < lab::v2Count; i++)
    control(lab::specs[i], 2);
  for (int i = lab::oldTargets; i < lab::v2Targets; i++)
    cable(i, 2);
  // Keep the original 0..22 automation range on the first 27 jacks.
  // The additional sources are active only if the primary cable is off.
  for (int i = 0; i < lab::oldTargets; ++i) {
    auto name = Processor::id(lab::count + lab::targets + i);
    result.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{name, 2}, name, 0, lab::v2Sources - lab::oldSources,
        0));
  }
  for (int i = lab::v2Count; i < lab::count; ++i)
    control(lab::specs[i], 3);
  for (int i = lab::v2Targets; i < lab::targets; ++i)
    cable(i, 3);
  for (int i = 0; i < lab::v2Targets; ++i) {
    auto name = Processor::id(lab::count + lab::targets + lab::oldTargets + i);
    result.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{name, 3}, name, 0, lab::sources - lab::v2Sources, 0));
  }
  return result;
}
Processor::Processor()
    : AudioProcessor(BusesProperties().withOutput(
          "Stereo", juce::AudioChannelSet::stereo(), true)),
      state(*this, nullptr, "MatriarchV1", layout()) {
  for (int i = 0; i < int(raw.size()); i++)
    raw[i] = state.getRawParameterValue(id(i));
}
lab::Patch Processor::patch() const {
  lab::Patch p;
  for (int i = 0; i < lab::count; i++)
    p.value[i] = raw[i]->load();
  for (int i = 0; i < lab::targets; i++)
    p.wires[i] = int(raw[i + lab::count]->load());
  for (int i = 0; i < lab::oldTargets; ++i)
    if (!p.wires[i])
      if (int extra = int(raw[extension + i]->load()))
        p.wires[i] = lab::oldSources + extra;
  for (int i = 0; i < lab::v2Targets; ++i)
    if (!p.wires[i])
      if (int extra = int(raw[rear + i]->load()))
        p.wires[i] = lab::v2Sources + extra;
  for (int i = 0; i < lab::targets; ++i)
    p.colors[i] = cableColors[i].load();
  return p;
}
void Processor::set(int i, float value) {
  ++graphVersion;
  assign(i, value);
  ++graphVersion;
}
void Processor::assign(int i, float value) {
  if (i >= lab::count && i < lab::count + lab::v2Targets) {
    int extra = rear + i - lab::count;
    if (value > lab::v2Sources) {
      assign(extra, value - lab::v2Sources);
      value = 0;
    } else if (raw[extra]->load() != 0)
      assign(extra, 0);
  }
  if (i >= lab::count && i < lab::count + lab::oldTargets) {
    auto extra = extension + i - lab::count;
    if (value > lab::oldSources) {
      assign(extra, value - lab::oldSources);
      value = 0;
    } else if (raw[extra]->load() != 0)
      assign(extra, 0);
  }
  auto *param = state.getParameter(id(i));
  param->beginChangeGesture();
  param->setValueNotifyingHost(param->convertTo0to1(value));
  param->endChangeGesture();
}
void Processor::applySound(lab::Patch p, bool restoreUnit) {
  if (!restoreUnit) {
    p.value[lab::unitSeed] = raw[lab::unitSeed]->load();
    p.value[lab::recalibrate] = raw[lab::recalibrate]->load();
  }
  apply(p);
}
bool Processor::restoreReferenceUnit() {
  auto selected = selection();
  auto ref = selected.referenceUnit;
  if (ref < 1 || ref > 4194305)
    return false;
  set(lab::unitSeed, float(ref));
  set(lab::recalibrate, float(selected.referenceCalibration));
  return true;
}
void Processor::applyPreset(const lab::Patch &p, const juce::String &name,
                            bool restoreUnit) {
  applySound(p, restoreUnit);
  select({-1,
          name,
          patch(),
          int(p.value[lab::unitSeed]),
          {},
          int(p.value[lab::recalibrate])});
}
void Processor::load(int index, bool restoreUnit) {
  if (index < 0 || index >= int(std::size(lab::names)))
    return;
  auto p = lab::preset(index);
  applySound(p, restoreUnit);
  select({index,
          juce::String::fromUTF8(lab::names[index]),
          patch(),
          int(p.value[lab::unitSeed]),
          {},
          int(p.value[lab::recalibrate])});
}
bool Processor::Selection::changed(const lab::Patch &p) const {
  if (p.wires != saved.wires || p.colors != saved.colors)
    return true;
  for (int i = 0; i < lab::count; i++)
    if (std::abs(p.value[i] - saved.value[i]) >
        (lab::specs[i].step ? .49
                            : 1e-6 * (lab::specs[i].high - lab::specs[i].low)))
      return true;
  return false;
}
Processor::Selection Processor::selection() const {
  juce::ScopedLock lock(selectionGuard);
  return current;
}
void Processor::select(const Selection &data) {
  juce::ScopedLock lock(selectionGuard);
  current = data;
  ++revision;
}
void Processor::apply(const lab::Patch &p) {
  ++graphVersion;
  for (int i = 0; i < lab::count; ++i)
    assign(i, float(p.value[i]));
  for (int i = 0; i < lab::targets; ++i) {
    assign(lab::count + i, float(p.wires[i]));
    setColor(i, p.colors[i]);
  }
  ++graphVersion;
}
void Processor::getStateInformation(juce::MemoryBlock &dest) {
  auto xml = state.copyState().createXml();
  auto data = selection();
  xml->setAttribute("preset", data.name);
  xml->setAttribute("bank", data.factory);
  xml->setAttribute("schema", 3);
  xml->setAttribute("unitAlgorithm", 1);
  xml->setAttribute("referenceCalibration", data.referenceCalibration);
  xml->setAttribute("referenceUnit", data.referenceUnit);
  xml->setAttribute("sourceKey", data.sourceKey);
  xml->setAttribute("uiWidth", uiWidth.load());
  xml->setAttribute("showRear", showRear.load());
  xml->setAttribute("hideWires", hideWires.load());
  for (int i = 0; i < lab::targets; ++i)
    xml->setAttribute("color_" + juce::String(i), cableColors[i].load());
  copyXmlToBinary(*xml, dest);
}
// Validate external files before applying anything. Fill omitted v2 parameters
// from defaults so that switching from a new patch to a v1 session is stable.
static bool validate(juce::XmlElement &xml, Processor &proc, lab::Patch &p) {
  if (!xml.hasTagName("MatriarchV1"))
    return false;
  constexpr int extension = lab::count + lab::targets;
  constexpr int rear = extension + lab::oldTargets;
  int schema = xml.getIntAttribute("schema", 1);
  if (schema < 1 || schema > 3 || xml.getIntAttribute("unitAlgorithm", 1) != 1)
    return false;
  std::set<juce::String> seen;
  for (auto *child : xml.getChildIterator())
    if (!child->hasTagName("PARAM") ||
        !seen.insert(child->getStringAttribute("id")).second)
      return false;
  if (schema == 3 && seen.size() != rear + lab::v2Targets)
    return false;
  for (int i = 0; i < lab::targets; ++i) {
    int c = xml.getIntAttribute("color_" + juce::String(i), 0);
    if (c < 0 || c > 8)
      return false;
    p.colors[i] = c;
  }
  for (int i = 0; i < rear + lab::v2Targets; ++i) {
    auto name = Processor::id(i);
    auto *child = xml.getChildByAttribute("id", name);
    if (!child && schema < 3 &&
        ((i >= lab::oldCount && i < lab::count) ||
         i >= lab::count + lab::oldTargets)) {
      child = xml.createNewChildElement("PARAM");
      child->setAttribute("id", name);
      child->setAttribute("value", i < lab::count ? lab::specs[i].initial : 0.);
    }
    if (!child || !child->hasTagName("PARAM"))
      return false;
    std::istringstream input(child->getStringAttribute("value").toStdString());
    input.imbue(std::locale::classic());
    double v;
    if (!(input >> v) || input.peek() != std::char_traits<char>::eof() ||
        !std::isfinite(v))
      return false;
    auto range = proc.state.getParameter(name)->getNormalisableRange();
    // A decimal round trip of a float can move a value by one ULP.
    if (float(v) < std::nextafter(range.start, -INFINITY) ||
        float(v) > std::nextafter(range.end, INFINITY))
      return false;
    if (range.interval > 0) {
      if (std::abs(v - std::round(v)) > 1e-6)
        return false;
      v = std::round(v);
    }
    v = std::clamp(v, double(range.start), double(range.end));
    if (i < lab::count)
      p.value[i] = v;
    else if (i < extension)
      p.wires[i - lab::count] = int(v);
    else if (i >= rear) {
      if (v && !p.wires[i - rear])
        p.wires[i - rear] = lab::v2Sources + int(v);
    } else if (v && !p.wires[i - extension])
      p.wires[i - extension] = lab::oldSources + int(v);
  }
  return true;
}
void Processor::setStateInformation(const void *data, int bytes) {
  lab::Patch p;
  if (auto xml = getXmlFromBinary(data, bytes);
      xml && validate(*xml, *this, p)) {
    ++graphVersion;
    state.replaceState(juce::ValueTree::fromXml(*xml));
    for (int i = 0; i < lab::targets; ++i)
      setColor(i, p.colors[i]);
    ++graphVersion;
    uiWidth = std::clamp(xml->getIntAttribute("uiWidth", defaultUiWidth),
                         856, 3424);
    showRear = xml->getBoolAttribute("showRear");
    hideWires = xml->getBoolAttribute("hideWires");
    auto n = xml->getIntAttribute("bank", -1);
    if (xml->getIntAttribute("schema", 1) < 3 && n >= 13 && n <= 24)
      n += 116;
    int ref = std::clamp(xml->getIntAttribute("referenceUnit", 1), 1, 4194305);
    int calibration = xml->getBoolAttribute("referenceCalibration");
    if (n >= 0 && n < int(std::size(lab::names)))
      select({n,
              juce::String::fromUTF8(lab::names[n]),
              lab::preset(n),
              ref,
              {},
              calibration});
    else
      select({-1, xml->getStringAttribute("preset", "Session"), patch(), ref,
              xml->getStringAttribute("sourceKey"), calibration});
  }
}
juce::Result Processor::writePreset(const juce::File &file,
                                    const juce::String &category) {
  native::Preset data;
  if (file.existsAsFile() && native::read(file, data).failed())
    return juce::Result::fail("Cannot read existing preset. Use a new name");
  data.name = file.getFileNameWithoutExtension();
  data.category = category;
  data.patch = patch();
  if (auto r = native::write(file, data); r.failed())
    return r;
  select({-1,
          data.name,
          data.patch,
          int(data.patch.value[lab::unitSeed]),
          {},
          int(data.patch.value[lab::recalibrate])});
  return juce::Result::ok();
}
bool Processor::readPreset(const juce::File &file, bool restoreUnit) {
  if (file.hasFileExtension("matriarch")) {
    native::Preset data;
    if (native::read(file, data).failed())
      return false;
    applyPreset(data.patch, data.name, restoreUnit);
    return true;
  }
  juce::MemoryBlock bytes;
  if (file.getSize() <= 0 || file.getSize() >= 1024 * 1024 ||
      !file.loadFileAsData(bytes))
    return false;
  auto xml = getXmlFromBinary(bytes.getData(), int(bytes.getSize()));
  lab::Patch p;
  if (!xml || !validate(*xml, *this, p))
    return false;
  applyPreset(p, file.getFileNameWithoutExtension(), restoreUnit);
  return true;
}
// MIDI has 8192 steps below center and 8191 above it. Reach both endpoints.
static double normalizedBend(int value) {
  return (value - 8192) / (value < 8192 ? 8192.0 : 8191.0);
}
void Processor::midi(const juce::MidiMessage &m) {
  if (m.isNoteOnOrOff())
    engine.keys.note(m.getNoteNumber(),
                     m.isNoteOn() ? m.getFloatVelocity() : 0);
  else if (m.isAllNotesOff() || m.isAllSoundOff())
    engine.keys = {};
  else if (m.isPitchWheel())
    engine.bend = normalizedBend(m.getPitchWheelValue());
  else if (m.isChannelPressure())
    engine.pressure = m.getChannelPressureValue() / 127.;
  else if (m.isControllerOfType(1))
    engine.wheel = m.getControllerValue() / 127.;
  else if (m.isControllerOfType(11))
    engine.expression = m.getControllerValue() / 127.;
  else if (m.isControllerOfType(64))
    engine.keys.sustain(m.getControllerValue() >= 64);
}
template <class T>
void Processor::render(juce::AudioBuffer<T> &b, juce::MidiBuffer &m) {
  juce::ScopedNoDenormals guard;
  // A change of preset may update several hundred parameters. Never wait
  // for the controller on the audio thread or play a partially loaded graph.
  auto version = graphVersion.load();
  if (!(version & 1u)) {
    auto candidate = patch();
    if (graphVersion.load() == version)
      audioPatch = candidate;
  }
  auto params = audioPatch;
  if (!params.value[lab::deterministic])
    params.value[lab::dynamicSeed] = performanceSeed;
  if (auto value = pitchControl.request.exchange(Wheel::idle);
      value != Wheel::idle)
    engine.bend = normalizedBend(value);
  if (auto value = modControl.request.exchange(Wheel::idle);
      value != Wheel::idle)
    engine.wheel = value / 127.;
  for (int n = 0; n < 128; n++) {
    int vel = keyboard[n].load();
    if (vel != previous[n])
      engine.keys.note(n, vel / 127.);
    previous[n] = vel;
  }
  auto event = m.begin();

  for (int i = 0; i < b.getNumSamples(); i++) {
    while (event != m.end() && (*event).samplePosition <= i) {
      auto meta = *event;
      if (meta.numBytes <= 3)
        midi(meta.getMessage());
      ++event;
    }
    auto frame = engine.tick(params);
    for (int ch = 0; ch < 2; ch++) {
      b.setSample(ch, i, T(frame[ch]));
    }
  }
  uint64_t notes = 0;
  for (int i = 0; i < 49; i++)
    if (engine.keys.down[36 + i])
      notes |= uint64_t(1) << i;
  litKeys.store(notes, std::memory_order_relaxed);
  sequenceStep =
      engine.keys.size && params.value[lab::mode] == 2 ? int(engine.index) : -1;
  pitchControl.position = float(engine.bend);
  modControl.position = float(engine.wheel);
  lfoSignal = float(engine.volts[5] / 5);
  m.clear();
}
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
  return new Processor;
}
template void Processor::render(juce::AudioBuffer<float> &, juce::MidiBuffer &);
template void Processor::render(juce::AudioBuffer<double> &,
                                juce::MidiBuffer &);
