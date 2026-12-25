#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "factory/Factory.h"
#include <juce_audio_formats/juce_audio_formats.h>

using namespace rompler;

RomplerAudioProcessor::RomplerAudioProcessor()
  : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
    apvts(*this, nullptr, "ROM", createParameterLayout()) {
  for (int i = 0; i < kNumParams; ++i)
    paramPtrs_[i] = apvts.getRawParameterValue(kSpecs[i].idString);

  int fx1 = AirwinHost::findEffect("ToTape9");
  int fx2 = AirwinHost::findEffect("Galactic3");
  if (fx1 < 0) fx1 = 0;
  if (fx2 < 0) fx2 = 0;
  setAirEffect(0, fx1);
  setAirEffect(1, fx2);

  startBankBuilder();
}

RomplerAudioProcessor::~RomplerAudioProcessor() {
  if (builder_.joinable()) builder_.join();
}

juce::AudioProcessorValueTreeState::ParameterLayout
RomplerAudioProcessor::createParameterLayout() {
  juce::AudioProcessorValueTreeState::ParameterLayout layout;
  for (const auto& s : kSpecs) {
    juce::ParameterID id(s.idString, 1);
    if (s.numChoices > 0) {
      juce::StringArray choices;
      for (int i = 0; i < s.numChoices; ++i) choices.add(s.choices[i]);
      layout.add(std::make_unique<juce::AudioParameterChoice>(id, s.name, choices, (int)s.def));
    } else if (s.isBoolean) {
      layout.add(std::make_unique<juce::AudioParameterBool>(id, s.name, s.def > 0.5f));
    } else if (s.isInteger) {
      layout.add(std::make_unique<juce::AudioParameterInt>(id, s.name, (int)s.min, (int)s.max, (int)s.def));
    } else {
      layout.add(std::make_unique<juce::AudioParameterFloat>(
        id, s.name, juce::NormalisableRange<float>(s.min, s.max, s.step), s.def));
    }
  }
  return layout;
}

void RomplerAudioProcessor::startBankBuilder() {
  builder_ = std::thread([this] {
    auto set = Factory::buildBankSet();
    std::atomic_store(&bankSet_, set);
    bankReady_.store(true);
  });
}

void RomplerAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
  engine_.prepare(sampleRate, samplesPerBlock);
  airHost.prepare(sampleRate, samplesPerBlock);
  keyboardState.reset();
}

void RomplerAudioProcessor::releaseResources() {
  engine_.reset();
}

bool RomplerAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
  return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

std::shared_ptr<Bank> RomplerAudioProcessor::getActiveBank() const {
  int prog = currentProgram_.load();
  if (prog < 0 || prog >= kNumPrograms) return nullptr;
  int bankId = kPrograms[prog].bank;
  if (bankId == kBankInit) return std::atomic_load(&initBank_);
  auto set = std::atomic_load(&bankSet_);
  if (set && bankId >= 0 && bankId < kNumBanks) return set->banks[bankId];
  return nullptr;
}

EngineParams RomplerAudioProcessor::readEngineParams() const {
  EngineParams p;
  p.ampAttack = paramPtrs_[P_AMP_ATTACK]->load();
  p.ampDecay = paramPtrs_[P_AMP_DECAY]->load();
  p.ampSustain = paramPtrs_[P_AMP_SUSTAIN]->load();
  p.ampRelease = paramPtrs_[P_AMP_RELEASE]->load();
  p.filterType = (int)paramPtrs_[P_FILTER_TYPE]->load();
  p.cutoff = paramPtrs_[P_FILTER_CUTOFF]->load();
  p.resonance = paramPtrs_[P_FILTER_RES]->load();
  p.drive = paramPtrs_[P_FILTER_DRIVE]->load();
  p.filterEnv = paramPtrs_[P_FILTER_ENV]->load();
  p.filterKeyTrack = paramPtrs_[P_FILTER_KEYTRACK]->load();
  p.filterVel = paramPtrs_[P_FILTER_VEL]->load();
  p.filterAttack = paramPtrs_[P_FILTER_ATTACK]->load();
  p.filterDecay = paramPtrs_[P_FILTER_DECAY]->load();
  p.filterSustain = paramPtrs_[P_FILTER_SUSTAIN]->load();
  p.filterRelease = paramPtrs_[P_FILTER_RELEASE]->load();
  p.lfoRate = paramPtrs_[P_LFO_RATE]->load();
  p.lfoWave = (int)paramPtrs_[P_LFO_WAVE]->load();
  p.lfoPitch = paramPtrs_[P_LFO_PITCH]->load();
  p.lfoFilter = paramPtrs_[P_LFO_FILTER]->load();
  p.lfoAmp = paramPtrs_[P_LFO_AMP]->load();
  p.lfoPan = paramPtrs_[P_LFO_PAN]->load();
  p.voiceMode = (int)paramPtrs_[P_VOICE_MODE]->load();
  p.glide = paramPtrs_[P_GLIDE]->load();
  p.masterGain = paramPtrs_[P_MASTER_GAIN]->load();
  return p;
}

void RomplerAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
  juce::ScopedNoDenormals noDenormals;
  buffer.clear();

  keyboardState.processNextMidiBuffer(midiMessages, 0, buffer.getNumSamples(), true);

  EngineParams p = readEngineParams();
  auto bank = getActiveBank();

  for (const auto meta : midiMessages) {
    auto m = meta.getMessage();
    if (m.isNoteOn()) {
      engine_.noteOn(m.getNoteNumber(), m.getFloatVelocity(), m.getChannel(), bank.get(), p);
    } else if (m.isNoteOff()) {
      engine_.noteOff(m.getNoteNumber(), m.getChannel());
    } else if (m.isPitchWheel()) {
      float norm = (float)(m.getPitchWheelValue() - 8192) / 8192.0f;
      engine_.setPitchBend(norm * 2.0f);
    } else if (m.isController() && m.getControllerNumber() == 1) {
      engine_.setModWheel((float)m.getControllerValue() / 127.0f);
    } else if (m.isController() && m.getControllerNumber() == 64) {
      engine_.setSustain(m.getControllerValue() >= 64);
    }
  }

  float* L = buffer.getWritePointer(0);
  float* R = buffer.getWritePointer(1);
  int n = buffer.getNumSamples();

  engine_.process(L, R, n, bank.get(), p);

  for (int slot = 0; slot < 2; ++slot) {
    int base = slot == 0 ? P_AIR1_FX : P_AIR2_FX;
    bool bypass = paramPtrs_[base + 1]->load() > 0.5f;
    float inG = paramPtrs_[base + 2]->load();
    float mix = paramPtrs_[base + 3]->load();
    float outG = paramPtrs_[base + 4]->load();
    std::array<float, 10> ap{};
    for (int i = 0; i < 10; ++i) ap[i] = paramPtrs_[base + 5 + i]->load();
    airHost.process(slot, L, R, n, ap, bypass, inG, mix, outG);
  }

  float peak = 0.0f;
  for (int i = 0; i < n; ++i) {
    peak = std::max(peak, std::abs(L[i]));
    peak = std::max(peak, std::abs(R[i]));
  }
  meterLevel.store(peak);
}

void RomplerAudioProcessor::setParamActual(ParamId id, float actual) {
  auto* p = apvts.getParameter(kSpecs[(int)id].idString);
  if (!p) return;
  auto range = apvts.getParameterRange(kSpecs[(int)id].idString);
  p->setValueNotifyingHost(range.convertTo0To1(actual));
}

void RomplerAudioProcessor::applyProgram(int index) {
  if (index < 0 || index >= kNumPrograms) return;
  for (int i = 0; i < kNumParams; ++i) {
    if (isAirParam((ParamId)i)) continue;
    setParamActual((ParamId)i, kSpecs[i].def);
  }
  for (auto& ov : kPrograms[index].overrides)
    setParamActual(ov.first, ov.second);
}

void RomplerAudioProcessor::setCurrentProgram(int index) {
  if (index < 0 || index >= kNumPrograms) return;
  currentProgram_.store(index);
  applyProgram(index);
  keyboardState.allNotesOff(false);
}

const juce::String RomplerAudioProcessor::getProgramName(int index) {
  if (index >= 0 && index < kNumPrograms) return kPrograms[index].name;
  return {};
}

void RomplerAudioProcessor::setAirEffect(int slot, int registryIndex) {
  airHost.setEffect(slot, registryIndex);
  setParamActual(slot == 0 ? P_AIR1_FX : P_AIR2_FX, (float)registryIndex);
}

int RomplerAudioProcessor::getAirEffect(int slot) const {
  return (int)paramPtrs_[slot == 0 ? P_AIR1_FX : P_AIR2_FX]->load();
}

