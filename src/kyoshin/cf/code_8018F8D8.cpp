#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/code_801A929C.hpp"
#include "kyoshin/cf/CfScript.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
// Auto-scaffolded catalog TU for kyoshin/cf/code_8018F8D8
// Replace stubs with high-level C/C++ during decomp.
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/code_800B06A4Api.hpp"  // setMonoFlag (owner)
#include <types.h>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfRes.hpp"  // real CfResBuffer (popRecord ring pump)
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfMapObjList.hpp"
#include "kyoshin/cf/CfCamEventApi.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/code_8018F8D8.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/CTaskGameImports.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"  // CfObjectMove_setAnimModeArgs (owner decl)
#include "kyoshin/cf/object/CActorParam.hpp"  // CActorParam real virtuals (0x158/0x18C/0x190/0x2BC/0x308)
#include "kyoshin/cf/object/CfObjectActor.hpp"  // CfCmd_PickChain actor/candidates
#include "kyoshin/cf/CVision.hpp"
// CfGameManager.hpp (via code_8018F8D8.hpp) internally mixes a void* and a
// CBattleManagerView* declaration of this getter; this TU calls none of them,
// so rename it out of the way for every include below.
// (dispatchItemLoad / testActorStatus now have single unified decls on the
// CfMapItemManager owner header; no pre-include renames needed for them.)
// NOTE: CBattleManager.hpp temporarily dropped - its include subtree currently
// mixes a CfCam.hpp tentative definition of ml::tau with extern "C"
// declarations of the same symbol (concurrent-edit conflict).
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
#include "kyoshin/CMiniMap.hpp"  // MiniMapHasGlobalData
#include "kyoshin/cf/CfNandManager.hpp"  // NandPartySnap / NandQueueBusy

// Imports used only by CfCmd_PickChain.


// C-linkage (unmangled) helpers referenced by the catalog functions below.
// These retail symbols are defined in other TUs / the linked library.
extern "C" {
    extern u32 gmPauseFlags;
    extern u16 gmTimerCounter;
    extern u8  gNandTeardownByte;

    // isFadeIdle is declared as a real static member in CfGameManager.hpp.
    // recoverFieldState: real static member in CfGameManager.hpp.


    // getAnimModelId: canonical u32(void*) decl comes from CfObjectMove.hpp.
    // get__16CfEnumListHolderFv: canonical void*(void*) decl comes from CPartyStateWin.hpp
    // (included via code_8018F8D8.hpp).
}
int CfRes_tryRefreshSlot298(int a, int b);
s32 scanBattleObjects();
int  CCharVoiceMan_IsNodeActive(u32 value);
void UIBattleMarkFlags82();
int  UIBattleGetFlagE8();
void UIBattleReleaseAll();

namespace cf {}
using namespace cf;

// Area events that pause the game when a queued file event lands on them.
cf::CfResPcAreaEntry sMapAreaEventTable[8] = {
    {0x72, 0x0E, 0x01}, {0xC5, 0x0A, 0x01}, {0xC9, 0x0C, 0x01}, {0xE2, 0x0A, 0x01},
    {0xE5, 0x0E, 0x01}, {0x143, 0x0E, 0x01}, {0x163, 0x17, 0x01}, {0x183, 0x0C, 0x02},
};

CfResBuffer::CfResBuffer()
{
    field_400 = 0;
    field_404 = 0;
}

CfResBuffer::~CfResBuffer()
{
    field_404 = 0;
    field_400 = 0;
    memset(buffer, 0, sizeof(buffer));
}

void CfResBuffer::clear()
{
    field_404 = 0;
    field_400 = 0;
    memset(buffer, 0, 0x400);
}

int CfResBuffer::isLoadReady(u16, u32, u32*, u32) { return 1; }

// Load the file-event archive for `param` through the archive pair at +0x408
// (slot chosen by `flag`), then always report success.
int CfResBuffer::loadFileEventArchive(u16 flag, u32 param, u32*, u32)
{
    cf::CfTFile* file;
    if (flag != 0) {
        file = mManager->mFiles[1];
    } else {
        file = mManager->mFiles[0];
    }
    CfTFile_LoadEventArchive(file, param);
    return 1;
}

// CfResPcImpl_handleFileEventLoad - PC file-event load: picks the archive from the +0x408 pair
// by arg2 (field_04 when arg2 != 0, field_00 otherwise) and, depending on the
// archive state (CfTFile::isFileIdle), either clears the event flags and cancels
// the archive (CfTFile_CancelResetNibble), runs the 9-event, the 0xa-event or the
// 0x26-event.
int CfResBuffer::handleFileEventLoad(u16 arg2, u32 arg3, u32* arg4, u32 arg5) {
    cf::CfTFile* file;
    if (arg2 != 0) {
        file = mManager->mFiles[1];
    } else {
        file = mManager->mFiles[0];
    }
    int result = 0;
    if (file->isFileIdle() == 0) {
        if ((gmGameFlags & 0x2) != 0) {
            // Retail reloads the flag word for the mask store even though the
            // test read it moments earlier; the volatile load keeps MWCC from
            // CSE-eliminating the second read (same pattern as getReloadCand).
            *(volatile u32*)&gmGameFlags &= ~0x2;
            gmPauseFlags &= ~0x10000;
            CfTFile_CancelResetNibble(file);
        } else {
            pushBackwards(9, arg2, arg3, arg4, arg5);
            result = 1;
        }
    } else if (arg2 != 0) {
        pushRec(0xa, arg2, arg3, 0, 0);
    } else {
        // Retail loads the flag word twice for the two bit pairs; the volatile
        // first read keeps MWCC from CSE-merging the second pair's load.
        u32 v24 = *(volatile u32*)&gmGameFlags;
        u32 v24b = gmGameFlags;
        if (((v24 & 0x2000000) | (v24 & 0x400)) == 0 &&
            ((v24b & 0x40000) | (v24b & 0x8000)) == 0) {
            CfRes_runUpdatePipeline();
            if (CfRes_resolveSelfPacked(arg3, 5) != 0) {
                gmPauseFlags &= ~0x10000;
            } else {
                pushBackwards(0x26, 0, arg3, 0, 0);
            }
        }
    }
    return result;
}

