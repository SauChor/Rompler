#pragma once
#include <cstddef>

namespace rompler {

enum ParamId : int {
  P_AMP_ATTACK, P_AMP_DECAY, P_AMP_SUSTAIN, P_AMP_RELEASE,
  P_FILTER_TYPE, P_FILTER_CUTOFF, P_FILTER_RES, P_FILTER_DRIVE,
  P_FILTER_ENV, P_FILTER_KEYTRACK, P_FILTER_VEL,
  P_FILTER_ATTACK, P_FILTER_DECAY, P_FILTER_SUSTAIN, P_FILTER_RELEASE,
  P_LFO_RATE, P_LFO_WAVE, P_LFO_PITCH, P_LFO_FILTER, P_LFO_AMP, P_LFO_PAN,
  P_VOICE_MODE, P_GLIDE,
  P_MASTER_GAIN,
  P_SMP_ROOT, P_SMP_LOOP_MODE, P_SMP_XFADE, P_SMP_KEYTRACK,
  P_SMP_REVERSE, P_SMP_ONESHOT, P_SMP_GAIN,
  P_SMP_START, P_SMP_END, P_SMP_LOOP_START, P_SMP_LOOP_END,
  P_AIR1_FX, P_AIR1_BYPASS, P_AIR1_IN, P_AIR1_MIX, P_AIR1_OUT,
  P_AIR1_P0, P_AIR1_P1, P_AIR1_P2, P_AIR1_P3, P_AIR1_P4,
  P_AIR1_P5, P_AIR1_P6, P_AIR1_P7, P_AIR1_P8, P_AIR1_P9,
  P_AIR2_FX, P_AIR2_BYPASS, P_AIR2_IN, P_AIR2_MIX, P_AIR2_OUT,
  P_AIR2_P0, P_AIR2_P1, P_AIR2_P2, P_AIR2_P3, P_AIR2_P4,
  P_AIR2_P5, P_AIR2_P6, P_AIR2_P7, P_AIR2_P8, P_AIR2_P9,
  kNumParams
};

struct ParamSpec {
  ParamId id;
  const char* idString;
  const char* name;
  float min, max, def, step;
  bool isBoolean;
  bool isInteger;
  const char* const* choices;
  int numChoices;
};

inline constexpr const char* kFilterChoices[] = {"Off","LP12","LP24","HP12","BP12"};
inline constexpr const char* kLfoWaveChoices[] = {"Sine","Triangle","Saw","Square","S&H"};
inline constexpr const char* kVoiceModeChoices[] = {"Poly","Mono","Legato"};
inline constexpr const char* kLoopModeChoices[] = {"Off","Forward","PingPong"};

#define P(id,str,name,mn,mx,df,st,bo,ib,ch,nc) \
  {ParamId::id,str,name,mn,mx,df,st,bo,ib,ch,nc}

inline constexpr ParamSpec kSpecs[] = {
  P(P_AMP_ATTACK,"amp_attack","Amp Attack",0.001f,4.0f,0.001f,0.001f,false,false,nullptr,0),
  P(P_AMP_DECAY,"amp_decay","Amp Decay",0.001f,4.0f,0.2f,0.001f,false,false,nullptr,0),
  P(P_AMP_SUSTAIN,"amp_sustain","Amp Sustain",0.0f,1.0f,0.7f,0.001f,false,false,nullptr,0),
  P(P_AMP_RELEASE,"amp_release","Amp Release",0.001f,6.0f,0.2f,0.001f,false,false,nullptr,0),

  P(P_FILTER_TYPE,"filter_type","Filter",0.0f,4.0f,1.0f,1.0f,false,false,kFilterChoices,5),
  P(P_FILTER_CUTOFF,"filter_cutoff","Cutoff",20.0f,20000.0f,4000.0f,1.0f,false,false,nullptr,0),
  P(P_FILTER_RES,"filter_res","Resonance",0.05f,4.0f,0.2f,0.001f,false,false,nullptr,0),
  P(P_FILTER_DRIVE,"filter_drive","Drive",0.0f,1.0f,0.0f,0.001f,false,false,nullptr,0),
  P(P_FILTER_ENV,"filter_env","Env Amount",-1.0f,1.0f,0.0f,0.001f,false,false,nullptr,0),
  P(P_FILTER_KEYTRACK,"filter_keytrack","Key Track",0.0f,1.0f,0.0f,0.001f,false,false,nullptr,0),
  P(P_FILTER_VEL,"filter_vel","Vel > Cutoff",0.0f,1.0f,0.0f,0.001f,false,false,nullptr,0),

  P(P_FILTER_ATTACK,"filter_attack","F. Attack",0.001f,4.0f,0.001f,0.001f,false,false,nullptr,0),
  P(P_FILTER_DECAY,"filter_decay","F. Decay",0.001f,4.0f,0.2f,0.001f,false,false,nullptr,0),
  P(P_FILTER_SUSTAIN,"filter_sustain","F. Sustain",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_FILTER_RELEASE,"filter_release","F. Release",0.001f,6.0f,0.2f,0.001f,false,false,nullptr,0),

  P(P_LFO_RATE,"lfo_rate","LFO Rate",0.01f,20.0f,4.0f,0.001f,false,false,nullptr,0),
  P(P_LFO_WAVE,"lfo_wave","LFO Wave",0.0f,4.0f,0.0f,1.0f,false,false,kLfoWaveChoices,5),
  P(P_LFO_PITCH,"lfo_pitch","LFO > Pitch",0.0f,1.0f,0.0f,0.001f,false,false,nullptr,0),
  P(P_LFO_FILTER,"lfo_filter","LFO > Filter",0.0f,1.0f,0.0f,0.001f,false,false,nullptr,0),
  P(P_LFO_AMP,"lfo_amp","LFO > Amp",0.0f,1.0f,0.0f,0.001f,false,false,nullptr,0),
  P(P_LFO_PAN,"lfo_pan","LFO > Pan",0.0f,1.0f,0.0f,0.001f,false,false,nullptr,0),

  P(P_VOICE_MODE,"voice_mode","Mode",0.0f,2.0f,0.0f,1.0f,false,false,kVoiceModeChoices,3),
  P(P_GLIDE,"glide","Glide",0.0f,0.5f,0.0f,0.001f,false,false,nullptr,0),
  P(P_MASTER_GAIN,"master_gain","Master",0.0f,2.0f,1.0f,0.001f,false,false,nullptr,0),

  P(P_SMP_ROOT,"smp_root","Root Key",0.0f,127.0f,60.0f,1.0f,false,true,nullptr,0),
  P(P_SMP_LOOP_MODE,"smp_loop_mode","Loop Mode",0.0f,2.0f,0.0f,1.0f,false,false,kLoopModeChoices,3),
  P(P_SMP_XFADE,"smp_xfade","Loop XFade",0.0f,0.5f,0.01f,0.001f,false,false,nullptr,0),
  P(P_SMP_KEYTRACK,"smp_keytrack","Key Track",0.0f,1.0f,1.0f,0.001f,true,false,nullptr,0),
  P(P_SMP_REVERSE,"smp_reverse","Reverse",0.0f,1.0f,0.0f,0.001f,true,false,nullptr,0),
  P(P_SMP_ONESHOT,"smp_oneshot","One Shot",0.0f,1.0f,0.0f,0.001f,true,false,nullptr,0),
  P(P_SMP_GAIN,"smp_gain","Sample Gain",0.0f,2.0f,1.0f,0.001f,false,false,nullptr,0),
  P(P_SMP_START,"smp_start","Start",0.0f,1.0f,0.0f,0.001f,false,false,nullptr,0),
  P(P_SMP_END,"smp_end","End",0.0f,1.0f,1.0f,0.001f,false,false,nullptr,0),
  P(P_SMP_LOOP_START,"smp_loop_start","Loop Start",0.0f,1.0f,0.0f,0.001f,false,false,nullptr,0),
  P(P_SMP_LOOP_END,"smp_loop_end","Loop End",0.0f,1.0f,1.0f,0.001f,false,false,nullptr,0),

  P(P_AIR1_FX,"air1_fx","FX 1",0.0f,1023.0f,0.0f,1.0f,false,true,nullptr,0),
  P(P_AIR1_BYPASS,"air1_bypass","Bypass 1",0.0f,1.0f,1.0f,1.0f,true,false,nullptr,0),
  P(P_AIR1_IN,"air1_in","In 1",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR1_MIX,"air1_mix","Mix 1",0.0f,1.0f,1.0f,0.001f,false,false,nullptr,0),
  P(P_AIR1_OUT,"air1_out","Out 1",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR1_P0,"air1_p0","P1",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR1_P1,"air1_p1","P2",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR1_P2,"air1_p2","P3",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR1_P3,"air1_p3","P4",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR1_P4,"air1_p4","P5",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR1_P5,"air1_p5","P6",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR1_P6,"air1_p6","P7",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR1_P7,"air1_p7","P8",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR1_P8,"air1_p8","P9",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR1_P9,"air1_p9","P10",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),

  P(P_AIR2_FX,"air2_fx","FX 2",0.0f,1023.0f,0.0f,1.0f,false,true,nullptr,0),
  P(P_AIR2_BYPASS,"air2_bypass","Bypass 2",0.0f,1.0f,1.0f,1.0f,true,false,nullptr,0),
  P(P_AIR2_IN,"air2_in","In 2",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR2_MIX,"air2_mix","Mix 2",0.0f,1.0f,1.0f,0.001f,false,false,nullptr,0),
  P(P_AIR2_OUT,"air2_out","Out 2",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR2_P0,"air2_p0","P1",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR2_P1,"air2_p1","P2",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR2_P2,"air2_p2","P3",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR2_P3,"air2_p3","P4",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR2_P4,"air2_p4","P5",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR2_P5,"air2_p5","P6",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR2_P6,"air2_p6","P7",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR2_P7,"air2_p7","P8",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR2_P8,"air2_p8","P9",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0),
  P(P_AIR2_P9,"air2_p9","P10",0.0f,1.0f,0.5f,0.001f,false,false,nullptr,0)
};

#undef P

inline constexpr int kNumParams = (int)(sizeof(kSpecs) / sizeof(kSpecs[0]));

inline int paramIndex(ParamId id) { return (int)id; }

inline bool isAirParam(ParamId id) {
  return id >= P_AIR1_FX && id <= P_AIR2_P9;
}

} // namespace rompler
