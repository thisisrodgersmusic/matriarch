#include "PluginProcessor.h"
#include "UI/PresetBrowser/Browser.h"
#include "UI/Settings.h"
#include <BinaryData.h>

namespace {
using namespace juce;
using Pt = Point<float>;

constexpr int width = Processor::defaultUiWidth, height = 752;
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
  bool output = false, rear = false, first = false, rect = false;
  String section;
  float width = 0;
  Colour hue;
  Point<float> half;
  std::vector<float> angles;
  explicit Control(const var &data)
      : type(data["type"].toString()), name(data["name"].toString()),
        label(data["caption"].toString()),
        p(float(data["x"]), float(data["y"])), r(data["r"]),
        angle(data["angle"]), key(keyFor(name)),
        alt(keyFor(data["alt"].toString())) {
    rear = data["panel"].toString() == "rear";
    section = data["section"].toString();
    auto box = data["hitbox"];
    rect = box["shape"].toString() == "rect";
    half = {float(box["width"]) * .5f, float(box["height"]) * .5f};
    if (auto *a = data["angles"].getArray())
      for (auto &angle : *a)
        angles.push_back(degreesToRadians(float(angle)));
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
    if (type == "led")
      return false;
    return rect ? std::abs(d.x) < half.x && std::abs(d.y) < half.y
                : d.getDistanceFromOrigin() < half.x;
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

class Face final : public Component,
                   public FileDragAndDropTarget,
                   private Timer {
  Processor &proc;
  ui::Browser browser;
  ui::Settings unitSettings{proc};
  TextEditor tempoField;
  Image art = ImageCache::getFromMemory(BinaryData::Panel_png,
                                        BinaryData::Panel_pngSize);
  std::vector<Control> controls;
  std::array<const Control *, lab::sources> outs{};
  std::array<const Control *, lab::targets> ins{};
  const Control *drag = nullptr;
  const Control *over = nullptr;
  Pt cursor;
  RangedAudioParameter *active = nullptr;
  int editing = -1, highlighted = -1;
  bool rearVisible = false, wiresHidden = false;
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
  std::vector<Snapshot> undo, redo;
  Snapshot state() const { return {proc.patch(), proc.selection()}; }
  void remember() {
    if (undo.size() >= 48)
      undo.erase(undo.begin());
    undo.push_back(state());
    redo.clear();
  }
  void recall(std::vector<Snapshot> &from, std::vector<Snapshot> &to) {
    if (from.empty())
      return;
    to.push_back(state());
    proc.apply(from.back().patch);
    proc.select(from.back().selected);
    from.pop_back();
    browser.sync();
    repaint();
  }
  const Control *hit(Pt p) const {
    for (auto &c : controls)
      if ((!c.rear || proc.showRear.load()) && c.contains(p))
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
    if (cached.value != patch.value || cached.wires != patch.wires ||
        cached.colors != patch.colors || rearVisible != proc.showRear.load() ||
        wiresHidden != proc.hideWires.load()) {
      rearVisible = proc.showRear.load();
      wiresHidden = proc.hideWires.load();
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
      repaint(45, 163, 133, 258);
    }
    if (std::abs(signal - l) > .04f) {
      signal = l;
      repaint(242, 212, 30, 26);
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
    if (!tempoField.isVisible())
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
    if (tempoField.isVisible())
      return;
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
    if (c->type == "action")
      name = c->name == "rear"   ? "Front / Rear"
             : c->name == "hide" ? "Show or hide cables"
                                 : "Disconnect all cables";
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
  // A passive multiple shares one signal across the three physical outlets.
  // Preserve the specific socket used for a manual gesture while this view
  // lives.
  std::array<const Control *, lab::targets> socketChoice{};
  const Control *sourceSocket(const lab::Patch &p, int index) const {
    int src = p.wires[index] - 1;
    if (!isPositiveAndBelow(src, lab::sources))
      return nullptr;
    auto *manual = socketChoice[index];
    if (manual && manual->port == src)
      return manual;
    if (src == 26 || src == 27) {
      int rotation =
          std::count(p.wires.begin(), p.wires.begin() + index, src + 1) % 3;
      for (auto &c : controls)
        if (c.output && c.port == src && rotation-- == 0)
          return &c;
    }
    return outs[src];
  }
  static Colour cableColour(int colour, int src) {
    static constexpr uint32 palette[] = {0xffef493d, 0xffff9126, 0xffffd82a,
                                         0xff5ee56a, 0xff33d0ee, 0xff4879ff,
                                         0xffcb6aff, 0xffff5b9f};
    return Colour(palette[colour > 0 && colour <= 8 ? colour - 1 : src % 8]);
  }
  Pt endpoint(const Control &c) const {
    if (c.rear && !proc.showRear.load())
      return {c.p.x, 451};
    return c.p;
  }
  static Path curve(Pt a, Pt b) {
    Path path;
    path.startNewSubPath(a);
    float sag = jlimit(35.f, 146.f, 32.f + .16f * std::abs(b.x - a.x));
    float dy = b.y - a.y;
    if (std::abs(dy) > 190)
      path.cubicTo(a.translated(0, dy * .63f), b.translated(0, -dy * .34f), b);
    else
      path.cubicTo(a.translated(0, sag), b.translated(0, sag), b);
    return path;
  }
  bool visibleCable(const Control *src, const Control *dest) const {
    return src && dest && !proc.hideWires.load() &&
           (proc.showRear.load() || !src->rear || !dest->rear);
  }
  static Rectangle<float> foldedRect(const Control &c) {
    return {c.p.x - 39, 439, 78, 25};
  }
  int cableAt(Pt point, const lab::Patch &p, bool foldedOnly = false) const {
    if (proc.hideWires.load())
      return -1;
    float nearest = 7;
    int result = -1;
    for (int i = lab::targets - 1; i >= 0; --i) {
      auto *a = sourceSocket(p, i), *b = ins[i];
      if (!visibleCable(a, b))
        continue;
      if (!proc.showRear.load() && (a->rear || b->rear) &&
          foldedRect(a->rear ? *a : *b).contains(point))
        return i;
      if (foldedOnly)
        continue;
      Pt on;
      curve(endpoint(*a), endpoint(*b)).getNearestPoint(point, on);
      float distance = point.getDistanceFrom(on);
      if (distance < nearest) {
        nearest = distance;
        result = i;
      }
    }
    return result;
  }
  void cable(Graphics &g, Pt a, Pt b, Colour colour, bool bright = false) {
    auto path = curve(a, b);
    if (bright) {
      g.setColour(Colours::white.withAlpha(.9f));
      g.strokePath(path, PathStrokeType(10));
    }
    g.setColour(Colours::black.withAlpha(.43f));
    g.strokePath(path, PathStrokeType(8), AffineTransform::translation(1, 3));
    g.setColour(colour.darker(.72f));
    g.strokePath(path, PathStrokeType(7));
    g.setColour(colour);
    g.strokePath(path, PathStrokeType(4.6f));
    g.setColour(colour.brighter(.65f));
    g.strokePath(path, PathStrokeType(1), AffineTransform::translation(-1, 0));
    for (auto end : {a, b}) {
      float dy = (end == a ? b.y - a.y : a.y - b.y) < -190 ? -10.f : 10.f;
      paintLine(g, end, end.translated(0, dy), 10, colour.darker(.4f));
      paintLine(g, end.translated(-1, 0), end.translated(-1, dy), 4, colour);
    }
  }
  void drawConnections(Graphics &g, const lab::Patch &p) {
    for (int pass = 0; pass < 2; ++pass) {
      for (int i = 0; i < lab::targets; ++i) {
        if ((highlighted == i) != (pass == 1))
          continue;
        auto *src = sourceSocket(p, i), *dest = ins[i];
        if (!visibleCable(src, dest))
          continue;
        auto colour = cableColour(p.colors[i], src->port);
        bool moving = drag == dest && drag->p.getDistanceFrom(cursor) > 5;
        cable(g, endpoint(*src), moving ? cursor : endpoint(*dest), colour,
              highlighted == i);
        if (!proc.showRear.load() && (src->rear || dest->rear)) {
          auto *rear = src->rear ? src : dest;
          auto box = foldedRect(*rear);
          g.setColour(Colour(0xff121314));
          g.fillRoundedRectangle(box, 4);
          g.setColour(colour);
          g.drawRoundedRectangle(box, 4, 2);
          g.setColour(Colours::white);
          g.setFont(FontOptions(13.f, Font::bold));
          g.drawFittedText(rear->name, box.reduced(3, 0).toNearestInt(),
                           Justification::centred, 1);
        }
      }
    }
    if (drag && drag->port >= 0 &&
        (drag->output || !p.wires[drag->port] || proc.hideWires.load()))
      cable(g, drag->p, cursor, cableColour(0, drag->port));
  }
  void changeColour(int i, const lab::Patch &p) {
    if (i < 0 || p.wires[i] == 0)
      return;
    remember();
    int current = p.colors[i] ? p.colors[i] : 1 + (p.wires[i] - 1) % 8;
    proc.setColor(i, 1 + current % 8);
    repaint();
  }
  void dropCable(const Control *to) {
    if (!to || to->port < 0)
      return;
    if (to->output != drag->output) {
      auto *out = drag->output ? drag : to, *in = drag->output ? to : drag;
      remember();
      int source =
          alternateCable && out->alternate >= 0 ? out->alternate : out->port;
      socketChoice[in->port] = source == out->port ? out : nullptr;
      proc.set(lab::count + in->port, source + 1);
    } else if (!drag->output) {
      auto patch = proc.patch();
      int prev = drag->port;
      if (!patch.wires[prev])
        return;
      remember();
      if (to != drag) {
        proc.set(lab::count + to->port, patch.wires[prev]);
        proc.setColor(to->port, patch.colors[prev]);
        socketChoice[to->port] = socketChoice[prev];
      }
      proc.set(lab::count + prev, 0);
      proc.setColor(prev, 0);
      socketChoice[prev] = nullptr;
    }
  }
  // The reference roller has a 17:72 opening. The centre highlight stays
  // fixed in space while the groove travels around the cylindrical surface.
  void renderWheel(Graphics &g, const Control &c) {
    const float x = c.p.x, y = c.p.y;
    if (c.name == "pitch") {
      g.setColour(Colour(0xff060607));
      g.fillRoundedRectangle(x - 36, y - 74, 124.f, 159.f, 4.f);
      g.setColour(Colour(0xff202020));
      g.fillRoundedRectangle(x - 34, y - 72, 120.f, 155.f, 3.f);
      g.setColour(Colour(0xff434343));
      g.drawRoundedRectangle(x - 34, y - 72, 120.f, 155.f, 3.f, .8f);
    }
    g.setColour(Colours::black);
    g.fillRoundedRectangle(x - 17, y - 67, 34.f, 134.f, 2.f);
    auto shade = ColourGradient(Colour(0xff080808), x, y - 65,
                                Colour(0xff070707), x, y + 65, false);
    shade.addColour(.12, Colour(0xff242424));
    shade.addColour(.32, Colour(0xff505050));
    shade.addColour(.5, Colour(0xff818181));
    shade.addColour(.7, Colour(0xff474747));
    shade.addColour(.9, Colour(0xff202020));
    g.setGradientFill(shade);
    g.fillRoundedRectangle(x - 14, y - 65, 28.f, 130.f, 3.f);
    auto sides = ColourGradient(Colour(0x9a000000), x - 14, y,
                                Colour(0xd9000000), x + 14, y, false);
    sides.addColour(.09, Colour(0x39ffffff));
    sides.addColour(.19, Colour(0x00000000));
    sides.addColour(.82, Colour(0x0c000000));
    sides.addColour(.91, Colour(0x66ffffff));
    g.setGradientFill(sides);
    g.fillRoundedRectangle(x - 14, y - 65, 28.f, 130.f, 3.f);
    auto along = c.name == "pitch" ? -pitch : 1 - 2 * mod;
    const float groove = y + 55 * along;
    g.setGradientFill(ColourGradient(Colour(0xff131313), x, groove - 5,
                                     Colour(0xff040404), x, groove + 5, false));
    g.fillRoundedRectangle(x - 14, groove - 5, 28.f, 10.f, 2.f);
    paintLine(g, {x - 12, groove - 5}, {x + 12, groove - 5}, 1.3f,
              Colour(0xffababab));
    paintLine(g, {x - 12, groove + 5}, {x + 12, groove + 5}, .85f,
              Colour(0xff616161));
    g.setColour(Colour(0xffeeeeee));
    g.setFont(FontOptions(12.f, Font::bold));
    g.drawText(c.name.toUpperCase(), roundToInt(x) - 24, roundToInt(y) + 67, 48,
               16, Justification::centred);
  }

  void rearPanel(Graphics &g) {
    g.setGradientFill(ColourGradient(Colour(0xff28272a), 237, 444,
                                     Colour(0xff0f1011), 237, 738, false));
    g.fillRoundedRectangle(233, 441, 1425, 298, 5);
    for (const auto &c : controls) {
      if (!c.rear)
        continue;
      const float x = c.p.x, y = c.p.y;
      if (c.first) {
        auto X = x - 39;
        g.setGradientFill(ColourGradient(Colour(0xff454649), X, 464,
                                         Colour(0xff222225), X, 632, false));
        g.fillRoundedRectangle(X, 464, c.width, 170, 4);
        g.setColour(Colour(0xffb3b4b7));
        g.drawRoundedRectangle(X, 464, c.width, 170, 4, 1.3f);
        g.setColour(c.hue);
        g.fillRoundedRectangle(X + 3, 467, c.width - 6, 30, 2);
        g.setColour(Colour(0xff161819));
        g.setFont(FontOptions(16.f, Font::bold));
        g.drawText(c.section, roundToInt(X), 466, roundToInt(c.width), 31,
                   Justification::centred);
      }
      g.setColour(c.output ? c.hue : Colours::ivory);
      g.setFont(FontOptions(13.f, Font::bold));
      g.drawText(c.output ? "OUT" : "IN", roundToInt(x) - 36, 508, 72, 19,
                 Justification::centred);
      // Reuse a high-resolution, unlabelled, front-panel jack on a dark module.
      g.drawImage(art, roundToInt(x) - 23, roundToInt(y) - 23, 46, 46, 684, 182,
                  48, 44);
      if (c.output) {
        g.setColour(Colours::ivory);
        g.fillRoundedRectangle(x - 38, y + 29, 76.f, 21.f, 2.f);
      }
      g.setColour(c.output ? Colour(0xff202022) : Colours::ivory);
      g.drawFittedText(c.label, roundToInt(x) - 37, roundToInt(y) + 29, 74, 21,
                       Justification::centred, 1);
    }
    g.setColour(Colour(0xffcce0e7));
    g.setFont(FontOptions(16.f, Font::bold));
    g.drawText(
        "Drag between OUT and IN.   Drag an input to reroute.   Click to "
        "disconnect.   Right-click to change color.",
        248, 687, 1393, 30, Justification::centred);
  }
  void action(Graphics &g, const Control &c) {
    const bool adj = c.name == "rear", hide = c.name == "hide";
    const bool on = adj    ? proc.showRear.load()
                    : hide ? proc.hideWires.load()
                           : false;
    g.setColour(&c == over ? Colours::ivory
                : on       ? Colour(0xff62d1e2)
                           : Colour(0xff111214));
    float x = c.p.x - 27, y = c.p.y - 13;
    g.fillRoundedRectangle(x, y, 54.f, 26.f, 3.f);
    g.setColour(&c == over || on ? Colour(0xff17171a) : Colour(0xffcff2fa));
    g.setFont(FontOptions(12.5f, Font::bold));
    auto label = adj    ? (on ? "FRONT" : "REAR")
                 : hide ? (on ? "SHOW" : "HIDE")
                        : "CLEAR";
    g.drawText(label, roundToInt(x), roundToInt(y), 54, 26,
               Justification::centred);
  }
  void actionPressed(const Control &c) {
    if (c.name == "rear")
      proc.showRear = !proc.showRear.load();
    else if (c.name == "hide")
      proc.hideWires = !proc.hideWires.load();
    else {
      auto patch = proc.patch();
      if (std::none_of(patch.wires.begin(), patch.wires.end(),
                       [](int x) { return x != 0; }))
        return;
      remember();
      for (int i = 0; i < lab::targets; ++i)
        if (patch.wires[i]) {
          proc.set(lab::count + i, 0);
          proc.setColor(i, 0);
        }
    }
    highlighted = -1;
    repaint();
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
      if (!c.angles.empty()) {
        int index = roundToInt(v[c.key] - lab::specs[c.key].low);
        angle = c.angles[jlimit(0, int(c.angles.size()) - 1, index)];
      }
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
    } else if (c.type == "wheel")
      renderWheel(g, c);
    else if (c.type == "action")
      action(g, c);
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
    Control *group = nullptr;
    const Colour stripes[] = {Colour(0xfff6e634), Colour(0xff59c8e4),
                              Colour(0xffcf8bf2), Colour(0xff82e55c)};
    int groupIndex = 0;
    for (auto &c : controls)
      if (c.port >= 0) {
        if (c.rear) {
          if (!group || c.section != group->section) {
            group = &c;
            c.first = true;
            c.hue = stripes[groupIndex++ % 4];
          }
          c.hue = group->hue;
          group->width = c.p.x - group->p.x + 78;
        }
        if (c.output) {
          if (!outs[c.port])
            outs[c.port] = &c;
        } else
          ins[c.port] = &c;
      }
    browser.setTopLeftPosition(int(root["presetStrip"]["x"]),
                               int(root["presetStrip"]["y"]));
    addAndMakeVisible(browser);
    addChildComponent(tempoField);
    tempoField.setComponentID("tempoField");
    tempoField.setInputRestrictions(8, "0123456789.,");
    tempoField.setPopupMenuEnabled(false);
    tempoField.setColour(TextEditor::focusedOutlineColourId,
                         Colour(0xff49c7de));
    tempoField.setJustification(Justification::centred);
    tempoField.setFont(FontOptions(19.f, Font::bold));
    tempoField.setColour(TextEditor::backgroundColourId, Colour(0xff102731));
    tempoField.setColour(TextEditor::textColourId, Colour(0xffb9f2ff));
    tempoField.setColour(TextEditor::highlightColourId, Colour(0xff176379));
    tempoField.onEscapeKey = tempoField.onFocusLost = [this] {
      tempoField.setVisible(false);
      browser.setReadout({});
    };
    tempoField.onReturnKey = [this] {
      if (!tempoField.isVisible())
        return;
      auto text = tempoField.getText().replaceCharacter(',', '.');
      double bpm = text.getDoubleValue();
      auto spec = lab::specs[lab::tempo];
      if (text.indexOfChar('.') != text.lastIndexOfChar('.') ||
          bpm < spec.low || bpm > spec.high) {
        tempoField.selectAll();
        browser.setReadout("Enter 30 to 300 BPM");
        return;
      }
      if (float(bpm) != float(proc.patch().value[lab::tempo])) {
        remember();
        proc.set(lab::tempo, float(bpm));
      }
      tempoField.setVisible(false);
      browser.setReadout({});
    };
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
    addChildComponent(unitSettings);
    browser.settings = [this] {
      unitSettings.setVisible(!unitSettings.isVisible());
      if (unitSettings.isVisible())
        unitSettings.toFront(true);
    };
    startTimerHz(30);
  }
  bool isInterestedInFileDrag(const StringArray &files) override {
    return browser.isInterestedInFileDrag(files);
  }
  void filesDropped(const StringArray &files, int x, int y) override {
    browser.filesDropped(files, x, y);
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
    if (proc.showRear.load())
      rearPanel(g);
    for (auto &c : controls)
      if (!c.rear || proc.showRear.load())
        renderControl(g, c, patch);
    drawConnections(g, patch);
    if (proc.showRear.load())
      return;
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
    if (tempoField.isVisible())
      return;
    auto h = hit(e.position);
    auto p = proc.patch();
    int wire = h ? -1 : cableAt(e.position, p);
    if (h && h->port >= 0 && !proc.hideWires.load()) {
      if (!h->output && p.wires[h->port])
        wire = h->port;
      else if (h->output) {
        for (int i = 0; i < lab::targets; ++i)
          if (h == sourceSocket(p, i)) {
            wire = i;
            break;
          }
      }
    }
    if (h == over && wire == highlighted)
      return;
    over = h;
    highlighted = wire;
    if (wire >= 0) {
      auto *source = sourceSocket(p, wire);
      browser.setReadout(source->name.substring(1) + "  >  " +
                         ins[wire]->name.substring(1));
    } else
      show(h);
    repaint();
    setMouseCursor(
        !h && wire < 0 ? MouseCursor::NormalCursor
        : h && (h->type == "knob" || h->type == "slider" || h->type == "wheel")
            ? MouseCursor::UpDownResizeCursor
            : MouseCursor::PointingHandCursor);
  }
  void mouseExit(const MouseEvent &) override {
    over = nullptr;
    highlighted = -1;
    if (!drag)
      show(nullptr);
    repaint();
  }
  void mouseDown(const MouseEvent &e) override {
    auto pt = e.position;
    cursor = pt;
    auto patch = proc.patch();
    if (e.mods.isPopupMenu()) {
      auto *c = hit(pt);
      int wire = c && c->port >= 0 && !c->output ? c->port : cableAt(pt, patch);
      changeColour(wire, patch);
      return;
    }
    if (!proc.showRear.load()) {
      int folded = cableAt(pt, patch, true);
      if (folded >= 0) {
        proc.showRear = true;
        highlighted = folded;
        repaint();
        return;
      }
    }
    if (!proc.showRear.load() && noteAt(pt) >= 0) {
      playing = true;
      key(noteAt(pt));
      return;
    }
    drag = hit(pt);
    if (!drag)
      return;
    auto &c = *drag;
    alternateCable = e.mods.isAltDown();
    if (c.type == "action")
      actionPressed(c);
    else if (c.type == "pad")
      pad(c);
    else if (c.type == "toggle")
      flip(c);
    else if (c.type == "wheel")
      wheel(pt);
    else if (c.type == "knob" || c.type == "slider") {
      if (c.key == lab::tempo && e.getNumberOfClicks() == 2 &&
          !e.mods.isAltDown()) {
        drag = nullptr;
        tempoField.setBounds(roundToInt(c.p.x) - 54, roundToInt(c.p.y) - 17,
                             108, 34);
        tempoField.setText(String(patch.value[lab::tempo], 3)
                               .trimCharactersAtEnd("0")
                               .trimCharactersAtEnd("."),
                           false);
        tempoField.setVisible(true);
        tempoField.toFront(true);
        tempoField.selectAll();
        browser.setReadout("BPM   Enter to apply   Esc to cancel");
        return;
      }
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
    if (drag && drag->port >= 0)
      dropCable(hit(e.position));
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
  Processor &proc;
  Face face;

public:
  Editor(Processor &p) : AudioProcessorEditor(p), proc(p), face(p) {
    addAndMakeVisible(face);
    setResizable(true, true);
    face.toBack();
    setResizeLimits(width / 2, height / 2, width * 2, height * 2);
    getConstrainer()->setFixedAspectRatio(double(width) / height);
    int preferred = jlimit(width / 2, width * 2, p.uiWidth.load());
    if (auto *display =
            Desktop::getInstance().getDisplays().getPrimaryDisplay()) {
      auto area = display->userArea.reduced(12, 36);
      preferred = jmax(width / 2, jmin(preferred, area.getWidth(),
                                       area.getHeight() * width / height));
    }
    setSize(preferred, roundToInt(preferred * double(height) / width));
  }
  void resized() override {
    if (getWidth() < 1 || getHeight() < 1)
      return;
    float scale = jmin(float(getWidth()) / width, float(getHeight()) / height);
    face.setTransform(AffineTransform::scale(scale).translated(
        (getWidth() - width * scale) * .5f,
        (getHeight() - height * scale) * .5f));
    proc.uiWidth = roundToInt(width * scale);
    AudioProcessorEditor::resized();
  }
};
} // namespace
juce::AudioProcessorEditor *Processor::createEditor() {
  return new Editor(*this);
}
