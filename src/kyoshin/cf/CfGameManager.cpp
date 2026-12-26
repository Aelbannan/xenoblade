#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/CfCamUtil.hpp"
#include "kyoshin/CMiniMap.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/menu/CMenuFade.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfSpawnRecord.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CPartyGauge.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
#include "kyoshin/cf/CfResBuffer.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "monolib/coli/ColiShape.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfAward.hpp"
#include "kyoshin/cf/CTaskREvent.hpp"
#include "kyoshin/CMapSounds.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/CTutorial.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfScript.hpp"
#include "kyoshin/menu/MenuSnd.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/cf/CfPadTask.hpp"
#include "kyoshin/cf/CfTaskMain.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/CScriptObjectTable.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"


#include "monolib/core/CPadManager.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/util/fixed_ring.hpp"
#include "monolib/util/flagword.hpp"
#include <string.h>
#include "monolib/math/FloatUtils.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CfNandManager.hpp"
#include "kyoshin/ResToken.hpp"
#include "kyoshin/cf/CTaskEnvironment.hpp"
#include "monolib/work/CProcess.hpp"
#include "kyoshin/CMainMenu.hpp"
#include "kyoshin/menu/CMenuPause.hpp"
#include "kyoshin/CSysWinBuff.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/Award.hpp"
#include "kyoshin/cf/CtrlPc.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "kyoshin/help/CHelp_Exchange.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/CtrlMoveNpc.hpp"

#include "kyoshin/cf/object/CfObjectColl.hpp"

class CfObjectManager;


// One background music setting: the file names of the day and night tracks, the fade time, and
// whether the old track fades out first (see MenuSndManager::playBgm).
struct CfBgmEntry {
    ml::FixStr<32> dayName;
    ml::FixStr<32> nightName;
    float fadeTime;
    u8 fadeOld;

    CfBgmEntry() : dayName(true), nightName(true), fadeTime(2.0f) {}

    void clear() {
        dayName.clear();
        nightName.clear();
    }
};


// An explicit zero: retail has the variable among the initialised data.
#pragma explicit_zero_data on
f32 gObjectMoveRateScale = 0.0f;
#pragma explicit_zero_data off

s32 gmPendingStoryProgress = -1;
u32 gmActivePadChannel = 0xFFFFFFFF;
ml::CFlags<u32> gmEnabledPadFlags(0xFFFFFFFF);
mtl::fixed_ring<u16, 32> gmAwardQueue;
u8 gmBgmIsDay;
s32 gmLeaderInsideDelay; // name-guess: frames until gmLeaderInside is updated again after a menu
u32 gmCommandBufferState;
float gmPauseButtonTimer;
CPad* gmCurrentPad;
CView* gmCurrentView;
CScn* gmScene;
CProcess* gmResManager;
CProcess* gmTaskMain;
CProcess* gmPadTask;
ml::CFlags<u32> gmGameFlags(0);
ml::CFlags<u32> gmPauseFlags(0);
ml::CFlags<u32> gmUnusedFlags(0); // name-guess: nothing reads it
u32 gmPreloadedEvent;
bool gmLeaderInside;
u8 gmLandmarksSpawned;
u16 gmLandmarkCount;
u16 gmLocationCount;
u16 gmLastLandmarkId;
s16 gmBattleActorCount;
s16 gmBattleEnemyCount;
u16 gmLeaderId;
u16 gmMapId;
u16 gmAreaId;
u16 gmEnemyHoldFrames; // name-guess: frames after a map change in which the enemies are not updated
u16 gmJumpEffects[2];
u16 gmJumpSounds[2];
u32 gmAreaScriptId;
float gmLeaderYaw;
float gmTimeScale;
u8 gmBattleBgmEnding;
bool gmSavedInWater;
MenuSndManager* gmMenuSound;
cf::CfSoundMan* gmSoundMan;
float gmBgmTimer;
u32 gmFrameCounter;
CPad gmPadTable[8];
cf::CfPadData gmPadData;
ml::FixStr<32> gmEventName(true);
ml::CVec3 gmLeaderPos(0.0f, 0.0f, 0.0f);
s16 gmBattleBgmKind = -1;
CfBgmEntry gmBgmEntries[2];
CfBgmEntry gmTownBgmEntry;

#include "kyoshin/cf/CfGameFlag.hpp"

#include "kyoshin/CPcKizunagram.hpp"
#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
namespace ml {
template <>
inline FixStr<64>::FixStr() {
    clear();
}
}


#include "kyoshin/CQuestData.hpp"
#include "kyoshin/menu/CMenuBattlePlayerState.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"


#include "monolib/math/CCol4.hpp"


#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/cf/CItem.hpp"


cf::CfObject* createObjectFromRecord(
    const CfSpawnRecord* record, cf::CfObjectImpl* impl);


#include "kyoshin/cf/ResourceIndexTable.hpp"

#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/menu/CMenuItemExchange.hpp"
#include "kyoshin/menu/CMenuMapSelectSC.hpp"


namespace cf { class CfObjectPc; }

// name-guess: values of mAreaScriptPeriod, which script of the area runs. 0 is none.
enum AreaScriptPeriod {
    AREA_SCRIPT_DAY = 1,
    AREA_SCRIPT_NIGHT = 2
};


class CScn;


// Small inline functions of this file. Retail's copies stand after the first function that uses each.
inline bool cf::CfGameManager::isSavedInWater() { return gmSavedInWater; }

inline bool cf::CfGameManager::isApplyingSave() {
    return gNandIsApplying != 0;
}

inline u32 cf::CfGameManager::getPrevMapRow() {
    return gCachedFldMapRow;
}

inline u32 cf::CfGameManager::getMapRow() {
    return gCurFldMapRow;
}

inline void cf::CfGameManager::setKeepMapItems(u32 value) {
    gFixedMapItemFlag = value;
}

inline unsigned int packResourceId(unsigned int kind, unsigned int number1) {
    return (kind << 27) | (number1 << 20);
}

// Battle music by rank: a playing track whose 3-letter stem ranks higher is not interrupted
// by a lower one.
struct BattleBgmRank {
    const char* name;
    s32 rank;
};

// Field battle theme per area group (0: maps <= 14 and 21, 1: maps 15-20
// and 23, 2: map 22), chosen by gmBattleBgmKind.
u16 gmBattleBgmTable[4] = {1, 3, 12};
u16 gmBattleBgmTableB[4] = {10, 11, 12};

namespace cf {

void CfGameManager::clearBgmEntries() {
    gmBgmEntries[0].clear();
    gmBgmEntries[1].clear();
    gmTownBgmEntry.clear();
}
} // namespace cf

namespace cf {


void CfGameManager::resetBgmState(int keepFieldBgm) {
    if (keepFieldBgm == 0) {
        gmGameFlags |= GAME_FLAG_RESTART_BGM;
    }

    gmPauseFlags &= ~PAUSE_FLAG_VISION_BGM;
    gmBattleActorCount = 0;
    gmBgmTimer = 0.0f;
    gmBattleBgmEnding = 0;
    gmTimeScale = 0.0f;
    gmBattleBgmKind = -1;
    MenuSndManager::stopSubBgm(1.0f);
}
} // namespace cf


void cf::CfGameManager::enableGameFlag(u32 flags) {
    gmGameFlags |= flags;
}


void cf::CfGameManager::setBgmEntry(u32 slot, u32 dayBgm, u32 nightBgm,
                                                        float fadeTime, u8 fadeOld) {
    gmBgmEntries[slot].fadeTime = fadeTime;
    gmBgmEntries[slot].fadeOld = fadeOld;
    if (dayBgm != 0) {
        BdatHeader* file = CBdat::getFP("bgmlist");
        BdatValue dayName = getBdatStringColumnValue(file, "file_name", dayBgm);
        BdatValue nightName = getBdatStringColumnValue(file, "file_name", nightBgm);
        if (slot == 0) {
            if (gmBgmEntries[slot].dayName != dayName.str || gmBgmEntries[slot].nightName != nightName.str) {
                gmGameFlags |= GAME_FLAG_RESTART_BGM;
            }
        }
        gmBgmEntries[slot].dayName = dayName.str;
        if (nightName.str != nullptr) {
            gmBgmEntries[slot].nightName = nightName.str;
        } else {
            gmBgmEntries[slot].nightName.clear();
        }
    } else if (!gmBgmEntries[slot].dayName.empty()) {
        gmBgmEntries[slot].clear();
        gmGameFlags |= GAME_FLAG_RESTART_BGM;
    }
}

void cf::CfGameManager::setFieldBgm(u32 dayBgm, u32 nightBgm, u8 fadeOld, float fadeTime) {
    cf::CfGameManager::setBgmEntry(0, dayBgm, nightBgm, fadeTime, fadeOld);
}

void cf::CfGameManager::setNextFieldBgm(u32 dayBgm, u32 nightBgm, f32 fadeTime) {
    cf::CfGameManager::setBgmEntry(1, dayBgm, nightBgm, fadeTime, 1);
}


void cf::CfGameManager::setTownBgm(u32 dayBgm, u32 nightBgm, f32 fadeTime, u8 fadeOld) {
    gmTownBgmEntry.fadeTime = fadeTime;
    gmTownBgmEntry.fadeOld = fadeOld;
    if (dayBgm != 0) {
        BdatHeader* file = CBdat::getFP("bgmlist");
        BdatValue dayName = getBdatStringColumnValue(file, "file_name", dayBgm);
        BdatValue nightName = getBdatStringColumnValue(file, "file_name", nightBgm);
        if (gmTownBgmEntry.dayName != dayName.str || gmTownBgmEntry.nightName != nightName.str) {
            gmGameFlags |= GAME_FLAG_RESTART_BGM;
        }
        gmTownBgmEntry.dayName = dayName.str;
        if (nightName.str != nullptr) {
            gmTownBgmEntry.nightName = nightName.str;
        } else {
            gmTownBgmEntry.nightName.clear();
        }
    } else if (!gmTownBgmEntry.dayName.empty()) {
        gmTownBgmEntry.clear();
        gmGameFlags |= GAME_FLAG_RESTART_BGM;
    }
}


// Dead-stripped from retail: FixStr<32>'s conversion to const char* stands here, before the
// constructor, though nothing above createEnemyByName calls it. Next to the BGM setters, a getter of
// the name is the likely caller; which name it gave is a guess.
const char* cf::CfGameManager::getTownBgmName() {
    return gmTownBgmEntry.dayName;
}


cf::CfGameManager::CfGameManager() {
    mBattleUiFrames = 0;
    mMapEffects = nullptr;
    mMapObjList = nullptr;
    mMapSounds = nullptr;
    mResBuffer = nullptr;
    mCamera = nullptr;
    mCamEvents = nullptr;
    gmScene = nullptr;
    gmMenuSound = nullptr;
    gmSoundMan = nullptr;
    gmGameFlags = 0;
    gmPauseFlags = 0;
    mFiles[0] = nullptr;
    mFiles[1] = nullptr;
    mFiles[2] = nullptr;
}


cf::CfGameManager::~CfGameManager() {
    gmRemoveObject(mMap);
    mMap = nullptr;
    if (mMapSounds != nullptr) {
        mMapSounds->reset();
    }
    if (mMapEffects != nullptr) {
        mMapEffects->release();
    }
    if (mMapObjList != nullptr) {
        mMapObjList->removeAll();
    }
    if (mCamEvents != nullptr) {
        mCamEvents->releaseAllSlots();
    }
    mCamera = nullptr;
    gmScene = nullptr;
}

void cf::CfGameManager::resetManagerState() {
    cf::CfGameManager* manager = this;
    gmGameFlags &= GAME_FLAG_INITIALIZED;
    gmPauseFlags &= PAUSE_FLAG_EXITING;
    gmAwardQueue.clear();
    manager->mMap = nullptr;
    if (manager->mMapEffects != nullptr) {
        manager->mMapEffects->release();
    }
    if (manager->mMapObjList != nullptr) {
        manager->mMapObjList->removeAll();
    }
    if (manager->mMapSounds != nullptr) {
        manager->mMapSounds->reset();
    }
    if (gmMenuSound != nullptr) {
        gmMenuSound->stopAllSlots();
    }
    manager->mCamera = nullptr;
    manager->mCamEvents = nullptr;
    manager->mBattleUiFrames = 0;
    memset(&manager->mPlayers[0], 0, sizeof(manager->mPlayers));
    CfResBuffer* commands = manager->mResBuffer;
    manager->mPlayerMove = ml::CVec3::zero;
    commands->clear();
    gmResetManagers();
    CfObjectSelectorData::getInstance()->resetState();
    gmEnabledPadFlags |= 0xFFFFFFFF;
}


// Resets the whole state of the manager and creates the file streams, the camera manager,
// the map effect manager and the other subsystems.
void cf::CfGameManager::createSubsystems(CScn* scene) {
    gmScene = scene;
    resetManagerState();

    gmGameFlags |= GAME_FLAG_INITIALIZED;
    gmPauseFlags &= ~PAUSE_FLAG_EXITING;
    gmPauseFlags &= ~PAUSE_FLAG_SAVE_EVENT;
    float zero = 0.0f;
    gmPauseButtonTimer = zero;
    gmCurrentPad = nullptr;
    mMapName.clear();
    gmEventName.clear();
    gmAwardQueue.clear();
    gmLeaderId = 0;
    gmPreloadedEvent = 0;
    gmAreaScriptId = 0;
    gmLastLandmarkId = 0;
    gmBattleActorCount = 0;
    gmBattleEnemyCount = 0;
    gmEnemyHoldFrames = 0;
    gmJumpEffects[0] = 0;
    gmJumpEffects[1] = 0;
    gmJumpSounds[0] = 0;
    gmJumpSounds[1] = 0;
    mOpenTboxId = 0;
    gmLeaderInsideDelay = 0;
    gmLeaderInside = false;
    gmLandmarksSpawned = 0;
    gmBattleBgmKind = -1;
    gmBattleBgmEnding = 0;
    gmTimeScale = zero;
    cf::CfBdat::loadBdatFileTable();

    for (u32 i = 0; i < 3; ++i) {
        mFiles[i] = new (CfRes::getAllocHandle()) CfTFile();
    }

    mCamEvents = new (CfRes::getAllocHandle()) CfCamEventManager();

    mMapEffects = new (CfRes::getAllocHandle()) cf::CfMapEffectManager;

    mMapObjList = new (CfRes::getAllocHandle()) cf::CfMapObjList();

    gmSoundMan = new (CfRes::getAllocHandle()) cf::CfSoundMan();

    gmMenuSound = new (CfRes::getAllocHandle()) MenuSndManager();

    mMapSounds = new (CfRes::getAllocHandle()) CMapSounds();

    CTaskColiManager* coliManager = sColiManager;
    if (coliManager != nullptr) {
        coliManager->mHeap = CfRes::getAllocHandle();
    }
    setPlayClockPal(isTvPal());
    clearWeather();
    CfCam::seedFollowDistance();
}


// The work of one frame. Whether no scene command is waiting.
int cf::CfGameManager::runFrame() {
    int idle = this->mResBuffer->pumpCommands(&gmCommandBufferState);
    if (gmMenuSound != nullptr) {
        gmMenuSound->update();
    }
    cf::CBattleManager::getInstance()->update();
    if (gmGameFlags & GAME_FLAG_FIELD_READY) {
        cf::CHelpManager::sInstance->update();
    }
    CCharVoiceMan::tick();
    if (gmScene != nullptr &&
        gmScene->getFrameDelta() > 0.0f) {
        ++gCfTSceneFrames;
    }
    if (!(gmPauseFlags & PAUSE_FLAG_PAUSE_MODE)) {
        advancePlayTime();
    }
    if (cf::CfGameManager::isMapReady()) {
        ++gmFrameCounter;
        if (!(gmFrameCounter & 1)) {
            if (gmGameFlags & GAME_FLAG_MAP_OBJ_LOADED) {
                this->mMapObjList->syncRows();
            }
        } else if ((gmFrameCounter & 1) == 1 && (gmGameFlags & GAME_FLAG_MAP_OBJ_LOADED)) {
            this->mMapEffects->update();
        }
        if ((gmGameFlags & GAME_FLAG_MAP_OBJ_LOADED) && !(gmPauseFlags & PAUSE_FLAG_PAUSE_MODE)) {
            this->mMapEffects->updateTimeBanner();
        }
        this->updateLeaderInside();
    }
    if ((gmGameFlags & GAME_MASK_BUSY) == 0 ||
        (gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) {
        CfObjectSelectorData::getInstance()->frameUpdate();
        if (cf::CfGameManager::isMapReady()) {
            if (gmGameFlags & GAME_FLAG_MAP_OBJ_LOADED) {
                updateMapLodRows();
            }
            if ((gmGameFlags & GAME_MASK_REALTIME_EVENT) == 0 || (gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) {
                updateWeather();
                updatePlayClock();
                if (!isSceneStopped() &&
                    !cf::CfPadTask::isInputDisabled()) {
                    if (isFadeInDone() &&
                        !gmTestGameFlags(GAME_FLAG_EVENT) &&
                        !gmTestGameFlags(GAME_MASK_BUSY) &&
                        !gmTestGameFlags(GAME_MASK_REALTIME_EVENT) &&
                        !gmTestGameFlags(GAME_MASK_EVENT_SCENE) &&
                        (gmPauseFlags & PAUSE_FLAG_BIT_09) == 0 &&
                        CMenuBattlePlayerState::getInstance() &&
                        (gmPauseFlags & PAUSE_FLAG_WEAPON_CHANGED) == 0 &&
                        (gmGameFlags & GAME_FLAG_FIELD_READY) != 0) {
                        cf::CfGameManager::flushAwardQueue();
                    }
                }
            }
        }
    }
    CTaskLOD::setLODTime(getPlayClockHour(), getPlayClockMinute(), getPlayClockSecond());
    cf::CfGameManager::checkPauseButton();
    return idle;
}


bool cf::CfGameManager::isFieldReady() {
    return (gmGameFlags & GAME_FLAG_FIELD_READY) != 0;
}


bool cf::CfGameManager::isGameFlagMaskSet(u32 mask) {
    return gmGameFlags.test(mask);
}

void cf::CfGameManager::checkPauseButton() {
    if (cf::CfGameManager::isSceneStopped()) {
        return;
    }

    if (!gmTestPauseFlags(PAUSE_FLAG_BIT_25) && gmTestPauseFlags(PAUSE_FLAG_BIT_18)) {
        return;
    }
    if (gmTestPauseFlags(PAUSE_FLAG_EVENT_SKIP)) {
        return;
    }
    if ((gmGameFlags & (GAME_FLAG_EVENT_STARTED | GAME_FLAG_REALTIME_EVENT)) == 0) {
        return;
    }

    int ready = 1;
    CMenuFade* fade = CMenuFade::getInstance();
    if (fade != nullptr && fade->isActive()) {
        ready = 0;
    }

    if (!isFadeInDone()) {
        ready = 0;
    }
    if (CTaskGame::hasLoadScreen()) {
        ready = 0;
    }

    if (gmTestGameFlags(GAME_FLAG_EVENT_STARTED)) {
        int resourceReady;
        if (gmTestGameFlags(GAME_FLAG_EVENT_SCRIPT) && cf::CfScriptManager::testEventFlags(CfScript::FLAG_UPDATED) == 0) {
            resourceReady = 0;
        } else {
            resourceReady = areObjectsReady();
        }
        if (resourceReady == 0) {
            ready = 0;
        }
    }
    if ((gmGameFlags & GAME_FLAG_REALTIME_EVENT) != 0 && !CTaskREvent::isSequenceRunning()) {
        ready = 0;
    }

    if (gmPauseButtonTimer > 0.0f) {
        ready = 0;
        gmPauseButtonTimer -= 1.0f;
        if (gmPauseButtonTimer < 0.0f) {
            gmPauseButtonTimer = 0.0f;
        }
    }
    if (ready == 0) {
        return;
    }

    CPad* pad = getCurrentPad();
    if (pad == nullptr) {
        return;
    }
    if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) == 0) {
        return;
    }
    if (isKizunaTalk()) {
        return;
    }
    CUICfManager::createPauseMenu();
    gmPauseButtonTimer = 30.0f;
}

