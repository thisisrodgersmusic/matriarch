#pragma once
#include "../PluginProcessor.h"
#include "Format.h"

// Only used on the message thread. The bank and user files are validated
// before indexing, so browsing never mutates the audio engine.
class PresetLibrary {
  using String = juce::String;
  using File = juce::File;
  using Result = juce::Result;

public:
  enum Bank { Factory, Classics, User, Favorites, Imported };
  static inline const juce::StringArray categories{
      "All",        "Bass",     "Lead",  "Brass",       "Keys",
      "Pad",        "Sequence", "FX",    "Other",       "Pluck",
      "Paraphonic", "Arpeggio", "Drone", "Experimental"};
  struct Entry {
    int id;
    String name, category;
    File file;
    bool favorite = false;
    Bank collection = User;
    String group, key, author, tags;
    int bankSlot = -1;
    Bank bank() const { return collection; }
    bool matches(const Processor::Selection &s) const {
      if (id >= 0)
        return id == s.factory;
      return s.factory < 0 &&
             (s.sourceKey.isNotEmpty() ? key == s.sourceKey
                                       : collection == User && s.name == name);
    }
    bool legacy() const { return file.hasFileExtension(".mlab"); }
    bool editable() const { return id < 0 && !legacy() && bankSlot < 0; }
  };
  std::vector<Entry> entries;
  juce::StringArray groups;
  const File directory;
  explicit PresetLibrary(
      File root = File::getSpecialLocation(File::userApplicationDataDirectory)
                      .getChildFile("Matriarch Lab"))
      : directory(root.getChildFile("Presets")),
        stars(root.getChildFile("Favorites")),
        users(directory.getChildFile("User")),
        banks(directory.getChildFile("Banks")),
        imported(directory.getChildFile("Imported")) {}

  bool ensureFolders() const {
    for (auto d : {directory.getChildFile("Factory"), users, banks, imported})
      if (d.createDirectory().failed())
        return false;
    return true;
  }
  void refresh() {
    entries.clear();
    groups.clear();
    for (int i = 0; i < lab::bankSize; i++) {
      Entry e{i, String::fromUTF8(lab::names[i]), lab::category(i), {}};
      e.collection = i < lab::factoryCount ? Factory : Classics;
      if (i >= lab::factoryCount)
        e.author =
            String::fromUTF8(lab::classics[i - lab::factoryCount].artist);
      // Old favorites named bank-13 through bank-24 belong to Classics.
      if (i >= 13 && i < lab::factoryCount)
        e.key = "expanded-" + String(i);
      else if (i >= lab::factoryCount + 12)
        e.key = "classic-" + String(i - lab::factoryCount);
      else
        e.key = "bank-" +
                String(i < lab::factoryCount ? i : i - lab::factoryCount + 13);
      add(e);
    }
    auto files = [](const File &d, const String &mask) {
      auto result = d.findChildFiles(File::findFiles, false, mask);
      result.sort();
      return result;
    };
    auto index = [&](const File &f, const native::Preset &p, Bank b,
                     int slot = -1) {
      Entry e{-1, p.name, p.category, f};
      e.collection = b;
      e.author = p.author;
      e.tags = p.tags.joinIntoString(" ");
      e.bankSlot = slot;
      if (slot >= 0)
        e.group = f.getFileNameWithoutExtension();
      if (b == User)
        e.key = userKey(e.name);
      else
        e.key = "import-" + String::toHexString((f.getFileName() + "/" +
                                                 String(slot) + "/" + p.name)
                                                    .hashCode64());
      add(e);
    };
    for (auto &d : {users, imported})
      for (auto &f : files(d, "*.matriarch")) {
        native::Preset p;
        if (native::read(f, p).wasOk())
          index(f, p, d == users ? User : Imported);
      }
    // Display old files in place. A native save with the same name shadows
    // the old file, but the original remains recoverable on disk.
    for (auto &f : files(directory, "*.mlab")) {
      juce::MemoryBlock bytes;
      if (f.getSize() >= 1024 * 1024 || !f.loadFileAsData(bytes))
        continue;
      auto xml = juce::AudioProcessor::getXmlFromBinary(bytes.getData(),
                                                        int(bytes.getSize()));
      if (!xml || !xml->hasTagName("MatriarchV1"))
        continue;
      auto name = f.getFileNameWithoutExtension();
      if (destination(name).existsAsFile())
        continue;
      Entry e{-1, name, xml->getStringAttribute("category", "Other"), f};
      e.key = userKey(name);
      add(e);
    }
    for (auto &f : files(banks, "*.matriarchbank")) {
      native::Bank b;
      if (native::read(f, b).failed())
        continue;
      groups.add(f.getFileNameWithoutExtension());
      for (int i = 0; i < int(b.presets.size()); ++i)
        index(f, b.presets[i], Imported, i);
    }
  }

