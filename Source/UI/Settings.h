#pragma once
#include "../PluginProcessor.h"
namespace ui {
// The drawer occupies only the keybed. The panel and preset strip stay live.
class Settings final : public juce::Component, private juce::Timer {
  Processor &proc;
  using State = juce::AudioProcessorValueTreeState;
  std::array<juce::Slider, 5> sliders;
  std::array<std::unique_ptr<State::SliderAttachment>, 5> attachments;
  std::array<juce::TextButton, 7> zoom;
  juce::TextButton randomize{"Randomize Unit"}, reference{"Restore reference"},
      close{"Close"}, prev{"<"}, next{">"};
  juce::ToggleButton deterministic{"Deterministic Render"},
      calibrate{"Recalibrate"};
  std::unique_ptr<State::ButtonAttachment> detLink, calLink;
  juce::Label seed;
  const juce::Colour aqua{0xff5ed8eb}, dark{0xff15232a};
  int displayed = 0;
  void resizeEditor(int percent) {
    auto *editor = findParentComponentOfClass<juce::AudioProcessorEditor>();
    if (!editor)
      return;
    auto w = 1712 * percent / 100;
    if (editor->isShowing())
      if (auto *d =
              juce::Desktop::getInstance().getDisplays().getDisplayForRect(
                  editor->getScreenBounds()))
        w = juce::jmax(856,
                       juce::jmin(w, d->userArea.getWidth() - 16,
                                  (d->userArea.getHeight() - 65) * 1712 / 752));
    editor->setSize(w, juce::roundToInt(w * 752. / 1712));
    timerCallback();
  }
  void timerCallback() override {
    if (!isVisible())
      return;
    auto n = int(proc.patch().value[lab::unitSeed]);
    if (!seed.isBeingEdited() && displayed != n) {
      displayed = n;
      seed.setText(juce::String(n).paddedLeft('0', 3),
                   juce::dontSendNotification);
    }
    for (int i = 0; i < 7; ++i)
      zoom[i].setColour(juce::TextButton::buttonColourId,
                        proc.uiWidth.load() == 1712 * (i + 2) / 4
                            ? aqua
                            : juce::Colour(0xff34434a));
  }

public:
  explicit Settings(Processor &p) : proc(p) {
    using namespace juce;
    setBounds(244, 448, 1398, 282);
    setWantsKeyboardFocus(true);
    setComponentID("settings");
    auto button = [&](TextButton &b, int x, int y, int w, auto fn) {
      b.setBounds(x, y, w, 34);
      b.setColour(TextButton::buttonColourId, Colour(0xff34434a));
      b.setColour(TextButton::textColourOffId, Colours::white);
      b.onClick = fn;
      addAndMakeVisible(b);
    };
    for (int i = 0; i < 5; ++i) {
      auto &s = sliders[i];
      s.setBounds(219, 47 + 42 * i, 343, 36);
      s.setSliderStyle(Slider::LinearHorizontal);
      s.setTextBoxStyle(Slider::TextBoxRight, false, 72, 29);
      s.setColour(Slider::trackColourId, aqua);
      s.setColour(Slider::thumbColourId, Colours::white);
      s.setColour(Slider::textBoxOutlineColourId, Colour(0xff465b65));
      addAndMakeVisible(s);
      attachments[i] = std::make_unique<State::SliderAttachment>(
          p.state, Processor::id(lab::analogAmount + i), s);
      s.textFromValueFunction = [](double v) { return juce::String(v, 3); };
      s.updateText();
    }
    button(prev, 612, 57, 42, [this] {
      proc.set(lab::unitSeed, std::max(1, displayed - 1));
      timerCallback();
    });
    button(next, 815, 57, 42, [this] {
      proc.set(lab::unitSeed, std::min(4194305, displayed + 1));
      timerCallback();
    });
    seed.setBounds(661, 57, 147, 34);
    seed.setJustificationType(Justification::centred);
    seed.setColour(Label::backgroundColourId, dark);
    seed.setColour(Label::textColourId, aqua);
    seed.setFont(FontOptions(21, Font::bold));
    seed.setEditable(true, true, false);
    seed.onEditorShow = [this] {
      if (auto *e = seed.getCurrentTextEditor())
        e->setInputRestrictions(8, "0123456789");
    };
    seed.onTextChange = [this] {
      auto n = seed.getText().getIntValue();
      if (n >= 1 && n <= 4194305)
        proc.set(lab::unitSeed, float(n));
      displayed = 0;
      timerCallback();
    };
    addAndMakeVisible(seed);
    button(randomize, 612, 105, 245, [this] {
      int n;
      do
        n = Random::getSystemRandom().nextInt(4194305) + 1;
      while (n == displayed);
      proc.set(lab::unitSeed, float(n));
      proc.set(lab::recalibrate, 0);
      timerCallback();
    });
    button(reference, 612, 149, 245, [this] {
      proc.restoreReferenceUnit();
      timerCallback();
    });
    calibrate.setBounds(612, 193, 244, 36);
    deterministic.setBounds(940, 57, 285, 34);
    addAndMakeVisible(calibrate);
    addAndMakeVisible(deterministic);
    calLink = std::make_unique<State::ButtonAttachment>(
        proc.state, "recalibrate", calibrate);
    detLink = std::make_unique<State::ButtonAttachment>(
        proc.state, "deterministic", deterministic);
    button(close, 1276, 16, 96, [this] { setVisible(false); });
    for (int i = 0; i < 7; ++i) {
      int pct = 50 + i * 25;
      zoom[i].setButtonText(String(pct) + "%");
      button(zoom[i], 939 + 107 * (i % 4), 148 + 44 * (i / 4), 100,
             [this, pct] { resizeEditor(pct); });
      zoom[i].setColour(TextButton::textColourOffId, Colours::white);
    }
    startTimerHz(8);
  }
  void visibilityChanged() override { timerCallback(); }
  bool keyPressed(const juce::KeyPress &key) override {
    if (key.getKeyCode() != juce::KeyPress::escapeKey)
      return false;
    setVisible(false);
    return true;
  }
  void paint(juce::Graphics &g) override {
    using namespace juce;
    g.setColour(Colour(0xff21262b));
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 8);
    g.setColour(Colour(0xff48555c));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1), 8, 2);
    for (int x : {585, 900})
      g.fillRect(x, 20, 1, 242);
    g.setColour(aqua);
    g.setFont(FontOptions(18, Font::bold));
    for (auto info : {std::pair<int, const char *>{25, "ANALOG ENGINE"},
                      {612, "ANALOG UNIT"},
                      {940, "RENDER"},
                      {939, "INTERFACE SIZE"}})
      g.drawText(info.second, info.first, info.first == 939 ? 106 : 18, 380, 25,
                 Justification::centredLeft);
    g.setFont(FontOptions(19));
    g.setColour(Colours::white);
    const char *labels[] = {"Analog Amount", "Component Tolerance",
                            "Pitch Drift", "Pitch Variance", "Circuit Noise"};
    for (int i = 0; i < 5; ++i)
      g.drawText(labels[i], 25, 47 + i * 42, 191, 36,
                 Justification::centredLeft);
    g.setFont(FontOptions(15));
    g.setColour(Colour(0xffc0ccd1));
    g.drawText("Click the number to select a unit", 612, 237, 275, 24,
               Justification::centredLeft);
    g.drawText("Esc to close", 940, 237, 400, 24, Justification::centredLeft);
  }
};
} // namespace ui
