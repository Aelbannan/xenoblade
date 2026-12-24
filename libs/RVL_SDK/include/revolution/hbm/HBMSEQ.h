#ifndef RVL_SDK_HBM_SEQ_H
#define RVL_SDK_HBM_SEQ_H
#include <types.h>

#include <revolution/hbm/HBMSYN.h>
#ifdef __cplusplus
extern "C" {
#endif

#define HBMSEQ_MAX_TRACKS 64

typedef enum {
    HBMSEQ_STATE_STOPPED,
    HBMSEQ_STATE_PLAYING,
    HBMSEQ_STATE_LOOPING,
    HBMSEQ_STATE_PAUSED // name-guess: no caller uses it
} HBMSEQState;

struct _HBMSEQSEQUENCE;

typedef struct _HBMSEQTRACK {
    struct _HBMSEQSEQUENCE* seq; // at 0x0
    u8* start;                   // at 0x4, first event
    u8* end;                     // at 0x8
    u8* cur;                     // at 0xC, next event
    u8 runningStatus;            // at 0x10
    f32 tempo;                   // at 0x14, beats per second
    u32 defaultTicksPerFrame;    // at 0x18, 16.16, at the default tempo
    u32 ticksPerFrame;           // at 0x1C, 16.16
    u32 delay;                   // at 0x20, 16.16 ticks before the next event
    u32 state;                   // at 0x24, HBMSEQState
} HBMSEQTRACK;                   // size 0x28

typedef struct _HBMSEQSEQUENCE {
    struct _HBMSEQSEQUENCE* next;          // at 0x0
    u32 state;                             // at 0x4, HBMSEQState
    u16 numTracks;                         // at 0x8
    s16 ticksPerBeat;                      // at 0xA
    u32 activeTracks;                      // at 0xC
    u32 finished;                          // at 0x10
    HBMSYNSYNTH synth;                     // at 0x14
    HBMSEQTRACK tracks[HBMSEQ_MAX_TRACKS]; // at 0x241C
} HBMSEQSEQUENCE;                          // size 0x2E1C

void HBMSEQInit(void);
void HBMSEQQuit(void);
void HBMSEQRunAudioFrame(void);
void HBMSEQAddSequence(HBMSEQSEQUENCE* seq, u8* midi, void* wavetable,
                       void* samples, u32 unused);
void HBMSEQRemoveSequence(HBMSEQSEQUENCE* seq);
void HBMSEQSetState(HBMSEQSEQUENCE* seq, u32 state);
u32 HBMSEQGetState(HBMSEQSEQUENCE* seq);
void HBMSEQSetVolume(HBMSEQSEQUENCE* seq, s32 volume);

#ifdef __cplusplus
}
#endif
#endif
