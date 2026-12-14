#include "Presets/Library.h"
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
      after.value[lab::step1] != -12) {
    std::cerr << "state wire " << after.wires[0] << " step "
              << after.value[lab::step1] << "\n";
    return 2;
  }
  for (int i = 0; i < lab::count; i++)
    if (std::abs(after.value[i] - before.value[i]) > .001) {
      std::cerr << lab::specs[i].id << " changed from " << before.value[i]
                << " to " << after.value[i] << "\n";
      return 3;
    }
  // Reconstruct the old state shape without extension controls or routing.
  auto oldState = std::make_unique<juce::XmlElement>("MatriarchV1");
  auto full = Processor::getXmlFromBinary(data.getData(), int(data.getSize()));
  for (int i = 0; i < lab::oldCount + lab::oldTargets; ++i) {
    auto id =
        Processor::id(i < lab::oldCount ? i : lab::count + i - lab::oldCount);
    auto *param = synth.state.getParameter(id);
    if (!param || param->getParameterIndex() != i)
      return 9;
    oldState->addChildElement(
        new juce::XmlElement(*full->getChildByAttribute("id", id)));
  }
  if (synth.state.getParameter("patch_Pitch1")->convertFrom0to1(20.f / 22) !=
      20)
    return 10;
  juce::MemoryBlock legacy;
  Processor::copyXmlToBinary(*oldState, legacy);
  synth.set(lab::sync, 1);
  synth.set(lab::count, lab::sources);
  if (synth.patch().wires[0] != lab::sources)
    return 11;
  synth.setStateInformation(legacy.getData(), int(legacy.getSize()));
  if (synth.patch().wires != before.wires ||
      synth.patch().value[lab::sync] != 0 ||
      synth.patch().value[lab::sequencer] != 1) {
    std::cerr << "legacy wire " << synth.patch().wires[0] << " sync "
              << synth.patch().value[lab::sync] << " bank "
              << synth.patch().value[lab::sequencer] << "\n";
    return 12;
  }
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
  // Local catalog, separate instances for persistence checks.
  juce::TemporaryFile temp;
  auto root = temp.getFile();
  PresetLibrary lib(root);
  lib.refresh();
  using L = PresetLibrary;
  if (lib.filter(L::Factory, 0, {}).size() != 13 ||
      lib.filter(L::Classics, 0, {}).size() != 12 ||
      lib.filter(L::Classics, 3, "halen").size() != 1 ||
      !lib.filter(L::Favorites, 0, {}).empty())
    return 20;
  if (!lib.toggle(lib.entries[lab::factoryCount + 2]))
    return 21;
  synth.load(lab::factoryCount + 3);
  synth.set(lab::seq3Step2, -5);
  synth.set(lab::count + 3, lab::sources);
  auto edited = synth.patch();
  if (!lib.save(synth, "Test Pad", 5, false) ||
      lib.save(synth, "Test Pad", 5, false) ||
      lib.save(synth, "../bad", 1, false) || !lib.toggle(lib.entries.back()))
    return 22;
  PresetLibrary fresh(root);
  fresh.refresh();
  auto users = fresh.filter(L::User, 5, "pad");
  if (fresh.filter(L::Favorites, 0, {}).size() != 2 || users.size() != 1)
    return 23;
  synth.load(0);
  if (!synth.readPreset(fresh.entries[users[0]].file) ||
      synth.patch().wires != edited.wires ||
      synth.selection().name != "Test Pad" ||
      synth.patch().value[lab::seq3Step2] != -5) {
    std::cerr << "user name " << synth.selection().name << " step "
              << synth.patch().value[lab::seq3Step2] << " extra "
              << synth.patch().wires[3] << "\n";
    return 24;
  }
  juce::MemoryBlock saved;
  synth.getStateInformation(saved);
  synth.load(1);
  synth.setStateInformation(saved.getData(), int(saved.getSize()));
  if (synth.selection().name != "Test Pad" ||
      synth.selection().changed(synth.patch()))
    return 25;
  if (!fresh.toggle(fresh.entries.back()) ||
      fresh.filter(L::Favorites, 0, {}).size() != 1)
    return 26;
  std::cout << "Factory, classic, user and favorite libraries passed\n";
  if (argc > 1) {
    synth.load(lab::factoryCount + 2);
    std::unique_ptr<juce::AudioProcessorEditor> editor(synth.createEditor());
    auto *face = editor->getChildComponent(0);
    if (!face || face->getNumChildComponents() != 1)
      return 30;
    auto *rail = face->getChildComponent(0);
    auto mouse = [](juce::Component *component, float x, float y,
                    int flags = 0) {
      return juce::MouseEvent(
          juce::Desktop::getInstance().getMainMouseSource(), {x, y},
          juce::ModifierKeys::leftButtonModifier | flags, 0, 0, 0, 0, 0,
          component, component, {}, {x, y}, {}, 1, false);
    };
    auto click = [&](juce::Component *component, float x, float y) {
      auto e = mouse(component, x, y);
      component->mouseDown(e);
      component->mouseUp(e);
    };
    face->mouseDown(mouse(face, 250, 690));
    if (!synth.keyboard[36])
      return 31;
    face->mouseDrag(mouse(face, 282, 510));
    if (synth.keyboard[36] || !synth.keyboard[37])
      return 32;
    face->mouseUp(mouse(face, 282, 510));
    if (synth.keyboard[37])
      return 33;
    face->mouseDown(mouse(face, 468, 58));
    face->mouseUp(mouse(face, 766, 58));
    if (synth.patch().wires[8] != 9)
      return 34;
    click(face, 766, 58);
    if (synth.patch().wires[8])
      return 35;
    face->mouseDown(mouse(face, 96, 92, juce::ModifierKeys::altModifier));
    face->mouseUp(mouse(face, 766, 58));
    if (synth.patch().wires[8] != 5)
      return 43;
    click(face, 1251, 165);
    if (synth.patch().value[lab::fSustain] < .98)
      return 36;
    click(face, 451, 237);
    if (synth.patch().value[lab::sync] != 1)
      return 37;
    click(rail, 50, 21); // factory
    if (synth.selection().factory != 0)
      return 38;
    click(rail, 150, 21); // classics
    click(rail, 572, 21); // bass
    click(rail, 936, 21); // next
    if (synth.selection().name != "Chameleon")
      return 39;
    click(rail, 1140, 21);
    auto *edit = dynamic_cast<juce::TextEditor *>(rail->getChildComponent(0));
    if (!edit || !edit->isVisible())
      return 40;
    click(rail, 1010, 21);
    if (edit->isVisible() || synth.selection().name != "Chameleon")
      return 41;
    click(rail, 150, 21); // all categories
    click(rail, 936, 21);
    if (synth.selection().name != "Jump")
      return 42;
    std::cout << "Single panel, keys, patch cord, slider, sync, banks, "
                 "categories and inline editor passed\n";
    for (int width : {856, 1284, 1712}) {
      editor->setSize(width, width * 752 / 1712);
      auto shot = editor->createComponentSnapshot(editor->getLocalBounds());
      auto colour = [&](int x, int y) {
        return shot.getPixelAt(x * width / 1712, y * width / 1712);
      };
      if (!shot.isValid() || colour(450, 203).getBlue() < 160 ||
          colour(131, 126).getRed() < 200 || colour(400, 693).getRed() < 200 ||
          colour(282, 570).getRed() > 65)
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
