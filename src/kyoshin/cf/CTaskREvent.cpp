#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include <types.h>
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include <string.h>
#include "kyoshin/cf/CTaskREvent.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/CInfoCf.hpp"
#include "kyoshin/ResToken.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CTaskEnvironment.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceVICb.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/CTalkWindow.hpp"

// Clock keys of the shuffled event list: the time of day the event starts at
// (thousandths of an hour, 24000 and more on the next day) and the frames taken to reach it, -1 terminated.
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
const char* sOutfitEventNames[32] = {
    "01040100", "01110100", "01170100", "01180100", "02240100", "03100100", "05170100", "05210100",
    "06030100", "07160100", "09260100", "09280100", "11100100", "12040100", "14160100", "15150100",
    "16010100", "06090100", "14160100", "14160100", "14160100", "14160100", "14160100", "14160100",
    "14160100", "14160100", "14160100", "14160100", "14160100", "14160100", "14160100", "14160100",
};

// name-guess: the value of FLAG_SCENARIO at which each of them is recorded (FlagEvent1).
const s16 sOutfitEventScenario[32] = {
    4, 10, 14, 15, 35, 56, 98, 101, 102, 141, 213, 214, 253, 271, 338, 357,
    358, 116, 338, 338, 338, 338, 338, 338, 338, 338, 338, 338, 338, 338, 338, 338
};

namespace cf {}
using namespace cf;


class CEventFile;

// Dimming may start after 2 frames and the Wii Remote may sleep after 300 seconds.
static inline void restartSleepTimers() {
    gDimmingCountdown = 2;
    gAutoSleepCountdown[0] = CDeviceVI::getTargetFramerate() * 300;
}

static inline void flushMapMpfBuffer() {
    if (cf::CfGameManager::getMap() != nullptr) {
        if (&cf::CfGameManager::getMap()->mMpf != nullptr) {
            cf::CfGameManager::getMap()->mMpf.markDirty();
        }
    }
}

// Becomes the event manager, listens to flag events, joins the scene's render
// callbacks and keeps the Wii Remote from sleeping and the screen from dimming while
// the event runs.
cf::CTaskREvent::CTaskREvent(CScnNw4r* pScene, CView* pView)
    : field_0x64(0), field_0x68(0), mEventFlags(0) {
    mSequence = nullptr;
    mFileName.clear();
    mFlushDelay = 0;
    mListEvent = 0;
    mOtherFile = nullptr;
    mCheckFile = nullptr;
    mEventNames = nullptr;
    mEventNameCount = 0;
    mFileState = EVENT_FILE_STATE_IDLE;
    mListIndex = -1;
    mCurrentIndex = 0;
    mStartDelay = 0;
    mMovie = -1;
    mClock = 0.0f;
    mClockSpeed = 0.0f;
    mClockKey = 0;
    mStreamPos = 0;
    mStallFrames = 0;
    gEventMgr = this;
    addFlagEvent(this);
    pScene->addRenderCB(this, 6, 0);

    WPADSetAutoSleepTime(5);
    VIEnableDimming(1);
    VISetTimeToDimming(0);

    mEventFlags |= FLAG_DIMMING;
    restartSleepTimers();
}

// Undoes the constructor.
cf::CTaskREvent::~CTaskREvent() {
    cf::CfGameManager::getScene()->removeRenderCB(this);
    removeFlagEvent(this);

    WPADSetAutoSleepTime(5);
    VIEnableDimming(1);
    VISetTimeToDimming(0);

    gEventMgr = nullptr;
}

// Whether an event sequence is active: one is chosen, loaded or running.
bool cf::CTaskREvent::isActiveSeq() {
    if (gEventMgr == nullptr) return false;
    if (gEventMgr->mListIndex != -1) return true;
    if (gEventMgr->mSequence != nullptr) return true;
    if (isSequenceRunning()) return true;
    return false;
}

// The stream volume setting as a factor.
float evtCalcStreamVolume() {
    return 0.01f * (float)(s32)gStreamVolumeLevel;
}

const char* evtGetBaseNameAddr() { return gpEventBaseName; }

cf::CTaskREvent* cf::CTaskREvent::getInstance() { return gEventMgr; }
void setAutoSleep(u32 enable) {
    if (!gEventMgr) return;
    gEventMgr->setAutoSleepFlag(enable);
}

