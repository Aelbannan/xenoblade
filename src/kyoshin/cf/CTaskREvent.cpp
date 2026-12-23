// CTTask<cf::CTaskREvent>'s destructor and IWorkEvent's are inline-empty
// here: retail ~CTaskREvent calls CProcess's dtor directly, and the weak
// __dt__26CTTask<Q22cf11CTaskREvent>Fv copy is emitted after the ctor (its
// first user, through the EH cleanup records).
#define CTTASK_INLINE_DTOR

// Auto-scaffolded catalog TU for kyoshin/cf/CTaskREvent
// Replace stubs with high-level C/C++ during decomp.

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
const EvtClockKey sEvtClockKeys00[] = {{16000, 0}, {19000, 360}, {27000, 60}, {30000, 360}, {-1, -1}};
const EvtClockKey sEvtClockKeys01[] = {{16000, 0}, {17000, 360}, {-1, -1}};
const EvtClockKey sEvtClockKeys02[] = {{16000, 0}, {19000, 450}, {27000, 90}, {30000, 300}, {-1, -1}};
const EvtClockKey sEvtClockKeys03[] = {{17000, 0}, {19000, 390}, {27000, 90}, {30000, 300}, {-1, -1}};
const EvtClockKey sEvtClockKeys04[] = {{17000, 0}, {19000, 330}, {27000, 60}, {30000, 300}, {-1, -1}};
const EvtClockKey sEvtClockKeys05[] = {{15000, 0}, {19000, 480}, {27000, 60}, {30000, 240}, {-1, -1}};
const EvtClockKey sEvtClockKeys06[] = {{20000, 0}, {21000, 480}, {27000, 60}, {30000, 240}, {-1, -1}};
const EvtClockKey sEvtClockKeys07[] = {{16000, 0}, {17000, 300}, {18805, 300}, {20300, 300}, {-1, -1}};
const EvtClockKey sEvtClockKeys08[] = {{21000, 0}, {22000, 60}, {-1, -1}};
const EvtClockKey sEvtClockKeys09[] = {{21000, 0}, {22000, 60}, {-1, -1}};
const EvtClockKey sEvtClockKeys10[] = {{16000, 0}, {19000, 360}, {27000, 60}, {30000, 360}, {-1, -1}};
const EvtClockKey sEvtClockKeys11[] = {{16000, 0}, {17000, 360}, {-1, -1}};
const EvtClockKey sEvtClockKeys12[] = {{16000, 0}, {19000, 360}, {27000, 60}, {30000, 360}, {-1, -1}};
const EvtClockKey sEvtClockKeys13[] = {{18000, 0}, {18500, 300}, {20000, 120}, {27000, 30}, {30000, 330}, {-1, -1}};
const EvtClockKey sEvtClockKeys14[] = {{16000, 0}, {19000, 360}, {27000, 60}, {30000, 360}, {-1, -1}};
const EvtClockKey sEvtClockKeys15[] = {{16000, 0}, {19000, 360}, {27000, 60}, {30000, 360}, {-1, -1}};
const EvtClockKey sEvtClockKeys16[] = {{16000, 0}, {17000, 360}, {-1, -1}};
const EvtClockKey sEvtClockKeys17[] = {{5500, 0}, {29500, 6500}, {-1, -1}};

