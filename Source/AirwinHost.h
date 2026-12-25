#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "AirwinRegistry.h"
#include <array>
#include <memory>
#include <mutex>
#include <vector>

class AirwinHost {
public:
  AirwinHost();
  ~AirwinHost();

  void prepare(double sampleRate, int maxBlock);
  void setEffect(int slot, int registryIndex);
  void process(int slot, float* left, float* right, int numSamples,
               const std::array<float, 10>& params, bool bypass,
               float inGain, float mix, float outGain);

  static const std::vector<AirwinRegistry::awReg>& effects();
  static int findEffect(const juce::String& name);
  static int neighborIndex(int cur, int dir);

  juce::String getParamName(int slot, int i) const;
  int getNumParams(int slot) const;
  int getEffectIndex(int slot) const;

private:
  struct Slot {
    mutable juce::SpinLock lock;
    std::unique_ptr<AirwinConsolidatedBase> proc;
    int fxIndex = -1;
    int nParams = 0;
    std::array<juce::String, 10> paramNames;
    juce::AudioBuffer<float> dry;
  };

  std::array<Slot, 2> slots_;
  double sampleRate_ = 48000.0;
};
