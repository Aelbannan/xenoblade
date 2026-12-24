// Sound playback of the home button menu: a list of MIDI sequences, run by its
// own thread once per audio frame.

#include <math.h>

#include <revolution/AI.h>
#include <revolution/AX.h>
#include <revolution/OS.h>
#include <revolution/arc/arc.h>
#include <revolution/hbm/HBMAxSound.hpp>
#include <revolution/hbm/HBMMIX.h>
#include <revolution/hbm/HBMSEQ.h>
#include <revolution/hbm/HBMSYN.h>
#include <revolution/hbm/HBMTypes.h>

// Missing in math.h
extern "C" double log10(double);

// Messages of the sound thread
#define MSG_AUDIO_FRAME reinterpret_cast<OSMessage>(1)
#define MSG_QUIT reinterpret_cast<OSMessage>(8)

// The sounds of the moving cursor have players of their own.
#define NORMAL_PLAYERS 4
#define CURSOR_PLAYERS 3

// Limits of the volume, in tenths of a decibel
#define VOLUME_MIN -904
#define VOLUME_MAX 60

namespace {

// A sequence that can be linked into the list of playing sequences.
struct Player {
    HBMSEQSEQUENCE seq; // at 0x0
    u8 inUse;           // at 0x2E1C
    Player* next;       // at 0x2E20
    Player* prev;       // at 0x2E24
    s32 seqId;          // at 0x2E28
};                      // size 0x2E2C

// Playing sequences, oldest first
struct PlayerList {
    Player* first; // at 0x0
    Player* last;  // at 0x4
};

struct HBMWork {
    Player players[NORMAL_PLAYERS + CURSOR_PLAYERS]; // at 0x0
    PlayerList normal;         // at 0x14334
    PlayerList cursor;         // at 0x1433C
    u8 field_0x14344[4];
    AXOutCallback prevFrameCb; // at 0x14348
    ARCHandle archive;         // at 0x1434C
    OSThread thread;           // at 0x14368
    OSMessageQueue msgQueue;   // at 0x14680
    OSMessage msgBuffer[4];    // at 0x146A0
    u8* stack;                 // at 0x146B0
    u8* wavetable;             // at 0x146B4
    u8* samples;               // at 0x146B8
};

HBMWork* sWork;

// Indexed by HBMSound
extern "C" const char* SOUND_FILENAME[] = {
    "midi\\00_home_button.mid",
    "midi\\01_return_app.mid",
    "midi\\02_goto_menu.mid",
    "midi\\03_reset_app.mid",
    "midi\\04_focus.mid",
    "midi\\05_select.mid",
    "midi\\06_cancel.mid",
    "midi\\07_open_controller.mid",
    "midi\\08_close_controller.mid",
    "midi\\09_volume_plus.mid",
    "midi\\10_volume_minus.mid",
    "midi\\11_volume_plus_limit.mid",
    "midi\\12_volume_minus_limit.mid",
    "midi\\13_nothing_done.mid",
    "midi\\14_vibe_on.mid",
    "midi\\15_vibe_off.mid",
    "midi\\16_start_connect_window.mid",
    "midi\\17_connected1.mid",
    "midi\\18_connected2.mid",
    "midi\\19_connected3.mid",
    "midi\\20_connected4.mid",
    "midi\\21_end_connect_window.mid",
    "midi\\22_manual_open.mid",
    "midi\\23_manual_focus.mid",
    "midi\\24_manual_select.mid",
    "midi\\25_manual_scroll.mid",
    "midi\\26_manual_cancel.mid",
    "midi\\27_manual_return_app.mid",
};

static PlayerList* GetUsePlayerListFromSeqNum(int num)
{
    switch (num) {
    case HBM_SE_FOCUS:
    case HBM_SE_MANUAL_FOCUS:
    case HBM_SE_MANUAL_SCROLL:
        return &sWork->cursor;
    default:
        return &sWork->normal;
    }
}

static void StopSeq(Player* p)
{
    PlayerList* list = GetUsePlayerListFromSeqNum(p->seqId);

    HBMSEQSetState(&p->seq, HBMSEQ_STATE_STOPPED);
    HBMSEQRemoveSequence(&p->seq);
    p->inUse = 0;

    if (p->prev == NULL) {
        list->first = p->next;
    } else {
        p->prev->next = p->next;
    }

    if (p->next == NULL) {
        list->last = p->prev;
    } else {
        p->next->prev = p->prev;
    }

    p->next = NULL;
    p->prev = NULL;
}

Player* GetFreePlayer(int soundId) {
    Player* players;
    int count;
    Player* p;
    int i;

    if (soundId == HBM_SE_FOCUS || soundId == HBM_SE_MANUAL_FOCUS ||
        soundId == HBM_SE_MANUAL_SCROLL) {
        players = &sWork->players[NORMAL_PLAYERS];
        count = CURSOR_PLAYERS;
    } else {
        players = &sWork->players[0];
        count = NORMAL_PLAYERS;
    }

    p = NULL;
    for (i = 0; i < count; i++) {
        if (players[i].inUse == 0) {
            p = &players[i];
            p->inUse = 1;
            break;
        }
    }

    if (p == NULL) {
        PlayerList* list = GetUsePlayerListFromSeqNum(soundId);
        p = list->first;
        StopSeq(list->first);
        p->inUse = 1;
    }

    return p;
}

void AudioFrameCallback() {
    if (sWork != NULL) {
        OSSendMessage(&sWork->msgQueue, MSG_AUDIO_FRAME, 0);

        if (sWork->prevFrameCb != NULL) {
            sWork->prevFrameCb();
        }
    }
}

static void StopFinishedSeqs(PlayerList* list) {
    Player* p = list->first;
    while (p != NULL) {
        Player* p_next = p->next;
        if (p->inUse && HBMSEQGetState(&p->seq) == HBMSEQ_STATE_STOPPED && p->seq.synth.activeVoices == 0) {
            StopSeq(p);
        }
        p = p_next;
    }
}

void* AudioSoundThreadProc(void* /* arg */) {
    OSMessage msg = 0;

    while (true) {
        OSReceiveMessage(&sWork->msgQueue, &msg, OS_MSG_BLOCKING);

        if (msg == MSG_AUDIO_FRAME) {
            HBMSEQRunAudioFrame();
            HBMSYNRunAudioFrame();
            HBMMIXUpdateSettings();

            if (sWork != NULL) {
                StopFinishedSeqs(&sWork->normal);
                StopFinishedSeqs(&sWork->cursor);
            }
        } else if (msg == MSG_QUIT) {
            return NULL;
        }
    }
}

static const char WT_FILENAME[0x14] = "wt\\HomeButtonSe.wt";
static const char PCM_FILENAME[0x14] = "wt\\HomeButtonSe.pcm";

} // namespace

