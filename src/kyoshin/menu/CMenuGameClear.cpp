// Auto-scaffolded catalog TU for kyoshin/menu/CMenuGameClear
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/menu/CMenuGameClear.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfPadData.hpp"

#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <nw4r/lyt/lyt_drawInfo.h>
#include <revolution/GX.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

// CSysWin.hpp declares typed __ct__/__dt__17UnkClass_8045F564Fv forms that
// clash with the void* forms in CItemBoxInfo.hpp (via CtrlObjectParam.hpp,
// included by the header); hide them while CSysWin.hpp is processed so the
// void* forms own the real names (same trick as CItemBoxGrid.cpp). This TU only
// touches UnkClass_8045F564 storage through the void* free functions.
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_800B06A4.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/CPcKizunagram.hpp"
#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/menu/CMenuSave.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "monolib/core/CPadManager.hpp"

#include <string.h>

// DrawInfo helper (retail mangled name SetWideLocAdjust__FPQ34nw4r3lyt8DrawInfo).

// C-ABI imports (retail symbols are unmangled / pre-mangled C names).



// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).

void* CtrlObjectParam_InitEquipSlots(cf::CtrlObjectParamInit* p);

// CMenuGCItem.cpp: true while the GC-item menu singleton exists. Declared here
// because CMenuGCItem.hpp pulls in CItemBoxGrid.hpp, whose CItem import forms
// clash with CItem.hpp.
int CMenuGCItem_IsActive();
void CtrlObjectParam_ClearItemSlotsBitmap();
extern "C" u32 CItemBlock_countKindSlots(u16 kind);
extern "C" u32 CtrlObjectParam_GetCurrentRowKey(void* entry);

// Global data imports (MWCC does not mangle global-scope data names).
extern u32 lbl_eu_80664C10;              // game-clear state word (.sbss)
extern u32 gmPauseFlags;              // task-state flag word (bit 21 gate)


// CMenuGameClear singleton storage.
CMenuGameClear* CMenuGameClear::sInstance;

/*
 * Complete-object destructor. CCur18 and the region are destroyed by the
 * compiler; the CSysWin storage is destroyed here through its C-ABI dtor.
 */
CMenuGameClear::~CMenuGameClear() {}

/*
 * Prepare the clear data: reset the play-award clear flags, refresh the
 * key-item impls, unlock the four ending arts, carry character 8's bond and
 * currency state over to character 3, snapshot the result, then build the
 * system window and cursor.
 */
