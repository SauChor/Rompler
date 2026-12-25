#include "AirwinHost.h"
#include <algorithm>

AirwinHost::AirwinHost() {
  AirwinConsolidatedBase::defaultSampleRate = 48000.0f;
}

AirwinHost::~AirwinHost() = default;

const std::vector<AirwinRegistry::awReg>& AirwinHost::effects() {
  return AirwinRegistry::registry;
}

int AirwinHost::findEffect(const juce::String& name) {
  auto& reg = effects();
  for (int i = 0; i < (int)reg.size(); ++i)
    if (juce::String(reg[i].name) == name) return i;
  return -1;
}

int AirwinHost::neighborIndex(int cur, int dir) {
  auto& reg = effects();
  int n = (int)reg.size();
  if (n == 0) return 0;
  int next = cur + dir;
  if (next < 0) next = n - 1;
  if (next >= n) next = 0;
  return next;
}

void AirwinHost::prepare(double sampleRate, int maxBlock) {
  sampleRate_ = sampleRate > 0 ? sampleRate : 48000.0;
  for (auto& s : slots_) {
    s.dry.setSize(2, std::max(1, maxBlock));
    if (s.proc) s.proc->setSampleRate((float)sampleRate_);
  }
}

void AirwinHost::setEffect(int slot, int registryIndex) {
  if (slot < 0 || slot > 1) return;
  auto& reg = effects();
  if (registryIndex < 0 || registryIndex >= (int)reg.size()) return;

  Slot& s = slots_[slot];
  std::lock_guard<juce::SpinLock> lock(s.lock);

  auto p = reg[registryIndex].generator();
  if (!p) return;
  p->setSampleRate((float)sampleRate_);
  s.nParams = reg[registryIndex].nParams;
  s.fxIndex = registryIndex;

  for (int i = 0; i < 10; ++i) {
    if (i < s.nParams) {
      char name[64] = {};
      p->getParameterName(i, name);
      s.paramNames[i] = juce::String(name);
      p->setParameter(i, 0.5f);
    } else {
      s.paramNames[i] = "-";
    }
  }
  s.proc = std::move(p);
}

void AirwinHost::process(int slot, float* left, float* right, int numSamples,
                         const std::array<float, 10>& params, bool bypass,
                         float inGain, float mix, float outGain) {
  if (slot < 0 || slot > 1) return;
  Slot& s = slots_[slot];

  juce::SpinLock::ScopedTryLockType lock(s.lock);
  if (!lock.isLocked() || bypass || !s.proc) return;

  for (int i = 0; i < numSamples; ++i) {
    s.dry.setSample(0, i, left[i]);
    s.dry.setSample(1, i, right[i]);
    left[i] *= inGain;
    right[i] *= inGain;
  }

  for (int i = 0; i < s.nParams && i < 10; ++i)
    s.proc->setParameter(i, params[i]);

  float* io[2] = { left, right };
  s.proc->processReplacing(io, io, numSamples);

  for (int i = 0; i < numSamples; ++i) {
    float dl = s.dry.getSample(0, i);
    float dr = s.dry.getSample(1, i);
    left[i] = (dl * (1.0f - mix) + left[i] * mix) * outGain;
    right[i] = (dr * (1.0f - mix) + right[i] * mix) * outGain;
  }
}

juce::String AirwinHost::getParamName(int slot, int i) const {
  if (slot < 0 || slot > 1 || i < 0 || i >= 10) return {};
  Slot& s = slots_[slot];
  std::lock_guard<juce::SpinLock> lock(s.lock);
  return s.paramNames[i];
}

int AirwinHost::getNumParams(int slot) const {
  if (slot < 0 || slot > 1) return 0;
  Slot& s = slots_[slot];
  std::lock_guard<juce::SpinLock> lock(s.lock);
  return s.nParams;
}

int AirwinHost::getEffectIndex(int slot) const {
  if (slot < 0 || slot > 1) return -1;
  Slot& s = slots_[slot];
  std::lock_guard<juce::SpinLock> lock(s.lock);
  return s.fxIndex;
}
