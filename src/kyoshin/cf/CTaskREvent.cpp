#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include <types.h>
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include <string.h>
#include "kyoshin/cf/CTaskREvent.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/CInfoCf.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"
#include "kyoshin/cf/EvtSeqApi.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CTaskEnvironment.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceVICb.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"

// Clock keys of the shuffled event list: the time of day the event starts at
// (ms on the 24 h clock) and the frames taken to reach it, -1 terminated.
const s32 sEvtClockKeys00[] = {16000, 0, 19000, 360, 27000, 60, 30000, 360, -1, -1};
const s32 sEvtClockKeys01[] = {16000, 0, 17000, 360, -1, -1};
const s32 sEvtClockKeys02[] = {16000, 0, 19000, 450, 27000, 90, 30000, 300, -1, -1};
const s32 sEvtClockKeys03[] = {17000, 0, 19000, 390, 27000, 90, 30000, 300, -1, -1};
const s32 sEvtClockKeys04[] = {17000, 0, 19000, 330, 27000, 60, 30000, 300, -1, -1};
const s32 sEvtClockKeys05[] = {15000, 0, 19000, 480, 27000, 60, 30000, 240, -1, -1};
const s32 sEvtClockKeys06[] = {20000, 0, 21000, 480, 27000, 60, 30000, 240, -1, -1};
const s32 sEvtClockKeys07[] = {16000, 0, 17000, 300, 18805, 300, 20300, 300, -1, -1};
const s32 sEvtClockKeys08[] = {21000, 0, 22000, 60, -1, -1};
const s32 sEvtClockKeys09[] = {21000, 0, 22000, 60, -1, -1};
const s32 sEvtClockKeys10[] = {16000, 0, 19000, 360, 27000, 60, 30000, 360, -1, -1};
const s32 sEvtClockKeys11[] = {16000, 0, 17000, 360, -1, -1};
const s32 sEvtClockKeys12[] = {16000, 0, 19000, 360, 27000, 60, 30000, 360, -1, -1};
const s32 sEvtClockKeys13[] = {18000, 0, 18500, 300, 20000, 120, 27000, 30, 30000, 330, -1, -1};
const s32 sEvtClockKeys14[] = {16000, 0, 19000, 360, 27000, 60, 30000, 360, -1, -1};
const s32 sEvtClockKeys15[] = {16000, 0, 19000, 360, 27000, 60, 30000, 360, -1, -1};
const s32 sEvtClockKeys16[] = {16000, 0, 17000, 360, -1, -1};
const s32 sEvtClockKeys17[] = {5500, 0, 29500, 6500, -1, -1};

// Shuffled event list: clock keys and names, indexed through gEventShuffleOrder.
const s32* sEvtShuffleClockKeys[38] = {
    sEvtClockKeys17, sEvtClockKeys00, sEvtClockKeys17, sEvtClockKeys01,
    sEvtClockKeys17, sEvtClockKeys02, sEvtClockKeys17, sEvtClockKeys03,
    sEvtClockKeys17, sEvtClockKeys03, sEvtClockKeys17, sEvtClockKeys04,
    sEvtClockKeys17, sEvtClockKeys05, sEvtClockKeys17, sEvtClockKeys06,
    sEvtClockKeys17, sEvtClockKeys07, sEvtClockKeys17, sEvtClockKeys08,
    sEvtClockKeys17, sEvtClockKeys09, sEvtClockKeys17, sEvtClockKeys10,
    sEvtClockKeys17, sEvtClockKeys11, sEvtClockKeys17, sEvtClockKeys12,
    sEvtClockKeys17, sEvtClockKeys13, sEvtClockKeys17, sEvtClockKeys14,
    sEvtClockKeys17, sEvtClockKeys15, sEvtClockKeys17, sEvtClockKeys15,
    sEvtClockKeys17, sEvtClockKeys16,
};
const char* sEvtShuffleNames[38] = {
    "title0", "ma0101", "title0", "ma0201", "title0", "ma0301", "title0", "ma0401",
    "title0", "ma0402", "title0", "ma0501", "title0", "ma0601", "title0", "ma0701",
    "title0", "ma1001", "title0", "ma1101", "title0", "ma1201", "title0", "ma1301",
    "title0", "ma1401", "title0", "ma1501", "title0", "ma1601", "title0", "ma1701",
    "title0", "ma1901", "title0", "ma2001", "title0", "demo01",
};
u8 gEventShuffleOrder[38] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18,
    19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37,
};