void CMenuGameClear::Init() {
    CTaskGame_deleteLoad();
    cf::CfGameManager::setPresentationFlag(1);
    cf::CfGameManager::enablePadFlags(-1, true);
    CtrlRemote_SetSharedBit(0x3508, 1);
    CtrlObjectParam_ClearItemSlotsBitmap();

    void* fp = getFP("JNL_playaward");
    int awardCount = Bdat_GetMaxRow_B1EC(fp);
    for (u8 i = 1; i <= awardCount; i++) {
        bool cleared = BdatGetU8Direct(fp, "clear_flg", i) != 0;
        if (cleared) {
            u8 bit = i % 200;
            CtrlRemote_SetSharedBit(bit + 0x312C, 0);
            CtrlRemote_SetSharedBit(bit + 0x40, 0);
        }
    }

    int itemCount = CItemBlock_countKindSlots(12);
    for (u16 j = 0; j < itemCount; j++) {
        CItemData* item = (CItemData*)CItem_kindPtr(12, j);
        if (item != NULL && *(u32*)item != 0) {
            CItem_initItemImplInstances(item)->vf10(item);
        }
    }

    u8* entry3 = (u8*)CtrlObjectParam_GetCharEntry(3);
    u8 row = CtrlObjectParam_GetCurrentRowKey(entry3);
    u8 keys[4] = {37, 38, 39, 40};
    u8 k;
    u8* artsRow = entry3 + 0xE8 + row * 0x49;
    for (k = 0; k < 4; k++) {
        u8 arts = BdatGetU8ByTableKey("pc_arts", "idx", keys[k]);
        artsRow[arts * 2 + 1] |= 0xC0;
    }

    cf::CtrlObjectParamEntry* src = (cf::CtrlObjectParamEntry*)CtrlObjectParam_GetCharEntry(8);
    cf::CtrlObjectParamEntry* dst = (cf::CtrlObjectParamEntry*)CtrlObjectParam_GetCharEntry(3);
    ((CPcKizunagramBig*)dst->artsGroups)->SetActiveSlot(src->field_3DD0);
    for (u8 m = 0; m < 5; m++) {
        Counter_SetClamped((CUnk8025FB10*)dst->artsGroups, m, src->artsCostCaps[m]);
    }
    dst->mParam.CActorParam_setSecondCurrency(src->mParam.CActorParam_getSecondCurrency());

    // Snapshot the item block and the 14 character entries (header words and
    // the CtrlObjectParam block) so declining the clear save can restore them.
    memcpy(mItemBlock, spItemBlock, sizeof(mItemBlock));
    for (u8 i = 0; i < 14; i++) {
        u8* entry = (u8*)CtrlObjectParam_GetCharEntry(i);
        memcpy(mCharHeads[i], entry + 2, sizeof(mCharHeads[i]));
        memcpy(&mParams[i], entry + 0x1C, sizeof(mParams[i]));
    }

    mSysWin = CSysWin(0);
    mSysWin.loadSystemArc();
    mMemRegion.createRegion((int)mtl::MemManager::getHandleMEM2(), 0x1000, "CMenuGameClear", 0);
    Class_8045F858 regionGuard(&mMemRegion);
    mCursor = CCur18(CUICfManager_getArcResourceAccessor());
    mCursor.initLayout();
    mMemRegion.validateHeap();
    mScene->addRenderCB(this, 13, 0);
}

/*
 * Tear the game-clear screen down: wait for the draw callback to finish,
 * remove the render callback from the owning scene, release the CSysWin /
 * CCur18 / region widgets, clear the singleton and re-enable the cf pad
 * flags.
 */
void CMenuGameClear::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mSysWin.termLayout();
    ((CBaseCur*)&mCursor)->cleanup();
    mMemRegion.deleteRegion();

    sInstance = 0;

    cf::CfGameManager::enablePadFlags(-1, false);
    cf::CfGameManager::setPresentationFlag(0);
}

// Confirm stroke of the current pad (A on the Wii remote, a on the classic controller).
static inline u32 isConfirmPressed() {
    CPad* pad = cf::CfGameManager::getCurrentPad();
    return cf::CfGameManager::isClassicController(-1) ? (pad->mPressedButtonFlags >> 21) & 1
                                                      : (pad->mPressedButtonFlags >> 4) & 1;
}

/*
 * Game-clear flow: ask whether to keep the cleared data, walk through the
 * GC-item hand-over screens (one per item kind), then the clear save.
 */
