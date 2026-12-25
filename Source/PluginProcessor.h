#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "dsp/Engine.h"
#include "Presets.h"
#include "AirwinHost.h"
#include <atomic>
#include <memory>
#include <thread>

class RomplerAudioProcessor : public juce::AudioProcessor {
public:
  RomplerAudioProcessor();
  ~RomplerAudioProcessor() override;

  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  void releaseResources() override;
  bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }

  const juce::String getName() const override { return "Rompler"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 2.0; }

  int getNumPrograms() override { return rompler::kNumPrograms; }
  int getCurrentProgram() override { return currentProgram_.load(); }
  void setCurrentProgram(int index) override;
  const juce::String getProgramName(int index) override;
  void changeProgramName(int, const juce::String&) override {}

  void getStateInformation(juce::MemoryBlock&) override;
  void setStateInformation(const void*, int) override;

  juce::AudioProcessorValueTreeState apvts;
  juce::MidiKeyboardState keyboardState;
  AirwinHost airHost;
  std::atomic<float> meterLevel{ 0.0f };

  bool isBankReady() const { return bankReady_.load(); }
  std::shared_ptr<rompler::SampleData> getInitSample() const {
    auto b = std::atomic_load(&initBank_);
    if (b && !b->zones.empty()) return b->zones[0].sample;
    return nullptr;
  }

  void loadUserSample(const juce::File& file);
  void setAirEffect(int slot, int registryIndex);
  int getAirEffect(int slot) const;
  void setSamplerParam(rompler::ParamId id, float normalized);
  float getSamplerParam(rompler::ParamId id) const;

private:
  static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
  void startBankBuilder();
  std::shared_ptr<rompler::Bank> getActiveBank() const;
  rompler::EngineParams readEngineParams() const;
  void applyProgram(int index);
  void setParamActual(rompler::ParamId id, float actual);

  std::array<std::atomic<float>*, rompler::kNumParams> paramPtrs_{};
  rompler::Engine engine_;

  std::shared_ptr<rompler::BankSet> bankSet_;
  std::shared_ptr<rompler::Bank> initBank_;
  std::atomic<bool> bankReady_{ false };
  std::thread builder_;
  std::atomic<int> currentProgram_{ 0 };
  juce::String userSamplePath_;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RomplerAudioProcessor)
};
