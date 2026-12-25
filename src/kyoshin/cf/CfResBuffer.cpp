#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/CtrlWork.hpp"
#include "kyoshin/cf/CfScript.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"  // gmSetMono (owner)
#include <types.h>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfRes.hpp"  // real CfResBuffer (popRecord ring pump)
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfMapObjList.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfResBufferImports.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/CTaskGameImports.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"  // startAct (owner decl)
#include "kyoshin/cf/object/CActorParam.hpp"  // CActorParam real virtuals (0x158/0x18C/0x190/0x2BC/0x308)
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/CMiniMap.hpp"  // CMenuMiniMap2::isCreated
#include "kyoshin/cf/CfNandManager.hpp"  // NandPartySnap / CfNandManager::isQueueBusy
#include "kyoshin/ResToken.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CfPadData.hpp"

namespace cf {}
using namespace cf;

// Area events that pause the game when a queued file event lands on them.
cf::CfResPcAreaEntry sMapAreaEventTable[8] = {
    {0x72, 0x0E, 0x01}, {0xC5, 0x0A, 0x01}, {0xC9, 0x0C, 0x01}, {0xE2, 0x0A, 0x01},
    {0xE5, 0x0E, 0x01}, {0x143, 0x0E, 0x01}, {0x163, 0x17, 0x01}, {0x183, 0x0C, 0x02},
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
    memset(buffer, 0, 0x400);
}

// Command 0: ends pumpCommands for this call. name-guess
int CfResBuffer::stopPump(u16, u32, u32*, u32) { return 1; }

// Load the file-event archive for `token` through the archive pair at +0x408
// (slot chosen by `flag`), then always report success.
int CfResBuffer::loadFileEventArchive(u16 flag, u32 token, u32*, u32)
{
    cf::CfTFile* file;
    if (flag != 0) {
        file = mManager->mFiles[1];
    } else {
        file = mManager->mFiles[0];
    }
    file->loadEventArchive(token);
    return 1;
}

// handleFileEventLoad - PC file-event load: picks the archive from the +0x408 pair
// (the second one when isEvent) and, depending on the
// archive state (CfTFile::isFileIdle), either clears the event flags and cancels
// the archive (CfTFile::cancelResetNibble), runs the 9-event, the 0xa-event or the
// 0x26-event.
int CfResBuffer::handleFileEventLoad(u16 isEvent, u32 token, u32* args, u32 count) {
    cf::CfTFile* file;
    if (isEvent != 0) {
        file = mManager->mFiles[1];
    } else {
        file = mManager->mFiles[0];
    }
    int result = 0;
    if (file->isFileIdle() == 0) {
        if (gmTestGameFlags(GAME_FLAG_BIT_01)) {
            gmGameFlags &= ~GAME_FLAG_BIT_01;
            gmPauseFlags &= ~PAUSE_FLAG_FORCED_PRELOAD;
            file->cancelResetNibble();
        } else {
            pushBackwards(9, isEvent, token, args, count);
            result = 1;
        }
    } else if (isEvent != 0) {
        pushRec(0xa, isEvent, token, nullptr, 0);
    } else {
        if (!gmTestGameFlags(GAME_MASK_REALTIME_EVENT) && !gmTestGameFlags(GAME_MASK_EVENT_SCENE)) {
            cf::CfRes::runUpdatePipeline();
            if (cf::CfRes::tryLoadPreloadMapById(token, 5) != 0) {
                gmPauseFlags &= ~PAUSE_FLAG_FORCED_PRELOAD;
            } else {
                pushBackwards(0x26, 0, token, nullptr, 0);
            }
        }
    }
    return result;
}

// requestResourceLoad - PC resource load request: when CfRes::tryLoadPreloadMapById(token, 5)
// succeeds, clears the game-manager mode flag bit 16 (0x10000); otherwise
// runs the 0x26 event with (retries + 1, token) and reports success.
int CfResBuffer::requestResourceLoad(u16 retries, u32 token, u32*, u32) {
    int result = 0;
    if (cf::CfRes::tryLoadPreloadMapById(token, 5) != 0) {
        gmPauseFlags &= ~PAUSE_FLAG_FORCED_PRELOAD;
    } else {
        pushBackwards(0x26, (u16)(retries + 1), token, nullptr, 0);
        result = 1;
    }
    return result;
}

