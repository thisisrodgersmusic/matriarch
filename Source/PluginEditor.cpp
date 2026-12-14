#include "PluginProcessor.h"
#include <BinaryData.h>
namespace {
using namespace juce;
using PointF = Point<float>;
constexpr uint32 paints[] = {0xffb29264, 0xff97bbc4, 0xff97bbc4, 0xffe59250,
                             0xff9aa985, 0xffdfb864, 0xffaf92b1, 0xffbac4be};
struct Dial : LookAndFeel_V4 {
  void drawRotarySlider(Graphics &g, int x, int y, int w, int h, float pos,
                        float start, float stop, Slider &) override {
    float r = jmin(w, h) * .38f;
    PointF c(x + w * .5f, y + h * .5f);
    g.setColour(Colour(0xff202124));
    for (int i = 0; i <= 10; i++) {
      auto a = std::lerp(start, stop, i * .1f);
      g.drawLine({c.getPointOnCircumference(r + 2, a),
                  c.getPointOnCircumference(r + (i % 5 ? 4 : 6), a)},
                 1.3f);
    }
    g.setColour(Colours::black.withAlpha(.35f));
    g.fillEllipse(c.x - r, c.y - r + 2, 2 * r, 2 * r);
    g.setColour(Colour(0xff171717));
    g.fillEllipse(c.x - r, c.y - r, 2 * r, 2 * r);
    g.setGradientFill(ColourGradient(Colour(0xff63605a), c.x, c.y - r,
                                     Colour(0xff101111), c.x, c.y + r, false));
    g.fillEllipse(c.x - r + 3, c.y - r + 3, 2 * r - 6, 2 * r - 6);
    g.setColour(Colours::ivory);
    float a = std::lerp(start, stop, pos);
    g.drawLine({c.getPointOnCircumference(3.f, a),
                c.getPointOnCircumference(r - 1, a)},
               2.6f);
  }
};
class Panel final : public Component,
                    private MidiKeyboardState::Listener,
                    private Timer {
  Processor &proc;
  MidiKeyboardState keys;
  MidiKeyboardComponent keyboard{keys,
                                 MidiKeyboardComponent::horizontalKeyboard};
  ComboBox bank;
  TextButton hide{"Cables"};
  TextButton open{"Open"}, save{"Save as"};
  std::unique_ptr<FileChooser> chooser;
  Label hint;
  void filePreset(bool writing) {
    chooser = std::make_unique<FileChooser>(
        writing ? "Save patch" : "Open patch", File{}, "*.mlab");
    int flags = writing ? FileBrowserComponent::saveMode |
                              FileBrowserComponent::warnAboutOverwriting
                        : FileBrowserComponent::openMode |
                              FileBrowserComponent::canSelectFiles;
    chooser->launchAsync(flags, [this, writing](const FileChooser &browser) {
      auto file = browser.getResult();
      if (file == File{})
        return;
      MemoryBlock data;
      bool ok = false;
      if (writing) {
        proc.getStateInformation(data);
        ok = file.replaceWithData(data.getData(), data.getSize());
      } else if (file.getSize() > 0 && file.getSize() < 1024 * 1024 &&
                 file.loadFileAsData(data)) {
        auto xml = AudioProcessor::getXmlFromBinary(data.getData(),
                                                    int(data.getSize()));
        if (xml && xml->hasTagName("MatriarchV1")) {
          proc.setStateInformation(data.getData(), int(data.getSize()));
          ok = true;
        }
      }
      hint.setText(ok ? file.getFileName() : String("Patch file error"),
                   dontSendNotification);
    });
  }
  Dial dial;
  Slider knobs[lab::count];
  using Link = AudioProcessorValueTreeState::SliderAttachment;
  std::unique_ptr<Link> links[lab::count];
  int from = -1;
  PointF end;
  static PointF socket(int i, bool out) {
    return {24.f + (1232.f * i) / (out ? lab::sources - 1 : lab::targets - 1),
            out ? 88.f : 145.f};
  }
  static int hit(PointF p, bool out) {
    for (int i = 0; i < (out ? lab::sources : lab::targets); i++)
      if (p.getDistanceFrom(socket(i, out)) < 14)
        return i;
    return -1;
  }
  void handleNoteOn(MidiKeyboardState *, int, int n, float v) override {
    proc.keyboard[n] = jmax(1, roundToInt(127 * v));
  }
  void handleNoteOff(MidiKeyboardState *, int, int n, float) override {
    proc.keyboard[n] = 0;
  }
  void timerCallback() override { repaint(0, 55, 1280, 112); }
  void mouseDown(const MouseEvent &e) override {
    if (e.position.y < 52 && e.position.x < 320) {
      back();
      return;
    }
    from = hit(e.position, true);
    end = e.position;
    int i = hit(end, false);
    if (i >= 0)
      proc.set(lab::count + i, 0);
  }
  void mouseDrag(const MouseEvent &e) override {
    end = e.position;
    repaint();
  }
  void mouseUp(const MouseEvent &e) override {
    int i = hit(e.position, false);
    if (i >= 0 && from >= 0)
      proc.set(lab::count + i, float(from + 1));
    from = -1;
    repaint();
  }
  void mouseMove(const MouseEvent &e) override {
    auto i = hit(e.position, false);
    int src = i >= 0 ? proc.patch().wires[i] : 0;
    hint.setText(src ? String(lab::outputs[src - 1]) + "  >  " + lab::inputs[i]
                     : "OUT to IN   /   Click input to unplug",
                 dontSendNotification);
  }

public:
  std::function<void()> back;
  void savePatch() { filePreset(true); }
  void openPatch() { filePreset(false); }
  Panel(Processor &p) : proc(p) {
    setSize(1280, 720);
    addAndMakeVisible(bank);
    bank.setBounds(348, 11, 226, 30);
    for (int i = 0; i < int(std::size(lab::names)); i++)
      bank.addItem(lab::names[i], i + 1);
    bank.setTextWhenNothingSelected("Load preset");
    bank.onChange = [this] {
      if (bank.getSelectedId())
        proc.load(bank.getSelectedId() - 1);
      bank.setSelectedId(0, dontSendNotification);
    };
    addAndMakeVisible(hide);
    hide.setBounds(590, 11, 96, 30);
    hide.setClickingTogglesState(true);
    addAndMakeVisible(hint);
    hint.setBounds(880, 11, 390, 30);
    addAndMakeVisible(open);
    addAndMakeVisible(save);
    open.setBounds(696, 11, 75, 30);
    save.setBounds(778, 11, 89, 30);
    open.onClick = [this] { filePreset(false); };
    save.onClick = [this] { filePreset(true); };
    hint.setText("OUT to IN   /   Click input to unplug", dontSendNotification);
    for (int i = 0; i < lab::count; i++) {
      auto &s = knobs[i];
      addAndMakeVisible(s);
      int x = 16 + i / 8 * 156 + i % 2 * 77, y = 192 + i % 8 / 2 * 90;
      s.setBounds(x, y + 16, 76, 71);
      s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
      s.setRotaryParameters(float(lab::pi * 7 / 6), float(lab::pi * 17 / 6),
                            true);
      s.setTextBoxStyle(Slider::TextBoxBelow, false, 64, 17);
      s.setColour(Slider::rotarySliderFillColourId, Colours::ivory);
      s.setColour(Slider::rotarySliderOutlineColourId, Colours::black);
      s.setColour(Slider::thumbColourId, Colours::black);
      s.setColour(Slider::textBoxTextColourId, Colours::black);
      s.setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
      links[i] = std::make_unique<Link>(proc.state, Processor::id(i), s);
      s.setLookAndFeel(&dial);
      s.textFromValueFunction = [i](double d) -> String {
        int n = roundToInt(d);
        if (i == lab::mode)
          return StringArray{"Keys", "Arp", "Seq"}[n];
        if (i == lab::voices)
          return String(1 << n);
        if (i == lab::topology)
          return StringArray{"Series", "Parallel", "Stereo"}[n];
        if (i == lab::quality)
          return StringArray{"Eco", "Std", "High"}[n];
        if (i == lab::ampMode)
          return StringArray{"Env", "Split", "Drone"}[n];
        if (i >= lab::wave1 && i <= lab::wave4 && (i - lab::wave1) % 4 == 0)
          return StringArray{"Tri", "Saw", "Square", "Pulse"}[n];
        if (i >= lab::step1 && n == -25)
          return "Rest";
        return String(d, lab::specs[i].step ? 0 : std::abs(d) >= 100 ? 1 : 3);
      };
      s.updateText();
    }
    keys.addListener(this);
    addAndMakeVisible(keyboard);
    keyboard.setBounds(16, 562, 1248, 158);
    keyboard.setAvailableRange(36, 84);
    keyboard.setKeyWidth(1248.f / 29);
    keyboard.setScrollButtonsVisible(false);
    startTimerHz(25);
  }
  ~Panel() override {
    keys.removeListener(this);
    for (auto &k : proc.keyboard)
      k = 0;
  }
  void paint(Graphics &g) override {
    g.fillAll(Colour(0xff1c2021));
    g.setColour(Colours::ivory);
    g.setFont(FontOptions(24, Font::bold));
    g.drawText("<  BACK", 22, 0, 310, 52, Justification::centredLeft);
    g.setFont(FontOptions(12, Font::bold));
    for (int i = 0; i < 8; i++) {
      int x = 16 + 156 * i;
      g.setColour(Colour(paints[i]));
      g.fillRect(x, 168, 155, 384);
      g.setColour(Colours::black);
      g.drawText(String::fromUTF8(lab::panels[i]), x, 168, 155, 24,
                 Justification::centred);
    }
    for (int i = 0; i < lab::count; i++) {
      auto r = knobs[i].getBounds();
      g.drawText(Processor::id(i).toUpperCase(), r.getX(), r.getY() - 16, 76,
                 16, Justification::centred);
    }
    for (bool out : {true, false})
      for (int i = 0; i < (out ? lab::sources : lab::targets); i++) {
        auto pt = socket(i, out);
        g.setColour(out ? Colours::orange : Colours::ivory);
        g.drawFittedText(out ? lab::outputs[i] : lab::inputs[i], int(pt.x) - 23,
                         int(pt.y) - 30, 46, 16, Justification::centred, 1);
        g.fillEllipse(pt.x - 9, pt.y - 9, 18, 18);
        g.setColour(Colours::black);
        g.fillEllipse(pt.x - 6, pt.y - 6, 12, 12);
      }
    auto cable = [&](int src, PointF to) {
      auto a = socket(src, true);
      Path path;
      path.startNewSubPath(a);
      path.cubicTo(a.x, 104, to.x, 92, to.x, to.y);
      g.setColour(Colour::fromHSV(float(src % 7) / 7, .77f, 1, .94f));
      g.strokePath(path, PathStrokeType(4));
    };
    auto patch = proc.patch();
    if (!hide.getToggleState())
      for (int i = 0; i < lab::targets; i++)
        if (patch.wires[i])
          cable(patch.wires[i] - 1, socket(i, false));
    if (from >= 0)
      cable(from, end);
  }
};
// Logical coordinates are the untouched SVG viewBox. All interaction is
// layered above the embedded render so no system font substitution occurs.
class Face final : public Component {
  Processor &proc;
  Panel &advanced;
  // Source numbers are the one-based IDs stored in Patch::wires.
  struct Jack {
    float x;
    int id;
  };
  static constexpr Jack sends[] = {
      {166, 1},     {207.5f, 2}, {422, 8},      {463.5f, 14}, {505, 15},
      {553.5f, 9},  {595, 10},   {636.5f, 11},  {678, 12},    {941, 16},
      {982.5f, 17}, {1031, 14},  {1072.5f, 15}, {1418.5f, 20}};
  static constexpr Jack returns[] = {{76, 0},      {117.5f, 1},  {726.5f, 8},
                                     {768, 9},     {809.5f, 10}, {851, 11},
                                     {899.5f, 12}, {1121, 17},   {1162.5f, 18}};
  Jack dragging{0, 0};
  void cables(Graphics &g) {
    auto draw = [&](Jack start, PointF end) {
      Path path;
      path.startNewSubPath(start.x, 109);
      float sag = 55 + std::abs(end.x - start.x) * .11f;
      path.cubicTo(start.x, 109 + sag, end.x, end.y + sag, end.x, end.y);
      g.setColour(Colours::black.withAlpha(.6f));
      g.strokePath(path, PathStrokeType(7));
      g.setColour(Colour::fromHSV((start.id % 7) / 7.f, .8f, 1, 1));
      g.strokePath(path, PathStrokeType(4));
    };
    auto patch = proc.patch();
    for (auto in : returns)
      for (auto out : sends)
        if (patch.wires[in.id] == out.id) {
          draw(out, {in.x, 109});
          break;
        }
    if (dragging.id)
      draw(dragging, pos);
  }

