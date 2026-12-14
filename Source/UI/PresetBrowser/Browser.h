#pragma once
#include "../../Presets/Library.h"

namespace ui {
using namespace juce;

// Always part of the blue rail. Neither browsing nor naming opens a popup.
class Browser final : public Component {
  using Library = PresetLibrary;
  Processor &proc;
  Library lib;
  Library::Bank bank = Library::Factory;
  int category = 0, previousCategory = 0;
  std::vector<int> list;
  TextEditor title;
  String message, confirm, readout;
  uint32 until = 0;
  unsigned revision = 0;
  bool saving = false;
  const Colour ink{0xff102731}, paper{0xffb9f2ff};
  const StringArray tabs{String::fromUTF8("Fábrica"),
                         String::fromUTF8("Clásicos"), "Propios", "Favoritos"};
  const StringArray labels{"Todos",      "Bajos",   "Solistas",
                           "Metales",    "Teclas",  "Pads",
                           "Secuencias", "Efectos", "Otros"};
  int position(const Processor::Selection &s) const {
    for (int i = 0; i < int(list.size()); i++)
      if (lib.entries[list[i]].matches(s))
        return i;
    return -1;
  }
  void notice(const String &s) {
    message = s;
    until = Time::getMillisecondCounter() + 3000;
    repaint();
  }
  void cancel() {
    saving = false;
    title.setVisible(false);
    confirm.clear();
    message.clear();
    category = previousCategory;
    filter();
  }
  void filter() {
    list = lib.filter(bank, category, {});
    repaint();
  }
  void selectBank(Library::Bank b) {
    bank = b;
    category = 0;
    lib.refresh();
    filter();
  }
  void choose(int i) {
    if (!isPositiveAndBelow(i, int(list.size())))
      return;
    auto &e = lib.entries[list[i]];
    remember();
    if (e.id >= 0)
      proc.load(e.id);
    else if (!proc.readPreset(e.file)) {
      notice(String::fromUTF8("Archivo no válido"));
      return;
    }
    revision = proc.revision.load();
    message.clear();
    repaint();
  }
  void step(int d) {
    if (saving || list.empty())
      return;
    int i = position(proc.selection()), n = int(list.size());
    choose(i < 0 ? (d > 0 ? 0 : n - 1) : (i + n + d) % n);
  }
  void nextCategory(int d) {
    int n = labels.size();
    for (int i = 0; i < n; i++) {
      category = (category + n + d) % n;
      if (saving) {
        if (category)
          break;
      } else if (category == 0 || !lib.filter(bank, category, {}).empty())
        break;
    }
    filter();
    if (!saving && position(proc.selection()) < 0)
      choose(0);
  }
  void edit() {
    auto s = proc.selection();
    saving = true;
    previousCategory = category;
    message.clear();
    confirm.clear();
    category = 8;
    for (auto &e : lib.entries)
      if (e.matches(s))
        if (auto i = Library::categories.indexOf(e.category); i > 0)
          category = i;
    title.setVisible(true);
    title.setText(s.name, false);
    title.selectAll();
    if (isShowing())
      title.grabKeyboardFocus();
    repaint();
  }
  void save() {
    auto name = title.getText().trim();
    auto file = lib.destination(name);
    if (file == File{})
      notice(String::fromUTF8("Nombre no válido"));
    else if (file.exists() && name != confirm) {
      confirm = name;
      notice("Pulsa Reemplazar para confirmar");
    } else if (!lib.save(proc, name, category, name == confirm))
      notice("Error al guardar");
    else {
      cancel();
      sync();
      notice("Guardado en Propios");
    }
  }
  void arrow(Graphics &g, float x, bool right) {
    float dx = right ? 3.f : -3.f;
    Path path;
    path.startNewSubPath(x - dx, 15);
    path.lineTo(x + dx, 21);
    path.lineTo(x - dx, 27);
    g.strokePath(path, PathStrokeType(2));
  }

public:
  std::function<void()> remember;
  explicit Browser(Processor &p) : proc(p) {
    setBounds(49, 381, 1610, 43);
    addChildComponent(title);
    title.setBounds(605, 7, 347, 29);
    title.setFont(FontOptions(17.f));
    title.setInputRestrictions(60);
    title.setPopupMenuEnabled(false);
    title.setColour(TextEditor::backgroundColourId, ink);
    title.setColour(TextEditor::textColourId, Colours::white);
    title.onEscapeKey = [this] { cancel(); };
    title.onReturnKey = [this] { save(); };
    title.onTextChange = [this] {
      confirm.clear();
      message.clear();
      repaint();
    };
    sync();
  }
  void update() {
    if (proc.revision.load() != revision && !saving)
      sync();
    if (message.isNotEmpty() &&
        int32(until - Time::getMillisecondCounter()) <= 0) {
      message.clear();
      repaint();
    }
  }
  void sync() {
    revision = proc.revision.load();
    auto n = proc.selection().factory;
    selectBank(n < 0                   ? Library::User
               : n < lab::factoryCount ? Library::Factory
                                       : Library::Classics);
  }
  void setReadout(const String &value) {
    if (readout != value) {
      readout = value;
      repaint();
    }
  }
  void paint(Graphics &g) override {
    auto s = proc.selection();
    int pos = position(s);
    auto label = [&](String t, int x, int w, float size,
                     bool inverted = false) {
      g.setColour(inverted ? paper : ink);
      g.setFont(FontOptions(size, Font::bold));
      g.drawFittedText(t, x, 3, w, 36, Justification::centred, 1, .82f);
    };
    auto box = [&](float x, float w) {
      g.setColour(ink);
      g.fillRoundedRectangle(x, 7, w, 28, 4);
    };
    if (saving)
      label("NUEVO PRESET   /   ESCRIBE EL NOMBRE", 15, 389, 15);
    else
      for (int i = 0; i < 4; i++) {
        if (bank == i)
          box(8 + 99 * i, 97);
        label(tabs[i], 8 + 99 * i, 97, 16, bank == i);
      }
    g.setColour(ink);
    arrow(g, 425, false);
    arrow(g, 572, true);
    label(labels[category], 434, 128, 16);
    if (!saving) {
      box(600, 356);
      g.setColour(paper);
      arrow(g, 618, false);
      arrow(g, 936, true);
      label(list.empty() && s.factory >= 0
                ? (bank == Library::Favorites ? "Sin favoritos" : "Sin presets")
                : s.name + (s.changed(proc.patch()) ? " *" : ""),
            635, 284, 17, true);
      label(String(pos + 1) + " / " + String(int(list.size())), 960, 75, 15);
      Path star;
      star.addStar({1058, 21}, 5, 5, 12, 0);
      if (pos >= 0 && lib.entries[list[pos]].favorite)
        g.fillPath(star);
      else
        g.strokePath(star, PathStrokeType(1.65f));
    } else
      label("Cancelar", 960, 114, 16);
    box(1086, 125);
    label(saving ? (confirm.isEmpty() ? "Confirmar" : "Reemplazar") : "Guardar",
          1086, 125, 16, true);
    String info = readout;
    if (message.isNotEmpty() &&
        int32(until - Time::getMillisecondCounter()) > 0)
      info = message;
    if (info.isEmpty()) {
      if (saving)
        info = String::fromUTF8("Elige la categoría con las flechas");
      else if (list.empty())
        info = bank == Library::Favorites ? "Marca una estrella en otro banco"
                                          : "Guarda un sonido para empezar";
      else if (s.factory >= lab::factoryCount)
        info = String("Ref.  ") +
               lab::classics[s.factory - lab::factoryCount].artist;
      else
        info = "SEMI-MODULAR  /  ANALOG SYNTHESIZER";
    }
    label(info, 1225, 373, 14.8f);
  }
  void mouseDown(const MouseEvent &e) override {
    if (e.mods.isPopupMenu())
      return;
    if (e.x < 405 && !saving) {
      auto b = Library::Bank(jlimit(0, 3, (e.x - 8) / 99));
      selectBank(b);
      if (position(proc.selection()) < 0)
        choose(0);
    } else if (e.x >= 410 && e.x < 590)
      nextCategory(e.x < 445 ? -1 : 1);
    else if (e.x >= 600 && e.x < 958)
      step(e.x < 645 ? -1 : 1);
    else if (e.x >= 960 && e.x < 1080) {
      if (saving) {
        cancel();
        return;
      }
      if (e.x < 1036)
        return;
      auto i = position(proc.selection());
      if (i >= 0) {
        if (!lib.toggle(lib.entries[list[i]]))
          notice("Error al guardar favorito");
        filter();
        if (bank == Library::Favorites && position(proc.selection()) < 0) {
          if (list.empty() && category) {
            category = 0;
            filter();
          }
          choose(jmin(i, int(list.size()) - 1));
        }
      }
    } else if (e.x >= 1080 && e.x < 1220) {
      if (saving)
        save();
      else
        edit();
    }
  }
  void mouseWheelMove(const MouseEvent &e,
                      const MouseWheelDetails &w) override {
    if (e.x >= 410 && e.x < 590)
      nextCategory(w.deltaY < 0 ? 1 : -1);
    else
      step(w.deltaY < 0 ? 1 : -1);
  }
};
} // namespace ui
