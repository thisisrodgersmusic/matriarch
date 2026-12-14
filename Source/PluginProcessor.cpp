#include "PluginProcessor.h"
#include <sstream>
static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
  juce::AudioProcessorValueTreeState::ParameterLayout result;
  auto control = [&](lab::Spec s, int version) {
    juce::NormalisableRange<float> range(float(s.low), float(s.high),
                                         float(s.step));
    if (s.low > 0 && s.high / s.low >= 100)
      range.setSkewForCentre(float(std::sqrt(s.low * s.high)));
    result.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{s.id, version}, s.id, range, float(s.initial)));
  };
  auto cable = [&](int i, int version) {
    auto name = Processor::id(lab::count + i);
    result.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{name, version}, name, 0,
        version == 1 ? lab::oldSources : lab::sources, 0));
  };
  for (int i = 0; i < lab::oldCount; i++)
    control(lab::specs[i], 1);
  for (int i = 0; i < lab::oldTargets; i++)
    cable(i, 1);
  for (int i = lab::oldCount; i < lab::count; i++)
    control(lab::specs[i], 2);
  for (int i = lab::oldTargets; i < lab::targets; i++)
    cable(i, 2);
  // Keep the original 0..22 automation range on the first 27 jacks.
  // The additional sources are active only if the primary cable is off.
  for (int i = 0; i < lab::oldTargets; ++i) {
    auto name = Processor::id(lab::count + lab::targets + i);
    result.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{name, 2}, name, 0, lab::sources - lab::oldSources,
        0));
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
  return p;
}
void Processor::set(int i, float value) {
  if (i >= lab::count && i < lab::count + lab::oldTargets) {
    auto extra = extension + i - lab::count;
    if (value > lab::oldSources) {
      set(extra, value - lab::oldSources);
      value = 0;
    } else if (raw[extra]->load() != 0)
      set(extra, 0);
  }
  auto *param = state.getParameter(id(i));
  param->beginChangeGesture();
  param->setValueNotifyingHost(param->convertTo0to1(value));
  param->endChangeGesture();
}
void Processor::load(int index) {
  if (index < 0 || index >= int(std::size(lab::names)))
    return;
  apply(lab::preset(index));
  select({index, lab::names[index], patch()});
}
bool Processor::Selection::changed(const lab::Patch &p) const {
  if (p.wires != saved.wires)
    return true;
  for (int i = 0; i < lab::count; i++)
    if (std::abs(p.value[i] - saved.value[i]) >
        1e-6 * (lab::specs[i].high - lab::specs[i].low))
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
  for (int i = 0; i < lab::count; i++)
    set(i, float(p.value[i]));
  for (int i = 0; i < lab::targets; i++)
    set(lab::count + i, float(p.wires[i]));
}
void Processor::getStateInformation(juce::MemoryBlock &dest) {
  auto xml = state.copyState().createXml();
  auto data = selection();
  xml->setAttribute("preset", data.name);
  xml->setAttribute("bank", data.factory);
  copyXmlToBinary(*xml, dest);
}
// Validate external files before applying anything. Fill omitted v2 parameters
// from defaults so that switching from a new patch to a v1 session is stable.
static bool validate(juce::XmlElement &xml, Processor &proc, lab::Patch &p) {
  if (!xml.hasTagName("MatriarchV1"))
    return false;
  constexpr int extension = lab::count + lab::targets;
  for (int i = 0; i < extension + lab::oldTargets; ++i) {
    auto name = Processor::id(i);
    auto *child = xml.getChildByAttribute("id", name);
    if (!child && ((i >= lab::oldCount && i < lab::count) ||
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
    else if (v && !p.wires[i - extension])
      p.wires[i - extension] = lab::oldSources + int(v);
  }
  return true;
}
void Processor::setStateInformation(const void *data, int bytes) {
  lab::Patch p;
  if (auto xml = getXmlFromBinary(data, bytes);
      xml && validate(*xml, *this, p)) {
    state.replaceState(juce::ValueTree::fromXml(*xml));
    auto n = xml->getIntAttribute("bank", -1);
    if (n >= 0 && n < int(std::size(lab::names)))
      select({n, lab::names[n], lab::preset(n)});
    else
      select({-1, xml->getStringAttribute("preset", "Session"), patch()});
  }
}
bool Processor::writePreset(const juce::File &file,
                            const juce::String &category) {
  Selection data{-1, file.getFileNameWithoutExtension(), patch()};
  auto xml = state.copyState().createXml();
  xml->setAttribute("preset", data.name);
  xml->setAttribute("bank", -1);
  xml->setAttribute("category", category);
  juce::MemoryBlock bytes;
  copyXmlToBinary(*xml, bytes);
  if (!file.replaceWithData(bytes.getData(), bytes.getSize()))
    return false;
  select(data);
  return true;
}
bool Processor::readPreset(const juce::File &file) {
  juce::MemoryBlock bytes;
  if (file.getSize() <= 0 || file.getSize() >= 1024 * 1024 ||
      !file.loadFileAsData(bytes))
    return false;
  auto xml = getXmlFromBinary(bytes.getData(), int(bytes.getSize()));
  lab::Patch p;
  if (!xml || !validate(*xml, *this, p))
    return false;
  apply(p);
  select({-1, file.getFileNameWithoutExtension(), patch()});
  return true;
}
void Processor::midi(const juce::MidiMessage &m) {
  if (m.isNoteOnOrOff())
    engine.keys.note(m.getNoteNumber(),
                     m.isNoteOn() ? m.getFloatVelocity() : 0);
  else if (m.isAllNotesOff() || m.isAllSoundOff())
    engine.keys = {};
  else if (m.isPitchWheel())
    engine.bend = (m.getPitchWheelValue() - 8192) / 8192.;
  else if (m.isChannelPressure())
    engine.pressure = m.getChannelPressureValue() / 127.;
  else if (m.isControllerOfType(1))
    engine.wheel = m.getControllerValue() / 127.;
  else if (m.isControllerOfType(64))
    engine.keys.sustain(m.getControllerValue() >= 64);
}
template <class T>
void Processor::render(juce::AudioBuffer<T> &b, juce::MidiBuffer &m) {
  juce::ScopedNoDenormals guard;
  auto params = patch();
  if (auto value = pitchControl.request.exchange(Wheel::idle);
      value != Wheel::idle)
    engine.bend = (value - 8192) / 8192.;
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