// Every event name ("vs" + entry), and the 32 events that have a character table entry.
const char* sCTaskREventNameSuffixes[174] = {
    "01000000", "01040100", "01050100", "01090010", "01110100", "01140100", "01170100", "01180100",
    "01230100", "01240050", "01270100", "01290100", "02010100", "02100100", "02140100", "02160100",
    "02180100", "02190100", "02200100", "02220100", "02240100", "02250100", "02290150", "02300100",
    "03010100", "03060150", "03070150", "03100100", "03120100", "04010070", "04040010", "04060100",
    "04110120", "04130100", "04140100", "04150100", "05010100", "05030050", "05060100", "05110100",
    "05130100", "05150100", "05170100", "05200100", "05210100", "06030100", "06050050", "06060100",
    "06090100", "07010100", "07020100", "07030150", "07040100", "07050100", "07060100", "07070100",
    "07090100", "07110100", "07150150", "07160100", "07170100", "07210100", "08010050", "08040100",
    "08060050", "08130100", "08190150", "08200150", "08220100", "08230100", "08250100", "09010100",
    "09040100", "09060100", "09070150", "09080100", "09120100", "09150100", "09170150", "09190100",
    "09220100", "09230150", "09240100", "09260100", "09280100", "09300100", "10030100", "10090100",
    "10100100", "10120110", "10150100", "10160100", "11010100", "11020100", "11080100", "11100100",
    "11120150", "11130100", "11160100", "11170100", "12010100", "12020100", "12030100", "12040100",
    "12060100", "12070150", "12090100", "12140100", "12210100", "12220060", "13050100", "13080100",
    "13100100", "13110150", "13130050", "13130100", "13140100", "13150100", "13160100", "14010100",
    "14020100", "14030100", "14040100", "14050160", "14060100", "14070050", "14080100", "14100160",
    "14120100", "14130100", "14140100", "14150150", "14160100", "14170100", "15010100", "15070100",
    "15080100", "15090100", "15090160", "15100100", "15110100", "15120150", "15140100", "15150100",
    "16010100", "16030100", "16040100", "16060100", "16070100", "16080100", "16090100", "16110100",
    "17010100", "17030100", "17030160", "17040100", "17050100", "17060100", "17070100", "17080100",
    "17100010", "17100050", "17100100", "17110100", "17130150", "17140100", "17150100", "17160100",
    "17170050", "17190100", "17200100", "17210100", "17220100", "17240100",
};
const char* sEvtCmdWordSuffixTable[32] = {
    "01040100", "01110100", "01170100", "01180100", "02240100", "03100100", "05170100", "05210100",
    "06030100", "07160100", "09260100", "09280100", "11100100", "12040100", "14160100", "15150100",
    "16010100", "06090100", "14160100", "14160100", "14160100", "14160100", "14160100", "14160100",
    "14160100", "14160100", "14160100", "14160100", "14160100", "14160100", "14160100", "14160100",
};

// name-guess: the events FlagEvent1 looks through.
extern const s16 sEventIdTable[0x20] = {
    4, 10, 14, 15, 35, 56, 98, 101, 102, 141, 213, 214, 253, 271, 338, 357,
    358, 116, 338, 338, 338, 338, 338, 338, 338, 338, 338, 338, 338, 338, 338, 338
};

namespace cf {}
using namespace cf;


class CEventFile;

// Becomes the event manager, listens to flag events, joins the scene's render
// callbacks and keeps the Wii Remote from sleeping and the screen from dimming while
// the event runs.
cf::CTaskREvent::CTaskREvent(CScnNw4r* pScene, CView* pView)
    : field_0x64(0), field_0x68(0), field_0x6C(0) {
    field_0xB0 = NULL;
    mFileName.clear();
    field_0x1B8 = 0;
    field_0x1BC = 0;
    field_0x1C0 = NULL;
    field_0x1C4 = NULL;
    mBuf = NULL;
    mIdx = 0;
    field_0x1D0 = EVENT_FILE_STATE_IDLE;
    field_0x1D4 = -1;
    field_0x1D8 = 0;
    field_0x1DC = 0;
    mCri = -1;
    field_0x1E4 = 0.0f;
    field_0x1E8 = 0.0f;
    field_0x1EC = 0;
    field_0x1F0 = 0;
    field_0x1F4 = 0;
    gEventMgr = this;
    CtrlRemote_AddFlagEvent(this);
    pScene->addRenderCB(this, 6, 0);

    WPADSetAutoSleepTime(5);
    VIEnableDimming(1);
    VISetTimeToDimming(0);

    field_0x6C |= 0x800;
    gAutoSleepState = 2;
    gEventFrameCounter[0] = CDeviceVI::getTargetFramerate() * 300;
}

// Undoes the constructor.
cf::CTaskREvent::~CTaskREvent() {
    cf::CfGameManager::getScene()->removeRenderCB(this);
    CtrlRemote_RemoveFlagEvent(this);

    WPADSetAutoSleepTime(5);
    VIEnableDimming(1);
    VISetTimeToDimming(0);

    gEventMgr = 0;
}

// Returns 1 while an event sequence is active: one is chosen, loaded or running.
int evtIsActiveSeq() {
    cf::CTaskREvent* mgr = gEventMgr;
    if (mgr == 0) return 0;
    if (mgr->field_0x1D4 != -1) return 1;
    if (mgr->field_0xB0 != 0) return 1;
    if (evtIsBusyBitSet()) return 1;
    return 0;
}

// The stream volume setting as a factor.
float evtCalcStreamVolume() {
    return 0.01f * (float)(s32)gStreamVolumeLevel;
}

const char* evtGetBaseNameAddr() { return gpEventBaseName; }

cf::CTaskREvent* evtGetManagerAddr() { return gEventMgr; }
void setAutoSleep(u32 arg) {
    cf::CTaskREvent* mgr = gEventMgr;
    if (!mgr) return;
    mgr->setAutoSleepFlag(arg);
}

// Flag event 0x20: fills the character data of every event of the table above `lower`
// and at most `upper`.
void cf::CTaskREvent::FlagEvent1(int type, int upper, int lower) {
    if (type != 0x20) return;
    for (u32 i = 0; i < 0x20; i++) {
        s16 v = sEventIdTable[i];
        if (v > lower && v <= upper) {
            evtFillCharEntry(i);
        }
    }
}

void CEventDataTable::init() {
    for (int i = 0; i < 0x20; i++) {
        mIds920[i] = 0xC00;
        mFlags900[i] = 0;
        for (int k = 0; k < 8; k++) {
            mWords[i][k] = 0;
            for (int n = 0; n < 5; n++) {
                mBytes[i][k][n] = 1;
            }
        }
    }
}