// CfResPcImpl::requestResourceLoad - PC resource load request: when CfRes_resolveSelfPacked(arg3, 5)
// succeeds, clears the game-manager mode flag bit 16 (0x10000); otherwise
// runs the 0x26 event with (arg2+1, arg3) and reports success.
int CfResBuffer::requestResourceLoad(u16 arg2, u32 arg3, u32*, u32) {
    int result = 0;
    if (CfRes_resolveSelfPacked(arg3, 5) != 0) {
        gmPauseFlags &= ~0x10000;
    } else {
        pushBackwards(0x26, (u16)(arg2 + 1), arg3, 0, 0);
        result = 1;
    }
    return result;
}

// CfResPcImpl_reloadMapSection - PC map/section reload: resets manager helpers, latches the
// area id/sub-id halfwords into the event-flag block (clearing its bits
// 19/20), reloads the map bdat pointers, detaches the active lookup entry,
// then requests the section via the manager and re-enables pads. Always
// returns 1.
int CfResBuffer::reloadMapSection(u16 arg2, u32 arg3, u32*, u32) {
    cf::CfGameManager::stubEmptyC(0);
    setMgrFixStrName(0);
    mManager->func_8007D84C();
    u32 v = gmGameFlags;
    gmGlobalFlag42 = arg2;
    v &= ~0x1800;
    gmGlobalFlag44 = arg3;
    gmGameFlags = v;
    mManager->unkA0->releaseHandle();
    mManager->mMapObjList->freeSlots();
    cf::CfBdat::resetMapBdatFileDataPointers();
    ResInfoEntry* entry = CfRes_getInstPtr170();
    entry->field_0x2C->cancelPendingRead(entry);
    cf::CfGameManager::loadPartyResources(1);
    mManager->syncGameTime(arg2, (u16)arg3);
    mManager->clearPartyMaskFlag();
    cf::CfGameManager::enablePadFlags(0x1FE01EFF, true);
    if (MenuSnd_IsSlotLive_892C(1) != 0) {
        cf::CfGameManager::resetGameFlags(1);
    }
    CTaskGame_setLoadScreen(1, 0);
    return 1;
}

// CfResPcImpl_handleMapChangeEvent - PC resource load request: when the game-manager event
// flag bit 22 (0x400000) is clear, runs the event (arg2, 1), enables the
// pad mask 0x1FE01EFF and seeds the event timer to 0x5A; then stops voice
// id 4 and pokes character slots 1..13.
int CfResBuffer::handleMapChangeEvent(u16 arg2, u32, u32*, u32) {
    if (!(gmGameFlags & 0x400000)) {
        cf::CfGameManager::warpToLandmark(arg2, 1);
        cf::CfGameManager::enablePadFlags(0x1FE01EFF, true);
        gmGlobalFlag46 = 0x5A;
    }
    cf::CfGameManager::processMapChange(4);
    for (int i = 1; i <= 13; i++) {
        CtrlObjectParam_GetCharEntry((u16)i)->activateCharRow();
    }
    return 0;
}

// CfResPcImpl_cleanupMgrSlotTable2 - slot cleanup for the manager's second inner object: gated
// on the inner +0x82C bit 2 flag, the game-manager event-flag bit 5 and
// arg3 matching the inner +0x830 word. Each of the three record groups
// (handles at inner+0x834/+0x934/+0xA34, counts at +0xE4C/+0xE4E/+0xE50)
// is reset via CfRes_tryDelegateLoad1(handle, 4). arg2 (r4) is an unused
// register-slot parameter (retail never reads it; CfResPcImpl_dispatchSlotCleanup passes its
// own cond through the tail call). Returns 0.
int CfResBuffer::cleanupMgrSlotTable2(u32 arg2, u32 arg3) {
    cf::CfTFile* file = mManager->mFiles[1];
    if (!(file->mField82C & 0x4) && (gmGameFlags & 0x20) && arg3 == file->mField830) {
        cf::CfTFileData* tab = &file->mData;
        for (int i = 0; i < tab->mCount0; i++) {
            u32 handle = tab->mEntries0[i].mField00;
            if (handle != 0) {
                CfRes_tryDelegateLoad1(handle, 4);
            }
        }
        for (int i = 0; i < tab->mCount1; i++) {
            u32 handle = tab->mEntries1[i].mField00;
            if (handle != 0) {
                CfRes_tryDelegateLoad1(handle, 4);
            }
        }
        for (int i = 0; i < tab->mCount2; i++) {
            u32 handle = tab->mEntries2[i].mField00;
            if (handle != 0) {
                CfRes_tryDelegateLoad1(handle, 4);
            }
        }
    }
    return 0;
}

// CfResPcImpl_cleanupMgrSlots - slot cleanup: when the inner manager's +0x82C flag bit 2
// is clear, walks the 8-byte slot records (count at inner+0xE56) and, for
// each live handle, ensures the manager global is initialized
// (KyoshinHeap_AllocFld34(0x200000) when KyoshinHeap_GetField34() reports empty) and resets
// the slot via CfRes_tryRefreshSlot16C(handle, 4); then runs CfResPcImpl_refreshMapAreaEvents, the
// manager's notifyObjectMapChange and runMgrTeardownSeq, and returns 0.
int CfResBuffer::cleanupMgrSlots() {
    cf::CfTFile* file = mManager->mFiles[0];
    if (!(file->mField82C & 0x4)) {
        cf::CfTFileData* tab = &file->mData;
        for (int i = 0; i < tab->mCount5; i++) {
            u32 obj = tab->mEntries5[i].mField00;
            if (obj != 0) {
                if (KyoshinHeap_GetField34() == 0) {
                    KyoshinHeap_AllocFld34(0x200000);
                }
                CfRes_tryRefreshSlot16C((int)obj, 4);
            }
        }
    }
    refreshMapAreaEvents();
    mManager->notifyObjectMapChange();
    runMgrTeardownSeq();
    return 0;
}

