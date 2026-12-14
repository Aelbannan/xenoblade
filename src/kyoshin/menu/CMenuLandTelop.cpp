#define CTTASK_INLINE_DTOR
#define IWORK_EVENT_INLINE_DTOR
#define IUIWINDOW_INLINE_DTOR

// kyoshin/menu/CMenuLandTelop - land-telop (area-name popup) screen process.
//
// Matching session: Term / cbRenderBefore / consumeTelopEntry / createLandTelop /
// constructor.

#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_8025FB10.hpp"

#include "kyoshin/menu/CMenuLandTelop.hpp"
#include "kyoshin/code_80135FDC.hpp"

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceFont.hpp"  // IDeviceFontInfo::getFont (+0x24)
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <nw4r/lyt.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include <revolution/gx/GXPixel.h>

CMenuLandTelop* landTelopInstance;

#include <new>
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

// cf::CBattleManager::getInstance() - declared in CMenuLandTelop.hpp
// (extern "C" so the pre-mangled retail symbol is emitted verbatim).

CMenuLandTelop::CMenuLandTelop(CScn* scene, u16 opt, u8 param)
    : mScene(scene), mAnimTransform(0), mLandmarkId(opt), mTelopMode(param), mState(0),
      mStateTimer(0.0f), mGetItemActive(0), mBannerBlocked(0), mBannerBlockTimer(0.0f), mQstCntActive(0) {}