void CMenuGameClear::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000)) {
        return;
    }

    switch (mField70) {
    case 0:
        if (mSysWin.isReady()) {
            mSysWin.switchKindPane(2);
            char* titleText = BdatTouchStringCell("MNU_sysmes", "name", 101);
            char* yesText = BdatTouchStringCell("MNU_sysmes", "name", 102);
            char* noText = BdatTouchStringCell("MNU_sysmes", "name", 103);
            mSysWin.setKindContent(titleText, NULL);
            mSysWin.setTwoTextValues(yesText, noText);
            mSysWin.applyKind(0);
            mSysWin.openPhase1();
            mField71 = 0;
            mField70 = 2;
        }
        break;
    case 1:
        mField54 = 1;
        break;
    case 2:
        if (mSysWin.isActive()) {
            mField70 = 3;
            mCursor.SetVisible(1);
            nw4r::math::VEC3 pos;
            CSysWin::getPaneScreenPos(&pos, &mSysWin, mField71);
            mCursor.setRootPaneTranslate(&pos);
        }
        break;
    case 3:
        ClearMenu_ConfirmInput(this);
        break;
    case 4:
        if (mSysWin.isActive()) {
            if (mField71 == 0) {
                mField70 = 5;
                cf::CHelpManager::sInstance->fireArtsLearnedHint();
            } else {
                mSysWin.switchKindPane(2);
                char* titleText = BdatTouchStringCell("MNU_sysmes", "name", 104);
                char* yesText = BdatTouchStringCell("MNU_sysmes", "name", 105);
                char* noText = BdatTouchStringCell("MNU_sysmes", "name", 106);
                mSysWin.setKindContent(titleText, NULL);
                mSysWin.setTwoTextValues(yesText, noText);
                mSysWin.applyKind(0);
                mSysWin.openPhase1();
                mField71 = 1;
                mField70 = 6;
            }
        }
        break;
    case 5:
        if (MenuTutorialIsCreated()) {
            break;
        }
        if (mField71 != 0) {
            mSysWin.switchKindPane(2);
            char* titleText = BdatTouchStringCell("MNU_sysmes", "name", 104);
            char* yesText = BdatTouchStringCell("MNU_sysmes", "name", 105);
            char* noText = BdatTouchStringCell("MNU_sysmes", "name", 106);
            mSysWin.setKindContent(titleText, NULL);
            mSysWin.setTwoTextValues(yesText, noText);
            mSysWin.applyKind(0);
            mSysWin.openPhase1();
            mField71 = 1;
            mField70 = 6;
        } else {
            mSysWin.switchKindPane(0);
            char* text = BdatTouchStringCell("MNU_sysmes", "name", 107);
            mSysWin.setKindContent(text, NULL);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            mField70 = 9;
        }
        break;
    case 6:
        if (mSysWin.isActive()) {
            mField70 = 7;
            mCursor.SetVisible(1);
            nw4r::math::VEC3 pos;
            CSysWin::getPaneScreenPos(&pos, &mSysWin, mField71);
            mCursor.setRootPaneTranslate(&pos);
        }
        break;
    case 7:
        ClearMenu_CancelInput(this);
        break;
    case 8:
        if (mSysWin.isActive()) {
            if (mField71 != 0) {
                mSysWin.switchKindPane(2);
                char* titleText = BdatTouchStringCell("MNU_sysmes", "name", 101);
                char* yesText = BdatTouchStringCell("MNU_sysmes", "name", 102);
                char* noText = BdatTouchStringCell("MNU_sysmes", "name", 103);
                mSysWin.setKindContent(titleText, NULL);
                mSysWin.setTwoTextValues(yesText, noText);
                mSysWin.applyKind(0);
                mSysWin.openPhase1();
                mField71 = 0;
                mField70 = 2;
                // Put back the item block and character entries saved by Init.
                memcpy(spItemBlock, mItemBlock, sizeof(mItemBlock));
                for (u8 i = 0; i < 14; i++) {
                    u8* entry = (u8*)CtrlObjectParam_GetCharEntry(i);
                    memcpy(entry + 2, mCharHeads[i], sizeof(mCharHeads[i]));
                    memcpy(entry + 0x1C, &mParams[i], sizeof(mParams[i]));
                }
            } else {
                mField70 = 1;
            }
        }
        break;
    case 9:
        if (mSysWin.isActive()) {
            mField70 = 10;
        }
        break;
    case 10:
        if (isConfirmPressed()) {
            mField70 = 11;
            mSysWin.advancePhase3();
            playUISound(3);
        }
        break;
    case 11:
        if (mSysWin.isActive()) {
            mField70 = 12;
            CUICfManager_queueGCItemMenu(2);
        }
        break;
    case 12:
        if (!CMenuGCItem_IsActive()) {
            mSysWin.switchKindPane(0);
            char* text = BdatTouchStringCell("MNU_sysmes", "name", 108);
            mSysWin.setKindContent(text, NULL);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            mField70 = 13;
        }
        break;
    case 13:
        if (mSysWin.isActive()) {
            mField70 = 14;
        }
        break;
    case 14:
        if (isConfirmPressed()) {
            mField70 = 15;
            mSysWin.advancePhase3();
            playUISound(3);
        }
        break;
    case 15:
        if (mSysWin.isActive()) {
            mField70 = 16;
            CUICfManager_queueGCItemMenu(4);
        }
        break;
    case 16:
        if (!CMenuGCItem_IsActive()) {
            mSysWin.switchKindPane(0);
            char* text = BdatTouchStringCell("MNU_sysmes", "name", 109);
            mSysWin.setKindContent(text, NULL);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            mField70 = 17;
        }
        break;
    case 17:
        if (mSysWin.isActive()) {
            mField70 = 18;
        }
        break;
    case 18:
        if (isConfirmPressed()) {
            mField70 = 19;
            mSysWin.advancePhase3();
            playUISound(3);
        }
        break;
    case 19:
        if (mSysWin.isActive()) {
            mField70 = 20;
            CUICfManager_queueGCItemMenu(5);
        }
        break;
    case 20:
        if (!CMenuGCItem_IsActive()) {
            mSysWin.switchKindPane(0);
            char* text = BdatTouchStringCell("MNU_sysmes", "name", 110);
            mSysWin.setKindContent(text, NULL);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            mField70 = 21;
        }
        break;
    case 21:
        if (mSysWin.isActive()) {
            mField70 = 22;
        }
        break;
    case 22:
        if (isConfirmPressed()) {
            mField70 = 23;
            mSysWin.advancePhase3();
            playUISound(3);
        }
        break;
    case 23:
        if (mSysWin.isActive()) {
            mField70 = 24;
            CUICfManager_queueGCItemMenu(6);
        }
        break;
    case 24:
        if (!CMenuGCItem_IsActive()) {
            mSysWin.switchKindPane(0);
            char* text = BdatTouchStringCell("MNU_sysmes", "name", 111);
            mSysWin.setKindContent(text, NULL);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            mField70 = 25;
        }
        break;
    case 25:
        if (mSysWin.isActive()) {
            mField70 = 26;
        }
        break;
    case 26:
        if (isConfirmPressed()) {
            mField70 = 27;
            mSysWin.advancePhase3();
            playUISound(3);
        }
        break;
    case 27:
        if (mSysWin.isActive()) {
            mField70 = 28;
            CUICfManager_queueGCItemMenu(7);
        }
        break;
    case 28:
        if (!CMenuGCItem_IsActive()) {
            mSysWin.switchKindPane(0);
            char* text = BdatTouchStringCell("MNU_sysmes", "name", 112);
            mSysWin.setKindContent(text, NULL);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            mField70 = 29;
        }
        break;
    case 29:
        if (mSysWin.isActive()) {
            mField70 = 30;
        }
        break;
    case 30:
        if (isConfirmPressed()) {
            mField70 = 31;
            mSysWin.advancePhase3();
            playUISound(3);
        }
        break;
    case 31:
        if (mSysWin.isActive()) {
            mField70 = 32;
            CUICfManager_queueGCItemMenu(8);
        }
        break;
    case 32:
        if (!CMenuGCItem_IsActive()) {
            mSysWin.switchKindPane(0);
            char* text = BdatTouchStringCell("MNU_sysmes", "name", 113);
            mSysWin.setKindContent(text, NULL);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            mField70 = 33;
        }
        break;
    case 33:
        if (mSysWin.isActive()) {
            mField70 = 34;
        }
        break;
    case 34:
        if (isConfirmPressed()) {
            mField70 = 35;
            mSysWin.advancePhase3();
            playUISound(3);
        }
        break;
    case 35:
        if (mSysWin.isActive()) {
            mField70 = 36;
            CUICfManager_queueGCItemMenu(11);
        }
        break;
    case 36:
        if (!CMenuGCItem_IsActive()) {
            mSysWin.switchKindPane(0);
            char* text = BdatTouchStringCell("MNU_sysmes", "name", 114);
            mSysWin.setKindContent(text, NULL);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            mField70 = 37;
            CItem_rebuildBoxTables();
            CItemBlock_clearSlotCnt();
        }
        break;
    case 37:
        if (mSysWin.isActive()) {
            mField70 = 38;
        }
        break;
    case 38:
        if (isConfirmPressed()) {
            mField70 = 39;
            mSysWin.advancePhase3();
            playUISound(3);
        }
        break;
    case 39:
        if (mSysWin.isActive()) {
            mField70 = 40;
            CUICfManager_queueSaveMenu(1, 0);
        }
        break;
    case 40:
        if (!isSaveMenuActive()) {
            mSysWin.switchKindPane(2);
            char* titleText = BdatTouchStringCell("MNU_sysmes", "name", 104);
            char* yesText = BdatTouchStringCell("MNU_sysmes", "name", 105);
            char* noText = BdatTouchStringCell("MNU_sysmes", "name", 106);
            mSysWin.setKindContent(titleText, NULL);
            mSysWin.setTwoTextValues(yesText, noText);
            mSysWin.applyKind(0);
            mSysWin.openPhase1();
            mField71 = 1;
            mField70 = 6;
        }
        break;
    }

    mSysWin.dispatchPhase();
    mCursor.Update();
}