// Fills the character data of one event: 7 rows of 5 bytes and a word for each
// character slot, then the clock and a flag.
void evtFillCharEntry(u32 index) {
    // Rows and columns are numbered from 1 in the table; column 5 is the word.
    for (s32 row = 1; row < 8; row++) {
        for (s32 col = 0; col <= 4; col++) {
            CtrlRemote_GetFileEventIds()->eventTable.mBytes[index][row - 1][col] = cf::CfGameManager::getBdatEntryColumn(row, col) >> 10;
        }
        u32 word = cf::CfGameManager::getBdatEntryColumn(row, 5);
        CtrlRemote_GetFileEventIds()->eventTable.mWords[index][row - 1] = word;
    }
    u16 hi = 0xC;
    u16 lo = 0;
    cf::CfGameManager::getClockTime(&hi, &lo);
    CtrlRemote_GetFileEventIds()->eventTable.mIds920[index] = (hi << 8) | lo;
    CtrlRemote_GetFileEventIds()->eventTable.mFlags900[index] = getReloadParam0();
}

// Finds the character table entry named `key` and packs its byte for the type and
// slot (1 when out of range) into an event command word:
// slot, value << 10, type << 20, 0x10000000.
u32 evtLookupCmdWord(const char* key, u32 type, u32 slot) {
    int idx = -1;
    for (u32 i = 0; i < 0x20; i++) {
        ml::FixStr<32> name("vs");
        name += sEvtCmdWordSuffixTable[i];
        if (strcmp(name.c_str(), key) == 0) {
            idx = i;
            break;
        }
    }
    u32 v = CtrlRemote_GetFileEventIds()->eventTable.mBytes[idx][type - 1][slot - 1];
    if (v == 0) v = 1;
    if (v > 0x63) v = 1;
    if (type == 8 && v == 1) v = 4;
    return (type << 20) | 0x10000000 | (v << 10) | slot;
}

// Same search; returns the entry's word for `slot`, 0 when the name is unknown.
int evtLookupEntryWord(const char* key, u32 slot) {
    int idx = -1;
    for (u32 i = 0; i < 0x20; i++) {
        ml::FixStr<32> name("vs");
        name += sEvtCmdWordSuffixTable[i];
        if (strcmp(name.c_str(), key) == 0) {
            idx = i;
            break;
        }
    }
    if (idx < 0) return 0;
    return CtrlRemote_GetFileEventIds()->eventTable.mWords[idx][slot - 1];
}

u32 isEventPending() {
    cf::CTaskREvent* mgr = gEventMgr;
    if (mgr == nullptr) return 0;
    u32 result = 0;
    if (mgr->field_0x1BC != 0 ||
        (mgr->field_0x1D4 >= 0 && (gmPauseFlags & 0x01000000) == 0)) {
        result = 1;
    }
    return result;
}

// Swaps every odd entry of the shuffled list (the even ones are the title) with a random odd one.
static inline void shuffleEvents() {
    for (u32 i = 0; i < ARRAY_SIZE(gEventShuffleOrder); i++) {
        if (i & 1) {
            u8 entry = gEventShuffleOrder[i];
            u32 other = ml::math::mtRand(ARRAY_SIZE(gEventShuffleOrder));
            if ((other & 1) == 0) {
                other++;
                if (other >= ARRAY_SIZE(gEventShuffleOrder)) other = 1;
            }
            gEventShuffleOrder[i] = gEventShuffleOrder[other];
            gEventShuffleOrder[other] = entry;
        }
    }
}

// Shuffles the event list and marks the event manager as busy. Returns 0 when there
// is no manager, a sequence is running or the manager is already busy.
int evtBeginShuffledSeq() {
    cf::CTaskREvent* mgr = gEventMgr;
    if (mgr == 0) return 0;
    if (mgr->field_0x1D4 >= 0) return 0;
    u32 flag;
    if (mgr != 0) {
        flag = mgr->field_0x6C & 1;
    } else {
        flag = 0;
    }
    if (flag != 0) return 0;
    mgr->field_0x1D4 = 0;
    shuffleEvents();
    gEventMgr->field_0x6C |= 2;
    return 1;
}

// Fills the entry whose "vs" name is the file name of `path` without its extension.
static inline void fillCharEntryFromPath(const char* path) {
    ml::FixStr<32> file(ml::CPathUtil::getFilePtrFromPath(path));
    int trim = 4;
    if (file.size() < 4) trim = file.size();
    if (trim > 0) {
        file.mLength -= trim;
        file.mString[file.mLength] = '\0';
    }
    for (u32 i = 0; i < 0x20; i++) {
        ml::FixStr<32> name("vs");
        name += sEvtCmdWordSuffixTable[i];
        if (file == name.c_str()) {
            evtFillCharEntry(i);
            break;
        }
    }
}

// Starts the event file `path` when the manager is free and the file exists, and
// fills its character data. Always returns 0.
int evtStartSeqFromPath(const char* path, int arg1, int arg2) {
    cf::CTaskREvent* mgr = gEventMgr;
    if (mgr == 0) return 0;
    if (arg1 == 0 && mgr->field_0x1D4 >= 0) return 0;
    mgr->mInfoCf.refreshSettings();
    cf::CTaskREvent* m2 = gEventMgr;
    if ((m2->mInfoCf.mFlags & 1) == 0) {
        m2->mInfoCf.InfoCfNoopVirt();
        return 0;
    }
    if (CDeviceFile::getFileSize(path, 1) < 0) return 0;
    if ((gmPauseFlags & 0x01000000) == 0) {
        CTaskGame_resetStream();
    }
    gEventMgr->field_0x1BC = 0;
    gEventMgr->field_0xB0 =
        EvtSeqCreateTask(gEventMgr, path);
    if (gEventMgr->field_0xB0 != 0) {
        if (arg2 != 0) {
            EvtSeqSetStateBit9();
        }
        gEventMgr->field_0x6C |= 1;
        fillCharEntryFromPath(path);
    }
    return 0;
}