// Shuffled event list: clock keys and names, indexed through gEventShuffleOrder.
const EvtClockKey* sEvtShuffleClockKeys[38] = {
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

// name-guess: retail .rodata:0x80502F90 is a 32-entry event-id table walked by cf::CTaskREvent::FlagEvent1.
extern const s16 sEventIdTable[0x20] = {
    4, 10, 14, 15, 35, 56, 98, 101, 102, 141, 213, 214, 253, 271, 338, 357,
    358, 116, 338, 338, 338, 338, 338, 338, 338, 338, 338, 338, 338, 338, 338, 338
};

namespace cf {}
using namespace cf;

class CEventFile;

// Constructs the bases and members in retail order, publishes the task as
// the event manager, registers the IFlagEvent and IScnRender subobjects, and
// disables Wii Remote auto-sleep / dimming while the event runs.
cf::CTaskREvent::CTaskREvent(CScnNw4r* pScene, CView* pView)
    : field_0x64(0), field_0x68(0), field_0x6C(0) {
    field_0xB0 = NULL;
    mNameBuf[0] = 0;
    field_0x1B4 = 0;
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
    CtrlRemote_ResetSlotArrayObj(static_cast<cf::IFlagEvent*>(this));
    pScene->addRenderCB(this, 6, 0);

    WPADSetAutoSleepTime(5);
    VIEnableDimming(1);
    VISetTimeToDimming(0);

    field_0x6C |= 0x800;
    gAutoSleepState = 2;
    gEventFrameCounter[0] = CDeviceVI::getTargetFramerate() * 300;
}

// Unregisters the IScnRender and IFlagEvent subobjects, restores the Wii
// Remote auto-sleep / dimming state and clears the event-manager global.
cf::CTaskREvent::~CTaskREvent() {
    gmScene->removeRenderCB(this);
    CtrlRemote_ResetSlotArrayByIndex((u32)static_cast<cf::IFlagEvent*>(this));

    WPADSetAutoSleepTime(5);
    VIEnableDimming(1);
    VISetTimeToDimming(0);

    gEventMgr = 0;
}

// Returns 1 while an event sequence is active: manager present, sequence
// index valid, the +0xB0 gate set, or the +0x6C bit0 flag raised. The final
// `mgr &&` reuses the CR1 null compare from the first guard (retail shape).
int evtIsActiveSeq() {
    cf::CTaskREvent* mgr = gEventMgr;
    if (mgr == 0) return 0;
    if (mgr->field_0x1D4 != -1) return 1;
    if (mgr->field_0xB0 != 0) return 1;
    // Split the `mgr && flag` value into an explicit pointer-test if/else so
    // MWCC materializes the 0/1 word via the CR1 compare (reused from the
    // first guard) and branch-selects the return (MWCC_CASES
    // __wpadGetExtType / HBMDelete patterns).
    u32 flag;
    if (mgr != 0) {
        flag = mgr->field_0x6C & 1;
    } else {
        flag = 0;
    }
    if (flag != 0) {
        return 1;
    } else {
        return 0;
    }
}

// Convert the .sdata u32 counter to float and scale it. MWCC lowers the
// signed u32->float conversion through the 0x4330 double trick (xoris sign
// flip + subtract 2^52+2^31), which is exactly what the retail body shows.
// The magic constant (0x4330000080000000) pools to a TU-local @N label
// whose value equals retail's shared .sdata2 blob lbl_eu_80667630 -
// name-only reloc drift, accepted at EQUIVALENT_MATCH (MWCC_CASES §7i).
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

// evtFillCharEntry: called with a table index by FlagEvent1; stub for an
// as-yet-unmatched helper (C linkage inherited from the header declaration
// so the retail plain symbol is emitted).
// Fills one event-table index's character data: 7 rows of 5 bytes (byte
// extracted from CfGameManager::getBdatEntryColumn(row, col) at bits 10-17), 7
// words, then the id halfword (getClockTime output) and a flag byte.
void evtFillCharEntry(u32 index) {
    // Rows and columns are numbered from 1 in the table; column 5 is the word.
    for (u32 row = 1; row < 8; row++) {
        for (int col = 0; col <= 4; col++) {
            u8 value = cf::CfGameManager::getBdatEntryColumn(row, col) >> 10;
            CtrlRemote_GetFileEventIds()->eventTable.mBytes[index][row - 1][col] = value;
        }
        u32 word = cf::CfGameManager::getBdatEntryColumn(row, 5);
        CtrlRemote_GetFileEventIds()->eventTable.mWords[index][row - 1] = word;
    }
    u16 hi = 0xC;
    u16 lo = 0;
    cf::CfGameManager::getClockTime(&hi, &lo);
    u16 time = (hi << 8) | lo;
    CtrlRemote_GetFileEventIds()->eventTable.mIds920[index] = time;
    u8 flag = getReloadParam0();
    CtrlRemote_GetFileEventIds()->eventTable.mFlags900[index] = flag;
}

// Walks the 32-entry event-id table; for each entry strictly above `lower`
// and at most `upper`, forwards the index to evtFillCharEntry. Only runs when
// `type` equals 0x20 (IFlagEvent handler).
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

// Finds the character-table entry named "vs" + suffix == `key` and packs its
// [type][slot] byte (1 when out of range) into an event command word:
// slot | (value << 10) | (type << 20) | 0x10000000.
// Called from CREvtModelPc.cpp with (name, entryId, slot).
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

// Shuffles the 0x26-byte gEventShuffleOrder table (swap with a random slot for
// every odd index) and marks the event manager busy (+0x6C bit1). Returns 1
// on success; 0 when the manager is missing, the sequence counter is
// running, or the busy flag is already set.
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
    u8 v;
    u32 i;
    u8* p;
    p = gEventShuffleOrder;
    for (i = 0; i < 0x26; i++, p++) {
        if (i & 1) {
            v = *p;
            u32 r = (u32)ml::math::mtRand(0x26);
            if ((r & 1) == 0) {
                r += 1;
                if (r >= 0x26) r = 1;
            }
            *p = gEventShuffleOrder[r];
            gEventShuffleOrder[r] = v;
        }
    }
    gEventMgr->field_0x6C |= 2;
    return 1;
}