int CfResBuffer::dispatchSlotCleanup(u16 cond, u32 arg3, u32*, u32) {
    if (cond != 0)
        return cleanupMgrSlotTable2(cond, arg3);
    return cleanupMgrSlots();
}

// CfResPcImpl_loadFileEventTable - file-event loader: queries the file-event table
// (CtrlRemote_GetFileEventIds), loads the archive selected by arg2's packed bit fields
// into the manager name buffer at +0x28 (func_8009EB2C), re-opens it
// (loadBdatTableCache) with the result's two u16 ids, runs the script slot and
// latches the game-manager event flag bit 13 (0x2000).
int CfResBuffer::loadFileEventTable(u16 arg1, u32 arg2, u32*, u32) {
    cf::CtrlObjectParamWork* work = CtrlRemote_GetFileEventIds();
    func_8009EB2C((arg2 >> 20) & 0x7f, (arg2 >> 10) & 0x3ff, mManager->mScriptName.c_str());
    mManager->loadBdatTableCache(work->copy.ids.field_02, work->copy.ids.field_00);
    cf::CfScript_LoadSlot0(mManager->mScriptName.c_str());
    gmGameFlags |= 0x2000;
    return 0;
}

// CfResPcImpl_loadPlayerOrEvent2 - PC resource load: when the manager's unk90 is live
// (vtable slot +0x74 returns 0), runs the 0x2 event with four caller args
// and reports success; otherwise falls back to loadPlayerResources with
// (arg2, arg3).
int CfResBuffer::loadPlayerOrEvent2(u16 arg2, u32 arg3, u32* arg4, u32 arg5) {
    int result = 0;
    cf::CfGameManager* manager = mManager;
    cf::CfObjectMap* obj = manager->unk90;
    if (obj != 0 && obj->CfObject_isMoveActiveNow() == 0) {
        pushBackwards(2, arg2, arg3, arg4, arg5);
        result = 1;
    } else {
        cf::CfGameManager::loadPlayerResources(arg2, (u16)arg3);
    }
    return result;
}

// CfResPcImpl_refreshMapAreaEvents - PC map/area file-event refresh: resets two manager
// helpers, loads the packed area token through the file-event table (mode
// 0x1b event when the area flag is set), then - unless a load flag is set -
// resets the three handler slots, checks a set of area/event conditions
// against the static table and finally copies the file pair and syncs the
// area ids.
void CfResBuffer::refreshMapAreaEvents() {
    CamEvtSearchStateVal(0);
    loadLayoutScales();
    if (gmGameFlags & 0x80000) {
CfRes_tryRefreshByBits(((u32)gmGlobalFlag44 << 10) | (((u32)gmGlobalFlag42 << 20) | 0x98000000), 4);
        pushRec(0x1b, 0,
                      ((u32)gmGlobalFlag44 << 10) | (((u32)gmGlobalFlag42 << 20) | 0x98000000), 0, 0);
    } else {
CfRes_tryRefreshByBits(((u32)gmGlobalFlag44 << 10) | (((u32)gmGlobalFlag42 << 20) | 0x98000000), 5);
    }
    if (!(gmPauseFlags & 0x2000000)) {
        cf::CfScript_FlagSlot0();
        pushRec(6, 2, 0, 0, 0);
        pushRec(0x19, 0, 0, 0, 0);
        pushRec(0x1a, 0, 0, 0, 0);
        if (CtrlRemote_TouchBitByArg(0x3520) != 0) {
            gmPauseFlags |= 0x2;
        } else if (gmPauseFlags & 0x8000) {
            // Retail reloads the flag word for the mask store (test read it
            // moments earlier); volatile keeps MWCC from CSE-eliminating the
            // second read (same pattern as CfResPcImpl_handleFileEventLoad).
            *(volatile u32*)&gmPauseFlags |= 0x2;
        } else if (cf::CfGameManager::getQueuedFileEventCount() == 0x11 &&
                   gmGlobalFlag42 == 2 && gmGlobalFlag44 == 1 &&
                   CtrlRemote_TouchBitByArg(0x1e85) == 0) {
            gmPauseFlags |= 0x2;
        } else if (cf::CfGameManager::getQueuedFileEventCount() == 0x53 &&
                   gmGlobalFlag42 == 4 && gmGlobalFlag44 == 1 &&
                   ((gmGameFlags & 0x100000) | (gmGameFlags & 0x200)) == 0) {
            gmPauseFlags |= 0x2;
        }
        cf::CfResPcAreaEntry* entry = sMapAreaEventTable;
        for (u32 i = 0; i < 8; i++, entry++) {
            if (cf::CfGameManager::getQueuedFileEventCount() == entry->field_00 &&
                entry->field_04 == gmGlobalFlag42 &&
                entry->field_06 == gmGlobalFlag44 &&
                ((gmGameFlags & 0x100000) | (gmGameFlags & 0x200)) == 0) {
                gmPauseFlags |= 0x2;
                break;
            }
        }
    }
    gmGameFlags |= 0x800;
    CfTFile_CopyPayload(mManager->mFiles[2], mManager->mFiles[0]);
    if (((gmGameFlags & 0x100000) | (gmGameFlags & 0x200)) == 0) {
        updateReloadTypeState(gmGlobalFlag42, gmGlobalFlag44);
    }
    if (!(gmPauseFlags & 0x2000000)) {
        scanTboxByXY();
    }
}