bool evtIsBusyBitSet() {
    cf::CTaskREvent* mgr = gEventMgr;
    if (mgr) {
        return mgr->field_0x6C & 1;
    }
    return 0;
}

// Returns 1 while no event sequence is loaded, running or waiting and the game
// manager is running.
int evtIsFullyIdle() {
    cf::CTaskREvent* mgr = gEventMgr;
    if (mgr == 0) return 0;
    if (cf::CfGameManager::isManagerInitialized() == 0) return 0;
    int result = gEventMgr->mInfoCf.mFlags & 1;
    if (result) {
        u32 flag;
        if (gEventMgr != 0) {
            flag = gEventMgr->field_0x6C & 1;
        } else {
            flag = 0;
        }
        result = !flag;
    }
    if (result) {
        result = !gEventMgr->field_0xB0;
    }
    if (result) {
        result = !EvtSeqGetSharedState();
    }
    if (result) {
        result = !gEventMgr->field_0x1D0;
    }
    return result;
}

// Ends the active event sequence and tells the game manager. The global event bit is
// cleared too when this event has set it.
void evtTeardownActive() {
    cf::CTaskREvent* mgr = gEventMgr;
    if (mgr == 0) return;
    u32 v;
    if (mgr != 0) {
        v = mgr->field_0x6C & 1;
    } else {
        v = 0;
    }
    if (v == 0) return;
    cf::CTaskREvtSequence* p = mgr->field_0xB0;
    if (p != 0) {
        p->SetRemove();
        gEventMgr->field_0xB0 = 0;
        gEventMgr->field_0x1D0 = cf::CTaskREvent::EVENT_FILE_STATE_IDLE;
    }
    gEventMgr->field_0x6C &= ~1;
    if (cf::CfGameManager::getGameSubManager() != 0) {
        if (&cf::CfGameManager::getGameSubManager()->mMpf != 0) {
            cf::CfGameManager::getGameSubManager()->mMpf.flushMpfBuffer();
        }
    }
    if (gEventMgr->field_0x1BC != 0) {
        gmGameFlags &= ~0x02000000;
    }
}

// Moves the running sequence on and cleans up after it. The manager is read again
// after the calls, which may have replaced it.
void evtUpdateSequenceKick() {
    cf::CTaskREvent* mgr = gEventMgr;
    if (mgr == 0) return;
    if (mgr->field_0xB0 == 0) return;
    EvtSeqSetBgmGateFlag(1);
    if ((gmPauseFlags & 0x01000000) == 0) {
        CTaskGame_resetStream();
    }
    gEventMgr->field_0x1D0 = cf::CTaskREvent::EVENT_FILE_STATE_IDLE;
    gEventMgr->field_0x6C &= ~0x10;
}

// Builds the names of all events: "vs" + suffix.
void cf::CTaskREvent::Init() {
    this->mBuf = (u8*)mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM2(), 0x1400, 4);
    for (u32 i = 0; i < 0xAE; i++) {
        strcpy((char*)(this->mBuf + this->mIdx * 0x14), "vs");
        strcat((char*)(this->mBuf + this->mIdx * 0x14), sCTaskREventNameSuffixes[i]);
        this->mIdx++;
    }
}

// Plays an SFD movie when none is loaded. Its buffer comes from MEM2 or from the
// scene's heap.
void evtStartMoviePlayback(const char* path, bool flag, u32 useMem2) {
    cf::CTaskREvent* mgr = gEventMgr;
    if (mgr != 0 && (u32)mgr->mCri == 0xFFFFFFFF) {
        u32 buffer;
        if (useMem2 != 0) {
            buffer = mtl::MemManager::getHandleMEM2();
        } else {
            buffer = cf::CfGameManager::getScene()->getBaseHandle();
        }
        s32 cri = CLibCri::startMovie(
            path, mtl::MemManager::getHandleMEM2(), buffer, flag, false);
        gEventMgr->mCri = cri;
    }
}

void evtStopMoviePlayback() {
    cf::CTaskREvent* mgr = gEventMgr;
    if (mgr == nullptr) return;
    s32 cri = mgr->mCri;
    if ((u32)cri == 0xFFFFFFFF) return;
    CLibCri::stopMovie(cri);
    // The calls above may have replaced the manager.
    gEventMgr->mCri = -1;
}

int evtIsMoviePaused() {
    cf::CTaskREvent* mgr = gEventMgr;
    if (mgr == 0) {
        return 0;
    }
    s32 cri = mgr->mCri;
    if ((u32)cri == 0xFFFFFFFF) {
        return 0;
    }
    return CLibCri::isMovieGlobalPaused(cri);
}

int evtHasMoviePlayer(void) {
    cf::CTaskREvent* mgr = gEventMgr;
    if (!mgr) return 0;
    int val = mgr->mCri;
    return (unsigned)((-1 - val) | (val + 1)) >> 31;
}

void evtClearMoviePause() {
    cf::CTaskREvent* mgr = gEventMgr;
    if (!mgr) return;
    s32 cri = mgr->mCri;
    if ((u32)cri == 0xFFFFFFFF) return;
    CLibCri::clearMoviePause(cri);
}

void evtClearSeqStateBit9() { EvtSeqClearStateBit9(); }