// When the story goes on: records the outfits for every event of the table above `oldValue` and at most `value`.
void cf::CTaskREvent::FlagEvent1(int id, int value, int oldValue) {
    if (id != FLAG_SCENARIO) return;
    for (u32 i = 0; i < 32; i++) {
        s16 scenario = sOutfitEventScenario[i];
        if (scenario > oldValue && scenario <= value) {
            evtStoreOutfits(i);
        }
    }
}

void CEventDataTable::init() {
    for (int i = 0; i < 32; i++) {
        mClock[i] = 12 << 8;
        mWeather[i] = 0;
        for (int k = 0; k < 8; k++) {
            mWeapons[i][k] = 0;
            for (int n = 0; n < 5; n++) {
                mOutfits[i][k][n] = 1;
            }
        }
    }
}

// Records what the party wears for one event, and the clock and the weather.
void evtStoreOutfits(u32 index) {
    for (s32 charaId = 1; charaId < 8; charaId++) {
        for (s32 slot = 0; slot <= cf::CtrlObjectParamEquipStats::SLOT_LEGG; slot++) {
            cf::CtrlObjectParamWork::getInstance()->eventTable.mOutfits[index][charaId - 1][slot] =
                cf::CfGameManager::getCharSlotRes(charaId, slot) >> 10;
        }
        u32 weapon = cf::CfGameManager::getCharSlotRes(charaId, cf::CtrlObjectParamEquipStats::SLOT_WEAPON);
        cf::CtrlObjectParamWork::getInstance()->eventTable.mWeapons[index][charaId - 1] = weapon;
    }
    u16 hour = 12;
    u16 minute = 0;
    cf::CfGameManager::getClockTime(&hour, &minute);
    cf::CtrlObjectParamWork::getInstance()->eventTable.mClock[index] = (hour << 8) | minute;
    cf::CtrlObjectParamWork::getInstance()->eventTable.mWeather[index] = getWeather();
}

// Resource token of what a character wore at a recorded event; `part` counts from 1.
u32 evtGetOutfitToken(const char* eventName, u32 charaId, u32 part) {
    int index = -1;
    for (u32 i = 0; i < 32; i++) {
        ml::FixStr<32> name("vs");
        name += sOutfitEventNames[i];
        if (strcmp(name.c_str(), eventName) == 0) {
            index = i;
            break;
        }
    }
    u32 variant = cf::CtrlObjectParamWork::getInstance()->eventTable.mOutfits[index][charaId - 1][part - 1];
    if (variant == 0) variant = 1;
    if (variant > 99) variant = 1;
    if (charaId == cf::CHARA_FIORA_MECHON && variant == 1) variant = 4;
    return (charaId << 20) | ((u32)RES_KIND_MODEL_PC << 27) | (variant << 10) | part;
}

// Resource token of the weapon a character had at a recorded event, 0 when the event is unknown.
int evtGetWeaponToken(const char* eventName, u32 charaId) {
    int index = -1;
    for (u32 i = 0; i < 32; i++) {
        ml::FixStr<32> name("vs");
        name += sOutfitEventNames[i];
        if (strcmp(name.c_str(), eventName) == 0) {
            index = i;
            break;
        }
    }
    if (index < 0) return 0;
    return cf::CtrlObjectParamWork::getInstance()->eventTable.mWeapons[index][charaId - 1];
}

