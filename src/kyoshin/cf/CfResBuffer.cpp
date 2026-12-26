#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CMapSounds.hpp"
#include "kyoshin/cf/CfScript.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include <types.h>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfRes.hpp"  // real CfResBuffer (popRecord ring pump)
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfMapObjList.hpp"
#include "kyoshin/cf/CfWeather.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"  // startAct (owner decl)
#include "kyoshin/cf/object/CActorParam.hpp"  // CActorParam real virtuals (0x158/0x18C/0x190/0x2BC/0x308)
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/CMiniMap.hpp"  // CMenuMiniMap2::isCreated
#include "kyoshin/cf/CfNandManager.hpp"  // getNandPartySnapshot / CfNandManager::isQueueBusy
#include "kyoshin/ResToken.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CfPadData.hpp"

// Handler of one command, called by pumpCommands.
typedef int (CfResBuffer::*MenuCmdHandler)(u16, u32, u32*, u32);

using namespace cf;

// Areas that stay dark after the change of map; at these steps of the story an event follows. name-guess
cf::KeepFadeArea sKeepFadeAreas[8] = {
    {114, 14, 1}, {197, 10, 1}, {201, 12, 1}, {226, 10, 1},
    {229, 14, 1}, {323, 14, 1}, {355, 23, 1}, {387, 12, 2},
};

CfResBuffer::CfResBuffer()
{
    mReadIndex = 0;
    mCount = 0;
}

CfResBuffer::~CfResBuffer()
{
    mCount = 0;
    mReadIndex = 0;
    memset(buffer, 0, sizeof(buffer));
}

void CfResBuffer::clear()
{
    mCount = 0;
    mReadIndex = 0;
    memset(buffer, 0, sizeof(buffer));
}

// The commands behind this one wait until the next frame.
int CfResBuffer::stopPump(u16, u32, u32*, u32) { return 1; }

// Starts to read the event file `token`: into the second file for an event, into the first for a map.
int CfResBuffer::loadEventFile(u16 isEvent, u32 token, u32*, u32)
{
    cf::CfTFile* file;
    if (isEvent != 0) {
        file = mManager->mFiles[1];
    } else {
        file = mManager->mFiles[0];
    }
    file->loadEventArchive(token);
    return 1;
}

// Waits until the event file is read. The resources of an event are loaded next; after the file of a map the
// map itself is loaded ahead.
int CfResBuffer::waitEventFile(u16 isEvent, u32 token, u32* args, u32 count) {
    cf::CfTFile* file;
    if (isEvent != 0) {
        file = mManager->mFiles[1];
    } else {
        file = mManager->mFiles[0];
    }
    int result = 0;
    if (!file->isFileIdle()) {
        if (gmTestGameFlags(GAME_FLAG_BIT_01)) {
            gmGameFlags &= ~GAME_FLAG_BIT_01;
            gmPauseFlags &= ~PAUSE_FLAG_FORCED_PRELOAD;
            file->cancel();
        } else {
            pushBackwards(SCENE_CMD_WAIT_EVENT_FILE, isEvent, token, args, count);
            result = 1;
        }
    } else if (isEvent != 0) {
        pushRec(SCENE_CMD_LOAD_EVENT_RESOURCES, isEvent, token, nullptr, 0);
    } else {
        if (!gmTestGameFlags(GAME_MASK_REALTIME_EVENT) && !gmTestGameFlags(GAME_MASK_EVENT_SCENE)) {
            cf::CfRes::freePreloadsOutsideEvent();
            if (cf::CfRes::tryLoadPreloadMapById(token, cf::CfRes::PRIORITY_LOW) != 0) {
                gmPauseFlags &= ~PAUSE_FLAG_FORCED_PRELOAD;
            } else {
                pushBackwards(SCENE_CMD_RETRY_MAP_PRELOAD, 0, token, nullptr, 0);
            }
        }
    }
    return result;
}

