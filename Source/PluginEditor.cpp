#include "PluginProcessor.h"
#include "UI/PresetBrowser/Browser.h"
#include <BinaryData.h>

namespace {
using namespace juce;
using Pt = Point<float>;

constexpr int width = 1712, height = 752;
int keyFor(const String &name) {
  for (int i = 0; i < lab::count; i++)
    if (name == lab::specs[i].id)
      return i;
  return -1;
}
struct Control {
  String type, name, label;
  Pt p;
  float r, angle;
  int key, alt, port = -1, alternate = -1;
  bool output = false;
  explicit Control(const var &data)
      : type(data["type"].toString()), name(data["name"].toString()),
        label(data["caption"].toString()),
        p(float(data["x"]), float(data["y"])), r(data["r"]),
        angle(data["angle"]), key(keyFor(name)),
        alt(keyFor(data["alt"].toString())) {
    if (type == "jack") {
      output = name.startsWithChar('+');
      int size = output ? lab::sources : lab::targets;
      auto names = output ? lab::outputs : lab::inputs;
      for (int i = 0; i < size; i++)
        if (name.substring(1) == names[i])
          port = i;
      if (output && data.hasProperty("alternate"))
        for (int i = 0; i < lab::sources; ++i)
          if (data["alternate"].toString() == lab::outputs[i])
            alternate = i;
      jassert(port >= 0);
    }
  }
  bool contains(Pt a) const {
    auto d = a - p;
    if (type == "slider" || type == "wheel")
      return std::abs(d.x) < r && std::abs(d.y) < 76;
    if (type == "pad")
      return std::max(std::abs(d.x), std::abs(d.y)) < r;
    return type != "led" &&
           d.getDistanceFromOrigin() < r + (type == "knob" ? 4 : 0);
  }
};
void glow(Graphics &g, Pt p, float radius, Colour c) {
  g.setGradientFill(
      ColourGradient(c, p, c.withAlpha(0.f), p.translated(radius, 0), true));
  g.fillEllipse(p.x - radius, p.y - radius, radius * 2, radius * 2);
}
void paintLine(Graphics &g, Pt a, Pt b, float w, Colour c) {
  g.setColour(c);
  Path line;
  line.startNewSubPath(a);
  line.lineTo(b);
  g.strokePath(
      line, PathStrokeType(w, PathStrokeType::curved, PathStrokeType::rounded));
}

// Geometry matches the 29 white and 20 black keys on the reference keybed.
Rectangle<float> keyRect(int n) {
  constexpr float w = 1422.f / 29;
  constexpr int white[] = {0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6};
  int i = white[n % 12] + n / 12 * 7;
  float x = 234 + w * i;
  if (n % 12 == 1 || n % 12 == 3 || n % 12 == 6 || n % 12 == 8 || n % 12 == 10)
    return {x - 14, 444, 28, 193};
  return {x, 444, w, 294};
}
int noteAt(Pt pt) {
  for (int pass : {0, 1})
    for (int i = 0; i < 49; i++) {
      auto k = keyRect(i);
      if ((k.getWidth() < 30) == (pass == 0) && k.contains(pt))
        return i + 36;
    }
  return -1;
}

class Face final : public Component, private Timer {
  Processor &proc;
  ui::Browser browser;
  Image art = ImageCache::getFromMemory(BinaryData::Panel_png,
                                        BinaryData::Panel_pngSize);
  std::vector<Control> controls;
  std::array<const Control *, lab::sources> outs{};
  std::array<const Control *, lab::targets> ins{};
  const Control *drag = nullptr;
  const Control *over = nullptr;
  Pt cursor;
  RangedAudioParameter *active = nullptr;
  int editing = -1;
  float initial = 0;
  int held = -1, lastNote = 48, playNote = -1, writeAt = 0;
  bool playing = false, hold = false, record = false, alternateCable = false;
  double lastTap = 0, lastDelayTap = 0;
  uint64_t latched = 0;
  lab::Patch cached;
  uint64_t lit = 0;
  int step = -1;
  float pitch = 0, mod = 0, signal = 0;

