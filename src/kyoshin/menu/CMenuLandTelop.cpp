
// kyoshin/menu/CMenuLandTelop - land-telop (area-name popup) screen process.
//
// Matching session: Term / cbRenderBefore / consumeTelopEntry / CMenuLandTelop::create /
// constructor.

#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_8025FB10.hpp"

#include "kyoshin/menu/CMenuLandTelop.hpp"
#include "kyoshin/menu/CMenuGetItem.hpp"
#include "kyoshin/code_80135FDC.hpp"

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceFont.hpp"  // IDeviceFontInfo::getFont (+0x24)
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <nw4r/lyt.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include <revolution/gx/GXPixel.h>

CMenuLandTelop* CMenuLandTelop::sInstance;

#include <new>
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/menu/CMenuBattlePlayerState.hpp"
#include "kyoshin/menu/CMenuPTChangeNotice.hpp"
#include "kyoshin/menu/CMenuQstCnt.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"

// cf::CBattleManager::getInstance() - declared in CMenuLandTelop.hpp
// (extern "C" so the pre-mangled retail symbol is emitted verbatim).

CMenuLandTelop::CMenuLandTelop(CScn* scene, u16 opt, u8 param)
    : mScene(scene), mAnimTransform(0), mLandmarkId(opt), mTelopMode(param), mState(0),
      mStateTimer(0.0f), mGetItemActive(0), mBannerBlocked(0), mBannerBlockTimer(0.0f), mQstCntActive(0) {}

CMenuLandTelop::~CMenuLandTelop() {}

void CMenuLandTelop::Init() {
    buildTelopLayout();
    mQstCntActive = CMenuQstCnt::isCreated();
    mField67 = 0;
    mScene->addRenderCB(this, 0xa, 0);
}

void CMenuLandTelop::Term() {
    CDeviceVI::waitForDrawDone();
    // Retail guards a dead null-check on this before picking the +0x70
    // IScnRender subobject (same shape as Init / CMenuQstCnt::Term).
    mScene->removeRenderCB(this);
    // Release the layout (deleting-dtor dispatch at vtable slot +8). The
    // extra inner null-check is the D2-inlined-into-D1 artifact; mLayout is
    // cleared regardless.
    if (mLayout) {
        delete mLayout;
        mLayout = 0;
    }
    mMemRegion.deleteRegion();
    CMenuLandTelop::sInstance = 0;
}