// Event-load kick (returns 0 always): validates the manager/sequence state,
// refreshes the CInfoCf settings, checks the file exists, then stores the
// gate object returned by EvtSeqCreateTask and marks the manager busy. When the
// optional arg2 is set the CRI controller is consulted first. Finally the
// path's file extension is trimmed off and the resulting name is matched
// against the 32-entry event-name table, forwarding the index to
// evtFillCharEntry on a hit.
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
    // Remainder nested under the positive gate test: retail branches beq
    // straight to the shared return-0 block when the spawn failed.
    if (gEventMgr->field_0xB0 != 0) {
        if (arg2 != 0) {
            EvtSeqSetStateBit9();
        }
        gEventMgr->field_0x6C |= 1;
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
    return 0;
}

bool evtIsBusyBitSet() {
    cf::CTaskREvent* mgr = gEventMgr;
    if (mgr) {
        return mgr->field_0x6C & 1;
    }
    return 0;
}

// Returns 1 while an event sequence is fully idle: manager present, game
// manager running, no +0x74/+0x6C active flags, no +0xB0 gate, sequence
// counter clean, and no event word pending. Each guard is materialized as a
// 0/1 word (cntlzw/srwi) and AND-accumulated (retail shape).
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

// Tears down the active event sequence: clears the +0xB0 gate object, the
// +0x1D0 word, the +0x6C bit0 flag, notifies the game manager, and clears
// the global event bit when the +0x1BC byte flag is set.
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
        if (&cf::CfGameManager::getGameSubManager()->field_0xF0 != 0) {
            cf::CfGameManager::getGameSubManager()->field_0xF0.flushMpfBuffer();
        }
    }
    if (gEventMgr->field_0x1BC != 0) {
        gmGameFlags &= ~0x02000000;
    }
}

// Event-update kick: when the manager is present and its +0xB0 gate is set,
// poke the sequence processor, run the bit7-gated cleanup, then clear the
// +0x1D0 word and the +0x6C bit4 flag (re-reading the global after the calls
// because they may have replaced the manager).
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

// Builds the 0x1400-byte string table: 0xAE entries of 0x14 bytes, each
// "vs" + suffix from sCTaskREventNameSuffixes. The entry index lives in
// mIdx (reloaded per use - the calls may clobber memory).
void cf::CTaskREvent::Init() {
    this->mBuf = (u8*)mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM2(), 0x1400, 4);
    for (u32 i = 0; i < 0xAE; i++) {
        strcpy((char*)(this->mBuf + this->mIdx * 0x14), "vs");
        strcat((char*)(this->mBuf + this->mIdx * 0x14), sCTaskREventNameSuffixes[i]);
        this->mIdx++;
    }
}