/*
 * Render the game-clear screen through a stack DrawInfo. The empty if/else-if
 * branches reproduce the retail `bne`/`beq + b` gate shape (task busy bit,
 * then the global flag word, then the scene-active check).
 */
void CMenuGameClear::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    // Gate: skip when the task is busy or the global mode bit (0x200000) is
    // set. The `if (A && B) goto body; goto end; end: return; body:` chain
    // (exit label BEFORE the body label) keeps the body off the fallthrough
    // so MWCC emits retail's branch-over-branch: `bne end` for the first
    // disjunct, `beq body; b end` for the second (MWCC_CASES
    // sec.&&-gate branch-over-branch).
    if (CTaskGame::isFlag01Set() == 0 &&
        (gmPauseFlags & 0x200000) == 0) {
        goto body;
    }
    goto end;
end:
    return;
body:
    if (IsMenuState621F0() != 0) {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);
        mSysWin.drawLayout(reinterpret_cast<nw4r::lyt::DrawInfo*>(&drawInfo));
        mCursor.DrawLayout(&drawInfo);
    }
}

// The member-initialiser list covers the compiler-built members (scene, region,
// state bytes, cursor); the CSysWin storage and the 14 CtrlObjectParam entries
// are built here through the C-ABI ctor / init helpers.
inline CMenuGameClear::CMenuGameClear(CScn* scene)
    : mScene(scene), mMemRegion(), mField70(0), mField71(0), mSysWin(0), mCursor(nullptr) {
    cf::CtrlObjectParamInit* p = &mParams[0];
    cf::CtrlObjectParamInit* end = &mParams[14];
    do {
        CtrlObjectParam_InitEquipSlots(p);
        p++;
    } while (p < end);
}