void RomplerAudioProcessor::setSamplerParam(ParamId id, float normalized) {
  auto* p = apvts.getParameter(kSpecs[(int)id].idString);
  if (p) p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, normalized));
}

float RomplerAudioProcessor::getSamplerParam(ParamId id) const {
  return paramPtrs_[(int)id]->load();
}

void RomplerAudioProcessor::loadUserSample(const juce::File& file) {
  juce::AudioFormatManager fm;
  fm.registerBasicFormats();
  std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(file));
  if (!reader) return;

  int n = (int)reader->lengthInSamples;
  if (n <= 1) return;

  auto smp = std::make_shared<SampleData>();
  smp->sampleRate = reader->sampleRate;
  smp->ch[0].assign((size_t)n, 0.0f);
  smp->ch[1].assign((size_t)n, 0.0f);

  juce::AudioBuffer<float> buf((int)reader->numChannels, n);
  reader->read(&buf, 0, n, 0, true, true);
  for (int i = 0; i < n; ++i) {
    smp->ch[0][i] = buf.getSample(0, i);
    smp->ch[1][i] = reader->numChannels > 1 ? buf.getSample(1, i) : smp->ch[0][i];
  }

  auto bank = std::make_shared<Bank>();
  Zone z;
  z.sample = smp;
  z.rootKey = (int)paramPtrs_[P_SMP_ROOT]->load();
  z.lowKey = 0; z.highKey = 127;
  z.velLow = 0; z.velHigh = 127;
  z.keyTrack = paramPtrs_[P_SMP_KEYTRACK]->load() > 0.5f;
  z.reverse = paramPtrs_[P_SMP_REVERSE]->load() > 0.5f;
  z.oneShot = paramPtrs_[P_SMP_ONESHOT]->load() > 0.5f;
  z.gain = paramPtrs_[P_SMP_GAIN]->load();
  z.loopMode = (int)paramPtrs_[P_SMP_LOOP_MODE]->load();
  z.loopCrossfade = paramPtrs_[P_SMP_XFADE]->load();

  z.start = (int)(paramPtrs_[P_SMP_START]->load() * n);
  z.end = (int)(paramPtrs_[P_SMP_END]->load() * n);
  z.loopStart = (int)(paramPtrs_[P_SMP_LOOP_START]->load() * n);
  z.loopEnd = (int)(paramPtrs_[P_SMP_LOOP_END]->load() * n);
  z.start = juce::jlimit(0, n - 2, z.start);
  z.end = juce::jlimit(z.start + 1, n, z.end);
  z.loopStart = juce::jlimit(z.start, z.end - 1, z.loopStart);
  z.loopEnd = juce::jlimit(z.loopStart + 1, z.end, z.loopEnd);

  bank->zones.push_back(z);
  bank->finalize();
  std::atomic_store(&initBank_, bank);
  userSamplePath_ = file.getFullPathName();
}

void RomplerAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
  auto state = apvts.copyState();
  std::unique_ptr<juce::XmlElement> xml(state.createXml());
  auto root = std::make_unique<juce::XmlElement>("RomplerState");
  if (xml) root->addChildElement(xml.release());
  auto* prog = root->createNewChildElement("PROGRAM");
  prog->setAttribute("index", currentProgram_.load());
  auto* path = root->createNewChildElement("SAMPLE");
  path->setAttribute("path", userSamplePath_);
  copyXmlToBinary(*root, destData);
}

void RomplerAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
  std::unique_ptr<juce::XmlElement> root(getXmlFromBinary(data, sizeInBytes));
  if (!root || !root->hasTagName("RomplerState")) return;

  if (auto* xml = root->getChildByName("APVTS")) {
    apvts.replaceState(juce::ValueTree::fromXml(*xml));
  }
  int prog = 0;
  if (auto* p = root->getChildByName("PROGRAM")) prog = p->getIntAttribute("index", 0);
  currentProgram_.store(juce::jlimit(0, kNumPrograms - 1, prog));

  if (auto* s = root->getChildByName("SAMPLE")) {
    juce::String path = s->getStringAttribute("path");
    if (path.isNotEmpty() && juce::File(path).existsAsFile()) {
      userSamplePath_ = path;
      loadUserSample(juce::File(path));
    }
  }
}

juce::AudioProcessorEditor* RomplerAudioProcessor::createEditor() {
  return new RomplerAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
  return new RomplerAudioProcessor();
}