namespace homebutton {

void PlaySeq(int seqId) {
    ARCFileInfo fileInfo;
    u8* pData;

    if (ARCOpen(&sWork->archive, SOUND_FILENAME[seqId], &fileInfo) != 0) {
        pData = static_cast<u8*>(ARCGetStartAddrInMem(&fileInfo));
    } else {
        pData = NULL;
    }

    if (pData != NULL) {
        Player* player = GetFreePlayer(seqId);
        PlayerList* list;

        HBMSEQAddSequence(&player->seq, pData, sWork->wavetable, sWork->samples, 0);
        HBMSEQSetState(&player->seq, HBMSEQ_STATE_PLAYING);
        player->seqId = seqId;

        list = GetUsePlayerListFromSeqNum(seqId);

        if (list->last == NULL) {
            list->first = player;
            list->last = player;
            player->next = NULL;
            player->prev = NULL;
        } else {
            list->last->next = player;
            player->prev = list->last;
            player->next = NULL;
            list->last = player;
        }
    }
}

void InitAxSound(const void* pArchive, void* pWork, u32 workSize) {
    HBMWork* work;
    ARCFileInfo fileInfo;
    ARCFileInfo fileInfo2;
    u32 intr;
    int i;

    if (workSize < 0x18700) {
        return;
    }

    if (AICheckInit() == 0) {
        AIInit(NULL);
        AXInit();
    }

    HBMMIXInit();
    HBMSYNInit();
    HBMSEQInit();

    work = static_cast<HBMWork*>(pWork);

    for (i = 0; i < NORMAL_PLAYERS + CURSOR_PLAYERS; i++) {
        work->players[i].inUse = 0;
        work->players[i].next = NULL;
        work->players[i].prev = NULL;
    }

    work->wavetable = NULL;
    work->samples = NULL;
    work->stack = static_cast<u8*>(pWork) + 0x14700;
    work->normal.first = NULL;
    work->normal.last = NULL;
    work->cursor.first = NULL;
    work->cursor.last = NULL;
    work->prevFrameCb = NULL;

    if (ARCInitHandle(const_cast<void*>(pArchive), &work->archive) != 0) {
        if (ARCOpen(&work->archive, WT_FILENAME, &fileInfo) != 0) {
            work->wavetable = static_cast<u8*>(ARCGetStartAddrInMem(&fileInfo));
            if (ARCOpen(&work->archive, PCM_FILENAME, &fileInfo2) != 0) {
                work->samples = static_cast<u8*>(ARCGetStartAddrInMem(&fileInfo2));
                OSInitMessageQueue(&work->msgQueue, work->msgBuffer, 4);
                if (OSCreateThread(
                        &work->thread, AudioSoundThreadProc, NULL,
                        work->stack + workSize - 0x14700,
                        workSize - 0x14700, 4, 0) != 0) {
                    sWork = work;
                    OSResumeThread(&work->thread);
                    intr = OSDisableInterrupts();
                    work->prevFrameCb =
                        AXRegisterCallback(AudioFrameCallback);
                    OSRestoreInterrupts(intr);
                }
            }
        }
    }
}

void ShutdownAxSound() {
    if (sWork != NULL) {
        StopAllSeq();
        AXRegisterCallback(sWork->prevFrameCb);
        OSJamMessage(&sWork->msgQueue, MSG_QUIT,
                     OS_MSG_BLOCKING);
        OSJoinThread(&sWork->thread, NULL);
        HBMSEQQuit();
        HBMSYNQuit();
        HBMMIXQuit();
        sWork = NULL;
    }
}

void AxSoundMain() {}

void StopAllSeq() {
    if (sWork == NULL) {
        return;
    }

    {
        int i;

        for (i = 0; i < NORMAL_PLAYERS; i++) {
            Player* const p = &sWork->players[i];
            if (p->inUse) {
                StopSeq(p);
            }
        }
    }

    {
        int i;

        for (i = 0; i < CURSOR_PLAYERS; i++) {
            Player* const p = &sWork->players[NORMAL_PLAYERS] + i;
            if (p->inUse) {
                StopSeq(p);
            }
        }
    }
}

// Volume in tenths of a decibel
static int GetDecibel(float volume) {
    return (int)(10.0f * (20.0f * (float)log10((double)volume)));
}

void SetVolumeAllSeq(float volume) {
    int vol;

    if (sWork == NULL) {
        return;
    }

    if (volume <= 0.0f) {
        vol = VOLUME_MIN;
    } else {
        vol = GetDecibel(volume);
    }

    if (vol > VOLUME_MAX) {
        vol = VOLUME_MAX;
    }
    if (vol < VOLUME_MIN) {
        vol = VOLUME_MIN;
    }

    {
        int i;
        for (i = 0; i < NORMAL_PLAYERS; i++) {
            Player* players = &sWork->players[i];
            if (players->inUse) {
                HBMSEQSetVolume(&players->seq, vol);
            }
        }
    }
    {
        int i;
        for (i = 0; i < CURSOR_PLAYERS; i++) {
            Player* players = &sWork->players[NORMAL_PLAYERS] + i;
            if (players->inUse) {
                HBMSEQSetVolume(&players->seq, vol);
            }
        }
    }
}

void SetSoundMode(u32 mode) { HBMMIXSetSoundMode(mode); }

} // namespace homebutton
