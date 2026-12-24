// Synthesizer of the home button menu: end of a voice.

#include <revolution/AX.h>
#include <revolution/hbm/HBMMIX.h>
#include <revolution/hbm/HBMSYN.h>

static inline void RemoveFromKey(HBMSYNSYNTH* synth, HBMSYNVOICE* voice) {
    HBMSYNVOICE** slot = &synth->voices[voice->channel][voice->key];

    if (*slot == voice) {
        *slot = NULL;
    }
}

// AXVoiceCallback: AX took the voice away.
void __HBMSYNClearVoiceReferences(void* vpb) {
    AXVPB* axvpb = (AXVPB*)vpb;
    HBMSYNSYNTH* synth = (HBMSYNSYNTH*)axvpb->userContext;
    HBMSYNVOICE* voice;
    s32 index;

    index = HBMGetIndex(axvpb->index);
    HBMFreeIndex(index);
    voice = &__HBMSYNVoice[index];
    HBMMIXReleaseChannel(axvpb);
    RemoveFromKey(synth, voice);
    voice->synth = NULL;
    synth->activeVoices--;
}

void __HBMSYNSetVoiceToRelease(HBMSYNVOICE* voice) {
    voice->volumeState = HBMSYN_VOLUME_RELEASE;
}

void __HBMSYNServiceVoice(u32 index) {
    HBMSYNVOICE* voice = &__HBMSYNVoice[index];
    HBMSYNSYNTH* synth = voice->synth;

    if (synth == NULL) {
        return;
    }

    if (!voice->loop && voice->axvpb->pb.state == AX_VOICE_STOP) {
        RemoveFromKey(synth, voice);
        voice->volumeState = HBMSYN_VOLUME_END;
    }

    __HBMSYNRunVolumeEnvelope(voice);

    if (voice->volumeState == HBMSYN_VOLUME_END) {
        voice->synth = NULL;
        HBMMIXReleaseChannel(voice->axvpb);
        HBMFreeIndexByKey(voice->axvpb->index);
        AXFreeVoice(voice->axvpb);
        synth->activeVoices--;
    } else {
        __HBMSYNUpdateMix(voice);
        __HBMSYNUpdateSrc(voice);
    }
}