  bool toggle(Entry &e) {
    auto file = marker(e);
    if (e.favorite) {
      if (!file.deleteFile())
        return false;
    } else if (stars.createDirectory().failed() || file.create().failed())
      return false;
    e.favorite = !e.favorite;
    return true;
  }
  File destination(const String &name) const {
    if (name.isEmpty() || name.startsWithChar('.') || name != name.trim() ||
        name != File::createLegalFileName(name) || name.length() > 60)
      return {};
    return users.getChildFile(name + ".matriarch");
  }
  Result save(Processor &proc, const String &name, int category, bool replace) {
    auto file = destination(name);
    if (file == File{})
      return Result::fail("Invalid preset name");
    if (category < 1 || category >= categories.size())
      return Result::fail("Choose a preset category");
    if (!replace && file.exists())
      return Result::fail("Preset already exists");
    if (users.createDirectory().failed())
      return Result::fail("Cannot create the User folder");
    if (auto r = proc.writePreset(file, categories[category]); r.failed())
      return r;
    refresh();
    return Result::ok();
  }

  static Result materialize(const Entry &e, native::Preset &p) {
    if (e.id >= 0) {
      p.name = e.name;
      p.category = e.category;
      p.author = e.author;
      p.patch = lab::preset(e.id);
      return Result::ok();
    }
    if (e.legacy())
      return Result::fail("Save the .mlab preset in the current format");
    if (e.bankSlot < 0)
      return native::read(e.file, p);
    native::Bank b;
    auto result = native::read(e.file, b);
    if (result.failed())
      return result;
    if (!juce::isPositiveAndBelow(e.bankSlot, int(b.presets.size())) ||
        b.presets[e.bankSlot].name != e.name)
      return Result::fail("The bank has changed");
    p = b.presets[e.bankSlot];
    return Result::ok();
  }
  // Snapshot before the asynchronous file dialog. The sound in the editor
  // remains exportable even if its original file has moved.
  static native::Preset capture(const Processor &proc, const Entry *source) {
    native::Preset p;
    if (source && !source->legacy())
      materialize(*source, p); // Best-effort metadata only.
    p.name = proc.selection().name;
    if (p.category.isEmpty())
      p.category = "Other";
    p.patch = proc.patch();
    return p;
  }

  Result load(Processor &proc, const Entry &e) const {
    if (e.id >= 0)
      proc.load(e.id);
    else if (e.legacy()) {
      if (!proc.readPreset(e.file))
        return Result::fail("Could not read the .mlab preset");
    } else {
      native::Preset p;
      auto result = materialize(e, p);
      if (result.failed())
        return result;
      proc.applyPreset(p.patch, p.name);
      auto s = proc.selection();
      s.sourceKey = e.key;
      proc.select(s);
    }
    return Result::ok();
  }

