#pragma once
#include "../../Presets/Library.h"

namespace ui {
using namespace juce;

// The browser expands down from the rail into the keyboard area. The synth
// surface and existing MIDI input remain accessible during auditioning.
class Browser final : public Component, private ScrollBar::Listener {
  using Library = PresetLibrary;
  using Entry = Library::Entry;
  struct Search : TextEditor {
    std::function<bool(const KeyPress &)> navigate;
    bool keyPressed(const KeyPress &k) override {
      return navigate(k) || TextEditor::keyPressed(k);
    }
  };
  enum Action { SaveAs, Duplicate, Rename };
  enum Transfer { Import, Export, ExportBank };
  Processor &proc;
  Library lib;
  Library::Bank bank = Library::Factory;
  int category = 0, previousCategory = 0;
  int groupIndex = 0, first = 0, cursor = 0, hover = -1;
  static constexpr int rowY = 147, rowH = 28, rows = 7, panelHeight = 354;
  std::vector<int> list;
  TextEditor title;
  Search search;
  ScrollBar scroll{true};
  std::unique_ptr<FileChooser> chooser;
  String message, confirm, readout, deleting;
  uint32 until = 0;
  unsigned revision = 0;
  bool saving = false, open = false;
  Action action = SaveAs;
  const Colour ink{0xff102731}, paper{0xffb9f2ff}, cyan{0xff49c7de},
      dim{0xff93abb3};
  const StringArray tabs{String::fromUTF8("Fábrica"),
                         String::fromUTF8("Clásicos"), "Propios", "Favoritos",
                         "Importados"};
  const StringArray labels{"Todos",
                           "Bajos",
                           "Solistas",
                           "Metales",
                           "Teclas",
                           "Pads",
                           "Secuencias",
                           "Efectos",
                           "Otros",
                           "Pluck",
                           String::fromUTF8("Parafonía"),
                           "Arpegio",
                           "Drone",
                           "Experimental"};
  String group() const {
    return groupIndex > 0 && groupIndex <= lib.groups.size()
               ? lib.groups[groupIndex - 1]
               : String{};
  }
  int position(const Processor::Selection &s) const {
    for (int i = 0; i < int(list.size()); i++)
      if (lib.entries[list[i]].matches(s))
        return i;
    return -1;
  }
  const Entry *active() const {
    auto s = proc.selection();
    for (auto &e : lib.entries)
      if (e.matches(s))
        return &e;
    return nullptr;
  }
  void notice(const String &s) {
    message = s;
    until = Time::getMillisecondCounter() + 4200;
    repaint();
  }
  void scrollBarMoved(ScrollBar *, double start) override {
    first = roundToInt(start);
    hover = -1;
    repaint();
  }
  void reveal(int index) {
    cursor = jlimit(0, jmax(0, int(list.size()) - 1), index);
    first = jlimit(jmax(0, cursor - rows + 1),
                   jmin(cursor, jmax(0, int(list.size()) - rows)), first);
    scroll.setRangeLimits(0., jmax(rows, int(list.size())),
                          dontSendNotification);
    scroll.setCurrentRange(first, rows, dontSendNotification);
    repaint();
  }
  void filter() {
    list = lib.filter(bank, category, search.getText().trim(), group());
    deleting.clear();
    hover = -1;
    first = 0;
    reveal(position(proc.selection()));
  }
  void selectBank(Library::Bank b) {
    bank = b;
    category = groupIndex = 0;
    search.setText({}, false);
    lib.refresh();
    filter();
  }
  void showList(bool visible) {
    open = visible;
    setSize(1610, open ? panelHeight : 43);
    search.setVisible(open);
    scroll.setVisible(open && int(list.size()) > rows);
    if (open) {
      toFront(false);
      auto currentGroup = group();
      lib.refresh();
      groupIndex = lib.groups.indexOf(currentGroup) + 1;
      filter();
      if (isShowing())
        search.grabKeyboardFocus();
    } else if (search.getText().isNotEmpty()) {
      search.setText({}, false);
      filter();
    }
    deleting.clear();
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
  bool choose(int i) {
    if (!isPositiveAndBelow(i, int(list.size())))
      return false;
    auto &e = lib.entries[list[i]];
    if (remember)
      remember();
    auto result = lib.load(proc, e);
    if (result.failed()) {
      notice(result.getErrorMessage());
      return false;
    }
    revision = proc.revision.load();
    message.clear();
    deleting.clear();
    reveal(i);
    return true;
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
      } else if (category == 0 ||
                 !lib.filter(bank, category, {}, group()).empty())
        break;
    }
    if (saving) {
      repaint();
      return;
    }
    filter();
    if (!open && position(proc.selection()) < 0)
      choose(0);
  }
  void edit(Action a = SaveAs) {
    auto s = proc.selection();
    showList(false);
    saving = true;
    action = a;
    previousCategory = category;
    message.clear();
    confirm.clear();
    category = 8;
    if (auto *e = active())
      if (auto i = Library::categories.indexOf(e->category); i > 0)
        category = i;
    title.setVisible(true);
    title.setText(a == Duplicate ? s.name.substring(0, 52) + " copia" : s.name,
                  false);
    title.selectAll();
    if (isShowing())
      title.grabKeyboardFocus();
    repaint();
  }
  void save() {
    auto name = title.getText().trim();
    auto file = lib.destination(name);
    if (file == File{})
      return notice(String::fromUTF8("Nombre no válido"));
    if (action == Rename) {
      auto *e = active();
      if (!e || !lib.rename(proc, *e, name))
        return notice("Elige un nombre nuevo");
    } else if (file.exists() && name != confirm) {
      confirm = name;
      return notice("Pulsa Reemplazar para confirmar");
    } else if (!lib.save(proc, name, category, name == confirm))
      return notice("Error al guardar");
    cancel();
    sync();
    notice("Guardado en Propios");
  }
  void favorite(int i) {
    if (!isPositiveAndBelow(i, int(list.size())))
      return;
    if (!lib.toggle(lib.entries[list[i]]))
      return notice("Error al guardar favorito");
    int old = first;
    filter();
    first = jmin(old, jmax(0, int(list.size()) - rows));
    scroll.setCurrentRangeStart(first, dontSendNotification);
    if (bank == Library::Favorites && !open && position(proc.selection()) < 0)
      choose(jmin(i, int(list.size()) - 1));
  }
  void remove() {
    auto *e = active();
    if (!e || !e->editable())
      return;
    if (deleting != e->key) {
      deleting = e->key;
      return notice("Pulsa otra vez para borrar");
    }
    if (!lib.remove(*e))
      return notice("No se pudo mover a la papelera");
    lib.refresh();
    filter();
    notice("Archivo enviado a la papelera");
  }
  void importFile(const File &file) {
    File dest;
    auto result = lib.importFile(file, dest);
    if (result.failed())
      return notice(result.getErrorMessage());
    selectBank(Library::Imported);
    if (dest.hasFileExtension(".matriarchbank")) {
      groupIndex = lib.groups.indexOf(dest.getFileNameWithoutExtension()) + 1;
      filter();
    }
    for (int i = 0; i < int(list.size()); ++i)
      if (lib.entries[list[i]].file == dest) {
        if (choose(i))
          notice("Importado");
        return;
      }
    notice("Error al abrir la copia");
  }
  void transfer(Transfer op) {
    bool importing = op == Import;
    bool isBank = op == ExportBank;
    native::Bank out;
    native::Preset preset;
    String name;
    if (isBank) {
      name = group().isNotEmpty() ? group() : tabs[bank];
      auto result = lib.exportList(list, name, out);
      if (result.failed())
        return notice(result.getErrorMessage());
    } else if (!importing) {
      if (auto *e = active(); e && !e->legacy()) {
        auto result = Library::materialize(*e, preset);
        if (result.failed())
          return notice(result.getErrorMessage());
      }
      name = preset.name = proc.selection().name;
      if (preset.category.isEmpty())
        preset.category = "Other";
      preset.patch = proc.patch();
    }
    auto extension = String(isBank ? ".matriarchbank" : ".matriarch");
    auto parent = File::getSpecialLocation(File::userDocumentsDirectory);
    auto initial =
        importing
            ? parent
            : parent.getChildFile(File::createLegalFileName(name) + extension);
    chooser = std::make_unique<FileChooser>(
        importing ? "Importar preset o banco" : "Exportar", initial,
        importing ? String("*.matriarch;*.matriarchbank") : "*" + extension);
    int flags = FileBrowserComponent::canSelectFiles |
                (importing ? FileBrowserComponent::openMode
                           : (FileBrowserComponent::saveMode |
                              FileBrowserComponent::warnAboutOverwriting));
    chooser->launchAsync(
        flags, [self = SafePointer<Browser>(this), op, extension,
                preset = std::move(preset),
                out = std::move(out)](const FileChooser &chosen) {
          if (!self)
            return;
          auto f = chosen.getResult();
          if (f == File{})
            return;
          if (op == Import)
            return self->importFile(f);
          if (!f.hasFileExtension(extension)) {
            f = f.withFileExtension(extension);
            if (f.exists())
              return self->notice("Incluye la extension para reemplazar");
          }
          auto r = op == ExportBank ? native::write(f, out)
                                    : native::write(f, preset);
          self->notice(r.wasOk() ? "Exportado" : r.getErrorMessage());
        });
  }
  bool navigate(const KeyPress &k) {
    if (!open)
      return false;
    if (k == KeyPress::escapeKey) {
      showList(false);
      return true;
    }
    if (k == KeyPress::returnKey) {
      if (choose(cursor))
        showList(false);
      return true;
    }
    if (k == KeyPress::upKey)
      reveal(cursor - 1);
    else if (k == KeyPress::downKey)
      reveal(cursor + 1);
    else if (k == KeyPress::pageUpKey)
      reveal(cursor - rows);
    else if (k == KeyPress::pageDownKey)
      reveal(cursor + rows);
    else
      return false;
    return true;
  }
  void arrow(Graphics &g, float x, bool right, float y = 21) {
    float dx = right ? 3.f : -3.f;
    Path path;
    path.startNewSubPath(x - dx, y - 6);
    path.lineTo(x + dx, y);
    path.lineTo(x - dx, y + 6);
    g.strokePath(path, PathStrokeType(2));
  }
  void star(Graphics &g, float x, float y, bool selected) {
    Path path;
    path.addStar({x, y}, 5, 5, 11, 0);
    if (selected)
      g.fillPath(path);
    else
      g.strokePath(path, PathStrokeType(1.5f));
  }

public:
  std::function<void()> remember, settings;
  explicit Browser(Processor &p) : proc(p) {
    setBounds(49, 381, 1610, 43);
    setWantsKeyboardFocus(true);
    for (auto *e : {&title, static_cast<TextEditor *>(&search)}) {
      addChildComponent(*e);
      e->setFont(FontOptions(17.f));
      e->setInputRestrictions(60);
      e->setPopupMenuEnabled(false);
      e->setColour(TextEditor::backgroundColourId, ink);
      e->setColour(TextEditor::textColourId, Colours::white);
      e->setColour(TextEditor::focusedOutlineColourId, cyan);
    }
    title.setBounds(605, 7, 347, 29);
    title.onEscapeKey = [this] { cancel(); };
    title.onReturnKey = [this] { save(); };
    title.onTextChange = [this] {
      confirm.clear();
      message.clear();
      repaint();
    };
    search.setBounds(20, 56, 428, 30);
    search.setTextToShowWhenEmpty("Buscar nombre, autor, etiqueta o banco",
                                  dim);
    search.onTextChange = [this] {
      if (open)
        filter();
    };
    search.navigate = [this](const KeyPress &k) { return navigate(k); };
    addChildComponent(scroll);
    scroll.setBounds(1196, rowY, 14, rows * rowH);
    scroll.setColour(ScrollBar::thumbColourId, cyan);
    scroll.addListener(this);
    sync();
  }
  ~Browser() override { scroll.removeListener(this); }
  bool isInterestedInFileDrag(const StringArray &files) {
    return files.size() == 1 &&
           File(files[0]).hasFileExtension(".matriarch;.matriarchbank");
  }
  void filesDropped(const StringArray &files, int, int) {
    if (!isInterestedInFileDrag(files))
      return notice("Arrastra un preset o un banco");
    if (saving)
      cancel();
    importFile(File(files[0]));
  }
  bool keyPressed(const KeyPress &k) override { return navigate(k); }
  void update() {
    if (proc.revision.load() != revision && !saving)
      sync();
    if (message.isNotEmpty() &&
        int32(until - Time::getMillisecondCounter()) <= 0) {
      message.clear();
      deleting.clear();
      repaint();
    }
  }
  void sync() {
    revision = proc.revision.load();
    auto n = proc.selection().factory;
    selectBank(n < 0                   ? Library::User
               : n < lab::factoryCount ? Library::Factory
                                       : Library::Classics);
    if (auto *e = active(); e && e->bank() == Library::Imported) {
      bank = Library::Imported;
      groupIndex = lib.groups.indexOf(e->group) + 1;
      filter();
    }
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
      label(action == Rename      ? "RENOMBRAR PRESET"
            : action == Duplicate ? "DUPLICAR PRESET"
                                  : "GUARDAR COMO",
            15, 389, 15);
    else
      for (int i = 0; i < tabs.size(); i++) {
        if (bank == i)
          box(5 + 80 * i, 79);
        label(tabs[i], 6 + 80 * i, 77, 14.5f, bank == i);
      }
    if (!saving || action != Rename) {
      g.setColour(ink);
      arrow(g, 425, false);
      arrow(g, 572, true);
      label(labels[category], 434, 128, 16);
    }
    if (!saving) {
      box(600, 356);
      g.setColour(paper);
      arrow(g, 618, false);
      arrow(g, 936, true);
      Path down;
      down.addTriangle(895, open ? 24 : 18, 907, open ? 24 : 18, 901,
                       open ? 18 : 24);
      g.fillPath(down);
      label(s.name + (s.changed(proc.patch()) ? " *" : ""), 635, 254, 17, true);
      label(pos < 0 ? String("- / ") + String(int(list.size()))
                    : String(pos + 1) + " / " + String(int(list.size())),
            958, 78, 14);
      if (pos < 0)
        g.setOpacity(.33f);
      star(g, 1058, 21, pos >= 0 && lib.entries[list[pos]].favorite);
      g.setOpacity(1);
    } else
      label("Cancelar", 960, 114, 16);
    box(1086, 125);
    label(saving ? (confirm.isEmpty() ? "Confirmar" : "Reemplazar") : "Guardar",
          1086, 125, 16, true);
    String info = message.isEmpty() ? readout : message;
    if (info.isEmpty()) {
      if (saving)
        info = action == Rename ? "Escribe otro nombre"
                                : String::fromUTF8("Categoría con las flechas");
      else if (list.empty())
        info = bank == Library::Favorites  ? "Marca una estrella en otro banco"
               : bank == Library::Imported ? "Arrastra un preset o banco"
                                           : "Sin resultados";
      else if (s.factory >= lab::factoryCount && s.factory < lab::bankSize)
        info =
            "Ref.  " + String::fromUTF8(
                           lab::classics[s.factory - lab::factoryCount].artist);
      else
        info = "SEMI-MODULAR ANALOG SYNTHESIZER";
    }
    label(info, 1217, 275, 13.7f);
    box(1500, 103);
    label("Settings", 1500, 103, 15, true);
    if (open)
      drawList(g, pos);
  }