// reloadMapSection - PC map/section reload: resets manager helpers, latches the
// area id/sub-id halfwords into the event-flag block (clearing its bits
// 19/20), reloads the map bdat pointers, detaches the active lookup entry,
// then requests the section via the manager and re-enables pads. Always
// returns 1.
int CfResBuffer::reloadMapSection(u16 mapId, u32 areaId, u32*, u32) {
    cf::CfGameManager::stubEmptyC(0);
    gmSetPopSheet(nullptr);
    mManager->leaveScene();
    u32 v = gmGameFlags;
    gmMapId = mapId;
    v &= ~(GAME_FLAG_MAP_SET_UP | GAME_FLAG_MAP_OBJ_LOADED);
    gmAreaId = areaId;
    gmGameFlags = v;
    mManager->mMapEffects->release();
    mManager->mMapObjList->freeSlots();
    cf::CfBdat::resetMapBdatFileDataPointers();
    ResInfoEntry* entry = cf::CfRes::tryGetMapObjEntry();
    entry->mInfo->cancelPendingRead(entry);
    cf::CfGameManager::waitFrames(1);
    mManager->requestMap(mapId, (u16)areaId);
    mManager->queuePartyRebuild();
    cf::CfGameManager::enablePadFlags(cf::PAD_MASK_BUTTONS, true);
    if (MenuSndManager::isSlotLive(1) != 0) {
        cf::CfGameManager::resetGameFlags(1);
    }
    CTaskGame::setLoadScreen(1, 0);
    return 1;
}

// handleMapChangeEvent - PC resource load request: when the game-manager event
// flag bit 22 (0x400000) is clear, warps to the landmark, enables the
// PAD_MASK_BUTTONS and seeds the event timer to 0x5A; then stops voice
// id 4 and pokes character slots 1..13.
int CfResBuffer::handleMapChangeEvent(u16 landmarkId, u32, u32*, u32) {
    if (!(gmGameFlags & GAME_FLAG_EVENT)) {
        cf::CfGameManager::warpToLandmark(landmarkId, 1);
        cf::CfGameManager::enablePadFlags(cf::PAD_MASK_BUTTONS, true);
        gmEnemyHoldFrames = 0x5A;
    }
    cf::CfGameManager::commitArtsStatus(4);
    for (int i = 1; i <= 13; i++) {
        cf::CtrlObjectParamWork::getCharEntry((u16)i)->activateCharRow();
    }
    return 0;
}

// cleanupMgrSlotTable2 - slot cleanup for the manager's second inner object: gated
// on the inner +0x82C bit 2 flag, the game-manager event-flag bit 5 and
// token matching the inner +0x830 word. Each of the three record groups
// (handles at inner+0x834/+0x934/+0xA34, counts at +0xE4C/+0xE4E/+0xE50)
// is reset via CfRes::tryDelegateLoad1(handle, 4). Returns 0.
int CfResBuffer::cleanupMgrSlotTable2(u32 isEvent, u32 token) {
    cf::CfTFile* file = mManager->mFiles[1];
    if (!(file->mFlags & 0x4) && (gmGameFlags & GAME_FLAG_EVENT_PRELOADED) && token == file->mToken) {
        CmTextTable* tab = &file->mData;
        for (int i = 0; i < tab->cnt0; i++) {
            u32 handle = tab->set0[i].hash;
            if (handle != 0) {
                cf::CfRes::tryDelegateLoad1(handle, 4);
            }
        }
        for (int i = 0; i < tab->cnt1; i++) {
            u32 handle = tab->set1[i].hash;
            if (handle != 0) {
                cf::CfRes::tryDelegateLoad1(handle, 4);
            }
        }
        for (int i = 0; i < tab->cnt2; i++) {
            u32 handle = tab->set2[i].hash;
            if (handle != 0) {
                cf::CfRes::tryDelegateLoad1(handle, 4);
            }
        }
    }
    return 0;
}