// Tries every frame to load the map `token` ahead, until it works. `retries` counts, but nothing reads it.
int CfResBuffer::retryMapPreload(u16 retries, u32 token, u32*, u32) {
    int result = 0;
    if (cf::CfRes::tryLoadPreloadMapById(token, cf::CfRes::PRIORITY_LOW) != 0) {
        gmPauseFlags &= ~PAUSE_FLAG_FORCED_PRELOAD;
    } else {
        pushBackwards(SCENE_CMD_RETRY_MAP_PRELOAD, (u16)(retries + 1), token, nullptr, 0);
        result = 1;
    }
    return result;
}

// Leaves the map and asks for the new one, with the party on it.
int CfResBuffer::changeMap(u16 mapId, u32 areaId, u32*, u32) {
    cf::CfGameManager::stubEmptyC(0);
    gmSetPopSheet(nullptr);
    mManager->leaveScene();
    u32 flags = gmGameFlags;
    gmMapId = mapId;
    flags &= ~(GAME_FLAG_MAP_SET_UP | GAME_FLAG_MAP_OBJ_LOADED);
    gmAreaId = areaId;
    gmGameFlags = flags;
    mManager->mMapEffects->release();
    mManager->mMapObjList->removeAll();
    cf::CfBdat::resetMapBdatFileDataPointers();
    ResInfoEntry* entry = cf::CfRes::tryGetMapObjEntry();
    entry->mInfo->cancelPendingRead(entry);
    cf::CfGameManager::waitFrames(1);
    mManager->requestMap(mapId, (u16)areaId);
    mManager->queuePartyRebuild();
    cf::CfGameManager::enablePadFlags(cf::PAD_MASK_BUTTONS, true);
    if (MenuSndManager::isSlotLive(MenuSndManager::SLOT_SUB_BGM)) {
        cf::CfGameManager::resetBgmState(1);
    }
    CTaskGame::setLoadScreen(1, 0);
    return 1;
}

// After the party has fallen: back to the landmark, where the enemies hold still for 90 frames at first.
int CfResBuffer::continueAtLandmark(u16 landmarkId, u32, u32*, u32) {
    if (!(gmGameFlags & GAME_FLAG_EVENT)) {
        cf::CfGameManager::warpToLandmark(landmarkId, 1);
        cf::CfGameManager::enablePadFlags(cf::PAD_MASK_BUTTONS, true);
        gmEnemyHoldFrames = 90;
    }
    cf::CfGameManager::refillHp(cf::CfObject::KIND_ENE);
    for (int i = 1; i <= 13; i++) {
        cf::CtrlObjectParamWork::getCharEntry((u16)i)->activateCharRow();
    }
    return 0;
}

// Loads the first three groups of files that the event file `token` names, when it is the one loaded ahead.
int CfResBuffer::preloadEventResources(u32 isEvent, u32 eventToken) {
    cf::CfTFile* file = mManager->mFiles[1];
    if (!(file->mFlags & cf::CfTFile::FLAG_LOAD_FAILED) && (gmGameFlags & GAME_FLAG_EVENT_PRELOADED) &&
        eventToken == file->mToken) {
        CmTextTable* table = &file->mData;
        for (int i = 0; i < table->cnt0; i++) {
            u32 token = table->set0[i].hash;
            if (token != 0) {
                cf::CfRes::tryPreload(token, cf::CfRes::PRIORITY_NORMAL);
            }
        }
        for (int i = 0; i < table->cnt1; i++) {
            u32 token = table->set1[i].hash;
            if (token != 0) {
                cf::CfRes::tryPreload(token, cf::CfRes::PRIORITY_NORMAL);
            }
        }
        for (int i = 0; i < table->cnt2; i++) {
            u32 token = table->set2[i].hash;
            if (token != 0) {
                cf::CfRes::tryPreload(token, cf::CfRes::PRIORITY_NORMAL);
            }
        }
    }
    return 0;
}

// Loads the objects that the file of the map names, and lets the map begin.
int CfResBuffer::startMap() {
    cf::CfTFile* file = mManager->mFiles[0];
    if (!(file->mFlags & cf::CfTFile::FLAG_LOAD_FAILED)) {
        CmTextTable* table = &file->mData;
        for (int i = 0; i < table->cnt5; i++) {
            u32 token = table->set5[i].hash;
            if (token != 0) {
                if (KyoshinHeap::getObjBuffer() == nullptr) {
                    KyoshinHeap::allocObjBuffer(0x200000);
                }
                cf::CfRes::tryLoadMapObj(token, cf::CfRes::PRIORITY_NORMAL);
            }
        }
    }
    enterMapArea();
    mManager->syncMapObjects();
    gmStartPop();
    return 0;
}

