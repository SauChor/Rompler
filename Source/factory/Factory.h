#pragma once
#include "../dsp/Bank.h"
#include "../dsp/Dsp.h"
#include <cmath>
#include <cstdint>
#include <memory>

namespace rompler {
namespace Factory {

inline float midiHz(int note) {
  return 440.0f * std::pow(2.0f, (float)(note - 69) / 12.0f);
}
inline float frand(uint32_t& s) {
  s = s * 1664525u + 1013904223u;
  return ((s >> 8) * (1.0f / 16777216.0f)) * 2.0f - 1.0f;
}
inline float polyBlep(float t, float dt) {
  if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
  if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
  return 0.0f;
}
inline std::shared_ptr<SampleData> allocSample(int n, double sr = 48000.0) {
  auto s = std::make_shared<SampleData>();
  s->sampleRate = sr;
  s->ch[0].assign((size_t)n, 0.0f);
  s->ch[1].assign((size_t)n, 0.0f);
  return s;
}

inline std::shared_ptr<SampleData> renderRhodes(float freq, float vel, float dur, uint32_t seed) {
  int n = (int)(dur * 48000.0f);
  auto s = allocSample(n);
  const float ratios[8] = {1.0f, 2.76f, 5.40f, 8.93f, 1.0f, 2.0f, 3.0f, 4.1f};
  const float amps[8]   = {1.0f, 0.5f, 0.25f, 0.12f, 0.7f, 0.3f, 0.15f, 0.08f};
  const float decs[8]   = {1.2f, 0.8f, 0.5f, 0.3f, 1.5f, 1.0f, 0.7f, 0.4f};
  double ph[8] = {};
  uint32_t rng = seed;
  for (int i = 0; i < n; ++i) {
    float t = (float)i / 48000.0f;
    float x = 0.0f;
    for (int k = 0; k < 8; ++k) {
      ph[k] += freq * ratios[k] / 48000.0;
      x += amps[k] * std::sin(2.0f * kPi * (float)ph[k]) * std::exp(-t / decs[k]);
    }
    float drive = 1.0f + 4.0f * vel;
    x = std::tanh(x * drive) / drive;
    if (i < 480) x += frand(rng) * 0.2f * (1.0f - (float)i / 480.0f);
    s->ch[0][i] = s->ch[1][i] = x;
  }
  return s;
}

inline std::shared_ptr<SampleData> renderPwm(float freq, float dur, float pwm, uint32_t seed) {
  int n = (int)(dur * 48000.0f);
  auto s = allocSample(n);
  float qfL = std::round(freq * dur) / dur;
  float qfR = std::round(freq * 1.003f * dur) / dur;
  double phL = 0.0, phR = 0.0;
  float dtL = qfL / 48000.0f, dtR = qfR / 48000.0f;
  auto saw = [](double ph, float dt) {
    float p = (float)(ph - std::floor(ph));
    return 2.0f * p - 1.0f - polyBlep(p, dt);
  };
  (void)seed;
  for (int i = 0; i < n; ++i) {
    float t = (float)i / 48000.0f;
    float w = 0.5f + 0.3f * pwm * std::sin(2.0f * kPi * t / dur * 2.0f);
    w = clampf(w, 0.05f, 0.95f);
    float accL = 0.0f, accR = 0.0f;
    for (int os = 0; os < 4; ++os) {
      double phLo = phL + (double)os * dtL * 0.25;
      double phRo = phR + (double)os * dtR * 0.25;
      accL += saw(phLo, dtL) - saw(phLo + w, dtL);
      accR += saw(phRo, dtR) - saw(phRo + w, dtR);
    }
    float outL = accL * 0.25f;
    float outR = accR * 0.25f;
    phL += dtL; phR += dtR;
    if (phL >= 1.0) phL -= 1.0;
    if (phR >= 1.0) phR -= 1.0;
    s->ch[0][i] = outL;
    s->ch[1][i] = outR;
  }
  return s;
}

inline std::shared_ptr<SampleData> renderPBass(float freq, float vel, float dur, uint32_t seed) {
  int n = (int)(dur * 48000.0f);
  auto s = allocSample(n);
  int delay = std::max(2, (int)(48000.0f / freq));
  std::vector<float> buf((size_t)delay);
  uint32_t rng = seed;
  for (auto& v : buf) v = frand(rng);
  float prev = 0.0f;
  for (int i = 0; i < n; ++i) {
    float x = buf[(size_t)(i % delay)];
    float y = 0.5f * (x + prev);
    prev = x;
    buf[(size_t)(i % delay)] = y * (0.99f + 0.005f * vel);
    float out = y + 0.3f * std::sin(2.0f * kPi * freq * (float)i / 48000.0f);
    if (i < 960) out += frand(rng) * 0.12f * (1.0f - (float)i / 960.0f);
    s->ch[0][i] = s->ch[1][i] = out;
  }
  return s;
}

inline std::shared_ptr<SampleData> renderUpright(float freq, float vel, float dur, uint32_t seed) {
  int n = (int)(dur * 48000.0f);
  auto s = allocSample(n);
  int delay = std::max(2, (int)(48000.0f / freq));
  std::vector<float> buf((size_t)delay);
  uint32_t rng = seed;
  for (auto& v : buf) v = frand(rng);
  float prev = 0.0f;
  const float body[5] = {95.0f, 180.0f, 250.0f, 350.0f, 520.0f};
  const float bodyAmp[5] = {0.5f, 0.35f, 0.25f, 0.15f, 0.1f};
  for (int i = 0; i < n; ++i) {
    float x = buf[(size_t)(i % delay)];
    float y = 0.5f * (x + prev);
    prev = x;
    buf[(size_t)(i % delay)] = y * (0.985f + 0.004f * vel);
    float out = y;
    for (int k = 0; k < 5; ++k)
      out += bodyAmp[k] * y * std::sin(2.0f * kPi * body[k] * (float)i / 48000.0f) * 0.2f;
    if (i < 1200) out += frand(rng) * 0.1f * (1.0f - (float)i / 1200.0f);
    s->ch[0][i] = s->ch[1][i] = out;
  }
  return s;
}

enum DrumType { Kick, Snare, SideStick, Clap, Tom, HatClosed, HatPedal, HatOpen, Crash, Ride };

inline std::shared_ptr<SampleData> renderDrum(DrumType type, float vel, float dur, uint32_t seed) {
  int n = (int)(dur * 48000.0f);
  auto s = allocSample(n);
  uint32_t rng = seed;
  float phase = 0.0f;
  float lp = 0.0f;
  for (int i = 0; i < n; ++i) {
    float t = (float)i / 48000.0f;
    float x = 0.0f;
    switch (type) {
      case Kick: {
        float f = 40.0f + 80.0f * std::exp(-t * 30.0f);
        phase += f / 48000.0f;
        x = std::sin(2.0f * kPi * phase) * std::exp(-t * 12.0f) * 1.2f;
        break;
      }
      case Snare: {
        float nz = frand(rng);
        x = nz * 0.7f * std::exp(-t * 25.0f)
          + std::sin(2.0f * kPi * 180.0f * t) * 0.3f * std::exp(-t * 18.0f);
        break;
      }
      case SideStick:
        x = frand(rng) * std::exp(-t * 90.0f) * 0.8f;
        break;
      case Clap: {
        float env = (t < 0.01f) ? 1.0f : std::exp(-t * 35.0f);
        x = frand(rng) * env * 0.9f;
        break;
      }
      case Tom: {
        float f = 70.0f + 40.0f * std::exp(-t * 20.0f);
        phase += f / 48000.0f;
        x = std::sin(2.0f * kPi * phase) * std::exp(-t * 10.0f);
        break;
      }
      case HatClosed: case HatPedal: case HatOpen: {
        float env = std::exp(-t * (type == HatOpen ? 6.0f : 45.0f));
        x = frand(rng) * env * 0.4f;
        break;
      }
      case Crash: case Ride: {
        float env = std::exp(-t * (type == Crash ? 2.5f : 5.0f));
        x = frand(rng) * env * 0.35f + std::sin(2.0f * kPi * 3500.0f * t) * 0.05f * env;
        break;
      }
    }
    lp += 0.15f * (x - lp);
    float out = lp * (0.6f + 0.4f * vel);
    s->ch[0][i] = s->ch[1][i] = out;
  }
  return s;
}

inline std::shared_ptr<Bank> buildRhodes() {
  auto bank = std::make_shared<Bank>();
  bank->name = "Rhodes";
  for (int root = 24; root <= 96; root += 4) {
    for (int layer = 0; layer < 3; ++layer) {
      float vel = (float)(layer + 1) / 3.0f;
      auto smp = renderRhodes(midiHz(root), vel, 2.5f, 1000u + (uint32_t)root * 10u + (uint32_t)layer);
      Zone z;
      z.sample = smp;
      z.rootKey = root;
      z.lowKey = std::max(0, root - 2);
      z.highKey = std::min(127, root + 2);
      z.velLow = layer * 127 / 3;
      z.velHigh = (layer + 1) * 127 / 3;
      z.loopMode = 1;
      z.start = 0; z.end = smp->length();
      z.loopStart = (int)(smp->length() * 0.4f);
      z.loopEnd = (int)(smp->length() * 0.9f);
      z.loopCrossfade = 0.05f;
      z.gain = 0.8f;
      bank->zones.push_back(z);
    }
  }
  bank->finalize();
  return bank;
}

inline std::shared_ptr<Bank> buildPwmPad() {
  auto bank = std::make_shared<Bank>();
  bank->name = "PWM Pad";
  for (int root = 24; root <= 96; root += 6) {
    auto smp = renderPwm(midiHz(root), 4.0f, 0.6f, 2000u + (uint32_t)root);
    Zone z;
    z.sample = smp;
    z.rootKey = root;
    z.lowKey = std::max(0, root - 3);
    z.highKey = std::min(127, root + 3);
    z.velLow = 0; z.velHigh = 127;
    z.loopMode = 1;
    z.start = 0; z.end = smp->length();
    z.loopStart = 0; z.loopEnd = smp->length();
    z.loopCrossfade = 0.02f;
    z.gain = 0.6f;
    bank->zones.push_back(z);
  }
  bank->finalize();
  return bank;
}

inline std::shared_ptr<Bank> buildPBass() {
  auto bank = std::make_shared<Bank>();
  bank->name = "P-Bass";
  for (int root = 24; root <= 60; root += 4) {
    for (int layer = 0; layer < 2; ++layer) {
      float vel = (layer + 1) / 2.0f;
      auto smp = renderPBass(midiHz(root), vel, 2.0f, 3000u + (uint32_t)root * 10u + (uint32_t)layer);
      Zone z;
      z.sample = smp;
      z.rootKey = root;
      z.lowKey = std::max(0, root - 2);
      z.highKey = std::min(127, root + 2);
      z.velLow = layer * 127 / 2;
      z.velHigh = (layer + 1) * 127 / 2;
      z.loopMode = 0;
      z.start = 0; z.end = smp->length();
      z.gain = 0.8f;
      bank->zones.push_back(z);
    }
  }
  bank->finalize();
  return bank;
}

inline std::shared_ptr<Bank> buildUpright() {
  auto bank = std::make_shared<Bank>();
  bank->name = "Upright";
  for (int root = 24; root <= 60; root += 4) {
    for (int layer = 0; layer < 2; ++layer) {
      float vel = (layer + 1) / 2.0f;
      auto smp = renderUpright(midiHz(root), vel, 2.0f, 4000u + (uint32_t)root * 10u + (uint32_t)layer);
      Zone z;
      z.sample = smp;
      z.rootKey = root;
      z.lowKey = std::max(0, root - 2);
      z.highKey = std::min(127, root + 2);
      z.velLow = layer * 127 / 2;
      z.velHigh = (layer + 1) * 127 / 2;
      z.loopMode = 0;
      z.start = 0; z.end = smp->length();
      z.gain = 0.8f;
      bank->zones.push_back(z);
    }
  }
  bank->finalize();
  return bank;
}

inline void addDrum(Bank& bank, int note, DrumType type, float dur, int chokeGroup) {
  for (int layer = 0; layer < 3; ++layer) {
    for (int rr = 0; rr < 2; ++rr) {
      float vel = (layer + 1) / 3.0f;
      auto smp = renderDrum(type, vel, dur, 5000u + (uint32_t)note * 100u + (uint32_t)layer * 10u + (uint32_t)rr);
      Zone z;
      z.sample = smp;
      z.rootKey = note;
      z.lowKey = note; z.highKey = note;
      z.velLow = layer * 127 / 3;
      z.velHigh = (layer + 1) * 127 / 3;
      z.rrIndex = rr; z.rrCount = 2;
      z.oneShot = true;
      z.loopMode = 0;
      z.start = 0; z.end = smp->length();
      z.chokeGroup = chokeGroup;
      z.gain = 0.7f;
      bank.zones.push_back(z);
    }
  }
}

inline std::shared_ptr<Bank> buildDeadKit() {
  auto bank = std::make_shared<Bank>();
  bank->name = "Dead Kit";
  addDrum(*bank, 36, Kick, 0.6f, -1);
  addDrum(*bank, 38, Snare, 0.4f, -1);
  addDrum(*bank, 37, SideStick, 0.15f, -1);
  addDrum(*bank, 39, Clap, 0.3f, -1);
  addDrum(*bank, 41, Tom, 0.5f, -1);
  addDrum(*bank, 43, Tom, 0.5f, -1);
  addDrum(*bank, 45, Tom, 0.5f, -1);
  addDrum(*bank, 47, Tom, 0.5f, -1);
  addDrum(*bank, 48, Tom, 0.5f, -1);
  addDrum(*bank, 50, Tom, 0.5f, -1);
  addDrum(*bank, 42, HatClosed, 0.12f, 1);
  addDrum(*bank, 44, HatPedal, 0.12f, 1);
  addDrum(*bank, 46, HatOpen, 0.5f, 1);
  addDrum(*bank, 49, Crash, 1.2f, -1);
  addDrum(*bank, 57, Crash, 1.2f, -1);
  addDrum(*bank, 51, Ride, 1.0f, -1);
  addDrum(*bank, 59, Ride, 1.0f, -1);
  bank->finalize();
  return bank;
}

inline std::shared_ptr<BankSet> buildBankSet() {
  auto set = std::make_shared<BankSet>();
  set->banks[kBankInit] = std::make_shared<Bank>();
  set->banks[kBankRhodes] = buildRhodes();
  set->banks[kBankPwmPad] = buildPwmPad();
  set->banks[kBankPBass] = buildPBass();
  set->banks[kBankUpright] = buildUpright();
  set->banks[kBankDeadKit] = buildDeadKit();
  return set;
}

} // namespace Factory
} // namespace rompler