// Notes whether the leader is inside, for the light; in an event the lights know it better. For 15 frames after
// a menu nothing changes. The sounds of the map are updated here too.
void cf::CfGameManager::updateLeaderInside() {
    cf::CfGameManager* manager = this;
    if ((gmGameFlags & GAME_FLAG_MAP_OBJ_LOADED) == 0) {
        return;
    }
    if (!isPlayerReadyForEvent(0, false)) {
        return;
    }
    if (cf::CfGameManager::isSceneStopped() &&
        CMainMenu::isAnyMenuOpen()) {
        gmLeaderInsideDelay = 15;
        return;
    }
    if (gmLeaderInsideDelay > 0) {
        --gmLeaderInsideDelay;
    } else {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        cf::CActParamAnimGame* act = player->mTarget[0];
        if (act != nullptr) {
            if (((gmGameFlags & GAME_FLAG_EVENT_STARTED) != 0 || CfCamEventManager::isResetPending()) &&
                gmScene->mLgtCtrl != nullptr) {
                gmLeaderInside = gmScene->mLgtCtrl->isIndoor();
            } else {
                gmLeaderInside = act->mMoveFlags.test(cf::CActParamAnimGame::MOVE_INDOORS);
            }
        }
    }
    manager->mMapSounds->tick();
}

void cf::CfGameManager::updateWeather() {
    if (getInstance() != nullptr) {
        if (getInstance()->isGameFlagMaskSet(GAME_FLAG_MAP_OBJ_LOADED)) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
            if (player != nullptr) {
                tickWeather(player->getPosVector());
            }
        }
    }
}

// Starts the day or night theme of the entry; during a battle it is only noted for later.
static inline void startEntryBgm(const CfBgmEntry* entry, bool isDay, float volume) { // name-guess
    if (gmBattleEnemyCount > 0) {
        if (isDay != 0) {
            MenuSndManager::stopBgmAndSetName(entry->dayName.c_str());
        } else {
            MenuSndManager::stopBgmAndSetName(entry->nightName.c_str());
        }
    } else if (isDay != 0) {
        MenuSndManager::playBgm(entry->dayName.c_str(), entry->fadeTime, volume, entry->fadeOld);
    } else {
        MenuSndManager::playBgm(entry->nightName.c_str(), entry->fadeTime, volume, entry->fadeOld);
    }
    gmBgmTimer = 60.0f;
}

// Switches the field music between day and night: when the period of the day changes, or
// GAME_FLAG_RESTART_BGM asks for it, the matching theme of the current entry is started.
void cf::CfGameManager::updateFieldBgm() {
    if ((gmGameFlags & GAME_FLAG_MAP_JUMP) != 0 || cf::CfGameManager::isSceneStopped()) {
        return;
    }
    if ((gmGameFlags & GAME_FLAG_FIELD_READY) == 0) {
        return;
    }

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == nullptr || !player->isReady()) {
        return;
    }
    if (gMenuSndFlags.test(MenuSndFlags::EVENT_BGM)) {
        gmBgmTimer = 0.0f;
        return;
    }
    if ((gmPauseFlags & PAUSE_FLAG_FIELD_BGM_OFF) != 0) {
        return;
    }

    // The day theme plays from morning to evening, the night theme otherwise. GAME_FLAG_RESTART_BGM forces a
    // restart.
    s32 forced = (gmGameFlags & GAME_FLAG_RESTART_BGM) != 0;
    u32 period = getClockTimeOfDay();
    bool isDay = period - TIME_OF_DAY_MORNING <= TIME_OF_DAY_EVENING - TIME_OF_DAY_MORNING;
    s32 updated = 0;

    if (isDay != gmBgmIsDay || forced != 0) {
        float timer = gmBgmTimer - getPlayClockRate();
        gmBgmTimer = timer;
        if (timer <= 0.0f) {
            gmBgmTimer = 0.0f;
            gmBgmIsDay = isDay;
            float volume = getWeatherBgmVolume();
            if ((gmGameFlags & GAME_FLAG_IN_TOWN) != 0) {
                CfBgmEntry* entry = &gmTownBgmEntry;
                if (!entry->dayName.empty()) {
                    updated = 1;
                    startEntryBgm(entry, isDay, volume);
                }
            } else {
                CfBgmEntry* entry = &gmBgmEntries[0];
                if (!entry->dayName.empty()) {
                    updated = 1;
                    startEntryBgm(entry, isDay, volume);
                }
            }
        }
    }
    if (updated != 0) {
        gmGameFlags &= ~GAME_FLAG_RESTART_BGM;
    }
}


void cf::CfGameManager::disableGameFlag(u32 flags) {
    gmGameFlags &= ~flags;
}

BattleBgmRank gmBattleBgmRankTable[] = {
    {"b01", 0}, {"b02", 0}, {"b03", 0}, {"b04", 0}, {"b05", 0}, {"b06", 1},
    {"b07", 2}, {"b08", 0}, {"b08", 0}, {"b09", 0}, {"b10", 0}, {"b11", 0},
    {"b12", 0}, {"b13", 0}, {"b14", 0}, {"b15", 2}, {"b16", 0}, {"b17", 0},
    {"b18", 0}, {"b19", 0}, {"b20", 0},
};

// Arts points a character brings along when joining, by character id.
u32 gmJoinArtsPointTable[14] = {
    0, 0, 0, 0, 0x1F40, 0x7D0, 0x2710, 0x2710, 0x9C40, 0, 0, 0, 0, 0
};

// name-guess: start the battle theme `name`, unless a theme of a higher rank is playing.
static inline void playBattleBgm(const char* name) {
    bool play;
    const char* playing;
    const char* wanted;
    s32 playingRank;
    wanted = name;
    playing = MenuSndManager::getSubBgmName();
    s32 wantedRank = 0;
    for (u32 i = 0; i < 21; i++) {
        if (strncmp(gmBattleBgmRankTable[i].name, wanted, 3) == 0) {
            wantedRank = gmBattleBgmRankTable[i].rank;
            break;
        }
    }
    play = false;
    if (!MenuSndManager::isSlotFree(MenuSndManager::SLOT_SUB_BGM)) {
        playingRank = 0;
        if (playing != nullptr) {
            for (u32 i = 0; i < 21; i++) {
                if (strncmp(gmBattleBgmRankTable[i].name, playing, 3) == 0) {
                    playingRank = gmBattleBgmRankTable[i].rank;
                    break;
                }
            }
        }
        if (wantedRank >= playingRank && strcmp(playing, wanted) != 0) {
            play = true;
        }
    } else {
        play = true;
    }
    if (play) {
        MenuSndManager::playSubBgm(wanted, 1, 0.0f, 1.0f);
    }
}

// Picks the battle music for the strongest enemy in the fight (unique monsters have their
// own event themes), else the battle theme of the area. After the fight it is held for 45
// frames before the field music returns.
void cf::CfGameManager::updateBattleBgm() {
    if (gmTestGameFlags(GAME_FLAG_MAP_JUMP)) {
        return;
    }
    if (gmTestGameFlags(GAME_MASK_BUSY)) {
        return;
    }
    if (!gmTestGameFlags(GAME_FLAG_FIELD_READY)) {
        return;
    }
    bool held = cf::CfGameManager::getInstance()->mOpenTboxId != 0;
    bool menuOpen = CMainMenu::isAnyMenuOpen();
    int mapSelect = CMenuMapSelectSC::isCreated();
    int itemEx = CMenuItemExchange::isCreated();
    bool busy = (held || menuOpen || mapSelect) || itemEx;
    if (isSceneStopped() && !busy) {
        return;
    }

    cf::CBattleManager* battle = cf::CBattleManager::getInstance();
    if (battle == nullptr) {
        return;
    }
    if (gMenuSndFlags.test(MenuSndFlags::EVENT_BGM)) {
        return;
    }

    s32 actorCount = battle->mActors.size();
    s32 enemyCount = battle->mEnemyActors.size();
    if (enemyCount > 0) {
        gmBattleBgmEnding = 0;
        // Who began the fight: 1 the party, 0 an enemy.
        s32 kind = 1;
        cf::CfObjectActor* lead = battle->getFirstActor();
        if (lead != nullptr && (lead->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
            kind = 0;
        }
        if (gmBattleBgmKind == -1) {
            gmBattleBgmKind = kind;
        }

        bool hasEnemy = battle->hasNamedEnemy(2) != 0 || battle->hasNamedEnemy(3) != 0;
        s32 kind4 = battle->hasNamedEnemy(4);
        s32 kind5 = battle->hasNamedEnemy(5);
        s32 kind6 = battle->hasNamedEnemy(6);
        s32 kind9 = battle->hasNamedEnemy(9);
        s32 kind10 = battle->hasNamedEnemy(10);
        s32 kind11 = battle->hasNamedEnemy(11);
        s32 kind12 = battle->hasNamedEnemy(12);
        s32 kind13 = battle->hasNamedEnemy(13);

        u16 map = gmMapId;
        s32 area = 0;
        if (map <= 14 || map == 21) {
            area = 0;
        } else if (map <= 20 || map == 23) {
            area = 1;
        } else if (map == 22) {
            area = 2;
        }

        s32 unique = 0;
        s32 checkParty = 1;
        s32 bgm;
        if (kind9 != 0) {
            bgm = 15;
            checkParty = 0;
        } else if (kind10 != 0) {
            bgm = 1;
            checkParty = 1;
        } else if (kind11 != 0) {
            bgm = 20;
            checkParty = 1;
            unique = 1;
        } else if (kind12 != 0) {
            bgm = 34;
            checkParty = 1;
            unique = 1;
        } else if (kind13 != 0) {
            bgm = 2;
            checkParty = 1;
        } else if (kind6 != 0) {
            bgm = 7;
            checkParty = 0;
        } else if (kind5 != 0) {
            bgm = 6;
            checkParty = 0;
        } else if (kind4 != 0) {
            bgm = 5;
        } else if (hasEnemy != 0) {
            bgm = 2;
        } else if (gmBattleBgmKind != 0) {
            bgm = gmBattleBgmTable[area];
        } else {
            bgm = gmBattleBgmTableB[area];
        }

        if (checkParty != 0) {
            for (s32 i = 0; i < 3; i++) {
                cf::CfObjectActor* member = getObjectActor(getPlayer(i));
                if (member != nullptr &&
                    member->getTensionLevel() == TENSION_LOWEST) {
                    bgm = 8;
                    unique = 0;
                }
            }
            if ((gmPauseFlags & PAUSE_FLAG_VISION_BGM) != 0) {
                bgm = 9;
                unique = 0;
            }
        }

        ml::FixStr<32> name(true);
        if (unique != 0) {
            name.format("e%02d_loop", bgm);
        } else {
            name.format("b%02d_loop", bgm);
        }

        playBattleBgm(name.c_str());
    } else if (enemyCount == 0 && gmBattleEnemyCount != 0) {
        gmBattleBgmEnding = 1;
        gmBgmTimer = 45.0f;
        gmBattleBgmKind = -1;
        gmManagerFlags.set(MANAGER_FLAG_BATTLE_ENDED);
        gmPauseFlags &= ~PAUSE_FLAG_VISION_BGM;
    }

    if (gmBattleBgmEnding) {
        // Retail forgets to call isSceneStopped: the function is never null, so only `busy` counts.
        if (isSceneStopped && busy) {
            gmBgmTimer -= 1.0f;
        } else {
            gmBgmTimer -= getPlayClockRate();
        }
        if (gmBgmTimer <= 0.0) {
            gmBgmTimer = 0.0f;
            MenuSndManager::playBgm(nullptr, 2.5f, 1.0f, 1);
            gmBattleBgmEnding = 0;
        }
    }
    gmBattleActorCount = actorCount;
    gmBattleEnemyCount = enemyCount;
}


// FixStr<32>'s default constructor, a function of this file: CMenuUpdate calls it, too.
namespace ml {
template <>
FixStr<32>::FixStr() {
    clear();
}
}

void cf::CfGameManager::restartFieldBgm() {
    MenuSndManager::playBgm(nullptr, 2.5f, 1.0f, 1);
    if (gmBattleEnemyCount != 0) {
        gmBattleBgmKind = -1;
        gmManagerFlags.reset(MANAGER_FLAG_BATTLE_ENDED);
        gmPauseFlags &= ~PAUSE_FLAG_VISION_BGM;
    }
    gmBattleActorCount = 0;
    gmBattleEnemyCount = 0;
    gmBgmTimer = 0.0f;
}


bool cf::CfObjectMap::isReady() {
    return mUpdateStep >= 2;
}


void cf::CfGameManager::syncMapObjects() {
    if (gmGameFlags & GAME_FLAG_MAP_OBJ_LOADED) {
        mMapObjList->syncRows();
    }
}

// Leaves the scene: removes the windows, the objects and the scripts, and clears the game and pause flags but for
// those that belong to the way to the next map.
void cf::CfGameManager::leaveScene() {
    CMapSounds::clearListener();
    gSoundIsPositionalOff = 0;
    CScriptObjectTable::getInstance()->clear();
    CfSoundMan::stopAllSounds(1);
    CfSoundMan::clearFxEffect(0, 0);
    CfSoundMan::clearFxEffect(1, 0);
    CUIBattleManager::removeAll(0);
    CUICfManager::closeAll(0);
    if (gmManagerFlags.test(MANAGER_FLAG_EVENT_SEQUENCE)) {
        gmManagerFlags.reset(MANAGER_FLAG_EVENT_SEQUENCE);
    }
    memset(&mPlayers[0], 0, sizeof(mPlayers));
    mMap = nullptr;
    float zero = 0.0f;
    gmAreaScriptId = 0;
    mAreaScriptPeriod = 0;
    gmLastLandmarkId = 0;
    gmBattleActorCount = 0;
    gmBattleEnemyCount = 0;
    mOpenTboxId = 0;
    gmLeaderInside = false;
    gmLandmarksSpawned = 0;
    gmBgmTimer = zero;
    gmLeaderInsideDelay = 0;
    gmPauseButtonTimer = zero;
    if (mMapSounds != nullptr) {
        mMapSounds->reset();
    }
    if (mMapEffects != nullptr) {
        mMapEffects->release();
    }
    if (mMapObjList != nullptr) {
        mMapObjList->removeAll();
    }
    CfCamEventManager* camManager = mCamEvents;
    mPlayerMove = ml::CVec3::zero;
    if (camManager != nullptr) {
        camManager->releaseAllSlots();
    }
    mCamera = nullptr;
    mResBuffer->clear();
    gmResetManagers();
    gmRemoveAllObjects();
    EffectRoot* fx = &gEffectSystem;
    if (fx != nullptr) {
        fx->resetSchedules();
    }
    CfRes::tryGetMapObjEntry()->freeData(false, false, false);
    CfObjectSelectorData::getInstance()->resetState();
    cf::CBattleManager::getInstance()->resetBattleState();
    cf::CfScriptManager::clearMapScript();
    cf::CfScriptManager::clearAreaScript();
    cf::CfScriptManager::clearEventScript();
    gmGameFlags = gmGameFlags & (GAME_FLAG_RESTART_BGM | GAME_FLAG_GAME_OVER | GAME_FLAG_INITIALIZED |
                                 GAME_FLAG_MAP_ENTERED | GAME_FLAG_GIMMICK_JUMP | GAME_FLAG_RESTORE_SAVE |
                                 GAME_FLAG_EVENT | GAME_FLAG_VOICE_EVENT | GAME_FLAG_TIME_STOP);
    gmPauseFlags = gmPauseFlags & ~(PAUSE_FLAG_EVENT_STARTING | PAUSE_FLAG_KEEP_FADE |
                                    PAUSE_FLAG_NPCS_SUSPENDED | PAUSE_FLAG_VISION_BGM |
                                    PAUSE_FLAG_LOW_MEMORY | PAUSE_FLAG_KEEP_PARTY_PLACE |
                                    PAUSE_FLAG_CLOCK_BACK | PAUSE_FLAG_BIT_09 |
                                    PAUSE_FLAG_GAME_OVER | PAUSE_FLAG_TIME_SKIP);
    clearHiddenLodRows();
    cf::CfMapEffectManager::setStepInterval(gMapEffectDefaultStepInterval);
}

EffectRoot* cf::CfGameManager::getEffectSystem() { return &gEffectSystem; }

bool cf::CfGameManager::createMap(u32 mapId, u32 areaId) {
    gmRemoveObject(mMap);
    mMap = nullptr;
    mMap = gmCreateMap(mapId, areaId);
    return mMap != nullptr;
}

void cf::CfObject::createController(int) {}


cf::CfGameManager* cf::CfGameManager::getInstance() {
    static CfGameManager instance;
    return &instance;
}


// Creates the game manager and its processes at boot.
cf::CfGameManager* cf::CfGameManager::init(CScnNw4r* scene, CView* view, bool hasLeader) {
    cf::CfGameManager* mgr = cf::CfGameManager::getInstance();
    gmScene = scene;
    gmCurrentView = view;
    CtrlObjectParamWork::create();
    CItemBlock::create();
    gmCommandBufferState = 0;
    if (mgr->mResBuffer == nullptr) {
        mgr->mResBuffer = new (CfRes::getAllocHandle()) CfResBuffer();
        mgr->mResBuffer->mManager = mgr;
    } else {
        mgr->mResBuffer->clear();
    }
    cf::CfGameManager::getInstance();
    if ((gmGameFlags & GAME_FLAG_INITIALIZED) != 0) {
        return mgr;
    }
    cf::CBattleManager::create();
    cf::CHelpManager::create();
    CCharVoiceMan::create();
    CProcess* rtRoot = CTaskManager::GetRootProcRealTime();
    gmPadTask = cf::CfPadTask::create(rtRoot, scene);
    CProcess* gameRoot = CTaskManager::GetRootProcGame();
    gmResManager = cf::CfResTask::create(gameRoot, scene);
    gameRoot = CTaskManager::GetRootProcGame();
    gmTaskMain = cf::CfTaskMain::create(gameRoot, scene);
    KyoshinHeap::init();
    clearHiddenLodRows();
    gmInitManager();
    cf::CfScriptManager::initInstance();
    mgr->createSubsystems(scene);
    initTextCallbacks();
    registerTextCallback(&cf::CfGameManager::tick, 0);
    gmLeaderId = hasLeader;
    cf::CfGameManager::initDefaultEquipment();
    CtrlObjectParamWork::getSlots()->moveToHead(gmLeaderId);
    s32 slot = -1;
    cf::CfGameManager::loadCharResources(gmLeaderId, &slot, 4);
    CfRes::tryLoadEffect(packResourceId(RES_KIND_EFFECT_COMMON, 1), 4);
    CfRes::tryLoadSe(packResourceId(RES_KIND_SE_COMMON, 1), 5);
    cf::CfScriptManager::initPath(1);
    return mgr;
}


void cf::CfGameManager::initDefaultEquipment() {
    static BdatHeader* table = ::cf::CfBdat::spBtlPcListFileData;
    for (s32 dataId = 1; dataId <= 13; ++dataId) {
        cf::CtrlObjectParamEntry* data = CtrlObjectParamWork::getCharEntry(dataId);
        data->mCharaId = dataId;
        for (s32 col = 0; col <= 5; ++col) {
            u16 value = 0;
            if (col == 0) {
                value = getBdatStringColumnValue(table, "def_head", dataId).h;
            } else if (col == 1) {
                value = getBdatStringColumnValue(table, "def_body", dataId).h;
            } else if (col == 2) {
                value = getBdatStringColumnValue(table, "def_arm", dataId).h;
            } else if (col == 3) {
                value = getBdatStringColumnValue(table, "def_waist", dataId).h;
            } else if (col == 4) {
                value = getBdatStringColumnValue(table, "def_legg", dataId).h;
            } else if (col == 5) {
                value = getBdatStringColumnValue(table, "def_wpn", dataId).h;
            }
            s16 result;
            u32 extra;
            s32 active = 0;
            if (value != 0 && gmLeaderId != 0 && dataId <= 7) {
                active = 1;
                CItemBlock::findOrCreateItem(value, &result, 1, &extra);
                data->setSlotRowId(col, value);
                data->writeEquipSlot(col, result);
            }
            if (active == 0) {
                data->writeEquipSlot(col, -1);
                data->setSlotRowId(col, value);
            }
        }
        data->refreshCharEntry(0);
    }
}

u32 cf::CfGameManager::getCharSlotRes(u32 charId, u32 slot) {
    return CtrlObjectParamWork::getCharEntry(charId)->getSlotRes(slot);
}


bool cf::CfGameManager::loadCharResources(s32 charId, s32* loadedSlot, u32 priority) {
    bool changed = false;
    if (charId > 0) {
        cf::CtrlObjectParamEntry* entry = CtrlObjectParamWork::getCharEntry(charId);
        s32 slot = CfRes::acquirePcSlot(charId, 0, 0);
        if (slot >= 0 && slot != *loadedSlot) {
            CtrlObjectParamWork::getCharEntry(charId)->getSlotRes(0);
            CfRes::tryLoadPcFile(slot,
                          CtrlObjectParamWork::getCharEntry(charId)->getSlotRes(0),
                          priority);
            CfRes::tryLoadPcFile(slot,
                          CtrlObjectParamWork::getCharEntry(charId)->getSlotRes(1),
                          priority);
            CfRes::tryLoadPcFile(slot,
                          CtrlObjectParamWork::getCharEntry(charId)->getSlotRes(2),
                          priority);
            CfRes::tryLoadPcFile(slot,
                          CtrlObjectParamWork::getCharEntry(charId)->getSlotRes(3),
                          priority);
            CfRes::tryLoadPcFile(slot,
                          CtrlObjectParamWork::getCharEntry(charId)->getSlotRes(4),
                          priority);
            CfRes::tryLoadPcFile(slot,
                          cf::CfBdat::toWeaponRes(entry->getBaseRow5()), priority);
            *loadedSlot = slot;
            changed = true;
        } else if (slot >= 0 && slot == *loadedSlot) {
            cfResNopValueSink(0);
        }
    }
    return changed;
}


u32 cf::CfGameManager::requestCharResources(u32 charId, bool onlyIfInParty) {
    if (onlyIfInParty) {
        cf::CtrlObjectParamSlots* party = CtrlObjectParamWork::getSlots();
        int* id = party->getIds();
        for (u32 i = 0; i < 7; ++i, ++id) {
            if (*id == static_cast<s32>(charId)) {
                s32 slot = -1;
                return cf::CfGameManager::loadCharResources(
                    charId, &slot, 4);
            }
        }
    } else {
        s32 slot = -1;
        return cf::CfGameManager::loadCharResources(charId, &slot,
                                                     4);
    }
    return 0;
}


void cf::CfGameManager::requestPartyResources(bool reserveOnly) {
    cf::CtrlObjectParamSlots* party = CtrlObjectParamWork::getSlots();
    int* id = party->getIds();
    s32 start = 0;
    u32 priority = 4;
    if (reserveOnly || (gmGameFlags & GAME_FLAG_EVENT) != 0) {
        start = 3;
        priority = 6;
    }
    gmPauseFlags &= ~PAUSE_FLAG_SAVE_EVENT;
    s32 slot = -1;
    u32 progress = cf::CfGameManager::getStoryProgress();
    id += start;
    for (s32 i = start; i < 7; ++id, ++i) {
        s32 charId = *id;
        if (0 >= charId) {
            continue;
        }
        if (13 < charId) {
            continue;
        }
        if (charId == cf::CHARA_FIORA && progress >= 42) {
            continue;
        }
        if (charId == cf::CHARA_FIORA_MECHON && progress < 42) {
            continue;
        }
        cf::CfGameManager::loadCharResources(charId, &slot, priority);
    }
}


bool cf::CfGameManager::isManagerInitialized() {
    cf::CfGameManager::getInstance();
    return (gmGameFlags & GAME_FLAG_INITIALIZED) != 0;
}

// Destroys the game manager's subsystems, resets the global state and removes its processes.
void cf::CfGameManager::teardown() {
    gmPauseFlags |= PAUSE_FLAG_EXITING;
    CUIBattleManager::removeAll(0);
    CUICfManager::closeAll(0);
    CCharVoiceMan::destroy();
    cf::CBattleManager::destroy();
    CHelpManager::destroy();
    CItemBlock::destroy();
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    gmRemoveObject(manager->mMap);
    manager->mMap = nullptr;
    if (manager->mMapSounds != nullptr) {
        manager->mMapSounds->reset();
    }
    if (manager->mMapEffects != nullptr) {
        manager->mMapEffects->release();
    }
    if (manager->mMapObjList != nullptr) {
        manager->mMapObjList->removeAll();
    }
    if (manager->mCamEvents != nullptr) {
        manager->mCamEvents->releaseAllSlots();
    }
    manager->mCamera = nullptr;
    if (manager->mMapSounds != nullptr) {
        delete manager->mMapSounds;
        manager->mMapSounds = nullptr;
    }
    if (manager->mMapEffects != nullptr) {
        delete manager->mMapEffects;
        manager->mMapEffects = nullptr;
    }
    if (manager->mMapObjList != nullptr) {
        delete manager->mMapObjList;
        manager->mMapObjList = nullptr;
    }
    if (manager->mCamEvents != nullptr) {
        delete manager->mCamEvents;
        manager->mCamEvents = nullptr;
    }
    gmTermManager();
    if (gmMenuSound != nullptr) {
        delete gmMenuSound;
        gmMenuSound = nullptr;
    }
    if (gmSoundMan != nullptr) {
        delete gmSoundMan;
        gmSoundMan = nullptr;
    }
    gmScene = nullptr;
    gmGameFlags &= ~(GAME_FLAG_INITIALIZED | GAME_FLAG_MAP_ENTERED);
    cf::CfScriptManager::resetInstance();
    CfObjectSelectorData::getInstance()->resetState();
    (manager)->resetManagerState();
    clearGameFlagData();
    // Cancel a file still being read before the stream is deleted.
    for (u32 i = 0; i < 3; ++i) {
        if (manager->mFiles[i] != nullptr) {
            manager->mFiles[i]->reset();
            if (manager->mFiles[i] != nullptr) {
                delete manager->mFiles[i];
                manager->mFiles[i] = nullptr;
            }
        }
    }
    if (manager->mResBuffer != nullptr) {
        delete manager->mResBuffer;
        manager->mResBuffer = nullptr;
    }
    gmCommandBufferState = 0;
    CfSoundMan::destroy();
    CfRes::tryFreePreloads();
    CfRes::tryFreeHeapPreloads();
    KyoshinHeap::shutdown();
    if (gmTaskMain != nullptr) {
        gmTaskMain->Remove();
        gmTaskMain = nullptr;
    }
    if (gmResManager != nullptr) {
        gmResManager->Remove();
        gmResManager = nullptr;
    }
    CBdat::clearEntry(1);
    if (gmPadTask != nullptr) {
        gmPadTask->Remove();
        gmPadTask = nullptr;
    }
}


void cf::CfGameManager::clearGameFlagMask(u32 mask) {
    gmGameFlags &= ~mask;
}


void cf::CfGameManager::resetSoundVolumes() {
    CfSoundMan::setMasterVolume(0.65f, 1.0f);
    MenuSndManager::setBgmOptionVolume(0.7f);
    MenuSndManager::setSeOptionVolume(1.0f);
}

// Field (re)entry: clear script requests and per-field state, name the field
// script ("<name>_<index>" or "<map><sub>f"), then either continue the
// saved game or load the map and put the party on it.
void cf::CfGameManager::enterMap(int mapId, int areaId, const char* name, int nameIndex,
                                      int restore) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    cf::CfScriptManager::clearMapScript();
    cf::CfScriptManager::clearAreaScript();
    cf::CfScriptManager::clearEventScript();
    gmEnabledPadFlags |= 0xFFFFFFFF;
    gmBgmTimer = 0.0f;
    clearBgmEntries();
    gmPreloadedEvent = 0;
    CfRes::tryFreePreloads();
    CfRes::tryFreeHeapPreloads();
    gmMapId = mapId;
    gmAreaId = areaId;
    gmGameFlags &= ~(GAME_FLAG_MAP_SET_UP | GAME_FLAG_MAP_OBJ_LOADED);
    gmPauseFlags &= ~PAUSE_FLAG_EVENT_SKIP;
    manager->mMapSounds->reset();
    manager->mMapEffects->release();
    manager->mMapObjList->removeAll();
    manager->mAreaScriptPeriod = 0;
    gmShortRangeTimer = 0.0f;
    for (u32 i = 0; i < 3; ++i) {
        if (manager->mFiles[i] != nullptr) {
            manager->mFiles[i]->reset();
        }
    }
    if (name != nullptr) {
        manager->mScriptName.format("%s_%02d", name, nameIndex);
    } else {
        manager->mScriptName.format("%02d%02df", mapId, areaId);
    }
    clearGameFlagData();
    CScriptObjectTable::getInstance()->clear();
    CCharVoiceMan::clearStoryLine();
    if (gmPendingStoryProgress >= 0) {
        setStoryProgress(gmPendingStoryProgress, false);
        gmPendingStoryProgress = -1;
    }
    int reentered = gmTestGameFlags(GAME_FLAG_MAP_ENTERED);
    if (reentered) {
        gmGameFlags &= ~0xFFFF; // all bits up to GAME_FLAG_EVENT_SCRIPT
        manager->leaveScene();
        cf::CfGameManager::pushSceneCommand(SCENE_CMD_WAIT_FRAMES, 2, 0, nullptr, 0);
    }
    gmGameFlags |= GAME_FLAG_MAP_ENTERED;
    resetSoundVolumes();
    if (restore) {
        continueSavedGame();
        return;
    }
    if (!reentered && mapId != 0 && areaId != 0) {
        CTutorial::setAllShown(true);
    }
    manager->requestMap(mapId, areaId);
    manager->mResBuffer->pumpCommands(&gmCommandBufferState);
    ml::CVec3 pos(0.0f, 1.5f, 1.0f);
    spawnPartyActor(&pos, 0.0f);
    cf::CfGameManager::pushSceneCommand(SCENE_CMD_SPAWN_LANDMARKS, 0, 0, nullptr, 0);
    cf::CHelpManager::sInstance->reset();
}