// The files that an event file names. That of a map lets the map begin.
int CfResBuffer::loadEventResources(u16 isEvent, u32 token, u32*, u32) {
    if (isEvent != 0)
        return preloadEventResources(isEvent, token);
    return startMap();
}

// Creates the map `token` and loads its script. The player gets the controls later.
int CfResBuffer::createMap(u16 option, u32 token, u32*, u32) {
    cf::CtrlObjectParamWork* work = cf::CtrlObjectParamWork::getInstance();
    cf::CtrlObjectParamWork::setMap(Tok_GetParam1(token), Tok_GetParam2(token), mManager->mScriptName.c_str());
    mManager->createMap(work->mMap.mId.mMapId, work->mMap.mId.mAreaId);
    cf::CfScriptManager::loadMapScript(mManager->mScriptName.c_str());
    gmGameFlags |= GAME_FLAG_PC_CTRL_OFF;
    return 0;
}

// Loads the tables of the map as soon as its model is ready.
int CfResBuffer::loadMapTables(u16 mapId, u32 areaId, u32* args, u32 count) {
    int result = 0;
    cf::CfGameManager* manager = mManager;
    cf::CfObjectMap* map = manager->mMap;
    if (map != nullptr && !map->isReady()) {
        pushBackwards(SCENE_CMD_LOAD_MAP_TABLES, mapId, areaId, args, count);
        result = 1;
    } else {
        cf::CfGameManager::loadMapTables(mapId, (u16)areaId);
    }
    return result;
}

// The sounds of the map that is loaded. name-guess
static inline u32 mapSeToken() {
    return ((u32)gmAreaId << 10) | (((u32)gmMapId << 20) | ((u32)RES_KIND_SE_MAP << 27));
}

// The map is there: loads its sounds, starts its script and brings the picture back, except where an event
// follows and the picture stays dark.
void CfResBuffer::enterMapArea() {
    CfCamEventManager::stopShake(0);
    loadMapDispRange();
    if (gmGameFlags & GAME_FLAG_GIMMICK_JUMP) {
        cf::CfRes::tryLoadSe(mapSeToken(), cf::CfRes::PRIORITY_NORMAL);
        pushRec(SCENE_CMD_WAIT_RESOURCE, 0, mapSeToken(), nullptr, 0);
    } else {
        cf::CfRes::tryLoadSe(mapSeToken(), cf::CfRes::PRIORITY_LOW);
    }
    if (!(gmPauseFlags & PAUSE_FLAG_BIT_25)) {
        cf::CfScriptManager::startMapScript();
        pushRec(SCENE_CMD_WAIT_FRAMES, 2, 0, nullptr, 0);
        pushRec(SCENE_CMD_FADE_IN_MAP, 0, 0, nullptr, 0);
        pushRec(SCENE_CMD_REQUEST_ALL_UI, 0, 0, nullptr, 0);
        if (getGameFlag(0x3520) != 0) {
            gmPauseFlags |= PAUSE_FLAG_KEEP_FADE;
        } else if (gmPauseFlags.test(PAUSE_FLAG_SAVE_EVENT)) {
            gmPauseFlags |= PAUSE_FLAG_KEEP_FADE;
        } else if (cf::CfGameManager::getStoryProgress() == 17 &&
                   gmMapId == 2 && gmAreaId == 1 &&
                   getGameFlag(0x1e85) == 0) {
            gmPauseFlags |= PAUSE_FLAG_KEEP_FADE;
        } else if (cf::CfGameManager::getStoryProgress() == 83 &&
                   gmMapId == 4 && gmAreaId == 1 &&
                   ((gmGameFlags & GAME_FLAG_RESTORE_SAVE) | (gmGameFlags & GAME_FLAG_GAME_OVER)) == 0) {
            gmPauseFlags |= PAUSE_FLAG_KEEP_FADE;
        }
        cf::KeepFadeArea* entry = sKeepFadeAreas;
        for (u32 i = 0; i < 8; i++, entry++) {
            if (cf::CfGameManager::getStoryProgress() == entry->mStoryProgress &&
                entry->mMapId == gmMapId &&
                entry->mAreaId == gmAreaId &&
                ((gmGameFlags & GAME_FLAG_RESTORE_SAVE) | (gmGameFlags & GAME_FLAG_GAME_OVER)) == 0) {
                gmPauseFlags |= PAUSE_FLAG_KEEP_FADE;
                break;
            }
        }
    }
    gmGameFlags |= GAME_FLAG_MAP_SET_UP;
    mManager->mFiles[2]->copyPayload(mManager->mFiles[0]);
    if (((gmGameFlags & GAME_FLAG_RESTORE_SAVE) | (gmGameFlags & GAME_FLAG_GAME_OVER)) == 0) {
        setWeatherMap(gmMapId, gmAreaId);
    }
    if (!(gmPauseFlags & PAUSE_FLAG_BIT_25)) {
        createAreaTboxes();
    }
}