void CMenuLandTelop::Init() {
    buildTelopLayout(this);
    mQstCntActive = QstCnt_HasInstance_6B94();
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
    landTelopInstance = 0;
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
    case 0: {
        // Any blocking screen active: park the banner timer and leave.
        int blocked;
        if (cf::CfGameManager::isSceneLoading()) {
            blocked = 1;
        } else if (PTNotice_IsActive_3C10()) {
            blocked = 1;
        } else if (MenuTutorialIsCreated()) {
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
                mQstCntActive = QstCnt_HasInstance_6B94();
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
                    cf::CActorParamStatusTable* rec = &data->mStatusTable;
                    u32 weight = 100;
                    if (Counter_TestBit(rec, 0x8a) != 0) {
                        weight = IdTable_SumValues(rec, 0x8a) + 100;
                    }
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
            case 0: {
                u32 heap = gmScene->getBaseHandle();
                CTaskGame_openStream(0, "snd/adx/j04.adx", heap, 2, 1, 0,
                                     MenuSnd_GetMasterVol_95EC());
                break;
            }
            case 1: {
                u32 heap = gmScene->getBaseHandle();
                CTaskGame_openStream(0, "snd/adx/j05.adx", heap, 2, 1, 0x5a,
                                     MenuSnd_GetMasterVol_95EC());
                break;
            }
            case 2: {
                u32 heap = gmScene->getBaseHandle();
                CTaskGame_openStream(0, "snd/adx/j03.adx", heap, 2, 1, 0,
                                     0.5f * MenuSnd_GetMasterVol_95EC());
                break;
            }
            }
            mState = 3;
            break;
        }
        case 3:
            // Banner finished animating in: consume the next queued entry.
            if (advanceAnimTransform(mAnimTransform, 1.0f)) {
                if (consumeTelopEntry(this) != 0) return;
                mField64 = 1;
            }
            break;
        }
        break;
    }
    case 1: {
        if (cf::CfGameManager::isSceneLoading()) return;
        switch (mState) {
        case 0:
            if (mGetItemActive != 0) {
                mGetItemActive = CMenuGetItem_IsActive();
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
                if (consumeTelopEntry(this) != 0) return;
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
CMenuLandTelop* createLandTelop(CProcess* parent, CScn* scene, u16 opt,
                              u8 param) {
    if (param == 1) {
        CBattleListNode* p;
        s32 count;
        CBattleListNode* head =
            ((CBattleListHead*)cf::CBattleManager::getInstance())->list;
        count = 0;
        for (p = head->next; p != head; p = p->next) {
            count++;
        }
        if (count != 0) return 0;
    }
    if (landTelopInstance != 0) {
        retargetLandTelop(landTelopInstance, opt, param);
        return 0;
    }
    landTelopInstance =
        new (CWorkThreadSystem::getWorkMem()) CMenuLandTelop(scene, opt, param);
    landTelopInstance->Regist(parent, 0);
    return landTelopInstance;
}

// Quest-log gating helper: true while the land-telop state flag at +0x8E
// of the global object is 1.
int isLandTelopActive() {
    CMenuLandTelop* p = landTelopInstance;
    if (p != 0 && p->mTelopMode == 1) {
        return 1;
    }
    return 0;
}

// Quest-log gating helper: true while the land-telop state flag at +0x8E
// of the global object is 0.
int isLandTelopIdle() {
    CMenuLandTelop* p = landTelopInstance;
    if (p != 0 && p->mTelopMode == 0) {
        return 1;
    }
    return 0;
}

void requestLandTelop() {
    CMenuLandTelop* p = landTelopInstance;
    if (p != 0) {
        p->mField64 = 1;
    }
}

unsigned char getLandTelopE0(void) {
    if (landTelopInstance != 0) {
        return landTelopInstance->mQstCntActive;
    }
    return 0;
}

// Queue another land telop on the live singleton. In battle (param == 1) a
// landmark that is already showing or queued is dropped. The queue is
// compacted (pending entries moved to the front) and the new entry appended
// when there is room.
void retargetLandTelop(CMenuLandTelop* telop, u16 opt, u8 param) {
    if (param == 1) {
        if (opt == telop->mLandmarkId) return;
        for (u8 i = 0; i < 16; i++) {
            if (opt == telop->mEntries[i].f0) return;
        }
    }

    CLandTelopEntry pending[16];
    u8 count = 0;
    for (u8 i = 0; i < 16; i++) {
        CLandTelopEntry& e = telop->mEntries[i];
        if (e.f0 != 0) {
            pending[count++] = e;
        }
    }
    if (count >= 16) return;

    for (u8 i = 0; i < 16; i++) {
        if (i >= count) {
            telop->mEntries[i] = CLandTelopEntry();
        } else {
            telop->mEntries[i] = pending[i];
        }
    }
    telop->mEntries[count].f0 = opt;
    telop->mEntries[count].f2 = param;
    telop->mEntries[count].f2 = param;
    telop->mEntries[count].f2 = param;
}

// Scan the entry table for the first pending entry (nonzero f0): move it to
// the display fields, reset the slot, then reset the layout/animation state
// and rebuild the screen via the Init helper. Returns 1 when an entry was
// consumed, 0 otherwise.
int consumeTelopEntry(CMenuLandTelop* telop) {
    int found = 0;
    for (u8 i = 0; i < 16; i++) {
        u16 v = telop->mEntries[i].f0;
        if (v != 0) {
            telop->mLandmarkId = v;
            telop->mTelopMode = telop->mEntries[i].f2;
            telop->mEntries[i].f0 = 0;
            telop->mEntries[i].f2 = 0;
            found = 1;
            break;
        }
    }
    if (found == 0) return 0;
    // Same delete shape as Term() (vtable-slot +8 dispatch + D2 artifact).
    if (telop->mLayout) {
        delete telop->mLayout;
        telop->mLayout = 0;
    }
    f32 v = 0.0f;
    telop->mAnimTransform = 0;
    UnkClass_8045F564* mem = &telop->mMemRegion;
    telop->mStateTimer = v;
    mem->deleteRegion();
    buildTelopLayout(telop);
    return 1;
}

// Build/rebuild the land-telop layout: allocate the MEM2 scratch region,
// load the layout + animation for the configured screen variant (mTelopMode),
// wire up the message panes and font, then reset the anim frame.
void buildTelopLayout(CMenuLandTelop* self) {
    self->mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x3000,
                                  "CMenuLandTelop", 0);
    // Scratch-region guard: everything allocated below lives in the embedded
    // region and is released as a block by the destructor at scope exit.
    Class_8045F858 regionGuard(&self->mMemRegion);

    self->mGetItemActive = CMenuGetItem_IsActive();
    self->mState = 0;

    switch (self->mTelopMode) {
    case 0:
        buildLayout(&self->mLayout, CUICfManager_getArcResourceAccessor(),
                      "mf70_cf60_syswin11.brlyt");
        bindLayoutAnimTransform(self->mLayout, &self->mAnimTransform, CUICfManager_getArcResourceAccessor(),
                      "mf70_cf60_syswin11_land_mes.brlan");

        // Retail re-derives the root pane inline for every lookup.
        self->mLayout->GetRootPane()
            ->FindPaneByName("nul_land00", true)
            ->SetVisible(false);
        self->mLayout->GetRootPane()
            ->FindPaneByName("nul_land01", true)
            ->SetVisible(false);
        self->mLayout->GetRootPane()
            ->FindPaneByName("nul_land02", true)
            ->SetVisible(false);

        switch (
            BdatGetU8ByTableKey("landmarklist", "category",
                          self->mLandmarkId)) {
        case 0:
            self->mLayout->GetRootPane()
                ->FindPaneByName("nul_land00", true)
                ->SetVisible(true);
            {
                const char* head = BdatTouchStringCell("MNU_update", "info", 4);
                LayoutSetTextBoxFmtValue(self->mLayout, "txt_head00", head, 0);
                const char* land =
                    BdatTouchStringCell("landmarklist", "name", self->mLandmarkId);
                LayoutSetTextBoxFmtValue(self->mLayout, "txt_land00", land, 0);
            }
            break;
        case 1:
            self->mLayout->GetRootPane()
                ->FindPaneByName("nul_land01", true)
                ->SetVisible(true);
            {
                const char* head = BdatTouchStringCell("MNU_update", "info", 7);
                LayoutSetTextBoxFmtValue(self->mLayout, "txt_head01", head, 0);
                const char* land =
                    BdatTouchStringCell("landmarklist", "name", self->mLandmarkId);
                LayoutSetTextBoxFmtValue(self->mLayout, "txt_land01", land, 0);
            }
            break;
        case 2:
            self->mLayout->GetRootPane()
                ->FindPaneByName("nul_land02", true)
                ->SetVisible(true);
            {
                const char* head = BdatTouchStringCell("MNU_update", "info", 8);
                LayoutSetTextBoxFmtValue(self->mLayout, "txt_head02", head, 0);
                const char* land =
                    BdatTouchStringCell("landmarklist", "name", self->mLandmarkId);
                LayoutSetTextBoxFmtValue(self->mLayout, "txt_land02", land, 0);
            }
            break;
        }
        break;
    case 1: // mTelopMode == 1
        buildLayout(&self->mLayout, CUICfManager_getArcResourceAccessor(),
                      "mf70_cf51_sideinfo.brlyt");
        bindLayoutAnimTransform(self->mLayout, &self->mAnimTransform, CUICfManager_getArcResourceAccessor(),
                      "mf70_cf51_sideinfo_in.brlan");

        self->mLayout->GetRootPane()
            ->FindPaneByName("pic_landmark", true)
            ->SetVisible(false);
        self->mLayout->GetRootPane()
            ->FindPaneByName("pic_secret", true)
            ->SetVisible(false);
        self->mLayout->GetRootPane()
            ->FindPaneByName("pic_area", true)
            ->SetVisible(false);
        self->mLayout->GetRootPane()
            ->FindPaneByName("txt_landmark", true)
            ->SetVisible(false);
        self->mLayout->GetRootPane()
            ->FindPaneByName("txt_area", true)
            ->SetVisible(false);

        switch (
            BdatGetU8ByTableKey("landmarklist", "category",
                          self->mLandmarkId)) {
        case 0:
            self->mLayout->GetRootPane()
                ->FindPaneByName("pic_landmark", true)
                ->SetVisible(true);
            self->mLayout->GetRootPane()
                ->FindPaneByName("txt_landmark", true)
                ->SetVisible(true);
            LayoutSetTextBoxFmtValue(
                self->mLayout, "txt_landmark",
                BdatTouchStringCell("landmarklist", "name",
                              self->mLandmarkId),
                0);
            break;
        case 1:
            self->mLayout->GetRootPane()
                ->FindPaneByName("pic_secret", true)
                ->SetVisible(true);
            self->mLayout->GetRootPane()
                ->FindPaneByName("txt_landmark", true)
                ->SetVisible(true);
            LayoutSetTextBoxFmtValue(
                self->mLayout, "txt_landmark",
                BdatTouchStringCell("landmarklist", "name",
                              self->mLandmarkId),
                0);
            break;
        case 2:
            self->mLayout->GetRootPane()
                ->FindPaneByName("pic_area", true)
                ->SetVisible(true);
            self->mLayout->GetRootPane()
                ->FindPaneByName("txt_area", true)
                ->SetVisible(true);
            LayoutSetTextBoxFmtValue(
                self->mLayout, "txt_area",
                BdatTouchStringCell("landmarklist", "name",
                              self->mLandmarkId),
                0);
            break;
        }
        break;
    }

    // Font handle dispatches through the owning IDeviceFontInfo::getFont
    // slot (+0x24); the import returns void* and is cast at the call site
    // (CEquipChange.cpp idiom).
    ApplyFontToTxtPanes(self->mLayout->GetRootPane(),
                   (const nw4r::ut::Font*)((u32)static_cast<IDeviceFontInfo*>(
                       CDeviceFont::getFontInfo(
                           1, self->mLayout))->getFont()));

    self->mAnimTransform->SetFrame(0.0f);
    self->mLayout->Animate();

    // Flush the scratch region (regionGuard's destructor frees it).
    self->mMemRegion.validateHeap();
}


// Resolve the bdat string for the given row: read the "name" column; when
// it is missing or empty, return the empty string.
const char* getTelopString(int index) {
    const char* s =
        (const char*)getBdatStringColumnValue(::cf::CfBdat::spBtlBuffListFileData,
                                              "name", index);
    if (s != 0 && std::strcmp(s, "") != 0) {
        return s;
    }
    return "";
}
