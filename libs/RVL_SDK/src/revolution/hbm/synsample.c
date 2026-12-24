// Synthesizer of the home button menu: sample data of a voice.

#include <revolution/AX.h>
#include <revolution/hbm/HBMSYN.h>

#define NIBBLES_PER_FRAME 16
#define SAMPLES_PER_FRAME 14
#define FRAME_HEADER_NIBBLES 2

// Gain of the PCM formats, which use no coefficients
#define PCM16_GAIN 0x0800
#define PCM8_GAIN 0x0100

// Covered by AX_PBSYNC_ADDR
#define ADDR_FIELDS_SYNC                                                       \
    (AX_PBSYNC_LOOP_FLAG | AX_PBSYNC_LOOP_ADDR | AX_PBSYNC_END_ADDR |          \
     AX_PBSYNC_CURR_ADDR)

// The halfword pairs of the parameter block are written as words.
#define WORD(field) (*(u32*)&(field))

// Address of a sample, in nibbles
static u32 __HBMSYNGetNibbleAddress(u32 sample) {
    u32 const samples = sample;
    u32 frames = samples / SAMPLES_PER_FRAME;
    u32 samplesLeft = samples % SAMPLES_PER_FRAME;

    return FRAME_HEADER_NIBBLES + frames * NIBBLES_PER_FRAME + samplesLeft;
}

void __HBMSYNSetupAdpcm(HBMSYNVOICE* voice) {
    HBMSYNREGION* region = voice->region;
    AXVPB* axvpb = voice->axvpb;

    if (region->loopStart + region->loopLength != 0) {
        voice->loop = TRUE;

        u32 loopStart = region->loopStart;
        u32 loopLength = region->loopLength;
        u32 base = voice->synth->adpcmBase + voice->sample->offset;
        HBMSYNADPCM* adpcm = voice->adpcm;
        u32 endAddress =
            base + __HBMSYNGetNibbleAddress(loopStart + loopLength - 1);
        u32 loopAddress = base + __HBMSYNGetNibbleAddress(loopStart);

        WORD(axvpb->pb.addr.loopFlag) = TRUE << 16 | AX_SAMPLE_FORMAT_DSP_ADPCM;
        WORD(axvpb->pb.addr.loopAddressHi) = loopAddress;
        WORD(axvpb->pb.addr.endAddressHi) = endAddress;
        WORD(axvpb->pb.addr.currentAddressHi) = base + FRAME_HEADER_NIBBLES;

        WORD(axvpb->pb.adpcm.a[0][0]) = WORD(adpcm->adpcm.a[0][0]);
        WORD(axvpb->pb.adpcm.a[1][0]) = WORD(adpcm->adpcm.a[1][0]);
        WORD(axvpb->pb.adpcm.a[2][0]) = WORD(adpcm->adpcm.a[2][0]);
        WORD(axvpb->pb.adpcm.a[3][0]) = WORD(adpcm->adpcm.a[3][0]);
        WORD(axvpb->pb.adpcm.a[4][0]) = WORD(adpcm->adpcm.a[4][0]);
        WORD(axvpb->pb.adpcm.a[5][0]) = WORD(adpcm->adpcm.a[5][0]);
        WORD(axvpb->pb.adpcm.a[6][0]) = WORD(adpcm->adpcm.a[6][0]);
        WORD(axvpb->pb.adpcm.a[7][0]) = WORD(adpcm->adpcm.a[7][0]);
        WORD(axvpb->pb.adpcm.gain) = WORD(adpcm->adpcm.gain);
        WORD(axvpb->pb.adpcm.yn1) = WORD(adpcm->adpcm.yn1);
        axvpb->pb.adpcmLoop.loop_pred_scale = adpcm->loop.loop_pred_scale;
        axvpb->pb.adpcmLoop.loop_yn1 = adpcm->loop.loop_yn1;
        axvpb->pb.adpcmLoop.loop_yn2 = adpcm->loop.loop_yn2;

        axvpb->sync &= ~ADDR_FIELDS_SYNC;
        axvpb->sync |=
            AX_PBSYNC_ADDR | AX_PBSYNC_ADPCM | AX_PBSYNC_ADPCM_LOOP;
    } else {
        voice->loop = FALSE;

        HBMSYNADPCM* adpcm = voice->adpcm;
        u32 length = voice->sample->length;
        u32 base = voice->synth->adpcmBase + voice->sample->offset;

        WORD(axvpb->pb.addr.loopFlag) = AX_SAMPLE_FORMAT_DSP_ADPCM;
        WORD(axvpb->pb.addr.loopAddressHi) = base;
        WORD(axvpb->pb.addr.endAddressHi) = base + __HBMSYNGetNibbleAddress(length - 1);
        WORD(axvpb->pb.addr.currentAddressHi) = base + FRAME_HEADER_NIBBLES;

        WORD(axvpb->pb.adpcm.a[0][0]) = WORD(adpcm->adpcm.a[0][0]);
        WORD(axvpb->pb.adpcm.a[1][0]) = WORD(adpcm->adpcm.a[1][0]);
        WORD(axvpb->pb.adpcm.a[2][0]) = WORD(adpcm->adpcm.a[2][0]);
        WORD(axvpb->pb.adpcm.a[3][0]) = WORD(adpcm->adpcm.a[3][0]);
        WORD(axvpb->pb.adpcm.a[4][0]) = WORD(adpcm->adpcm.a[4][0]);
        WORD(axvpb->pb.adpcm.a[5][0]) = WORD(adpcm->adpcm.a[5][0]);
        WORD(axvpb->pb.adpcm.a[6][0]) = WORD(adpcm->adpcm.a[6][0]);
        WORD(axvpb->pb.adpcm.a[7][0]) = WORD(adpcm->adpcm.a[7][0]);
        WORD(axvpb->pb.adpcm.gain) = WORD(adpcm->adpcm.gain);
        WORD(axvpb->pb.adpcm.yn1) = WORD(adpcm->adpcm.yn1);

        axvpb->sync &= ~ADDR_FIELDS_SYNC;
        axvpb->sync |= AX_PBSYNC_ADDR | AX_PBSYNC_ADPCM;
    }
}