int CfResBuffer::waitEventScript(u16 option, u32 data, u32* args, u32 count) {
    if (gmGameFlags & GAME_FLAG_EVENT_SCRIPT) {
        pushBackwards(SCENE_CMD_WAIT_EVENT_SCRIPT, option, data, args, count);
    }
    return 1;
}

int CfResBuffer::waitNearPop(u16 option, u32 data, u32* args, u32 count) {
    if (isNearPopReady()) {
        gmPauseFlags &= ~PAUSE_FLAG_WAIT_NEAR_POP;
        cf::CfGameManager::requestPartyResources(true);
    } else {
        pushBackwards(SCENE_CMD_WAIT_NEAR_POP, option, data, args, count);
    }
    return 1;
}

// The player gets the controls when the picture is back. An event or the pause mode does not wait for that.
int CfResBuffer::enablePcCtrl(u16 option, u32 data, u32* args, u32 count) {
    if (cf::CfGameManager::isFadeInDone() ||
        (gmGameFlags & GAME_FLAG_EVENT) ||
        (gmPauseFlags & PAUSE_FLAG_PAUSE_MODE)) {
        gmGameFlags &= ~GAME_FLAG_PC_CTRL_OFF;
    } else {
        pushBackwards(SCENE_CMD_ENABLE_PC_CTRL, option, data, args, count);
    }
    return 1;
}

// After a load: put the party back where the save has it, 1 cm above the ground.
static inline void restorePartyPlacement() {
    if (gmGameFlags & GAME_FLAG_RESTORE_SAVE) {
        CfNandPartySnapshot* snapshot = getNandPartySnapshot();
        bool inWater = cf::CfGameManager::isNandInWater();
        for (int i = 0; i < 3; i++) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
            if (player != nullptr) {
                if (inWater) player->mObjectFlags |= cf::CfObject::OBJ_KEEP_POS;
                else player->mObjectFlags &= ~cf::CfObject::OBJ_KEEP_POS;
                ml::CVec3 pos = snapshot->mEntry[i].mPos + ml::CVec3(0.0f, 0.01f, 0.0f);
                player->warp(&pos);
                player->snapRotYDeg(snapshot->mEntry[i].mAngle);
            }
        }
    }
}

// Rebuild the parameters of every character in the party list.
static inline void refreshPartyParams() {
    int* charaIds = cf::CtrlObjectParamWork::getSlots()->ids.all;
    for (int i = 0; i < 9; i++) {
        u32 charaId = charaIds[i];
        if (charaId == 0) continue;
        cf::CtrlObjectParamEntry* chara = cf::CtrlObjectParamWork::getCharEntry((u16)charaId);
        chara->collectGems();
        chara->mParam.updateStats(nullptr);
        chara->mParam.fillHpAndValue08(1);
        chara->copyParamToActor();
    }
}