bool isEventPending() {
    if (gEventMgr == nullptr) return false;
    bool result = false;
    if (gEventMgr->mListEvent != 0 ||
        (gEventMgr->mListIndex >= 0 && (gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0)) {
        result = true;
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
int cf::CTaskREvent::beginShuffledSeq() {
    if (gEventMgr == nullptr) return 0;
    if (gEventMgr->mListIndex >= 0) return 0;
    if (isSequenceRunning()) return 0;
    gEventMgr->mListIndex = 0;
    shuffleEvents();
    gEventMgr->mEventFlags |= cf::CTaskREvent::FLAG_HOLD_START;
    return 1;
}

// Records the outfits for the event whose name is the file name of `path` without its extension.
static inline void storeOutfitsFromPath(const char* path) {
    ml::FixStr<32> file(ml::CPathUtil::getFilePtrFromPath(path));
    int trim = 4;
    if (file.size() < 4) trim = file.size();
    if (trim > 0) {
        file.mLength -= trim;
        file.mString[file.mLength] = '\0';
    }
    for (u32 i = 0; i < 32; i++) {
        ml::FixStr<32> name("vs");
        name += sOutfitEventNames[i];
        if (file == name.c_str()) {
            evtStoreOutfits(i);
            break;
        }
    }
}

// Starts the event file `path` when the manager is free and the file exists, and
// fills its character data. Always returns 0.
int cf::CTaskREvent::startSeqFromPath(const char* path, int force, int hold) {
    if (gEventMgr == nullptr) return 0;
    if (force == 0 && gEventMgr->mListIndex >= 0) return 0;
    gEventMgr->mInfoCf.refreshSettings();
    if ((gEventMgr->mInfoCf.mFlags & CInfoCf::FLAG_CAN_START) == 0) {
        gEventMgr->mInfoCf.InfoCfNoopVirt();
        return 0;
    }
    if (CDeviceFile::getFileSize(path, 1) < 0) return 0;
    if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0) {
        CTaskGame::closeStream();
    }
    gEventMgr->mListEvent = 0;
    gEventMgr->mSequence =
        CTaskREvtSequence::create(gEventMgr, path);
    if (gEventMgr->mSequence != nullptr) {
        if (hold != 0) {
            CTaskREvtSequence::holdStart();
        }
        gEventMgr->mEventFlags |= cf::CTaskREvent::FLAG_SEQUENCE;
        storeOutfitsFromPath(path);
    }
    return 0;
}

bool cf::CTaskREvent::isSequenceRunning() {
    if (gEventMgr != nullptr) {
        return gEventMgr->mEventFlags & cf::CTaskREvent::FLAG_SEQUENCE;
    }
    return false;
}

// Whether no event sequence is loaded, running or waiting and the game
// manager is running.
bool cf::CTaskREvent::isFullyIdle() {
    if (gEventMgr == nullptr) return false;
    if (!cf::CfGameManager::isManagerInitialized()) return false;
    bool result = gEventMgr->mInfoCf.mFlags & CInfoCf::FLAG_CAN_START;
    if (result) {
        result = !isSequenceRunning();
    }
    if (result) {
        result = !gEventMgr->mSequence;
    }
    if (result) {
        result = !CTaskREvtSequence::getInstance();
    }
    if (result) {
        result = !gEventMgr->mFileState;
    }
    return result;
}

// Ends the active event sequence and tells the game manager. The global event bit is
// cleared too when this event has set it.
static inline void stopSequence() {
    if (gEventMgr == nullptr) return;
    if (!cf::CTaskREvent::isSequenceRunning()) return;
    if (gEventMgr->mSequence != nullptr) {
        gEventMgr->mSequence->SetRemove();
        gEventMgr->mSequence = nullptr;
        gEventMgr->mFileState = cf::CTaskREvent::EVENT_FILE_STATE_IDLE;
    }
    gEventMgr->mEventFlags &= ~cf::CTaskREvent::FLAG_SEQUENCE;
    flushMapMpfBuffer();
    if (gEventMgr->mListEvent != 0) {
        gmGameFlags &= ~GAME_FLAG_REALTIME_EVENT;
    }
}

void cf::CTaskREvent::endSequence() { stopSequence(); }

// Asks the running sequence to end and closes its sound stream. The manager is read again
// after the calls, which may have replaced it.
void cf::CTaskREvent::skipSequence() {
    if (gEventMgr == nullptr) return;
    if (gEventMgr->mSequence == nullptr) return;
    CTaskREvtSequence::requestFinish(1);
    if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0) {
        CTaskGame::closeStream();
    }
    gEventMgr->mFileState = cf::CTaskREvent::EVENT_FILE_STATE_IDLE;
    gEventMgr->mEventFlags &= ~cf::CTaskREvent::FLAG_UNKNOWN_10;
}

// Builds the names of all events: "vs" + suffix.
void cf::CTaskREvent::Init() {
    mEventNames = static_cast<char(*)[0x14]>(mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM2(), 0x1400, 4));
    for (u32 i = 0; i < ARRAY_SIZE(sCTaskREventNameSuffixes); i++) {
        strcpy(mEventNames[mEventNameCount], "vs");
        strcat(mEventNames[mEventNameCount], sCTaskREventNameSuffixes[i]);
        mEventNameCount++;
    }
}