// Per-frame update: gate on pause/menu states, run the entry-banner timer
// (mBannerBlocked/mBannerBlockTimer), drive the show/animate/hide state machine in mState
// and play the area-entry cue. The tail Animate() call runs for every
// non-early-exit path (including unknown state values).
void CMenuLandTelop::Move() {
    CTaskGame::getInstance();
    // Single short-circuit OR so MWCC emits: func test -> bne exit;
    // bit test -> beq continue / b exit (cbRenderBefore shape).
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x00200000)) return;
    if (IsMenuState621F0() == 0) return;
    if (gmGameFlags & 0xBFE40000u) return;

    switch (mTelopMode) {
    case TELOP_MODE_SYSWIN: {
        // Any blocking screen active: park the banner timer and leave.
        int blocked;
        if (cf::CfGameManager::isSceneLoading()) {
            blocked = 1;
        } else if (CMenuPTChangeNotice::isCreated()) {
            blocked = 1;
        } else if (CMenuTutorial::isCreated()) {
            blocked = 1;
        } else if (GetItemMulti_IsActiveFlag()) {
            blocked = 1;
        } else if (hasQuestWindow()) {
            blocked = 1;
        } else {
            blocked = SysWinGetSingleton() != 0;
        }
        if (blocked) {
            mBannerBlocked = 1;
            mBannerBlockTimer = 0.0f;
            return;
        }
        if (mBannerBlocked != 0) {
            // Banner visible: run its hold timer, then hide it again.
            mBannerBlockTimer += 1.0f;
            if (mBannerBlockTimer > 3.0f) {
                mBannerBlocked = 0;
                mBannerBlockTimer = 0.0f;
            }
            return;
        }

        switch (mState) {
        case 0: {
            if (BpsStateSingletonToInt() == 0) return;
            if (mQstCntActive != 0) {
                mQstCntActive = CMenuQstCnt::isCreated();
                if (mQstCntActive != 0) return;
            }

            int msgId = BdatGetU16ByTableKey("landmarklist",
                                      "getEXP", mLandmarkId);
            u8 kind = BdatGetU8ByTableKey("landmarklist",
                                    "category", mLandmarkId);
            if (msgId != 0) {
                u16 col0 = BdatGetU16ByTableKey("landmarklist",
                                         "getAP", mLandmarkId);
                u16 col1 = BdatGetU16ByTableKey("landmarklist",
                                         "getPP", mLandmarkId);
                if (kind == 1) msgId = msgId * 10;

                // Per-landmark completion: scale the message id by the entry's
                // weight (bdat column 0x8a, default 100) into a frame count,
                // then report it per registered land.
                for (int i = 1; i <= 8; i++) {
                    if (i == 3 &&
                        (u32)cf::CfGameManager::getQueuedFileEventCount() >= 0x1d)
                        continue;
                    if (cf::CfGameManager::isResourceFlagSet(i) == 0)
                        continue;

                    cf::CtrlObjectParamEntry* data = CtrlObjectParam_GetCharEntry((u16)i);
                    int weight = 100;
                    data->mStatusTable.ApplyBonusPercent(0x8a, weight);
                    s32 frames = (s32)(0.01f * (u32)(msgId * weight) +
                                       ((0.01f * (u32)(msgId * weight) > 0.0f) ? 0.5 : -0.5));
                    switch (kind) {
                    case 0:
                        data->applyArtsRankUp(frames, col0, col1);
                        break;
                    case 1:
                        data->applyArtsRankUp(frames, col0, col1);
                        break;
                    case 2:
                        data->applyArtsRankUp(frames, col0, col1);
                        break;
                    }
                }
            }

            // Area-entry cue; volume comes from the scene BGM level.
            switch (kind) {
            case 0:
                CTaskGame_openStream(0, "snd/adx/j04.adx", MenuSnd_GetMasterVol_95EC(),
                                     gmScene->getBaseHandle(), 2, 1, 0);
                break;
            case 1:
                CTaskGame_openStream(0, "snd/adx/j05.adx", MenuSnd_GetMasterVol_95EC(),
                                     gmScene->getBaseHandle(), 2, 1, 0x5a);
                break;
            case 2:
                CTaskGame_openStream(0, "snd/adx/j03.adx", 0.5f * MenuSnd_GetMasterVol_95EC(),
                                     gmScene->getBaseHandle(), 2, 1, 0);
                break;
            }
            mState = 3;
            break;
        }
        case 3:
            // Banner finished animating in: consume the next queued entry.
            if (advanceAnimTransform(mAnimTransform, 1.0f)) {
                if (consumeEntry() != 0) return;
                mField64 = 1;
            }
            break;
        }
        break;
    }
    case TELOP_MODE_SIDEINFO: {
        if (cf::CfGameManager::isSceneLoading()) return;
        switch (mState) {
        case 0:
            if (mGetItemActive != 0) {
                mGetItemActive = CMenuGetItem::isCreated();
                if (mGetItemActive != 0 && CMenuGetItem_GetField90() == 0) return;
            }
            playUISound(0x8b);
            mState = 1;
            break;
        case 1:
            if (advanceAnimTransform(mAnimTransform, 1.0f)) mState = 2;
            break;
        case 2:
            mStateTimer += 1.0f;
            if (mStateTimer >= 90.0f) mState = 3;
            break;
        case 3:
            if (AnimRewindFrame(mAnimTransform, 1.0f)) {
                if (consumeEntry() != 0) return;
                mField64 = 1;
            }
            break;
        }
        break;
    }
    }

    mLayout->Animate();
}

void CMenuLandTelop::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    // Single short-circuit OR so MWCC emits: func test -> bne exit;
    // bit test -> beq continue / b exit (CSystemWindow::Move shape).
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000)) return;
    if (IsMenuState621F0() == 0) return;
    if (gmGameFlags & 0xBFE40000u) return;
    if (cf::CfGameManager::isSceneLoading()) return;
    if (mBannerBlocked != 0) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

// Create the land-telop singleton under `parent`. While a battle is active
// (param == 1) the battle manager's battle list must be empty; if the
// singleton already exists, retargetLandTelop re-targets it instead. Returns the
// singleton (0 on failure).
CMenuLandTelop* CMenuLandTelop::create(CProcess* parent, CScn* scene, u16 opt,
                              u8 param) {
    if (param == 1) {
        if (cf::CBattleManager::getInstance()->mActorList1.size() != 0) return 0;
    }
    if (CMenuLandTelop::sInstance != 0) {
        CMenuLandTelop::sInstance->retarget(opt, param);
        return 0;
    }
    CMenuLandTelop::sInstance =
        new (CWorkThreadSystem::getWorkMem()) CMenuLandTelop(scene, opt, param);
    CMenuLandTelop::sInstance->Regist(parent, 0);
    return CMenuLandTelop::sInstance;
}

