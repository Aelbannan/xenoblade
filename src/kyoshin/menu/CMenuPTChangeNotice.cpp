#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/scn/CScn.hpp"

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
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/CQuestWindow.hpp"

// Arc holding the notice layout and its in animation.
const char* sPtChangeNoticeArcPath = "menu/jp/PtChangeNotice.arc";

CMenuPTChangeNotice* CMenuPTChangeNotice::sInstance;

static inline bool isPartyMenuLocked() { return getGameFlag(FLAG_TUTORIAL_MENU) == 0; }

CMenuPTChangeNotice::CMenuPTChangeNotice(CScn* scene)
    : mMemRegion(), mScene(scene), mFileHandle(nullptr), mAccessor(nullptr), mLayout(nullptr),
      mAnimIn(nullptr), mState(PT_NOTICE_STATE_START), mOpenPTMenu(0) {}

// The pad stays quiet for a moment so that the closing press does nothing in the field.
CMenuPTChangeNotice::~CMenuPTChangeNotice() {
    cf::CfPadTask::setInputDisableTime(4.0f);
}

// Start loading the notice arc; OnFileEvent builds the layout once it lands.
void CMenuPTChangeNotice::Init() {
    cf::CfGameManager::setTimeStop(true);
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), sPtChangeNoticeArcPath, this, 0, 0);
}

void CMenuPTChangeNotice::Term() {
    CDeviceVI::waitForDrawDone();
    closeFileHandle(&mFileHandle);
    mScene->removeRenderCB(this);
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mAccessor);
    mAccessor = nullptr;
    mMemRegion.deleteRegion();
    sInstance = nullptr;
    // Unless the notice handed over to the party menu, give the field back.
    if (!mOpenPTMenu && !hasQuestWindow()) {
        cf::CfGameManager::setTimeStop(false);
        CUICfManager::startMapSelectWait();
    }
    cf::CfGameManager::requestPartyResources(true);
}

void CMenuPTChangeNotice::Move() {
    if (isMenuEnabled() && mLayout != nullptr && !(gmGameFlags & GAME_MASK_BUSY)) {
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
        mLayout->Animate(0);
    }
}