  Image art = ImageCache::getFromMemory(BinaryData::Panel_png,
                                        BinaryData::Panel_pngSize);
  struct Control {
    float x, y;
    int key;
  };
  static constexpr Control knobs[] = {
      {95, 260, lab::rate},          {95, 367, lab::modDepth},
      {95, 528, lab::noise},         {259, 269, lab::tempo},
      {367, 229, lab::tune1},        {479, 229, lab::tune2},
      {591, 229, lab::tune3},        {702, 229, lab::tune4},
      {367, 386, lab::pwm},          {479, 386, lab::pwm},
      {591, 386, lab::pwm},          {702, 386, lab::pwm},
      {811, 211, lab::level1},       {811, 295, lab::level2},
      {811, 379, lab::level3},       {811, 463, lab::level4},
      {811, 547, lab::noise},        {925, 231, lab::cutoff},
      {1045.5f, 231, lab::spacing},  {925, 336, lab::res1},
      {1045.5f, 336, lab::res2},     {925, 441, lab::contour},
      {1045.5f, 441, lab::contour},  {1162.5f, 216, lab::fAttack},
      {1162.5f, 315, lab::fDecay},   {1162.5f, 414, lab::fSustain},
      {1162.5f, 513, lab::fRelease}, {1270.5f, 216, lab::aAttack},
      {1270.5f, 315, lab::aDecay},   {1270.5f, 414, lab::aSustain},
      {1270.5f, 513, lab::aRelease}, {1387.5f, 234, lab::time},
      {1387.5f, 338, lab::feedback}, {1387.5f, 442, lab::mix},
      {1528.5f, 399, lab::atten1}};
  static constexpr Control switches[] = {
      {259, 203, lab::mode},  {367, 322, lab::wave1}, {479, 322, lab::wave2},
      {591, 322, lab::wave3}, {702, 322, lab::wave4}, {367, 581, lab::oct1},
      {479, 581, lab::oct2},  {591, 581, lab::oct3},  {702, 581, lab::oct4}};
  RangedAudioParameter *active = nullptr;
  float initial = 0;
  PointF pos;
  int held = -1;
  bool playing = false;
  lab::Patch undo, redo;
  bool canUndo = false, canRedo = false;
  void remember() {
    undo = proc.patch();
    canUndo = true;
    canRedo = false;
  }
  void restore(const lab::Patch &p) {
    for (int i = 0; i < lab::count; i++)
      proc.set(i, float(p.value[i]));
    for (int i = 0; i < lab::targets; i++)
      proc.set(lab::count + i, float(p.wires[i]));
  }
  static int note(PointF pt) {
    if (!Rectangle<float>(378, 685, 1226, 227).contains(pt))
      return -1;
    constexpr int offsets[] = {0, 2, 4, 5, 7, 9, 11};
    float key = (pt.x - 378) / 49.04f;
    int white = jlimit(0, 24, int(key));
    int boundary = roundToInt(key);
    if (pt.y < 824 && boundary > 0 && boundary < 25 && boundary % 7 != 0 &&
        boundary % 7 != 3 && std::abs(key - boundary) * 49.04f < 15)
      return 36 + 12 * (boundary / 7) + offsets[boundary % 7] - 1;
    return 36 + 12 * (white / 7) + offsets[white % 7];
  }
  void play(int n) {
    if (held == n)
      return;
    if (held >= 0)
      proc.keyboard[held] = 0;
    held = n;
    if (n >= 0)
      proc.keyboard[n] = 110;
    repaint();
  }
  void release() {
    if (active)
      active->endChangeGesture();
    active = nullptr;
    playing = false;
    play(-1);
    repaint();
  }
  void presets() {
    PopupMenu menu;
    for (int i = 0; i < int(std::size(lab::names)); i++)
      menu.addItem(i + 1, lab::names[i]);
    menu.addSeparator();
    menu.addItem(100, "Open...");
    menu.showMenuAsync(PopupMenu::Options().withTargetScreenArea(
                           localAreaToGlobal(Rectangle<int>(636, 6, 313, 30))),
                       [self = SafePointer<Face>(this)](int choice) {
                         if (self == nullptr || !choice)
                           return;
                         self->remember();
                         if (choice == 100)
                           self->advanced.openPatch();
                         else
                           self->proc.load(choice - 1);
                         self->repaint();
                       });
  }

public:
  std::function<void()> showAdvanced;
  Face(Processor &p, Panel &panel) : proc(p), advanced(panel) {
    setSize(1648, 928);
  }
  ~Face() override { release(); }
  void paint(Graphics &g) override {
    g.setImageResamplingQuality(Graphics::highResamplingQuality);
    g.drawImage(art, getLocalBounds().toFloat());
    cables(g);
    if (held >= 0) {
      g.setColour(Colours::orange.withAlpha(.8f));
      g.fillEllipse(pos.x - 6, pos.y - 6, 12, 12);
    }
    if (active) {
      auto box = Rectangle<int>(jlimit(0, 1498, int(pos.x) - 75),
                                int(pos.y) - 59, 150, 24);
      g.setColour(Colours::black.withAlpha(.9f));
      g.fillRoundedRectangle(box.toFloat(), 4);
      g.setColour(Colours::white);
      g.drawText(active->getName(16) + "  " +
                     active->getCurrentValueAsText().substring(0, 7),
                 box, Justification::centred);
    }
  }
  void mouseDown(const MouseEvent &e) override {
    auto pt = e.position;
    pos = pt;
    if (e.mods.isPopupMenu() || (pt.y < 42 && pt.x > 1515)) {
      showAdvanced();
      return;
    }
    if (pt.y < 42) {
      if (pt.x >= 635 && pt.x < 950)
        presets();
      else if (std::abs(pt.x - 984) < 18)
        advanced.savePatch();
      else if (std::abs(pt.x - 1034) < 17 && canUndo) {
        redo = proc.patch();
        restore(undo);
        repaint();
        canUndo = false;
        canRedo = true;
      } else if (std::abs(pt.x - 1070) < 17 && canRedo) {
        undo = proc.patch();
        restore(redo);
        repaint();
        canRedo = false;
        canUndo = true;
      }
      return;
    }
    if (std::abs(pt.y - 109) < 15) {
      for (auto out : sends)
        if (std::abs(pt.x - out.x) < 15) {
          dragging = out;
          return;
        }
      for (auto in : returns)
        if (std::abs(pt.x - in.x) < 15) {
          remember();
          proc.set(lab::count + in.id, 0);
          repaint();
          return;
        }
    }
    if (note(pt) >= 0) {
      playing = true;
      play(note(pt));
      return;
    }
    for (auto c : knobs)
      if (pt.getDistanceFrom({c.x, c.y}) <= 30) {
        remember();
        pos = {c.x, c.y};
        active = proc.state.getParameter(Processor::id(c.key));
        initial = active->getValue();
        active->beginChangeGesture();
        if (e.getNumberOfClicks() == 2)
          active->setValueNotifyingHost(active->getDefaultValue());
        repaint();
        return;
      }
    for (auto c : switches)
      if (pt.getDistanceFrom({c.x, c.y}) <= 16) {
        remember();
        auto s = lab::specs[c.key];
        auto value = undo.value[c.key];
        proc.set(c.key, float(value >= s.high ? s.low : value + 1));
        return;
      }
    if (pt.y < 135 || pt.y > 680 || pt.x > 1450)
      showAdvanced();
  }
  void mouseDrag(const MouseEvent &e) override {
    if (dragging.id) {
      pos = e.position;
      repaint();
      return;
    }
    if (playing) {
      pos = e.position;
      play(note(pos));
    }
    if (active) {
      active->setValueNotifyingHost(
          jlimit(0.f, 1.f,
                 initial - e.getDistanceFromDragStartY() /
                               (e.mods.isShiftDown() ? 1500.f : 180.f)));
      repaint();
    }
  }
  void mouseUp(const MouseEvent &e) override {
    if (dragging.id && std::abs(e.position.y - 109) < 15) {
      for (auto in : returns)
        if (std::abs(e.position.x - in.x) < 15) {
          remember();
          proc.set(lab::count + in.id, dragging.id);
          break;
        }
    }
    dragging = {};
    release();
  }
};
class Editor final : public AudioProcessorEditor {
  Panel panel;
  Face face;

public:
  Editor(Processor &p) : AudioProcessorEditor(p), panel(p), face(p, panel) {
    addChildComponent(panel);
    addAndMakeVisible(face);
    panel.back = [this] {
      panel.setVisible(false);
      face.setVisible(true);
    };
    face.showAdvanced = [this] {
      face.setVisible(false);
      panel.setVisible(true);
    };
    setResizable(true, false);
    setResizeLimits(824, 464, 3296, 1856);
    getConstrainer()->setFixedAspectRatio(1648. / 928);
    setSize(1236, 696);
  }
  void resized() override {
    panel.setTransform(
        AffineTransform::scale(getWidth() / 1280.f, getHeight() / 720.f));
    face.setTransform(
        AffineTransform::scale(getWidth() / 1648.f, getHeight() / 928.f));
  }
};
} // namespace
juce::AudioProcessorEditor *Processor::createEditor() {
  return new Editor(*this);
}
