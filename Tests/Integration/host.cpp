#include "PluginProcessor.h"
#include <iostream>
int main(int argc, char **argv) {
  juce::ScopedJuceInitialiser_GUI juceRuntime;
  Processor synth;
  synth.load(11);
  synth.set(lab::step1, -12);
  auto before = synth.patch();
  juce::MemoryBlock data;
  synth.getStateInformation(data);
  synth.load(0);
  if (synth.patch().wires[0] != 0)
    return 1;
  synth.setStateInformation(data.getData(), int(data.getSize()));
  auto after = synth.patch();
  if (after.wires != before.wires || after.wires[0] != 20 ||
      after.value[lab::step1] != -12)
    return 2;
  for (int i = 0; i < lab::count; i++)
    if (std::abs(after.value[i] - before.value[i]) > .001)
      return 3;
  synth.set(lab::mix, 0);
  synth.prepareToPlay(48000, 512);
  juce::AudioBuffer<double> audio(2, 512);
  juce::MidiBuffer midi;
  midi.addEvent(juce::MidiMessage::noteOn(1, 60, 1.f), 127);
  synth.processBlock(audio, midi);
  std::cout << "pre " << audio.getMagnitude(0, 127) << " first "
            << audio.getSample(0, 127) << " peak "
            << audio.getMagnitude(127, 385) << "\n";
  if (audio.getMagnitude(0, 127) > 1e-9 ||
      std::abs(audio.getSample(0, 127)) < 1e-12 ||
      audio.getMagnitude(127, 385) < .001)
    return 4;
  juce::AudioBuffer<float> other(2, 79);
  synth.processBlock(other, midi);
  if (!(other.getMagnitude(0, 79) > .001f))
    return 5;
  synth.releaseResources();
  if (argc > 1) {
    std::unique_ptr<juce::AudioProcessorEditor> editor(synth.createEditor());
    auto image = editor->createComponentSnapshot(editor->getLocalBounds());
    juce::FileOutputStream file(
        juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]));
    file.setPosition(0);
    file.truncate();
    if (!juce::PNGImageFormat().writeImageToStream(image, file))
      return 6;
  }
}