// Quest-log gating helper: true while the land-telop state flag at +0x8E
// of the global object is 1.
int CMenuLandTelop::isSideInfo() {
    CMenuLandTelop* p = sInstance;
    if (p != 0 && p->mTelopMode == CMenuLandTelop::TELOP_MODE_SIDEINFO) {
        return 1;
    }
    return 0;
}

// Quest-log gating helper: true while the land-telop state flag at +0x8E
// of the global object is 0.
int isLandTelopIdle() {
    CMenuLandTelop* p = CMenuLandTelop::sInstance;
    if (p != 0 && p->mTelopMode == CMenuLandTelop::TELOP_MODE_SYSWIN) {
        return 1;
    }
    return 0;
}

void requestLandTelop() {
    CMenuLandTelop* p = CMenuLandTelop::sInstance;
    if (p != 0) {
        p->mField64 = 1;
    }
}

int getLandTelopE0() {
    if (CMenuLandTelop::sInstance != 0) {
        return CMenuLandTelop::sInstance->mQstCntActive;
    }
    return 0;
}

// Queue another land telop on the live singleton. In battle (param == 1) a
// landmark that is already showing or queued is dropped. The queue is
// compacted (pending entries moved to the front) and the new entry appended
// when there is room.
void CMenuLandTelop::retarget(u16 opt, u8 param) {
    if (param == 1) {
        if (opt == mLandmarkId) return;
        for (u8 i = 0; i < 16; i++) {
            if (opt == mEntries[i].telopId) return;
        }
    }

    CLandTelopEntry pending[16];
    u8 count = 0;
    for (u8 i = 0; i < 16; i++) {
        CLandTelopEntry& e = mEntries[i];
        if (e.telopId != 0) {
            pending[count++] = e;
        }
    }
    if (count >= 16) return;

    for (u8 i = 0; i < 16; i++) {
        if (i >= count) {
            mEntries[i] = CLandTelopEntry();
        } else {
            mEntries[i] = pending[i];
        }
    }
    mEntries[count].telopId = opt;
    mEntries[count].mode = param;
    mEntries[count].mode = param;
    mEntries[count].mode = param;
}

// Scan the entry table for the first pending entry (nonzero telopId): move it to
// the display fields, reset the slot, then reset the layout/animation state
// and rebuild the screen via the Init helper. Returns 1 when an entry was
// consumed, 0 otherwise.
int CMenuLandTelop::consumeEntry() {
    int found = 0;
    for (u8 i = 0; i < 16; i++) {
        u16 v = mEntries[i].telopId;
        if (v != 0) {
            mLandmarkId = v;
            mTelopMode = mEntries[i].mode;
            mEntries[i].telopId = 0;
            mEntries[i].mode = 0;
            found = 1;
            break;
        }
    }
    if (found == 0) return 0;
    // Same delete shape as Term() (vtable-slot +8 dispatch + D2 artifact).
    if (mLayout) {
        delete mLayout;
        mLayout = 0;
    }
    f32 v = 0.0f;
    mAnimTransform = 0;
    UnkClass_8045F564* mem = &mMemRegion;
    mStateTimer = v;
    mem->deleteRegion();
    buildTelopLayout();
    return 1;
}