// Plays an SFD movie when none is loaded. Its buffer comes from MEM2 or from the
// scene's heap.
void cf::CTaskREvent::startMovie(const char* path, bool globalPause, u32 useMem2) {
    if (gEventMgr != nullptr && (u32)gEventMgr->mMovie == 0xFFFFFFFF) {
        u32 heap;
        if (useMem2 != 0) {
            heap = mtl::MemManager::getHandleMEM2();
        } else {
            heap = cf::CfGameManager::getScene()->getBaseHandle();
        }
        s32 cri = CLibCri::startMovie(
            path, mtl::MemManager::getHandleMEM2(), heap, globalPause, false);
        gEventMgr->mMovie = cri;
    }
}

void cf::CTaskREvent::stopMovie() {
    if (gEventMgr == nullptr) return;
    s32 cri = gEventMgr->mMovie;
    if ((u32)cri == 0xFFFFFFFF) return;
    CLibCri::stopMovie(cri);
    // The calls above may have replaced the manager.
    gEventMgr->mMovie = -1;
}

bool cf::CTaskREvent::isMoviePaused() {
    if (gEventMgr == nullptr) {
        return false;
    }
    s32 cri = gEventMgr->mMovie;
    if ((u32)cri == 0xFFFFFFFF) {
        return false;
    }
    return CLibCri::isMovieStartPaused(cri);
}

bool cf::CTaskREvent::hasMoviePlayer(void) {
    if (gEventMgr == nullptr) return false;
    return gEventMgr->mMovie != -1;
}

void cf::CTaskREvent::clearMoviePause() {
    if (!gEventMgr) return;
    s32 cri = gEventMgr->mMovie;
    if ((u32)cri == 0xFFFFFFFF) return;
    CLibCri::releaseMovieStart(cri);
}

void evtReleaseSeqStart() { cf::CTaskREvtSequence::releaseStart(); }

// Ends the active event sequence as CTaskREvent::endSequence does, then cancels the two
// files, releases the movie player and frees the name table.
void cf::CTaskREvent::Term() {
    stopSequence();
    if (mOtherFile != nullptr) {
        CDeviceFile::cancel(mOtherFile);
        mOtherFile = nullptr;
    }
    if (mCheckFile != nullptr) {
        CDeviceFile::cancel(mCheckFile);
        mCheckFile = nullptr;
    }
    if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0) {
        CTaskGame::closeStream();
    }
    stopMovie();
    if (mEventNames != nullptr) {
        mtl::MemManager::deallocate(mEventNames);
        mEventNames = nullptr;
    }
}

// Puts the clock on the first key of the event that is starting and heads for the second one.
inline void cf::CTaskREvent::startClock() {
    const s32* keys = sEvtShuffleClockKeys[gEventShuffleOrder[mCurrentIndex]];
    mClockKey = 0;
    mClock = keys[mClockKey * 2];
    mClockSpeed = 0.0f;
    mClockKey++;
    if (keys[mClockKey * 2 + 1] > 0) {
        mClockSpeed = ((f32)keys[mClockKey * 2] - mClock) / (f32)keys[mClockKey * 2 + 1];
    }
}

// Once the clock reaches the current key, heads for the next one or stops after the last.
inline void cf::CTaskREvent::updateClockSpeed() {
    const s32* keys = sEvtShuffleClockKeys[gEventShuffleOrder[mCurrentIndex]];
    s16 key = mClockKey;
    if ((s32)mClock >= keys[key * 2]) {
        if (keys[(key + 1) * 2 + 1] > 0) {
            mClockKey++;
            mClockSpeed = ((f32)keys[mClockKey * 2] - mClock) / (f32)keys[mClockKey * 2 + 1];
        } else {
            mClockSpeed = 0.0f;
        }
    }
}

inline void cf::CTaskREvent::setClock() {
    f32 second;
    s32 hour = (s32)mClock;
    hour = hour / 1000 % 24;
    f32 minute = 0.06f * (f32)((s32)mClock % 1000);
    second = 60.0f * (minute - (f32)(s32)minute);
    cf::CfGameManager::setClock((u16)hour, (u16)(s32)minute, 0);
    CTaskEnvironment::getInstance()->SetClock((u16)hour, (u16)(s32)minute, (u16)(s32)second);
}

static inline void setPartyTransparency(f32 transparency) {
    for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getPcList()->begin();
         it != cf::CfGameManager::getPcList()->end(); it++) {
        cf::CfObjectPc* pc = getCfObjectPc(*it);
        if (pc != nullptr) {
            pc->setTransparency(transparency);
        }
    }
}

