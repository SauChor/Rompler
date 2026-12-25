#pragma once
#include "Bank.h"
#include "Dsp.h"
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace rompler {

struct EngineParams {
  float ampAttack = 0.001f, ampDecay = 0.2f, ampSustain = 0.7f, ampRelease = 0.2f;
  int filterType = 1;
  float cutoff = 4000.0f, resonance = 0.2f, drive = 0.0f;
  float filterEnv = 0.0f, filterKeyTrack = 0.0f, filterVel = 0.0f;
  float filterAttack = 0.001f, filterDecay = 0.2f, filterSustain = 0.5f, filterRelease = 0.2f;
  float lfoRate = 4.0f;
  int lfoWave = 0;
  float lfoPitch = 0.0f, lfoFilter = 0.0f, lfoAmp = 0.0f, lfoPan = 0.0f;
  int voiceMode = 0;
  float glide = 0.0f;
  float masterGain = 1.0f;
};

class Engine {
public:
  static constexpr int kMaxVoices = 32;

  void prepare(double sr, int /*block*/) {
    sr_ = sr > 0 ? sr : 48000.0;
    reset();
  }
  void reset() {
    for (auto& v : voices_) v.active = false;
    held_.clear();
    monoVoice_ = -1;
    sustain_ = false;
    rrCounter_.fill(0);
  }
  void setSustain(bool on) {
    if (sustain_ == on) return;
    sustain_ = on;
    if (!on) {
      for (auto& v : voices_) {
        if (v.active && v.sustained) {
          v.sustained = false;
          v.released = true;
          v.amp.noteOff();
        }
      }
    }
  }
  void setPitchBend(float semis) { pitchBend_ = semis; }
  void setModWheel(float v) { modWheel_ = clampf(v, 0.0f, 1.0f); }

  void noteOn(int note, float vel, int channel, const Bank* bank, const EngineParams& p) {
    if (!bank) return;
    auto it = bank->byKey[note];
    if (it.empty()) return;
    struct Cand { const Zone* z; float g; };
    std::vector<Cand> cands;
    int rr = rrCounter_[note];
    for (int idx : it) {
      const Zone& z = bank->zones[idx];
      if (z.rrCount > 1 && (rr % z.rrCount) != z.rrIndex) continue;
      float g = velGain(z, vel);
      if (g > 0.001f) cands.push_back({&z, g});
    }
    if (cands.empty()) return;
    float sum = 0.0f;
    for (auto& c : cands) sum += c.g;
    if (sum > 0.0f) for (auto& c : cands) c.g /= sum;
    rrCounter_[note] = (rr + 1) % 64;

    int mode = p.voiceMode;
    if (mode == 0) {
      for (auto& c : cands) {
        int vi = allocateVoice();
        if (vi < 0) break;
        initVoice(voices_[vi], *c.z, note, channel, vel, c.g, p);
        voices_[vi].active = true;
      }
    } else {
      bool legato = (mode == 2);
      const Cand* best = &cands[0];
      for (auto& c : cands) if (c.g > best->g) best = &c;
      if (monoVoice_ >= 0 && voices_[monoVoice_].active) {
        Voice& v = voices_[monoVoice_];
        if (legato) {
          v.note = note;
          v.velocity = vel;
          v.baseInc = baseIncrement(*best->z, note);
          v.targetInc = v.baseInc;
          v.released = false;
          v.sustained = false;
        } else {
          initVoice(v, *best->z, note, channel, vel, best->g, p);
        }
      } else {
        int vi = allocateVoice();
        if (vi >= 0) {
          initVoice(voices_[vi], *best->z, note, channel, vel, best->g, p);
          monoVoice_ = vi;
        }
      }
      held_.erase(std::remove(held_.begin(), held_.end(), note), held_.end());
      held_.push_back(note);
    }
  }

  void noteOff(int note, int /*channel*/) {
    for (auto& v : voices_) {
      if (!v.active || v.note != note) continue;
      if (v.oneShot) continue;
      if (sustain_) { v.sustained = true; continue; }
      v.released = true;
      v.amp.noteOff();
      v.filt.noteOff();
    }
    held_.erase(std::remove(held_.begin(), held_.end(), note), held_.end());
    if (monoVoice_ >= 0 && voices_[monoVoice_].active && !held_.empty()) {
      int prev = held_.back();
      Voice& v = voices_[monoVoice_];
      if (v.zone) {
        v.note = prev;
        v.targetInc = baseIncrement(*v.zone, prev);
      }
    }
  }

  void allNotesOff() {
    for (auto& v : voices_) {
      if (v.active) { v.released = true; v.amp.noteOff(); v.filt.noteOff(); }
    }
    held_.clear();
  }

  void process(float* L, float* R, int n, const Bank* /*bank*/, const EngineParams& p) {
    float glideCoeff = 1.0f;
    if (p.glide > 0.0001f) {
      glideCoeff = 1.0f - std::exp(-1.0f / (p.glide * (float)sr_));
    }
    for (auto& v : voices_) {
      if (!v.active) continue;
      for (int i = 0; i < n; ++i) {
        if (v.amp.isActive() == false) { v.active = false; break; }
        float amp = v.amp.getNext();
        float fenv = v.filtEnv.getNext();
        float lfo = v.lfo.getNext();
        float semis = pitchBend_ + p.lfoPitch * lfo * 2.0f;
        if (modWheel_ > 0.0f) {
          v.vibPhase += 2.0 * kPi * 5.0 / sr_;
          if (v.vibPhase > 2.0 * kPi) v.vibPhase -= 2.0 * kPi;
          semis += modWheel_ * 0.5f * std::sin((float)v.vibPhase);
        }
        float pitch = std::pow(2.0f, semis / 12.0f);
        float target = (float)v.baseInc * pitch;
        v.targetInc = target;
        if (p.glide > 0.0001f) v.curInc += ((double)target - v.curInc) * glideCoeff;
        else v.curInc = target;

        v.phase += v.curInc * v.dir;
        float sL = readVoice(v, 0);
        float sR = readVoice(v, 1);

        float cutoff = p.cutoff
                     * std::pow(2.0f, p.filterKeyTrack * (v.note - 60) / 12.0f)
                     * (1.0f + p.filterVel * v.velocity * 2.0f)
                     * std::pow(2.0f, p.filterEnv * fenv * 4.0f)
                     * std::pow(2.0f, p.lfoFilter * lfo * 4.0f);
        cutoff = clampf(cutoff, 20.0f, 20000.0f);

        v.f1.setType(p.filterType);
        v.f1.setCutoff(cutoff);
        v.f1.setResonance(p.resonance);
        sL = v.f1.process(sL);
        sR = v.f1.process(sR);
        if (p.filterType == 2) {
          v.f2.setType(2);
          v.f2.setCutoff(cutoff);
          v.f2.setResonance(p.resonance);
          sL = v.f2.process(sL);
          sR = v.f2.process(sR);
        }
        float drive = 1.0f + p.drive * 4.0f;
        sL = softClip(sL * drive) / drive;
        sR = softClip(sR * drive) / drive;
        float ampGain = amp * v.gain;
        float pan = clampf(v.pan + p.lfoPan * lfo, -1.0f, 1.0f);
        float gl = std::sqrt(0.5f * (1.0f - pan));
        float gr = std::sqrt(0.5f * (1.0f + pan));
        L[i] += sL * ampGain * gl;
        R[i] += sR * ampGain * gr;
      }
    }
    float mg = p.masterGain;
    for (int i = 0; i < n; ++i) {
      L[i] = softClip(L[i] * mg);
      R[i] = softClip(R[i] * mg);
    }
  }

private:
  struct Voice {
    bool active = false, released = false, sustained = false, oneShot = false;
    int note = 60, channel = 0, chokeGroup = -1;
    float velocity = 1.0f, gain = 1.0f, pan = 0.0f;
    const Zone* zone = nullptr;
    std::shared_ptr<SampleData> sample;
    double phase = 0.0, baseInc = 1.0, targetInc = 1.0, curInc = 1.0;
    int dir = 1;
    ADSR amp, filtEnv;
    TPTFilter f1, f2;
    LFO lfo;
    double age = 0.0;
    double vibPhase = 0.0;
  };

  static float velGain(const Zone& z, float vel) {
    float v = vel * 127.0f;
    if (v <= z.velLow) return 0.0f;
    if (v >= z.velHigh) return 1.0f;
    return (v - z.velLow) / std::max(1.0f, (float)(z.velHigh - z.velLow));
  }
  double baseIncrement(const Zone& z, int note) const {
    if (!z.sample) return 1.0;
    double srRatio = z.sample->sampleRate / sr_;
    double semis = z.keyTrack ? (note - z.rootKey) : 0.0;
    return srRatio * std::pow(2.0, semis / 12.0);
  }
  void initVoice(Voice& v, const Zone& z, int note, int ch, float vel, float g, const EngineParams& p) {
    v.active = true;
    v.released = false; v.sustained = false;
    v.note = note; v.channel = ch; v.velocity = vel;
    v.zone = &z; v.sample = z.sample;
    v.gain = g * z.gain;
    v.pan = z.pan;
    v.oneShot = z.oneShot;
    v.chokeGroup = z.chokeGroup;
    v.phase = z.reverse ? (double)(z.end - 1) : (double)z.start;
    v.dir = z.reverse ? -1 : 1;
    v.baseInc = baseIncrement(z, note);
    v.targetInc = v.baseInc;
    v.curInc = v.baseInc;

    v.amp.setSampleRate(sr_);
    v.amp.setParams(p.ampAttack, p.ampDecay, p.ampSustain, p.ampRelease);
    v.amp.reset(); v.amp.noteOn();

    v.filtEnv.setSampleRate(sr_);
    v.filtEnv.setParams(p.filterAttack, p.filterDecay, p.filterSustain, p.filterRelease);
    v.filtEnv.reset(); v.filtEnv.noteOn();

    v.f1.setSampleRate(sr_); v.f1.reset();
    v.f2.setSampleRate(sr_); v.f2.reset();
    v.lfo.setSampleRate(sr_);
    v.lfo.setRate(p.lfoRate); v.lfo.setWave(p.lfoWave); v.lfo.reset();
    v.age = ++ageCounter_;

    if (z.chokeGroup >= 0) {
      for (auto& o : voices_) {
        if (&o != &v && o.active && o.chokeGroup == z.chokeGroup) o.active = false;
      }
    }
  }
  int allocateVoice() {
    for (int i = 0; i < kMaxVoices; ++i) if (!voices_[i].active) return i;
    int best = 0;
    double oldest = voices_[0].age;
    for (int i = 1; i < kMaxVoices; ++i) {
      if (voices_[i].age < oldest) { oldest = voices_[i].age; best = i; }
    }
    return best;
  }
  float readVoice(Voice& v, int ch) {
    if (!v.sample || !v.zone) return 0.0f;
    const auto& data = v.sample->ch[ch];
    int len = (int)data.size();
    if (len < 2) return 0.0f;
    const Zone& z = *v.zone;
    if (z.loopMode == 1) {
      if (v.phase >= z.loopEnd) v.phase -= (z.loopEnd - z.loopStart);
      if (v.phase < z.loopStart) v.phase = z.loopStart;
    } else if (z.loopMode == 2) {
      if (v.phase >= z.loopEnd) { v.dir = -1; v.phase = z.loopEnd - 1; }
      if (v.phase <= z.loopStart) { v.dir = 1; v.phase = z.loopStart; }
    }
    if (v.phase < 0.0 || v.phase >= len - 1) return 0.0f;
    int i = (int)v.phase;
    float frac = (float)(v.phase - i);
    return data[i] * (1.0f - frac) + data[i + 1] * frac;
  }

  double sr_ = 48000.0;
  std::array<Voice, kMaxVoices> voices_;
  std::array<int, 128> rrCounter_{};
  std::vector<int> held_;
  int monoVoice_ = -1;
  bool sustain_ = false;
  float pitchBend_ = 0.0f, modWheel_ = 0.0f;
  double ageCounter_ = 0.0;
};

} // namespace rompler
