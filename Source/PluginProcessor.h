#pragma once
#include "DSP/AnalogEngine/Engine.h"
#include "Presets/Bank.h"
#include <juce_audio_utils/juce_audio_utils.h>

class Processor final : public juce::AudioProcessor {
  lab::Engine engine;
  static constexpr int extension = lab::count + lab::targets;
  std::array<std::atomic<float> *, extension + lab::oldTargets> raw{};
  template <class T> void render(juce::AudioBuffer<T> &, juce::MidiBuffer &);
  void midi(const juce::MidiMessage &);

public:
  juce::AudioProcessorValueTreeState state;
  // UI thread owns the virtual keys. Audio reads the snapshot without locking.
  std::array<std::atomic<int>, 128> keyboard{};
  std::array<int, 128> previous{};
  // UI snapshots. No component or string access from the render thread.
  std::atomic<unsigned> revision{0};
  std::atomic<uint64_t> litKeys{0};
  std::atomic<float> lfoSignal{0};
  std::atomic<int> sequenceStep{-1};
  struct Wheel {
    static constexpr int idle = -1;
    std::atomic<int> request{idle};
    std::atomic<float> position{0};
  } pitchControl, modControl;
  struct Selection {
    int factory = 0;
    juce::String name = "Init";
    lab::Patch saved;
    bool changed(const lab::Patch &) const;
  };
  Selection selection() const;
  void select(const Selection &);
  void apply(const lab::Patch &);
  bool writePreset(const juce::File &, const juce::String &category = "Other");
  bool readPreset(const juce::File &);
  Processor();
  static juce::String id(int i) {
    if (i >= extension)
      return "auxPatch_" + juce::String(lab::inputs[i - extension]);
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
  const juce::String getProgramName(int) override { return selection().name; }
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
    litKeys = 0;
    sequenceStep = -1;

    setLatencySamples(0);
  }
  void releaseResources() override {
    engine.keys = {};
    litKeys = 0;
    sequenceStep = -1;
  }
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

private:
  mutable juce::CriticalSection selectionGuard;
  Selection current;
};