void cf::CTaskREvent::Move() {
    if (isActiveSeq() && (gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0) {
        // The volume of the stream follows the event.
        CTaskGame::setStreamVolume(evtCalcStreamVolume());
    }

    // Drop a finished movie, pause a running one with the scene.
    if ((u32)mMovie != 0xFFFFFFFF && !CLibCri::isMoviePlaying(mMovie)) {
        mMovie = -1;
    }
    if ((u32)mMovie != 0xFFFFFFFF) {
        CLibCri::setMoviePause(mMovie, cf::CfGameManager::isSceneStopped());
    }

    if (mListIndex >= 0) {
        if (!isSequenceRunning() && mFileName.empty()) {
            // Next event of the list: "/ev/realtime/vs<name>.rev".
            mFileName = gpEventBaseName;
            if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) {
                mFileName += "vs00";
                mFileName += sEvtShuffleNames[gEventShuffleOrder[mListIndex]];
            } else {
                mFileName += "vs";
                mFileName += sCTaskREventNameSuffixes[mListIndex];
            }
            mFileName += ".rev";
            mCurrentIndex = mListIndex;
            if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) {
                if (++mListIndex >= ARRAY_SIZE(sEvtShuffleNames)) {
                    gEventMgr->mListIndex = 0;
                    shuffleEvents();
                }
            } else if ((mEventFlags & FLAG_REPEAT) == 0) {
                if (++mListIndex >= ARRAY_SIZE(sCTaskREventNameSuffixes)) {
                    mListIndex = 0;
                }
            } else if (mSequence != nullptr) {
                // The branch is empty, its condition is a guess.
                (void)0;
            }
        } else if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0 && mSequence != nullptr &&
                   CTaskREvtSequence::isStarted()) {
            if (!cf::CfGameManager::isSceneStopped()) {
                mClock += mClockSpeed;
            }
            updateClockSpeed();
            setClock();
        }
    }

    mInfoCf.refreshSettings();
    if (!isSequenceRunning() && !mFileName.empty()) {
        switch (mFileState) {
        case EVENT_FILE_STATE_IDLE:
            mFileState = EVENT_FILE_STATE_DELAY;
            mStartDelay = 1;
            break;
        case EVENT_FILE_STATE_DELAY:
            if (--mStartDelay <= 0) {
                mFileState = EVENT_FILE_STATE_LOADING;
                if (mCheckFile != nullptr) {
                    CDeviceFile::cancel(mCheckFile);
                }
                mCheckFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), mFileName.c_str(), this, 0,
                                                    0x8000);
            }
            break;
        case EVENT_FILE_STATE_LOADED:
            if (gmGameFlags.test(GAME_FLAG_MAP_JUMP)) break;
            gmGameFlags |= GAME_FLAG_REALTIME_EVENT;
            if (!gmGameFlags.test(GAME_FLAG_FIELD_READY)) break;
            mFileState = EVENT_FILE_STATE_START_SEQ;
            // fallthrough
        case EVENT_FILE_STATE_START_SEQ:
            if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) {
                startSeqFromPath(mFileName.c_str(), 1, (mEventFlags & FLAG_HOLD_START) != 0);
                mEventFlags &= ~FLAG_HOLD_START;
                startClock();
                setClock();
            } else {
                startSeqFromPath(mFileName.c_str(), 1, 0);
                mListEvent = 1;
            }
            mFileName = "";
            mEventFlags &= ~FLAG_UNKNOWN_10;
            gmGameFlags |= GAME_FLAG_REALTIME_EVENT;
            mFileState = EVENT_FILE_STATE_IDLE;
            break;
        }
    } else if (mSequence == nullptr) {
        mListEvent = 0;
    }

    // The Mpf buffer of the map is flushed when the delay is over.
    if (mFlushDelay > 0) {
        if (--mFlushDelay == 0) {
            flushMapMpfBuffer();
        }
    }

    // The models are not drawn while a movie plays.
    CScn* scene = cf::CfGameManager::getScene();
    bool playing = mMovie != -1;
    if (playing) playing = !isMoviePaused();
    scene->setModelDrawEnabled(!playing);

    // When the sound stream stands still, the sequence waits until the stream has caught up with it.
    s32 cur = CTaskGame::getStreamPos();
    CTaskREvtSequence::setWaitForStream(false);
    if (cur >= 0 && !CTaskGame::isStreamPaused() && (mEventFlags & FLAG_CATCHING_UP) == 0 &&
        (gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0 && !cf::CfGameManager::isSceneStopped()) {
        if (cur == mStreamPos) {
            mStallFrames++;
        } else {
            mStallFrames = 0;
        }
        if (CTaskREvtSequence::getStepFrame() >= 5) {
            if (mStallFrames >= 2) {
                mEventFlags |= FLAG_STREAM_STALLED;
                CTaskREvtSequence::setWaitForStream(true);
            } else if ((mEventFlags & FLAG_STREAM_STALLED) != 0) {
                if (CTaskREvtSequence::getFrame() > cur) {
                    CTaskREvtSequence::setWaitForStream(true);
                } else {
                    mEventFlags &= ~FLAG_STREAM_STALLED;
                }
            }
        }
    }
    mStreamPos = cur;

    // During the vision of a fatal attack the party and the enemies are almost invisible while a member of the party
    // is drawn in monochrome.
    u32 battleFade = 0;
    if ((gmGameFlags & GAME_FLAG_VISION_EVENT) != 0) {
        cf::CVisionSub* vision = cf::CBattleManager::getInstance()->getActiveVision();
        if (vision != nullptr && (vision->mFlags & cf::CVisionSub::VISION_FATAL) != 0) {
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getPcList()->begin();
                 it != cf::CfGameManager::getPcList()->end(); it++) {
                cf::CfObjectPc* pc = getCfObjectPc(*it);
                if (pc != nullptr) {
                    CScnItemModelNw4r* model = pc->mModel;
                    if (model != nullptr && model->mFlags.test(SCN_MODEL_MONOCHROME)) {
                        battleFade = 1;
                    }
                }
            }
        }
    }

    if ((battleFade ^ mEventFlags.test(FLAG_ACTORS_FADED)) != 0 || battleFade != 0) {
        if (battleFade != 0) {
            setPartyTransparency(0.99f);
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getEnemyList()->begin();
                 it != cf::CfGameManager::getEnemyList()->end(); it++) {
                cf::CfObjectEne* ene = getObjectEne(*it);
                if (ene != nullptr) {
                    u32 kind, number1, number2, number3;
                    unpackToken(ene->mResToken, &kind, &number1, &number2, &number3);
                    // All but the models en0159.
                    if (!(number1 == 1 && number2 == 59)) {
                        ene->setTransparency(0.99f);
                    }
                }
            }
            CTaskLOD::hideLOD(3);
            CTaskLOD::hideLOD(4);
            CTaskLOD::hideLOD(5);
        } else {
            setPartyTransparency(0.0f);
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getEnemyList()->begin();
                 it != cf::CfGameManager::getEnemyList()->end(); it++) {
                cf::CfObjectEne* ene = getObjectEne(*it);
                if (ene != nullptr) {
                    u32 kind, number1, number2, number3;
                    unpackToken(ene->mResToken, &kind, &number1, &number2, &number3);
                    // All but the models en0159.
                    if (!(number1 == 1 && number2 == 59)) {
                        ene->setTransparency(0.0f);
                    }
                }
            }
            CTaskLOD::showLOD(3);
            CTaskLOD::showLOD(4);
            CTaskLOD::showLOD(5);
        }
    }
    if (battleFade != 0) {
        mEventFlags |= FLAG_ACTORS_FADED;
    } else {
        mEventFlags &= ~FLAG_ACTORS_FADED;
    }
}

