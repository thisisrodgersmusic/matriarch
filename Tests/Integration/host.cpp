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
    synth.load(0);
    std::unique_ptr<juce::AudioProcessorEditor> editor(synth.createEditor());
    for (int width : {824, 1236, 1648}) {
      editor->setSize(width, width * 928 / 1648);
      auto shot = editor->createComponentSnapshot(editor->getLocalBounds());
      auto colour = [&](int x, int y) {
        return shot.getPixelAt(x * width / 1648, y * width / 1648);
      };
      if (!shot.isValid() || colour(210, 640).getBlue() < 190 ||
          colour(298, 300).getRed() < 220 || colour(400, 890).getRed() < 200 ||
          colour(425, 725).getRed() > 65)
        return 7;
    }
    auto image = editor->createComponentSnapshot(editor->getLocalBounds());
    juce::FileOutputStream file(
        juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]));
    file.setPosition(0);
    file.truncate();
    if (!juce::PNGImageFormat().writeImageToStream(image, file))
      return 6;
  }
}