int CfResBuffer::gate8000Fwd(u16 p1, u32 p2, u32* p3, u32 p4) {
    if (gmGameFlags & 0x8000) {
        pushBackwards(0x23, p1, p2, p3, p4);
    }
    return 1;
}

int CfResBuffer::recoverFwd24(u16 p1, u32 p2, u32* p3, u32 p4) {
    if (scanBattleObjects() != 0) {
        gmPauseFlags &= ~0x20;
        cf::CfGameManager::recoverFieldState(true);
    } else {
        pushBackwards(0x24, p1, p2, p3, p4);
    }
    return 1;
}

int CfResBuffer::clearOrFwd25(u16 p1, u32 p2, u32* p3, u32 p4) {
    // Clear the event-pending flag when an event is already active/disabled
    // (busy manager, bit9 latching, or bit7 set); otherwise forward the request.
    if (cf::CfGameManager::isSceneReadyForInput() != 0 ||
        (gmGameFlags & 0x400000) ||
        (gmPauseFlags & 0x1000000)) {
        gmGameFlags &= ~0x2000;
    } else {
        pushBackwards(0x25, p1, p2, p3, p4);
    }
    return 1;
}

// Party-rebuild event: reposition/notify all players from the shared offset
// table, refresh the nine party slots, then raise the rebuild task events.
int CfResBuffer::partyRebuild(u16 p1, u32 p2, u32* p3, u32 p4) {
    // Selector byte defaults to 0 and is only loaded when bit20 is set.
    u32 selectId = 0;
    if (gmGameFlags & 0x100000) {
        selectId = gNandTeardownByte;
    }
    cf::CfObjectMove* found = cf::CfGameManager::func_8007FF6C(
        gmInitArg, &mManager->mWarpPos, selectId, mManager->mWarpYaw);
    if (gmGameFlags & 0x100000) {
        // Fixed setup: force players into/out of "command" mode (bit 4 at
        // +0x68), then move each by an offset vector before the notify calls.
        float* base = reinterpret_cast<float*>(NandPartySnap());
        u8 tag = gNandTeardownByte;
        float ox = 0.0f;
        float oy = 0.01f;
        // Scratch buffers: component-wise sum of the fixed offset vector
        // {ox, oy, ox} and the per-player base entry (MWCC vectorizes the
        // summation with paired singles). Declared pos-first to match
        // retail's stack slot assignment (pos@8, offset@0x14, sum@0x20).
        float pos[3];
        float offset[3];
        float sum[3];
        const float* pOff = offset;
        float* pSum = sum;
        float* pPos = pos;
        for (int i = 0; i < 3; i++) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
            if (player != 0) {
                if (tag != 0) player->mFlags68 |= 0x10;
                else player->mFlags68 &= ~0x10;
                float* src = &base[i * 4];
                offset[0] = ox;
                offset[1] = oy;
                offset[2] = ox;
                for (int j = 0; j < 3; j++) {
                    pSum[j] = pOff[j] + src[j];
                }
                pPos[0] = pSum[0];
                pPos[1] = pSum[1];
                pPos[2] = pSum[2];
                static_cast<cf::CfObject*>(player)->CfObject_syncMoveTarget(reinterpret_cast<const ml::CVec3*>(pPos));
                player->CfObject_applyMoveYaw(src[3]);
            }
        }
    }

    // Refresh every occupied party slot: resolve its character data, reset
    // the two display sub-object modes (+0x17C slots 0xA4/0xA8) and sync.
    int* slotList = CtrlObjectParam_GetSlotTableBase()->ids.arr1;
    for (int i = 0; i < 9; i++) {
        u32 entry = slotList[i];
        if (entry == 0) continue;
        cf::CtrlObjectParamEntry* data = CtrlObjectParam_GetCharEntry((u16)entry);
        data->recollectArtsRows();
        data->mParam.CActorParam_resetArtsStatus(NULL);
        data->mParam.CActorParam_commitArtsStatus(1);
        data->syncParamFromActor();
    }

    if (found != 0) {
        pushBackwards(0xe, 1, 1, 0, 0);
        cf::CfGameManager::assignCameraTarget(found);
    }
    if (gmGameFlags & 0x80000) {
        // Mark all players as needing a full status refresh (bit 28 at +0x68).
        for (int i = 0; i < 3; i++) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
            if (player == 0) continue;
            player->mFlags68 |= 0x10000000;
        }
    }
    return 0;
}

int CfResBuffer::lookupResKeys(u16, u32 p2, u32* p3, u32) {
    cf::CfGameManager::lookupResourceByKeys(p2, *p3, 0);
    return 0;
}