// Loads an SFD movie through the CRI player when the manager is idle
// (mCri == (CLibCri*)-1). `handle` selects the buffer source: a fresh MEM2
// handle vs the scene alloc handle (gmScene->getBaseHandle()). The
// finished player is stored back through the global, re-read after the call
// because it may have been replaced.
void evtStartMoviePlayback(const char* path, bool flag, u32 useMem2) {
    cf::CTaskREvent* mgr = gEventMgr;
    if (mgr != 0 && (u32)mgr->mCri == 0xFFFFFFFF) {
        u32 buffer;
        if (useMem2 != 0) {
            buffer = mtl::MemManager::getHandleMEM2();
        } else {
            buffer = gmScene->getBaseHandle();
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
    // Store through the global again: the call above may have changed it,
    // so retail re-reads gEventMgr instead of reusing the local.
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

// Tears down the active event sequence. Runs only while the manager is
// present and its +0x6C bit0 flag is raised (the `mgr &&` test materializes
// the 0/1 word via the CR1 compare reused from the outer guard - evtIsActiveSeq
// precedent): clears the +0xB0 gate object, the +0x6C bit0 flag and the
// +0x1D0 word, notifies the game manager, then clears the global event bit
// when the +0x1BC byte flag is set. Afterwards cancels the two file handles,
// runs the bit7-gated cleanup, releases the CRI movie player and frees the
// string-table buffer.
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
                if (&cf::CfGameManager::getGameSubManager()->field_0xF0 != 0) {
                    cf::CfGameManager::getGameSubManager()->field_0xF0.flushMpfBuffer();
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
    // Re-read the global (not the local) after the manager section: the calls
    // above may have replaced the manager object.
    if (gEventMgr != 0 && (u32)gEventMgr->mCri != 0xFFFFFFFF) {
        CLibCri::stopMovie(gEventMgr->mCri);
        gEventMgr->mCri = -1;
    }
    if (this->mBuf != 0) {
        mtl::MemManager::deallocate(this->mBuf);
        this->mBuf = 0;
    }
}

// Subtitle entry setup shared by the event-active path and state 4: loads
// the pointer-table entry for the current sequence index, resets the
// per-subtitle floats and derives the scroll rate from the +8/+C words.
inline void cf::CTaskREvent::setupSubtitle() {
    const EvtClockKey* keys = sEvtShuffleClockKeys[gEventShuffleOrder[this->field_0x1D8]];
    double d0 = (double)keys[0].mTime;
    this->field_0x1EC = 0;
    this->field_0x1E8 = 0.0f;
    this->field_0x1EC = 1;
    this->field_0x1E4 = (f32)d0;
    if (keys[1].mFrames > 0) {
        this->field_0x1E8 = (f32)(((double)keys[1].mTime - (double)keys[1].mFrames) /
                                  (double)keys[1].mFrames);
    }
}

// Subtitle clock decomposition: converts the accumulated subtitle time into
// an index/whole/fraction triple and pushes it through the presentation
// helpers. Retail keeps the conversion in 64-bit form.
inline void cf::CTaskREvent::pushSubtitle() {
    s32 t = (s32)this->field_0x1E4;
    s32 sec = t / 1000;
    s32 idx = sec - (sec / 384) * 24;
    // Both scaled products stay live across the presenter calls (retail
    // re-converts `a` after each call, keeping f30/f31 callee-saved).
    f32 a = 0.06f * (f32)(t % 1000);
    f32 b = 60.0f * (a - (f32)(s32)a);
    // Retail leaves r5 unset here (this TU saw an older 2-arg prototype);
    // the real callee takes 3 ints, so pass the 0 every other caller passes.
    cf::CfGameManager::func_80086B5C((u32)(u16)idx, (u32)(u16)(s32)a, 0);
    u8* sda = getGlobalSda();
    ((CTaskEnvironment*)sda)->SetClock((int)(u32)(u16)idx, (int)(u32)(u16)(s32)a, (int)(u32)(u16)(s32)b);
}

void cf::CTaskREvent::Move() {
    // Active-event guard chain: manager present and either a sequence is
    // queued, the gate object is set, or the busy bit is raised.
    cf::CTaskREvent* mgr = gEventMgr;
    int active;
    if (mgr == 0) {
        active = 0;
    } else if (mgr->field_0x1D4 != -1 || mgr->field_0xB0 != 0) {
        active = 1;
    } else if (mgr != 0) {
        active = mgr->field_0x6C & 1;
    } else {
        active = 0;
    }
    if (active != 0 && (gmPauseFlags & 0x01000000) == 0) {
        // Keep the screen alive during an active event.
        CTaskGame_setStreamVol(0.01f * (float)(s32)gStreamVolumeLevel);
    }

    // CRI movie controller upkeep: drop a finished player, tick a live one.
    if ((u32)this->mCri != 0xFFFFFFFF &&
        CLibCri::isMoviePlaying(this->mCri) == 0) {
        this->mCri = -1;
    }
    if ((u32)this->mCri != 0xFFFFFFFF) {
        CLibCri::setMoviePause(this->mCri,
                               cf::CfGameManager::isSceneLoading());
    }

    if (this->field_0x1D4 >= 0) {
        u32 busy = (gEventMgr != 0) ? gEventMgr->field_0x6C & 1 : 0;
        if (busy == 0 && this->field_0x1B4 == 0) {
            // Build the next event name from base + middle + suffix table.
            const char* base = gpEventBaseName;
            this->field_0x1B4 = strlen(base);
            strcpy(this->mNameBuf, base);
            if ((gmPauseFlags & 0x01000000) != 0) {
                const char* mid = "vs00";
                s32 midLen = strlen(mid);
                strcat(this->mNameBuf, mid);
                this->field_0x1B4 += midLen;
                const char* suf = sEvtShuffleNames[gEventShuffleOrder[this->field_0x1D4]];
                s32 sufLen = strlen(suf);
                strcat(this->mNameBuf, suf);
                this->field_0x1B4 += sufLen;
            } else {
                strcat(this->mNameBuf, "vs");
                this->field_0x1B4 += strlen("vs");
                const char* suf = sCTaskREventNameSuffixes[this->field_0x1D4];
                s32 sufLen = strlen(suf);
                strcat(this->mNameBuf, suf);
                this->field_0x1B4 += sufLen;
            }
            strcat(this->mNameBuf, ".rev");
            this->field_0x1B4 += strlen(".rev");
            this->field_0x1D8 = this->field_0x1D4;
            s32 next = this->field_0x1D4 + 1;
            if ((gmPauseFlags & 0x01000000) != 0) {
                this->field_0x1D4 = next;
                if (next >= 0x26) {
                    // Wrap the byte-table index and reshuffle odd slots.
                    gEventMgr->field_0x1D4 = 0;
                    u8* tbl = gEventShuffleOrder;
                    for (u32 i = 0; i < 0x26; i++, tbl++) {
                        if ((i & 1) != 0) {
                            u8 v = *tbl;
                            u32 r = (u32)ml::math::mtRand(0x26);
                            if ((r & 1) == 0) {
                                r += 1;
                                if (r >= 0x26) r = 1;
                            }
                            *tbl = tbl[r];
                            tbl[r] = v;
                        }
                    }
                }
            } else if ((this->field_0x6C & 4) == 0) {
                this->field_0x1D4 = next;
                if (next >= 0xAE) this->field_0x1D4 = 0;
            }
        } else if ((gmPauseFlags & 0x01000000) != 0 && this->field_0xB0 != 0 &&
                   EvtSeqGetStateBit10() != 0) {
            // Event-active path: advance the subtitle clock and set up the
            // current subtitle entry.
            if (!cf::CfGameManager::isSceneLoading()) {
                this->field_0x1E4 = this->field_0x1E4 + this->field_0x1E8;
            }
            setupSubtitle();
            pushSubtitle();
        }
    }

    // ---- tail: info refresh + file-load state machine + battle fade ----
    this->mInfoCf.refreshSettings();
    u32 busy2 = (gEventMgr != 0) ? gEventMgr->field_0x6C & 1 : 0;
    if (busy2 != 0 || this->field_0x1B4 == 0) {
        if (this->field_0xB0 == 0) {
            this->field_0x1BC = 0;
        }
    } else {
        switch (this->field_0x1D0) {
        case EVENT_FILE_STATE_IDLE:
            this->field_0x1D0 = EVENT_FILE_STATE_DELAY;
            this->field_0x1DC = 1;
            break;
        case EVENT_FILE_STATE_DELAY:
            this->field_0x1DC--;
            if (this->field_0x1DC <= 0) {
                if (this->field_0x1C4 != 0) {
                    CDeviceFile::cancel(this->field_0x1C4);
                }
                this->field_0x1D0 = EVENT_FILE_STATE_LOADING;
                this->field_0x1C4 = CDeviceFile::readFile(
                    mtl::MemManager::getHandleMEM2(), this->mNameBuf, this, 0,
                    0x18000);
            }
            break;
        case EVENT_FILE_STATE_LOADED:
            if ((gmGameFlags & 0x04000000) != 0) break;
            gmGameFlags |= 0x02000000;
            if ((gmGameFlags & 0x00800000) == 0) break;
            this->field_0x1D0 = EVENT_FILE_STATE_START_SEQ;
            // fallthrough
        case EVENT_FILE_STATE_START_SEQ:
            if ((gmPauseFlags & 0x01000000) != 0) {
                evtStartSeqFromPath(this->mNameBuf, 1, (this->field_0x6C >> 1) & 1);
                this->field_0x6C = this->field_0x6C & 7;
                setupSubtitle();
                pushSubtitle();
            } else {
                evtStartSeqFromPath(this->mNameBuf, 1, 0);
                this->field_0x1BC = 1;
            }
            // Reset the name buffer to the idle base string and re-arm.
            {
                const char* idle = "";
                this->field_0x1B4 = strlen(idle);
                strcpy(this->mNameBuf, idle);
                this->field_0x6C = this->field_0x6C & ~0x10;
                gmGameFlags |= 0x02000000;
                this->field_0x1D0 = EVENT_FILE_STATE_IDLE;
            }
            break;
        }
    }

    // Delayed game-manager notification countdown.
    if (this->field_0x1B8 > 0) {
        this->field_0x1B8--;
        if (this->field_0x1B8 == 0) {
            if (cf::CfGameManager::getGameSubManager() != 0) {
                if (&cf::CfGameManager::getGameSubManager()->field_0xF0 != 0) {
                    cf::CfGameManager::getGameSubManager()->field_0xF0.flushMpfBuffer();
                }
            }
        }
    }

    // Report the CRI playing state to the scene.
    u32 playing = 0;
    if ((u32)this->mCri != 0xFFFFFFFF) {
        cf::CTaskREvent* m2 = gEventMgr;
        u32 st;
        if (m2 == 0 || (u32)m2->mCri == 0xFFFFFFFF) {
            st = 0;
        } else {
            st = CLibCri::isMovieGlobalPaused(m2->mCri);
        }
        playing = (st != 0) ? 1 : 0;
    }
    gmScene->setStopFlag(playing);

    // Frame-time tracking: watch for stalls while the game manager idles.
    s32 cur = CTaskGame_getStreamPos();
    EvtSeqSetStateBit18(0);
    if (cur >= 0) {
        if (CTaskGame_isStreamPaused() == 0 && (this->field_0x6C & 0x100) == 0 &&
            (gmPauseFlags & 0x01000000) == 0 &&
            cf::CfGameManager::isSceneLoading() == 0) {
            if (this->field_0x1F0 == (u32)cur) {
                this->field_0x1F4++;
            } else {
                this->field_0x1F4 = 0;
            }
            if (EvtSeqGetCounter100() >= 5) {
                if (this->field_0x1F4 >= 2) {
                    this->field_0x6C |= 0x200;
                    EvtSeqSetStateBit18(1);
                } else if ((this->field_0x6C & 0x200) != 0) {
                    if (EvtSeqGetCounter104() > cur) {
                        EvtSeqSetStateBit18(1);
                    } else {
                        this->field_0x6C &= ~0x200;
                    }
                }
            }
        }
    }
    this->field_0x1F0 = cur;

    // Battle fade: detect actors in battle-fade state while the global bit
    // allows it, then drive the fade virtuals in the matching direction.
    u32 battleFade = 0;
    if ((gmGameFlags & 0x04000000) != 0) {
cf::CVisionSub* bt = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (bt != 0 && (bt->field_824 & 0x00020000) != 0) {
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getGimmickListHead()->begin();
                 it != cf::CfGameManager::getGimmickListHead()->end(); it++) {
                cf::CfObjectPc* pc = getCfObjectPc(static_cast<cf::CfObjectMove*>(*it));
                if (pc != 0) {
                    CScnItemModelNw4r* model = pc->mSubObj98;
                    if (model != 0 && (model->flags7A4 & 0x10) != 0) {
                        battleFade = 1;
                    }
                }
            }
        }
    }

    if ((((this->field_0x6C >> 21) & 1) ^ battleFade) != 0) {
        if (battleFade != 0) {
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getGimmickListHead()->begin();
                 it != cf::CfGameManager::getGimmickListHead()->end(); it++) {
                cf::CfObjectPc* pc = getCfObjectPc(static_cast<cf::CfObjectMove*>(*it));
                if (pc != 0) pc->CfObject_syncModelRate(0.99f);
            }
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getGimmickList()->begin();
                 it != cf::CfGameManager::getGimmickList()->end(); it++) {
                cf::CfObjectEne* ad = getEffOwner__(*it);
                if (ad != 0) {
                    u32 o0, o1, o2, o3;
                    Tok_Unpack(ad->mTarget70, &o0, &o1, &o2, &o3);
                    if (!(o1 == 1 && o2 == 0x3b)) {
                        ad->CfObject_syncModelRate(0.99f);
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
                if (pc != 0) pc->CfObject_syncModelRate(0.0f);
            }
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getGimmickList()->begin();
                 it != cf::CfGameManager::getGimmickList()->end(); it++) {
                cf::CfObjectEne* ad = getEffOwner__(*it);
                if (ad != 0) {
                    u32 o0, o1, o2, o3;
                    Tok_Unpack(ad->mTarget70, &o0, &o1, &o2, &o3);
                    if (!(o1 == 1 && o2 == 0x3b)) {
                        ad->CfObject_syncModelRate(0.0f);
                    }
                }
            }
            CTaskLOD::activateLOD(3);
            CTaskLOD::activateLOD(4);
            CTaskLOD::activateLOD(5);
        }
    }
    if (battleFade != 0) {
        this->field_0x6C |= 0x400;
    } else {
        this->field_0x6C &= ~0x400;
    }
}

void cf::CTaskREvent::Draw() {
    updateBusyDimming(0);
    syncBusyDimming(0);
}

// Event busy/dimming driver: recomputes the busy state from the global event
// bitfields (and the task game state), syncs the task's +0x6C bit5 to it,
// then runs the dimming/auto-sleep countdowns and refreshes the camera
// object's position when the game manager is idle.
// True when any bit of `mask` is set in a flag word.
static inline bool anyFlag(const u32& flags, u32 mask) {
    return (flags & mask) != 0;
}

void cf::CTaskREvent::updateBusyDimming(int arg) {
    int busy = anyFlag(gmGameFlags, 0x02440000);
    if (anyFlag(gmPauseFlags, 0x00001000)) {
        busy = 0;
    }
    if (anyFlag(gmPauseFlags, 0x01000000)) {
        busy = CTaskGame::isMoveFuncActive();
    }
    if (busy != 0) {
        if (anyFlag(gmGameFlags, 0x00040000) &&
            Class_80296898::getInstance()->mConfigData[0x20] == 0) {
            busy = 0;
        }
        if (!anyFlag(gmGameFlags, 0x02040000) &&
            anyFlag(gmGameFlags, 0x00400000) &&
            anyFlag(gmGameFlags, 0x10000000)) {
            busy = 0;
        }
        if (anyFlag(gmPauseFlags, 0x20000000) || TalkWin_IsActive_CD24() != 0) {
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

// Event-busy kick: while the game-manager state flag disagrees with the
// task's +0x6C bit7, push bit7 to match, and when bit6 (auto-sleep) is clear
// reset the frame target and bump the task manager (updateBusyDimming). The
// manager-idle branch only bumps when bit6 is set. The two bit6-guarded
// blocks share the flag re-test shape (see setAutoSleepFlag).
void cf::CTaskREvent::syncBusyDimming(int arg) {
    bool flag = cf::CfGameManager::isSceneLoading();
    u32 flags = this->field_0x6C;
    // Retail tests with xor. (flag ^ bit7); branch when different.
    if ((flag ^ ((flags >> 7) & 1)) != 0 || arg != 0) {
        if (flag != 0) {
            this->field_0x6C |= 0x80;
        } else {
            this->field_0x6C &= ~0x80;
        }
        // if/else-if with the shared bit6 condition reproduces the retail
        // cross-jump: the then-branch's bit6 failure branches into the
        // else-if's entry, whose flag re-test bails that path.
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

// Sets the +0x6C bit6 auto-sleep flag to match `arg` and reconfigures the
// dimming/frame-target state. When bit6 already equals `arg` nothing is done.
// While `arg` is set, bit8 (0x100) gates the sleep/dimming reset; the two
// bit8-guarded tails share the arg re-test shape (see syncBusyDimming).
void cf::CTaskREvent::setAutoSleepFlag(u32 arg) {
    // Retail compares with xor. (arg ^ bit6); the whole body is skipped when
    // they are equal (retail `beq` to the epilogue).
    if ((arg ^ ((this->field_0x6C >> 6) & 1)) != 0) {
        if (arg != 0) {
            u32 v = this->field_0x6C;
            this->field_0x6C = v | 0x40;
        } else {
            u32 v = this->field_0x6C;
            this->field_0x6C = v & ~0x40;
        }
        if (arg == 0) {
            gAutoSleepState = 2;
            gEventFrameCounter[0] = CDeviceVI::getTargetFramerate() * 300;
        }
        // if/else-if with the shared bit7 (0x80) condition reproduces the
        // retail cross-jump (then-branch bit7 failure branches into the
        // else-if entry).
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

// Render-before hook: if the event manager's CRI player is idle, copy the
// current view's rect into our player. Skips when this task or the manager
// holds a live CRI controller.
void cf::CTaskREvent::cbRenderBefore(CScn*) {
    if ((u32)this->mCri == 0xFFFFFFFF) return;
    CView* view = CView::getCurrentView();
    cf::CTaskREvent* mgr = gEventMgr;
    u32 result;
    // if/else-if chain laid out zero-first: each failed guard falls through
    // to its own li r3,0 block (retail shape).
    if (mgr == 0) {
        result = 0;
    } else if ((u32)mgr->mCri == 0xFFFFFFFF) {
        result = 0;
    } else {
        result = CLibCri::isMovieGlobalPaused(mgr->mCri);
    }
    if (result != 0) return;
    ml::CRect rect;
    CView::fitRectToView(rect, view);
    CLibCri::renderMovie(this->mCri, rect);
}

// CDeviceVICb begin-frame callback. Throttles the task-manager update count toward the PAL/NTSC
// frame target while the event manager is idle.
void cf::CTaskREvent::viBeginFrame() {
    if (CGame::getInstance() == 0) return;
    CGame::setTaskManagerUpdateCount(1);
    if (CTaskGame_playTimeGate() == 0) return;
    if (this->field_0xB0 == 0) return;
    // The 800829B8 check and the global bit test form an && gate, laid out
    // (beq body; b end) per the CSysWinSelect/CCol6Hint scheme. A plain
    // if/else lets MWCC merge the return block, losing that branch.
    if (cf::CfGameManager::isSceneLoading() == 0 &&
        (gmPauseFlags & 0x01000000) == 0) {
        goto body;
    }
    return;
body:
    {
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
}

// Async file-event handler (IWorkEvent callback):
// only processes events for the handle stored in field_0x1C4. On a load
// event walks the loaded data buffer's linked records for the id-3 record,
// then scans its sub-entries for the event-id pair; a hit raises the global
// event bit, a miss clears it and notifies the game manager. Non-load events
// just build the base event-name string.
bool cf::CTaskREvent::OnFileEvent(CEventFile* pEventFile) {
    const char* s;
    // Nested under the handle-equality check so MWCC sinks the single
    // "return 0" to the function tail (matches retail layout).
    // found is declared (zeroed) before the flag stores so its 0 constant
    // is reused for field_0x1C4 / field_0x1D0 writes.
    if (pEventFile->mFileHandle == this->field_0x1C4) {
        this->field_0x1C4 = 0;
        if (pEventFile->unk0 == 1) {
            EvtSeqXorSeqBuffer(pEventFile->mName,
                               static_cast<EvtC450Buf*>(pEventFile->field_10), 0x8000);
            CTaskREventDataBuf* buf = static_cast<CTaskREventDataBuf*>(pEventFile->field_10);
            // Zeroed here so MWCC re-emits the constant after the call
            // (retail keeps the 0 live in the same register across the walk).
            CTaskREventDataEntry* found = 0;
            CTaskREventDataEntry* entry = reinterpret_cast<CTaskREventDataEntry*>(
                reinterpret_cast<u8*>(buf) + buf->field_0x8);
            // Walk the linked records until terminator (-1) or the id-3 record.
            // while-form rotates the loop so the -1 test sits at the bottom
            // (matches retail layout).
            while (entry->field_0x0 != -1) {
                if (entry->field_0x0 == 3) {
                    found = entry;
                    break;
                }
                entry = reinterpret_cast<CTaskREventDataEntry*>(
                    reinterpret_cast<u8*>(entry) + entry->field_0x4);
            }
            // Retail nests the scan under "found != 0" and sinks the
            // found==0 flag-set block below the loop.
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
                            // Retail zero-narrows both ids to 16 bits
                            // (clrlwi) before the shared-header call.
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
            this->field_0x1B4 = strlen(s);
            strcpy(this->mNameBuf, s);
            this->field_0x1D0 = EVENT_FILE_STATE_IDLE;
            return true;
        }
    }
    return false;
}

// Allocates a CTaskREvent (size 0x1F8) from the work-thread heap and
// registers it into pParent.
cf::CTaskREvent* cf::CTaskREvent::create(CProcess* pParent, CScnNw4r* pScene, CView* pView) {
    CTaskREvent* task = new (CWorkThreadSystem::getWorkMem()) CTaskREvent(pScene, pView);
    task->Regist(pParent, false);
    return task;
}

void CDeviceVICb::viAfterDrawDone() {}

void CDeviceVICb::viBeforeDrawDone() {}

// --- CTTask<cf::CTaskREvent> out-of-line specializations ---
// The canonical declared-only template emits no bodies; these explicit
// specializations produce the retail standalone Move/Draw symbols (placed
// where retail emits them, after the CDeviceVICb inline virtuals).
template<>
void CTTask<cf::CTaskREvent>::Move() {
    if (mMoveFunc) {
        (static_cast<cf::CTaskREvent*>(this)->*mMoveFunc)();
    }
}

template<>
void CTTask<cf::CTaskREvent>::Draw() {
    if (mDrawFunc) {
        (static_cast<cf::CTaskREvent*>(this)->*mDrawFunc)();
    }
}

cf::CTaskREvent* gEventMgr;
s32 gAutoSleepState;
s32 gEventFrameCounter[2];

const char* gpEventBaseName =
    "/ev/realtime/";
u32 gStreamVolumeLevel = 100;
