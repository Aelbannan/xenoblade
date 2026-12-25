// The kizuna talk screen.

#include "kyoshin/menu/CMenuKizunaTalk.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "functions.hpp"
#include "monolib/device/CDeviceFile.hpp"

#include "monolib/util/MemManager.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/work/CEventFile.hpp"
#include <nw4r/lyt.h>
#include <revolution/tpl/TPL.h>
#include <new>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <types.h>

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuKizunaTalk* CMenuKizunaTalk::sInstance;
BdatHeader* sKizunaBdatTable;  // BDAT character table (JNL_kizunalist)

CMenuKizunaTalk::CMenuKizunaTalk(CScn* scene, u32 charId)
    : mScene(scene), mMemRegion(), mFile1(nullptr), mFile2(nullptr), mArcAccessor(nullptr),
      mAnim(nullptr), mCharId(charId), mPage(1), mMoveState(MOVE_STATE_INIT), mWindowState(KIZUNA_TALK_WINDOW_STATE_TALK), mCur(),
      mSysWin(0) {}

CMenuKizunaTalk::~CMenuKizunaTalk() {}

void CMenuKizunaTalk::Init() {
    mFile2 = CDeviceFile::readCommonArchiveFile(
        KyoshinHeap::getMenuBdatBuffer(), "common/jp/bdat_menu_kzn.bin", this, 0, 0);
    setGameFlag(mCharId + FLAG_KIZUNA_TALK, 1);
}

void CMenuKizunaTalk::Term() {
    CDeviceVI::waitForDrawDone();
    CBdat::clearEntry(2);
    closeFileHandle(&mFile1);
    closeFileHandle(&mFile2);

    mScene->removeRenderCB(this);

    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }

    releaseArcResourceAccessor(mArcAccessor);
    mArcAccessor = nullptr;
    mSysWin.termLayout();

    mCur.cleanup();

    sKizunaBdatTable = nullptr;
    mMemRegion.deleteRegion();
    CMenuKizunaTalk::sInstance = nullptr;
}

void CMenuKizunaTalk::Move() {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0)
        return;

    switch (mMoveState) {
    case MOVE_STATE_INIT:
        kickoffWindow();
        break;
    case MOVE_STATE_LOADING:
        updateWindow();
        break;
    case MOVE_STATE_OPENING:
        advanceWindow();
        break;
    case MOVE_STATE_INPUT:
        drivePad();
        break;
    case MOVE_STATE_CLOSING:
        pollReady();
        break;
    }

    if (mMoveState == MOVE_STATE_LOADING)
        return;
    // The talk layout animates itself once built; until then the system
    // window (and its cursor on the choice page) runs instead.
    if (mLayout != nullptr) {
        mLayout->Animate();
    } else {
        mSysWin.dispatchPhase();
        if (mWindowState == KIZUNA_TALK_WINDOW_STATE_LEAVE)
            mCur.Update();
    }
}

void CMenuKizunaTalk::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0)
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    if (mLayout != nullptr) {
        drawLayout(mLayout, &drawInfo, 0, 1);
    } else {
        mSysWin.drawLayout(&drawInfo);
        if (mWindowState == KIZUNA_TALK_WINDOW_STATE_LEAVE && mPage >= 0)
            mCur.DrawLayout(&drawInfo);
    }
}

CMenuKizunaTalk* CMenuKizunaTalk::create(CProcess* parent, CScn* scene, u32 charId) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    mtl::ALLOC_HANDLE mem = CWorkThreadSystem::getWorkMem();
    CMenuKizunaTalk::sInstance = new (mem) CMenuKizunaTalk(scene, charId);
    sInstance->Regist(parent, false);
    return CMenuKizunaTalk::sInstance;
}

bool CMenuKizunaTalk::isCreated() { return sInstance != nullptr; }

// Loads what the state needs: a window with a message, the picture of the conditions, or a window with a choice.
void CMenuKizunaTalk::kickoffWindow() {
    if (sKizunaBdatTable == nullptr) {
        return;
    }
    mMoveState = MOVE_STATE_LOADING;
    checkGate();
    switch (mWindowState) {
    case KIZUNA_TALK_WINDOW_STATE_TALK:
        mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
        mSysWin.loadSystemArc();
        break;
    case KIZUNA_TALK_WINDOW_STATE_LOAD: {
        mFile1 =
            CDeviceFile::readFile(
                mtl::MemManager::getHandleMEM2(), "menu/jp/KizunaTalk.arc",
                this, 0, 0);
        break;
    }
    case KIZUNA_TALK_WINDOW_STATE_LEAVE: {
        // Direction 3: same construct/copy/destroy cycle, followed by
        // seeding the cursor from the shared arc resource accessor.
        mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_SELECT_DOUBLE);
        mSysWin.loadSystemArc();

        mCur = CCur18(CUICfManager::getArcResourceAccessor());
        mCur.initLayout();
        break;
    }
    }
}