void cf::CfGameManager::loadMapTables(u32 mapId, u32 areaId) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    cf::CfBdat::loadMapBdatFileDataPointers(mapId, areaId);
    cf::CfGameManager::setMapPopSheet(mapId, areaId);
    if (manager->mMapSounds != nullptr) {
        manager->mMapSounds->fill();
    }
}

bool cf::CfGameManager::isActiveMember(u32 charId) {
    int group;
    int index;
    cf::CtrlObjectParamSlots* party = CtrlObjectParamWork::getSlots();
    bool found = party->findGroupIndex(charId, &group, &index);
    bool result = false;
    if (found && group == cf::CtrlObjectParamPartyIds::PARTY_BATTLE) result = true;
    return result;
}


u32 cf::CfGameManager::getSlotItemKind(u32 slot) {
    u32 kind = 0;
    switch (slot) {
    case 0: kind = ITEM_KIND_HEAD; break;
    case 1: kind = ITEM_KIND_BODY; break;
    case 2: kind = ITEM_KIND_ARM; break;
    case 3: kind = ITEM_KIND_WAIST; break;
    case 4: kind = ITEM_KIND_LEGG; break;
    case 5: kind = ITEM_KIND_WEAPON; break;
    }
    return kind;
}

// Moves a party member's equipment between their character entry and the
// item block when they join (joining != 0) or leave the roster. Joining
// re-creates each stored piece as an equipped record and re-sockets the gems
// stashed in the block's gem table; leaving copies each equipped piece back
// into the block, stashes its gems in the gem table and clears the slot.
bool cf::CfGameManager::transferMemberEquipment(u16 charId, u32 joining) {
    BdatHeader* bdat = ::cf::CfBdat::spBtlPcListFileData;
    cf::CtrlObjectParamEntry* entry = CtrlObjectParamWork::getCharEntry(charId);
    int gemSlot = 0;
    for (int slot = 0; slot <= cf::CtrlObjectParamEquipStats::SLOT_WEAPON; ++slot) {
        u32 row = entry->getSlotRowId(slot);
        u32 kind = getSlotItemKind(slot);
        CItemData* stored = CItemBlock::getHeldItem(kind, charId, 0);
        if (joining) {
            CItemBlock::setHeldFlag(charId, 0, kind);
            if (row == 0 && slot == cf::CtrlObjectParamEquipStats::SLOT_WEAPON) {
                row = getBdatStringColumnValue(bdat, "def_wpn", charId).h;
            }
            if (row != 0) {
                s16 index = -1;
                u32 extra;
                if (CItemBlock::findOrCreateItem(row, &index, 1, &extra) == nullptr) {
                    return false;
                }
                getItemKind(row);
                entry->writeEquipSlot(slot, index);
                CItemData* equipped = entry->getEquipItem(slot);
                u32 storedKind = 0;
                if (slot == cf::CtrlObjectParamEquipStats::SLOT_HEAD) {
                    storedKind = ITEM_KIND_HEAD;
                } else if (slot == cf::CtrlObjectParamEquipStats::SLOT_BODY) {
                    storedKind = ITEM_KIND_BODY;
                } else if (slot == cf::CtrlObjectParamEquipStats::SLOT_ARM) {
                    storedKind = ITEM_KIND_ARM;
                } else if (slot == cf::CtrlObjectParamEquipStats::SLOT_WAIST) {
                    storedKind = ITEM_KIND_WAIST;
                } else if (slot == cf::CtrlObjectParamEquipStats::SLOT_LEGG) {
                    storedKind = ITEM_KIND_LEGG;
                } else if (slot == cf::CtrlObjectParamEquipStats::SLOT_WEAPON) {
                    storedKind = ITEM_KIND_WEAPON;
                }
                CItemData* previous =
                    CItemBlock::getHeldItem(storedKind, charId, 0);
                if (previous != nullptr && previous->getId() != 0) {
                    int gemCount = previous->getGemSlotNum();
                    if (gemCount > 4) {
                        gemCount = 4;
                    }
                    equipped->getImpl()->setSlotNum(equipped, gemCount);
                    if (1 <= charId && charId <= 11) {
                        for (int gem = 0; gem < gemCount; ++gem) {
                            for (int i = 0; i < 8; ++i) {
                                CItemGemOwner* owner = CItemBlock::getGemOwner(charId, i);
                                if (slot == owner->mSlot - 1 && gem == owner->mGem) {
                                    CItemData* stash =
                                        CItemBlock::getHeldItem(ITEM_KIND_GEM, charId, i);
                                    if (stash->mBits != 0) {
                                        owner->mSlot = 0;
                                        owner->mGem = 0;
                                        s16 gemIndex;
                                        CItemData* rec = stash->addToItemBlock(&gemIndex);
                                        stash->getImpl()->clear(stash);
                                        if (rec == nullptr || gemIndex == -1) {
                                            cf::CfGameManager::checkAllItems();
                                        }
                                        if (rec != nullptr) {
                                            equipped->getImpl()
                                                ->setSlotGemId(equipped, gem, gemIndex);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                entry->refreshGemsAndHeal();
            }
        } else {
            s16 index = entry->getEquipSlot(slot);
            CItemData* equipped = entry->getEquipItem(slot);
            if (index != -1) {
                memcpy(stored, equipped, sizeof(CItemData));
                if (1 <= charId && charId <= 11) {
                    for (int gem = 0;
                         gem < equipped->getGemSlotNum(); ++gem) {
                        CItemData* rec = equipped->slotRec(gem);
                        if (rec != nullptr) {
                            CItemGemOwner* owner = CItemBlock::getGemOwner(charId, gemSlot);
                            CItemData* stash = CItemBlock::getHeldItem(ITEM_KIND_GEM, charId, gemSlot);
                            owner->mSlot = slot + 1;
                            owner->mGem = gem;
                            *stash = *rec;
                            rec->getImpl()->clear(rec);
                            gemSlot++;
                        }
                    }
                }
                stored->getImpl()->clearSlotGems(stored);
                CItemBlock::setHeldFlag(charId, 1, kind);
                entry->removeEquipSlot(slot);
            } else {
                CItemBlock::setHeldFlag(charId, 0, kind);
                stored->getImpl()->clear(stored);
            }
        }
    }
    if (!joining && 1 <= charId && charId <= 11) {
        for (int i = gemSlot; i < 8; ++i) {
            CItemGemOwner* owner = CItemBlock::getGemOwner(charId, i);
            CItemData* stash = CItemBlock::getHeldItem(ITEM_KIND_GEM, charId, i);
            owner->mSlot = 0;
            owner->mGem = 0;
            stash->getImpl()->clear(stash);
        }
    }
    return true;
}


// Two stretches of this file (here, and from spawnParty to playJumpInEffects) are compiled with
// inlining off: retail calls every inline and template function out of line in them, while the code
// around them expands the same functions. CfObjectManager has four such stretches.
#pragma dont_inline on  // noinline-ok: retail calls every small function of this stretch out of line

void cf::CfGameManager::checkCharItems(u16 dataId) {
    cf::CtrlObjectParamEntry* data = CtrlObjectParamWork::getCharEntry(dataId);
    u32 total = 0; // nothing reads the sum
    for (s32 i = 0; i < 5; ++i) {
        total += data->mSkillTable.getRowSp(i);
    }
    for (s32 i = 0; i <= cf::CtrlObjectParamEquipStats::SLOT_WEAPON; ++i) {
        u32 value = data->getSlotRowId(i);
        if (value == 0) {
            continue;
        }
        CfBdat::getItemName(value);
        CItemData* group = data->getEquipItem(i);
        if (group == nullptr) {
            continue;
        }
        for (s32 j = 0; j < group->getGemSlotNum(); ++j) {
            const CItemRec* gem = group->getGemSlot(j);
            if (gem != nullptr && !gem->isEnabled()) {
                group->getGemSlotId(j);
            }
        }
    }
}


void cf::CfGameManager::checkAllItems() {
    for (u16 dataId = 1; dataId <= 13; ++dataId) {
        cf::CfGameManager::checkCharItems(dataId);
    }
    for (u16 dataId = 1; dataId <= 11; ++dataId) {
        CtrlObjectParamWork::getCharEntry(dataId);
        for (s32 index = 0; index <= 5; ++index) {
            if (CItemBlock::testHeldFlag(
                    dataId, cf::CfGameManager::getSlotItemKind(index))) {
                CItemData* packed = CItemBlock::getHeldItem(
                    cf::CfGameManager::getSlotItemKind(index), dataId, 0);
                CfBdat::getItemName(packed->getId());
            }
        }
        for (s32 slot = 0; slot < 8; ++slot) {
            if (CItemBlock::getGemOwner(dataId, slot)->mSlot > 0) {
                CItemBlock::getHeldItem(ITEM_KIND_GEM, dataId, slot);
            }
        }
    }
}


#pragma dont_inline reset  // noinline-ok: closes the block above

// True when a character id (never 0) is one of the nine in a list.
// name-guess: retail inlines it into both roster loops.
static inline bool isMemberListed(const s16* list, int charId) {
    if (charId > 0) {
        for (int i = 0; i < 9; ++i) {
            if (charId == list[i]) {
                return true;
            }
        }
    }
    return false;
}

// Brings the party in line with a list of character ids: drops members who left, adds new
// ones and gives a new member the average level of the party. With `compacts` the gaps are
// closed and a new member takes the first free place, else it takes its place in the list.
void cf::CfGameManager::setParty(const s16* list, s32 compacts) {
    cf::CtrlObjectParamSlots* party = CtrlObjectParamWork::getSlots();
    party->validate();
    s16 oldIds[9] = {party->ids.all[0], party->ids.all[1], party->ids.all[2], party->ids.all[3], party->ids.all[4],
                    party->ids.all[5], party->ids.all[6], party->ids.all[7], party->ids.all[8]};

    if (cf::CfGameManager::getFollowCamera()) {
        cf::CfGameManager::getFollowCamera()->setTarget(nullptr);
    }

    cf::CfGameManager* gm = cf::CfGameManager::getInstance();
    for (int i = 0; i < 3; ++i) {
        if (gm->mPlayers[i] != nullptr) {
            cf::CfGameManager::releaseObject(gm->mPlayers[i]);
            gm->mPlayers[i] = nullptr;
        }
    }

    // Those who leave.
    for (int i = 0; i < ARRAY_SIZE(oldIds); ++i) {
        if (oldIds[i] != 0 && !isMemberListed(list, oldIds[i])) {
            cf::CfGameManager::transferMemberEquipment(oldIds[i], 0);
            party->removeMember(oldIds[i]);
        }
    }
    if (compacts) {
        party->compact();
    }

    // Those who join.
    for (int i = 0; i < ARRAY_SIZE(oldIds); ++i) {
        if (list[i] != 0 && !isMemberListed(oldIds, list[i])) {
            CItemBlock::setCharPlaces(list[i], 1);
            cf::CfGameManager::transferMemberEquipment(list[i], 1);
            if (compacts) {
                if (!party->addMember(list[i], 1)) {
                    party->addMember(list[i], 2);
                }
            } else if (i < 3) {
                party->insertMember(list[i], 1, i);
            } else {
                party->insertMember(list[i], 2, i - 3);
            }
        }
    }

    // The average level of all who have joined. Fiora counts as a Mechon only.
    float total = 0.0f;
    int count = 0;
    int averageLevel = 0;
    for (int i = cf::CHARA_SHULK; i <= cf::CHARA_FIORA_MECHON; ++i) {
        if (i != cf::CHARA_FIORA && cf::CfGameManager::isCharJoined(i)) {
            u16 level = CtrlObjectParamWork::getCharEntry(i)->getTableLevel();
            ++count;
            total += level;
        }
    }
    if (count != 0) {
        averageLevel = static_cast<int>(total / count + (total / count > 0.0f ? 0.5 : -0.5));
    }

    u32 bonus = getGameFlag(FLAG_NAMED_COUNT);
    u32 defeated = countNamedDefeated();

    for (int i = 0; i < ARRAY_SIZE(oldIds); ++i) {
        u32 charaId = list[i];
        if (charaId != 0 && cf::CfGameManager::setCharJoined(charaId, 1)) {
            cf::CtrlObjectParamEntry* chara = CtrlObjectParamWork::getCharEntry(charaId);
            if (averageLevel != 0 && charaId != 11 && !isGameFlagSet(FLAG_GAME_CLEAR)) {
                chara->setTableLevel(averageLevel);
                chara->refreshCharEntry(0);
                chara->gainExpApSp(0, gmJoinArtsPointTable[charaId], 0);
                if (cf::CHARA_FIORA <= charaId && charaId <= cf::CHARA_FIORA_MECHON) {
                    chara->setLinkPoints((static_cast<u16>(chara->getTableLevel()) - 1) + defeated + bonus);
                }
            } else {
                int level = static_cast<u16>(chara->getTableLevel());
                if (charaId == cf::CHARA_FIORA) {
                    cf::CtrlObjectParamEntry* mechon = CtrlObjectParamWork::getCharEntry(cf::CHARA_FIORA_MECHON);
                    if (level < static_cast<u16>(mechon->getTableLevel())) {
                        level = static_cast<u16>(mechon->getTableLevel());
                    }
                }
                if (cf::CHARA_FIORA <= charaId && charaId <= cf::CHARA_FIORA_MECHON) {
                    chara->setLinkPoints((level - 1) + defeated + bonus);
                }
            }
            if (charaId == cf::CHARA_FIORA_MECHON) {
                cf::CtrlObjectParamEntry* fiora = CtrlObjectParamWork::getCharEntry(cf::CHARA_FIORA);
                chara->mSkillTable.SetActiveSlot(fiora->mSkillTable.mActiveSlot);
                chara->mParam.setAp(fiora->mParam.getAp());
            }
        }
    }
    if (compacts) {
        party->compact();
    }
}


void cf::CfGameManager::copyCharParam(u32 fromId, u32 toId) {
    reslist<cf::CfObject*>* list = getPcObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); it++) {
        cf::CfObjectPc* pc = static_cast<cf::CfObjectPc*>(*it);
        if (pc->getDataIndex() == toId) {
            pc->copyParamFrom(fromId, toId);
            return;
        }
    }
    CtrlObjectParamWork::copyCharRow(fromId, toId);
}


bool cf::CfGameManager::isInBattle() {
    return gmBattleActorCount > 0;
}


void cf::CfGameManager::setPauseMode(bool enabled) {
    if (enabled) {
        gmGameFlags |= GAME_FLAG_MAP_ENTERED;
    } else {
        gmGameFlags &= ~GAME_FLAG_MAP_ENTERED;
    }

    if (enabled) {
        gmPauseFlags |= PAUSE_FLAG_PAUSE_MODE;
    } else {
        gmPauseFlags &= ~PAUSE_FLAG_PAUSE_MODE;
    }

    if (enabled) {
        gmEnabledPadFlags = 0;
        gmEnabledPadFlags |= PAD_INPUT_FLAG_CLASSIC_A;
        gmEnabledPadFlags |= PAD_INPUT_FLAG_CORE_A | PAD_INPUT_FLAG_HOME | PAD_INPUT_FLAG_PLUS;
    } else {
        gmEnabledPadFlags |= 0xFFFFFFFF;
    }
}


void cf::CfGameManager::togglePauseFlag(u32 mask, bool enable) {
    if (enable) {
        gmPauseFlags |= mask;
    } else {
        gmPauseFlags &= ~mask;
    }
}

u16 cf::CfGameManager::getLastLandmarkId() { return gmLastLandmarkId; }


void cf::CfGameManager::setLastLandmarkId(u16 value) {
    gmLastLandmarkId = value;
}

bool cf::CfGameManager::isLeaderInside() { return gmLeaderInside; }

inline void cf::CfGameManager::trackPlayerMove() {
    CfObjectMove* player = getPlayer(0);
    ml::CVec3 prevPos(0.0f, 0.0f, 0.0f);
    if (player != nullptr) {
        prevPos = *player->getPosVector();
    }
    if (gmEnemyHoldFrames != 0) {
        gmEnemyHoldFrames--;
    }
    gmUpdateObjects(player, gmEnemyHoldFrames != 0);
    if (player != nullptr) {
        mPlayerMove = *player->getPosVector() - prevPos;
        gmLeaderPos = *player->getPosVector();
        gmLeaderYaw = player->getRotYDeg();
    }
}

void cf::CfGameManager::updateField() {
    CfGameManager* manager = getInstance();
    CfSoundMan::updateAllRecords();
    if (!CTaskGame::isExiting() && !isSceneStopped()) {
        cf::CfScriptManager::updateInstance();
    }
    dispatchTextCallbacks();
    CActParamAnim::allowVision();

    manager->trackPlayerMove();
    if (manager->mCamEvents != nullptr) {
        manager->mCamEvents->update();
    }
    if (manager->mMap != nullptr && manager->mMap->isReady()) {
        if ((gmGameFlags & GAME_FLAG_EVENT) == 0) {
            manager->updateBattleBgm();
            MenuSndManager::checkEventBgmEnd();
        } else {
            gmBattleActorCount = 0;
            gmBattleEnemyCount = 0;
        }
        manager->updateFieldBgm();
    }
    manager->restoreBattleUi();
}

void cf::CfGameManager::drawField() {
    if (CView::getCurrentView() == gmCurrentView) {
        gmCallNopA();
    }
}


void cf::CfGameManager::tailField() {
    if (CView::getCurrentView() == gmCurrentView) {
        gmCallNopB();
    }
}


u32 cf::CfGameManager::pushSceneCommand(u8 command, u32 option, u32 data, u32* args, int count) {
    CfGameManager* manager = getInstance();
    u32 result;
    if (manager->mResBuffer == nullptr) {
        result = 0;
    } else {
        result = manager->mResBuffer->pushRec(command, option, data, args, count);
    }
    return result;
}

bool cf::CfGameManager::cancelSceneCommand(u32 command) {
    CfGameManager* manager = getInstance();
    return manager->mResBuffer != nullptr ? manager->mResBuffer->cancelCommand(command) : false;
}


bool cf::CfGameManager::hasSceneCommand(u32 command) {
    CfGameManager* manager = getInstance();
    return manager->mResBuffer != nullptr ? manager->mResBuffer->hasCommand(command) : false;
}

void cf::CfGameManager::stubEmptyC(int flag) {}

void cf::CfGameManager::setDebugFlag(int mask, int enable) {}

void cf::CfGameManager::stubEmptyE(u32 mask) {}

u32 cf::CfGameManager::testDebugFlag(u32 mask) { return 0; }


void cf::CfGameManager::suspendNpcs() {
    cf::CfGameManager::getInstance();
    gmPauseFlags |= PAUSE_FLAG_NPCS_SUSPENDED;
    cf::CfObject* obj = firstNpcObject();
    while (obj != nullptr) {
        if ((obj->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) != 0) {
            static_cast<cf::CfObjectMove*>(obj)->setResSuspended(true);
        }
        obj = nextNpcObject(obj);
    }
}


void cf::CfGameManager::resumeNpcs() {
    cf::CfGameManager::getInstance();
    gmPauseFlags &= ~PAUSE_FLAG_NPCS_SUSPENDED;
    cf::CfObject* obj = firstNpcObject();
    while (obj != nullptr) {
        if ((obj->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) != 0) {
            static_cast<cf::CfObjectMove*>(obj)->setResSuspended(false);
        }
        obj = nextNpcObject(obj);
    }
}


// Retail compiles this block without inlining:
// getInstance, pushSceneCommand and the small CCol4/CVec3 helpers are all
// called out of line here, while the code on either side expands them.
#pragma dont_inline on  // noinline-ok: retail calls every small function of this stretch out of line

cf::CfObjectMove* cf::CfGameManager::spawnParty(u16 leaderId, const ml::CVec3* pos, u32 exactPos, float yaw) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    bool usePos = cf::CfGameManager::testGameFlags(GAME_FLAG_RESTORE_SAVE) || exactPos != 0;
    for (int i = 1; i < 3; ++i) {
        if (manager->mPlayers[i] != nullptr) {
            cf::CfGameManager::releaseObject(manager->mPlayers[i]);
            manager->mPlayers[i] = nullptr;
        }
    }
    cf::CfObject* result = cf::CfGameManager::createPc(
        "BTL_pclist", leaderId, 0, 1);
    cf::CtrlObjectParamEntry* entry = CtrlObjectParamWork::getCharEntry(leaderId);
    BdatHeader* file = cf::CfGameManager::getWeaponList();
    getBdatStringColumnValue(
        file, "def_mount",
        entry->getBaseRow5());
    if (result != nullptr) {
        if (usePos) {
            result->warp(pos);
        } else {
            result->warpToGround(pos, 20.0f);
        }
        result->snapRotYDeg(yaw);
        result->setImpl(new (CfRes::getHeapHandle()) cf::CfObjectImplWalker);
        result->createController(cf::CfObjectMove::CONTROLLER_REMOTE);
        result->loadRow();
        result->snapRotYDeg(yaw);
    }
    cf::CfGameManager::setFieldLeader(static_cast<cf::CfObjectMove*>(result));
    int* ids = CtrlObjectParamWork::getSlots()->getIds();
    if (result != nullptr) {
        for (int i = 1; i < 3; ++i) {
            if (ids[i] != 0) {
                cf::CfObjectMove* item = cf::CfGameManager::createPartyMember(
                    ids[i]);
                ml::CVec3 pos;
                cf::CfGameManager::getFollowPos(result, i, &pos);
                if (usePos) {
                    item->warp(&pos);
                } else {
                    item->warpToGround(
                        &pos, 10.0f);
                }
                item->snapRotY(result->getRotY());
                manager->mPlayers[i] = item;
            }
        }
    }
    return static_cast<cf::CfObjectMove*>(result);
}

// Follow point beside an object: mode 1/2 put it 2 units away at 135 degrees
// either side of the object's heading, mode 0 one unit above it; the
// object's position is added last. A missing object gives the origin.
void cf::CfGameManager::getFollowPos(cf::CfObject* obj, s32 index, ml::CVec3* out) {
    if (obj == nullptr) {
        out->setZero();
        return;
    }
    f32 heading = obj->getRotY();
    if (index == 0) {
        out->setZero();
        out->y = 1.0f;
    } else if (index == 1) {
        // 135 degrees to one side of the heading.
        f32 angle = heading + 3.0f * ml::pi / 4.0f;
        *out = ml::CVec3(2.0f * ml::math::sin(angle), 0.0f, 2.0f * ml::math::cos(angle));
    } else {
        // 135 degrees to the other side.
        f32 angle = heading + 3.0f * -ml::pi / 4.0f;
        *out = ml::CVec3(2.0f * ml::math::sin(angle), 0.0f, 2.0f * ml::math::cos(angle));
    }
    *out += *obj->getPosVector();
}

cf::CfObjectMove* cf::CfGameManager::spawnPartyActor(const ml::CVec3* pos, float yaw) {
    cf::CfGameManager::getInstance();
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player != nullptr) {
        static_cast<cf::CfObject*>(player)->warpToGround(
            pos, 10000.0f);
        player->snapRotYDeg(yaw);
        return player;
    }
    cf::CfObjectMove* object = cf::CfGameManager::spawnParty(
        gmLeaderId, pos, 0, yaw);
    cf::CfGameManager::assignCameraTarget(object);
    cf::CfGameManager::pushSceneCommand(SCENE_CMD_PLACE_PARTY, 0, 0, nullptr, 0);
    return object;
}

// Make `id` the leader and rebuild the party around it. With the leader unchanged only the
// members that differ from the party list are respawned.
cf::CfObjectMove* cf::CfGameManager::changeLeader(u16 id, u32 reset) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    bool keepPos = id != 0 && reset == 0;
    if (cf::CfGameManager::isInPresentation() || CfRes_isInRealtimeEvent()) {
        return player;
    }

    ml::CVec3 pos[3];
    f32 yaw[3];
    u8 inWater[3];
    u8 present[3];
    bool camFlag = cf::CfGameManager::testGameFlags(GAME_FLAG_LEADER_ON_VOLUME) != 0;
    for (int i = 0; i < 3; i++) {
        cf::CfObjectMove* member = cf::CfGameManager::getPlayer(i);
        if (member != nullptr) {
            cf::CActParamAnimGame* anim = member->getAnimTarget();
            pos[i] = *member->getPosVector();
            yaw[i] = member->getRotYDeg();
            inWater[i] = anim != nullptr ? member->getAnimTarget()->isInWater() : isSavedInWater();
            present[i] = 1;
            if (i == 0 && anim != nullptr && anim->isOnVolume()) {
                camFlag = true;
            }
        } else {
            pos[i].setZero();
            yaw[i] = 0.0f;
            inWater[i] = 0;
            present[i] = 0;
        }
        if (cf::CfGameManager::testGameFlags(GAME_FLAG_RESTORE_SAVE)) {
            inWater[i] = isNandInWater();
        }
        if (inWater[i] == 0) {
            pos[i].y += 0.01f;
        }
    }

    if (player != nullptr && id == player->getDataIndex()) {
        if (inWater[0] != 0 || keepPos) {
            player->setPos(&pos[0]);
        } else {
            player->setPosOnGround(&pos[0], 10000.0f);
        }
        bool changed = false;
        int* ids = CtrlObjectParamWork::getSlots()->getIds();
        for (int i = 1; i < 3; i++) {
            int current = 0;
            if (manager->mPlayers[i] != nullptr) {
                current = manager->mPlayers[i]->getDataIndex();
            }
            if (current != ids[i]) {
                cf::CfGameManager::releaseObject(manager->mPlayers[i]);
                manager->mPlayers[i] = nullptr;
                changed = true;
            }
        }
        for (int i = 1; i < 3; i++) {
            if (ids[i] != 0 && manager->mPlayers[i] == nullptr) {
                cf::CfObjectMove* member = cf::CfGameManager::createPartyMember(ids[i]);
                ml::CVec3 beside;
                cf::CfGameManager::getFollowPos(player, i, &beside);
                if (present[i] != 0) {
                    member->warp(&pos[i]);
                    member->snapRotYDeg(yaw[i]);
                } else {
                    member->warpToGround(&beside, 1000.0f);
                    member->snapRotY(player->getRotY());
                }
                manager->mPlayers[i] = member;
                changed = true;
            }
        }
        if (changed && reset != 0) {
            CUIBattleManager::releaseAll();
        }
        return player;
    }

    gmRemoveObject(player);
    manager->mPlayers[0] = nullptr;
    cf::CfObjectMove* leader =
        cf::CfGameManager::spawnParty(id, &pos[0], (inWater[0] | keepPos) != 0, yaw[0]);
    for (int i = 1; i < 3; i++) {
        if (manager->mPlayers[i] != nullptr) {
            cf::CfObjectMove* member = manager->mPlayers[i];
            if (present[i] != 0) {
                member->warp(&pos[i]);
                member->snapRotYDeg(yaw[i]);
                member->clearFlags(cf::CfObject::OBJ_PUT_ON_GROUND);
            }
        }
    }
    if (cf::CfGameManager::getCamera() != nullptr) {
        cf::CfGameManager::getCamera()->setTarget(leader);
    }
    if (leader != nullptr) {
        bool menuOpen = false;
        if (cf::CfGameManager::isSceneStopped() && CMainMenu::isAnyMenuOpen()) {
            menuOpen = true;
        }
        cf::CfGameManager::pushSceneCommand(SCENE_CMD_PLACE_PARTY, inWater[0], menuOpen, nullptr, 0);
        if (menuOpen) {
            if (camFlag) {
                cf::CfGameManager::enableGameFlag(GAME_FLAG_LEADER_ON_VOLUME);
            }
            CfRes_setPauseFlags(PAUSE_FLAG_KEEP_PARTY_PLACE);
        }
    }
    if (reset != 0 && cf::CfGameManager::isFieldReady()) {
        CUIBattleManager::releaseAll();
    }
    return leader;
}

cf::CfObject* cf::CfGameManager::createObjectByName(const char* name, u32 row) {
    CBdat::getInstance();
    const char* resource;
    BdatHeader* file = CBdat::getFP(name);
    resource = getBdatStringColumnValue(file, "resource", row).str;
    CBdat::getMaxRow(file);
    CBdat::getRowBase(file);
    cf::CfObject* obj = cf::CfGameManager::createObjectFromTokens(resource, nullptr, nullptr);
    obj->setDataName(name, row);
    return obj;
}

cf::CfObject* cf::CfGameManager::createObjectFromRes(u32 modelRes, u32 motionRes, cf::CfObjectImpl* impl) {
    return gmCreateObjectFromTokens(modelRes, motionRes, impl);
}


void cf::CfGameManager::releaseObject(CfObject* obj) { gmRemoveObject(obj); }


// Fills a pc spawn record for character `charId`: the part resources come
// from the equip slots for an npc, else from the character's base part rows. Then
// its motion, its weapon and what each hand holds and where.
void cf::CfGameManager::fillPcSpawnRecord(u16 charId, CfSpawnRecord* rec, u32 isNpc, u32 defaultMount) {
    CtrlObjectParamEntry* entry = CtrlObjectParamWork::getCharEntry(charId);
    rec->clear();
    if (isNpc != 0) {
        rec->setHeadRes(entry->getSlotRes0());
        rec->setBodyRes(entry->getSlotRes1());
        rec->setArmRes(entry->getSlotRes2());
        rec->setWaistRes(entry->getSlotRes3());
        rec->setLegRes(entry->getSlotRes4());
    } else {
        rec->setHeadRes(CfBdat::getPcPartsRes(charId, entry->getBaseRow0(), 1, 0));
        rec->setBodyRes(CfBdat::getPcPartsRes(charId, entry->getBaseRow1(), 2, 0));
        rec->setArmRes(CfBdat::getPcPartsRes(charId, entry->getBaseRow2(), 3, 0));
        rec->setWaistRes(CfBdat::getPcPartsRes(charId, entry->getBaseRow3(), 4, 0));
        rec->setLegRes(CfBdat::getPcPartsRes(charId, entry->getBaseRow4(), 5, 0));
    }

    u32 weaponRes = entry->getSlotRes5();
    u16 rightRow = getItemRow(entry->getWeaponId());
    u16 leftRow = 0;
    u16 kind = CfBdat::getWeaponMountColumn(rightRow, 1);
    if (kind == 3) {
        leftRow = rightRow;
    } else if (kind == 1) {
        leftRow = rightRow;
        rightRow = 0;
    }

    u32 weaponModel = getTagId1(weaponRes);
    if (isNpc != 0) {
        rec->setIsNpc(1);
        rec->setMotionRes(packFourFields(RES_KIND_MOTION_NPC, charId, 0, 0));
    } else if ((charId == cf::CHARA_DUNBAN || charId == 12 || charId == 13) && weaponModel == 0x2b) {
        rec->setMotionRes(packThreeFieldIds(charId, weaponModel, 0x14));
    } else {
        rec->setMotionRes(packThreeFieldIds(charId, 0, 0x14));
    }
    rec->setWeaponRes(weaponRes);
    rec->setRightWeapon(rightRow);
    rec->setLeftWeapon(leftRow);
    if (defaultMount != 0) {
        u32 right = getWeaponDefMount(rightRow, 0);
        rec->setRightMount(right);
        u32 left = getWeaponDefMount(leftRow, 1);
        rec->setLeftMount(left);
    } else {
        u32 right = getWeaponBatMount(rightRow, 0);
        rec->setRightMount(right);
        u32 left = getWeaponBatMount(leftRow, 1);
        rec->setLeftMount(left);
    }
}

cf::CfObject* cf::CfGameManager::createPc(const char* name, u16 charId, u32 npc, u32 unused) {
    cf::CfGameManager::getInstance();
    if (static_cast<u16>(charId + 0xFFFF) > 12) {
        return nullptr;
    }
    CfSpawnRecord record;
    cf::CfGameManager::fillPcSpawnRecord(charId, &record, npc, true);
    cf::CfObject* result =
        createObjectFromRecord(&record, nullptr);
    if (result != nullptr) {
        result->setDataName(name, charId);
        if (npc != 0) {
            result->setImpl(new (CfRes::getHeapHandle()) cf::CfObjectImplNpc);
            result->createController(cf::CfObjectMove::CONTROLLER_NPC);
        } else {
            result->setImpl(new (CfRes::getHeapHandle()) cf::CfObjectImplPc);
            result->createController(cf::CfObjectMove::CONTROLLER_PC);
        }
        result->loadRow();
    }
    return result;
}

// Dead-stripped from retail: the constructor of CfObjectImplObj and the destructor of its base
// CCharEffectObj stand here, before createObjByKey, which is the first to use them
// otherwise. The body is a guess after its two neighbours for player characters and NPCs.
cf::CfObject* cf::CfGameManager::createObjByName(const char* name, u16 row) {
    cf::CfObject* obj = cf::CfGameManager::createObjectByName(name, row);
    obj->setImpl(new (CfRes::getHeapHandle()) cf::CfObjectImplObj);
    obj->loadRow();
    return obj;
}

cf::CfObject* cf::CfGameManager::createObjByKey(u32 modelKey, u32 motionKey) {
    CfTFile* file = cf::CfGameManager::getInstance()->getObjectFile();
    cf::CfObject* result = nullptr;
    if (!file->isLoadFailed()) {
        TextEntry* model = file->findEntryByKey(modelKey);
        TextEntry* motion = file->findEntryByKey(motionKey);
        if (model != nullptr && model->hash != 0) {
            u32 motionHash = motion != nullptr ? motion->hash : 0;
            result = cf::CfGameManager::createObjectFromRes(model->hash, motionHash, nullptr);
            if (result != nullptr) {
                result->setImpl(new (CfRes::getHeapHandle()) cf::CfObjectImplObj);
            }
            if (result != nullptr) {
                result->loadRow();
            }
        }
    }
    return result;
}


cf::CfObject* cf::CfGameManager::createMapEffect(u32 effectId, u32 unused) {
    CfTFile* file = cf::CfGameManager::getInstance()->getObjectFile();
    cf::CfObject* result = nullptr;
    if (!file->isLoadFailed() &&
        file->firstEntry3() != nullptr) {
        u32 packed = packThreeFields(RES_KIND_EFFECT_MAP, gmMapId, gmAreaId);
        u32 resource = packFourFields(RES_KIND_EFFECT_MAP, gmMapId, gmAreaId, effectId);
        result = cf::CfGameManager::createObjectFromRes(packed, resource, nullptr);
        if (result != nullptr) {
            result->setKindFlags(cf::CfObject::KIND_EFFECT | cf::CfObject::KIND_MAP_EFFECT);
        }
    }
    return result;
}


cf::CfObject* cf::CfGameManager::createCommonEffect(u32 effectId) {
    cf::CfGameManager::getInstance();
    u32 packedId = packResourceId(RES_KIND_EFFECT_COMMON, 1);
    u32 resource = packFourFields(RES_KIND_EFFECT_COMMON, 1, 0, effectId);
    cf::CfObject* result =
        cf::CfGameManager::createObjectFromRes(packedId, resource, nullptr);
    if (result != nullptr) {
        result->setKindFlags(cf::CfObject::KIND_EFFECT | cf::CfObject::KIND_COMMON_EFFECT);
    }
    return result;
}


cf::CfObjectEff* cf::CfGameManager::createEffectFromRes(u32 effectRes, ResInfoEntry* info, u32 fileRes) {
    cf::CfObjectEff* result = nullptr;
    if (fileRes != 0 && info != nullptr) {
        cf::CfGameManager::getInstance();
        result = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createObjectFromRes(fileRes, effectRes, nullptr));
        if (result != nullptr) {
            result->setResEntry(info);
        }
    }
    return result;
}


cf::CfObject* cf::CfGameManager::createNpcByName(const char* name, u16 row) {
    cf::CfObject* obj = cf::CfGameManager::createObjectByName(name, row);
    obj->setImpl(new (CfRes::getHeapHandle()) cf::CfObjectImplNpc);
    obj->createController(cf::CfObjectMove::CONTROLLER_NPC);
    obj->loadRow();
    return obj;
}

cf::CfObjectMove* cf::CfGameManager::createPartyMember(u16 charId) {
    return static_cast<cf::CfObjectMove*>(cf::CfGameManager::createPc(
        "BTL_pclist", charId, 0, 0));
}

cf::CfObject* cf::CfGameManager::createEnemyByName(const char* name, u32 index, u16 group, u32 slot) {
    s32 row = index;
    cf::CfObject* result =
        cf::CfGameManager::createObjectByName(name, index);
    if (result != nullptr) {
        ml::FixStr<32> text;
        text.format(
            "%s%02d%02d", name,
            gmMapId, gmAreaId);
        result->setDataName(text, row);
        result->setImpl(new (CfRes::getAllocHandle()) cf::CfObjectImplEne);
        result->createController(cf::CfObjectMove::CONTROLLER_ENEMY);
        static_cast<cf::CfObjectMove*>(result)->setGroupId(group, slot);
        BdatHeader* file = CBdat::getFP(text);
        s32 first = CBdat::getRowBase(file);
        s32 count = CBdat::getMaxRow(file);
        s32 end = first + count;
        if (row < first ||
            row >= end) {
            result->setDataIndex(1);
        }
        result->loadRow();
    }
    return result;
}


cf::CfObjectColl* cf::CfGameManager::createCollisionArea() { return gmCreateAttrArea(); }

cf::CfObject* cf::CfGameManager::createPointByName(const char* name, u16 index) {
    cf::CfObject* obj = gmCreateAttrArea();
    if (obj != nullptr) {
        obj->setDataName(name, index);
        obj->loadRow();
    }
    return obj;
}

cf::CfObject* cf::CfGameManager::createObjectFromTokens(const char* modelName, const char* motionName, cf::CfObjectImpl* impl) {
    u32 modelRes = parseTokenFile(modelName);
    u32 motionRes = parseTokenFile(motionName);
    return gmCreateObjectFromTokens(modelRes, motionRes, impl);
}

cf::CfObject* createObjectFromRecord(
    const CfSpawnRecord* record, cf::CfObjectImpl* impl) {
    return gmCreateObject(record, impl);
}


void cf::CfGameManager::assignCameraTarget(cf::CfObject* target) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    manager->mCamera = manager->mCamEvents->restartCamera(0, target);
}