// Creates the party at the place where it enters the map, or where the save has it.
int CfResBuffer::spawnParty(u16 option, u32 data, u32* args, u32 count) {
    u32 inWater = 0;
    if (gmGameFlags & GAME_FLAG_RESTORE_SAVE) {
        inWater = cf::CfGameManager::isNandInWater();
    }
    cf::CfObjectMove* leader = cf::CfGameManager::spawnParty(
        gmLeaderId, &mManager->mWarpPos, inWater, mManager->mWarpYaw);
    restorePartyPlacement();

    refreshPartyParams();

    if (leader != nullptr) {
        pushBackwards(SCENE_CMD_REQUEST_UI, 1, 1, nullptr, 0);
        cf::CfGameManager::assignCameraTarget(leader);
    }
    if (gmGameFlags & GAME_FLAG_GIMMICK_JUMP) {
        // They appear when they land (finishGimmickJump).
        for (int i = 0; i < 3; i++) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
            if (player == nullptr) continue;
            player->mObjectFlags |= cf::CfObject::OBJ_FADE_IN_LOCKED;
        }
    }
    return 0;
}

int CfResBuffer::createObject(u16, u32 data, u32* args, u32) {
    cf::CfGameManager::createObjectFromRes(data, *args, nullptr);
    return 0;
}

// Waits until the leader is ready, then the field begins. The controls stay off when `keepCtrlOff` is set.
int CfResBuffer::placeParty(u16 option, u32 keepCtrlOff, u32* args, u32 count) {
    if (mManager->mPlayers[0] != nullptr) {
        cf::CtrlObjectParamWork::getSlots();
        if (gmGameFlags & GAME_FLAG_RESTORE_SAVE) {
            restorePartyPlacement();
        } else {
            // Line the other members up around the leader.
            for (int i = 1; i < 3; i++) {
                if (mManager->mPlayers[i] != nullptr) {
                    ml::CVec3 pos;
                    cf::CfGameManager::getFollowPos(mManager->mPlayers[0], i, &pos);
                    if (!(gmPauseFlags & PAUSE_FLAG_KEEP_PARTY_PLACE)) {
                        mManager->mPlayers[i]->warp(&pos);
                        mManager->mPlayers[i]->snapRotY(mManager->mPlayers[0]->getRotY());
                    }
                }
            }
        }
    }

    cf::CfObjectMove* leader = mManager->mPlayers[0];
    if (leader != nullptr && !leader->isReady()) {
        pushBackwards(SCENE_CMD_PLACE_PARTY, option, keepCtrlOff, args, count);
        return 1;
    }

    if (gmGameFlags.test(GAME_FLAG_GAME_OVER)) {
        gmGameFlags = (gmGameFlags & ~GAME_FLAG_GAME_OVER) | GAME_FLAG_RESTART_BGM;
        gmBattleActorCount = 0;
    }
    if (gmGameFlags.test(GAME_FLAG_EVENT)) {
        gmGameFlags.clear(GAME_FLAG_PC_CTRL_OFF);
    } else {
        if (keepCtrlOff == 0) pushRec(SCENE_CMD_ENABLE_PC_CTRL, 0, 0, nullptr, 0);
    }
    if (gmGameFlags & GAME_FLAG_RESTORE_SAVE) {
        pushBackwards(SCENE_CMD_WAIT_NEAR_POP, 0, 0, nullptr, 0);
        pushBackwards(SCENE_CMD_WAIT_FRAMES, 2, 0, nullptr, 0);
        pushRec(SCENE_CMD_RELEASE_BATTLE_UI, 0, 0, nullptr, 0);
    }
    gmGameFlags = (gmGameFlags & ~(GAME_FLAG_LEADER_ON_VOLUME | GAME_FLAG_RESTORE_SAVE)) | GAME_FLAG_FIELD_READY;
    gmPauseFlags &= ~PAUSE_FLAG_BIT_09;
    cf::CfRes::tryLoadTbox(((u32)RES_KIND_MODEL_OBJ << 27) | (83 << 20) | 1, cf::CfRes::PRIORITY_LOW);
    pushRec(SCENE_CMD_WAIT_FRAMES, 15, 0, nullptr, 0);
    pushBackwards(SCENE_CMD_SPAWN_LANDMARKS, 0, 0, nullptr, 0);
    cf::CfGameManager::stubEmptyC(1);
    return 0;
}