void __HBMSYNSetupPcm16(HBMSYNVOICE* voice) {
    HBMSYNREGION* region = voice->region;
    AXVPB* axvpb = voice->axvpb;

    if (region->loopStart + region->loopLength != 0) {
        u32 base;
        u32 loopAddress;
        u32 endAddress;

        voice->loop = TRUE;

        base = voice->synth->pcm16Base + voice->sample->offset;
        loopAddress = base + region->loopStart;
        endAddress = loopAddress + region->loopLength - 1;

        WORD(axvpb->pb.addr.loopFlag) = TRUE << 16 | AX_SAMPLE_FORMAT_PCM_S16;
        WORD(axvpb->pb.addr.loopAddressHi) = loopAddress;
        WORD(axvpb->pb.addr.endAddressHi) = endAddress;
        WORD(axvpb->pb.addr.currentAddressHi) = base;

        WORD(axvpb->pb.adpcm.a[0][0]) = 0;
        WORD(axvpb->pb.adpcm.a[1][0]) = 0;
        WORD(axvpb->pb.adpcm.a[2][0]) = 0;
        WORD(axvpb->pb.adpcm.a[3][0]) = 0;
        WORD(axvpb->pb.adpcm.a[4][0]) = 0;
        WORD(axvpb->pb.adpcm.a[5][0]) = 0;
        WORD(axvpb->pb.adpcm.a[6][0]) = 0;
        WORD(axvpb->pb.adpcm.a[7][0]) = 0;
        WORD(axvpb->pb.adpcm.gain) = PCM16_GAIN << 16;
        WORD(axvpb->pb.adpcm.yn1) = 0;
    } else {
        u32 base;
        u32 endAddress;

        voice->loop = FALSE;

        base = voice->synth->pcm16Base + voice->sample->offset;
        endAddress = base + voice->sample->length - 1;

        WORD(axvpb->pb.addr.loopFlag) = AX_SAMPLE_FORMAT_PCM_S16;
        WORD(axvpb->pb.addr.loopAddressHi) = base;
        WORD(axvpb->pb.addr.endAddressHi) = endAddress;
        WORD(axvpb->pb.addr.currentAddressHi) = base;

        WORD(axvpb->pb.adpcm.a[0][0]) = 0;
        WORD(axvpb->pb.adpcm.a[1][0]) = 0;
        WORD(axvpb->pb.adpcm.a[2][0]) = 0;
        WORD(axvpb->pb.adpcm.a[3][0]) = 0;
        WORD(axvpb->pb.adpcm.a[4][0]) = 0;
        WORD(axvpb->pb.adpcm.a[5][0]) = 0;
        WORD(axvpb->pb.adpcm.a[6][0]) = 0;
        WORD(axvpb->pb.adpcm.a[7][0]) = 0;
        WORD(axvpb->pb.adpcm.gain) = PCM16_GAIN << 16;
        WORD(axvpb->pb.adpcm.yn1) = 0;
    }

    axvpb->sync &= ~ADDR_FIELDS_SYNC;
    axvpb->sync |= AX_PBSYNC_ADDR | AX_PBSYNC_ADPCM;
}