void cf::CfGameManager::setPlayerCamera(bool special, int blend) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    if (special) {
        manager->mCamera = CfCamEventManager::switchCamera(CfCam::TYPE_LOOKAT, manager->mPlayers[0], 0, 0, 0,
                                                           nullptr, 0);
    } else {
        cf::CfObjectMove* player = manager->mPlayers[0];
        manager->mCamera = CfCamEventManager::switchCamera(CfCam::TYPE_FOLLOW, player, blend, 0, 0, nullptr, 0);
        manager->mCamEvents->releaseSlotOfType(CfCam::TYPE_LOOKAT);
    }
}


void cf::CfGameManager::createFollowCamera(u32 blend, u32 behindTarget,
                                                       u32 blendFrames) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    cf::CfObjectMove* player = manager->mPlayers[0];
    manager->mCamera = CfCamEventManager::switchCamera(CfCam::TYPE_FOLLOW, player, blend, behindTarget, 0,
                                                       nullptr, blendFrames);
    manager->mCamEvents->releaseSlotOfType(CfCam::TYPE_LOOKAT);
    manager->mCamEvents->releaseSlotOfType(CfCam::TYPE_BATTLE_FIRST);
}


void cf::CfGameManager::createCamera(u32 type, cf::CfObjectMove* target) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    manager->mCamera = CfCamEventManager::switchCamera(type, target, 0, 0, 0, nullptr, 0);
}