bool CMenuPTChangeNotice::OnFileEvent(CEventFile* evt) {
    if (mFileHandle == evt->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x10000, "CMenuPTChangeNotice", 0);
        CLayoutRegionScope regionGuard(&mMemRegion);

        // Take the arc buffer over from the file handle.
        u8* data = mFileHandle->mData;
        mFileHandle->mData = nullptr;
        mtl::MemManager::setMemInitFlag(false);
        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(data, "arc");

        buildLayout(&mLayout, mAccessor, "mf70_cf60_syswin15.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimIn, mAccessor, "mf70_cf60_syswin15_in.brlan");
        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        ApplyFontToTxtPanes(rootPane, CDeviceFont::getFontInfo(1)->getFont());

        mLayout->SetAnimationEnable(mAnimIn, true);
        mAnimIn->SetFrame(0.0f);
        mLayout->Animate(0);

        char* text = BdatGetStrByTableKey("MNU_party", "name", 11);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes01", text, nullptr);
        text = BdatGetStrByTableKey("MNU_party", "name", 10);
        LayoutSetTextBoxFmtValue(mLayout, "txt_titlemes", text, nullptr);
        text = BdatGetStrByTableKey("MNU_kyeassign", "help", 47);
        LayoutSetTextBoxFmtValue(mLayout, "txt_close00", text, nullptr);

        // Close button icon (row 47 of the key-assign table), sized to its texture.
        {
            u16 file = BdatGetU16ByTableKey("MNU_kyeassign",
                                            cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1", 47);
            char* texName = MakeTplNameSysFile(file);
            TPLPalette* tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr);
            if (tex != nullptr) {
                PaneSetTexPaletteByName(mLayout, "pic_btn00", tex);
                TPLHeader* header = tex->descriptorArray->textureHeader;
                u16 width = header->width;
                u16 height = header->height;
                nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("pic_btn00", true);
                if (pane != nullptr) {
                    nw4r::lyt::Size btn00Size(width, height);
                    pane->SetSize(btn00Size);
                }
            }
        }

        // Party-menu button: only once the party menu is unlocked.
        if (isPartyMenuLocked()) {
            mLayout->GetRootPane()->FindPaneByName("txt_pt", true)->SetVisible(false);
            mLayout->GetRootPane()->FindPaneByName("pic_btn01", true)->SetVisible(false);
        } else {
            text = BdatGetStrByTableKey("MNU_kyeassign", "help", 46);
            LayoutSetTextBoxFmtValue(mLayout, "txt_pt", text, nullptr);
            u16 file = BdatGetU16ByTableKey("MNU_kyeassign",
                                            cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1", 46);
            char* texName = MakeTplNameSysFile(file);
            TPLPalette* tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr);
            if (tex != nullptr) {
                PaneSetTexPaletteByName(mLayout, "pic_btn01", tex);
                TPLHeader* header = tex->descriptorArray->textureHeader;
                u16 width = header->width;
                u16 height = header->height;
                nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("pic_btn01", true);
                if (pane != nullptr) {
                    nw4r::lyt::Size btn01Size(width, height);
                    pane->SetSize(btn01Size);
                }
            }
        }

        // The members in front and in reserve; a free place shows nothing.
        updatePartyList(0);
        u8 count = getPartyCount();
        char paneName[0x20];
        for (u8 i = 0; i < 7; i++) {
            if (i >= count) {
                if (i < 3) {
                    sprintf(paneName, "pic_bm%02d_bs", i + 1);
                } else {
                    sprintf(paneName, "pic_rs%02d_bs", i - 2);
                }
                nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(paneName, true);
                if (pane != nullptr) {
                    pane->SetVisible(false);
                }
            } else {
                u8 pc = getPartyPcId(i);
                if (i < 3) {
                    sprintf(paneName, "pic_bm%02d_fc", i + 1);
                } else {
                    sprintf(paneName, "pic_rs%02d_fc", i - 2);
                }
                u16 file = BdatGetU16Direct(cf::CfBdat::spBtlPcListFileData, "icon_type2", pc);
                TPLPalette* tex = (TPLPalette*)mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(file), nullptr);
                if (tex != nullptr) {
                    PaneSetTexPaletteByName(mLayout, paneName, tex);
                }
            }
        }

        // The guests.
        u8 affinityCount = getPartyNpcCount();
        for (u8 i = 0; i < 3; i++) {
            if (i >= affinityCount) {
                sprintf(paneName, "pic_gs%02d_bs", i + 1);
                nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(paneName, true);
                if (pane != nullptr) {
                    pane->SetVisible(false);
                }
            } else {
                u8 npc = getPartyNpcId(i);
                sprintf(paneName, "pic_gs%02d_fc", i + 1);
                u16 file = BdatGetU16Direct(cf::CfBdat::spFldNpcListFileData, "rlt_texture", npc);
                TPLPalette* tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(file), nullptr);
                if (tex != nullptr) {
                    PaneSetTexPaletteByName(mLayout, paneName, tex);
                }
            }
        }

        mScene->addRenderCB(this, 10, 0);
        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}

void CMenuPTChangeNotice::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) {
        return;
    }
    if (isMenuEnabled() && mLayout != nullptr && !(gmGameFlags & GAME_MASK_BUSY)) {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);
        drawLayout(mLayout, &drawInfo, 0, 1);
    }
}

CMenuPTChangeNotice* CMenuPTChangeNotice::create(CProcess* parent, CScn* scene) {
    if (CMenuPTChangeNotice::sInstance != nullptr) {
        return nullptr;
    }
    CMenuPTChangeNotice::sInstance = new (CWorkThreadSystem::getWorkMem()) CMenuPTChangeNotice(scene);
    CMenuPTChangeNotice::sInstance->Regist(parent, false);
    return CMenuPTChangeNotice::sInstance;
}

bool CMenuPTChangeNotice::isCreated() { return sInstance != nullptr; }

// Play the in animation; once it has run, wait for input.
void CMenuPTChangeNotice::moveOpen() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mState = PT_NOTICE_STATE_WAITING;
    }
}

// Wait for input: confirm just closes the notice; the second button closes
// it and opens the party menu, when the party menu is available.
void CMenuPTChangeNotice::moveWait() {
    if (CMenuTutorial::isCreated()) {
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
            mRemoveRequest = true;
            CUICfManager::queuePTStateMenu();
        }
    }
}

// Play the in animation backwards; once it is back at the start, ask the
// window manager to close the notice.
void CMenuPTChangeNotice::moveClose() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mRemoveRequest = true;
    }
}
