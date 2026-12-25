#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace rompler {

inline constexpr float kPi = 3.14159265358979323846f;

inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }

class ADSR {
public:
  enum Stage { Idle, Attack, Decay, Sustain, Release };
  void setSampleRate(double sr) { sr_ = sr > 0 ? sr : 48000.0; }
  void setParams(float a, float d, float s, float r) {
    attack_ = std::max(0.0005f, a);
    decay_ = std::max(0.001f, d);
    sustain_ = clampf(s, 0.0f, 1.0f);
    release_ = std::max(0.001f, r);
  }
  void noteOn() { stage_ = Attack; }
  void noteOff() { if (stage_ != Idle) stage_ = Release; }
  void reset() { stage_ = Idle; value_ = 0.0f; }
  bool isActive() const { return stage_ != Idle; }
  float getNext() {
    switch (stage_) {
      case Attack:
        value_ += 1.0f / (attack_ * (float)sr_);
        if (value_ >= 1.0f) { value_ = 1.0f; stage_ = Decay; }
        break;
      case Decay:
        value_ += (sustain_ - value_) / (decay_ * (float)sr_);
        if (std::fabs(value_ - sustain_) < 0.001f) { value_ = sustain_; stage_ = Sustain; }
        break;
      case Sustain:
        value_ = sustain_;
        break;
      case Release:
        value_ += (0.0f - value_) / (release_ * (float)sr_);
        if (value_ < 0.0001f) { value_ = 0.0f; stage_ = Idle; }
        break;
      default: value_ = 0.0f; break;
    }
    return value_;
  }
private:
  double sr_ = 48000.0;
  float attack_ = 0.001f, decay_ = 0.2f, sustain_ = 0.7f, release_ = 0.2f;
  float value_ = 0.0f;
  Stage stage_ = Idle;
};

class TPTFilter {
public:
  void setSampleRate(double sr) { sr_ = sr > 0 ? sr : 48000.0; update(); }
  void setType(int t) { type_ = t; }
  void setCutoff(float hz) { cutoff_ = clampf(hz, 20.0f, 20000.0f); update(); }
  void setResonance(float q) { res_ = clampf(q, 0.05f, 4.0f); update(); }
  void reset() { ic1_ = ic2_ = 0.0f; }
  float process(float x) {
    if (type_ == 0) return x;
    float v3 = x - ic2_;
    float v1 = a1_ * ic1_ + a2_ * v3;
    float v2 = ic2_ + a2_ * ic1_ + a3_ * v3;
    ic1_ = 2.0f * v1 - ic1_;
    ic2_ = 2.0f * v2 - ic2_;
    switch (type_) {
      case 1: case 2: return v2;
      case 3: return x - res_ * v1 - v2;
      case 4: return v1;
      default: return x;
    }
  }
private:
  void update() {
    float g = std::tan(kPi * cutoff_ / (float)sr_);
    float k = 1.0f / res_;
    a1_ = 1.0f / (1.0f + g * (g + k));
    a2_ = g * a1_;
    a3_ = g * a2_;
  }
  double sr_ = 48000.0;
  int type_ = 0;
  float cutoff_ = 4000.0f, res_ = 0.707f;
  float a1_ = 0.0f, a2_ = 0.0f, a3_ = 0.0f, ic1_ = 0.0f, ic2_ = 0.0f;
};

class LFO {
public:
  void setSampleRate(double sr) { sr_ = sr > 0 ? sr : 48000.0; }
  void setRate(float hz) { rate_ = std::max(0.01f, hz); }
  void setWave(int w) { wave_ = w; }
  void reset() { phase_ = 0.0; last_ = 0.0f; sh_ = 0.0f; }
  float getNext() {
    phase_ += (double)rate_ / sr_;
    if (phase_ >= 1.0) phase_ -= 1.0;
    float p = (float)phase_;
    switch (wave_) {
      case 0: return std::sin(2.0f * kPi * p);
      case 1: return 1.0f - 4.0f * std::fabs(p - 0.5f);
      case 2: return 2.0f * p - 1.0f;
      case 3: return p < 0.5f ? 1.0f : -1.0f;
      case 4:
        if (p < last_) sh_ = nextRand();
        last_ = p;
        return sh_;
      default: return 0.0f;
    }
  }
private:
  float nextRand() {
    rng_ = rng_ * 1664525u + 1013904223u;
    return ((rng_ >> 8) * (1.0f / 16777216.0f)) * 2.0f - 1.0f;
  }
  double sr_ = 48000.0, phase_ = 0.0;
  float rate_ = 4.0f;
  int wave_ = 0;
  float last_ = 0.0f, sh_ = 0.0f;
  uint32_t rng_ = 22222u;
};

inline float softClip(float x) { return std::tanh(x); }

class Chorus {
public:
  void setSampleRate(double sr) { sr_ = sr > 0 ? sr : 48000.0; buf_.assign((size_t)(sr_ * 0.06), 0.0f); }
  float process(float x, float rate, float depth, float mix) {
    if (buf_.empty()) return x;
    lfo_ += (double)rate / sr_;
    if (lfo_ >= 1.0) lfo_ -= 1.0;
    float d = (0.015f + 0.01f * depth * std::sin(2.0f * kPi * (float)lfo_)) * (float)sr_;
    float rp = (float)write_ - d;
    while (rp < 0.0f) rp += (float)buf_.size();
    int i0 = (int)rp;
    float frac = rp - i0;
    int i1 = (i0 + 1) % (int)buf_.size();
    float wet = buf_[i0] * (1.0f - frac) + buf_[i1] * frac;
    buf_[write_] = x;
    write_ = (write_ + 1) % (int)buf_.size();
    return x * (1.0f - mix) + wet * mix;
  }
private:
  double sr_ = 48000.0, lfo_ = 0.0;
  std::vector<float> buf_;
  int write_ = 0;
};

class Tremolo {
public:
  void setSampleRate(double sr) { sr_ = sr > 0 ? sr : 48000.0; }
  float process(float x, float rate, float depth) {
    lfo_ += (double)rate / sr_;
    if (lfo_ >= 1.0) lfo_ -= 1.0;
    float m = 1.0f - depth * 0.5f * (1.0f - std::sin(2.0f * kPi * (float)lfo_));
    return x * m;
  }
private:
  double sr_ = 48000.0, lfo_ = 0.0;
};

class Reverb {
public:
  void setSampleRate(double sr) { sr_ = sr > 0 ? sr : 48000.0; init(); }
  void setParams(float room, float damp) { room_ = room; damp_ = damp; }
  float process(float x) {
    if (bufs_.empty()) return x;
    float out = 0.0f;
    for (size_t c = 0; c < bufs_.size(); ++c) {
      int idx = pos_[c];
      float y = bufs_[c][idx];
      out += y;
      float filt = y * (1.0f - damp_) + last_[c] * damp_;
      last_[c] = filt;
      bufs_[c][idx] = x + filt * room_ * 0.8f;
      pos_[c] = (idx + 1) % (int)bufs_[c].size();
    }
    return x * 0.7f + out * 0.3f;
  }
private:
  void init() {
    const int lens[] = {1557, 1617, 1491, 1422, 1277, 1356};
    bufs_.clear(); pos_.assign(6, 0); last_.assign(6, 0.0f);
    for (int l : lens) bufs_.emplace_back((size_t)(l * sr_ / 44100.0), 0.0f);
  }
  double sr_ = 48000.0;
  float room_ = 0.5f, damp_ = 0.5f;
  std::vector<std::vector<float>> bufs_;
  std::vector<int> pos_;
  std::vector<float> last_;
};

} // namespace rompler