int CfResBuffer::setFieldLeader(u16, u32, u32*, u32) {
    cf::CfGameManager::setFieldLeader(mManager->mPlayers[0]);
    return 0;
}

// Commands that do nothing are named after their number. name-guess
int CfResBuffer::emptyCommand13(u16, u32, u32*, u32) { return 0; }

int CfResBuffer::emptyCommand7(u16, u32, u32*, u32) { return 0; }

int CfResBuffer::waitFrames(u16 framesLeft, u32 data, u32* args, u32 count) {
    int result = 0;
    if (framesLeft != 0) {
        pushBackwards(SCENE_CMD_WAIT_FRAMES, (u16)(framesLeft - 1), data, args, count);
        result = 1;
    }
    return result;
}

int CfResBuffer::requestUi(u16 battle, u32 field, u32*, u32) {
    if (battle != 0) {
        CUIBattleManager::requestAll();
    }
    if (field != 0) {
        CUICfManager::createMiniMap();
        CUICfManager::requestHud();
    }
    return 0;
}

int CfResBuffer::releaseBattleUi(u16 option, u32 data, u32* args, u32 count) {
    int result = 0;
    if (CUIBattleManager::isReady()) {
        CUIBattleManager::releaseAll();
    } else {
        pushBackwards(SCENE_CMD_RELEASE_BATTLE_UI, option, data, args, count);
        result = 1;
    }
    return result;
}

int CfResBuffer::spawnLandmarks(u16, u32, u32*, u32) {
    mManager->spawnLandmarkColliders();
    return 0;
}

// Fades the picture to `color`, a CfFadeColor, in `frames` frames.
int CfResBuffer::startFade(u16 frames, u32 color, u32*, u32) {
    CfFadeColor packed;
    packed.word = color;
    float scale = 1.0f / 255.0f;
    float r = packed.rgba[0] * scale;
    float g = packed.rgba[1] * scale;
    float b = packed.rgba[2] * scale;
    float a = packed.rgba[3] * scale;
    if (!(gmPauseFlags & PAUSE_FLAG_PAUSE_MODE)) {
        ml::CCol4 fadeColor(r, g, b, a);
        static_cast<CScnNw4r*>(gmScene)->startFade((int)frames, fadeColor);
    }
    return 0;
}

int CfResBuffer::stopSounds(u16 frames, u32, u32*, u32) {
    cf::CfSoundMan::stopAllSounds(frames);
    return 0;
}

int CfResBuffer::emptyCommand17(u16, u32, u32*, u32) { return 0; }

int CfResBuffer::restartBgm(u16, u32, u32*, u32) {
    gmGameFlags |= GAME_FLAG_RESTART_BGM;
    return 0;
}

// Ends the event once its fade is over; when no event is known it does not wait.
int CfResBuffer::endEvent(u16 option, u32 data, u32* args, u32 count) {
    cf::CfGameManager* mgr = mManager;
    if (mgr->mEventId != -1 && !cf::CfGameManager::isFadeIdle()) {
        pushBackwards(SCENE_CMD_END_EVENT, option, data, args, count);
        return 1;
    }
    gmGameFlags &= ~GAME_FLAG_EVENT_QUIT;
    cf::CfGameManager::endEvent(0);
    cf::CfScriptManager::clearEventScript();
    gmSetMono(0);
    return 0;
}

int CfResBuffer::endEventStarting(u16 framesLeft, u32 data, u32* args, u32 count) {
    int result = 0;
    if (framesLeft != 0) {
        pushBackwards(SCENE_CMD_END_EVENT_STARTING, (u16)(framesLeft - 1), data, args, count);
        result = 1;
    } else {
        gmPauseFlags &= ~PAUSE_FLAG_EVENT_STARTING;
    }
    return result;
}

int CfResBuffer::waitVoice(u16 option, u32 data, u32* args, u32 count) {
    int result = 0;
    // The first test is always true: 0xffff, no voice, was meant.
    if ((u32)(u16)data + 0x10000 != 0xffff && cf::CCharVoiceMan::isVoiceActive((u16)data)) {
        pushBackwards(SCENE_CMD_WAIT_VOICE, option, data, args, count);
        result = 1;
    }
    return result;
}

