#pragma once
#include "../PluginProcessor.h"

// File access is limited to explicit browser operations on the message thread.
class PresetLibrary {
public:
  enum Bank { Factory, Classics, User, Favorites };
  static inline const juce::StringArray categories{
      "All", "Bass", "Lead", "Brass", "Keys", "Pad", "Sequence", "FX", "Other"};
  struct Entry {
    int id;
    juce::String name, category;
    juce::File file;
    bool favorite;
    Bank bank() const {
      return id < 0 ? User : id < lab::factoryCount ? Factory : Classics;
    }
    bool matches(const Processor::Selection &s) const {
      return id == s.factory && (id >= 0 || name == s.name);
    }
  };
  std::vector<Entry> entries;
  explicit PresetLibrary(
      juce::File root = juce::File::getSpecialLocation(
                            juce::File::userApplicationDataDirectory)
                            .getChildFile("Matriarch Lab"))
      : directory(root.getChildFile("Presets")),
        stars(root.getChildFile("Favorites")) {}
  void refresh() {
    entries.clear();
    for (int i = 0; i < lab::bankSize; i++) {
      Entry e{i, lab::names[i], lab::category(i), {}, false};
      e.favorite = marker(e).existsAsFile();
      entries.push_back(e);
    }
    auto files =
        directory.findChildFiles(juce::File::findFiles, false, "*.mlab");
    files.sort();
    for (const auto &f : files) {
      juce::MemoryBlock bytes;
      if (f.getSize() >= 1024 * 1024 || !f.loadFileAsData(bytes))
        continue;
      auto xml = juce::AudioProcessor::getXmlFromBinary(bytes.getData(),
                                                        int(bytes.getSize()));
      if (!xml || !xml->hasTagName("MatriarchV1"))
        continue;
      auto cat = xml->getStringAttribute("category");
      Entry e{-1, f.getFileNameWithoutExtension(),
              categories.indexOf(cat) > 0 ? cat : "Other", f, false};
      e.favorite = marker(e).existsAsFile();
      entries.push_back(e);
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
  juce::File destination(const juce::String &name) const {
    if (name.isEmpty() || name.startsWithChar('.') ||
        name != juce::File::createLegalFileName(name) || name.length() > 60)
      return {};
    return directory.getChildFile(name + ".mlab");
  }
  bool save(Processor &proc, const juce::String &name, int category,
            bool replace) {
    auto file = destination(name);
    if (file == juce::File{} || category < 1 || category >= categories.size() ||
        (!replace && file.exists()) || directory.createDirectory().failed())
      return false;
    if (!proc.writePreset(file, categories[category]))
      return false;
    refresh();
    return true;
  }
  std::vector<int> filter(Bank bank, int category,
                          const juce::String &query) const {
    std::vector<int> list;
    for (int i = 0; i < int(entries.size()); i++) {
      auto &e = entries[i];
      if (bank == Favorites ? !e.favorite : e.bank() != bank)
        continue;
      if (category && e.category != categories[category])
        continue;
      if (query.isNotEmpty() && !e.name.containsIgnoreCase(query) &&
          (e.bank() != Classics ||
           !juce::String(lab::classics[e.id - lab::factoryCount].artist)
                .containsIgnoreCase(query)))
        continue;
      list.push_back(i);
    }
    return list;
  }

private:
  juce::File directory, stars;
  juce::File marker(const Entry &e) const {
    auto key = e.id >= 0
                   ? "bank-" + juce::String(e.id)
                   : "user-" + juce::String::toHexString(e.name.hashCode64());
    return stars.getChildFile(key + ".star");
  }
};
