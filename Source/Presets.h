#pragma once
#include "dsp/Params.h"
#include "dsp/Bank.h"
#include <vector>
#include <utility>

namespace rompler {

struct Program {
  const char* name;
  int bank;
  std::vector<std::pair<ParamId, float>> overrides;
};

inline const Program kPrograms[] = {
  {"Init", kBankInit, {}},
  {"Rhodes", kBankRhodes, {
    {P_AMP_ATTACK, 0.001f}, {P_AMP_DECAY, 0.4f}, {P_AMP_SUSTAIN, 0.65f}, {P_AMP_RELEASE, 0.35f},
    {P_FILTER_TYPE, 1.0f}, {P_FILTER_CUTOFF, 4200.0f}, {P_FILTER_RES, 0.15f},
    {P_FILTER_ENV, 0.15f}, {P_FILTER_KEYTRACK, 0.5f},
    {P_LFO_AMP, 0.15f}, {P_LFO_RATE, 5.0f}
  }},
  {"PWM Pad", kBankPwmPad, {
    {P_AMP_ATTACK, 0.45f}, {P_AMP_DECAY, 0.8f}, {P_AMP_SUSTAIN, 0.8f}, {P_AMP_RELEASE, 1.2f},
    {P_FILTER_TYPE, 2.0f}, {P_FILTER_CUTOFF, 3200.0f}, {P_FILTER_RES, 0.25f},
    {P_FILTER_ENV, 0.35f}, {P_FILTER_ATTACK, 0.4f}, {P_FILTER_DECAY, 1.0f},
    {P_LFO_FILTER, 0.25f}, {P_LFO_AMP, 0.2f}, {P_LFO_RATE, 0.35f},
    {P_VOICE_MODE, 1.0f}, {P_GLIDE, 0.08f}
  }},
  {"P-Bass", kBankPBass, {
    {P_AMP_ATTACK, 0.001f}, {P_AMP_DECAY, 0.25f}, {P_AMP_SUSTAIN, 0.35f}, {P_AMP_RELEASE, 0.12f},
    {P_FILTER_TYPE, 1.0f}, {P_FILTER_CUTOFF, 900.0f}, {P_FILTER_RES, 0.2f},
    {P_FILTER_ENV, 0.3f}, {P_FILTER_KEYTRACK, 0.3f}, {P_FILTER_VEL, 0.4f}
  }},
  {"Upright", kBankUpright, {
    {P_AMP_ATTACK, 0.002f}, {P_AMP_DECAY, 0.3f}, {P_AMP_SUSTAIN, 0.45f}, {P_AMP_RELEASE, 0.18f},
    {P_FILTER_TYPE, 1.0f}, {P_FILTER_CUTOFF, 1300.0f}, {P_FILTER_RES, 0.18f},
    {P_FILTER_ENV, 0.2f}, {P_FILTER_KEYTRACK, 0.4f}
  }},
  {"Dead Kit", kBankDeadKit, {
    {P_AMP_ATTACK, 0.001f}, {P_AMP_DECAY, 0.08f}, {P_AMP_SUSTAIN, 0.9f}, {P_AMP_RELEASE, 0.05f},
    {P_FILTER_TYPE, 0.0f}, {P_FILTER_CUTOFF, 8000.0f},
    {P_VOICE_MODE, 0.0f}, {P_MASTER_GAIN, 0.8f}
  }}
};

inline constexpr int kNumPrograms = (int)(sizeof(kPrograms) / sizeof(kPrograms[0]));

} // namespace rompler
