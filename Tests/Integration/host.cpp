#include "Presets/Library.h"
#include <iostream>

static bool presetFiles() {
  Processor proc;
  juce::TemporaryFile temp;
  auto root = temp.getFile();
  PresetLibrary lib(root);
  lib.refresh();
  auto desktop = root.getChildFile("Desktop");
  if (desktop.createDirectory().failed())
    return false;

  // Test the untouched processor before load() can snap JUCE defaults.
  auto file = desktop.getChildFile("Init.matriarch");
  auto saveAndExport = [&](const PresetLibrary::Entry *source) {
    auto snapshot = PresetLibrary::capture(proc, source);
    auto name = snapshot.name;
    auto r = native::write(file, snapshot);
    if (r.failed()) {
      std::cerr << name << " export failed: " << r.getErrorMessage() << "\n";
      return false;
    }
    native::Preset disk;
    if (!native::read(file, disk) || disk.name != name ||
        disk.patch.wires != snapshot.patch.wires ||
        disk.patch.colors != snapshot.patch.colors)
      return false;
    for (int k = 0; k < lab::count; ++k) {
      const auto expected = snapshot.patch.value[k];
      if (lab::specs[k].step ? disk.patch.value[k] != std::round(expected)
                             : std::abs(disk.patch.value[k] - expected) > 1e-5)
        return false;
    }
    // Reuse a test slot to exercise confirmed replacement without growing
    // the catalog on every pass.
    if (!lib.save(proc, "My Sound", 8, true) ||
        !proc.readPreset(lib.destination("My Sound"), true) ||
        !proc.readPreset(file, true))
      return false;
    return !proc.selection().changed(disk.patch);
  };
  if (!saveAndExport(&lib.entries[0]))
    return false;
  for (int i = 0; i < lab::bankSize; ++i) {
    proc.load(i);
    if (!saveAndExport(&lib.entries[i])) {
      std::cerr << "File round trip failed at " << lab::names[i] << "\n";
      return false;
    }
  }
  juce::File imported;
  if (!lib.importFile(file, imported))
    return false;
  lib.refresh();
  auto matches = lib.filter(PresetLibrary::Imported, 0, {});
  if (matches.size() != 1 || !lib.load(proc, lib.entries[matches[0]]))
    return false;
  if (!imported.deleteFile()) // Export must work with the live patch alone.
    return false;
  proc.set(lab::cutoff, 1234);
  proc.set(lab::seq4Step8, -17);
  proc.set(lab::count + 50, 29);
  proc.setColor(50, 6);
  if (!saveAndExport(&lib.entries[matches[0]]))
    return false;
  auto users = lib.filter(PresetLibrary::User, 0, {});
  if (users.size() != 1 || !lib.load(proc, lib.entries[users[0]]) ||
      !saveAndExport(&lib.entries[users[0]]))
    return false;
  std::cout << "Fresh Init, all programs, imported edits and User passed\n";
  return true;
}

