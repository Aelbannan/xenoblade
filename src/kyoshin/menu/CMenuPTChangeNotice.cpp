// kyoshin/menu/CMenuPTChangeNotice - party-member change notice screen.
//
// Real MI class (IUIWindow + IWorkEvent + IScnRender, see the header): the
// composite vtable __vt__19CMenuPTChangeNotice, its base list, the weak RTTI
// record and the "CMenuPTChangeNotice" type-name string are compiler output.

// The IWorkEvent / IScnRender destructors are inline-empty here; the IUIWindow
// base destructor is called out of line (retail `bl __dt__9IUIWindowFv`, the
// CMenuQstCnt shape).
#define IWORK_EVENT_INLINE_DTOR
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/harness_catalog.hpp"

#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/core/CPadManager.hpp"

#include <cstdio>
#include <new>
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_pane.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include <nw4r/lyt/lyt_arcResourceAccessor.h>
#include <revolution/GX.h>
#include <revolution/TPL.h>

#include "kyoshin/menu/CMenuPTChangeNotice.hpp"
#include "kyoshin/cf/CfPadTask.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CUICfManager.hpp"

// Arc holding the notice layout and its in animation.
const char* sPtChangeNoticeArcPath = "menu/jp/PtChangeNotice.arc";

CMenuPTChangeNotice* CMenuPTChangeNotice::sInstance;

// The party menu unlocks with flag 0x334b.
static inline bool isPartyMenuLocked() { return CtrlRemote_TouchBitByArg(0x334b) == 0; }

/*
 * CProcess base, then the inlined CTTask<IUIWindow> / IUIWindow base
 * constructors (base vptr, null Move/Draw ptmf hooks, layout/state fields),
 * the composite and sub-vptrs, the embedded MEM2 region and the tail fields.
 */
CMenuPTChangeNotice::CMenuPTChangeNotice(CScn* scene)
    : mMemRegion(), mScene(scene), mFileHandle(0), mAccessor(0), mLayout90(0),
      mAnim94(0), mState(PT_NOTICE_STATE_START), mOpenPTMenu(0) {}

// Leaving the notice keeps the pad quiet for a moment so the closing press
// does not leak into the field.
CMenuPTChangeNotice::~CMenuPTChangeNotice() {
    cf::CfPadTask::setInputDisableTime(4.0f);
}

// Start loading the notice arc; OnFileEvent builds the layout once it lands.
void CMenuPTChangeNotice::Init() {
    cf::CfGameManager::setPresentationFlag(true);
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), sPtChangeNoticeArcPath, this, 0, 0);
}

void CMenuPTChangeNotice::Term() {
    CDeviceVI::waitForDrawDone();
    closeFileHandle(&mFileHandle);
    mScene->removeRenderCB(this);
    if (mLayout90 != 0) {
        delete mLayout90;
        mLayout90 = 0;
    }
    releaseArcResourceAccessor(mAccessor);
    mAccessor = 0;
    mMemRegion.deleteRegion();
    sInstance = 0;
    // Unless the notice handed over to the party menu, give the field back.
    if (!mOpenPTMenu && !hasQuestWindow()) {
        cf::CfGameManager::setPresentationFlag(false);
        CUICfManager_setTimeout30();
    }
    cf::CfGameManager::recoverFieldState(true);
}

void CMenuPTChangeNotice::Move() {
    if (IsMenuState621F0() && mLayout90 != 0 && !(gmGameFlags & 0xAFA40000)) {
        switch (mState) {
        case PT_NOTICE_STATE_START:
            mState = PT_NOTICE_STATE_OPENING;
            playUISound(13);
            break;
        case PT_NOTICE_STATE_OPENING:
            moveOpen();
            break;
        case PT_NOTICE_STATE_WAITING:
            moveWait();
            break;
        case PT_NOTICE_STATE_CLOSING:
            moveClose();
            break;
        }
        mLayout90->Animate(0);
    }
}

/*
 * Async arc load completion: when the loaded file is ours, build the notice
 * layout in the MEM2 region, fill the texts and button / member icons, then
 * register the IScnRender subobject with the scene.
 */