int CfResBuffer::startLeaderAct(u16 actId, u32, u32*, u32) {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player != nullptr) {
        player->startAct((int)actId, 0, 0, 1);
    }
    return 0;
}

int CfResBuffer::waitFade(u16 option, u32 data, u32* args, u32 count) {
    if (!cf::CfGameManager::isFadeIdle()) {
        pushBackwards(SCENE_CMD_WAIT_FADE, option, data, args, count);
        return 1;
    }
    return 0;
}

// Fades the map in after a change, unless PAUSE_FLAG_KEEP_FADE asks to stay dark this time. After a jump by a
// gimmick the landing follows. name-guess
int CfResBuffer::fadeInMap(u16, u32, u32*, u32) {
    if (!gmPauseFlags.test(PAUSE_FLAG_KEEP_FADE)) {
        float zero = 0.0f;
        ml::CCol4 clear;
        clear.r = zero;
        clear.g = zero;
        clear.b = zero;
        clear.a = zero;
        cf::CfGameManager::startFade(30, clear, 1);
        if (gmGameFlags & GAME_FLAG_GIMMICK_JUMP) {
            pushRec(SCENE_CMD_FINISH_GIMMICK_JUMP, 40, 0, nullptr, 0);
        }
    } else {
        gmPauseFlags &= ~PAUSE_FLAG_KEEP_FADE;
    }
    cf::CfGameManager::markMapDirty();
    return 0;
}

// Waits `framesLeft` frames after a jump by a gimmick and shows the landing effects on the way, then fades
// the party in again.
int CfResBuffer::finishGimmickJump(u16 framesLeft, u32 data, u32* args, u32 count) {
    int result = 0;
    if (framesLeft != 0) {
        if (framesLeft == 25) {
            cf::CfGameManager::playJumpInEffects(gmJumpEffects[1], gmJumpSounds[1], 10.0f);
        }
        pushBackwards(SCENE_CMD_FINISH_GIMMICK_JUMP, (u16)(framesLeft - 1), data, args, count);
        result = 1;
    } else {
        for (int i = 0; i < 3; i++) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
            if (player != nullptr && framesLeft == 0) {
                player->mObjectFlags &= ~cf::CfObject::OBJ_FADE_IN_LOCKED;
                player->setTransparency(1.0f);
                player->fadeIn(10.0f);
            }
        }
        pushRec(SCENE_CMD_WAIT_FRAMES, 30, 0, nullptr, 0);
        pushRec(SCENE_CMD_CLEAR_GIMMICK_JUMP, 0, 0, nullptr, 0);
    }
    return result;
}

int CfResBuffer::waitNand(u16 option, u32 data, u32* args, u32 count) {
    int result = 0;
    if (cf::CfNandManager::isQueueBusy()) {
        pushBackwards(SCENE_CMD_WAIT_NAND, option, data, args, count);
        result = 1;
    }
    return result;
}

int CfResBuffer::clearGimmickJump(u16, u32, u32*, u32) {
    gmGameFlags &= ~GAME_FLAG_GIMMICK_JUMP;
    return 0;
}

int CfResBuffer::requestAllUi(u16, u32, u32*, u32) {
    CUIBattleManager::requestAll();
    CUICfManager::createMiniMap();
    CUICfManager::requestHud();
    return 0;
}

int CfResBuffer::openMiniMap(u16, u32, u32*, u32) {
    if (!CMenuMiniMap2::isCreated()) {
        CUICfManager::createMiniMap();
    }
    return 0;
}

int CfResBuffer::waitResource(u16 option, u32 data, u32* args, u32 count) {
    int result = 0;
    if (data != 0 && cf::CfRes::getResState(data) == 0) {
        pushBackwards(SCENE_CMD_WAIT_RESOURCE, option, data, args, count);
        result = 1;
    }
    return result;
}

// Fades the map in when no event runs, and lets the controls work again. name-guess
int CfResBuffer::fadeInAndEnableCtrl(u16, u32, u32*, u32) {
    if (!(gmGameFlags & GAME_FLAG_EVENT)) {
        float zero = 0.0f;
        ml::CCol4 clear;
        clear.r = zero;
        clear.g = zero;
        clear.b = zero;
        clear.a = zero;
        cf::CfGameManager::startFade(30, clear, 0);
        cf::CfGameManager::markMapDirty();
    }
    CMapSounds::setDisabled(0);
    return 0;
}

