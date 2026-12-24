// Synthesizer of the home button menu: MIDI messages and controllers.

#include <revolution/AX.h>
#include <revolution/hbm/HBMMIX.h>
#include <revolution/hbm/HBMSYN.h>

// MIDI messages (upper half of the status byte)
#define MIDI_NOTE_OFF 0x8
#define MIDI_NOTE_ON 0x9
#define MIDI_CONTROL_CHANGE 0xB
#define MIDI_PROGRAM_CHANGE 0xC

// MIDI controllers
#define MIDI_CC_VOLUME 7
#define MIDI_CC_PAN 10
#define MIDI_CC_EFFECTS_1 91

#define PAN_CENTER 64
#define VOLUME_DEFAULT 100
#define REGION_NONE 0xFFFF

// n / 128
f32 __HBMSYNn128[128] = {
    0.0f, 0.007813f, 0.015625f, 0.023438f, 0.03125f, 0.039063f, 0.046875f, 0.054688f,
    0.0625f, 0.070313f, 0.078125f, 0.085938f, 0.09375f, 0.101563f, 0.109375f, 0.117188f,
    0.125f, 0.132813f, 0.140625f, 0.148438f, 0.15625f, 0.164063f, 0.171875f, 0.179688f,
    0.1875f, 0.195313f, 0.203125f, 0.210938f, 0.21875f, 0.226563f, 0.234375f, 0.242188f,
    0.25f, 0.257813f, 0.265625f, 0.273438f, 0.28125f, 0.289063f, 0.296875f, 0.304688f,
    0.3125f, 0.320313f, 0.328125f, 0.335938f, 0.34375f, 0.351563f, 0.359375f, 0.367188f,
    0.375f, 0.382813f, 0.390625f, 0.398438f, 0.40625f, 0.414063f, 0.421875f, 0.429688f,
    0.4375f, 0.445313f, 0.453125f, 0.460938f, 0.46875f, 0.476563f, 0.484375f, 0.492188f,
    0.5f, 0.507813f, 0.515625f, 0.523438f, 0.53125f, 0.539063f, 0.546875f, 0.554688f,
    0.5625f, 0.570313f, 0.578125f, 0.585938f, 0.59375f, 0.601563f, 0.609375f, 0.617188f,
    0.625f, 0.632813f, 0.640625f, 0.648438f, 0.65625f, 0.664063f, 0.671875f, 0.679688f,
    0.6875f, 0.695313f, 0.703125f, 0.710938f, 0.71875f, 0.726563f, 0.734375f, 0.742188f,
    0.75f, 0.757813f, 0.765625f, 0.773438f, 0.78125f, 0.789063f, 0.796875f, 0.804688f,
    0.8125f, 0.820313f, 0.828125f, 0.835938f, 0.84375f, 0.851563f, 0.859375f, 0.867188f,
    0.875f, 0.882813f, 0.890625f, 0.898438f, 0.90625f, 0.914063f, 0.921875f, 0.929688f,
    0.9375f, 0.945313f, 0.953125f, 0.960938f, 0.96875f, 0.976563f, 0.984375f, 0.992188f,
};

// Attenuation for a 7-bit controller value (volume, effects send).
static inline s32 GetControllerAttenuation(u8 value) {
    s32 index = value;
    s32 attenuation = __HBMSYNVolumeAttenuation[index];

    return attenuation;
}

static inline void ResetChannelControllers(HBMSYNSYNTH* synth, u8 channel) {
    s32 auxA = GetControllerAttenuation(0);
    s32 volume = GetControllerAttenuation(VOLUME_DEFAULT);

    synth->program[channel] = synth->programs[0];
    synth->volume[channel] = volume;
    synth->pan[channel] = PAN_CENTER;
    synth->auxA[channel] = auxA;
}

void __HBMSYNResetAllControllers(HBMSYNSYNTH* synth) {
    u8 i;

    for (i = 0; i < HBMSYN_MAX_CHANNELS; i++) {
        ResetChannelControllers(synth, i);
    }
}

