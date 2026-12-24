#ifndef RVL_SDK_HBM_MIX_H
#define RVL_SDK_HBM_MIX_H
#include <types.h>

#include <revolution/AX/AXVPB.h>
#ifdef __cplusplus
extern "C" {
#endif

// Mixer of the home button menu: MIX with 16 channels.
// Volumes are in tenths of a decibel, pan runs from 0 to 127.
void HBMMIXInit(void);
void HBMMIXQuit(void);
void HBMMIXSetSoundMode(u32 mode);
void HBMMIXInitChannel(AXVPB* vpb, s32 input, s32 auxA, s32 pan, s32 fader);
void HBMMIXReleaseChannel(AXVPB* vpb);
void HBMMIXSetInput(AXVPB* vpb, s32 input);
void HBMMIXSetAuxA(AXVPB* vpb, s32 auxA);
void HBMMIXSetPan(AXVPB* vpb, s32 pan);
void HBMMIXSetFader(AXVPB* vpb, s32 fader);
void HBMMIXUpdateSettings(void);

// Maps AX voice indices to mixer and synthesizer voices
s32 HBMAllocIndex(u32 key);
s32 HBMGetIndex(s32 key);
void HBMFreeIndex(s32 index);
void HBMFreeIndexByKey(s32 key);

#ifdef __cplusplus
}
#endif
#endif
