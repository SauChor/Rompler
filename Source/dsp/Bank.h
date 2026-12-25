#pragma once
#include <array>
#include <memory>
#include <string>
#include <vector>
#include <algorithm>

namespace rompler {

struct SampleData {
  std::array<std::vector<float>, 2> ch;
  double sampleRate = 48000.0;
  int length() const { return (int)ch[0].size(); }
};

struct Zone {
  std::shared_ptr<SampleData> sample;
  int rootKey = 60;
  int lowKey = 0, highKey = 127;
  int velLow = 0, velHigh = 127;
  int rrIndex = 0, rrCount = 1;
  int loopMode = 0;
  int start = 0, end = 0;
  int loopStart = 0, loopEnd = 0;
  float loopCrossfade = 0.01f;
  float gain = 1.0f;
  float pan = 0.0f;
  bool keyTrack = true;
  bool reverse = false;
  bool oneShot = false;
  int chokeGroup = -1;
};

struct Bank {
  std::string name;
  std::vector<Zone> zones;
  std::array<std::vector<int>, 128> byKey;

  void finalize() {
    for (auto& v : byKey) v.clear();
    for (int i = 0; i < (int)zones.size(); ++i) {
      int lo = std::max(0, zones[i].lowKey);
      int hi = std::min(127, zones[i].highKey);
      for (int k = lo; k <= hi; ++k) byKey[k].push_back(i);
    }
  }
};

enum BankId {
  kBankInit = 0,
  kBankRhodes,
  kBankPwmPad,
  kBankPBass,
  kBankUpright,
  kBankDeadKit,
  kNumBanks
};

struct BankSet {
  std::array<std::shared_ptr<Bank>, kNumBanks> banks;
};

} // namespace rompler