bool CMenuPTChangeNotice::OnFileEvent(CEventFile* evt) {
    if (mFileHandle == evt->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x10000, "CMenuPTChangeNotice", 0);
        Class_8045F858 regionGuard(&mMemRegion);
        char paneName[0x20];

        // Take the arc buffer over from the file handle.
        u8* data = mFileHandle->mData;
        mFileHandle->mData = NULL;
        mtl::MemManager::setMemInitFlag(false);
        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(data, "arc");

        buildLayout(&mLayout90, mAccessor, "mf70_cf60_syswin15.brlyt");
        bindLayoutAnimTransform(mLayout90, &mAnim94, mAccessor, "mf70_cf60_syswin15_in.brlan");
        nw4r::lyt::Pane* rootPane = mLayout90->GetRootPane();
        ApplyFontToTxtPanes(rootPane, static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(1, mLayout90))->getFont());

        mLayout90->SetAnimationEnable(mAnim94, true);
        mAnim94->SetFrame(0.0f);
        mLayout90->Animate(0);

        char* text = BdatTouchStringCell("MNU_party", "name", 11);
        LayoutSetTextBoxFmtValue(mLayout90, "txt_sysmes01", text, 0);
        text = BdatTouchStringCell("MNU_party", "name", 10);
        LayoutSetTextBoxFmtValue(mLayout90, "txt_titlemes", text, 0);
        text = BdatTouchStringCell("MNU_kyeassign", "help", 47);
        LayoutSetTextBoxFmtValue(mLayout90, "txt_close00", text, 0);

        // Close button icon (row 47 of the key-assign table), sized to its texture.
        {
            u16 file = BdatGetU16ByTableKey("MNU_kyeassign",
                                            cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1", 47);
            char* texName = MakeTplNameSysFile(file);
            TPLPalette* tex = (TPLPalette*)CUICfManager_getArcResourceAccessor()->GetResource('timg', texName, NULL);
            if (tex != NULL) {
                PaneSetTexPaletteByName(mLayout90, "pic_btn00", tex);
                TPLHeader* header = tex->descriptorArray->textureHeader;
                u16 width = header->width;
                u16 height = header->height;
                nw4r::lyt::Pane* pane = mLayout90->GetRootPane()->FindPaneByName("pic_btn00", true);
                if (pane != NULL) {
                    nw4r::lyt::Size btn00Size(width, height);
                    pane->SetSize(btn00Size);
                }
            }
        }

        // Party-menu button: only once the party menu is unlocked.
        if (isPartyMenuLocked()) {
            setPaneVisible(mLayout90->GetRootPane()->FindPaneByName("txt_pt", true), false);
            setPaneVisible(mLayout90->GetRootPane()->FindPaneByName("pic_btn01", true), false);
        } else {
            text = BdatTouchStringCell("MNU_kyeassign", "help", 46);
            LayoutSetTextBoxFmtValue(mLayout90, "txt_pt", text, 0);
            u16 file = BdatGetU16ByTableKey("MNU_kyeassign",
                                            cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1", 46);
            char* texName = MakeTplNameSysFile(file);
            TPLPalette* tex = (TPLPalette*)CUICfManager_getArcResourceAccessor()->GetResource('timg', texName, NULL);
            if (tex != NULL) {
                PaneSetTexPaletteByName(mLayout90, "pic_btn01", tex);
                TPLHeader* header = tex->descriptorArray->textureHeader;
                u16 width = header->width;
                u16 height = header->height;
                nw4r::lyt::Pane* pane = mLayout90->GetRootPane()->FindPaneByName("pic_btn01", true);
                if (pane != NULL) {
                    nw4r::lyt::Size btn01Size(width, height);
                    pane->SetSize(btn01Size);
                }
            }
        }

        // Battle (bm) and reserve (rs) member slots: filled slots show the
        // member's icon, empty ones are hidden.
        BuildSlotItemLists(0);
        u8 count = code80135FDC_getByte_64077();
        for (u8 i = 0; i < 7; i++) {
            if (i >= count) {
                if (i < 3) {
                    sprintf(paneName, "pic_bm%02d_bs", i + 1);
                } else {
                    sprintf(paneName, "pic_rs%02d_bs", i - 2);
                }
                nw4r::lyt::Pane* pane = mLayout90->GetRootPane()->FindPaneByName(paneName, true);
                if (pane != NULL) {
                    setPaneVisible(pane, false);
                }
            } else {
                u8 pc = GetCollectedFlagByte(i);
                if (i < 3) {
                    sprintf(paneName, "pic_bm%02d_fc", i + 1);
                } else {
                    sprintf(paneName, "pic_rs%02d_fc", i - 2);
                }
                u16 file = BdatGetU16Direct(cf::CfBdat::spBtlPcListFileData, "icon_type2", pc);
                TPLPalette* tex = (TPLPalette*)mAccessor->GetResource('timg', MakeTplNameSysFile(file), NULL);
                if (tex != NULL) {
                    PaneSetTexPaletteByName(mLayout90, paneName, tex);
                }
            }
        }

        // Affinity (gs) slots: same pattern with the NPC relation textures.
        u8 affinityCount = code80135FDC_getByte_6407E();
        for (u8 i = 0; i < 3; i++) {
            if (i >= affinityCount) {
                sprintf(paneName, "pic_gs%02d_bs", i + 1);
                nw4r::lyt::Pane* pane = mLayout90->GetRootPane()->FindPaneByName(paneName, true);
                if (pane != NULL) {
                    setPaneVisible(pane, false);
                }
            } else {
                u8 npc = GetCollectedFlagWord8(i);
                sprintf(paneName, "pic_gs%02d_fc", i + 1);
                u16 file = BdatGetU16Direct(cf::CfBdat::spFldNpcListFileData, "rlt_texture", npc);
                TPLPalette* tex = (TPLPalette*)CUICfManager_getArcResourceAccessor()->GetResource('timg', MakeTplNameSysFile(file), NULL);
                if (tex != NULL) {
                    PaneSetTexPaletteByName(mLayout90, paneName, tex);
                }
            }
        }

        mScene->addRenderCB(this, 10, 0);
        mFileHandle = NULL;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}

void CMenuPTChangeNotice::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000)) {
        return;
    }
    if (IsMenuState621F0() && mLayout90 != 0 && !(gmGameFlags & 0xAFA40000)) {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);
        drawLayout(mLayout90, &drawInfo, 0, 1);
    }
}

