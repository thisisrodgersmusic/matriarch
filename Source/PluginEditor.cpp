#include "PluginProcessor.h"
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
    g.drawText("MATRIARCH   /   LAB", 22, 0, 310, 52,
               Justification::centredLeft);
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
class Editor final : public AudioProcessorEditor {
  Panel panel;

public:
  Editor(Processor &p) : AudioProcessorEditor(p), panel(p) {
    addAndMakeVisible(panel);
    setResizable(true, true);
    setResizeLimits(800, 450, 2560, 1440);
    getConstrainer()->setFixedAspectRatio(16. / 9);
    setSize(1120, 630);
  }
  void resized() override {
    panel.setTransform(
        AffineTransform::scale(getWidth() / 1280.f, getHeight() / 720.f));
  }
};
} // namespace
juce::AudioProcessorEditor *Processor::createEditor() {
  return new Editor(*this);
}