// Ends the active event sequence as evtTeardownActive does, then cancels the two
// files, releases the movie player and frees the name table.
void cf::CTaskREvent::Term() {
    cf::CTaskREvent* mgr = gEventMgr;
    if (mgr != 0) {
        u32 flag;
        if (mgr != 0) {
            flag = mgr->field_0x6C & 1;
        } else {
            flag = 0;
        }
        if (flag != 0) {
            CTaskREvtSequence* seq = mgr->field_0xB0;
            if (seq != 0) {
                seq->SetRemove();
                gEventMgr->field_0xB0 = 0;
                gEventMgr->field_0x1D0 = EVENT_FILE_STATE_IDLE;
            }
            gEventMgr->field_0x6C &= ~1;
            if (cf::CfGameManager::getGameSubManager() != 0) {
                if (&cf::CfGameManager::getGameSubManager()->mMpf != 0) {
                    cf::CfGameManager::getGameSubManager()->mMpf.flushMpfBuffer();
                }
            }
            if (gEventMgr->field_0x1BC != 0) {
                gmGameFlags &= ~0x02000000;
            }
        }
    }
    if (this->field_0x1C0 != 0) {
        CDeviceFile::cancel(this->field_0x1C0);
        this->field_0x1C0 = 0;
    }
    if (this->field_0x1C4 != 0) {
        CDeviceFile::cancel(this->field_0x1C4);
        this->field_0x1C4 = 0;
    }
    if ((gmPauseFlags & 0x01000000) == 0) {
        CTaskGame_resetStream();
    }
    // The calls above may have replaced the manager.
    if (gEventMgr != 0 && (u32)gEventMgr->mCri != 0xFFFFFFFF) {
        CLibCri::stopMovie(gEventMgr->mCri);
        gEventMgr->mCri = -1;
    }
    if (this->mBuf != 0) {
        mtl::MemManager::deallocate(this->mBuf);
        this->mBuf = 0;
    }
}

// Puts the clock on the first key of the event that is starting and heads for the second one.
inline void cf::CTaskREvent::startClock() {
    const s32* keys = sEvtShuffleClockKeys[gEventShuffleOrder[field_0x1D8]];
    field_0x1EC = 0;
    field_0x1E4 = keys[field_0x1EC * 2];
    field_0x1E8 = 0.0f;
    field_0x1EC++;
    if (keys[field_0x1EC * 2 + 1] > 0) {
        field_0x1E8 = ((f32)keys[field_0x1EC * 2] - field_0x1E4) / (f32)keys[field_0x1EC * 2 + 1];
    }
}

// Once the clock reaches the current key, heads for the next one or stops after the last.
inline void cf::CTaskREvent::updateClockSpeed() {
    const s32* keys = sEvtShuffleClockKeys[gEventShuffleOrder[field_0x1D8]];
    s16 key = field_0x1EC;
    if ((s32)field_0x1E4 >= keys[key * 2]) {
        if (keys[(key + 1) * 2 + 1] > 0) {
            field_0x1EC++;
            field_0x1E8 = ((f32)keys[field_0x1EC * 2] - field_0x1E4) / (f32)keys[field_0x1EC * 2 + 1];
        } else {
            field_0x1E8 = 0.0f;
        }
    }
}

inline void cf::CTaskREvent::setClock() {
    f32 second;
    f32 minute;
    s32 hour = (s32)field_0x1E4;
    hour = hour / 1000 % 24;
    minute = 0.06f * (f32)((s32)field_0x1E4 % 1000);
    second = 60.0f * (minute - (f32)(s32)minute);
    cf::CfGameManager::func_80086B5C((u16)hour, (u16)(s32)minute, 0);
    ((CTaskEnvironment*)getGlobalSda())->SetClock((u16)hour, (u16)(s32)minute, (u16)(s32)second);
}

