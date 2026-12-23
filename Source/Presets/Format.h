#pragma once
#include "../Parameters/Params.h"
#include <algorithm>
#include <cmath>
#include <juce_core/juce_core.h>
#include <string_view>
#include <vector>

// Disk I/O and JSON conversion run only on the controller or export thread.
namespace native {
using juce::Array;
using juce::DynamicObject;
using juce::File;
using juce::JSON;
using juce::Result;
using juce::String;
using juce::StringArray;
using juce::var;

struct Preset {
  String name, category, author, description;
  StringArray tags;
  lab::Patch patch;
};
struct Bank {
  String name;
  std::vector<Preset> presets;
};
namespace detail {
constexpr int bankLimit = 512;
constexpr int presetBytes = 65536;
constexpr int bankBytes = bankLimit * presetBytes;

// JUCE's general-purpose parser accepts trailing input, duplicate keys and
// some non-JSON extensions. Check the envelope and put a bound on recursion
// and numeric tokens *before* passing external data to it.
inline bool preflight(std::string_view s, int &keys) {
  int depth = 0;
  char previous = 0;
  int fields[10]{}, separators[10]{};
  // Maximum valid bank: each sound has one value per control and
  // at most seven properties per cable plus metadata.
  constexpr int maxFields =
      5 + bankLimit * (11 + lab::count + 7 * lab::targets);
  auto digit = [](char c) { return c >= '0' && c <= '9'; };
  for (size_t i = 0; i < s.size();) {
    char c = s[i++];
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
      continue;
    if (depth == 0 && (previous || c != '{'))
      return false;
    if (c == '"') {
      for (;;) {
        if (i == s.size() || (unsigned char)s[i] < 32)
          return false;
        if (s[i] == '"') {
          ++i;
          break;
        }
        if (s[i++] == '\\') {
          if (i == s.size() || std::string_view("\"\\/bfnrtu").find(s[i]) ==
                                   std::string_view::npos)
            return false;
          if (s[i++] == 'u') {
            if (i + 4 > s.size() || s.substr(i, 4) == "0000")
              return false;
            for (int n = 0; n < 4; n++)
              if (std::string_view("0123456789abcdefABCDEF").find(s[i++]) ==
                  std::string_view::npos)
                return false;
          }
        }
      }
    } else if (c == '{' || c == '[') {
      if (++depth > 9)
        return false;
      fields[depth] = separators[depth] = 0;
    } else if (c == '}' || c == ']') {
      if (previous == ',' || --depth < 0)
        return false;
    } else if (c == ':') {
      if (++fields[depth] > lab::count + 32)
        return false;
      if (++keys > maxFields)
        return false;
    } else if (c == '-' || digit(c)) {
      if (c == '-' && (i == s.size() || !digit(s[i++])))
        return false;
      auto first = i - 1;
      while (i < s.size() && digit(s[i]))
        ++i;
      if (i - first > 16 || (s[first] == '0' && i - first > 1))
        return false;
      if (i < s.size() && s[i] == '.') {
        ++i;
        if (i == s.size() || !digit(s[i]))
          return false;
        while (i < s.size() && digit(s[i]))
          ++i;
      }
      if (i < s.size() && (s[i] == 'e' || s[i] == 'E')) {
        ++i;
        if (i < s.size() && (s[i] == '+' || s[i] == '-'))
          ++i;
        if (i == s.size() || !digit(s[i]))
          return false;
        auto exponent = i;
        while (i < s.size() && digit(s[i]))
          ++i;
        if (i - exponent > 3)
          return false;
      }
      if (i - first > 48)
        return false;
    } else if (c != ',' || ++separators[depth] >= bankLimit)
      return false;
    previous = c;
  }
  return depth == 0 && previous == '}';
}
inline int fieldCount(const var &v) {
  int n = 0;
  if (auto *o = v.getDynamicObject())
    for (auto &item : o->getProperties())
      n += 1 + fieldCount(item.value);
  if (auto *a = v.getArray())
    for (auto &item : *a)
      n += fieldCount(item);
  return n;
}
constexpr int formatVersion = 1, unitAlgorithm = 1;
#ifdef JucePlugin_VersionString
constexpr auto pluginVersion = JucePlugin_VersionString;
#else
constexpr auto pluginVersion = "0.2.4";
#endif

inline bool objectSize(const var &v, int n) {
  auto *o = v.getDynamicObject();
  return o && o->getProperties().size() == n;
}
inline bool text(const var &v, int max, bool required = true) {
  return v.isString() && v.toString().length() <= max &&
         (!required || v.toString().trim().isNotEmpty());
}
inline bool validName(const var &v) {
  if (!text(v, 60))
    return false;
  auto s = v.toString();
  if (s.trim() != s || s.startsWithChar('.') || s.containsAnyOf("/\\:"))
    return false;
  for (auto ch : s)
    if (ch < 32 || ch == 127)
      return false;
  return true;
}
inline bool number(const var &v) {
  return v.isInt() || v.isInt64() || v.isDouble();
}
inline bool constant(const var &v, int n) {
  return number(v) && double(v) == n;
}
inline bool stringIs(const var &v, const String &s) {
  return v.isString() && v.toString() == s;
}
inline bool validHeader(const var &obj, const char *kind, int size) {
  return objectSize(obj, size) && stringIs(obj["format"], kind) &&
         constant(obj["formatVersion"], formatVersion) &&
         text(obj["pluginVersion"], 32) && validName(obj["name"]);
}
inline var header(const String &name, const char *kind) {
  var o(new DynamicObject());
  auto *p = o.getDynamicObject();
  p->setProperty("format", kind);
  p->setProperty("formatVersion", formatVersion);
  p->setProperty("pluginVersion", pluginVersion);
  p->setProperty("name", name);
  return o;
}
template <size_t N>
inline int findPort(const char *const (&names)[N], const var &v) {
  if (v.isString())
    for (int i = 0; i < int(N); ++i)
      if (v.toString() == names[i])
        return i;
  return -1;
}
inline const char *sourcePanel(int n) {
  return n == 3 || n == 4 || n == 17 || n == 18 || n >= 28 ? "rear" : "front";
}
inline const char *destinationPanel(int n) {
  return n >= 46 ? "rear" : "front";
}
inline const char *signal(int n) {
  if (n == 1 || n == 24 || n == 25 || n == 28 || n == 29)
    return "gate";
  if ((n >= 7 && n <= 12) || (n >= 15 && n <= 18) || n == 33 || n == 34)
    return "audio";
  if ((n >= 19 && n <= 21) || n == 26 || n == 27)
    return "CV/audio";
  return "CV";
}
inline String cableID(int destination) {
  return String("to-") + lab::inputs[destination];
}
// A single input has at most one driver. No positions are serialized.
inline Result encode(const Preset &s, var &out) {
  auto o = header(s.name, "matriarch");
  auto *p = o.getDynamicObject();
  p->setProperty("category", s.category);
  p->setProperty("author", s.author);
  p->setProperty("description", s.description);
  p->setProperty("tags", var(s.tags));
  p->setProperty("unitAlgorithm", unitAlgorithm);
  var params(new DynamicObject());
  for (int i = 0; i < lab::count; i++) {
    auto spec = lab::specs[i];
    auto v = s.patch.value[i];
    // JUCE can initialise a stepped parameter from its unsnapped float
    // default (e.g. step4 = 3.000001907). Only correct float roundoff on
    // output. Values read from a preset must still be exact integers.
    if (spec.step && std::abs(v - std::round(v)) <= 1e-5)
      v = std::round(v);
    if (!std::isfinite(v) || float(v) < float(spec.low) ||
        float(v) > float(spec.high) || (spec.step && std::round(v) != v))
      return Result::fail(String("Invalid value for ") + spec.id);
    // Normalize roundoff at the float APVTS range endpoints for external
    // readers.
    v = std::clamp(v, spec.low, spec.high);
    params.getDynamicObject()->setProperty(spec.id,
                                           spec.step ? var(int(v)) : var(v));
  }
  p->setProperty("parameters", params);
  Array<var> cables;
  for (int d = 0; d < lab::targets; d++) {
    auto wire = s.patch.wires[d];
    if (!wire)
      continue;
    if (wire < 1 || wire > lab::sources)
      return Result::fail(String("Invalid cable for ") + lab::inputs[d]);
    int src = wire - 1;
    var edge(new DynamicObject());
    auto *c = edge.getDynamicObject();
    c->setProperty("id", cableID(d));
    c->setProperty("source", lab::outputs[src]);
    c->setProperty("destination", lab::inputs[d]);
    c->setProperty("sourcePanel", sourcePanel(src));
    c->setProperty("destinationPanel", destinationPanel(d));
    c->setProperty("signal", signal(src));
    c->setProperty("color", s.patch.colors[d]);
    cables.add(edge);
  }
  p->setProperty("cables", cables);
  out = std::move(o);
  return Result::ok();
}
inline Result decode(const var &obj, Preset &out) {
  if (!validName(obj["name"]))
    return Result::fail("Invalid preset name");
  if (!validHeader(obj, "matriarch", 11))
    return Result::fail("Invalid preset format or version");
  if (!constant(obj["unitAlgorithm"], unitAlgorithm))
    return Result::fail("Unsupported unit algorithm");
  if (!text(obj["category"], 64) || !text(obj["author"], 128, false) ||
      !text(obj["description"], 2048, false))
    return Result::fail("Invalid preset metadata");
  Preset s{obj["name"].toString(),
           obj["category"].toString(),
           obj["author"].toString(),
           obj["description"].toString(),
           {},
           {}};
  auto *tags = obj["tags"].getArray();
  if (!tags || tags->size() > 32)
    return Result::fail("Invalid tag list");
  for (auto &t : *tags) {
    if (!text(t, 64))
      return Result::fail("Invalid tag");
    s.tags.add(t.toString());
  }
  const auto &params = obj["parameters"];
  if (!objectSize(params, lab::count))
    return Result::fail("Missing or unknown parameters");
  for (int i = 0; i < lab::count; i++) {
    auto spec = lab::specs[i];
    const auto &v = params[spec.id];
    if (!number(v) || !std::isfinite(double(v)) || double(v) < spec.low ||
        double(v) > spec.high ||
        (spec.step && std::round(double(v)) != double(v)))
      return Result::fail(String("Invalid value for ") + spec.id);
    s.patch.value[i] = double(v);
  }
  auto *edges = obj["cables"].getArray();
  if (!edges || edges->size() > lab::targets)
    return Result::fail("Invalid cable list");
  for (const auto &edge : *edges) {
    if (!objectSize(edge, 7))
      return Result::fail("Incomplete or unknown cable");
    int src = findPort(lab::outputs, edge["source"]),
        d = findPort(lab::inputs, edge["destination"]);
    if (src < 0 || d < 0 || s.patch.wires[d])
      return Result::fail("Unknown port or input already in use");
    const auto &color = edge["color"];
    if (!stringIs(edge["id"], cableID(d)) ||
        !stringIs(edge["sourcePanel"], sourcePanel(src)) ||
        !stringIs(edge["destinationPanel"], destinationPanel(d)) ||
        !stringIs(edge["signal"], signal(src)) || !number(color) ||
        !(double(color) >= 0 && double(color) <= 8 &&
          std::round(double(color)) == double(color)))
      return Result::fail(String("Invalid cable data for ") + lab::inputs[d]);
    s.patch.wires[d] = src + 1;
    s.patch.colors[d] = int(color);
  }
  out = std::move(s);
  return Result::ok();
}
inline Result encode(const Bank &b, var &out) {
  if (b.presets.empty() || b.presets.size() > bankLimit)
    return Result::fail("A bank must contain 1 to 512 presets");
  Array<var> presets;
  for (auto &s : b.presets) {
    var item;
    if (auto r = encode(s, item); r.failed())
      return Result::fail(s.name + " - " + r.getErrorMessage());
    presets.add(std::move(item));
  }
  out = header(b.name, "matriarchbank");
  out.getDynamicObject()->setProperty("presets", presets);
  return Result::ok();
}
inline Result decode(const var &obj, Bank &out) {
  if (!validHeader(obj, "matriarchbank", 5))
    return Result::fail("Invalid bank format or name");
  auto *presets = obj["presets"].getArray();
  if (!presets || presets->isEmpty() || presets->size() > bankLimit)
    return Result::fail("A bank must contain 1 to 512 presets");
  Bank b{obj["name"].toString(), {}};
  StringArray names;
  for (const auto &item : *presets) {
    auto &s = b.presets.emplace_back();
    auto r = decode(item, s);
    if (r.failed())
      return Result::fail("Preset " + String(int(b.presets.size())) + " - " +
                          r.getErrorMessage());
    if (names.contains(s.name, true))
      return Result::fail("Duplicate preset name in bank");
    names.add(s.name);
  }
  out = std::move(b);
  return Result::ok();
}
template <class T> Result load(const File &f, T &out, int limit) {
  juce::FileInputStream file(f);
  auto n = file.getTotalLength();
  if (file.failedToOpen() || n <= 0 || n > limit)
    return Result::fail("File missing, too large or unreadable");
  juce::MemoryBlock block;
  if (file.readIntoMemoryBlock(block, n) != size_t(n) || !file.isExhausted())
    return Result::fail("Could not read the entire file");
  auto *s = static_cast<const char *>(block.getData());
  int keys = 0;
  if (!juce::CharPointer_UTF8::isValidString(s, int(n)) ||
      !preflight({s, size_t(n)}, keys))
    return Result::fail("Expected valid UTF-8 JSON");
  var obj;
  if (JSON::parse(String::fromUTF8(s, int(n)), obj).failed() ||
      keys != fieldCount(obj))
    return Result::fail("Invalid JSON or duplicate keys");
  return decode(obj, out);
}
template <class T> Result save(const File &f, const T &in, int limit) {
  var obj;
  if (auto r = encode(in, obj); r.failed())
    return r;
  T check;
  auto data = JSON::toString(obj, false, 15).removeCharacters("\r") + "\n";
  auto n = data.getNumBytesAsUTF8();
  if (n > size_t(limit))
    return Result::fail("File too large");
  juce::TemporaryFile temp(f, juce::TemporaryFile::useHiddenFile);
  {
    juce::FileOutputStream file(temp.getFile());
    if (file.failedToOpen() || !file.write(data.toRawUTF8(), n))
      return Result::fail("Could not write the file");
    file.flush();
    if (file.getStatus().failed() || file.getPosition() != juce::int64(n))
      return Result::fail("Could not write the entire file");
  }
  // Check the actual UTF-8 and JSON before replacing any previous sound.
  if (auto r = load(temp.getFile(), check, limit); r.failed())
    return r;
  if (!temp.overwriteTargetFileWithTemporary())
    return Result::fail("Could not replace the file");
  return Result::ok();
}
} // namespace detail
inline Result read(const File &f, Preset &s) {
  return detail::load(f, s, detail::presetBytes);
}
inline Result read(const File &f, Bank &b) {
  return detail::load(f, b, detail::bankBytes);
}
inline Result write(const File &f, const Preset &s) {
  return detail::save(f, s, detail::presetBytes);
}
inline Result write(const File &f, const Bank &b) {
  return detail::save(f, b, detail::bankBytes);
}
} // namespace native