void __HBMSYNSetupPcm8(HBMSYNVOICE* voice) {
    HBMSYNREGION* region = voice->region;
    AXVPB* axvpb = voice->axvpb;

    if (region->loopStart + region->loopLength != 0) {
        u32 base;
        u32 loopAddress;
        u32 endAddress;

        voice->loop = TRUE;

        base = voice->synth->pcm8Base + voice->sample->offset;
        loopAddress = base + region->loopStart;
        endAddress = loopAddress + region->loopLength - 1;

        WORD(axvpb->pb.addr.loopFlag) = TRUE << 16 | AX_SAMPLE_FORMAT_PCM_S8;
        WORD(axvpb->pb.addr.loopAddressHi) = loopAddress;
        WORD(axvpb->pb.addr.endAddressHi) = endAddress;
        WORD(axvpb->pb.addr.currentAddressHi) = base;

        WORD(axvpb->pb.adpcm.a[0][0]) = 0;
        WORD(axvpb->pb.adpcm.a[1][0]) = 0;
        WORD(axvpb->pb.adpcm.a[2][0]) = 0;
        WORD(axvpb->pb.adpcm.a[3][0]) = 0;
        WORD(axvpb->pb.adpcm.a[4][0]) = 0;
        WORD(axvpb->pb.adpcm.a[5][0]) = 0;
        WORD(axvpb->pb.adpcm.a[6][0]) = 0;
        WORD(axvpb->pb.adpcm.a[7][0]) = 0;
        WORD(axvpb->pb.adpcm.gain) = PCM8_GAIN << 16;
        WORD(axvpb->pb.adpcm.yn1) = 0;
    } else {
        u32 base;
        u32 endAddress;

        voice->loop = FALSE;

        base = voice->synth->pcm8Base + voice->sample->offset;
        endAddress = base + voice->sample->length - 1;

        WORD(axvpb->pb.addr.loopFlag) = AX_SAMPLE_FORMAT_PCM_S8;
        WORD(axvpb->pb.addr.loopAddressHi) = base;
        WORD(axvpb->pb.addr.endAddressHi) = endAddress;
        WORD(axvpb->pb.addr.currentAddressHi) = base;

        WORD(axvpb->pb.adpcm.a[0][0]) = 0;
        WORD(axvpb->pb.adpcm.a[1][0]) = 0;
        WORD(axvpb->pb.adpcm.a[2][0]) = 0;
        WORD(axvpb->pb.adpcm.a[3][0]) = 0;
        WORD(axvpb->pb.adpcm.a[4][0]) = 0;
        WORD(axvpb->pb.adpcm.a[5][0]) = 0;
        WORD(axvpb->pb.adpcm.a[6][0]) = 0;
        WORD(axvpb->pb.adpcm.a[7][0]) = 0;
        WORD(axvpb->pb.adpcm.gain) = PCM8_GAIN << 16;
        WORD(axvpb->pb.adpcm.yn1) = 0;
    }

    axvpb->sync &= ~ADDR_FIELDS_SYNC;
    axvpb->sync |= AX_PBSYNC_ADDR | AX_PBSYNC_ADPCM;
}

void __HBMSYNSetupSample(HBMSYNVOICE* voice) {
    switch (voice->sample->format) {
    case HBMSYN_FORMAT_ADPCM:
        __HBMSYNSetupAdpcm(voice);
        break;
    case HBMSYN_FORMAT_PCM16:
        __HBMSYNSetupPcm16(voice);
        break;
    case HBMSYN_FORMAT_PCM8:
        __HBMSYNSetupPcm8(voice);
        break;
    }
}