/*
 * Singleton factory. Allocates the game-clear screen through the work-thread
 * placement new (the ctor builds the IUICf base, the members and the
 * CtrlObjectParam entry array), registers it under `parent` and returns the
 * stored instance (0 if one already exists).
 */
CMenuGameClear* CMenuGameClear::create(CProcess* parent, CScn* scene) {
    if (sInstance != 0) {
        return 0;
    }

    CMenuGameClear* menu = new (CWorkThreadSystem::getWorkMem()) CMenuGameClear(scene);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

unsigned long ClearMenu_IsPresent() {
    return CMenuGameClear::sInstance != 0;
}

// Shared input-handler shape (ClearMenu_ConfirmInput selects -> state 4,
// ClearMenu_CancelInput backs out -> state 8). Reads the cf pad button word:
// bit21/bit27 of +0x04 (port-dependent) is the confirm stroke, 0x8004 moves
// the cursor up, bits 15/28 move it down.
void ClearMenu_ConfirmInput(CMenuGameClear* self) {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 buttons;
    int dirBit;
    int up;
    int down;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        buttons = pad->mTurboPressButtonFlags;
        dirBit = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        up = (buttons & 0x8004) != 0;
        down = ((buttons & 0x10000) | (buttons & 0x8)) != 0;
    } else {
        buttons = pad->mTurboPressButtonFlags;
        dirBit = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        up = (buttons & 0x8004) != 0;
        down = ((buttons & 0x10000) | (buttons & 0x8)) != 0;
    }

    if (dirBit != 0) {
        self->mField70 = 4;
        self->mSysWin.advancePhase3();
        self->mCursor.SetVisible(0);
        playUISound(3);
    } else if (up != 0) {
        if ((s8)(u8)(self->mField71 = self->mField71 - 1) < 0) {
            self->mField71 = 1;
        }
        nw4r::math::VEC3 pos;
        CSysWin::getPaneScreenPos(reinterpret_cast<nw4r::math::VEC3*>(&pos), &self->mSysWin, self->mField71);
        ((CBaseCur*)&self->mCursor)->setRootPaneTranslate(&pos);
        playUISound(1);
    } else if (down != 0) {
        if ((s8)(u8)(self->mField71 = self->mField71 + 1) > 1) {
            self->mField71 = 0;
        }
        nw4r::math::VEC3 pos;
        CSysWin::getPaneScreenPos(reinterpret_cast<nw4r::math::VEC3*>(&pos), &self->mSysWin, self->mField71);
        ((CBaseCur*)&self->mCursor)->setRootPaneTranslate(&pos);
        playUISound(1);
    }
}