void cf::CfGameManager::createPlayerCamera(u32 type, u32 blend) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    cf::CfObjectMove** slot = &manager->mPlayers[0];
    cf::CfObjectMove* player = *slot;
    manager->mCamera = CfCamEventManager::switchCamera(type, player, blend, 0, 0, nullptr, 0);
}

void cf::CfGameManager::beginCameraKeys(u32 type, u32 spline, u32 blendFrames,
                                          u32 kind, cf::CfObject* target) {
    cf::CfGameManager::getInstance()->mCamEvents->start(type, spline, blendFrames, kind, target);
}


void cf::CfGameManager::endCameraKeys() {
    getInstance()->mCamEvents->startTracks();
}


void cf::CfGameManager::addCameraKey(u16 frame, ml::CVec3* pos, ml::CVec3* target,
                                      f32 fov, int kind) {
    cf::CfGameManager::getInstance()->mCamEvents->pushKey(frame, *pos, *target, fov, kind, 0);
}


bool cf::CfGameManager::isCameraKeyMoving() {
    return getInstance()->mCamEvents->isTrackActive();
}

void cf::CfGameManager::setCameraMode(u32 mode) {
    switch (mode) {
    case CfCam::TYPE_FOLLOW:
        break;
    case CfCam::TYPE_LOOKAT:
    case CfCam::TYPE_DIRECTION:
    case CfCam::TYPE_TARGET:
        cf::CfGameManager::setPlayerCamera(true, 0);
        cf::CfGameManager::getCamera()->setType(mode);
        return;
    case 11:
        cf::CfGameManager::setPlayerCamera(true, 0);
        cf::CfGameManager::getCamera()->setType(mode);
        return;
    case CfCam::TYPE_BATTLE_FIRST:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
    case 37:
    case 38:
    case 39:
    case 40:
    case 41:
    case 42:
    case CfCam::TYPE_BATTLE_LAST:
        cf::CfGameManager::getCamera()->setType(mode);
    default:
        return;
    }
    cf::CfGameManager::setPlayerCamera(false, 0);
}


cf::CfCam* cf::CfGameManager::getCamera() {
    return getInstance()->mCamera;
}


cf::CfCam* cf::CfGameManager::getFollowCamera() {
    CfCamEventManager* manager = getInstance()->mCamEvents;
    return manager != nullptr ? manager->getFollowCam() : nullptr;
}


void cf::CfGameManager::addPopId(int popId) { gmAddPopId(popId); }


void cf::CfGameManager::setPopSheet(const char* name) {
    CfBdat::setPopList(name);
    gmSetPopSheet(name);
}

void cf::CfGameManager::setMapPopSheet(u32 mapId, u32 areaId) {
    ml::FixStr<64> name;
    name.format("poplist%02d%02d", mapId, areaId);
    cf::CfGameManager::setPopSheet(name);
}


u32 cf::CfGameManager::getStoryProgress() { return getGameFlag(FLAG_SCENARIO); }

void cf::CfGameManager::setStoryProgress(u32 value, bool makeCurrent) {
    setGameFlag(FLAG_SCENARIO, value);
    if (!isManagerInitialized() || makeCurrent) gmPendingStoryProgress = value;
}

u32 cf::CfGameManager::getQuestProgress(u32 questId) {
    return getGameFlag(questId + FLAG_QUEST);
}


bool cf::CfGameManager::isCharJoined(u32 charId) {
    return (getGameFlag(FLAG_JOINED_CHARS) & (1U << charId)) != 0;
}

bool cf::CfGameManager::setCharJoined(u32 charId, bool joined) {
    u32 flags = getGameFlag(FLAG_JOINED_CHARS);
    u32 mask = 1U << charId;
    bool changed = false;
    if (joined) {
        changed = (flags & mask) == 0;
        flags |= mask;
    } else {
        flags &= ~mask;
    }
    setGameFlag(FLAG_JOINED_CHARS, flags);
    return changed;
}

s32 cf::CfGameManager::getAffinityIndex(s32 charA, s32 charB) {
    ResourceIndexTable table = {{
        {-1,  1,  2,  3,  4,  5,  6,  2},
        { 1, -1,  7,  8,  9, 10, 11,  7},
        { 2,  7, -1, 12, 13, 14, 15, -1},
        { 3,  8, 12, -1, 16, 17, 18, 12},
        { 4,  9, 13, 16, -1, 19, 20, 13},
        { 5, 10, 14, 17, 19, -1, 21, 14},
        { 6, 11, 15, 18, 20, 21, -1, 15},
        { 2,  7, -1, 12, 13, 14, 15, -1},
    }};
    if (1 > charA || 8 < charA) {
        return -1;
    }
    if (1 > charB || 8 < charB) {
        return -1;
    }
    s32 row = charA - 1;
    s32 col = charB - 1;
    return table.values[row][col];
}


s32 cf::CfGameManager::getAffinity(s32 charA, s32 charB) {
    s32 index = cf::CfGameManager::getAffinityIndex(charA, charB);
    if (index == -1) {
        return -1;
    }
    if (index >= 22) {
        return -1;
    }
    return getGameFlag(index + FLAG_PC_RELATE);
}


void cf::CfGameManager::clampValueToRange(s32 minimum, s32* value, s32 maximum) {
    if (*value < minimum) {
        *value = minimum;
    } else if (*value > maximum) {
        *value = maximum;
    }
}

void cf::CfGameManager::addAffinity(s32 charA, s32 charB, s32 amount) {
    s32 value = cf::CfGameManager::getAffinity(charA, charB);
    if (value == -1) {
        return;
    }
    s32 index = cf::CfGameManager::getAffinityIndex(charA, charB);
    if (index == -1) {
        return;
    }
    if (index >= 22) {
        return;
    }
    value += amount;
    cf::CfGameManager::clampValueToRange(0, &value, 5000);
    setGameFlag(index + FLAG_PC_RELATE, value);
    CUIWindowManager::createMenuUpdate(CUIWindowManager::NOTICE_PARTY_AFFINITY, 0, index, amount);
}


u32 cf::CfGameManager::isAwardEarned(u32 awardId) { return getGameFlag(awardId + FLAG_AWARD); }

void cf::CfGameManager::setAwardEarned(u32 awardId, bool earned) {
    if (cf::CfGameManager::getStoryProgress() > 3 ||
        cf::CfGameManager::isNewGamePlus()) {
        if (!isApplyingSave()) {
            setGameFlag(awardId + FLAG_AWARD, earned);
        }
    }
}


u32 cf::CfGameManager::getAwardCount(u32 awardId) { return getGameFlag(awardId + FLAG_AWARD_COUNT); }


void cf::CfGameManager::setAwardCount(u32 awardId, u32 count) {
    if (count <= 0xFFFF && !isApplyingSave()) {
        setGameFlag(awardId + FLAG_AWARD_COUNT, count);
    }
}

void cf::CfGameManager::queueAward(u32 awardId) {
    if (!cf::CfGameManager::isAwardEarned(awardId)) {
        if (gmAwardQueue.size() >= 32) {
            u16 removed = gmAwardQueue.pop_front();
            cf::CfGameManager::setAwardEarned(removed, true);
        }
        u16 queued = awardId;
        gmAwardQueue.push_back(queued);
    }
}


void cf::CfGameManager::flushAwardQueue() {
    while (gmAwardQueue.size() != 0) {
        u16 value = gmAwardQueue.pop_front();
        cf::CfGameManager::setAwardEarned(value, true);
    }
}


void cf::CfGameManager::copyAwardQueue(u16* values) {
    u16* output = values;
    s32 count = 0;
    while (gmAwardQueue.size() != 0) {
        *output = gmAwardQueue.pop_front();
        ++output;
        ++count;
    }
    values[count] = 0;
    for (s32 i = 0; i < count; ++values, ++i) {
        gmAwardQueue.push_back(*values);
    }
}


cf::CfMapEffectManager* cf::CfGameManager::getMapEffectManager() {
    return getInstance()->mMapEffects;
}


bool cf::CfGameManager::isMapReady() {
    cf::CfObjectMap* object = getMap();
    return object != nullptr ? object->isReady() : false;
}


void cf::CfGameManager::setMapRow(u32 mapId, u32 areaId) { CfBdat::setCurMapRow(mapId, areaId); }


void cf::CfGameManager::setTimeStop(bool enable) {
    cf::CfGameManager::getInstance();
    if (enable) {
        cf::CfGameManager::enableGameFlag(GAME_FLAG_TIME_STOP);
        gmScene->setTimeScale(0.0f);
    } else {
        cf::CfGameManager::clearGameFlagMask(GAME_FLAG_TIME_STOP);
        gmScene->setTimeScale(1.0f);
    }
    CfSoundMan::pauseAllRecords(enable, 10);
}


bool cf::CfGameManager::isSceneStopped() {
    if (isPauseFlagSet(PAUSE_FLAG_TIME_SKIP)) {
        return false;
    }

    getInstance();
    return gmScene->getFrameDelta() <= ml::epsilon;
}

void cf::CfGameManager::resetCameraTarget() {
    CfCamEventManager* cameraManager = CfCamEventManager::getInstance();
    if (cameraManager != nullptr) {
        cf::CfObjectMove* data = cf::CfGameManager::getLeader();
        if (data != nullptr) {
            cf::CfCam* cam = cameraManager->getFollowCam();
            if (cam != nullptr) {
                cam->setTarget(data);
            }
        }
    }
}


void cf::CfGameManager::swapLeader(cf::CfObjectMove* player) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    cf::CfObjectMove* previous = manager->mPlayers[0];
    if (manager->mPlayers[0] != player) {
        manager->mPlayers[0] = player;
        for (s32 i = 1; i < 3; ++i) {
            if (player == manager->mPlayers[i]) {
                manager->mPlayers[i] = previous;
                break;
            }
        }
    }
}

void cf::CfGameManager::reorderPlayers() {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    // Retail makes this call too and drops its result.
    &manager->mPlayers[0];
    cf::CfObjectMove* oldPlayers[3];
    oldPlayers[0] = manager->mPlayers[0];
    oldPlayers[1] = manager->mPlayers[1];
    oldPlayers[2] = manager->mPlayers[2];
    cf::CtrlObjectParamSlots* data = CtrlObjectParamWork::getSlots();
    int* requestedIds = data->getIds();
    for (s32 destination = 0; destination < 3; ++destination) {
        if (requestedIds[destination] != 0) {
            for (s32 source = 0; source < 3; ++source) {
                cf::CfObjectMove* player = oldPlayers[source];
                if (player != nullptr && requestedIds[destination] ==
                                             player->getDataIndex()) {
                    manager->mPlayers[destination] = oldPlayers[source];
                    break;
                }
            }
        } else {
            manager->mPlayers[destination] = nullptr;
        }
    }
}

