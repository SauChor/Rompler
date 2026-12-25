#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class RomplerAudioProcessorEditor : public juce::AudioProcessorEditor {
public:
  explicit RomplerAudioProcessorEditor(RomplerAudioProcessor&);
  ~RomplerAudioProcessorEditor() override = default;

  void paint(juce::Graphics&) override;
  void resized() override;

private:
  class MainComponent;
  std::unique_ptr<MainComponent> main_;
  RomplerAudioProcessor& processor_;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RomplerAudioProcessorEditor)
};