// cleanupMgrSlots - slot cleanup: when the inner manager's +0x82C flag bit 2
// is clear, walks the 8-byte slot records (count at inner+0xE56) and, for
// each live handle, ensures the manager global is initialized
// (KyoshinHeap::allocObjBuffer(0x200000) when KyoshinHeap::getObjBuffer() reports empty) and resets
// the slot via CfRes::tryLoadMapObj(handle, 4); then runs refreshMapAreaEvents, the
// manager's syncMapObjects and gmStartPop, and returns 0.
int CfResBuffer::cleanupMgrSlots() {
    cf::CfTFile* file = mManager->mFiles[0];
    if (!(file->mFlags & 0x4)) {
        CmTextTable* tab = &file->mData;
        for (int i = 0; i < tab->cnt5; i++) {
            u32 obj = tab->set5[i].hash;
            if (obj != 0) {
                if (KyoshinHeap::getObjBuffer() == nullptr) {
                    KyoshinHeap::allocObjBuffer(0x200000);
                }
                cf::CfRes::tryLoadMapObj((int)obj, 4);
            }
        }
    }
    refreshMapAreaEvents();
    mManager->syncMapObjects();
    gmStartPop();
    return 0;
}

int CfResBuffer::dispatchSlotCleanup(u16 isEvent, u32 token, u32*, u32) {
    if (isEvent != 0)
        return cleanupMgrSlotTable2(isEvent, token);
    return cleanupMgrSlots();
}

// loadFileEventTable - file-event loader: queries the file-event table
// (CtrlObjectParamWork::getInstance), loads the archive selected by the packed token
// into the manager name buffer at +0x28 (CtrlObjectParamWork::setMap), re-opens it
// (createMap) with the result's two u16 ids, runs the script slot and
// sets GAME_FLAG_PC_CTRL_OFF.
int CfResBuffer::loadFileEventTable(u16 option, u32 token, u32*, u32) {
    cf::CtrlObjectParamWork* work = cf::CtrlObjectParamWork::getInstance();
    cf::CtrlObjectParamWork::setMap(Tok_GetParam1(token), Tok_GetParam2(token), mManager->mScriptName.c_str());
    mManager->createMap(work->mMap.mId.mMapId, work->mMap.mId.mAreaId);
    cf::CfScriptManager::loadMapScript(mManager->mScriptName.c_str());
    gmGameFlags |= GAME_FLAG_PC_CTRL_OFF;
    return 0;
}

// loadMapTables - PC resource load: when the manager's unk90 is live
// (vtable slot +0x74 returns 0), runs the 0x2 event with four caller args
// and reports success; otherwise falls back to loadMapTables with
// (mapId, areaId).
int CfResBuffer::loadMapTables(u16 mapId, u32 areaId, u32* args, u32 count) {
    int result = 0;
    cf::CfGameManager* manager = mManager;
    cf::CfObjectMap* obj = manager->mMap;
    if (obj != nullptr && obj->isReady() == 0) {
        pushBackwards(2, mapId, areaId, args, count);
        result = 1;
    } else {
        cf::CfGameManager::loadMapTables(mapId, (u16)areaId);
    }
    return result;
}