// Opens it.
void CMenuKizunaTalk::updateWindow() {
    switch (mWindowState) {
    case KIZUNA_TALK_WINDOW_STATE_TALK:
        if (mSysWin.isReady() == 0) {
            return;
        }
        mSysWin.setKindContent(BdatTouchStringCell("MNU_sysmes", "name", 0x24), nullptr);
        mSysWin.applyKind(1);
        mSysWin.open();
        break;
    case KIZUNA_TALK_WINDOW_STATE_LOAD:
        if (mLayout == nullptr) {
            return;
        }
        playUISound(0xd);
        break;
    case KIZUNA_TALK_WINDOW_STATE_LEAVE:
        if (mSysWin.isReady() == 0) {
            return;
        }
        char* kindText = BdatTouchStringCell("MNU_sysmes", "name", 0x2a);
        char* titleText = BdatGetPtrDirect(sKizunaBdatTable, "title", mCharId);
        char* choiceA = BdatTouchStringCell("MNU_sysmes", "name", 0x2c);
        char* choiceB = BdatTouchStringCell("MNU_sysmes", "name", 0x2d);
        mSysWin.setKindContent(kindText, titleText);
        mSysWin.setTwoTextValues(choiceA, choiceB);
        mSysWin.applyKind(0);
        mSysWin.open();
        break;
    }
    mMoveState = MOVE_STATE_OPENING;
    mScene->addRenderCB(this, 0xd, 0);
}

// Waits until it is open.
void CMenuKizunaTalk::advanceWindow() {
    switch (mWindowState) {
    case KIZUNA_TALK_WINDOW_STATE_TALK:
        if (mSysWin.isIdle() != 0) {
            mMoveState = MOVE_STATE_INPUT;
        }
        break;
    case KIZUNA_TALK_WINDOW_STATE_LOAD:
        if (advanceAnimTransform(mAnim, 1.0f) != 0) {
            mMoveState = MOVE_STATE_INPUT;
        }
        break;
    case KIZUNA_TALK_WINDOW_STATE_LEAVE:
        if (mSysWin.isIdle() != 0) {
            mMoveState = MOVE_STATE_INPUT;
            mCur.SetVisible(1);
            mCur.setRootPaneTranslate(&CSysWin::getPaneScreenPos(&mSysWin, (u8)mPage));
        }
        break;
    }
}

// Input while it is open; the choice has two answers.
void CMenuKizunaTalk::drivePad() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 cancel, confirm, left, right;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 pressed = pad->mPad.mPressedButtonFlags;
        u32 turbo = pad->mTurboPressButtonFlags;
        cancel = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        confirm = (turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        left = (pressed >> 21) & 1;
        right = (pressed >> 22) & 1;
    } else {
        u32 pressed = pad->mPad.mPressedButtonFlags;
        u32 turbo = pad->mTurboPressButtonFlags;
        cancel = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        confirm = (turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        left = (pressed >> 4) & 1;
        right = (pressed >> 5) & 1;
    }

    switch (mWindowState) {
    case KIZUNA_TALK_WINDOW_STATE_TALK:
        if (left != 0) {
            mSelectNum = 2;
            playUISound(3);
            mMoveState = MOVE_STATE_CLOSING;
            mSysWin.close();
        } else if (right != 0) {
            mSelectNum = 2;
            mMoveState = MOVE_STATE_CLOSING;
            playUISound(6);
            mSysWin.close();
        }
        break;
    case KIZUNA_TALK_WINDOW_STATE_LOAD:
        if (left != 0) {
            mSelectNum = 2;
            playUISound(3);
            mMoveState = MOVE_STATE_CLOSING;
        } else if (right != 0) {
            mSelectNum = 2;
            mMoveState = MOVE_STATE_CLOSING;
            playUISound(6);
        }
        break;
    case KIZUNA_TALK_WINDOW_STATE_LEAVE:
        if (cancel != 0) {
            // Cancel: move the cursor page up (wrap below 0 to 1).
            mPage = (s8)(mPage - 1);
            if (mPage < 0) mPage = 1;
            playUISound(1);
            nw4r::math::VEC3 cursorPos = CSysWin::getPaneScreenPos(&mSysWin, (u8)mPage);
            mCur.setRootPaneTranslate(&cursorPos);
        } else if (confirm != 0) {
            // Confirm: move the cursor page down (wrap over 1 to 0).
            mPage = (s8)(mPage + 1);
            if (mPage > 1) mPage = 0;
            playUISound(1);
            nw4r::math::VEC3 cursorPos = CSysWin::getPaneScreenPos(&mSysWin, (u8)mPage);
            mCur.setRootPaneTranslate(&cursorPos);
        } else if (left != 0) {
            // Left: confirm the current page and advance the window.
            mSelectNum = mPage + 1;
            if (mPage == 0) {
                playUISound(0x37);
            } else {
                playUISound(3);
            }
            mMoveState = MOVE_STATE_CLOSING;
            mSysWin.close();
            mCur.SetVisible(0);
        } else if (right != 0) {
            mSelectNum = 2;
            mMoveState = MOVE_STATE_CLOSING;
            playUISound(6);
            mSysWin.close();
            mCur.SetVisible(0);
        }
        break;
    }
}