void cf::CTaskREvent::Draw() {
    updateKeepAwake(0);
    updateSceneLoading(0);
}

// Keeps the screen bright and the Wii Remote awake while the game shows something the
// player only watches. Otherwise counts down to dimming and auto-sleep. Outside events
// the camera gets its usual near and far planes back.
void cf::CTaskREvent::updateKeepAwake(int force) {
    int isWatching = gmGameFlags.test(GAME_FLAG_EVENT_STARTED | GAME_FLAG_EVENT | GAME_FLAG_REALTIME_EVENT);
    if (gmPauseFlags.test(PAUSE_FLAG_KIZUNA_TALK)) {
        isWatching = 0;
    }
    if (gmPauseFlags.test(PAUSE_FLAG_PAUSE_MODE)) {
        isWatching = CTaskGame::isTitleRunning();
    }
    if (isWatching != 0) {
        if (gmGameFlags.test(GAME_FLAG_EVENT_STARTED) &&
            CGameOption::getInstance()->mTalkVoiceWait == 0) {
            isWatching = 0;
        }
        if (!gmGameFlags.test(GAME_FLAG_EVENT_STARTED | GAME_FLAG_REALTIME_EVENT) &&
            gmGameFlags.test(GAME_FLAG_EVENT) &&
            gmGameFlags.test(GAME_FLAG_VOICE_EVENT)) {
            isWatching = 0;
        }
        if (gmPauseFlags.test(PAUSE_FLAG_FIELD_VISION) || CTalkWindow::isActive()) {
            isWatching = 0;
        }
    }
    if ((isWatching ^ mEventFlags.test(FLAG_KEEP_AWAKE)) != 0 || force != 0) {
        if (isWatching != 0) {
            mEventFlags |= FLAG_KEEP_AWAKE;
        } else {
            mEventFlags &= ~FLAG_KEEP_AWAKE;
        }
        if (isWatching != 0) {
            if ((mEventFlags & (FLAG_AUTO_SLEEP | FLAG_SCENE_LOADING)) == 0) {
                VIEnableDimming(0);
                mEventFlags &= ~FLAG_DIMMING;
                if (CTaskGame::isTitleRunning()) {
                    WPADSetAutoSleepTime(5);
                } else {
                    WPADSetAutoSleepTime(0);
                }
            }
            if (force == 0) {
                restartSleepTimers();
            }
        }
    }
    if ((mEventFlags & FLAG_KEEP_AWAKE) == 0 || force != 0) {
        if (gDimmingCountdown > 0) {
            gDimmingCountdown -= 1;
            if (gDimmingCountdown == 0) {
                if (!CTaskGame::isTitleRunning() &&
                    (mEventFlags & FLAG_DIMMING) == 0) {
                    VIEnableDimming(1);
                    VISetTimeToDimming(0);
                    VIResetDimmingCount();
                    mEventFlags |= FLAG_DIMMING;
                }
            }
        }
        if (gAutoSleepCountdown[0] > 0) {
            gAutoSleepCountdown[0] -= 1;
            if (gAutoSleepCountdown[0] == 0) {
                WPADSetAutoSleepTime(5);
            }
        }
    }
    cf::CfCam* cam = cf::CfGameManager::getCamera();
    if (cam != nullptr) {
        cam = cf::CfGameManager::getCamera();
        if (cam->mCamera != nullptr) {
            if (!isSequenceRunning()) {
                CScnItemCamera* camera = cf::CfGameManager::getCamera()->mCamera;
                camera->mNearZ = 0.1f;
                camera->mFarZ = 85000.0f;
                camera->updateViewEdges();
            }
        }
    }
}