// Looks up what the key plays; FALSE when the program has nothing on it.
static inline BOOL SetupVoiceWave(HBMSYNSYNTH* synth, HBMSYNVOICE* voice) {
    u16 index = synth->program[voice->channel][voice->key];

    if (index == REGION_NONE) {
        return FALSE;
    }

    voice->region = &synth->regions[index];
    voice->envelope = &synth->envelopes[voice->region->envelopeIndex];
    voice->sample = &synth->samples[voice->region->sampleIndex];
    voice->adpcm = &synth->adpcms[voice->sample->adpcmIndex];
    return TRUE;
}

static inline void NoteOff(HBMSYNSYNTH* synth, u8 channel, u8 key) {
    HBMSYNVOICE* voice = synth->voices[channel][key];

    if (voice != NULL) {
        __HBMSYNSetVoiceToRelease(voice);
        synth->voices[channel][key] = NULL;
    }
}

void __HBMSYNNoteOn(HBMSYNSYNTH* synth, u8 channel, u8 key, u8 velocity) {
    AXVPB* axvpb;
    s32 index;
    HBMSYNVOICE* voice;

    if (velocity != 0) {
        if (synth->voices[channel][key] != NULL) {
            __HBMSYNSetVoiceToRelease(synth->voices[channel][key]);
            synth->voices[channel][key] = NULL;
        }

        axvpb = AXAcquireVoice(AX_PRIORITY_MAX, __HBMSYNClearVoiceReferences,
                               (u32)synth);
        if (axvpb == NULL) {
            return;
        }

        index = HBMAllocIndex(axvpb->index);
        if (index >= 0) {
            voice = &__HBMSYNVoice[index];
            voice->axvpb = axvpb;
            voice->synth = synth;
            voice->channel = channel;
            voice->key = key;
            voice->velocity = velocity;

            if (SetupVoiceWave(synth, voice)) {
                synth->voices[channel][key] = voice;
                synth->activeVoices++;

                __HBMSYNSetupPitch(voice);
                __HBMSYNSetupVolume(voice);
                __HBMSYNSetupPan(voice);
                __HBMSYNSetupVolumeEnvelope(voice);

                {
                    s32 fader = __HBMSYNGetVoiceFader(voice);
                    s32 input = __HBMSYNGetVoiceInput(voice);

                    HBMMIXInitChannel(axvpb, input,
                                      GetChannelAuxA(synth, channel),
                                      synth->pan[channel], fader);
                }

                __HBMSYNSetupSample(voice);
                __HBMSYNSetupSrc(voice);

                axvpb->pb.state = AX_VOICE_RUN;
                axvpb->sync |= AX_PBSYNC_STATE;
            } else {
                voice->synth = NULL;
                HBMMIXReleaseChannel(axvpb);
                HBMFreeIndex(index);
                AXFreeVoice(axvpb);
            }
        } else {
            AXFreeVoice(axvpb);
        }
    } else {
        NoteOff(synth, channel, key);
    }
}

void __HBMSYNMidiIn(HBMSYNSYNTH* synth, u8* message) {
    u8 data = message[1];
    u8 channel = message[0] & 0xF;
    u8 status = message[0] >> 4;

    switch (status) {
    case MIDI_NOTE_OFF:
        NoteOff(synth, channel, data);
        break;
    case MIDI_NOTE_ON:
        __HBMSYNNoteOn(synth, channel, data, message[2]);
        break;
    case MIDI_CONTROL_CHANGE: {
        u8 value = message[2];

        switch (data) {
        case MIDI_CC_VOLUME:
            synth->volume[channel] = GetControllerAttenuation(value);
            break;
        case MIDI_CC_PAN:
            synth->pan[channel] = value;
            break;
        case MIDI_CC_EFFECTS_1:
            synth->auxA[channel] = GetControllerAttenuation(value);
            break;
        }
        break;
    }
    case MIDI_PROGRAM_CHANGE:
        synth->program[channel] = synth->programs[data];
        break;
    }
}

void __HBMSYNRunInputBufferEvents(HBMSYNSYNTH* synth) {
    u8* message = synth->midiBuffer[0];

    while (synth->midiCount > 0) {
        __HBMSYNMidiIn(synth, message);
        message += 3;
        synth->midiCount--;
    }

    synth->midiWritePtr = synth->midiBuffer[0];
}