void cf::CTaskREvent::Move() {
    if (evtIsActiveSeq() && (gmPauseFlags & 0x01000000) == 0) {
        // Keep the screen alive during an active event.
        CTaskGame_setStreamVol(evtCalcStreamVolume());
    }

    // Drop a finished movie, pause a running one with the scene.
    if ((u32)mCri != 0xFFFFFFFF && CLibCri::isMoviePlaying(mCri) == 0) {
        mCri = -1;
    }
    if ((u32)mCri != 0xFFFFFFFF) {
        CLibCri::setMoviePause(mCri, cf::CfGameManager::isSceneLoading());
    }

    if (field_0x1D4 >= 0) {
        if (!evtIsBusyBitSet() && mFileName.empty()) {
            // Next event of the list: "/ev/realtime/vs<name>.rev".
            mFileName = gpEventBaseName;
            if ((gmPauseFlags & 0x01000000) != 0) {
                mFileName += "vs00";
                mFileName += sEvtShuffleNames[gEventShuffleOrder[field_0x1D4]];
            } else {
                mFileName += "vs";
                mFileName += sCTaskREventNameSuffixes[field_0x1D4];
            }
            mFileName += ".rev";
            field_0x1D8 = field_0x1D4;
            if ((gmPauseFlags & 0x01000000) != 0) {
                if (++field_0x1D4 >= ARRAY_SIZE(sEvtShuffleNames)) {
                    gEventMgr->field_0x1D4 = 0;
                    shuffleEvents();
                }
            } else if ((field_0x6C & 4) == 0) {
                if (++field_0x1D4 >= ARRAY_SIZE(sCTaskREventNameSuffixes)) {
                    field_0x1D4 = 0;
                }
            } else if (field_0xB0 != 0) {
                // Retail has an empty branch here; the condition tested is a guess.
                (void)0;
            }
        } else if ((gmPauseFlags & 0x01000000) != 0 && field_0xB0 != 0 && EvtSeqGetStateBit10() != 0) {
            if (!cf::CfGameManager::isSceneLoading()) {
                field_0x1E4 += field_0x1E8;
            }
            updateClockSpeed();
            setClock();
        }
    }

    mInfoCf.refreshSettings();
    if (!evtIsBusyBitSet() && !mFileName.empty()) {
        switch (field_0x1D0) {
        case EVENT_FILE_STATE_IDLE:
            field_0x1D0 = EVENT_FILE_STATE_DELAY;
            field_0x1DC = 1;
            break;
        case EVENT_FILE_STATE_DELAY:
            if (--field_0x1DC <= 0) {
                field_0x1D0 = EVENT_FILE_STATE_LOADING;
                if (field_0x1C4 != 0) {
                    CDeviceFile::cancel(field_0x1C4);
                }
                field_0x1C4 = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), mFileName.c_str(), this, 0,
                                                    0x8000);
            }
            break;
        case EVENT_FILE_STATE_LOADED:
            if (gmGameFlags.test(0x4)) break;
            gmGameFlags |= 0x02000000;
            if (!gmGameFlags.test(0x80)) break;
            field_0x1D0 = EVENT_FILE_STATE_START_SEQ;
            // fallthrough
        case EVENT_FILE_STATE_START_SEQ:
            if ((gmPauseFlags & 0x01000000) != 0) {
                evtStartSeqFromPath(mFileName.c_str(), 1, (field_0x6C >> 1) & 1);
                field_0x6C &= ~2;
                startClock();
                setClock();
            } else {
                evtStartSeqFromPath(mFileName.c_str(), 1, 0);
                field_0x1BC = 1;
            }
            mFileName = "";
            field_0x6C &= ~0x10;
            gmGameFlags |= 0x02000000;
            field_0x1D0 = EVENT_FILE_STATE_IDLE;
            break;
        }
    } else if (field_0xB0 == 0) {
        field_0x1BC = 0;
    }

    // Delayed game-manager notification countdown.
    if (field_0x1B8 > 0) {
        if (--field_0x1B8 == 0) {
            if (cf::CfGameManager::getGameSubManager() != 0) {
                if (&cf::CfGameManager::getGameSubManager()->mMpf != 0) {
                    cf::CfGameManager::getGameSubManager()->mMpf.flushMpfBuffer();
                }
            }
        }
    }

    // The stop flag is off only while a movie is playing.
    CScn* scene = cf::CfGameManager::getScene();
    bool playing = mCri != -1;
    if (playing) playing = !evtIsMoviePaused();
    scene->setStopFlag(!playing);

    // Frame-time tracking: watch for stalls while the game manager idles.
    s32 cur = CTaskGame_getStreamPos();
    EvtSeqSetStateBit18(false);
    if (cur >= 0 && CTaskGame_isStreamPaused() == 0 && (field_0x6C & 0x100) == 0 &&
        (gmPauseFlags & 0x01000000) == 0 && !cf::CfGameManager::isSceneLoading()) {
        if (cur == field_0x1F0) {
            field_0x1F4++;
        } else {
            field_0x1F4 = 0;
        }
        if (EvtSeqGetCounter100() >= 5) {
            if (field_0x1F4 >= 2) {
                field_0x6C |= 0x200;
                EvtSeqSetStateBit18(true);
            } else if ((field_0x6C & 0x200) != 0) {
                if (EvtSeqGetCounter104() > cur) {
                    EvtSeqSetStateBit18(true);
                } else {
                    field_0x6C &= ~0x200;
                }
            }
        }
    }
    field_0x1F0 = cur;

    // Fade every other actor while a party member's battle vision asks for it.
    u32 battleFade = 0;
    if ((gmGameFlags & 0x04000000) != 0) {
        cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (vision != 0 && (vision->field_824 & 0x00020000) != 0) {
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getGimmickListHead()->begin();
                 it != cf::CfGameManager::getGimmickListHead()->end(); it++) {
                cf::CfObjectPc* pc = getCfObjectPc(static_cast<cf::CfObjectMove*>(*it));
                if (pc != 0) {
                    CScnItemModelNw4r* model = pc->mSubObj98;
                    if (model != 0 && model->flags7A4.test(0x10)) {
                        battleFade = 1;
                    }
                }
            }
        }
    }

    if ((battleFade ^ ((field_0x6C >> 10) & 1)) != 0 || battleFade != 0) {
        if (battleFade != 0) {
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getGimmickListHead()->begin();
                 it != cf::CfGameManager::getGimmickListHead()->end(); it++) {
                cf::CfObjectPc* pc = getCfObjectPc(static_cast<cf::CfObjectMove*>(*it));
                if (pc != 0) {
                    pc->CfObject_syncModelRate(0.99f);
                }
            }
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getGimmickList()->begin();
                 it != cf::CfGameManager::getGimmickList()->end(); it++) {
                cf::CfObjectEne* ene = getEffOwner__(*it);
                if (ene != 0) {
                    u32 o0, o1, o2, o3;
                    Tok_Unpack(ene->mTarget70, &o0, &o1, &o2, &o3);
                    if (!(o1 == 1 && o2 == 0x3b)) {
                        ene->CfObject_syncModelRate(0.99f);
                    }
                }
            }
            CTaskLOD::deactivateLOD(3);
            CTaskLOD::deactivateLOD(4);
            CTaskLOD::deactivateLOD(5);
        } else {
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getGimmickListHead()->begin();
                 it != cf::CfGameManager::getGimmickListHead()->end(); it++) {
                cf::CfObjectPc* pc = getCfObjectPc(static_cast<cf::CfObjectMove*>(*it));
                if (pc != 0) {
                    pc->CfObject_syncModelRate(0.0f);
                }
            }
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getGimmickList()->begin();
                 it != cf::CfGameManager::getGimmickList()->end(); it++) {
                cf::CfObjectEne* ene = getEffOwner__(*it);
                if (ene != 0) {
                    u32 o0, o1, o2, o3;
                    Tok_Unpack(ene->mTarget70, &o0, &o1, &o2, &o3);
                    if (!(o1 == 1 && o2 == 0x3b)) {
                        ene->CfObject_syncModelRate(0.0f);
                    }
                }
            }
            CTaskLOD::activateLOD(3);
            CTaskLOD::activateLOD(4);
            CTaskLOD::activateLOD(5);
        }
    }
    if (battleFade != 0) {
        field_0x6C |= 0x400;
    } else {
        field_0x6C &= ~0x400;
    }
}

