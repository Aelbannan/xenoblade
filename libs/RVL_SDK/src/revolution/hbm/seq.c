// MIDI sequencer of the home button menu.

#include <revolution/AX.h>
#include <revolution/OS.h>
#include <revolution/hbm/HBMSEQ.h>

#define FOURCC_MTRK 0x4D54726B

#define MIDI_STATUS 0x80
#define MIDI_CONTROL_CHANGE 0xB0
#define MIDI_SYSEX 0xF0
#define MIDI_SYSEX_CONTINUED 0xF7
#define MIDI_META 0xFF

#define MIDI_META_END_OF_TRACK 0x2F
#define MIDI_META_TEMPO 0x51

#define MIDI_CC_ALL_NOTES_OFF 123

#define SAMPLES_PER_AUDIO_FRAME 96.0f
#define DEFAULT_BEATS_PER_SECOND 2.0f

#define MIDI_HEADER_DATA_SIZE 6
#define MIDI_HEADER_SIZE (sizeof(HBMMIDICHUNK) + MIDI_HEADER_DATA_SIZE)

typedef struct HBMMIDICHUNK {
    u32 id;     // at 0x0
    u32 length; // at 0x4, of the data after this header
} HBMMIDICHUNK;

typedef struct HBMMIDIHEADER {
    HBMMIDICHUNK chunk; // at 0x0, 'MThd'
    u16 format;         // at 0x8
    u16 numTracks;      // at 0xA
    s16 ticksPerBeat;   // at 0xC
} HBMMIDIHEADER;