int CfResBuffer::loadMapBdat(u16 option, u32 token, u32*, u32) {
    cf::CtrlObjectParamWork* work = cf::CtrlObjectParamWork::getInstance();
    cf::CtrlObjectParamWork::setMap(Tok_GetParam1(token), Tok_GetParam2(token), mManager->mScriptName.c_str());
    if (cf::CfRes::tryLoadMapBdat(work->mMap.mId.mMapId, work->mMap.mId.mAreaId, cf::CfRes::PRIORITY_HIGH) == 0) {
        cancelCommand(SCENE_CMD_WAIT_MAP_BDAT);
    }
    return 0;
}

int CfResBuffer::waitMapBdat(u16 option, u32 data, u32* args, u32 count) {
    int result = 0;
    if (!(gmPauseFlags & PAUSE_FLAG_MAP_BDAT_LOADED)) {
        pushBackwards(SCENE_CMD_WAIT_MAP_BDAT, option, data, args, count);
        result = 1;
    }
    return result;
}

// Carries out the waiting commands up to one that has to wait, whose number goes to `waitingCommand`. Whether
// none are left. The first word of a command: number (8 bits), argument count (4), cancelled (1), option (16).
int CfResBuffer::pumpCommands(u32* waitingCommand) {
    static MenuCmdHandler table[SCENE_CMD_COUNT] = {
        &CfResBuffer::stopPump,
        &CfResBuffer::createMap,
        &CfResBuffer::loadMapTables,
        &CfResBuffer::createObject,
        &CfResBuffer::placeParty,
        &CfResBuffer::setFieldLeader,
        &CfResBuffer::waitFrames,
        &CfResBuffer::emptyCommand7,
        &CfResBuffer::loadEventFile,
        &CfResBuffer::waitEventFile,
        &CfResBuffer::loadEventResources,
        &CfResBuffer::changeMap,
        &CfResBuffer::spawnParty,
        &CfResBuffer::emptyCommand13,
        &CfResBuffer::requestUi,
        &CfResBuffer::spawnLandmarks,
        &CfResBuffer::startFade,
        &CfResBuffer::emptyCommand17,
        &CfResBuffer::endEvent,
        &CfResBuffer::endEventStarting,
        &CfResBuffer::restartBgm,
        &CfResBuffer::continueAtLandmark,
        &CfResBuffer::waitVoice,
        &CfResBuffer::startLeaderAct,
        &CfResBuffer::waitFade,
        &CfResBuffer::fadeInMap,
        &CfResBuffer::requestAllUi,
        &CfResBuffer::waitResource,
        &CfResBuffer::finishGimmickJump,
        &CfResBuffer::clearGimmickJump,
        &CfResBuffer::waitNand,
        &CfResBuffer::releaseBattleUi,
        &CfResBuffer::openMiniMap,
        &CfResBuffer::stopSounds,
        &CfResBuffer::fadeInAndEnableCtrl,
        &CfResBuffer::waitEventScript,
        &CfResBuffer::waitNearPop,
        &CfResBuffer::enablePcCtrl,
        &CfResBuffer::retryMapPreload,
        &CfResBuffer::loadMapBdat,
        &CfResBuffer::waitMapBdat,
    };
    *waitingCommand = 0;
    if (!(gmPauseFlags & PAUSE_FLAG_FORCED_PRELOAD) && cf::CfGameManager::isSceneStopped()) {
        return mCount == 0;
    }
    u32 header[2];
    u32 args[0x20];
    while (mCount != 0) {
        int result;
        popRecord(header, args);
        u32 word = header[0];
        if (!((word >> 19) & 1)) {
            result = 1;
            u32 command = word >> 24;
            if (command < SCENE_CMD_COUNT) {
                result = (this->*table[command])((u16)word, header[1], args, (word >> 20) & 0xF);
            }
            if (result != 0) {
                *waitingCommand = header[0] >> 24;
                break;
            }
        }
    }
    return mCount == 0;
}
