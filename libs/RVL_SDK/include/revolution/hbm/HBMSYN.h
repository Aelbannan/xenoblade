#ifndef RVL_SDK_HBM_SYN_H
#define RVL_SDK_HBM_SYN_H
#include <types.h>

#include <revolution/AX/AXVPB.h>
#ifdef __cplusplus
extern "C" {
#endif

#define HBMSYN_MAX_VOICES 16
#define HBMSYN_MAX_CHANNELS 16
#define HBMSYN_MAX_KEYS 128
#define HBMSYN_MIDI_BUFFER_MAX 256

// Envelope time meaning "none" (the envelope stage or the scale is not used)
#define HBMSYN_TIME_NONE 0x80000000

// The structure and field names of the wave table are name-guess: the layout
// comes from the code that reads it.

// Region: what one key of a program plays.
typedef struct HBMSYNREGION {
    u8 unityKey;       // at 0x0, key that plays the sample at its own pitch
    s16 fineTune;      // at 0x2, in cents
    s32 attenuation;   // at 0x4, 16.16
    u32 loopStart;     // at 0x8, in samples
    u32 loopLength;    // at 0xC, 0 when the sample does not loop
    u32 envelopeIndex; // at 0x10
    u32 sampleIndex;   // at 0x14
} HBMSYNREGION;        // size 0x18

typedef struct HBMSYNENVELOPE {
    u8 field_0x0[0x18];
    s32 attack;        // at 0x18, time
    s32 decay;         // at 0x1C, time
    s32 sustain;       // at 0x20, attenuation
    s32 release;       // at 0x24, attenuation per audio frame
    s32 velToAttack;   // at 0x28, time added in proportion to the velocity
    s32 keyToDecay;    // at 0x2C, time added in proportion to the key
    u8 field_0x30[0x50 - 0x30];
} HBMSYNENVELOPE;      // size 0x50

typedef enum {
    HBMSYN_FORMAT_ADPCM,
    HBMSYN_FORMAT_PCM16,
    HBMSYN_FORMAT_PCM8
} HBMSYNFormat;

typedef struct HBMSYNSAMPLE {
    u16 format;        // at 0x0, HBMSYNFormat
    u16 sampleRate;    // at 0x2
    u32 offset;        // at 0x4, from the start of the sample data
    u32 length;        // at 0x8, in samples
    u16 adpcmIndex;    // at 0xC
} HBMSYNSAMPLE;        // size 0x10

typedef struct HBMSYNADPCM {
    AXPBADPCM adpcm;     // at 0x0
    AXPBADPCMLOOP loop;  // at 0x28
} HBMSYNADPCM;           // size 0x2E

struct HBMSYNSYNTH;

typedef enum {
    HBMSYN_VOLUME_ATTACK,
    HBMSYN_VOLUME_DECAY,
    HBMSYN_VOLUME_SUSTAIN,
    HBMSYN_VOLUME_RELEASE,
    HBMSYN_VOLUME_END
} HBMSYNVolumeState;

typedef struct HBMSYNVOICE {
    u32 index;                  // at 0x0
    AXVPB* axvpb;               // at 0x4
    struct HBMSYNSYNTH* synth;  // at 0x8, NULL when the voice is free
    u8 channel;                 // at 0xC
    u8 key;                     // at 0xD
    u8 velocity;                // at 0xE
    u8 pan;                     // at 0xF
    HBMSYNREGION* region;       // at 0x10
    HBMSYNENVELOPE* envelope;   // at 0x14
    HBMSYNSAMPLE* sample;       // at 0x18
    HBMSYNADPCM* adpcm;         // at 0x1C
    u32 loop;                   // at 0x20
    f32 srcRatio;               // at 0x24, sample rate relative to the output
    s32 cents;                  // at 0x28, 16.16, distance from the unity key
    s32 volume;                 // at 0x2C, attenuation of the note
    u32 volumeState;            // at 0x30, HBMSYNVolumeState
    s32 volumeEnvelope;         // at 0x34, attenuation of the envelope
    s32 attackPosition;         // at 0x38, 16.16 index of the attack curve
    s32 attackStep;             // at 0x3C
    s32 decayStep;              // at 0x40
    s32 sustain;                // at 0x44
    s32 releaseStep;            // at 0x48
} HBMSYNVOICE;                  // size 0x4C

typedef struct HBMSYNSYNTH {
    struct HBMSYNSYNTH* next;                 // at 0x0
    void* field_0x4;                          // first section of the wave table
    u16 (*programs)[HBMSYN_MAX_KEYS];         // at 0x8, region of each key
    HBMSYNREGION* regions;                    // at 0xC
    HBMSYNENVELOPE* envelopes;                // at 0x10
    HBMSYNSAMPLE* samples;                    // at 0x14
    HBMSYNADPCM* adpcms;                      // at 0x18
    u32 pcm16Base;                            // at 0x1C, sample data in units
    u32 pcm8Base;                             // at 0x20, of each format as the
    u32 adpcmBase;                            // at 0x24, DSP addresses them
    u16* program[HBMSYN_MAX_CHANNELS];        // at 0x28
    s32 masterVolume;                         // at 0x68
    s32 volume[HBMSYN_MAX_CHANNELS];          // at 0x6C
    s32 auxA[HBMSYN_MAX_CHANNELS];            // at 0xAC
    u8 pan[HBMSYN_MAX_CHANNELS];              // at 0xEC
    u8 midiBuffer[HBMSYN_MIDI_BUFFER_MAX][3]; // at 0xFC
    u8* midiWritePtr;                         // at 0x3FC
    u32 midiCount;                            // at 0x400
    u32 activeVoices;                         // at 0x404
    HBMSYNVOICE* voices[HBMSYN_MAX_CHANNELS][HBMSYN_MAX_KEYS]; // at 0x408
} HBMSYNSYNTH;                                // size 0x2408

// syn.c
extern HBMSYNSYNTH* __HBMSYNSynthList;
extern HBMSYNVOICE* __HBMSYNVoice;

void HBMSYNInit(void);
void HBMSYNQuit(void);
void HBMSYNRunAudioFrame(void);
void HBMSYNInitSynth(HBMSYNSYNTH* synth, void* wavetable, void* samples,
                     u32 unused);
void HBMSYNQuitSynth(HBMSYNSYNTH* synth);
void HBMSYNMidiInput(HBMSYNSYNTH* synth, u8* message);
void HBMSYNSetMasterVolume(HBMSYNSYNTH* synth, s32 volume);

// synctrl.c
extern f32 __HBMSYNn128[128];

void __HBMSYNResetAllControllers(HBMSYNSYNTH* synth);
void __HBMSYNRunInputBufferEvents(HBMSYNSYNTH* synth);

// synenv.c
void __HBMSYNSetupVolumeEnvelope(HBMSYNVOICE* voice);
void __HBMSYNRunVolumeEnvelope(HBMSYNVOICE* voice);

// synmix.c
extern s32 __HBMSYNVolumeAttenuation[];
extern s32 __HBMSYNAttackAttnTable[];

void __HBMSYNSetupVolume(HBMSYNVOICE* voice);
void __HBMSYNSetupPan(HBMSYNVOICE* voice);
s32 __HBMSYNGetVoiceInput(HBMSYNVOICE* voice);
s32 __HBMSYNGetVoiceFader(HBMSYNVOICE* voice);
void __HBMSYNUpdateMix(HBMSYNVOICE* voice);

static inline s32 GetChannelAuxA(HBMSYNSYNTH* synth, u8 channel) {
    return synth->auxA[channel] >> 16;
}

// synpitch.c
f32 __HBMSYNGetRelativePitch(HBMSYNVOICE* voice);
void __HBMSYNSetupPitch(HBMSYNVOICE* voice);
void __HBMSYNSetupSrc(HBMSYNVOICE* voice);
void __HBMSYNUpdateSrc(HBMSYNVOICE* voice);

// synsample.c
void __HBMSYNSetupSample(HBMSYNVOICE* voice);

// synvoice.c
void __HBMSYNClearVoiceReferences(void* vpb);
void __HBMSYNSetVoiceToRelease(HBMSYNVOICE* voice);
void __HBMSYNServiceVoice(u32 index);

#ifdef __cplusplus
}
#endif
#endif