// Data bytes of each MIDI message, starting at status 0x80
u8 __HBMSEQMidiEventLength[128] = {
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    0, 0, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

HBMSEQSEQUENCE* __HBMSEQSequenceList;
static u32 __init;

void __HBMSEQInitTracks(HBMSEQSEQUENCE* seq, u8* data, int count) {
    HBMSEQTRACK* track = &seq->tracks[0];
    u8* p = data;

    while (count != 0) {
        while (TRUE) {
            u32 id = ((HBMMIDICHUNK*)p)->id;
            u32 length = ((HBMMIDICHUNK*)p)->length;

            p += sizeof(HBMMIDICHUNK);

            if (id == FOURCC_MTRK) {
                track->seq = seq;
                track->start = p;
                track->end = p + length;
                track->cur = p;
                track->defaultTicksPerFrame =
                    (u32)(65536.0f *
                          (96.0f / (16000.0f / (f32)seq->ticksPerBeat)));
                p += length;
                track->state = HBMSEQ_STATE_STOPPED;
                break;
            } else {
                p += length;
            }
        }
        count--;
        track++;
    }
}

void __HBMSEQReadHeader(HBMSEQSEQUENCE* seq, u8* data) {
    HBMMIDIHEADER* header = (HBMMIDIHEADER*)data;
    u8* tracks = data + MIDI_HEADER_SIZE;
    u32 length = header->chunk.length;
    u32 format = header->format;
    u16 numTracks = header->numTracks;

    tracks += length - MIDI_HEADER_DATA_SIZE;
    seq->numTracks = numTracks;
    seq->ticksPerBeat = header->ticksPerBeat;

    switch (format) {
    case 0:
        seq->numTracks = 1;
        __HBMSEQInitTracks(seq, tracks, 1);
        break;
    case 1:
        __HBMSEQInitTracks(seq, tracks, numTracks);
        break;
    }

    seq->activeTracks = seq->numTracks;
}

void HBMSEQInit(void) {
    if (__init) {
        return;
    }

    __HBMSEQSequenceList = NULL;
    __init = TRUE;
}

void HBMSEQQuit(void) {
    __HBMSEQSequenceList = NULL;
    __init = FALSE;
}

static inline u32 ReadVarLength(HBMSEQTRACK* track) {
    u8 byte = *track->cur;
    u32 length = byte & 0x7F;

    while (byte & 0x80) {
        track->cur++;
        byte = *track->cur;
        length = (length << 7) + (byte & 0x7F);
    }
    track->cur++;

    return length;
}

static inline void EndTrack(HBMSEQTRACK* track) {
    HBMSEQSEQUENCE* seq = track->seq;

    seq->activeTracks--;
    track->state = HBMSEQ_STATE_STOPPED;
    if (seq->activeTracks == 0) {
        seq->finished = TRUE;
    }
}

static inline void SetTempo(HBMSEQTRACK* track) {
    HBMSEQSEQUENCE* seq;
    u32 usecPerBeat;

    ReadVarLength(track);

    usecPerBeat = *track->cur;
    track->cur++;
    usecPerBeat = (usecPerBeat << 8) + *track->cur;
    track->cur++;
    usecPerBeat = (usecPerBeat << 8) + *track->cur;
    track->cur++;

    seq = track->seq;
    track->tempo = 1000000.0f / (f32)usecPerBeat;
    track->ticksPerFrame =
        (u32)(65536.0f * (96.0f / (((f32)AX_SAMPLE_RATE / track->tempo) /
                                   (f32)seq->ticksPerBeat)));
}

static inline void SkipEvent(HBMSEQTRACK* track) {
    u32 length = ReadVarLength(track);
    track->cur += length;
}

static inline void RunMetaEvent(HBMSEQTRACK* track) {
    u8 type = *track->cur;
    track->cur++;

    switch (type) {
    case MIDI_META_END_OF_TRACK:
        EndTrack(track);
        break;
    case MIDI_META_TEMPO:
        SetTempo(track);
        break;
    default:
        SkipEvent(track);
        break;
    }
}

static inline void RunMidiMessage(HBMSEQSEQUENCE* seq, HBMSEQTRACK* track,
                           u8 status) {
    u8 message[3];

    u32 length;

    message[0] = status;
    length = __HBMSEQMidiEventLength[status - MIDI_STATUS];
    switch (length) {
    case 1:
        message[1] = *track->cur;
        track->cur++;
        break;
    case 2:
        message[1] = *track->cur;
        track->cur++;
        message[2] = *track->cur;
        track->cur++;
        break;
    }

    HBMSYNMidiInput(&seq->synth, message);
}

static inline void RunEvent(HBMSEQSEQUENCE* seq, HBMSEQTRACK* track) {
    u8 status = *track->cur;

    if (status >= MIDI_STATUS) {
        track->runningStatus = status;
        track->cur++;
    }
    status = track->runningStatus;

    switch (status) {
    case MIDI_SYSEX:
    case MIDI_SYSEX_CONTINUED:
        SkipEvent(track);
        break;
    case MIDI_META:
        RunMetaEvent(track);
        break;
    default:
        RunMidiMessage(seq, track, status);
        break;
    }

    if (track->cur >= track->end) {
        EndTrack(track);
    }
}

void HBMSEQRunAudioFrame(void) {
    HBMSEQSEQUENCE* seq = __HBMSEQSequenceList;
    u32 i;
    u32 ticks;

    if (!__init) {
        return;
    }

    while (seq != NULL) {
        if (seq->state == HBMSEQ_STATE_PLAYING ||
            seq->state == HBMSEQ_STATE_LOOPING) {
            for (i = 0; i < seq->numTracks; i++) {
                HBMSEQTRACK* track = &seq->tracks[i];

                if (track->state == HBMSEQ_STATE_PLAYING ||
                    track->state == HBMSEQ_STATE_LOOPING) {
                    ticks = track->ticksPerFrame;

                    if (track->delay > ticks) {
                        track->delay -= ticks;
                        continue;
                    }

                    while (ticks >= track->delay) {
                        ticks -= track->delay;
                        RunEvent(seq, track);
                        if (track->state == HBMSEQ_STATE_STOPPED) {
                            break;
                        }
                        track->delay = ReadVarLength(track) << 16;
                    }

                    track->delay -= ticks;
                }
            }
        }

        if (seq->finished) {
            if (seq->state == HBMSEQ_STATE_LOOPING) {
                HBMSEQSetState(seq, HBMSEQ_STATE_STOPPED);
                HBMSEQSetState(seq, HBMSEQ_STATE_LOOPING);
            } else {
                HBMSEQSetState(seq, HBMSEQ_STATE_STOPPED);
            }
        }

        seq = seq->next;
    }
}

static inline void AddToList(HBMSEQSEQUENCE* seq) {
    BOOL enabled = OSDisableInterrupts();

    if (__HBMSEQSequenceList != NULL) {
        seq->next = __HBMSEQSequenceList;
    } else {
        seq->next = NULL;
    }
    __HBMSEQSequenceList = seq;

    OSRestoreInterrupts(enabled);
}

void HBMSEQAddSequence(HBMSEQSEQUENCE* seq, u8* midi, void* wavetable,
                       void* samples, u32 unused) {
    HBMSYNInitSynth(&seq->synth, wavetable, samples, unused);
    seq->state = HBMSEQ_STATE_STOPPED;
    __HBMSEQReadHeader(seq, midi);
    AddToList(seq);
}

void HBMSEQRemoveSequence(HBMSEQSEQUENCE* seq) {
    HBMSEQSEQUENCE* next;
    HBMSEQSEQUENCE* it;
    BOOL enabled = OSDisableInterrupts();

    it = __HBMSEQSequenceList;
    __HBMSEQSequenceList = NULL;
    while (it != NULL) {
        next = it->next;
        if (it != seq) {
            AddToList(it);
        }
        it = next;
    }

    OSRestoreInterrupts(enabled);
    HBMSYNQuitSynth(&seq->synth);
}

void HBMSEQSetState(HBMSEQSEQUENCE* seq, u32 state) {
    switch (state) {
    case HBMSEQ_STATE_PLAYING:
    case HBMSEQ_STATE_LOOPING:
        if (seq->state == HBMSEQ_STATE_STOPPED) {
            u32 length;
            HBMSEQTRACK* track;
            u8 byte;
            BOOL enabled;
            int i;

            enabled = OSDisableInterrupts();
            track = &seq->tracks[0];
            for (i = 0; i < seq->numTracks; i++) {
                track->cur = track->start;
                track->ticksPerFrame = track->defaultTicksPerFrame;

                byte = *track->cur;
                length = byte & 0x7F;
                while (byte & 0x80) {
                    track->cur++;
                    byte = *track->cur;
                    length = (length << 7) + (byte & 0x7F);
                }
                track->cur++;

                track->delay = length << 16;
                track->state = HBMSEQ_STATE_PLAYING;
                track++;
            }

            seq->activeTracks = seq->numTracks;
            OSRestoreInterrupts(enabled);
        }
        seq->finished = FALSE;
        break;
    case HBMSEQ_STATE_STOPPED:
    case HBMSEQ_STATE_PAUSED: {
        u8 message[3];
        int i;

        for (i = 0; i < HBMSYN_MAX_CHANNELS; i++) {
            BOOL enabled = OSDisableInterrupts();

            message[0] = MIDI_CONTROL_CHANGE | i;
            message[1] = MIDI_CC_ALL_NOTES_OFF;
            message[2] = 0;
            HBMSYNMidiInput(&seq->synth, message);

            OSRestoreInterrupts(enabled);
        }
        break;
    }
    }

    seq->state = state;
}

u32 HBMSEQGetState(HBMSEQSEQUENCE* seq) {
    return seq->state;
}

void HBMSEQSetVolume(HBMSEQSEQUENCE* seq, s32 volume) {
    HBMSYNSetMasterVolume(&seq->synth, volume);
}