int CfResBuffer::partyMove(u16 a, u32 b, u32* c, u32 d) {
    // The manager pointer is intentionally re-read from this (+0x408) at every
    // use site; retail reloads it each time rather than caching it in one
    // register, which is what fixes the callee-saved register allocation.
    if (mManager->unk94[0] != 0) {
        CtrlObjectParam_GetSlotTableBase();
        if (gmGameFlags & 0x100000) {
            // Fixed setup: force players 0..2 into-or-out-of "command" mode
            // (bit 4 at +0x68) and move them by an offset vector before the
            // per-player notify calls. Declaration order mirrors retail's
            // stack window: pos@0x8, offset@0x14, sum@0x20.
            float* base = reinterpret_cast<float*>(NandPartySnap());
            u8 tag = gNandTeardownByte;
            float ox = 0.0f;
            float oy = 0.01f;
            float pos[3];
            float offset[3];
            float sum[3];
            // Loop-invariant scratch pointers: these compile to retail's
            // pre-loop addi rD,sp,imm materialization (pos@0x8, offset@0x14,
            // sum@0x20).
            float* pPos = pos;
            float* pOff = offset;
            float* pSum = sum;
            int byteOfs = 0;
            for (int i = 0; i < 3; i++) {
                cf::CfObjectMove* p = cf::CfGameManager::getPlayer(i);
                if (p != 0) {
                    if (tag != 0) p->mFlags68 |= 0x10;
                    else p->mFlags68 &= ~0x10;
                    const float* src = &base[i * 4];
                    offset[0] = ox;
                    offset[1] = oy;
                    offset[2] = ox;
                    // Component-wise sum of the fixed offset vector and the
                    // per-player base row (retail vectorizes with paired singles).
                    pSum[0] = pOff[0] + src[0];
                    pSum[1] = pOff[1] + src[1];
                    pSum[2] = pOff[2] + src[2];
                    pPos[0] = pSum[0];
                    pPos[1] = pSum[1];
                    pPos[2] = pSum[2];
                    static_cast<cf::CfObject*>(p)->CfObject_syncMoveTarget(reinterpret_cast<const ml::CVec3*>(pPos));
                    p->CfObject_applyMoveYaw(src[3]);
                }
                byteOfs += 0x10;
            }
        } else {
            // Alternate path: only players 1..2, gated on the busy flag.
            // Scratch matches retail's sp+0x2c..0x38 window (vec3 + pad).
            float stk[4];
            for (int i = 1; i < 3; i++) {
                cf::CfObjectMove* p = mManager->unk94[i];
                if (p != 0) {
                    cf::CfGameManager::func_8008064C(mManager->unk94[0], i, stk);
                    if (!(gmPauseFlags & 0x100)) {
                        static_cast<cf::CfObject*>(p)->CfObject_syncMoveTarget(reinterpret_cast<const ml::CVec3*>(stk));
                        float ccRet90940 = mManager->unk94[0]->CfObject_getMoveHeadAngle();
                        p->CfObject_setMoveYaw(ccRet90940);
                    }
                }
            }
        }
    }

    cf::CfObjectMove* e0 = mManager->unk94[0];
    if (e0 != 0 && e0->CfObject_isMoveActiveNow() == 0) {
        pushBackwards(4, a, b, c, d);
        return 1;
    }

    if (gmGameFlags & 0x200) {
        gmTimerCounter = 0;
        gmGameFlags = (gmGameFlags & ~0x200) | 0x8;
    }
    if (gmGameFlags & 0x400000) {
        // rlwinm 19,17 clears BOTH bits 0x2000 and 0x1000.
        gmGameFlags &= ~0x3000;
    } else {
        if (b == 0) pushRec(0x25, 0, 0, 0, 0);
    }
    if (gmGameFlags & 0x100000) {
        pushBackwards(0x24, 0, 0, 0, 0);
        pushBackwards(6, 2, 0, 0, 0);
        pushRec(0x1f, 0, 0, 0, 0);
    }
    gmGameFlags = (gmGameFlags & 0xffefbfff) | 0x80;
    gmPauseFlags &= ~0x200;
    CfRes_tryRefreshSlot298(0x35300001, 5);
    pushRec(6, 0xf, 0, 0, 0);
    pushBackwards(0xf, 0, 0, 0, 0);
    cf::CfGameManager::stubEmptyC(1);
    return 0;
}

int CfResBuffer::call82C48(u16, u32, u32*, u32) {
    cf::CfGameManager::setFieldLeader(mManager->unk94[0]);
    return 0;
}

int CfResBuffer::stub0060(u16, u32, u32*, u32) { return 0; }

int CfResBuffer::stub0068(u16, u32, u32*, u32) { return 0; }

int CfResBuffer::fwdCmd6(u16 p1, u32 p2, u32* p3, u32 p4) {
    int r = 0;
    if (p1 != 0) {
        pushBackwards(6, (u16)(p1 - 1), p2, p3, p4);
        r = 1;
    }
    return r;
}

int CfResBuffer::refreshUI(u16 a, u32 b, u32*, u32) {
    if (a != 0) {
        UIBattleMarkFlags82();
    }
    if (b != 0) {
        CUICfManager_createQueuedMenus();
        CUICfManager_prepareMenus();
    }
    return 0;
}

int CfResBuffer::fwd1FOrFlush(u16 p1, u32 p2, u32* p3, u32 p4) {
    int r = 0;
    if (UIBattleGetFlagE8() != 0) {
        UIBattleReleaseAll();
    } else {
        pushBackwards(0x1f, p1, p2, p3, p4);
        r = 1;
    }
    return r;
}

int CfResBuffer::call86778(u16, u32, u32*, u32) {
    mManager->spawnLandmarkColliders();
    return 0;
}

// Colour-unpack helper: convert the four bytes of `color` to normalized
// floats (byte * scale) and hand them to the scene vec4 setter when bit 7 of
// the mode word is clear. Retail leaves arg2 (r4) unset at the call site, so
// the local is intentionally uninitialized.
int CfResBuffer::fadeColor(u16 p1, u32 color, u32*, u32) {
    u8* c = reinterpret_cast<u8*>(&color);
    // Colour-unpack scale (1/255).
    float scale = 0.003921569f;
    float cr = c[0] * scale;
    float cg = c[1] * scale;
    float cb = c[2] * scale;
    float ca = c[3] * scale;
    if (!(gmPauseFlags & 0x1000000)) {
        // Retail leaves arg2 (r4) unconsumed here; forwarding the untouched
        // p1 parameter keeps r4 untouched too.
        ml::CCol4 v(cr, cg, cb, ca);
        (reinterpret_cast<CScnNw4r*>(gmScene))->startFade((int)p1, v);
    }
    return 0;
}

int CfResBuffer::callC0094(u16 b, u32, u32*, u32) { CfSoundMan_StopAllModes(b); return 0; }

int CfResBuffer::stub027C(u16, u32, u32*, u32) { return 0; }

