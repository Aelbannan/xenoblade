// Synthesizer of the home button menu: volume envelope of a voice.

#include <revolution/AX.h>
#include <revolution/hbm/HBMSYN.h>

#include <math.h>

#define MSEC_PER_FRAME 3

// Attenuation in 16.16 tenths of a decibel
#define ATTENUATION_MIN (-960 << 16)
#define ATTENUATION_SILENT (-720 << 16)

#define ATTACK_CURVE_SIZE 100

// Milliseconds of an envelope time in 16.16 time cents, with an optional part
// that grows with the key or the velocity.
static s32 GetEnvelopeTime(s32 time, s32 scale, u8 value) {
    if (time == HBMSYN_TIME_NONE) {
        return 0;
    }

    if (scale == HBMSYN_TIME_NONE) {
        f32 seconds = (f32)pow(2.0, (f32)time / 78643200.0f);
        return (s32)(1000.0f * seconds);
    } else {
        f32 seconds = (f32)pow(
            2.0, ((f32)time + (f32)scale * __HBMSYNn128[value]) / 78642000.0f);
        return (s32)(1000.0f * seconds);
    }
}

void __HBMSYNSetupVolumeEnvelope(HBMSYNVOICE* voice) {
    HBMSYNENVELOPE* envelope = voice->envelope;
    s32 frames;

    if (envelope->attack == HBMSYN_TIME_NONE) {
        voice->volumeState = HBMSYN_VOLUME_DECAY;
        voice->volumeEnvelope = 0;
        if (envelope->decay == HBMSYN_TIME_NONE) {
            voice->volumeState = HBMSYN_VOLUME_SUSTAIN;
            voice->volumeEnvelope = envelope->sustain;
        }
    } else {
        frames = GetEnvelopeTime(envelope->attack, envelope->velToAttack,
                                 voice->velocity) / MSEC_PER_FRAME;
        if (frames != 0) {
            voice->attackPosition = 0;
            voice->attackStep = (ATTACK_CURVE_SIZE << 16) / frames;
            voice->volumeEnvelope = ATTENUATION_MIN;
            voice->volumeState = HBMSYN_VOLUME_ATTACK;
        } else {
            voice->attackPosition = 0;
            voice->attackStep = ATTACK_CURVE_SIZE << 16;
            voice->volumeEnvelope = ATTENUATION_MIN;
            voice->volumeState = HBMSYN_VOLUME_ATTACK;
        }
    }

    if (voice->volumeState < HBMSYN_VOLUME_SUSTAIN) {
        envelope = voice->envelope;
        frames = GetEnvelopeTime(envelope->decay, envelope->keyToDecay,
                                 voice->key) / MSEC_PER_FRAME;
        if (frames != 0) {
            voice->decayStep = ATTENUATION_MIN / frames;
        } else {
            voice->decayStep = ATTENUATION_MIN;
        }
    }

    voice->sustain = voice->envelope->sustain;
    voice->releaseStep = voice->envelope->release;
}

void __HBMSYNRunVolumeEnvelope(HBMSYNVOICE* voice) {
    switch (voice->volumeState) {
    case HBMSYN_VOLUME_ATTACK:
        voice->attackPosition += voice->attackStep;
        if (voice->attackPosition >= (ATTACK_CURVE_SIZE - 1) << 16) {
            voice->volumeEnvelope = 0;
        } else {
            voice->volumeEnvelope =
                __HBMSYNAttackAttnTable[voice->attackPosition >> 16];
        }
        if (voice->volumeEnvelope == 0) {
            voice->volumeState = HBMSYN_VOLUME_DECAY;
        }
        break;
    case HBMSYN_VOLUME_DECAY:
        voice->volumeEnvelope += voice->decayStep;
        if (voice->volumeEnvelope <= voice->sustain) {
            voice->volumeEnvelope = voice->sustain;
            voice->volumeState = HBMSYN_VOLUME_SUSTAIN;
        }
        if (voice->volumeEnvelope <= ATTENUATION_SILENT) {
            voice->volumeState = HBMSYN_VOLUME_END;
            voice->synth->voices[voice->channel][voice->key] = NULL;
        }
        break;
    case HBMSYN_VOLUME_RELEASE:
        if (voice->volumeEnvelope <= ATTENUATION_SILENT) {
            voice->volumeState = HBMSYN_VOLUME_END;
        } else {
            voice->volumeEnvelope += voice->releaseStep;
        }
        break;
    }
}