void ClearMenu_CancelInput(CMenuGameClear* self) {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 buttons;
    int dirBit;
    int up;
    int down;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        buttons = pad->mTurboPressButtonFlags;
        dirBit = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        up = (buttons & 0x8004) != 0;
        down = ((buttons & 0x10000) | (buttons & 0x8)) != 0;
    } else {
        buttons = pad->mTurboPressButtonFlags;
        dirBit = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        up = (buttons & 0x8004) != 0;
        down = ((buttons & 0x10000) | (buttons & 0x8)) != 0;
    }

    if (dirBit != 0) {
        self->mField70 = 8;
        self->mSysWin.advancePhase3();
        self->mCursor.SetVisible(0);
        playUISound(3);
    } else if (up != 0) {
        if ((s8)(u8)(self->mField71 = self->mField71 - 1) < 0) {
            self->mField71 = 1;
        }
        nw4r::math::VEC3 pos;
        CSysWin::getPaneScreenPos(reinterpret_cast<nw4r::math::VEC3*>(&pos), &self->mSysWin, self->mField71);
        ((CBaseCur*)&self->mCursor)->setRootPaneTranslate(&pos);
        playUISound(1);
    } else if (down != 0) {
        if ((s8)(u8)(self->mField71 = self->mField71 + 1) > 1) {
            self->mField71 = 0;
        }
        nw4r::math::VEC3 pos;
        CSysWin::getPaneScreenPos(reinterpret_cast<nw4r::math::VEC3*>(&pos), &self->mSysWin, self->mField71);
        ((CBaseCur*)&self->mCursor)->setRootPaneTranslate(&pos);
        playUISound(1);
    }
}

u32 ClearMenu_GetGlobal10() {
    return lbl_eu_80664C10;
}
