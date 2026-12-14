#include "PluginProcessor.h"
static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
  juce::AudioProcessorValueTreeState::ParameterLayout result;
  for (auto s : lab::specs) {
    juce::NormalisableRange<float> range(float(s.low), float(s.high),
                                         float(s.step));
    if (s.low > 0 && s.high / s.low >= 100)
      range.setSkewForCentre(float(std::sqrt(s.low * s.high)));
    result.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{s.id, 1}, s.id, range, float(s.initial)));
  }
  for (int i = 0; i < lab::targets; i++) {
    auto name = Processor::id(lab::count + i);
    result.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{name, 1}, name, 0, lab::sources, 0));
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
  return p;
}
void Processor::set(int i, float value) {
  auto *param = state.getParameter(id(i));
  param->beginChangeGesture();
  param->setValueNotifyingHost(param->convertTo0to1(value));
  param->endChangeGesture();
}
void Processor::load(int index) {
  auto p = lab::preset(index);
  for (int i = 0; i < lab::count; i++)
    set(i, float(p.value[i]));
  for (int i = 0; i < lab::targets; i++)
    set(lab::count + i, float(p.wires[i]));
}
void Processor::getStateInformation(juce::MemoryBlock &dest) {
  copyXmlToBinary(*state.copyState().createXml(), dest);
}
void Processor::setStateInformation(const void *data, int bytes) {
  if (auto xml = getXmlFromBinary(data, bytes);
      xml && xml->hasTagName("MatriarchV1"))
    state.replaceState(juce::ValueTree::fromXml(*xml));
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
    for (int ch = 0; ch < 2; ch++)
      b.setSample(ch, i, T(frame[ch]));
  }
  m.clear();
}
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
  return new Processor;
}
template void Processor::render(juce::AudioBuffer<float> &, juce::MidiBuffer &);
template void Processor::render(juce::AudioBuffer<double> &,
                                juce::MidiBuffer &);