// Waits until it has closed.
void CMenuKizunaTalk::pollReady() {
    switch (mWindowState) {
    case KIZUNA_TALK_WINDOW_STATE_TALK:
        if (mSysWin.isIdle() != 0) {
            mRemoveRequest = 1;
        }
        break;
    case KIZUNA_TALK_WINDOW_STATE_LOAD:
        if (AnimRewindFrame(mAnim, 1.0f) != 0) {
            mRemoveRequest = 1;
        }
        break;
    case KIZUNA_TALK_WINDOW_STATE_LEAVE:
        if (mSysWin.isIdle() != 0) {
            mRemoveRequest = 1;
        }
        break;
    }
}

// Whether the talk can start: the story is far enough, both characters are in front, their affinity is high
// enough and it is the right time of day. Character 8 takes the place of character 3 late in the story.
void CMenuKizunaTalk::checkGate() {
    u16 total = BdatGetU16Direct(sKizunaBdatTable, "flag", mCharId);
    if ((u32)(u16)total <= getGameFlag(FLAG_SCENARIO)) {
        u32 firstInParty = 0, secondInParty = 0, affinityReached = 0, timeFits = 0;
        u8 pcId1 = BdatGetU8Direct(sKizunaBdatTable, "chara_01", mCharId);
        u8 pcId2 = BdatGetU8Direct(sKizunaBdatTable, "chara_02", mCharId);
        u16 neededAffinity = BdatGetU16Direct(sKizunaBdatTable, "friendly", mCharId);
        u8 timeOfDay = BdatGetU8Direct(sKizunaBdatTable, "time", mCharId);
        if (getGameFlag(FLAG_SCENARIO) >= 0x113) {
            if ((u8)pcId1 == 3) pcId1 = 8;
            if ((u8)pcId2 == 3) pcId2 = 8;
        }
        int* list = cf::CtrlObjectParamWork::getSlots()->ids.arr1;
        for (u32 i = 0; i < 3; i++) {
            u32 v = (u32)list[i];
            if (pcId1 == v) {
                firstInParty = 1;
            } else if (pcId2 == v) {
                secondInParty = 1;
            }
        }
        if ((u16)neededAffinity <= (u16)LookupRelateValue((u8)pcId1, (u8)pcId2)) affinityReached = 1;
        u8 cur = (u8)getClockTimeOfDay();
        if ((u8)timeOfDay == 0 || (u8)timeOfDay == cur) timeFits = 1;
        if (firstInParty != 0 && secondInParty != 0 && affinityReached != 0 && timeFits != 0) {
            mWindowState = KIZUNA_TALK_WINDOW_STATE_LEAVE;
        } else {
            mWindowState = KIZUNA_TALK_WINDOW_STATE_LOAD;
        }
    } else {
        mWindowState = KIZUNA_TALK_WINDOW_STATE_TALK;
    }
}

