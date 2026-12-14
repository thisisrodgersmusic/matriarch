#pragma once
#include "DSP/AnalogEngine/Engine.h"
#include "Presets/Bank.h"
#include <juce_audio_utils/juce_audio_utils.h>

class Processor final : public juce::AudioProcessor {
  lab::Engine engine;
  std::array<std::atomic<float> *, lab::count + lab::targets> raw{};
  template <class T> void render(juce::AudioBuffer<T> &, juce::MidiBuffer &);
  void midi(const juce::MidiMessage &);

public:
  juce::AudioProcessorValueTreeState state;
  // UI thread owns the virtual keys. Audio reads the snapshot without locking.
  std::array<std::atomic<int>, 128> keyboard{};
  std::array<int, 128> previous{};
  Processor();
  static juce::String id(int i) {
    return i < lab::count
               ? juce::String(lab::specs[i].id)
               : "patch_" + juce::String(lab::inputs[i - lab::count]);
  }
  void set(int i, float x);
  void load(int);
  lab::Patch patch() const;
  const juce::String getName() const override { return "Matriarch Lab"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 30; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return "Session"; }
  void changeProgramName(int, const juce::String &) override {}
  bool supportsDoublePrecisionProcessing() const override { return true; }
  bool isBusesLayoutSupported(const BusesLayout &l) const override {
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() &&
           l.getMainInputChannelSet().isDisabled();
  }
  void prepareToPlay(double sr, int) override {
    engine = lab::Engine{};
    engine.fs = sr;
    previous.fill(0);
    setLatencySamples(0);
  }
  void releaseResources() override { engine.keys = {}; }
  void processBlock(juce::AudioBuffer<float> &b, juce::MidiBuffer &m) override {
    render(b, m);
  }
  void processBlock(juce::AudioBuffer<double> &b,
                    juce::MidiBuffer &m) override {
    render(b, m);
  }
  bool hasEditor() const override { return true; }
  juce::AudioProcessorEditor *createEditor() override;
  void getStateInformation(juce::MemoryBlock &) override;
  void setStateInformation(const void *, int) override;
};