// Build/rebuild the land-telop layout: allocate the MEM2 scratch region,
// load the layout + animation for the configured screen variant (mTelopMode),
// wire up the message panes and font, then reset the anim frame.
void CMenuLandTelop::buildTelopLayout() {
    mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x3000,
                                  "CMenuLandTelop", 0);
    // Scratch-region guard: everything allocated below lives in the embedded
    // region and is released as a block by the destructor at scope exit.
    Class_8045F858 regionGuard(&mMemRegion);
    const char* head;
    const char* land;
    u8 category;

    mGetItemActive = CMenuGetItem::isCreated();
    mState = 0;

    switch (mTelopMode) {
    case CMenuLandTelop::TELOP_MODE_SYSWIN:
        buildLayout(&mLayout, CUICfManager_getArcResourceAccessor(),
                      "mf70_cf60_syswin11.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTransform, CUICfManager_getArcResourceAccessor(),
                      "mf70_cf60_syswin11_land_mes.brlan");

        // Retail re-derives the root pane inline for every lookup.
        mLayout->GetRootPane()
            ->FindPaneByName("nul_land00", true)
            ->SetVisible(false);
        mLayout->GetRootPane()
            ->FindPaneByName("nul_land01", true)
            ->SetVisible(false);
        mLayout->GetRootPane()
            ->FindPaneByName("nul_land02", true)
            ->SetVisible(false);

        category = BdatGetU8ByTableKey("landmarklist", "category", mLandmarkId);
        switch (category) {
        case 0:
            mLayout->GetRootPane()
                ->FindPaneByName("nul_land00", true)
                ->SetVisible(true);
            head = BdatTouchStringCell("MNU_update", "info", 4);
            LayoutSetTextBoxFmtValue(mLayout, "txt_head00", head, 0);
            land = BdatTouchStringCell("landmarklist", "name", mLandmarkId);
            LayoutSetTextBoxFmtValue(mLayout, "txt_land00", land, 0);
            break;
        case 1:
            mLayout->GetRootPane()
                ->FindPaneByName("nul_land01", true)
                ->SetVisible(true);
            head = BdatTouchStringCell("MNU_update", "info", 7);
            LayoutSetTextBoxFmtValue(mLayout, "txt_head01", head, 0);
            land = BdatTouchStringCell("landmarklist", "name", mLandmarkId);
            LayoutSetTextBoxFmtValue(mLayout, "txt_land01", land, 0);
            break;
        case 2:
            mLayout->GetRootPane()
                ->FindPaneByName("nul_land02", true)
                ->SetVisible(true);
            head = BdatTouchStringCell("MNU_update", "info", 8);
            LayoutSetTextBoxFmtValue(mLayout, "txt_head02", head, 0);
            land = BdatTouchStringCell("landmarklist", "name", mLandmarkId);
            LayoutSetTextBoxFmtValue(mLayout, "txt_land02", land, 0);
            break;
        }
        break;
    case CMenuLandTelop::TELOP_MODE_SIDEINFO:
        buildLayout(&mLayout, CUICfManager_getArcResourceAccessor(),
                      "mf70_cf51_sideinfo.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTransform, CUICfManager_getArcResourceAccessor(),
                      "mf70_cf51_sideinfo_in.brlan");

        mLayout->GetRootPane()
            ->FindPaneByName("pic_landmark", true)
            ->SetVisible(false);
        mLayout->GetRootPane()
            ->FindPaneByName("pic_secret", true)
            ->SetVisible(false);
        mLayout->GetRootPane()
            ->FindPaneByName("pic_area", true)
            ->SetVisible(false);
        mLayout->GetRootPane()
            ->FindPaneByName("txt_landmark", true)
            ->SetVisible(false);
        mLayout->GetRootPane()
            ->FindPaneByName("txt_area", true)
            ->SetVisible(false);

        category = BdatGetU8ByTableKey("landmarklist", "category", mLandmarkId);
        switch (category) {
        case 0:
            mLayout->GetRootPane()
                ->FindPaneByName("pic_landmark", true)
                ->SetVisible(true);
            mLayout->GetRootPane()
                ->FindPaneByName("txt_landmark", true)
                ->SetVisible(true);
            LayoutSetTextBoxFmtValue(
                mLayout, "txt_landmark",
                BdatTouchStringCell("landmarklist", "name",
                              mLandmarkId),
                0);
            break;
        case 1:
            mLayout->GetRootPane()
                ->FindPaneByName("pic_secret", true)
                ->SetVisible(true);
            mLayout->GetRootPane()
                ->FindPaneByName("txt_landmark", true)
                ->SetVisible(true);
            LayoutSetTextBoxFmtValue(
                mLayout, "txt_landmark",
                BdatTouchStringCell("landmarklist", "name",
                              mLandmarkId),
                0);
            break;
        case 2:
            mLayout->GetRootPane()
                ->FindPaneByName("pic_area", true)
                ->SetVisible(true);
            mLayout->GetRootPane()
                ->FindPaneByName("txt_area", true)
                ->SetVisible(true);
            LayoutSetTextBoxFmtValue(
                mLayout, "txt_area",
                BdatTouchStringCell("landmarklist", "name",
                              mLandmarkId),
                0);
            break;
        }
        break;
    }

    // Font handle dispatches through the owning IDeviceFontInfo::getFont
    // slot (+0x24); the import returns void* and is cast at the call site
    // (CEquipChange.cpp idiom).
    ApplyFontToTxtPanes(mLayout->GetRootPane(),
                   (const nw4r::ut::Font*)((u32)static_cast<IDeviceFontInfo*>(
                       CDeviceFont::getFontInfo(1))->getFont()));

    mAnimTransform->SetFrame(0.0f);
    mLayout->Animate();

    // Flush the scratch region (regionGuard's destructor frees it).
    mMemRegion.validateHeap();
}