int main(int argc, char **argv) {
  juce::ScopedJuceInitialiser_GUI juceRuntime;
  if (!presetFiles())
    return 80;
  Processor synth;
  if (synth.uiWidth != 1712)
    return 81;
  for (int n : {2, 128, 7351, 938609, 2905436, 4194303, 4194304, 4194305, 1}) {
    synth.set(lab::unitSeed, n);
    if (synth.patch().value[lab::unitSeed] != n) {
      std::cerr << "Seed lost precision at " << n << " stored "
                << int(synth.patch().value[lab::unitSeed]) << "\n";
      return 67;
    }
  }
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
  oldState->setAttribute("bank", 15);
  Processor::copyXmlToBinary(*oldState, legacy);
  synth.set(lab::sync, 1);
  synth.set(lab::count, lab::sources);
  if (synth.patch().wires[0] != lab::sources)
    return 11;
  synth.uiWidth = 1284;
  synth.setStateInformation(legacy.getData(), int(legacy.getSize()));
  if (synth.uiWidth != 1712)
    return 82;
  if (synth.patch().wires != before.wires ||
      synth.patch().value[lab::sync] != 0 ||
      synth.patch().value[lab::sequencer] != 1) {
    std::cerr << "legacy wire " << synth.patch().wires[0] << " sync "
              << synth.patch().value[lab::sync] << " bank "
              << synth.patch().value[lab::sequencer] << "\n";
    return 12;
  }
  if (synth.selection().name != "Jump")
    return 13;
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
  for (int value : {0, 16383, 8192}) {
    midi.addEvent(juce::MidiMessage::pitchWheel(1, value), 1);
    synth.processBlock(audio, midi);
    const float expected = value == 8192 ? 0.f : value == 0 ? -1.f : 1.f;
    if (synth.pitchControl.position != expected)
      return 68;
    synth.pitchControl.request = value;
    synth.processBlock(audio, midi);
    if (synth.pitchControl.position != expected)
      return 69;
  }
  synth.releaseResources();
  // Local catalog, separate instances for persistence checks.
  juce::TemporaryFile temp;
  auto root = temp.getFile();
  PresetLibrary lib(root);
  lib.refresh();
  using L = PresetLibrary;
  if (lib.filter(L::Factory, 0, {}).size() != 128 ||
      lib.filter(L::Classics, 0, {}).size() != 128 ||
      lib.filter(L::Classics, 3, "halen").size() != 1 ||
      !lib.filter(L::Favorites, 0, {}).empty())
    return 20;
  if (!lib.toggle(lib.entries[lab::factoryCount + 2]))
    return 21;
  synth.load(lab::factoryCount + 3);
  synth.set(lab::seq3Step2, -5);
  synth.set(lab::count + 3, lab::sources);
  synth.set(lab::unitSeed, 54321);
  synth.set(lab::recalibrate, 1);
  synth.setColor(3, 6);
  synth.set(lab::count + 50, 29);
  synth.setColor(50, 7);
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
  if (synth.patch().value[lab::unitSeed] != 54321)
    return 52;
  synth.set(lab::unitSeed, 523);
  synth.set(lab::recalibrate, 0);
  if (!synth.readPreset(fresh.entries[users[0]].file) ||
      synth.patch().wires != edited.wires ||
      synth.selection().name != "Test Pad" ||
      synth.patch().value[lab::seq3Step2] != -5) {
    std::cerr << "user name " << synth.selection().name << " step "
              << synth.patch().value[lab::seq3Step2] << " extra "
              << synth.patch().wires[3] << "\n";
    return 24;
  }
  if (synth.patch().value[lab::unitSeed] != 523 ||
      synth.patch().colors != edited.colors || !synth.restoreReferenceUnit() ||
      synth.patch().value[lab::unitSeed] != 54321 ||
      synth.patch().value[lab::recalibrate] != 1)
    return 53;
  synth.uiWidth = 2140;
  synth.showRear = true;
  synth.hideWires = true;
  juce::MemoryBlock saved;
  synth.getStateInformation(saved);
  synth.load(1);
  synth.uiWidth = 1284;
  synth.showRear = false;
  synth.hideWires = false;
  synth.setStateInformation(saved.getData(), int(saved.getSize()));
  if (synth.selection().name != "Test Pad" ||
      synth.selection().changed(synth.patch()))
    return 25;
  if (!synth.showRear || !synth.hideWires || synth.uiWidth != 2140 ||
      synth.patch().value[lab::unitSeed] != 54321 ||
      synth.patch().colors != edited.colors ||
      synth.patch().wires != edited.wires)
    return 54;
  synth.uiWidth = 1284;
  synth.showRear = false;
  synth.hideWires = false;
  synth.set(lab::unitSeed, 1);
  synth.set(lab::recalibrate, 0);
  if (!lib.importFile(fresh.entries[users[0]].file, root).wasOk())
    return 55;
  fresh.refresh();
  if (fresh.filter(L::Imported, 5, "pad").size() != 1)
    return 56;
  if (!fresh.toggle(fresh.entries[users[0]]) ||
      fresh.filter(L::Favorites, 0, {}).size() != 1)
    return 26;
  std::cout << "Factory, classic, user and favorite libraries passed\n";
  if (argc > 1) {
    synth.load(lab::factoryCount + 2);
    std::unique_ptr<juce::AudioProcessorEditor> editor(synth.createEditor());
    auto *face = editor->getChildComponent(0);
    if (!face || face->getNumChildComponents() != 3)
      return 30;
    auto *rail = face->getChildComponent(0);
    if (rail->getY() != 25 || face->getComponentAt(810, 46) != rail)
      return 70;
    auto mouse = [](juce::Component *component, float x, float y, int flags = 0,
                    int clicks = 1) {
      return juce::MouseEvent(
          juce::Desktop::getInstance().getMainMouseSource(), {x, y},
          juce::ModifierKeys::leftButtonModifier | flags, 0, 0, 0, 0, 0,
          component, component, {}, {x, y}, {}, clicks, false);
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
    face->mouseDown(mouse(face, 468, 102));
    face->mouseUp(mouse(face, 766, 102));
    if (synth.patch().wires[8] != 9)
      return 34;
    click(face, 766, 102);
    if (synth.patch().wires[8])
      return 35;
    face->mouseDown(mouse(face, 96, 136, juce::ModifierKeys::altModifier));
    face->mouseUp(mouse(face, 766, 102));
    if (synth.patch().wires[8] != 5)
      return 43;
    click(face, 1251, 209);
    if (synth.patch().value[lab::fSustain] < .98)
      return 36;
    click(face, 451, 281);
    if (synth.patch().value[lab::sync] != 1)
      return 37;
    click(rail, 50, 21); // factory
    if (synth.selection().factory != 1)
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
    auto snapshot = [&](juce::String name) {
      if (argc < 3)
        return;
      auto image = editor->createComponentSnapshot(editor->getLocalBounds());
      auto file = juce::File::getCurrentWorkingDirectory()
                      .getChildFile(argv[2])
                      .getChildFile(name + ".png");
      file.getParentDirectory().createDirectory();
      juce::FileOutputStream out(file);
      out.setPosition(0);
      out.truncate();
      juce::PNGImageFormat().writeImageToStream(image, out);
    };
    editor->setSize(1712, 752);
    auto *tempo =
        dynamic_cast<juce::TextEditor *>(face->findChildWithID("tempoField"));
    auto openTempo = [&] {
      auto e = mouse(face, 106, 187, 0, 2);
      face->mouseDown(e);
      face->mouseUp(e);
      return tempo && tempo->isVisible();
    };
    auto originalTempo = synth.patch().value[lab::tempo];
    if (!openTempo() ||
        std::abs(tempo->getText().getDoubleValue() - originalTempo) > .001)
      return 71;
    tempo->setText("127.5", false);
    snapshot("Tempo");
    tempo->onReturnKey();
    if (tempo->isVisible() ||
        std::abs(synth.patch().value[lab::tempo] - 127.5) > .001)
      return 72;
    if (!openTempo())
      return 73;
    for (auto bad : {"", "29", "301", "14.2.5"}) {
      tempo->setText(bad, false);
      tempo->onReturnKey();
      if (!tempo->isVisible() ||
          std::abs(synth.patch().value[lab::tempo] - 127.5) > .001)
        return 74;
    }
    tempo->setText("150", false);
    tempo->onEscapeKey();
    if (tempo->isVisible() ||
        std::abs(synth.patch().value[lab::tempo] - 127.5) > .001)
      return 75;
    if (!face->keyPressed(
            juce::KeyPress('Z', juce::ModifierKeys::commandModifier, 0)) ||
        std::abs(synth.patch().value[lab::tempo] - originalTempo) > .001)
      return 76;
    if (!openTempo())
      return 77;
    tempo->setText("142,25", false);
    tempo->onReturnKey();
    if (std::abs(synth.patch().value[lab::tempo] - 142.25) > .001)
      return 78;
    synth.load(lab::factoryCount + 2);
    click(rail, 790, 21);
    if (rail->getHeight() <= 43 || rail->getBottom() >= 444)
      return 57;
    snapshot("Browser");
    click(rail, 790, 21);
    click(rail, 1535, 21);
    if (!face->findChildWithID("settings")->isVisible())
      return 58;
    snapshot("Settings");
    click(rail, 1535, 21);
    click(face, 79, 713);
    if (!synth.showRear)
      return 59;
    auto connect = [&](int x, int y, int X, int Y) {
      face->mouseDown(mouse(face, x, y));
      face->mouseDrag(mouse(face, X, Y));
      face->mouseUp(mouse(face, X, Y));
    };
    connect(294, 563, 1233, 563);
    connect(723, 563, 906, 136);
    connect(468, 102, 1152, 563);
    if (synth.patch().wires[50] != 29 || synth.patch().wires[13] != 5 ||
        synth.patch().wires[49] != 9)
      return 60;
    snapshot("Rear");
    click(face, 137, 713);
    if (!synth.hideWires || synth.patch().wires[50] != 29)
      return 61;
    click(face, 137, 713);
    click(face, 195, 713);
    if (synth.patch().wires[50])
      return 62;
    click(face, 79, 713);
    face->mouseDown(mouse(face, 112, 545));
    if (synth.pitchControl.request != 16383)
      return 79;
    face->mouseDrag(mouse(face, 112, 665));
    if (synth.pitchControl.request != 0)
      return 63;
    face->mouseUp(mouse(face, 112, 548));
    if (synth.pitchControl.request != 8192)
      return 64;
    click(face, 164, 552);
    if (synth.modControl.request < 95)
      return 65;
    synth.prepareToPlay(48000, 512);
    midi.addEvent(juce::MidiMessage::pitchWheel(1, 4096), 3);
    midi.addEvent(juce::MidiMessage::controllerEvent(1, 1, 127), 7);
    synth.processBlock(audio, midi);
    if (synth.modControl.position != 1 || synth.pitchControl.position != -.5f)
      return 66;
    synth.releaseResources();
    for (int step = 0; step < 4; ++step) {
      for (int i = 0; i < 4; ++i)
        synth.set(lab::wave1 + 4 * i, step);
      snapshot("Wave" + juce::String(step));
    }
    synth.load(lab::factoryCount + 2);
    for (int width : {856, 1284, 2140, 2568, 2996, 3424, 1712}) {
      editor->setSize(width, width * 752 / 1712);
      if (width == 856 || width == 3424)
        snapshot("Panel" + juce::String(width));
      auto shot = editor->createComponentSnapshot(editor->getLocalBounds());
      auto colour = [&](int x, int y) {
        return shot.getPixelAt(x * width / 1712, y * width / 1712);
      };
      if (!shot.isValid() || colour(450, 247).getBlue() < 160 ||
          colour(131, 170).getRed() < 200 || colour(400, 693).getRed() < 200 ||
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