// Factory: only one notice at a time. Registers the new notice under
// `parent` and returns it (0 when one is already up).
CMenuPTChangeNotice* PTNotice_Create_3B9C(CProcess* parent, CScn* scene) {
    if (CMenuPTChangeNotice::sInstance != 0) {
        return 0;
    }
    CMenuPTChangeNotice::sInstance = new (CWorkThreadSystem::getWorkMem()) CMenuPTChangeNotice(scene);
    CMenuPTChangeNotice::sInstance->Regist(parent, false);
    return CMenuPTChangeNotice::sInstance;
}

u32 PTNotice_IsActive_3C10() { return CMenuPTChangeNotice::sInstance != 0; }

// Play the in animation; once it has run, wait for input.
void CMenuPTChangeNotice::moveOpen() {
    if (advanceAnimTransform(mAnim94, 1.0f) != 0) {
        mState = PT_NOTICE_STATE_WAITING;
    }
}

// Wait for input: confirm just closes the notice; the second button closes
// it and opens the party menu, when the party menu is available.
void CMenuPTChangeNotice::moveWait() {
    if (MenuTutorialIsCreated() != 0) {
        return;
    }
    CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 close;
    u32 openPT;
    if (cf::CfGameManager::isClassicController(-1)) {
        close = (pad->mPressedButtonFlags >> 22) & 1;
        openPT = (pad->mPressedButtonFlags >> 23) & 1;
    } else {
        close = (pad->mPressedButtonFlags >> 5) & 1;
        openPT = (pad->mPressedButtonFlags >> 10) & 1;
    }
    if (close) {
        mState = PT_NOTICE_STATE_CLOSING;
        playUISound(3);
        playUISound(14);
    } else if (openPT) {
        if (!isPartyMenuLocked()) {
            mState = PT_NOTICE_STATE_CLOSING;
            playUISound(14);
            mOpenPTMenu = 1;
            mField64 = 1;
            CUICfManager_queuePTStateMenu();
        }
    }
}

// Play the in animation backwards; once it is back at the start, ask the
// window manager to close the notice.
void CMenuPTChangeNotice::moveClose() {
    if (AnimRewindFrame(mAnim94, 1.0f) != 0) {
        mField64 = 1;
    }
}