  struct Snapshot {
    lab::Patch patch;
    Processor::Selection selected;
  };
  std::optional<Snapshot> undo, redo;
  Snapshot state() const { return {proc.patch(), proc.selection()}; }
  void remember() {
    undo = state();
    redo.reset();
  }
  void recall(std::optional<Snapshot> &from, std::optional<Snapshot> &to) {
    if (!from)
      return;
    to = state();
    proc.apply(from->patch);
    proc.select(from->selected);
    from.reset();
    browser.sync();
    repaint();
  }
  const Control *hit(Pt p) const {
    for (auto &c : controls)
      if (c.contains(p))
        return &c;
    return nullptr;
  }
  void timerCallback() override {
    if (!isShowing())
      return;
    browser.update();
    auto patch = proc.patch();
    auto notes = proc.litKeys.load();
    auto s = proc.sequenceStep.load();
    float x = proc.pitchControl.position.load(),
          y = proc.modControl.position.load(), l = proc.lfoSignal.load();
    if (patch.value[lab::mode] != 2)
      record = false;
    if (cached.value != patch.value || cached.wires != patch.wires) {
      cached = patch;
      repaint();
    }
    if (lit != notes || pitch != x || mod != y) {
      lit = notes;
      pitch = x;
      mod = y;
      repaint(40, 432, 1625, 312);
    }
    if (s != step) {
      step = s;
      repaint(45, 119, 133, 258);
    }
    if (std::abs(signal - l) > .04f) {
      signal = l;
      repaint(242, 168, 30, 26);
    }
  }
  void key(int n) {
    if (n == held)
      return;
    if (held >= 0 && held != playNote && !hold)
      proc.keyboard[held] = 0;
    held = n;
    if (n >= 0) {
      lastNote = n;
      proc.keyboard[n] = 110;
      if (hold)
        latched |= uint64_t(1) << (n - 36);
      if (record) {
        remember();
        int bank = int(proc.patch().value[lab::sequencer]);
        proc.set(lab::firstStep(bank) + writeAt, n - 60);
        writeAt = (writeAt + 1) % 8;
      }
    }
    repaint(231, 442, 1429, 300);
  }
  void clearLatch() {
    for (int i = 0; i < 49; i++)
      if ((latched >> i) & 1)
        if (i + 36 != held && i + 36 != playNote)
          proc.keyboard[i + 36] = 0;
    latched = 0;
  }
  void wheel(Pt pt) {
    if (drag->name == "pitch")
      proc.pitchControl.request =
          jlimit(0, 16383, roundToInt(8192 * (1 + (drag->p.y - pt.y) / 60)));
    else
      proc.modControl.request =
          jlimit(0, 127, roundToInt(127 * (.5f + (drag->p.y - pt.y) / 121)));
  }
  void release() {
    if (active)
      active->endChangeGesture();
    if (drag && drag->name == "pitch")
      proc.pitchControl.request = 8192;
    active = nullptr;
    editing = -1;
    drag = nullptr;
    alternateCable = false;
    playing = false;
    key(-1);
    browser.setReadout({});
    repaint();
  }
  void pad(const Control &c) {
    auto p = proc.patch();
    if (c.name == "hold") {
      hold = !hold;
      if (!hold)
        clearLatch();
    } else if (c.name == "play") {
      if (playNote >= 0) {
        int n = playNote;
        playNote = -1;
        if (n != held && !(latched & (uint64_t(1) << (n - 36))))
          proc.keyboard[n] = 0;
      } else {
        playNote = lastNote;
        proc.keyboard[playNote] = 105;
      }
    } else if (c.name == "tap" || c.name == "delayTap") {
      bool delay = c.name == "delayTap";
      double &prev = delay ? lastDelayTap : lastTap;
      double now = Time::getMillisecondCounterHiRes(),
             seconds = (now - prev) / 1000;
      if (prev > 0 && seconds > .04 && seconds < 2.1) {
        remember();
        proc.set(delay ? lab::time : lab::tempo,
                 float(delay ? seconds : 60 / seconds));
      }
      prev = now;
    } else if (c.key >= 0) {
      remember();
      proc.set(c.key, 1 - p.value[c.key]);
    } else {
      remember();
      int bank = int(p.value[lab::sequencer]);
      int which = record ? writeAt : jmax(0, step);
      if (c.name == "rest") {
        auto k = lab::firstStep(bank) + which;
        proc.set(k, p.value[k] == -25 ? 0 : -25);
        if (record)
          writeAt = (writeAt + 1) % 8;
      } else {
        auto k = (c.name == "tie" ? lab::ties1 : lab::ratchets1) + bank - 1;
        proc.set(k, int(p.value[k]) ^ (1 << which));
      }
    }
  }
  void flip(const Control &c) {
    remember();
    auto p = proc.patch();
    int value = int(p.value[c.key]);
    if (c.key == lab::mode) {
      if (record) {
        record = false;
        value = 0;
      } else if (value == 2) {
        record = true;
        writeAt = 0;
      } else
        ++value;
    } else if (c.key == lab::topology)
      value = value == 0 ? 2 : value == 2 ? 1 : 0;
    else
      value = value >= lab::specs[c.key].high ? int(lab::specs[c.key].low)
                                              : value + 1;
    proc.set(c.key, value);
  }
  void show(const Control *c) {
    if (!c) {
      browser.setReadout({});
      return;
    }
    String name = c->label.isEmpty() ? c->name : c->label;
    int k = editing >= 0 ? editing : c->key;
    if (k >= 0) {
      double v = proc.patch().value[k];
      String val = String(v, lab::specs[k].step ? 0 : 2);
      if (k == lab::cutoff || k == lab::rate || k == lab::auxRate)
        val += " Hz";
      if (k == lab::tempo)
        val += " BPM";
      if (k == lab::voices)
        val = String(1 << int(v));
      if (k == lab::lfoShape)
        val = StringArray{"SINE",   "TRI",    "SAW UP", "SAW DOWN",
                          "SQUARE", "STAIRS", "S/H"}[int(v)];
      if (k == lab::mode)
        val = record ? "REC" : StringArray{"KEYS", "ARP", "SEQ"}[int(v)];
      if (k == lab::topology)
        val = StringArray{"SERIES", "PARALLEL", "STEREO"}[int(v)];
      if (c->name.startsWith("wave"))
        val = StringArray{"TRI", "SAW", "SQUARE", "PULSE"}[int(v)];
      if (c->name.startsWith("oct") && k == c->key)
        val = String(8 << 2 >> (int(v) + 2)) + "'";
      name =
          (k != c->key ? Processor::id(k).toUpperCase() : name) + "   " + val;
      if (!active && c->alt >= 0)
        name += "   /  Alt: " + Processor::id(c->alt);
    }
    if (c->type == "jack") {
      name = (c->output ? "OUT   " : "IN   ") + c->name.substring(1);
      if (c->alternate >= 0) {
        auto extra = String(lab::outputs[c->alternate]);
        name =
            alternateCable ? "OUT   " + extra : name + "   /   Alt: " + extra;
      }
      if (!c->output && c->port >= 0) {
        auto source = proc.patch().wires[c->port];
        if (source > 0 && source <= lab::sources)
          name += String("   <   ") + lab::outputs[source - 1];
      }
    }
    browser.setReadout(name);
  }
  void cable(Graphics &g, Pt a, Pt b, int id) {
    Path path;
    path.startNewSubPath(a);
    float sag = jlimit(38.f, 158.f, 38.f + .18f * std::abs(b.x - a.x));
    path.cubicTo(a.translated(0, sag), b.translated(0, sag), b);
    Colour colour = Colour::fromHSV(float(id % 7) / 7.f, .81f, .97f, 1);
    g.setColour(Colours::black.withAlpha(.43f));
    g.strokePath(path, PathStrokeType(8), AffineTransform::translation(1, 3));
    g.setColour(colour.darker(.72f));
    g.strokePath(path, PathStrokeType(7));
    g.setColour(colour);
    g.strokePath(path, PathStrokeType(4.6f));
    g.setColour(colour.brighter(.65f));
    g.strokePath(path, PathStrokeType(1), AffineTransform::translation(-1, 0));
    for (auto end : {a, b}) {
      paintLine(g, end, end.translated(0, 11), 10, colour.darker(.4f));
      paintLine(g, end.translated(-1, 0), end.translated(-1, 9), 4, colour);
    }
  }
  void renderControl(Graphics &g, const Control &c, const lab::Patch &patch) {
    auto p = c.p;
    float x = p.x, y = p.y;
    auto &v = patch.value;
    if (&c == over || &c == drag) {
      g.setColour(Colours::white.withAlpha(.8f));
      if (c.type == "jack" || c.type == "knob")
        g.drawEllipse(x - c.r - 1, y - c.r - 1, 2 * c.r + 2, 2 * c.r + 2, 1.4f);
    }
    if (c.type == "knob") {
      float norm = proc.state.getParameter(Processor::id(c.key))->getValue();
      auto angle = degreesToRadians((norm - .5f) * c.angle);
      auto a = p.getPointOnCircumference(c.r * .60f, angle),
           b = p.getPointOnCircumference(c.r * 1.12f, angle);
      paintLine(g, a, b, 4.8f, Colour(0xff181818));
      paintLine(g, a, b, 2.6f, Colour(0xfffff9e6));
    } else if (c.type == "slider") {
      float h = y + 65 - 130 * v[c.key];
      g.setColour(Colours::black.withAlpha(.5f));
      g.fillRoundedRectangle(x - 27, h - 6, 56, 19, 4);
      g.setGradientFill(ColourGradient(Colour(0xff888686), x, h - 8,
                                       Colour(0xff151619), x, h + 5, false));
      g.fillRoundedRectangle(x - 26, h - 8, 52, 16, 2);
      g.setColour(Colour(0xff121213));
      g.fillRect(x - 25, h - 5, 50.f, 9.f);
      paintLine(g, {x - 23, h}, {x + 23, h}, 2, Colours::ivory);
    } else if (c.type == "toggle") {
      int value = int(v[c.key]);
      float direction = c.key == lab::topology ? (value == 0   ? -1
                                                  : value == 1 ? 1
                                                               : 0)
                        : c.key == lab::mode
                            ? (record       ? 1
                               : value == 2 ? 0
                                            : -1)
                            : value - lab::specs[c.key].low - 1;
      auto b = p.translated(direction * 11, -3);
      paintLine(g, p.translated(1, 1), b.translated(1, 2), 8,
                Colours::black.withAlpha(.46f));
      paintLine(g, p, b, 7, Colour(0xffaaa7a3));
      paintLine(g, p.translated(0, -1), b.translated(0, -1), 4, Colours::ivory);
    } else if (c.type == "led") {
      float value = c.name == "lfo"     ? .5f + signal * .5f
                    : c.name == "clock" ? float(step >= 0)
                    : c.name == "delay" ? float(v[lab::mix])
                                        : float(v[lab::sync]);
      if (value > 0) {
        glow(g, p, 11, Colour(0xffff2507).withAlpha(value * .72f));
        g.setColour(Colour(0xffff693d).withAlpha(value));
        g.fillEllipse(x - 2.6f, y - 2.6f, 5.2f, 5.2f);
      }
    } else if (c.type == "pad") {
      bool on = &c == drag;
      if (c.key >= 0)
        on |= v[c.key] != 0;
      if (c.name == "play")
        on |= playNote >= 0;
      if (c.name == "hold")
        on |= hold;
      auto bank = int(v[lab::sequencer]);
      int which = record ? writeAt : jmax(0, step);
      if (c.name == "rest")
        on |= v[lab::firstStep(bank) + which] == -25;
      if (c.name == "tie" || c.name == "ratchet")
        on |=
            int(v[(c.name == "tie" ? lab::ties1 : lab::ratchets1) + bank - 1]) &
            (1 << which);
      if (on) {
        glow(g, p, 25, Colours::white.withAlpha(.62f));
        g.setColour(Colours::ivory);
        g.drawRoundedRectangle(x - 16, y - 16, 32, 32, 4, 1.6f);
      }
    } else if (c.type == "wheel") {
      float t = c.name == "pitch" ? (1 - pitch) * .5f : 1 - mod;
      float X = x + 5 - 56 * t * (1 - t) - 8 * t, Y = y - 60 + 120 * t;
      paintLine(g, {X - 3, Y + 1}, {X + 15, Y + 1}, 10, Colour(0xff172322));
      paintLine(g, {X - 3, Y}, {X + 13, Y}, 7, Colour(0xffc3e8eb));
    }
  }

public:
  explicit Face(Processor &processor) : proc(processor), browser(proc) {
    setSize(width, height);
    setWantsKeyboardFocus(true);
    auto root = JSON::parse(String::fromUTF8(
        BinaryData::panel_layout_json, BinaryData::panel_layout_jsonSize));
    if (auto *layout = root["controls"].getArray())
      for (auto &data : *layout)
        controls.emplace_back(data);
    for (auto &c : controls)
      if (c.port >= 0) {
        if (c.output) {
          if (c.alternate >= 0)
            outs[c.alternate] = &c;
          if (!outs[c.port])
            outs[c.port] = &c;
        } else
          ins[c.port] = &c;
      }
    addAndMakeVisible(browser);
    browser.remember = [this] {
      remember();
      record = false;
      hold = false;
      clearLatch();
      if (playNote >= 0)
        proc.keyboard[playNote] = 0;
      playNote = -1;
      repaint();
    };
    startTimerHz(25);
  }
  ~Face() override {
    stopTimer();
    release();
    for (auto &k : proc.keyboard)
      k = 0;
  }
  void paint(Graphics &g) override {
    g.fillAll(Colour(0xff101114));
    g.setImageResamplingQuality(Graphics::highResamplingQuality);
    g.drawImage(art, getLocalBounds().toFloat());
    auto patch = proc.patch();
    for (auto &c : controls)
      renderControl(g, c, patch);
    for (int i = 0; i < lab::targets; i++) {
      int src = patch.wires[i] - 1;
      if (src >= 0 && src < lab::sources && ins[i] && outs[src])
        cable(g, outs[src]->p, ins[i]->p, src);
    }
    if (drag && drag->port >= 0)
      cable(g, drag->p, cursor, drag->port);
    for (int i = 0; i < 49; i++)
      if ((lit >> i) & 1 || proc.keyboard[36 + i]) {
        auto k = keyRect(i);
        if (k.getWidth() > 30)
          k.removeFromTop(193);
        g.setGradientFill(ColourGradient(Colour(0x072fabd8), k.getCentreX(),
                                         k.getY(), Colour(0xc85bcfea),
                                         k.getCentreX(), k.getBottom(), false));
        g.fillRoundedRectangle(k.reduced(1), 3);
      }
  }
  void mouseMove(const MouseEvent &e) override {
    auto h = hit(e.position);
    if (h != over) {
      over = h;
      show(h);
      repaint();
      setMouseCursor(!h ? MouseCursor::NormalCursor
                     : h->type == "knob" || h->type == "slider"
                         ? MouseCursor::UpDownResizeCursor
                         : MouseCursor::PointingHandCursor);
    }
  }
  void mouseExit(const MouseEvent &) override {
    over = nullptr;
    if (!drag)
      show(nullptr);
    repaint();
  }
  void mouseDown(const MouseEvent &e) override {
    if (e.mods.isPopupMenu())
      return;
    auto pt = e.position;
    cursor = pt;
    if (noteAt(pt) >= 0) {
      playing = true;
      key(noteAt(pt));
      return;
    }
    drag = hit(pt);
    if (!drag)
      return;
    auto &c = *drag;
    alternateCable = e.mods.isAltDown();
    if (c.type == "pad")
      pad(c);
    else if (c.type == "toggle")
      flip(c);
    else if (c.type == "wheel")
      wheel(pt);
    else if (c.type == "knob" || c.type == "slider") {
      remember();
      editing = e.mods.isAltDown() && c.alt >= 0 ? c.alt : c.key;
      active = proc.state.getParameter(Processor::id(editing));
      initial = active->getValue();
      active->beginChangeGesture();
      if (e.getNumberOfClicks() == 2)
        active->setValueNotifyingHost(active->getDefaultValue());
      else if (c.type == "slider")
        mouseDrag(e);
    }
    show(&c);
    repaint();
  }
  void mouseDrag(const MouseEvent &e) override {
    cursor = e.position;
    if (playing)
      key(noteAt(cursor));
    if (!drag)
      return;
    if (drag->type == "wheel")
      wheel(cursor);
    if (active) {
      float norm = drag->type == "slider"
                       ? .5f + (drag->p.y - cursor.y) / 130.f
                       : initial - e.getDistanceFromDragStartY() /
                                       (e.mods.isShiftDown() ? 1500.f : 160.f);
      active->setValueNotifyingHost(jlimit(0.f, 1.f, norm));
      show(drag);
    }
    repaint();
  }
  void mouseUp(const MouseEvent &e) override {
    if (drag && drag->port >= 0) {
      auto *to = hit(e.position);
      if (to && to->port >= 0 && to->output != drag->output) {
        auto out = drag->output ? drag : to;
        auto in = drag->output ? to : drag;
        remember();
        int source =
            alternateCable && out->alternate >= 0 ? out->alternate : out->port;
        proc.set(lab::count + in->port, source + 1);
      } else if (to == drag && !drag->output) {
        remember();
        proc.set(lab::count + drag->port, 0);
      }
    }
    release();
  }
  bool keyPressed(const KeyPress &k) override {
    if (k.getModifiers().isCommandDown() && k.getKeyCode() == 'Z') {
      if (k.getModifiers().isShiftDown())
        recall(redo, undo);
      else
        recall(undo, redo);
      return true;
    }
    return false;
  }
};
class Editor final : public AudioProcessorEditor {
  Face face;

public:
  Editor(Processor &p) : AudioProcessorEditor(p), face(p) {
    addAndMakeVisible(face);
    setResizable(true, false);
    setResizeLimits(width / 2, height / 2, width * 2, height * 2);
    getConstrainer()->setFixedAspectRatio(double(width) / height);
    setSize(width * 3 / 4, height * 3 / 4);
  }
  void resized() override {
    face.setTransform(AffineTransform::scale(float(getWidth()) / width,
                                             float(getHeight()) / height));
  }
};
} // namespace
juce::AudioProcessorEditor *Processor::createEditor() {
  return new Editor(*this);
}