int CfResBuffer::setFlag8(u16, u32, u32*, u32) {
    gmGameFlags |= 8;
    return 0;
}

// Menu-open request dispatcher: forward cmd 0x12 to the task queue unless the
// manager is locked (sentinel id -1 at +0x88, or busy per isFadeIdle), in
// which case abort: clear the pending-event bit, reset the scene state and
// disable the menu input path.
int CfResBuffer::openMenu12(u16 p1, u32 p2, u32* p3, u32 p4) {
    cf::CfGameManager* mgr = mManager;
    if (mgr->field_0x88 != -1 && cf::CfGameManager::isFadeIdle() == 0) {
        pushBackwards(0x12, p1, p2, p3, p4);
        return 1;
    }
    gmGameFlags &= ~0x100;
    cf::CfGameManager::func_80085FB8(0);
    cf::CfScript_ClearReq2();
    setMonoFlag(0);
    return 0;
}

int CfResBuffer::fwd13OrClear(u16 p1, u32 p2, u32* p3, u32 p4) {
    int r = 0;
    if (p1 != 0) {
        pushBackwards(0x13, (u16)(p1 - 1), p2, p3, p4);
        r = 1;
    } else {
        gmPauseFlags &= ~1;
    }
    return r;
}

int CfResBuffer::fwd16IfItem(u16 p1, u32 p2, u32* p3, u32 p4) {
    int r = 0;
    if ((u32)(u16)p2 + 0x10000 != 0xffff && CCharVoiceMan_IsNodeActive((u16)p2)) {
        pushBackwards(0x16, p1, p2, p3, p4);
        r = 1;
    }
    return r;
}

int CfResBuffer::setPAnimMode(u16 p1, u32, u32*, u32) {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player != 0) {
        player->setAnimModeArgs((int)p1, 0, 0, 1);
    }
    return 0;
}

int CfResBuffer::fwd18IfCam(u16 p1, u32 p2, u32* p3, u32 p4) {
    if (cf::CfGameManager::isFadeIdle() == 0) {
        pushBackwards(0x18, p1, p2, p3, p4);
        return 1;
    }
    return 0;
}

int CfResBuffer::fadeSetup(u16, u32, u32*, u32) {
    // If the colour-fade is already active (bit30 of lbl28), just clear it.
    // Otherwise set up an all-zero colour mix and dispatch a full-colour
    // request event when the colour-change latch (bit12) is set.
    // Bit 1 (0x2): colour-fade-active latch.
    if (!(gmPauseFlags & 0x2)) {
        float f = 0.0f;
        ml::CCol4 v;
        v.r = f;
        v.g = f;
        v.b = f;
        v.a = f;
        cf::CfGameManager::func_8008566C(0x1e, &v, 1);
        if (gmGameFlags & 0x80000) {
            pushRec(0x1c, 0x28, 0, 0, 0);
        }
    } else {
        // Volatile view forces retail's fresh reload of the flag word here
        // (MWCC would otherwise CSE it with the test above).
        gmPauseFlags = *(volatile u32*)&gmPauseFlags & ~0x2;
    }
    cf::CfGameManager::cleanupMapEffects();
    return 0;
}

// Party-menu event dispatcher: cmd 0 resets every player's tint flag and
// closes the party gauges; cmd 0x19 re-triggers the first-player colour flash
// via triggerPlayerEffects; any other cmd forwards (cmd-1) to the task queue.
// Retail keeps the (redundant-looking) per-player cmd==0 re-test inside the
// loop, so it is written out explicitly here.
int CfResBuffer::partyMenuDisp(u16 cmd, u32 a2, u32* a3, u32 a4) {
    int result = 0;
    if (cmd != 0) {
        if (cmd == 0x19) {
            cf::CfGameManager::triggerPlayerEffects(gmFlagPairs48[1],
                                                  gmFlagPairs4C[1],
                                                  10.0f);
        }
        pushBackwards(0x1c, (u16)(cmd - 1), a2, a3, a4);
        result = 1;
    } else {
        for (int i = 0; i < 3; i++) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
            if (player != 0 && cmd == 0) {
                // Clear the tint-request bit (bit 3 from MSB) then run the
                // +0x168 virtual tint setter and the gauge reset helper.
                player->mFlags68 &= ~0x10000000;
                player->CfObject_syncModelRate(1.0f);
                player->setMoveSpeedGated(10.0f);
            }
        }
        pushRec(6, 0x1e, 0, 0, 0);
        pushRec(0x1d, 0, 0, 0, 0);
    }
    return result;
}

int CfResBuffer::fwd1EIfBusy(u16 p1, u32 p2, u32* p3, u32 p4) {
    int r = 0;
    if (NandQueueBusy() != 0) {
        pushBackwards(0x1e, p1, p2, p3, p4);
        r = 1;
    }
    return r;
}

int CfResBuffer::clear80000(u16, u32, u32*, u32) {
    gmGameFlags &= ~0x80000;
    return 0;
}

int CfResBuffer::flushUI(u16, u32, u32*, u32) {
    UIBattleMarkFlags82();
    CUICfManager_createQueuedMenus();
    CUICfManager_prepareMenus();
    return 0;
}

int CfResBuffer::cond338C8(u16, u32, u32*, u32) {
    if (MiniMapHasGlobalData() == 0) {
        CUICfManager_createQueuedMenus();
    }
    return 0;
}

int CfResBuffer::fwd1BIfLocal(u16 p1, u32 p2, u32* p3, u32 p4) {
    int r = 0;
    if (p2 != 0 && CfRes_lookupLocalIndex(p2) == 0) {
        pushBackwards(0x1b, p1, p2, p3, p4);
        r = 1;
    }
    return r;
}