// Makes `player` the field leader (party slot 0): selects its PC object,
// locks its model list, moves its character to the head of the slot table and
// lets the new and previous leaders refresh their actions.
void cf::CfGameManager::setFieldLeader(cf::CfObjectMove* player) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    cf::CfObjectMove* previous = manager->mPlayers[0];
    manager->mPlayers[0] = player;

    cf::CfObjectPc* pc = getCfObjectPc(player);
    CfObjectSelectorData::getInstance()->setup(pc, CfRes_getGameScene());
    if (pc != nullptr) {
        gmLeaderId = player->getDataIndex();
        pc->useBattleMotion(1);
        CfObjectSelectorData::getInstance()->setRange(80.0f);
        cf::CtrlObjectParamSlots* slots = CtrlObjectParamWork::getSlots();
        slots->moveToHead(pc->getDataIndex());
        pc->onBecomeLeader();
        if (previous != nullptr) {
            static_cast<cf::CfObjectPc*>(previous)->onLeaveLeader();
        }
    }
}

namespace cf {

CfObjectMove* CfGameManager::getPlayer(int playerIndex) {
    return getInstance()->mPlayers[playerIndex];
}
} // namespace cf


cf::CfObjectMove* cf::CfGameManager::getLeader() {
    cf::CfGameManager* gameManager = cf::CfGameManager::getInstance();
    reslist<cf::CfObject*>* list = getPcObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); it++) {
        cf::CfObject* object = *it;
        if (gmLeaderId == object->getDataIndex()) {
            return static_cast<cf::CfObjectMove*>(object);
        }
    }
    return gameManager->mPlayers[0];
}

// Whether player playerIndex's skill chart holds skill id (idBits).
u32 cf::CfGameManager::playerHasSkillId(int playerIndex, u32 id) {
    cf::CfObjectMove* player = getPlayer(playerIndex);
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(player);
    if (actor != nullptr) {
        cf::CActorParamSkillTable* table = actor->getSkillTable();
        if (table != nullptr) {
            return table->testIdBit(id);
        }
    }
    return 0;
}


// Sum of player playerIndex's chart values for skill id.
s32 cf::CfGameManager::sumPlayerSkillValues(int playerIndex, int id) {
    cf::CfObjectMove* player = getPlayer(playerIndex);
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(player);
    if (actor != nullptr) {
        cf::CActorParamSkillTable* table = actor->getSkillTable();
        if (table != nullptr) {
            return table->SumValues(id);
        }
    }
    return 0;
}

bool cf::CfGameManager::isPlayerReadyForEvent(int playerIndex, bool requireFlag) {
    bool result = false;
    cf::CfObjectMove* player = getPlayer(playerIndex);
    if (player != nullptr && player->isReady()) {
        if (requireFlag &&
            !player->testFlags(cf::CfObject::OBJ_VISIBLE)) {
            return false;
        }
        if (player->getAnimTarget()) {
            result = true;
        }
    }
    return result;
}


bool cf::CfGameManager::isLeaderFree(int) {
    bool result = false;
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(
        cf::CfGameManager::getLeader());
    if (cf::CfGameManager::testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return false;
    }
    if (actor != nullptr &&
        static_cast<cf::CfObjectMove&>(*actor).cf::CfObjectMove::isReady() &&
        static_cast<cf::CfObjectMove&>(*actor).testFlags(cf::CfObject::OBJ_VISIBLE)) {
        cf::CActParamAnimGame* state =
            static_cast<cf::CfObjectMove&>(*actor).getAnimTarget();
        if (state != nullptr) {
            if (state->isLandingDamage()) {
                result = false;
            } else if (actor->getHp() <= 0.0f) {
                result = false;
            } else if (state->isOnGround() || state->isInWater()) {
                if (!state->isFatal()) {
                    result = true;
                }
            }
        }
    }
    return result;
}


bool cf::CfGameManager::isPlayerFree(int playerIndex) {
    bool result = false;
    cf::CfObjectActor* actor =
        static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(playerIndex));
    if (actor != nullptr &&
        static_cast<cf::CfObjectMove&>(*actor).cf::CfObjectMove::isReady() &&
        static_cast<cf::CfObjectMove&>(*actor).testFlags(cf::CfObject::OBJ_VISIBLE)) {
        cf::CActParamAnimGame* state =
            static_cast<cf::CfObjectMove&>(*actor).getAnimTarget();
        if (state != nullptr) {
            if (state->isLandingDamage() || state->isFallingDeep()) {
                float duration = actor->getMaxHp() *
                                 state->getFallDamage() / 100.0f;
                if (actor->getHp() - duration <= 0.0f) {
                    return false;
                }
            } else if (actor->getHp() <= 0.0f) {
                result = false;
            } else {
                result = !state->isFatal();
            }
        }
    }
    return result;
}


cf::CfObjectMap* cf::CfGameManager::getMap() {
    return getInstance()->mMap;
}

void cf::CfGameManager::getMapAndArea(u16* mapId, u16* areaId) {
    cf::CfGameManager::getInstance();
    *mapId = gmMapId;
    *areaId = gmAreaId;
}


void cf::CfGameManager::tick() {
    getInstance()->runFrame();
}


void cf::CfGameManager::requestMap(u32 mapId, u32 areaId) {
    if (KyoshinHeap::getPreloadShared() != nullptr) {
        CfRes::tryFreePreloads();
        CfRes::tryFreeHeapPreloads();
        KyoshinHeap::resetPreload();
        ResInfoEntry* data = CfRes::tryGetPreloadMapEntry();
        data->cancelPendingRead();
        data->clear();
    }
    u32 packed = packMapToken(mapId, areaId);
    KyoshinHeap::resetStage();
    requestEventFile(mapId, areaId, 1, false);
    CfRes_clearPauseFlags(PAUSE_FLAG_MAP_BDAT_LOADED);
    cf::CfGameManager::pushSceneCommand(SCENE_CMD_LOAD_MAP_BDAT, 0, packed, nullptr, 0);
    cf::CfGameManager::pushSceneCommand(SCENE_CMD_CREATE_MAP, 0, packed, nullptr, 0);
    cf::CfGameManager::pushSceneCommand(SCENE_CMD_WAIT_MAP_BDAT, mapId, areaId, nullptr, 0);
    cf::CfGameManager::pushSceneCommand(SCENE_CMD_LOAD_MAP_TABLES, mapId, areaId, nullptr, 0);
    mMapName.format("ma%02d%02d", mapId, areaId);
    s32 previousRow = cf::CfGameManager::getPrevMapRow();
    s32 currentRow = cf::CfGameManager::getMapRow();
    setMapRow(mapId, areaId);
    s32 row = cf::CfGameManager::getMapRow();
    cf::CfGameManager::setKeepMapItems(
        row == previousRow || row == currentRow);
    cf::CfGameManager::pushSceneCommand(SCENE_CMD_LOAD_EVENT_RESOURCES, 0, packed, nullptr, 0);
}

void cf::CfGameManager::preloadMap(u32 mapId, u32 areaId, bool force) {
    if (getInstance()->isEventStarted() || CfRes_isInRealtimeEvent() ||
        isEventPreloaded()) {
        return;
    }
    if (force && gmMapId == 24 && gmAreaId == 1) {
        return;
    }
    bool active = isMapPreloaded();
    if (!active || force) {
        CfRes::tryFreePreloads();
        requestEventFile(mapId, areaId, 1, false);
        cf::CfGameManager::togglePauseFlag(PAUSE_FLAG_FORCED_PRELOAD, force);
    }
    setMapPreloaded();
}


void cf::CfGameManager::preloadEvent(u32 mapId, u32 areaId, u32 eventId) {
    cf::CfGameManager::getInstance();
    if (!isEventPreloaded()) {
        requestEventFile(mapId, areaId, eventId, true);
    }
    u32 packed = packThreeFields(mapId, areaId, eventId);
    if (gmPreloadedEvent != 0 && gmPreloadedEvent != packed) {
        CfRes::tryFreePreloads();
        CfRes::tryFreeHeapPreloads();
    }
    gmPreloadedEvent = packed;
    setEventPreloaded();
}


void cf::CfGameManager::preloadPartyModels() {
    cf::CfGameManager::getInstance();
    if (!isPauseFlagSet(PAUSE_FLAG_PARTY_PRELOADED)) {
        int* values = CtrlObjectParamWork::getSlots()->getIds();
        CfRes::getTable();
        for (int i = 0; i < 13; i++) {
            u32 row = i;
            int value = values[row];
            if (0 < value && value <= 8) {
                CfSpawnRecord resource;
                fillPcSpawnRecord(value, &resource, true, true);
                u32 handle = packFourFields(RES_KIND_MOTION_NPC, value, 0, 0);
                if (CfRes::getResState(handle) == -1) {
                    CfRes::tryPreload(handle, 6);
                }
                u32 field = CfRes_getWeaponId(&resource);
                if (field != 0) {
                    u32 first = getTagId1(field);
                    getTagId2(field);
                    u32 packed = packTwoFieldIds(first, 1);
                    if (CfRes::getResState(packed) == -1) {
                        CfRes::tryPreload(packed, 6);
                    }
                }
            }
        }
    }
    CfRes_setPauseFlags(PAUSE_FLAG_PARTY_PRELOADED);
}


void cf::CfGameManager::startAreaScript(const char* dayName, const char* nightName, u32 scriptId) {
    if (CfRes_isInRealtimeEvent() || cf::CfGameManager::isEventStarted()) {
        return;
    }
    {
        if (dayName == nullptr) {
            return;
        }
        if (nightName == nullptr) {
            return;
        }

        cf::CfGameManager* manager = cf::CfGameManager::getInstance();
        if (isDaytime() &&
            manager->mAreaScriptPeriod != AREA_SCRIPT_DAY) {
            cf::CfGameManager::stopAreaScript();
            manager->mAreaScriptPeriod = AREA_SCRIPT_DAY;
        } else if (!isDaytime() &&
                   manager->mAreaScriptPeriod != AREA_SCRIPT_NIGHT) {
            cf::CfGameManager::stopAreaScript();
            manager->mAreaScriptPeriod = AREA_SCRIPT_NIGHT;
            dayName = nightName;
        } else if (scriptId != gmAreaScriptId) {
            cf::CfGameManager::stopAreaScript();
            dayName = isDaytime() ? dayName : nightName;
            manager->mAreaScriptPeriod = isDaytime() ? AREA_SCRIPT_DAY : AREA_SCRIPT_NIGHT;
        } else {
            dayName = isDaytime() ? dayName : nightName;
        }

        if (!cf::CfGameManager::isInTown()) {
            gmAreaScriptId = scriptId;
            cf::CfScriptManager::loadAreaScript(dayName);
            cf::CfScriptManager::startAreaScript();
            cf::CfGameManager::enableGameFlag(GAME_FLAG_RESTART_BGM);
        }
        setInTown();
    }
}


void cf::CfGameManager::loadCfEvent(const char* name) {
    gmEventName = name;
    if (!isEventSkipOn() && name != nullptr && cf::CfScriptManager::loadEventScript(name)) {
        cf::CfScriptManager::startEventScript();
        cf::CfGameManager::enableGameFlag(GAME_FLAG_EVENT_SCRIPT);
    }
}


// Leaves for another map: fades out and queues the scene commands that load it. mode is the way
// out (0 at once, 1 from the field, 2 after the jump effects of the party).
void cf::CfGameManager::startMapJump(u32 mode, u32 mapId, u32 areaId,
                                      const ml::CVec3* pos, const char* name, float yaw) {
    cf::CfGameManager* mgr = cf::CfGameManager::getInstance();
    if (mgr->testGameFlags(GAME_FLAG_MAP_JUMP)) {
        return;
    }
    requestEventFile(mapId, areaId, 1, false);
    if (cf::CBattleManager::getInstance()->getActiveVision() != nullptr) {
        cf::CBattleManager::getInstance()->getVision()->end(1);
        CfRes_getGameScene()->setTimeScale(1.0f);
    }
    cf::CfGameManager::enablePadFlags(PAD_MASK_BUTTONS, false);

    if (mode == 0) {
        ml::CCol4 color(*CfRes_getGameScene()->getFadeColor());
        if (color == ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f)) {
            cf::CfGameManager::startFade(30, ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1);
        } else {
            cf::CfGameManager::startFade(0, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f), 1);
        }
        CfSoundMan::stopAllSounds(0);
    } else if (mode == 1) {
        ml::CCol4 color(*CfRes_getGameScene()->getFadeColor());
        if (color == ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f)) {
            cf::CfGameManager::startFade(30, ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1);
        } else {
            cf::CfGameManager::startFade(30, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f), 1);
        }
        CfSoundMan::stopAllSounds(28);
        cf::CfGameManager::pushSceneCommand(SCENE_CMD_WAIT_FADE, 0, 0, nullptr, 0);
    } else if (mode == 2) {
        cf::CfGameManager::pushSceneCommand(SCENE_CMD_WAIT_FRAMES, 35, 0, nullptr, 0);
        cf::CfGameManager::pushSceneCommand(SCENE_CMD_STOP_SOUNDS, 28, 0, nullptr, 0);
        cf::CfGameManager::startFade(30, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f), 0);
        cf::CfGameManager::pushSceneCommand(SCENE_CMD_WAIT_FADE, 0, 0, nullptr, 0);
    }

    cf::CfGameManager::clearEventPreloaded();
    gmPreloadedEvent = 0;
    CfRes::tryFreePreloads();
    CfRes::tryFreeHeapPreloads();
    cf::CfGameManager::enableGameFlag(GAME_FLAG_MAP_JUMP);
    cf::CfGameManager::disableGameFlag(GAME_FLAG_FIELD_READY);
    cf::CfGameManager::pushSceneCommand(SCENE_CMD_CHANGE_MAP, mapId, areaId, nullptr, 0);
    mgr->mWarpPos = *pos;

    // 360 degrees asks for the facing of the current leader.
    gmJumpEffects[0] = 0;
    gmJumpSounds[0] = 0;
    bool useFacing = 360.0f == yaw && mgr->mPlayers[0] != nullptr;
    mgr->mWarpYaw = useFacing ? mgr->mPlayers[0]->getRotYDeg() : yaw;

    cf::CfScriptManager::makeName(&mgr->mScriptName, mapId, areaId, name);
    gmBgmEntries[0] = gmBgmEntries[1];
    CfCam::syncFollowDistance();
}


void cf::CfGameManager::jumpMap(u32 mapId, u32 areaId, const ml::CVec3* pos, const char* name, float yaw) {
    cf::CfGameManager::startMapJump(0, mapId, areaId, pos, name, yaw);
}

void cf::CfGameManager::jumpMapFromField(u32 mapId, u32 areaId, const ml::CVec3* pos, const char* name, float yaw) {
    CUICfManager::closeAll(0);
    cf::CfGameManager::startMapJump(1, mapId, areaId, pos, name, yaw);
}

void cf::CfGameManager::jumpMapWithEffect(u32 mapId, u32 areaId, const ml::CVec3* pos, const char* name, u32 effectOut, u32 soundOut, u32 effectIn, u32 soundIn, float yaw) {
    CUICfManager::closeAll(0);
    cf::CfGameManager::getInstance();
    gmJumpEffects[1] = effectIn;
    gmJumpEffects[0] = effectOut;
    gmJumpSounds[0] = soundOut;
    gmJumpSounds[1] = soundIn;
    cf::CfGameManager::startMapJump(2, mapId, areaId, pos, name, yaw);
    cf::CfGameManager::enableGameFlag(GAME_FLAG_GIMMICK_JUMP);
    cf::CfGameManager::playJumpOutEffects(effectOut, soundOut, 10.0f);
}


void cf::CfGameManager::clearGimmickJump() {
    for (s32 i = 0; i < 3; ++i) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
        if (player != nullptr) {
            player->clearFlags(cf::CfObject::OBJ_FADE_IN_LOCKED);
            player->setTransparency(1.0f);
            player->fadeIn(20.0f);
        }
    }
    cf::CfGameManager::cancelSceneCommand(SCENE_CMD_FINISH_GIMMICK_JUMP);
}


void cf::CfGameManager::playJumpOutEffects(u32 effectId,
                                                        u32 soundId,
                                                        float speed) {
    for (s32 i = 0; i < 3; ++i) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
        if (player != nullptr) {
            if (effectId != 0) {
                cf::CfObjectEff* effect =
                    static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(effectId, 0));
                if (effect != nullptr) {
                    effect->setCaster(player, nullptr);
                }
            }
            if (soundId && i == 0) {
                const ml::CVec3* pos = player->getPosVector();
                CfSoundMan::playSoundAt(CfSoundMan::RECORD_MAP, soundId, pos,
                              1.0f, 30.0f);
            }
            player->setTransparency(0.0f);
            player->fadeOut(speed);
        }
    }
}

void cf::CfGameManager::playJumpInEffects(u32 effectId, u32 soundId, float speed) {
    for (s32 i = 0; i < 3; ++i) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
        if (player != nullptr) {
            if (effectId != 0) {
                cf::CfObjectEff* effect =
                    static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(effectId, 0));
                if (effect != nullptr) {
                    effect->setStepIntervals(9.0f, 1.0f);
                    effect->setCaster(player, nullptr);
                }
            }
            if (soundId && i == 0) {
                const ml::CVec3* pos = player->getPosVector();
                CfSoundMan::playSoundAt(CfSoundMan::RECORD_MAP, soundId, pos,
                              1.0f, 30.0f);
            }
            player->stopFade();
            player->setTransparency(1.0f);
            player->fadeIn(speed);
        }
    }
}

#pragma dont_inline reset  // noinline-ok: closes the block above

// Landmark row -> map id. Not in the retail image, only its "mapID" is left.
u8 gmLandmarkMapId(u16 landmark) {
    return getBdatStringColumnValue(::cf::CfBdat::spLandmarkListFileData, "mapID", landmark).b;
}

// NPC list row -> the landmark it belongs to. Not in the retail image, only its "rlt_lnd" is left.
u16 gmNpcLandmark(u16 npc) {
    return getBdatStringColumnValue(::cf::CfBdat::spFldNpcListFileData, "rlt_lnd", npc).h;
}

// Reads a landmarklist row: its position/angle (s16 columns) and the map and
// area ids its resource token packs.
static inline void readLandmarkPose(u16 landmarkId, ml::CVec3* pos, f32* yaw, u16* mapId,
                                    u16* areaId) {
    BdatHeader* table = ::cf::CfBdat::spLandmarkListFileData;
    s16 x = getBdatStringColumnValue(table, "jump_posX", landmarkId).s;
    s16 y = getBdatStringColumnValue(table, "jump_posY", landmarkId).s;
    s16 z = getBdatStringColumnValue(table, "jump_posZ", landmarkId).s;
    s16 angle = getBdatStringColumnValue(table, "jump_rotY", landmarkId).s;
    OSs16tof32(&x, &pos->x);
    OSs16tof32(&y, &pos->y);
    OSs16tof32(&z, &pos->z);
    OSs16tof32(&angle, yaw);
    cf::CfBdat::getMapAndAreaOfRow(mapId, areaId,
                  getBdatStringColumnValue(::cf::CfBdat::spLandmarkListFileData,
                                                           "mapID", landmarkId).b);
}