// Takes over whether a scene is loading. When that changes, the countdowns to dimming
// and auto-sleep start again.
void cf::CTaskREvent::updateSceneLoading(int force) {
    bool isLoading = cf::CfGameManager::isSceneStopped();
    if ((isLoading ^ ((mEventFlags & FLAG_SCENE_LOADING) != 0)) != 0 || force != 0) {
        if (isLoading != 0) {
            mEventFlags |= FLAG_SCENE_LOADING;
        } else {
            mEventFlags &= ~FLAG_SCENE_LOADING;
        }
        if (isLoading != 0 && (mEventFlags & FLAG_AUTO_SLEEP) == 0) {
            restartSleepTimers();
            updateKeepAwake(1);
        } else if (isLoading == 0 && (mEventFlags & FLAG_AUTO_SLEEP) == 0) {
            restartSleepTimers();
            updateKeepAwake(1);
        }
    } else {
        if (isLoading != 0 || (mEventFlags & FLAG_AUTO_SLEEP) != 0) {
            updateKeepAwake(1);
        }
    }
}

// Sets the auto-sleep flag to `enable`. When that is a change, dimming and the Wii
// Remote's auto-sleep time are set to fit.
void cf::CTaskREvent::setAutoSleepFlag(u32 enable) {
    if ((enable ^ mEventFlags.test(FLAG_AUTO_SLEEP)) != 0) {
        if (enable != 0) {
            mEventFlags |= FLAG_AUTO_SLEEP;
        } else {
            mEventFlags &= ~FLAG_AUTO_SLEEP;
        }
        if (enable == 0) {
            restartSleepTimers();
        }
        if (enable != 0 && (mEventFlags & FLAG_SCENE_LOADING) == 0) {
            WPADSetAutoSleepTime(5);
            if ((mEventFlags & FLAG_DIMMING) == 0) {
                VIEnableDimming(1);
                VISetTimeToDimming(0);
                mEventFlags |= FLAG_DIMMING;
            }
            restartSleepTimers();
        } else if (enable == 0 && (mEventFlags & FLAG_SCENE_LOADING) == 0) {
            updateKeepAwake(1);
        }
    }
}