// The picture of the conditions, then the table of the talks.
bool CMenuKizunaTalk::OnFileEvent(CEventFile* evt) {
    CFileHandle* handle = evt->mFileHandle;
    if (mFile1 == handle) {
        mtl::ALLOC_HANDLE mem2 = mtl::MemManager::getHandleMEM2();
        mMemRegion.createRegion(
            mem2, 0x2000, "CMenuKizunaTalk", 0);
        CLayoutRegionScope regionHandle(&mMemRegion);
        u8* data = mFile1->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcAccessor = CLibLayout::createArcResourceAccessor();
        mArcAccessor->Attach(data, "arc");
        buildLayout(&mLayout, mArcAccessor, "mf70_cf60_syswin04.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnim, mArcAccessor, "mf70_cf60_syswin04_in.brlan");

        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(rootPane, fontObj->getFont());

        u8 charName = BdatGetU8Direct(sKizunaBdatTable, "chara_01", mCharId);
        u8 charName2 = BdatGetU8Direct(sKizunaBdatTable, "chara_02", mCharId);
        u16 rank = BdatGetU16Direct(sKizunaBdatTable, "friendly", mCharId);
        u8 affinity = BdatGetU8Direct(sKizunaBdatTable, "time", mCharId);

        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes01",
                      BdatTouchStringCell("MNU_sysmes", "name", 0x25), nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02",
                      BdatTouchStringCell("MNU_sysmes", "name", 0x26), nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes03",
                      BdatTouchStringCell("MNU_sysmes", "name", 0x28), nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04",
                      BdatTouchStringCell("MNU_sysmes", "name", 0x27), nullptr);
        char* text = BdatTouchStringCell("BTL_pclist", "name", charName);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_00", text, nullptr);
        text = BdatTouchStringCell("BTL_pclist", "name", charName2);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_01", text, nullptr);

        // Rank text ladder: pick the portrait texture by the rank value.
        TPLPalette* rankTex;
        if (rank < 0x3e8) {
            rankTex = static_cast<TPLPalette*>(
                mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_e00.tpl", nullptr));
        } else if (rank < 0x7d0) {
            rankTex = static_cast<TPLPalette*>(
                mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_d00.tpl", nullptr));
        } else if (rank < 0xbb8) {
            rankTex = static_cast<TPLPalette*>(
                mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_c00.tpl", nullptr));
        } else if (rank < 0x1388) {
            rankTex = static_cast<TPLPalette*>(
                mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_b00.tpl", nullptr));
        } else {
            rankTex = static_cast<TPLPalette*>(
                mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_a00.tpl", nullptr));
        }
        if (rankTex != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_kizicon", rankTex);
        }

        // Affinity rank name text.
        switch (affinity) {
        case 0: text = BdatTouchStringCell("MNU_sysmes", "name", 0x23); break;
        case 1: text = BdatTouchStringCell("MNU_sysmes", "name", 0x1f); break;
        case 2: text = BdatTouchStringCell("MNU_sysmes", "name", 0x20); break;
        case 3: text = BdatTouchStringCell("MNU_sysmes", "name", 0x21); break;
        case 4: text = BdatTouchStringCell("MNU_sysmes", "name", 0x22); break;
        }
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_00", text, nullptr);

        char* talkText = BdatTouchStringCell("MNU_kyeassign", "help", 0x2c);
        LayoutSetTextBoxFmtValue(mLayout, "txt_close00", talkText, nullptr);

        // The classic controller has its own picture.
        const char* name = cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1";
        u16 msgId = BdatGetU16ByTableKey("MNU_kyeassign", name, 0x2c);
        char* texName = MakeTplNameSysFile((u32)msgId);
        nw4r::lyt::ArcResourceAccessor* sys = CUICfManager::getArcResourceAccessor();
        TPLPalette* tex = static_cast<TPLPalette*>(
            sys->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
        if (tex != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_btn00", tex);
            u16 w = tex->descriptorArray[0].textureHeader->width;
            u16 h = tex->descriptorArray[0].textureHeader->height;
            nw4r::lyt::Pane* picPane = mLayout->GetRootPane()->FindPaneByName("pic_btn00", true);
            if (picPane != nullptr) {
                // Size the picture pane from the texture's u16 dimensions.
                nw4r::lyt::Size size;
                size.width = (f32)w;
                size.height = (f32)h;
                picPane->SetSize(size);
            }
        }

        mAnim->SetFrame(0.0f);
        mLayout->Animate(0);
        mFile1 = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    if (mFile2 == handle) {
        u8* bdatData = mFile2->getData();
        CBdat::setBdatEntry(2, bdatData);
        sKizunaBdatTable = CBdat::getInstance()->getFP("JNL_kizunalist");
        mFile2 = nullptr;
        return true;
    }
    return false;
}