// Warps the party to a landmark. restart is the continue after a game over: flags and timers
// are reset instead of counting the warp. Inside the current map the leader is moved in
// place, any other target queues a scene change.
void cf::CfGameManager::warpToLandmark(u16 landmarkId, u32 restart) {
    ml::CVec3 pos;
    f32 yaw;
    u16 mapId;
    u16 areaId;
    readLandmarkPose(landmarkId, &pos, &yaw, &mapId, &areaId);

    if (restart) {
        resetBgmState(0);
        cf::CHelpManager::sInstance->mAfterGameOver = 1;
        countPartyDefeat();
    } else {
        // Awards for the first jump to a landmark and for the fiftieth.
        u32 warps = cf::CfGameManager::getAwardCount(AWARD_LANDMARK_JUMPS_1) + 1;
        if (warps > 4096) {
            warps = 4096;
        } else if (warps == 1) {
            cf::CfGameManager::queueAward(AWARD_LANDMARK_JUMPS_1);
        } else if (warps == 50) {
            cf::CfGameManager::queueAward(AWARD_LANDMARK_JUMPS_50);
        }
        cf::CfGameManager::setAwardCount(AWARD_LANDMARK_JUMPS_1, warps);
        gmLastLandmarkId = landmarkId;
        setGameFlag(FLAG_LAST_LANDMARK, landmarkId);
    }
    CfCam::syncFollowDistance();
    gMenuSndFlags.clear(MenuSndFlags::EVENT_BGM);

    if (gmMapId == mapId && gmAreaId == areaId && !restart) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        player->warpToGround(&pos, 10000.0f);
        player->snapRotYDeg(yaw);
        cf::CfGameManager::getCamera()->resetView(0);
        ml::CCol4 black(0.0f, 0.0f, 0.0f, 1.0f);
        cf::CfGameManager::startFade(0, black, 1);
        CfCamEventManager::stopShake(0);
        CMapSounds::setDisabled(1);
        CfSoundMan::stopAllSounds(15);
        CfObjectManager* objects = ::getInstance();
        if (objects != nullptr) {
            objects->removeByKind(cf::CfObject::KIND_ENE);
            objects->removePopEnemies();
            objects->loadPopTable();
        }
        if (getGimmickGlobal() != nullptr) {
            getGimmickGlobal()->spawnAll();
        }
        cf::CfGameManager::pushSceneCommand(SCENE_CMD_WAIT_FRAMES, 3, 0, nullptr, 0);
        cf::CfGameManager::pushSceneCommand(SCENE_CMD_WAIT_NEAR_POP, 0, 0, nullptr, 0);
        cf::CfGameManager::pushSceneCommand(SCENE_CMD_FADE_IN_AND_ENABLE_CTRL, 0, 0, nullptr, 0);
        gmManagerFlags.set(MANAGER_FLAG_SPAWN_AT_ONCE);
        gmPauseFlags |= PAUSE_FLAG_WAIT_NEAR_POP;
        for (int i = 1; i < 3; i++) {
            cf::CfObjectMove* member = cf::CfGameManager::getPlayer(i);
            if (member != nullptr) {
                cf::CtrlPc* ctrl = static_cast<cf::CtrlPc*>(member->getController());
                if (ctrl != nullptr) {
                    ctrl->mMovePc.requestWarp(1);
                }
            }
        }
        cf::CfObjectPc* leader = static_cast<cf::CfObjectPc*>(player);
        if (leader->mTarget[0] != nullptr) {
            leader->mTarget[0]->setAnimVelocity(&ml::CVec3::zero);
            leader->mTarget[0]->mDrift = ml::CVec3::zero;
        }
    } else {
        for (int i = 0; i < 30; i++) {
            setGameFlag(0x31F4 + i, 0);
        }
        cf::CfScriptManager::clearMapScript();
        cf::CfScriptManager::clearAreaScript();
        cf::CfScriptManager::clearEventScript();
        gmResetManagers();
        cf::CfGameManager::jumpMap(mapId, areaId, &pos, nullptr, yaw);
    }

    if (restart && cf::CBattleManager::getInstance() != nullptr) {
        cf::CBattleManager::getInstance()->setObserving(0);
    }
}

// The party has been wiped out: sets the game over flags, masks the input, lets the leader
// faint, fades to black and goes on at the last landmark.
void cf::CfGameManager::beginGameOver(u32 faint) {
    if (!gmTestGameFlags(GAME_FLAG_GAME_OVER) && !gmTestGameFlags(GAME_FLAG_EVENT)) {
        if (cf::CfGameManager::getStoryProgress() == 356) {
            reslist<cf::CfObject*>* list = getEneObjList();
            for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                if (getObjectEne(*it)->getDataIndex() == 2501) {
                    setGameFlag(0x30E3, 0);
                    CQuestData::loadById(0x375)->forget();
                }
            }
        }

        u16 landmarkId = getGameFlag(FLAG_LAST_LANDMARK);
        if (landmarkId == 0) {
            landmarkId = gmLastLandmarkId;
            if (landmarkId == 0) {
                landmarkId = 1;
            }
        }

        gmGameFlags |= GAME_FLAG_GAME_OVER;
        gmPauseFlags |= PAUSE_FLAG_GAME_OVER;
        enablePadFlags(PAD_MASK_BUTTONS, false);
        CItemFour::clearStolenItems();

        if (faint == 1) {
            cf::CfObjectMove* leader = cf::CfGameManager::getLeader();
            if (leader != nullptr) {
                leader->startAct(cf::ACTION_IDLE, 0, 4, 1);
                u32 voice = CCharVoiceMan::enqueueFaintVoice(getObjectActor(leader));
                cf::CfGameManager::pushSceneCommand(SCENE_CMD_WAIT_VOICE, 0, voice, nullptr, 0);
            }
            cf::CfGameManager::pushSceneCommand(SCENE_CMD_WAIT_FRAMES, 60, 0, nullptr, 0);
        }

        if (cf::CBattleManager::getInstance()->getActiveVision() != nullptr) {
            cf::CBattleManager::getInstance()->mVision.end(1);
            gmScene->setTimeScale(1.0f);
        }
        ml::CCol4 black(0.0f, 0.0f, 0.0f, 1.0f);
        cf::CfGameManager::startFade(30, black, 0);
        cf::CfGameManager::pushSceneCommand(SCENE_CMD_WAIT_FRAMES, 31, 0, nullptr, 0);
        cf::CfGameManager::pushSceneCommand(SCENE_CMD_CONTINUE_AT_LANDMARK, landmarkId, 0, nullptr, 0);
    }
}


void cf::CfGameManager::cancelGameOver() {
    bool active = cf::CfGameManager::cancelSceneCommand(SCENE_CMD_CONTINUE_AT_LANDMARK);
    if (active) {
        ml::CCol4 value;
        value.r = 0.0f;
        value.g = 0.0f;
        value.b = 0.0f;
        value.a = 0.0f;
        cf::CfGameManager::startFade(15, value, 0);
    }
    gmGameFlags &= ~GAME_FLAG_GAME_OVER;
    gmPauseFlags &= ~PAUSE_FLAG_GAME_OVER;
    gmEnabledPadFlags |= 0xFFFFFFFF;
}

// Gives full HP back to all actors of the kinds in `mask` (CfObject::KIND_...).
void cf::CfGameManager::refillHp(u32 mask) {
    reslist<cf::CfObject*>& list = getGameMgr()->mObjList;
    for (reslist<cf::CfObject*>::iterator it = list.begin(); it != list.end(); ++it) {
        cf::CfObject* obj = *it;
        u32 flags = obj->mKindFlags;
        if ((flags & (cf::CfObject::KIND_PC | cf::CfObject::KIND_ENE | cf::CfObject::KIND_NPC |
                      cf::CfObject::KIND_OBJ | cf::CfObject::KIND_TBOX)) != 0 && (mask & flags) != 0) {
            cf::CfObjectActor* actor = getObjectActor(obj);
            if (actor != nullptr) {
                actor->fillHpAndValue08(1);
            }
        }
    }
}


bool cf::CfGameManager::isEventResReady() {
    if ((gmGameFlags & GAME_FLAG_EVENT_SCRIPT) != 0 && !cf::CfScriptManager::testEventFlags(CfScript::FLAG_UPDATED)) {
        return false;
    }
    return areObjectsReady();
}


// name-guess: whether an event scene is up and its script has begun to work.
bool cf::CfGameManager::isEventScriptRunning() {
    if ((gmGameFlags & GAME_MASK_EVENT_SCENE) != 0) {
        if (cf::CfScriptManager::testEventFlags(CfScript::FLAG_UPDATED)) {
            return true;
        }
    }
    return false;
}


bool cf::CfGameManager::isEventActive() {
    return (gmGameFlags & GAME_MASK_EVENT_SCENE) != 0;
}

void cf::CfGameManager::stopAreaScript() {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    u32 checkFlags = gmGameFlags;
    if (checkFlags & GAME_FLAG_IN_TOWN) {
        cf::CfScriptManager::clearAreaScript();
        ::getInstance()->removeByKind(cf::CfObject::KIND_AREA_NPC);
        u32 flags = gmGameFlags;
        manager->mAreaScriptPeriod = 0;
        gmGameFlags = flags & ~GAME_FLAG_IN_TOWN;
    }
}

// Requests an event file on one of the two event streams. A file already loaded under that
// key is only announced again.
void cf::CfGameManager::requestEventFile(u32 mapId, u32 areaId, u32 eventId, bool isEvent) {
    CfGameManager* mgr = getInstance();
    u32 key;
    if (isEvent) {
        key = packEventToken(mapId, areaId, eventId);
    } else {
        key = static_cast<u16>(areaId) << 10 | mapId << 20;
    }
    CfTFile* file = isEvent ? mgr->mFiles[1] : mgr->mFiles[0];

    bool loaded = false;
    if (file->isFileIdle() && file->mToken == key) {
        loaded = true;
    }
    if (loaded && isEvent) {
        pushSceneCommand(SCENE_CMD_LOAD_EVENT_RESOURCES, isEvent, key, nullptr, 0);
    } else {
        bool loading = false;
        if (file->mFile != nullptr && file->mToken == key) {
            loading = true;
        }
        if (!loading) {
            pushSceneCommand(SCENE_CMD_LOAD_EVENT_FILE, isEvent, key, nullptr, 0);
            pushSceneCommand(SCENE_CMD_WAIT_EVENT_FILE, isEvent, key, nullptr, 0);
            if (eventId == 0) {
                pushSceneCommand(SCENE_CMD_LOAD_EVENT_RESOURCES, isEvent, key, nullptr, 0);
            }
        }
    }
}

// Continues the saved game: waits while the save is still being read, else puts the party on its map.
void cf::CfGameManager::continueSavedGame() {
    cf::CfGameManager::getInstance();
    if ((gmGameFlags & GAME_FLAG_INITIALIZED) == 0) {
        return;
    }
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    if (cf::CBattleManager::getInstance() != nullptr) {
        cf::CBattleManager::getInstance()->mPartyGauge.setClamped(0);
        cf::CBattleManager* battle = cf::CBattleManager::getInstance();
        memset(&battle->mDefeats, 0, 0x100);
        battle->setFlag(cf::CBattleManager::BATTLE_FLAG_COUNTS_DEFEATS, 0);
    }
    initMenuState();
    manager->leaveScene();
    gmGameFlags &= ~GAME_FLAG_EVENT;
    gmPauseFlags &= ~PAUSE_FLAG_EVENT_SKIP;
    gmAwardQueue.clear();
    gmShortRangeTimer = 0.0f;
    sPopWaitTime = 0.0f;
    CfMapMineManager::resetAll();
    CTaskREvent::endSequence();
    cf::CHelpManager::sInstance->reset();
    CCharVoiceMan::clearStoryLine();
    if (CfNandManager::isQueueBusy()) {
        cf::CfGameManager::pushSceneCommand(SCENE_CMD_WAIT_NAND, 0, 0, nullptr, 0);
    } else {
        for (s32 i = 1; i <= 13; ++i) {
            CtrlObjectParamWork::getCharEntry(i)->activateCharRow();
        }
        CfNandManager::applyPendingImage();
        CItemBlock::renumberAllAges();
        if (gCfNandRestoredEventFlag != 0) {
            if (isGameFlagSet(FLAG_GAME_CLEAR) && cf::CfGameManager::getStoryProgress() == 0) {
                s16 firstParty[9];
                memset(firstParty, 0, sizeof(firstParty));
                firstParty[0] = 4;
                firstParty[1] = 9;
                firstParty[2] = 10;
                cf::CfGameManager::setParty(firstParty, 1);
            }
        }
        CfNandPartySnapshot* snap = getNandPartySnapshot();
        gmLeaderId = CtrlObjectParamWork::getSlots()->ids.battle[0];
        CtrlObjectParamWork::getSlots()->moveToHead(gmLeaderId);
        cf::CtrlObjectParamWork* work = CtrlObjectParamWork::getInstance();
        cf::CfGameManager::jumpMap(
            work->mMap.mId.mMapId, work->mMap.mId.mAreaId, &snap->mEntry[0].mPos,
            work->mMap.mScriptName, snap->mEntry[0].mAngle);
        u16 eventDone = gCfNandRestoredEventFlag;
        gmPauseFlags =
            (eventDone != 0) ? (gmPauseFlags | PAUSE_FLAG_SAVE_EVENT)
                             : (gmPauseFlags & ~PAUSE_FLAG_SAVE_EVENT);
        gCfNandRestoredEventFlag = 0;
    }
    gmGameFlags |= GAME_FLAG_RESTORE_SAVE;
    gmPauseFlags |= PAUSE_FLAG_WAIT_NEAR_POP;
}


void cf::CfGameManager::queuePartyRebuild() {
    cf::CfGameManager::pushSceneCommand(SCENE_CMD_SPAWN_PARTY, 0, 0, nullptr, 0);
    cf::CfGameManager::pushSceneCommand(SCENE_CMD_PLACE_PARTY, 0, 0, nullptr, 0);
}


void cf::CfGameManager::waitFrames(u32 frames) {
    pushSceneCommand(SCENE_CMD_WAIT_FRAMES, static_cast<u16>(frames), 0, nullptr, 0);
}

// Restores the party after a battle.
static void refreshPartyBattleStatus() {
    reslist<cf::CfObject*>* list = getPcObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectPc* pc = getCfObjectPc(*it);
        if (pc != nullptr) {
            pc->fillHpAndValue08(1);
            pc->clearTimedStatuses();
        }
    }
}

// Leaves the scene: inside an event it silences the sound, closes the windows and fades to
// black, otherwise it ends the realtime event that runs.
void cf::CfGameManager::quitScene() {
    if (gmTestGameFlags(GAME_FLAG_EVENT_STARTED)) {
        cf::CfGameManager* gm = cf::CfGameManager::getInstance();
        MenuSndManager::stopSe(nullptr, 0.0f);
        MenuSndManager::stopBgm(1, 0.0f);
        MenuSndManager::stopSubBgm(0.0f);
        CfSoundMan::stopMaskedSlots(CfSoundSlot::SLOT_FROM_SCRIPT, 15);
        CUIWindowManager::closeTalks(0);
        cf::CfScriptManager::sleepEventScript();
        if (gm->mEventId != -1) {
            ml::CCol4 value;
            value.r = 0.0f;
            value.g = 0.0f;
            value.b = 0.0f;
            value.a = 1.0f;
            cf::CfGameManager::startFade(15, value, 1);
            gmGameFlags |= GAME_FLAG_EVENT_QUIT;
        }
        cf::CfGameManager::pushSceneCommand(SCENE_CMD_WAIT_FRAMES, 2, 0, nullptr, 0);
        cf::CfGameManager::pushSceneCommand(SCENE_CMD_END_EVENT, 0, 0, nullptr, 0);
        gmScene->setPalFixed(0);
    } else if (gmTestGameFlags(GAME_MASK_REALTIME_EVENT)) {
        CTaskREvent::skipSequence();
    }

    clearBgmEntries();
    gmPauseFlags |= PAUSE_FLAG_EVENT_SKIP;
    gMenuSndFlags.clear(MenuSndFlags::EVENT_BGM);
    MenuSndManager::setBgmVolume(1, 1.0f, 0.0f);
    refreshPartyBattleStatus();
    gmPauseFlags &= ~PAUSE_FLAG_VISION_BGM;
}


// Fades the screen to a colour over a number of frames. cover starts at once; otherwise a
// fade that takes time waits its turn among the scene commands.
void cf::CfGameManager::startFade(u32 frames, const ml::CCol4& color, u32 cover) {
    if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) {
        return;
    }
    if (cover != 0 && gmScene->isFadeIdle() && frames != 0) {
        ml::CCol4 current = *gmScene->getFadeColor();
        if (current.a <= ml::epsilon) {
            current = color;
            current.a = 0.0f;
            gmScene->startFade(0, current);
        }
    }
    if (frames == 0 || cover != 0) {
        gmScene->startFade(frames, color);
        return;
    }
    float scale = 255.0f;
    CfFadeColor packed;
    packed.rgba[0] = scale * color.r;
    packed.rgba[1] = scale * color.g;
    packed.rgba[2] = scale * color.b;
    packed.rgba[3] = scale * color.a;
    cf::CfGameManager* mgr = cf::CfGameManager::getInstance();
    if (mgr->mResBuffer != nullptr) {
        mgr->mResBuffer->pushRec(SCENE_CMD_FADE, frames, packed.word, nullptr, 0);
    }
}


bool cf::CfGameManager::isFadeIdle() { return gmScene->isFadeIdle(); }

bool cf::CfGameManager::isFadeInDone() {
    if (gmScene == nullptr) {
        return true;
    }
    return gmScene->isFadeInDone();
}


bool cf::CfGameManager::isFadeOutDone() {
    if (gmScene == nullptr) {
        return false;
    }
    return gmScene->isFadeOutDone();
}


void cf::CfGameManager::markMapDirty() {
    if (getMap() != nullptr && &getMap()->mMpf != nullptr) {
        getMap()->mMpf.markDirty();
    }
}


void cf::CfGameManager::setPartyVisible(u32 enable) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    for (int i = 0; i < 3; i++) {
        cf::CfObjectMove* player = manager->mPlayers[i];
        if (player != nullptr && (player->mKindFlags & cf::CfObject::KIND_PC) != 0) {
            static_cast<cf::CfObjectActor*>(player)->setVisible(enable);
        }
    }
}

// Enters or leaves an event (GAME_FLAG_EVENT). Entering hides the minimap and the battle
// screen and drops the queued commands that would show them again; leaving brings the field
// back and shows the party again.
void cf::CfGameManager::setEventRunning(int running) {
    bool wasRunning = (gmGameFlags & GAME_FLAG_EVENT) != 0;
    cf::CfGameManager::getInstance();
    if (running != 0) {
        gmGameFlags |= GAME_FLAG_EVENT;
    } else {
        gmGameFlags &= ~GAME_FLAG_EVENT;
    }
    if (running != 0) {
        if (CMenuMiniMap2::isCreated()) {
            CMenuMiniMap2::resetLayoutAnims();
        }
        CUIBattleManager::removeAll(0);
        gmPauseButtonTimer = 0.0f;
        if (!wasRunning) {
            CfRes::tryFreePreloadsButMotions();
        }
        gmSetMapItemEnable(0);
        cf::CfGameManager::cancelSceneCommand(SCENE_CMD_OPEN_MINI_MAP);
        cf::CfGameManager::cancelSceneCommand(SCENE_CMD_CONTINUE_AT_LANDMARK);
        if (gmTestGameFlags(GAME_FLAG_GAME_OVER)) {
            gmGameFlags &= ~GAME_FLAG_GAME_OVER;
        }
        if (gmTestPauseFlags(PAUSE_FLAG_GAME_OVER)) {
            gmPauseFlags &= ~PAUSE_FLAG_GAME_OVER;
        }
        for (s32 i = 1; i <= 13; ++i) {
            CtrlObjectParamWork::getCharEntry(i)->activateCharRow();
        }

        reslist<cf::CfObject*>* list = getEneObjList();
        for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
            cf::CfObjectEne* obj = getObjectEne(*it);
            if (obj != nullptr) {
                obj->clearTimedStatuses();
            }
        }
        gmShortRangeTimer = gmShortRangeTime;
        CfSoundMan::stopSound(CfSoundMan::RECORD_COMMON, 0x1bb, 15);
    } else {
        if (wasRunning) {
            CfRes::tryFreePreloadsButMotions();
        }
        cf::CfPadTask::setInputDisableTime(2.0f);
        if (gmCurrentPad != nullptr) {
            gmCurrentPad->mLStickX = 0;
            gmCurrentPad->mLStickXRaw = 0.0f;
            gmCurrentPad->mLStickY = 0;
            gmCurrentPad->mLStickYRaw = 0.0f;
            gmCurrentPad->mRStickXRaw = 0.0f;
            gmCurrentPad->mRStickYRaw = 0.0f;
        }
        CUIBattleManager::requestAll();
        if (!CMenuMiniMap2::isCreated()) {
            cf::CfGameManager::pushSceneCommand(SCENE_CMD_WAIT_FRAMES, 4, 0, nullptr, 0);
            cf::CfGameManager::pushSceneCommand(SCENE_CMD_OPEN_MINI_MAP, 0, 0, nullptr, 0);
        }
        gmSetMapItemEnable(1);
        if ((gmPauseFlags & PAUSE_FLAG_WEAPON_CHANGED) != 0) {
            cf::CfGameManager::pushSceneCommand(SCENE_CMD_RELEASE_BATTLE_UI, 0, 0, nullptr, 0);
            gmPauseFlags &= ~PAUSE_FLAG_WEAPON_CHANGED;
        }
        for (int i = 0; i < 3; i++) {
            cf::CfObjectMove* member = getPlayer(i);
            if (member != nullptr && isLiveObject(member)) {
                member->setShadowVisible((member->mObjectFlags & cf::CfObject::OBJ_SHADOW) != 0);
            }
        }
    }

    if ((gmGameFlags & GAME_FLAG_GIMMICK_JUMP) != 0) {
        if (running != 0) {
            cf::CfGameManager::cancelSceneCommand(SCENE_CMD_FINISH_GIMMICK_JUMP);
        } else {
            cf::CfGameManager::pushSceneCommand(SCENE_CMD_FINISH_GIMMICK_JUMP, 40, 0, nullptr, 0);
        }
    }
}