int CfResBuffer::fadeClear(u16, u32, u32*, u32) {
    if (!(gmGameFlags & 0x400000)) {
        float f = 0.0f;
        ml::CCol4 v;
        v.r = f;
        v.g = f;
        v.b = f;
        v.a = f;
        cf::CfGameManager::func_8008566C(0x1e, &v, 0);
        cf::CfGameManager::cleanupMapEffects();
    }
    CtrlWork::setDisabled(0);
    return 0;
}

int CfResBuffer::resolveSlot1E4(u16 arg1, u32 arg2, u32*, u32) {
    cf::CtrlObjectParamWork* work = CtrlRemote_GetFileEventIds();
    func_8009EB2C((arg2 >> 20) & 0x7f, (arg2 >> 10) & 0x3ff, mManager->mScriptName.c_str());
    if (CfRes_tryResolveSlot1E4(work->copy.ids.field_02, work->copy.ids.field_00, 3) == 0) {
        markKey(0x28);
    }
    return 0;
}

int CfResBuffer::fwd28IfClear(u16 p1, u32 p2, u32* p3, u32 p4) {
    int r = 0;
    if (!(gmPauseFlags & 0x2000)) {
        pushBackwards(0x28, p1, p2, p3, p4);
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
        &CfResBuffer::isLoadReady,
        &CfResBuffer::loadFileEventTable,
        &CfResBuffer::loadPlayerOrEvent2,
        &CfResBuffer::lookupResKeys,
        &CfResBuffer::partyMove,
        &CfResBuffer::call82C48,
        &CfResBuffer::fwdCmd6,
        &CfResBuffer::stub0068,
        &CfResBuffer::loadFileEventArchive,
        &CfResBuffer::handleFileEventLoad,
        &CfResBuffer::dispatchSlotCleanup,
        &CfResBuffer::reloadMapSection,
        &CfResBuffer::partyRebuild,
        &CfResBuffer::stub0060,
        &CfResBuffer::refreshUI,
        &CfResBuffer::call86778,
        &CfResBuffer::fadeColor,
        &CfResBuffer::stub027C,
        &CfResBuffer::openMenu12,
        &CfResBuffer::fwd13OrClear,
        &CfResBuffer::setFlag8,
        &CfResBuffer::handleMapChangeEvent,
        &CfResBuffer::fwd16IfItem,
        &CfResBuffer::setPAnimMode,
        &CfResBuffer::fwd18IfCam,
        &CfResBuffer::fadeSetup,
        &CfResBuffer::flushUI,
        &CfResBuffer::fwd1BIfLocal,
        &CfResBuffer::partyMenuDisp,
        &CfResBuffer::clear80000,
        &CfResBuffer::fwd1EIfBusy,
        &CfResBuffer::fwd1FOrFlush,
        &CfResBuffer::cond338C8,
        &CfResBuffer::callC0094,
        &CfResBuffer::fadeClear,
        &CfResBuffer::gate8000Fwd,
        &CfResBuffer::recoverFwd24,
        &CfResBuffer::clearOrFwd25,
        &CfResBuffer::requestResourceLoad,
        &CfResBuffer::resolveSlot1E4,
        &CfResBuffer::fwd28IfClear,
    };
    *outFlag = 0;
    if (!(gmPauseFlags & 0x10000) && cf::CfGameManager::isSceneLoading()) {
        return field_404 == 0;
    }
    u32 rec[2];
    u32 data[0x20];
    while (field_404 != 0) {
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
    return field_404 == 0;
}

// The chain-target gates and this getter share the 2.5f threshold.
// Flat retail name: CtrlAct.cpp declares it as `extern "C" f32 CfCmd_GetThreshold()`.
float CfCmd_GetThreshold() { return 2.5f; }

// Battle-target search used by the party menu: validates the queried actor
// against a long chain of state gates, then sweeps the enum-list of nearby
// actors (tracking distance to each candidate), and finally runs a
// mode-specific selection pass over the closest candidates.
extern "C" int CfCmd_PickChain(CfChainPickResult* result, cf::CfObjectActor* actor, u32 mode,
                               cf::CfObjectActor* filter) {
    result->mResult = 0;
    result->mVisionPick = 0;
    result->mTarget = NULL;

    if (actor->hasActorStatus(0x802)) return 0;
    if (actor->hasActorStatus(1)) return 0;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000)) return 0;
    bool remoteIdle = CtrlRemote_TouchBitByArg(0x335f) == 0;
    if (remoteIdle) return 0;
    if (GetZealObjPtr() != 0) return 0;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000)) return 0;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000)) return 0;
    if (actor->hasActorStatus(0x1f)) return 0;
    if (actor->hasActorStatus(0x1000)) return 0;
    if (actor->hasActorStatus(0x806)) return 0;
    if (cf::CBattleManager::getInstance()->mChain.mHead.field_2 != 0) return 0;
    if (cf::CBattleManager::getInstance()->unk20C8.field_0 != 0) return 0;

    // If an anim target is attached its counter must be running.
    if (actor->mTarget[0] != NULL && actor->mTarget[0]->field374 == 0) {
        return 0;
    }
    if (actor->CActorParam_isBattleLocked() != 0) {
        return 0;
    }

    // None of the busy/exclusion statuses may be active; status 0xB must be.
    if (actor->CBattleState_isStatusActive(0x9) != 0 ||
        actor->CBattleState_isStatusActive(0xf) != 0 ||
        actor->CBattleState_isStatusActive(0x10) != 0 ||
        actor->CBattleState_isStatusActive(0xa) != 0 ||
        actor->CBattleState_isStatusActive(0xb) == 0) {
        return 0;
    }
    // None of the event-lockout statuses may be active either.
    if (actor->CBattleState_isStatusActive(0xeb) != 0 ||
        actor->CBattleState_isStatusActive(0xf0) != 0 ||
        actor->CBattleState_isStatusActive(0xf1) != 0 ||
        actor->CBattleState_isStatusActive(0xf8) != 0 ||
        actor->hasActorStatus(0xa) ||
        actor->hasActorStatus(0xb) ||
        actor->hasActorStatus(0x1a)) {
        return 0;
    }
    if (actor->mTarget[0]->getAnimModelId() == 0x31) return 0;

    if (actor->CActorParam_getSecondGauge() == actor->CActorParam_getSecondGaugeMax()) return 0;

    // While in data state 5 the arts gauge must stay below the cap.
    if (actor->getDataIndex() == 5 && actor->CActorParam_getArtsGauge() >= 100.0f) {
        return 0;
    }

    result->mVisionPick = 0;
    CfEnumListHolder holder(0x20, 0);

    cf::CfObjectActor* cands[2] = {NULL, NULL};
    float dists[2] = {0.0f, 0.0f};

    // Candidate sweep: every other actor in the list, with its distance to
    // the queried actor (minus the candidate's collision radius).
    int count = 0;
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        if (static_cast<cf::CfObjectMove*>(actor) == holder.get()->getObjectAt(i)) continue;
        cands[count] = static_cast<cf::CfObjectActor*>(
            static_cast<cf::CfObjectMove*>(holder.get()->getObjectAt(i)));
        const ml::CVec3* posA = actor->CfObject_getPosVector();
        ml::CVec3 diff = *cands[count]->CfObject_getPosVector() - *posA;
        dists[count] = PSVECMag((Vec*)&diff) - cands[count]->mColi.mExtent.x;
        count++;
    }
    // Move the nearer of the first two candidates into slot 0.
    if (cands[1] != NULL && dists[0] > dists[1]) {
        float td = dists[0];
        cf::CfObjectActor* tp = cands[0];
        dists[0] = dists[1];
        cands[0] = cands[1];
        dists[1] = td;
        cands[1] = tp;
    }

    if (mode <= 1) {
        // Mode 0/1: nearest battle-locked candidate on the chain anim with
        // a full party gauge.
        for (int k = 0; k < count; k++) {
            cf::CfObjectActor* cand = cands[k];
            if (cand->CActorParam_isBattleLocked() != 0 &&
                cand->CfObject_queryTargetState() != 0 &&
                cand->mTarget[0]->getAnimModelId() == 5 &&
                !cand->hasActorStatus(0x1d) &&
                cf::CBattleManager::getInstance()->unk194.gaugeValue >= 100 &&
                !(dists[k] > CfCmd_GetThreshold()) &&
                (filter == NULL || filter == cand)) {
                result->mTarget = cand;
                result->mResult = 1;
                return 1;
            }
        }
    }
    if (mode == 0 || mode == 2) {
        // Mode 0/2: nearest candidate carrying one of the support statuses.
        for (int k = 0; k < count; k++) {
            cf::CfObjectActor* cand = cands[k];
            if (cand->CActorParam_isBattleLocked() == 0 &&
                (cand->CBattleState_isStatusActive(0xf) != 0 ||
                 cand->CBattleState_isStatusActive(0x9) != 0 ||
                 cand->CBattleState_isStatusActive(0xb) != 0) &&
                !(dists[k] > CfCmd_GetThreshold()) &&
                (filter == NULL || filter == cand)) {
                result->mTarget = cand;
                result->mResult = 2;
                return 2;
            }
        }
    }
    if (mode == 0 || mode == 3) {
        // Mode 0/3: nearest candidate with the chain-attack status ready.
        for (int k = 0; k < count; k++) {
            cf::CfObjectActor* cand = cands[k];
            if (cand->CActorParam_isBattleLocked() == 0 &&
                cand->CBattleState_isStatusActive(0x10) != 0 &&
                !cand->hasActorStatus(0x16) &&
                !(dists[k] > CfCmd_GetThreshold()) &&
                (filter == NULL || filter == cand)) {
                result->mTarget = cand;
                result->mResult = 3;
                return 3;
            }
        }
    }
    if (mode == 0 || mode == 4) {
        // Mode 0/4: vision pick, gated on a free vision object, a full
        // party gauge and the vision state machine polling its slots.
        cf::CVision* vision = &cf::CBattleManager::getInstance()->mVision;
        int ready = 0;
        int armed = 0;
        int vacant = 0;
        if (cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj() != NULL &&
            vision->field_261A4 == 0) {
            vacant = 1;
        }
        if (vacant && cf::CBattleManager::getInstance()->unk194.gaugeValue >= 100) {
            armed = 1;
        }
        if (armed && cf::CBattleManager::isVisionState(&cf::CVision::pollVisionSlots)) {
            ready = 1;
        }
        if (ready) {
            if (count == 0) {
                result->mResult = 0;
                return 0;
            }
            for (int k = 0; k < count; k++) {
                cf::CfObjectActor* cand = cands[k];
                if (cand->CActorParam_isBattleLocked() == 0 &&
                    !(dists[k] > CfCmd_GetThreshold()) &&
                    !cand->ring.testFlag(0x10) &&
                    cf::CBattleManager::getInstance()->unk20C8.Tmr_StartUsable(cand) != 0) {
                    result->mTarget = cand;
                    result->mVisionPick = 1;
                    result->mResult = 4;
                    return 4;
                }
            }
        }
    }
    if (mode == 0 || mode == 7) {
        // Mode 0/7: nearest candidate available for a top-up action.
        for (int k = 0; k < count; k++) {
            cf::CfObjectActor* cand = cands[k];
            if (cand->CActorParam_isBattleLocked() == 0 &&
                !cand->hasActorStatus(0x1d) &&
                cand->CActorParam_getStatusCount() < 2 &&
                !(dists[k] > CfCmd_GetThreshold())) {
                result->mTarget = cand;
                result->mResult = 7;
                return 7;
            }
        }
    }

    return result->mResult;
}
