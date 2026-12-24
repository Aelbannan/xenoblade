#ifndef RVL_SDK_MIX_INTERNAL_H
#define RVL_SDK_MIX_INTERNAL_H
#include <types.h>

#include <revolution/AX.h>
#ifdef __cplusplus
extern "C" {
#endif

// Bits of MIXRmtChannel::flags: post-fader sends when clear
#define MIX_RMT_FLAG_AUX0 0x00000001u
#define MIX_RMT_FLAG_AUX1 0x00000002u
#define MIX_RMT_FLAG_AUX2 0x00000004u
#define MIX_RMT_FLAG_AUX3 0x00000008u
#define MIX_RMT_FLAG_UPDATE 0x40000000u    // compute the targets again
#define MIX_RMT_FLAG_COPY_DEST 0x80000000u // the targets are reached

// Speaker volumes of one voice (a remote speaker and its aux send, four
// remotes), with the volume now and at the end of the audio frame.
typedef struct MIXRmtChannel {
    u32 flags;      // at 0x0
    s32 vol[8];     // at 0x4, faders 0 to 3, then aux 0 to 3 (0.1 dB)
    u16 cur0, dst0; // at 0x24
    u16 cur1, dst1; // at 0x28
    u16 cur2, dst2; // at 0x2C
    u16 cur3, dst3; // at 0x30
    u16 cur4, dst4; // at 0x34
    u16 cur5, dst5; // at 0x38
    u16 cur6, dst6; // at 0x3C
    u16 cur7, dst7; // at 0x40
} MIXRmtChannel;    // size 0x44

// mix.c
u16 __MIXGetVolume(s32 db);

// remote.c
extern MIXRmtChannel* __MIXRmtChannel;
extern MIXRmtChannel __s_MIXRmtChannel[AX_VOICE_MAX];

void __MIXRmtUpdateSettings(s32 index, AXVPB* vpb);
void __MIXRmtResetChannel(s32 index);

#ifdef __cplusplus
}
#endif
#endif