void cf::CfGameManager::startEvent(u32 eventId, u32 eventArg) {
    gmRemoveEventAreas(nullptr);
    enablePadFlags(PAD_MASK_EVENT, true);
    gmGameFlags |= GAME_FLAG_EVENT_STARTED;
    gmPauseFlags |= PAUSE_FLAG_EVENT_STARTING;
    setMapDispRange(10.0f);
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    gmUpdateObjects(player, 0);
    CfRes::tryFreeFieldFiles(false);
    cf::CfGameManager* gm = cf::CfGameManager::getInstance();
    gm->mEventId = eventId;
    gm->mEventArg = eventArg;
    setPartyVisible(0);
    cf::CfMapObjList::setHideWhenCulled(0);
}

// Hands control back to the field after a scripted scene: input, camera and events are
// reset, the camera goes back to the leader. The parameter is never read.
void cf::CfGameManager::endEvent(int mode) {
    cf::CfGameManager* mgr = cf::CfGameManager::getInstance();
    enablePadFlags(PAD_MASK_EVENT, false);
    CfRes::tryFreeHeapPreloads();
    mgr->mCamEvents->stopTracks();
    CfCamEventManager::stopShake(0);
    CMapSounds::clearListener();
    gSoundIsPositionalOff = 0;
    ::getInstance()->removeByKind(cf::CfObject::KIND_EVENT);
    gmGameFlags &= ~GAME_MASK_EVENT_SCENE;

    // The scene may have hidden the party.
    setPartyVisible(1);

    ::getInstance()->setDispOffArea(nullptr, 0, 0.0f);
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (!isLiveObject(player)) {
        player = nullptr;
    }
    if ((gmPauseFlags & PAUSE_FLAG_FIELD_VISION) == 0) {
        cf::CfGameManager::assignCameraTarget(player);
    }
    CfCam* cam = getFollowCamera();
    if (cam != nullptr && player != nullptr) {
        if (!player->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA)) {
            cam->setFlag(CfCam::CAM_NO_PAD_X | CfCam::CAM_NO_PAD_Y, 1);
        }
    }

    if (cf::CfGameManager::getMap() != nullptr) {
        if (&cf::CfGameManager::getMap()->mMpf != nullptr) {
            cf::CfGameManager::getMap()->mMpf.markDirty();
        }
    }
    loadMapDispRange();
    cf::CfMapObjList::setHideWhenCulled(1);
    if ((gmPauseFlags & PAUSE_FLAG_FIELD_VISION) == 0) {
        refreshPartyBattleStatus();
        gmPauseFlags &= ~PAUSE_FLAG_VISION_BGM;
    }
    gmPauseFlags &= ~PAUSE_FLAG_FIELD_VISION;
}

void cf::CfGameManager::startRealtimeEvent() {
    gmRemoveEventAreas(nullptr);
    enablePadFlags(PAD_MASK_EVENT, true);
    setMapDispRange(5.0f);
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    gmUpdateObjects(player, 0);
    CfRes::tryFreeFieldFiles(false);
    gmGameFlags |= GAME_FLAG_REALTIME_EVENT;
    gmPauseFlags |= PAUSE_FLAG_EVENT_STARTING;
    cf::CfGameManager::getInstance();
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    if (manager->mResBuffer != nullptr) {
        manager->mResBuffer->pushRec(SCENE_CMD_END_EVENT_STARTING, 2, 0, nullptr, 0);
    }
    if (getGimmickGlobal() != nullptr) {
        getGimmickGlobal()->deactivateLocks();
    }
}


void cf::CfGameManager::playRealtimeEvent(const char* name) {
    gmEventName = name;
    if ((gmPauseFlags & PAUSE_FLAG_EVENT_SKIP) == 0) {
        if (CMenuFade::getInstance() != nullptr) {
            CMenuFade::getInstance()->requestClose();
        }
        ml::FixStr<64> text(false);
        text.clear();
        text.format("/ev/realtime/%s.rev", name);
        CTaskREvent::startSeqFromPath(text.c_str(), 0, 0);
    }
}


void cf::CfGameManager::endRealtimeEvent() {
    gmGameFlags &= ~GAME_FLAG_REALTIME_EVENT;
    loadMapDispRange();
    enablePadFlags(PAD_MASK_EVENT, false);
    CfRes::tryFreeHeapPreloads();
    cf::CfMapEffectManager::setVisible(true);
    refreshPartyBattleStatus();
    gmPauseFlags &= ~PAUSE_FLAG_VISION_BGM;
}

bool cf::CfGameManager::isRealtimeEventActive() {
    bool result = CTaskREvent::isSequenceRunning();
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    CScn* scene = gmScene;
    if (result && manager->mCamEvents != nullptr) {
        CScnItemCamera* object = scene->findCamera(-1);
        manager->mCamEvents->copyFrom(object);
    }
    if (!gmScene->isFadeIdle()) {
        result = true;
    }
    return result;
}

void cf::CfGameManager::beginEventSequence() {
    gmGameFlags |= GAME_FLAG_EVENT_SEQUENCE;
    ResInfoEntry* data = CfRes::tryGetPreloadMapEntry();
    data->mInfo->cancelPendingRead(data);
    data->mResId = 0;
    data->mData = nullptr;
    data->mFile = nullptr;
    data->mFlags = 0;
    data->mEventId = 0;
    data->field_0x20 = 0;
    KyoshinHeap::allocPreload(0x10, true);
}


void cf::CfGameManager::endEventSequence() {
    cf::CfGameManager::getInstance();
    gmGameFlags &= ~GAME_FLAG_EVENT_SEQUENCE;
    CfRes::dropPreloadRefs();
}

// Creates, once per map, the trigger areas of its landmarks: a cylinder when the row has a
// radius, otherwise a rotated box.
void cf::CfGameManager::spawnLandmarkColliders() {
    if (gmLandmarksSpawned != 0) {
        return;
    }
    CBdat::getInstance();
    BdatHeader* bdat = ::cf::CfBdat::spLandmarkListFileData;
    int rowStart = CBdat::getRowBase(bdat);
    int rowCount = CBdat::getMaxRow(bdat);
    gmLandmarksSpawned = 1;
    gmLandmarkCount = 0;
    gmLocationCount = 0;
    int curMap = gCurFldMapRow;

    for (int i = 0; i < rowCount; ++i) {
        int row = i + rowStart;
        int mapId = getBdatStringColumnValue(bdat, "mapID", row).b;
        u8 kind = getBdatStringColumnValue(bdat, "category", row).b;
        if (kind == 0) {
            ++gmLandmarkCount;
        } else if (kind == 1) {
            ++gmLocationCount;
        }
        if (mapId != curMap) {
            continue;
        }
        ml::CVec3 pos;
        pos.x = getBdatStringColumnValue(bdat, "posX", row).s;
        pos.y = getBdatStringColumnValue(bdat, "posY", row).s;
        pos.z = getBdatStringColumnValue(bdat, "posZ", row).s;
        f32 radius = getBdatStringColumnValue(bdat, "areaR", row).h;
        f32 height = getBdatStringColumnValue(bdat, "areaY", row).h;

        cf::CfObjectColl* obj = createCollisionArea();
        if (obj == nullptr) {
            continue;
        }
        if (radius > ml::epsilon) {
            ml::CVec3 top;
            top = pos;
            top.y += height;
            obj->setupLandmark(&pos, &top, radius);
        } else {
            f32 width = getBdatStringColumnValue(bdat, "areaX", row).h;
            f32 depth = getBdatStringColumnValue(bdat, "areaZ", row).h;
            f32 angle = getBdatStringColumnValue(bdat, "rotY", row).h;
            ml::CVec3 extent(width, height, depth);
            obj->setupLandmarkBox(&pos, &extent, angle * ml::deg2rad);
        }
        obj->setLandmark(static_cast<u16>(row), mapId);
        obj->setVisible(0);
        obj->mKindFlags &= ~cf::CfObject::KIND_EVENT;
        if (kind == 0) {
            obj->mAreaFlags |= CfObjectColl::AREA_FOUND_LANDMARK;
        } else if (kind == 1) {
            obj->mAreaFlags |= CfObjectColl::AREA_FOUND_LOCATION;
        }
    }
}

// Walk the lists of enemies and NPCs.
cf::CfObject* getFirstEne() { return firstEneObject(); }

cf::CfObject* getFirstNpc() { return firstNpcObject(); }

cf::CfObject* getNextEne(cf::CfObject* obj) { return nextEneObject(obj); }

cf::CfObject* getNextNpc(cf::CfObject* obj) { return nextNpcObject(obj); }


reslist<cf::CfObject*>* cf::CfGameManager::getPcList() { return getPcObjList(); }

reslist<cf::CfObject*>* cf::CfGameManager::getEnemyList() { return getEneObjList(); }

reslist<cf::CfObject*>* cf::CfGameManager::getNpcList() { return getNpcObjList(); }

reslist<cf::CfObject*>* cf::CfGameManager::getObjList() { return getObjKindList(); }


reslist<cf::CfObject*>* cf::CfGameManager::getEffectList() { return getEffectObjList(); }


bool cf::CfGameManager::isObjectAlive(CfObjectMove* obj) { return isLiveObject(obj); }

// The row of the current map in FLD_maplist.
u32 cf::CfGameManager::getMapId() { return gCurFldMapRow; }

BdatHeader* cf::CfGameManager::getPopSheet() { return gpCurPopList; }

BdatHeader* cf::CfGameManager::getFldMapList() { return ::cf::CfBdat::spFldMapListFileData; }

BdatHeader* cf::CfGameManager::getCurRouteList() { return ::cf::CfBdat::spCurRouteListFileData; }

BdatHeader* cf::CfGameManager::getWeaponList() { return ::cf::CfBdat::spItmWpnListFileData; }


int cf::CfGameManager::getCurRouteEndRow() { return CfBdat::getCurRouteEndRow(); }


float cf::CfGameManager::getPlayRate() { return getPlayClockRate(); }

// Puts every npc back to its standing motion. Both loops of setClock are this function
// inlined; retail's clearObjState copy stands in front of that function, after the stripped
// original of this one. name-guess
static void resetNpcMotion() {
    reslist<cf::CfObject*>* list = getNpcObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectActor* actor = getObjectActor(*it);
        if (actor != nullptr) {
            actor->startAct(cf::ACTION_IDLE, 0, -1, 1);
            actor->clearObjFlags(cf::ACTOR_WANTS_TURN);
            actor->clearObjState(cf::ACTOR_STATE_TURNS);
        }
    }
}

// Sets the clock. settle also starts the scripts and npcs three hours earlier and lets them catch
// up, so that everybody is where the time of day wants them.
void cf::CfGameManager::setClock(int hour, int minute, int settle) {
    getClockTimeOfDay();
    u16 oldHour;
    u16 oldMinute;
    getPlayClock(&oldHour, &oldMinute);
    setPlayClock(hour, minute, 0);
    if (settle == 0) {
        return;
    }

    gmPauseFlags |= PAUSE_FLAG_CLOCK_BACK | PAUSE_FLAG_TIME_SKIP;
    // Start three hours earlier, wrapped into the 24-hour clock.
    int startHour = hour - 3;
    if (startHour < 0) {
        startHour += 24;
    }
    if (startHour >= 24) {
        startHour -= 24;
    }
    setPlayClock((u16)startHour, minute, 0);

    resetNpcMotion();
    for (int i = 0; i < 5; ++i) {
        cf::CfScriptManager::updateInstance();
        gmUpdateObjects(cf::CfGameManager::getPlayer(0), 1);
    }

    setPlayClock(hour, minute, 0);
    resetNpcMotion();

    gmPauseFlags &= ~PAUSE_FLAG_CLOCK_BACK;
    int count = hour % 3 != 0 ? 16 : 8;
    for (int i = 0; i < count; ++i) {
        cf::CfScriptManager::updateInstance();
        gmUpdateObjects(cf::CfGameManager::getPlayer(0), 1);
    }
    gmPauseFlags &= ~PAUSE_FLAG_TIME_SKIP;
    cf::CfGameManager::setTimeStop(false);
}


void cf::CfGameManager::setClockHour(u16 hour) { setPlayClockHour(hour); }


void cf::CfGameManager::setClockMinute(u16 minute) { setPlayClockMinute(minute); }


void cf::CfGameManager::getClockTime(u16* hour, u16* minute) { getPlayClock(hour, minute); }


bool cf::CfGameManager::isDaytime() { return isDayTime(); }


u32 cf::CfGameManager::getClockHour() { return getPlayClockHour(); }


u32 cf::CfGameManager::getClockMinute() { return getPlayClockMinute(); }


int cf::CfGameManager::getClockSecond() { return getPlayClockSecond(); }


void cf::CfGameManager::setTimeSpeed(int speed) { setPlayClockSpeed(speed); }


u32 cf::CfGameManager::getTimeSpeed() { return getPlayClockSpeed(); }


u32 cf::CfGameManager::getSceneFrameCount() { return gCfTSceneFrames; }


u32 cf::CfGameManager::getTimeOfDay() { return getClockTimeOfDay(); }

void cf::CfGameManager::enablePadFlags(u32 inputFlags, bool enable) {
    gmEnabledPadFlags.set(inputFlags, enable);
    u32 enabledFlags = gmEnabledPadFlags;

    if (gmCurrentPad == nullptr) {
        return;
    }
    if (enable) {
        return;
    }

    gmCurrentPad->mPressedButtonFlags &= enabledFlags;
    gmCurrentPad->mTurboPressButtonFlags &= enabledFlags;
    gmCurrentPad->mReleasedButtonFlags &= enabledFlags;
    gmCurrentPad->mHeldButtonFlags &= enabledFlags;
    gmCurrentPad->mLongHoldButtonFlags &= enabledFlags;
    gmCurrentPad->mShortPressButtonFlags &= enabledFlags;
    gmPadData.mPressedButtonFlags &= enabledFlags;
    gmPadData.mTurboPressButtonFlags &= enabledFlags;
}


void cf::CfGameManager::disableButtons(float time) {
    cf::CfPadTask::setButtonDisableTime(time);
    if (gmCurrentPad != nullptr && time > 0.0f) {
        u32 enabledFlags = gmEnabledPadFlags;
        // All but the directions, the home button and the sticks.
        enabledFlags &= ~(PAD_INPUT_FLAG_CORE_A | PAD_INPUT_FLAG_CORE_B | PAD_INPUT_FLAG_1 | PAD_INPUT_FLAG_2 |
                          PAD_INPUT_FLAG_PLUS | PAD_INPUT_FLAG_MINUS | PAD_INPUT_FLAG_CLASSIC_A |
                          PAD_INPUT_FLAG_CLASSIC_B);
        gmCurrentPad->mPressedButtonFlags &= enabledFlags;
        gmCurrentPad->mTurboPressButtonFlags &= enabledFlags;
        gmCurrentPad->mReleasedButtonFlags &= enabledFlags;
        gmCurrentPad->mHeldButtonFlags &= enabledFlags;
        gmCurrentPad->mLongHoldButtonFlags &= enabledFlags;
        gmCurrentPad->mShortPressButtonFlags &= enabledFlags;
        gmPadData.mPressedButtonFlags &= enabledFlags;
        gmPadData.mTurboPressButtonFlags &= enabledFlags;
    }
}

u32 cf::CfGameManager::getEnabledInputFlags() {
    if (isSceneStopped()) {
        if (CMainMenu::isAnyMenuOpen() || CSysWinBuff::getInstance() != nullptr ||
            CMenuPause::isInitialized()) {
            return 0xFFFFFFFF;
        }
    }
    return gmEnabledPadFlags;
}

bool cf::CfGameManager::isClassicController(s16 selector) {
    return CfPadTask::getDetectedPadType() == PAD_TYPE_CLASSIC;
}

CPad* cf::CfGameManager::getPad(int channel) {
    return &gmPadTable[channel & 7];
}

void cf::CfGameManager::setPad(u32 channel, CPad* pad, u32 hasRemote) {
    gmPadTable[channel & 7] = *pad;
    if (gmActivePadChannel == 0xFFFFFFFF && channel <= 3 && hasRemote != 0) {
        gmActivePadChannel = channel;
    }
}

namespace cf {

CPad* CfGameManager::getCurrentPad() {
    u32 channel = gmActivePadChannel;
    if (channel == 0xFFFFFFFF) {
        CPad* pad = gmCurrentPad;
        if (pad != nullptr) {
            return pad;
        }
        return gmPadTable;
    }
    CPad* pad = gmCurrentPad;
    if (pad != nullptr) {
        return pad;
    }
    return &gmPadTable[channel & 7];
}
} // namespace cf

namespace cf {

u32 CfGameManager::getCurrentPadChannel() {
    return gmActivePadChannel;
}
} // namespace cf

void cf::CfGameManager::setCurrentPadPtr(CPad* pad, u32 channel) {
    if (pad != nullptr && gmActivePadChannel != 0xFFFFFFFF && gmActivePadChannel != channel) {
        return;
    }

    gmCurrentPad = pad;
}

namespace cf {

CfPadData* CfGameManager::getCfPadData() {
    return &gmPadData;
}
} // namespace cf

bool cf::CfGameManager::isEventSkipOn() {
    return (gmPauseFlags & PAUSE_FLAG_EVENT_SKIP) != 0;
}


bool cf::CfGameManager::isNewGamePlus() {
    return isGameFlagSet(FLAG_GAME_CLEAR);
}

void cf::CfGameManager::restoreBattleUi() {
    cf::CfGameManager* manager = this;
    if (!CMenuBattlePlayerState::getInstance() && !CUIBattleManager::hasPendingLoads() &&
        (gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0) {
        u32 flags = gmGameFlags;
        if ((flags & (GAME_FLAG_FIELD_READY | GAME_FLAG_MAP_SET_UP | GAME_FLAG_MAP_OBJ_LOADED | GAME_FLAG_INITIALIZED |
                      GAME_FLAG_MAP_ENTERED)) ==
                (GAME_FLAG_FIELD_READY | GAME_FLAG_MAP_SET_UP | GAME_FLAG_MAP_OBJ_LOADED | GAME_FLAG_INITIALIZED |
                 GAME_FLAG_MAP_ENTERED) &&
            (flags & (GAME_MASK_BUSY | GAME_MASK_REALTIME_EVENT | GAME_FLAG_MAP_JUMP | GAME_FLAG_EVENT_QUIT |
                      GAME_FLAG_GAME_OVER)) == 0) {
            ++manager->mBattleUiFrames;
            if (manager->mBattleUiFrames >= 60) {
                CUIBattleManager::releaseAll();
                manager->mBattleUiFrames = 0;
            }
        } else {
            manager->mBattleUiFrames = 0;
        }
    } else {
        manager->mBattleUiFrames = 0;
    }
}