// refreshMapAreaEvents - PC map/area file-event refresh: resets two manager
// helpers, loads the packed area token through the file-event table (mode
// 0x1b event when the area flag is set), then - unless a load flag is set -
// resets the three handler slots, checks a set of area/event conditions
// against the static table and finally copies the file pair and syncs the
// area ids.
void CfResBuffer::refreshMapAreaEvents() {
    CfCamEventManager::resetShake(0);
    loadMapDispRange();
    if (gmGameFlags & GAME_FLAG_GIMMICK_JUMP) {
cf::CfRes::tryLoadSe(((u32)gmAreaId << 10) | (((u32)gmMapId << 20) | 0x98000000), 4);
        pushRec(0x1b, 0,
                      ((u32)gmAreaId << 10) | (((u32)gmMapId << 20) | 0x98000000), nullptr, 0);
    } else {
cf::CfRes::tryLoadSe(((u32)gmAreaId << 10) | (((u32)gmMapId << 20) | 0x98000000), 5);
    }
    if (!(gmPauseFlags & PAUSE_FLAG_BIT_25)) {
        cf::CfScriptManager::startMapScript();
        pushRec(6, 2, 0, nullptr, 0);
        pushRec(0x19, 0, 0, nullptr, 0);
        pushRec(0x1a, 0, 0, nullptr, 0);
        if (getGameFlag(0x3520) != 0) {
            gmPauseFlags |= PAUSE_FLAG_KEEP_FADE;
        } else if (gmPauseFlags.test(PAUSE_FLAG_SAVE_EVENT)) {
            gmPauseFlags |= PAUSE_FLAG_KEEP_FADE;
        } else if (cf::CfGameManager::getStoryProgress() == 0x11 &&
                   gmMapId == 2 && gmAreaId == 1 &&
                   getGameFlag(0x1e85) == 0) {
            gmPauseFlags |= PAUSE_FLAG_KEEP_FADE;
        } else if (cf::CfGameManager::getStoryProgress() == 0x53 &&
                   gmMapId == 4 && gmAreaId == 1 &&
                   ((gmGameFlags & GAME_FLAG_RESTORE_SAVE) | (gmGameFlags & GAME_FLAG_GAME_OVER)) == 0) {
            gmPauseFlags |= PAUSE_FLAG_KEEP_FADE;
        }
        cf::CfResPcAreaEntry* entry = sMapAreaEventTable;
        for (u32 i = 0; i < 8; i++, entry++) {
            if (cf::CfGameManager::getStoryProgress() == entry->mSceneId &&
                entry->mAreaId == gmMapId &&
                entry->mSubId == gmAreaId &&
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
        pushBackwards(0x23, option, data, args, count);
    }
    return 1;
}

int CfResBuffer::waitNearPop(u16 option, u32 data, u32* args, u32 count) {
    if (isNearPopReady() != 0) {
        gmPauseFlags &= ~PAUSE_FLAG_WAIT_NEAR_POP;
        cf::CfGameManager::requestPartyResources(true);
    } else {
        pushBackwards(0x24, option, data, args, count);
    }
    return 1;
}

int CfResBuffer::enablePcCtrl(u16 option, u32 data, u32* args, u32 count) {
    // Clear the event-pending flag when an event is already active/disabled
    // (busy manager, bit9 latching, or bit7 set); otherwise forward the request.
    if (cf::CfGameManager::isFadeInDone() != 0 ||
        (gmGameFlags & GAME_FLAG_EVENT) ||
        (gmPauseFlags & PAUSE_FLAG_PAUSE_MODE)) {
        gmGameFlags &= ~GAME_FLAG_PC_CTRL_OFF;
    } else {
        pushBackwards(0x25, option, data, args, count);
    }
    return 1;
}

// After a load: put the party back where the save has it, 1 cm above the ground.
static inline void restorePartyPlacement() {
    if (gmGameFlags & GAME_FLAG_RESTORE_SAVE) {
        CfNandPartySnapshot* snapshot = NandPartySnap();
        u8 tag = cf::CfGameManager::isNandInWater();
        for (int i = 0; i < 3; i++) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
            if (player != nullptr) {
                if (tag != 0) player->mObjectFlags |= cf::CfObject::OBJ_KEEP_POS;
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
    int* slotList = cf::CtrlObjectParamWork::getSlots()->ids.all;
    for (int i = 0; i < 9; i++) {
        u32 entry = slotList[i];
        if (entry == 0) continue;
        cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry((u16)entry);
        data->recollectArtsRows();
        data->mParam.updateStats(nullptr);
        data->mParam.fillHpAndValue08(1);
        data->syncParamFromActor();
    }
}

// Party-rebuild event: reposition/notify all players from the shared offset
// table, refresh the nine party slots, then raise the rebuild task events.
int CfResBuffer::partyRebuild(u16 option, u32 data, u32* args, u32 count) {
    // Selector byte defaults to 0 and is only loaded when bit20 is set.
    u32 selectId = 0;
    if (gmGameFlags & GAME_FLAG_RESTORE_SAVE) {
        selectId = cf::CfGameManager::isNandInWater();
    }
    cf::CfObjectMove* found = cf::CfGameManager::spawnParty(
        gmLeaderId, &mManager->mWarpPos, selectId, mManager->mWarpYaw);
    restorePartyPlacement();

    refreshPartyParams();

    if (found != nullptr) {
        pushBackwards(0xe, 1, 1, nullptr, 0);
        cf::CfGameManager::assignCameraTarget(found);
    }
    if (gmGameFlags & GAME_FLAG_GIMMICK_JUMP) {
        // Mark all players as needing a full status refresh (bit 28 at +0x68).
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

int CfResBuffer::partyMove(u16 a, u32 b, u32* c, u32 d) {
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
    if (leader != nullptr && leader->isReady() == 0) {
        pushBackwards(4, a, b, c, d);
        return 1;
    }

    if (gmGameFlags.test(GAME_FLAG_GAME_OVER)) {
        gmGameFlags = (gmGameFlags & ~GAME_FLAG_GAME_OVER) | GAME_FLAG_RESTART_BGM;
        gmBattleActorCount = 0;
    }
    if (gmGameFlags.test(GAME_FLAG_EVENT)) {
        gmGameFlags.clear(GAME_FLAG_PC_CTRL_OFF);
    } else {
        if (b == 0) pushRec(0x25, 0, 0, nullptr, 0);
    }
    if (gmGameFlags & GAME_FLAG_RESTORE_SAVE) {
        pushBackwards(0x24, 0, 0, nullptr, 0);
        pushBackwards(6, 2, 0, nullptr, 0);
        pushRec(0x1f, 0, 0, nullptr, 0);
    }
    gmGameFlags = (gmGameFlags & ~(GAME_FLAG_LEADER_ON_VOLUME | GAME_FLAG_RESTORE_SAVE)) | GAME_FLAG_FIELD_READY;
    gmPauseFlags &= ~PAUSE_FLAG_BIT_09;
    cf::CfRes::tryLoadTbox(0x35300001, 5);
    pushRec(6, 0xf, 0, nullptr, 0);
    pushBackwards(0xf, 0, 0, nullptr, 0);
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

int CfResBuffer::waitFrames(u16 option, u32 data, u32* args, u32 count) {
    int r = 0;
    if (option != 0) {
        pushBackwards(6, (u16)(option - 1), data, args, count);
        r = 1;
    }
    return r;
}

int CfResBuffer::refreshUI(u16 a, u32 b, u32*, u32) {
    if (a != 0) {
        CUIBattleManager::requestAll();
    }
    if (b != 0) {
        CUICfManager::queueMiniMap();
        CUICfManager::requestHudMenus();
    }
    return 0;
}

int CfResBuffer::releaseBattleUi(u16 option, u32 data, u32* args, u32 count) {
    int r = 0;
    if (CUIBattleManager::isReady() != 0) {
        CUIBattleManager::releaseAll();
    } else {
        pushBackwards(0x1f, option, data, args, count);
        r = 1;
    }
    return r;
}

int CfResBuffer::spawnLandmarks(u16, u32, u32*, u32) {
    mManager->spawnLandmarkColliders();
    return 0;
}

// Colour-unpack helper: convert the four bytes of `color` to normalized
// floats (byte * scale) and hand them to the scene vec4 setter when bit 7 of
// the mode word is clear.
int CfResBuffer::fadeColor(u16 option, u32 color, u32*, u32) {
    CfFadeColor packed;
    packed.word = color;
    // Colour-unpack scale (1/255).
    float scale = 0.003921569f;
    float cr = packed.rgba[0] * scale;
    float cg = packed.rgba[1] * scale;
    float cb = packed.rgba[2] * scale;
    float ca = packed.rgba[3] * scale;
    if (!(gmPauseFlags & PAUSE_FLAG_PAUSE_MODE)) {
        ml::CCol4 v(cr, cg, cb, ca);
        static_cast<CScnNw4r*>(gmScene)->startFade((int)option, v);
    }
    return 0;
}

int CfResBuffer::stopSounds(u16 b, u32, u32*, u32) { cf::CfSoundMan::stopAllModes(b); return 0; }

int CfResBuffer::emptyCommand17(u16, u32, u32*, u32) { return 0; }

int CfResBuffer::restartBgm(u16, u32, u32*, u32) {
    gmGameFlags |= GAME_FLAG_RESTART_BGM;
    return 0;
}

// Menu-open request dispatcher: forward cmd 0x12 to the task queue unless the
// manager is locked (event id -1, or busy per isFadeIdle), in
// which case abort: clear the pending-event bit, reset the scene state and
// disable the menu input path.
int CfResBuffer::endEvent(u16 option, u32 data, u32* args, u32 count) {
    cf::CfGameManager* mgr = mManager;
    if (mgr->mEventId != -1 && cf::CfGameManager::isFadeIdle() == 0) {
        pushBackwards(0x12, option, data, args, count);
        return 1;
    }
    gmGameFlags &= ~GAME_FLAG_EVENT_QUIT;
    cf::CfGameManager::endEvent(0);
    cf::CfScriptManager::clearEventScript();
    gmSetMono(0);
    return 0;
}

int CfResBuffer::endEventStarting(u16 option, u32 data, u32* args, u32 count) {
    int r = 0;
    if (option != 0) {
        pushBackwards(0x13, (u16)(option - 1), data, args, count);
        r = 1;
    } else {
        gmPauseFlags &= ~PAUSE_FLAG_EVENT_STARTING;
    }
    return r;
}

int CfResBuffer::waitVoice(u16 option, u32 data, u32* args, u32 count) {
    int r = 0;
    if ((u32)(u16)data + 0x10000 != 0xffff && cf::CCharVoiceMan::isNodeActive((u16)data)) {
        pushBackwards(0x16, option, data, args, count);
        r = 1;
    }
    return r;
}

int CfResBuffer::startLeaderAct(u16 option, u32, u32*, u32) {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player != nullptr) {
        player->startAct((int)option, 0, 0, 1);
    }
    return 0;
}

int CfResBuffer::waitFade(u16 option, u32 data, u32* args, u32 count) {
    if (cf::CfGameManager::isFadeIdle() == 0) {
        pushBackwards(0x18, option, data, args, count);
        return 1;
    }
    return 0;
}

// Fades the map in after a change, unless PAUSE_FLAG_KEEP_FADE asks to stay dark this time. After a jump by a
// gimmick the landing follows. name-guess
int CfResBuffer::fadeInMap(u16, u32, u32*, u32) {
    if (!gmPauseFlags.test(PAUSE_FLAG_KEEP_FADE)) {
        float f = 0.0f;
        ml::CCol4 v;
        v.r = f;
        v.g = f;
        v.b = f;
        v.a = f;
        cf::CfGameManager::startFade(0x1e, v, 1);
        if (gmGameFlags & GAME_FLAG_GIMMICK_JUMP) {
            pushRec(0x1c, 0x28, 0, nullptr, 0);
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
        if (framesLeft == 0x19) {
            cf::CfGameManager::playJumpInEffects(gmJumpEffects[1],
                                                  gmJumpSounds[1],
                                                  10.0f);
        }
        pushBackwards(0x1c, (u16)(framesLeft - 1), data, args, count);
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
        pushRec(6, 0x1e, 0, nullptr, 0);
        pushRec(0x1d, 0, 0, nullptr, 0);
    }
    return result;
}

int CfResBuffer::waitNand(u16 option, u32 data, u32* args, u32 count) {
    int r = 0;
    if (cf::CfNandManager::isQueueBusy() != 0) {
        pushBackwards(0x1e, option, data, args, count);
        r = 1;
    }
    return r;
}

int CfResBuffer::clearGimmickJump(u16, u32, u32*, u32) {
    gmGameFlags &= ~GAME_FLAG_GIMMICK_JUMP;
    return 0;
}

int CfResBuffer::flushUI(u16, u32, u32*, u32) {
    CUIBattleManager::requestAll();
    CUICfManager::queueMiniMap();
    CUICfManager::requestHudMenus();
    return 0;
}

int CfResBuffer::openMiniMap(u16, u32, u32*, u32) {
    if (CMenuMiniMap2::isCreated() == 0) {
        CUICfManager::queueMiniMap();
    }
    return 0;
}

int CfResBuffer::waitResource(u16 option, u32 data, u32* args, u32 count) {
    int r = 0;
    if (data != 0 && cf::CfRes::lookupLocalIndex(data) == 0) {
        pushBackwards(0x1b, option, data, args, count);
        r = 1;
    }
    return r;
}

// Fades the map in when no event runs, and lets the controls work again. name-guess
int CfResBuffer::fadeInAndEnableCtrl(u16, u32, u32*, u32) {
    if (!(gmGameFlags & GAME_FLAG_EVENT)) {
        float f = 0.0f;
        ml::CCol4 v;
        v.r = f;
        v.g = f;
        v.b = f;
        v.a = f;
        cf::CfGameManager::startFade(0x1e, v, 0);
        cf::CfGameManager::markMapDirty();
    }
    CtrlWork::setDisabled(0);
    return 0;
}

int CfResBuffer::loadMapBdat(u16 option, u32 token, u32*, u32) {
    cf::CtrlObjectParamWork* work = cf::CtrlObjectParamWork::getInstance();
    cf::CtrlObjectParamWork::setMap(Tok_GetParam1(token), Tok_GetParam2(token), mManager->mScriptName.c_str());
    if (cf::CfRes::tryLoadMapBdat(work->mMap.mId.mMapId, work->mMap.mId.mAreaId, 3) == 0) {
        markKey(0x28);
    }
    return 0;
}

int CfResBuffer::waitMapBdat(u16 option, u32 data, u32* args, u32 count) {
    int r = 0;
    if (!(gmPauseFlags & PAUSE_FLAG_MAP_BDAT_LOADED)) {
        pushBackwards(0x28, option, data, args, count);
        r = 1;
    }
    return r;
}

// Menu-command pump: pop an 8-byte record off the CfResBuffer ring and
// dispatch it through the member-function-pointer handler table indexed by
// the cmd word's top byte; bits 20-23 hold the popped data-word count and
// bit 19 suppresses dispatch for that record. A handler returning nonzero
// publishes the command byte and ends the pump.
int CfResBuffer::pumpCommands(u32* outFlag) {
    static MenuCmdHandler table[0x29] = {
        &CfResBuffer::stopPump,
        &CfResBuffer::loadFileEventTable,
        &CfResBuffer::loadMapTables,
        &CfResBuffer::createObject,
        &CfResBuffer::partyMove,
        &CfResBuffer::setFieldLeader,
        &CfResBuffer::waitFrames,
        &CfResBuffer::emptyCommand7,
        &CfResBuffer::loadFileEventArchive,
        &CfResBuffer::handleFileEventLoad,
        &CfResBuffer::dispatchSlotCleanup,
        &CfResBuffer::reloadMapSection,
        &CfResBuffer::partyRebuild,
        &CfResBuffer::emptyCommand13,
        &CfResBuffer::refreshUI,
        &CfResBuffer::spawnLandmarks,
        &CfResBuffer::fadeColor,
        &CfResBuffer::emptyCommand17,
        &CfResBuffer::endEvent,
        &CfResBuffer::endEventStarting,
        &CfResBuffer::restartBgm,
        &CfResBuffer::handleMapChangeEvent,
        &CfResBuffer::waitVoice,
        &CfResBuffer::startLeaderAct,
        &CfResBuffer::waitFade,
        &CfResBuffer::fadeInMap,
        &CfResBuffer::flushUI,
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
        &CfResBuffer::requestResourceLoad,
        &CfResBuffer::loadMapBdat,
        &CfResBuffer::waitMapBdat,
    };
    *outFlag = 0;
    if (!(gmPauseFlags & PAUSE_FLAG_FORCED_PRELOAD) && cf::CfGameManager::isSceneStopped()) {
        return mCount == 0;
    }
    u32 rec[2];
    u32 data[0x20];
    while (mCount != 0) {
        int result;
        popRecord(&rec[0], data);
        u32 cmd = rec[0];
        if (!((cmd >> 19) & 1)) {
            result = 1;
            u32 idx = cmd >> 24;
            if (idx < 0x29) {
                result = (this->*table[idx])((u16)cmd, rec[1], data, (cmd >> 20) & 0xF);
            }
            if (result != 0) {
                *outFlag = rec[0] >> 24;
                break;
            }
        }
    }
    return mCount == 0;
}
