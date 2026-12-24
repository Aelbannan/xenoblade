// Synthesizer of the home button menu: synthesizer instances and voices.

#include <revolution/AX.h>
#include <revolution/OS.h>
#include <revolution/hbm/HBMMIX.h>
#include <revolution/hbm/HBMSYN.h>

HBMSYNSYNTH* __HBMSYNSynthList;
HBMSYNVOICE* __HBMSYNVoice;
HBMSYNVOICE __s_HBMSYNVoice[HBMSYN_MAX_VOICES];
static u32 __init;

void __HBMSYNRemoveSynthFromList(HBMSYNSYNTH* synth) {
    BOOL enabled = OSDisableInterrupts();
    HBMSYNSYNTH* first = NULL;
    HBMSYNSYNTH* last = NULL;
    HBMSYNSYNTH* it = __HBMSYNSynthList;

    while (it != NULL) {
        if (it != synth) {
            if (first != NULL) {
                last->next = it;
                last = it;
            } else {
                last = it;
                first = it;
            }
        }
        it = it->next;
    }

    if (last != NULL) {
        last->next = NULL;
    }

    __HBMSYNSynthList = first;
    OSRestoreInterrupts(enabled);
}

void HBMSYNInit(void) {
    s32 i;

    if (!AXIsInit()) {
        return;
    }

    if (__init) {
        return;
    }

    __HBMSYNVoice = __s_HBMSYNVoice;

    for (i = 0; i < HBMSYN_MAX_VOICES; i++) {
        __HBMSYNVoice[i].synth = NULL;
    }

    __HBMSYNSynthList = NULL;
    __init = TRUE;
}

void HBMSYNQuit(void) {
    __HBMSYNVoice = NULL;
    __init = FALSE;
}

void HBMSYNRunAudioFrame(void) {
    s32 i;
    HBMSYNSYNTH* synth;

    if (!__init) {
        return;
    }

    for (i = 0; i < HBMSYN_MAX_VOICES; i++) {
        __HBMSYNServiceVoice(i);
    }

    synth = __HBMSYNSynthList;
    while (synth != NULL) {
        __HBMSYNRunInputBufferEvents(synth);
        synth = synth->next;
    }
}

void HBMSYNInitSynth(HBMSYNSYNTH* synth, void* wavetable, void* samples,
                     u32 unused) {
    u32* offsets = (u32*)wavetable;
    u32 address = (u32)OSCachedToPhysical(samples);
    u32 i, j;

    synth->field_0x4 = (u8*)wavetable + offsets[0];
    synth->programs = (u16(*)[HBMSYN_MAX_KEYS])((u8*)wavetable + offsets[1]);
    synth->regions = (HBMSYNREGION*)((u8*)wavetable + offsets[2]);
    synth->envelopes = (HBMSYNENVELOPE*)((u8*)wavetable + offsets[3]);
    synth->samples = (HBMSYNSAMPLE*)((u8*)wavetable + offsets[4]);
    synth->adpcms = (HBMSYNADPCM*)((u8*)wavetable + offsets[5]);

    // The DSP counts in samples: words, bytes and nibbles.
    synth->pcm16Base = address >> 1;
    synth->pcm8Base = address;
    synth->adpcmBase = address << 1;

    synth->masterVolume = 0;

    __HBMSYNResetAllControllers(synth);

    synth->midiWritePtr = synth->midiBuffer[0];
    synth->midiCount = 0;
    synth->activeVoices = 0;

    for (i = 0; i < HBMSYN_MAX_CHANNELS; i++) {
        for (j = 0; j < HBMSYN_MAX_KEYS; j++) {
            synth->voices[i][j] = NULL;
        }
    }

    {
        BOOL enabled = OSDisableInterrupts();
        HBMSYNSYNTH* head = __HBMSYNSynthList;
        if (head != NULL) {
            synth->next = head;
        } else {
            synth->next = NULL;
        }
        __HBMSYNSynthList = synth;
        OSRestoreInterrupts(enabled);
    }
}

void HBMSYNQuitSynth(HBMSYNSYNTH* synth) {
    s32 i;
    BOOL enabled = OSDisableInterrupts();

    if (synth->activeVoices != 0) {
        for (i = 0; i < HBMSYN_MAX_VOICES; i++) {
            HBMSYNVOICE* voice = &__HBMSYNVoice[i];

            if (voice->synth == synth) {
                HBMMIXReleaseChannel(voice->axvpb);
                HBMFreeIndexByKey(voice->axvpb->index);
                AXFreeVoice(voice->axvpb);
                voice->synth = NULL;
            }
        }
    }

    __HBMSYNRemoveSynthFromList(synth);

    OSRestoreInterrupts(enabled);
}

void HBMSYNMidiInput(HBMSYNSYNTH* synth, u8* message) {
    *synth->midiWritePtr = message[0];
    synth->midiWritePtr++;
    *synth->midiWritePtr = message[1];
    synth->midiWritePtr++;
    *synth->midiWritePtr = message[2];
    synth->midiWritePtr++;
    synth->midiCount++;
}

void HBMSYNSetMasterVolume(HBMSYNSYNTH* synth, s32 volume) {
    synth->masterVolume = volume << 16;
}