  void drawList(Graphics &g, int pos) {
    auto text = [&](const String &s, int x, int y, int w, int h, Colour colour,
                    float size = 16, bool left = false) {
      g.setColour(colour);
      g.setFont(FontOptions(size, Font::bold));
      g.drawFittedText(
          s, x, y, w, h,
          left ? Justification::centredLeft : Justification::centred, 1, .78f);
    };
    auto block = [&](int x, int y, int w, int h, Colour colour) {
      g.setColour(colour);
      g.fillRoundedRectangle(float(x), float(y), float(w), float(h), 4);
    };
    block(0, 43, 1610, panelHeight - 43, Colour(0xff121b20));
    const Colour grey(0xff23333c), white(0xfff4f8fb);
    block(462, 56, 435, 30, grey);
    if (bank == Library::Imported) {
      g.setColour(cyan);
      arrow(g, 480, false, 71);
      arrow(g, 879, true, 71);
      text(groupIndex ? group() : "Todas las importaciones", 499, 56, 362, 30,
           paper);
    } else
      text(tabs[bank], 462, 56, 435, 30, paper);
    text(String(int(list.size())) + " sonidos", 920, 56, 158, 30, dim, 15);
    block(1086, 56, 124, 30, grey);
    text("Cerrar", 1086, 56, 124, 30, paper);
    for (int i = 0; i < labels.size(); ++i) {
      int x = 20 + i % 7 * 171, y = 92 + i / 7 * 25;
      block(x, y, 166, 23, i == category ? cyan : grey);
      text(labels[i], x, y, 166, 23, i == category ? ink : paper, 14.8f);
    }
    for (int row = 0; row < rows; row++) {
      int i = first + row, y = rowY + row * rowH;
      if (i >= int(list.size()))
        break;
      auto &e = lib.entries[list[i]];
      bool selected = pos == i;
      block(20, y, 1170, rowH - 1,
            selected ? cyan
                     : (i == hover    ? Colour(0xff385262)
                        : i == cursor ? Colour(0xff29495a)
                        : row % 2     ? grey
                                      : ink));
      if (i == cursor) {
        g.setColour(selected ? ink : cyan);
        g.fillRect(21, y + 2, 4, rowH - 5);
      }
      Colour secondary = selected ? ink : dim;
      g.setColour(e.favorite ? Colour(0xffffd945) : secondary);
      star(g, 48, float(y + 13), e.favorite);
      text(String(i + 1), 71, y, 50, rowH, secondary, 15);
      text(e.name, 140, y, 427, rowH, selected ? ink : white, 16.8f, true);
      text(e.category, 584, y, 153, rowH, secondary, 15, true);
      text(e.author, 745, y, 235, rowH, secondary, 15, true);
      text(e.group.isEmpty() ? tabs[e.bank()] : e.group, 986, y, 192, rowH,
           secondary, 15, true);
    }
    if (list.empty())
      text("Sin resultados", 20, rowY, 1170, rows * rowH, dim, 19);
    auto *e = active();
    bool editable = e && e->editable();
    bool pending = editable && deleting == e->key;
    auto btn = [&](int i, const String &s, bool enabled = true) {
      int x = 1230 + i % 2 * 186, y = 94 + i / 2 * 42;
      block(x, y, 177, 36, enabled ? grey : ink);
      text(s, x, y, 177, 36,
           enabled ? (i == 3 ? Colour(0xffffa590) : paper) : dim.withAlpha(.6f),
           15);
    };
    text("BIBLIOTECA", 1230, 56, 362, 30, cyan, 16);
    btn(0, "Guardar como");
    btn(1, "Duplicar");
    btn(2, "Renombrar", editable);
    btn(3, pending ? "Confirmar borrado" : "Borrar", editable);
    btn(4, "Importar");
    btn(5, "Exportar preset");
    btn(6, "Exportar banco", !list.empty());
    btn(7, "Abrir carpeta");
    btn(8, "Init");
    btn(9, "Restaurar unidad");
    text(message.isNotEmpty()
             ? message
             : String::fromUTF8("↑ ↓  Navegar    Intro  Cargar    Esc  Cerrar"),
         1225, 304, 368, 39, dim, 15);
  }
  void listClick(int x, int y) {
    if (y >= 56 && y < 86 && x >= 1086 && x <= 1210)
      return showList(false);
    if (bank == Library::Imported && x >= 462 && x <= 897 && y >= 56 &&
        y < 86) {
      int n = lib.groups.size() + 1;
      groupIndex = (groupIndex + n + (x < 512 ? -1 : 1)) % n;
      filter();
      return;
    }
    if (x >= 20 && x < 1210 && y >= 92 && y < 142) {
      category = (x - 20) / 171 + 7 * ((y - 92) / 25);
      filter();
      return;
    }
    if (x >= 20 && x < 1190 && y >= rowY && y < rowY + rows * rowH) {
      int i = first + (y - rowY) / rowH;
      if (x < 71)
        favorite(i);
      else if (choose(i))
        showList(false);
      return;
    }
    if (x < 1230 || x >= 1593 || y < 94 || y >= 304)
      return;
    switch ((y - 94) / 42 * 2 + (x - 1230) / 186) {
    case 0:
      edit();
      break;
    case 1:
      edit(Duplicate);
      break;
    case 2:
      if (auto *e = active(); e && e->editable())
        edit(Rename);
      break;
    case 3:
      remove();
      break;
    case 4:
      transfer(Import);
      break;
    case 5:
      transfer(Export);
      break;
    case 6:
      transfer(ExportBank);
      break;
    case 7:
      if (lib.ensureFolders())
        lib.directory.revealToUser();
      else
        notice("Error al abrir carpeta");
      break;
    case 8:
      if (remember)
        remember();
      proc.load(0);
      sync();
      showList(false);
      break;
    case 9:
      if (remember)
        remember();
      notice(proc.restoreReferenceUnit() ? "Unidad restaurada"
                                         : "Sin unidad de referencia");
      break;
    }
  }
  void mouseDown(const MouseEvent &e) override {
    if (e.mods.isPopupMenu())
      return;
    if (open && e.y >= 43)
      return listClick(e.x, e.y);
    if (e.x < 405 && !saving) {
      auto b = Library::Bank(jlimit(0, 4, (e.x - 5) / 80));
      selectBank(b);
      if (!open && position(proc.selection()) < 0)
        choose(0);
    } else if (e.x >= 410 && e.x < 590 && (!saving || action != Rename))
      nextCategory(e.x < 445 ? -1 : 1);
    else if (e.x >= 600 && e.x < 958 && !saving) {
      if (e.x >= 645 && e.x < 918)
        showList(!open);
      else
        step(e.x < 645 ? -1 : 1);
    } else if (e.x >= 960 && e.x < 1080) {
      if (saving)
        return cancel();
      if (e.x >= 1036)
        favorite(position(proc.selection()));
    } else if (e.x >= 1080 && e.x < 1220) {
      if (saving)
        save();
      else
        edit();
    } else if (e.x >= 1500 && settings && !saving) {
      showList(false);
      settings();
    }
  }
  void mouseMove(const MouseEvent &e) override {
    if (!open)
      return;
    int i = e.x >= 20 && e.x < 1190 && e.y >= rowY && e.y < rowY + rows * rowH
                ? first + (e.y - rowY) / rowH
                : -1;
    if (i != hover) {
      hover = i;
      repaint();
    }
  }
  void mouseWheelMove(const MouseEvent &e,
                      const MouseWheelDetails &w) override {
    if (!w.deltaY)
      return;
    if (open && e.y >= 43) {
      first = jlimit(0, jmax(0, int(list.size()) - rows),
                     first + (w.deltaY < 0 ? 2 : -2));
      scroll.setCurrentRangeStart(first, dontSendNotification);
      repaint();
    } else if (e.x >= 410 && e.x < 590 && (!saving || action != Rename))
      nextCategory(w.deltaY < 0 ? 1 : -1);
    else
      step(w.deltaY < 0 ? 1 : -1);
  }
};
} // namespace ui
