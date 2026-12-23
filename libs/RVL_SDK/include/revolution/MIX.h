#ifndef RVL_SDK_PUBLIC_MIX_H
#define RVL_SDK_PUBLIC_MIX_H

#include <types.h>
#include <revolution/AX.h>

#ifdef __cplusplus
extern "C" {
#endif

void MIXInit(void);
void MIXQuit(void);
void MIXInitChannel(AXVPB* vpb, u32 flags, s32 input, s32 auxA, s32 auxB, s32 pan, s32 panL, s32 panR,
                    s32 fader);
void MIXReleaseChannel(AXVPB* vpb);
void MIXSetInput(AXVPB* vpb, s32 input);
void MIXSetPan(AXVPB* vpb, s32 pan);
void MIXSetFader(AXVPB* vpb, s32 fader);
void MIXUpdateSettings(void);

void MIXRmtSetVolumes(AXVPB* vpb, u32 flags, s32 fader0, s32 fader1, s32 fader2, s32 fader3, s32 aux0,
                      s32 aux1, s32 aux2, s32 aux3);
void MIXRmtSetFader(AXVPB* vpb, s32 chan, s32 fader);

#ifdef __cplusplus
}
#endif

#endif