  Result importFile(const File &f, File &dest) {
    if (f.hasFileExtension(".matriarchbank")) {
      native::Bank b;
      auto r = native::read(f, b);
      if (r.failed())
        return r;
      if (!ensureFolders())
        return Result::fail("Could not create the folder");
      dest = banks.getNonexistentChildFile(File::createLegalFileName(b.name),
                                           ".matriarchbank", true);
      return native::write(dest, b);
    }
    if (!f.hasFileExtension(".matriarch"))
      return Result::fail("Unsupported file format");
    native::Preset p;
    auto r = native::read(f, p);
    if (r.failed())
      return r;
    if (!ensureFolders())
      return Result::fail("Could not create the folder");
    dest = imported.getNonexistentChildFile(File::createLegalFileName(p.name),
                                            ".matriarch", true);
    return native::write(dest, p);
  }
  Result exportList(const std::vector<int> &list, const String &name,
                    native::Bank &out) const {
    if (list.empty() || list.size() > 512)
      return Result::fail("Select 1 to 512 presets");
    out.name = name;
    juce::StringArray used;
    native::Bank source;
    File current;
    for (auto i : list) {
      auto &e = entries[i];
      native::Preset p;
      if (e.bankSlot >= 0) {
        if (current != e.file) {
          auto r = native::read(e.file, source);
          if (r.failed())
            return r;
          current = e.file;
        }
        if (!juce::isPositiveAndBelow(e.bankSlot, int(source.presets.size())) ||
            source.presets[e.bankSlot].name != e.name)
          return Result::fail("The bank has changed");
        p = source.presets[e.bankSlot];
      } else {
        auto r = materialize(e, p);
        if (r.failed())
          return r;
      }
      int suffix = 2;
      while (used.contains(p.name, true))
        p.name = e.name.substring(0, 52) + " (" + String(suffix++) + ")";
      used.add(p.name);
      out.presets.push_back(std::move(p));
    }
    return Result::ok();
  }
  bool remove(const Entry &e) const {
    if (!e.editable() || !e.file.moveToTrash())
      return false;
    marker(e).deleteFile();
    return true;
  }
  bool rename(Processor &proc, const Entry &e, const String &name) {
    if (!e.editable() || name == e.name)
      return false;
    auto dest = destination(name);
    if (dest == File{} || dest.exists() || !ensureFolders())
      return false;
    native::Preset p;
    if (materialize(e, p).failed())
      return false;
    p.name = name;
    if (native::write(dest, p).failed())
      return false;
    if (!e.file.deleteFile()) {
      dest.deleteFile();
      return false;
    }
    auto s = proc.selection();
    s.name = name;
    s.sourceKey = userKey(name);
    if (e.favorite)
      marker(e).moveFileTo(stars.getChildFile(s.sourceKey + ".star"));
    proc.select(s);
    return true;
  }

  std::vector<int> filter(Bank bank, int category, const String &query,
                          const String &group = {}) const {
    std::vector<int> list;
    for (int i = 0; i < int(entries.size()); i++) {
      auto &e = entries[i];
      if (e.id == 0)
        continue;
      if (bank == Favorites ? !e.favorite : e.bank() != bank)
        continue;
      if (group.isNotEmpty() && group != e.group)
        continue;
      if (category && e.category != categories[category])
        continue;
      if (query.isNotEmpty() && !e.name.containsIgnoreCase(query) &&
          !e.author.containsIgnoreCase(query) &&
          !e.tags.containsIgnoreCase(query) &&
          !e.group.containsIgnoreCase(query) &&
          !e.category.containsIgnoreCase(query))
        continue;
      list.push_back(i);
    }
    return list;
  }

private:
  File stars, users, banks, imported;
  static String userKey(const String &name) {
    return "user-" + String::toHexString(name.hashCode64());
  }
  File marker(const Entry &e) const {
    return stars.getChildFile(e.key + ".star");
  }
  void add(Entry &e) {
    e.favorite = marker(e).existsAsFile();
    entries.push_back(e);
  }
};