void cf::CTaskREvent::Draw() {
    updateBusyDimming(0);
    syncBusyDimming(0);
}

// Keeps the screen bright and the Wii Remote awake while the game shows something the
// player only watches. Otherwise counts down to dimming and auto-sleep. Outside events
// the camera gets its usual near and far planes back.
void cf::CTaskREvent::updateBusyDimming(int arg) {
    int busy = gmGameFlags.test(0x02440000);
    if (gmPauseFlags.test(0x00001000)) {
        busy = 0;
    }
    if (gmPauseFlags.test(0x01000000)) {
        busy = CTaskGame::isMoveFuncActive();
    }
    if (busy != 0) {
        if (gmGameFlags.test(0x00040000) &&
            CGameOption::getInstance()->mTalkVoiceWait == 0) {
            busy = 0;
        }
        if (!gmGameFlags.test(0x02040000) &&
            gmGameFlags.test(0x00400000) &&
            gmGameFlags.test(0x10000000)) {
            busy = 0;
        }
        if (gmPauseFlags.test(0x20000000) || TalkWin_IsActive_CD24() != 0) {
            busy = 0;
        }
    }
    if (((busy ^ ((this->field_0x6C >> 5) & 1)) != 0) || arg != 0) {
        if (busy != 0) {
            this->field_0x6C |= 0x20;
        } else {
            this->field_0x6C &= ~0x20;
        }
        if (busy != 0) {
            if ((this->field_0x6C & 0xC0) == 0) {
                VIEnableDimming(0);
                this->field_0x6C &= ~0x800;
                if (CTaskGame::isMoveFuncActive() != 0) {
                    WPADSetAutoSleepTime(5);
                } else {
                    WPADSetAutoSleepTime(0);
                }
            }
            if (arg == 0) {
                gAutoSleepState = 2;
                gEventFrameCounter[0] = CDeviceVI::getTargetFramerate() * 300;
            }
        }
    }
    if ((this->field_0x6C & 0x20) == 0 || arg != 0) {
        if (gAutoSleepState > 0) {
            gAutoSleepState -= 1;
            if (gAutoSleepState == 0) {
                if (CTaskGame::isMoveFuncActive() == 0 &&
                    (this->field_0x6C & 0x800) == 0) {
                    VIEnableDimming(1);
                    VISetTimeToDimming(0);
                    VIResetDimmingCount();
                    this->field_0x6C |= 0x800;
                }
            }
        }
        if (gEventFrameCounter[0] > 0) {
            gEventFrameCounter[0] -= 1;
            if (gEventFrameCounter[0] == 0) {
                WPADSetAutoSleepTime(5);
            }
        }
    }
    cf::CfCam* cam = cf::CfGameManager::getCameraDataBlock();
    if (cam != 0) {
        cam = cf::CfGameManager::getCameraDataBlock();
        if (cam->mCamera != 0) {
            u32 mgrFlag;
            if (gEventMgr != 0) {
                mgrFlag = gEventMgr->field_0x6C & 1;
            } else {
                mgrFlag = 0;
            }
            if (mgrFlag == 0) {
                CScnItemCamera* obj = cf::CfGameManager::getCameraDataBlock()->mCamera;
                obj->mNearZ = 0.1f;
                obj->mFarZ = 85000.0f;
                obj->depthUp();
            }
        }
    }
}

// Takes over whether a scene is loading. When that changes, the countdowns to dimming
// and auto-sleep start again.
void cf::CTaskREvent::syncBusyDimming(int arg) {
    bool flag = cf::CfGameManager::isSceneLoading();
    u32 flags = this->field_0x6C;
    if ((flag ^ ((flags >> 7) & 1)) != 0 || arg != 0) {
        if (flag != 0) {
            this->field_0x6C |= 0x80;
        } else {
            this->field_0x6C &= ~0x80;
        }
        if (flag != 0 && (this->field_0x6C & 0x40) == 0) {
            gAutoSleepState = 2;
            gEventFrameCounter[0] = CDeviceVI::getTargetFramerate() * 300;
            updateBusyDimming(1);
        } else if (flag == 0 && (this->field_0x6C & 0x40) == 0) {
            gAutoSleepState = 2;
            gEventFrameCounter[0] = CDeviceVI::getTargetFramerate() * 300;
            updateBusyDimming(1);
        }
    } else {
        if (flag != 0 || (flags & 0x40) != 0) {
            updateBusyDimming(1);
        }
    }
}

// Sets the auto-sleep flag to `arg`. When that is a change, dimming and the Wii
// Remote's auto-sleep time are set to fit.
void cf::CTaskREvent::setAutoSleepFlag(u32 arg) {
    if ((arg ^ field_0x6C.test(0x40)) != 0) {
        if (arg != 0) {
            this->field_0x6C |= 0x40;
        } else {
            this->field_0x6C &= ~0x40;
        }
        if (arg == 0) {
            gAutoSleepState = 2;
            gEventFrameCounter[0] = CDeviceVI::getTargetFramerate() * 300;
        }
        if (arg != 0 && (this->field_0x6C & 0x80) == 0) {
            WPADSetAutoSleepTime(5);
            if ((this->field_0x6C & 0x800) == 0) {
                VIEnableDimming(1);
                VISetTimeToDimming(0);
                this->field_0x6C |= 0x800;
            }
            gAutoSleepState = 2;
            gEventFrameCounter[0] = CDeviceVI::getTargetFramerate() * 300;
        } else if (arg == 0 && (this->field_0x6C & 0x80) == 0) {
            updateBusyDimming(1);
        }
    }
}