// Draws the event's movie over the whole view, unless movies are paused.
void cf::CTaskREvent::cbRenderBefore(CScn*) {
    if ((u32)mMovie == 0xFFFFFFFF) return;
    CView* view = CView::getCurrentView();
    if (isMoviePaused()) return;
    ml::CRect16 rect = view->getClientRect();
    CLibCri::renderMovie(mMovie, rect);
}

// Start of a video frame. While a sequence plays to a sound stream, the game is moved
// as many frames (60 at most) as the sequence is behind the stream.
void cf::CTaskREvent::viBeginFrame() {
    if (CGame::getInstance() == nullptr) return;
    CGame::setTaskManagerUpdateCount(1);
    if (!CTaskGame::isStreamOpen()) return;
    if (mSequence == nullptr) return;
    if (cf::CfGameManager::isSceneStopped() || (gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) return;
    int streamPos = CTaskGame::getStreamPos();
    if (CDeviceVI::isTvFormatPal()) streamPos += 2;
    if (CTaskREvtSequence::getFrame() < streamPos) {
        if (mSequence->canCatchUp()) {
            int frames = streamPos - CTaskREvtSequence::getFrame();
            if (frames > 60) frames = 60;
            CGame::setTaskManagerUpdateCount((u32)frames);
            mEventFlags |= FLAG_CATCHING_UP;
            return;
        }
    }
    mEventFlags &= ~FLAG_CATCHING_UP;
}

// The event's data file has arrived. When its map model is another map than the current one, the game goes there first;
// otherwise the event starts.
bool cf::CTaskREvent::OnFileEvent(CEventFile* pEventFile) {
    if (pEventFile->mFileHandle == mCheckFile) {
        mCheckFile = nullptr;
        if (pEventFile->mResult == CBM_DONE) {
            EvtSeqDecode(pEventFile->mName,
                               static_cast<EvtSeqData*>(pEventFile->mData), 0x8000);
            EvtSeqData* data = static_cast<EvtSeqData*>(pEventFile->mData);
            CREvtModelParam* model = nullptr;
            data->FindRecord(EvtSeqData::RECORD_MODEL, model);
            if (model != nullptr) {
                for (u32 i = 0; i < data->mModelCount; i++) {
                    if (model->mKind == CREvtModelParam::KIND_MAP) {
                        u32 kind, mapId, areaId, unused;
                        unpackToken(model->mResId, &kind, &mapId, &areaId, &unused);
                        if (kind == RES_KIND_MAP) {
                            if (mapId == gmMapId && areaId == gmAreaId) {
                                gmGameFlags |= GAME_FLAG_REALTIME_EVENT;
                                mFileState = EVENT_FILE_STATE_START_SEQ;
                            } else {
                                gmGameFlags &= ~GAME_FLAG_REALTIME_EVENT;
                                ml::CVec3 pos(0.0f, 0.0f, 0.0f);
                                cf::CfGameManager::jumpMap(
                                    (u32)(u16)mapId, (u32)(u16)areaId,
                                    &pos, "abcd", 0.0f);
                                gmPauseFlags &= ~PAUSE_FLAG_EVENT_SKIP;
                                mFileState = EVENT_FILE_STATE_LOADED;
                            }
                            return true;
                        }
                    }
                    model = static_cast<CREvtModelParam*>(model->GetNext());
                }
                mFileState = EVENT_FILE_STATE_START_SEQ;
                return true;
            } else {
                gmGameFlags |= GAME_FLAG_REALTIME_EVENT;
                mFileState = EVENT_FILE_STATE_START_SEQ;
                return true;
            }
        } else {
            mFileName = "";
            mFileState = EVENT_FILE_STATE_IDLE;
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
s32 gDimmingCountdown;
s32 gAutoSleepCountdown[2];

const char* gpEventBaseName =
    "/ev/realtime/";
u32 gStreamVolumeLevel = 100;