// Draws the event's movie over the whole view, unless movies are paused.
void cf::CTaskREvent::cbRenderBefore(CScn*) {
    if ((u32)this->mCri == 0xFFFFFFFF) return;
    CView* view = CView::getCurrentView();
    cf::CTaskREvent* mgr = gEventMgr;
    u32 result;
    if (mgr == 0) {
        result = 0;
    } else if ((u32)mgr->mCri == 0xFFFFFFFF) {
        result = 0;
    } else {
        result = CLibCri::isMovieGlobalPaused(mgr->mCri);
    }
    if (result != 0) return;
    ml::CRect16 rect = view->getClientRect();
    CLibCri::renderMovie(this->mCri, rect);
}

// Start of a video frame. While a sequence plays to a sound stream, the game is moved
// as many frames (60 at most) as the sequence is behind the stream.
void cf::CTaskREvent::viBeginFrame() {
    if (CGame::getInstance() == 0) return;
    CGame::setTaskManagerUpdateCount(1);
    if (CTaskGame_playTimeGate() == 0) return;
    if (this->field_0xB0 == 0) return;
    if (cf::CfGameManager::isSceneLoading() == 0 && (gmPauseFlags & 0x01000000) == 0) {
    } else {
        return;
    }
    int v = CTaskGame_getStreamPos();
    if (CDeviceVI::isTvFormatPal()) v += 2;
    if (EvtSeqGetCounter104() < v) {
        if (EvtSeqCheckWalkGate(this->field_0xB0) != 0) {
            int d = v - EvtSeqGetCounter104();
            if (d > 0x3c) d = 0x3c;
            CGame::setTaskManagerUpdateCount((u32)d);
            this->field_0x6C |= 0x100;
            return;
        }
    }
    this->field_0x6C &= ~0x100;
}

// The event's data file has arrived: looks for the two ids of the event in its record
// of kind 3. The global event bit is set when they are found, otherwise it is cleared
// and the game manager is told. Any other file event only builds the event's name.
bool cf::CTaskREvent::OnFileEvent(CEventFile* pEventFile) {
    const char* s;
    if (pEventFile->mFileHandle == this->field_0x1C4) {
        this->field_0x1C4 = 0;
        if (pEventFile->unk0 == 1) {
            EvtSeqXorSeqBuffer(pEventFile->mName,
                               static_cast<EvtC450Buf*>(pEventFile->field_10), 0x8000);
            CTaskREventDataBuf* buf = static_cast<CTaskREventDataBuf*>(pEventFile->field_10);
            CTaskREventDataEntry* found = 0;
            CTaskREventDataEntry* entry = reinterpret_cast<CTaskREventDataEntry*>(
                reinterpret_cast<u8*>(buf) + buf->field_0x8);
            // Walks the records up to the one of kind 3 or the end (-1).
            while (entry->field_0x0 != -1) {
                if (entry->field_0x0 == 3) {
                    found = entry;
                    break;
                }
                entry = reinterpret_cast<CTaskREventDataEntry*>(
                    reinterpret_cast<u8*>(entry) + entry->field_0x4);
            }
            if (found != 0) {
                u32 i = 0;
                while (i < buf->field_0x20) {
                if (found->field_0x28 == 1) {
                    u32 out0, out1, out2, out3;
                    Tok_Unpack(found->field_0x20, &out0, &out1, &out2, &out3);
                    if (out0 == 1) {
                        if (out1 == gmGlobalFlag42 && out2 == gmGlobalFlag44) {
                            gmGameFlags |= 0x02000000;
                            this->field_0x1D0 = EVENT_FILE_STATE_START_SEQ;
                        } else {
                            gmGameFlags &= ~0x02000000;
                            f32 f = 0.0f;
                            ml::CVec3 v(f, f, f);
                            cf::CfGameManager::queueSceneEventA(
                                (u32)(u16)out1, (u32)(u16)out2,
                                &v, "abcd", f);
                            gmPauseFlags &= ~0x00100000;
                            this->field_0x1D0 = EVENT_FILE_STATE_LOADED;
                        }
                        return true;
                    }
                }
                i++;
                found = reinterpret_cast<CTaskREventDataEntry*>(
                    reinterpret_cast<u8*>(found) + found->field_0x4);
                }
                this->field_0x1D0 = EVENT_FILE_STATE_START_SEQ;
                return true;
            } else {
                gmGameFlags |= 0x02000000;
                this->field_0x1D0 = EVENT_FILE_STATE_START_SEQ;
                return true;
            }
        } else {
            s = "";
            this->mFileName = s;
            this->field_0x1D0 = EVENT_FILE_STATE_IDLE;
            return true;
        }
    }
    return false;
}

// Creates the event manager task under pParent.
cf::CTaskREvent* cf::CTaskREvent::create(CProcess* pParent, CScnNw4r* pScene, CView* pView) {
    CTaskREvent* task = new (CWorkThreadSystem::getWorkMem()) CTaskREvent(pScene, pView);
    task->Regist(pParent, false);
    return task;
}

void CDeviceVICb::viAfterDrawDone() {}

void CDeviceVICb::viBeforeDrawDone() {}

cf::CTaskREvent* gEventMgr;
s32 gAutoSleepState;
s32 gEventFrameCounter[2];

const char* gpEventBaseName =
    "/ev/realtime/";
u32 gStreamVolumeLevel = 100;
