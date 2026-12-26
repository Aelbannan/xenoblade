// The kizuna talk screen.

#include "kyoshin/menu/CMenuKizunaTalk.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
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
#include "kyoshin/MenuUtil.hpp"
#include <types.h>

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuKizunaTalk* CMenuKizunaTalk::sInstance;
BdatHeader* sKizunaBdatTable;  // JNL_kizunalist, a row for each talk

CMenuKizunaTalk::CMenuKizunaTalk(CScn* scene, u32 talkId)
    : mScene(scene), mMemRegion(), mArcFile(nullptr), mBdatFile(nullptr), mArcAccessor(nullptr),
      mAnim(nullptr), mTalkId(talkId), mAnswer(1), mMoveState(MOVE_STATE_INIT), mWindowState(KIZUNA_TALK_TOO_EARLY), mCur(),
      mSysWin(0) {}

CMenuKizunaTalk::~CMenuKizunaTalk() {}

void CMenuKizunaTalk::Init() {
    mBdatFile = CDeviceFile::readFileToBuffer(
        KyoshinHeap::getMenuBdatBuffer(), "common/jp/bdat_menu_kzn.bin", this, 0, 0);
    setGameFlag(mTalkId + FLAG_KIZUNA_TALK, 1);
}

void CMenuKizunaTalk::Term() {
    CDeviceVI::waitForDrawDone();
    CBdat::clearEntry(2);
    closeFileHandle(&mArcFile);
    closeFileHandle(&mBdatFile);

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
    if (!isMenuEnabled())
        return;

    switch (mMoveState) {
    case MOVE_STATE_INIT:
        load();
        break;
    case MOVE_STATE_LOADING:
        beginOpen();
        break;
    case MOVE_STATE_OPENING:
        waitOpen();
        break;
    case MOVE_STATE_INPUT:
        handleInput();
        break;
    case MOVE_STATE_CLOSING:
        waitClose();
        break;
    }

    if (mMoveState == MOVE_STATE_LOADING)
        return;
    // The conditions have a layout of their own, the others use the system window.
    if (mLayout != nullptr) {
        mLayout->Animate();
    } else {
        mSysWin.dispatchPhase();
        if (mWindowState == KIZUNA_TALK_QUESTION)
            mCur.Update();
    }
}

void CMenuKizunaTalk::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled())
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    if (mLayout != nullptr) {
        drawLayout(mLayout, &drawInfo, 0, 1);
    } else {
        mSysWin.drawLayout(&drawInfo);
        if (mWindowState == KIZUNA_TALK_QUESTION && mAnswer >= 0)
            mCur.DrawLayout(&drawInfo);
    }
}

CMenuKizunaTalk* CMenuKizunaTalk::create(CProcess* parent, CScn* scene, u32 talkId) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    mtl::ALLOC_HANDLE mem = CWorkThreadSystem::getWorkMem();
    CMenuKizunaTalk::sInstance = new (mem) CMenuKizunaTalk(scene, talkId);
    sInstance->Regist(parent, false);
    return CMenuKizunaTalk::sInstance;
}

bool CMenuKizunaTalk::isCreated() { return sInstance != nullptr; }

// Loads what is shown: a message, the picture of the conditions, or a question.
void CMenuKizunaTalk::load() {
    if (sKizunaBdatTable == nullptr) {
        return;
    }
    mMoveState = MOVE_STATE_LOADING;
    checkConditions();
    switch (mWindowState) {
    case KIZUNA_TALK_TOO_EARLY:
        mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
        mSysWin.loadSystemArc();
        break;
    case KIZUNA_TALK_CONDITIONS: {
        mArcFile =
            CDeviceFile::readFile(
                mtl::MemManager::getHandleMEM2(), "menu/jp/KizunaTalk.arc",
                this, 0, 0);
        break;
    }
    case KIZUNA_TALK_QUESTION: {
        mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_SELECT_DOUBLE);
        mSysWin.loadSystemArc();

        mCur = CCur18(CUICfManager::getArcResourceAccessor());
        mCur.initLayout();
        break;
    }
    }
}

// Opens it.
void CMenuKizunaTalk::beginOpen() {
    switch (mWindowState) {
    case KIZUNA_TALK_TOO_EARLY:
        if (!mSysWin.isReady()) {
            return;
        }
        mSysWin.setKindContent(BdatGetStrByTableKey("MNU_sysmes", "name", 0x24), nullptr);
        mSysWin.applyKind(1);
        mSysWin.open();
        break;
    case KIZUNA_TALK_CONDITIONS:
        if (mLayout == nullptr) {
            return;
        }
        playUISound(0xd);
        break;
    case KIZUNA_TALK_QUESTION:
        if (!mSysWin.isReady()) {
            return;
        }
        char* kindText = BdatGetStrByTableKey("MNU_sysmes", "name", 0x2a);
        char* titleText = BdatGetStrDirect(sKizunaBdatTable, "title", mTalkId);
        char* choiceA = BdatGetStrByTableKey("MNU_sysmes", "name", 0x2c);
        char* choiceB = BdatGetStrByTableKey("MNU_sysmes", "name", 0x2d);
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
void CMenuKizunaTalk::waitOpen() {
    switch (mWindowState) {
    case KIZUNA_TALK_TOO_EARLY:
        if (mSysWin.isIdle()) {
            mMoveState = MOVE_STATE_INPUT;
        }
        break;
    case KIZUNA_TALK_CONDITIONS:
        if (advanceAnimTransform(mAnim, 1.0f) != 0) {
            mMoveState = MOVE_STATE_INPUT;
        }
        break;
    case KIZUNA_TALK_QUESTION:
        if (mSysWin.isIdle()) {
            mMoveState = MOVE_STATE_INPUT;
            mCur.SetVisible(1);
            mCur.setRootPaneTranslate(&CSysWin::getPaneScreenPos(&mSysWin, (u8)mAnswer));
        }
        break;
    }
}

// Input while it is open; the question has two answers.
void CMenuKizunaTalk::handleInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 up, down, confirm, cancel;
    if (cf::CfGameManager::isClassicController(-1)) {
        u32 pressed = pad->mPad.mPressedButtonFlags;
        u32 turbo = pad->mTurboPressButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        confirm = (pressed >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pressed >> PAD_INPUT_CLASSIC_B) & 1;
    } else {
        u32 pressed = pad->mPad.mPressedButtonFlags;
        u32 turbo = pad->mTurboPressButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        confirm = (pressed >> PAD_INPUT_CORE_A) & 1;
        cancel = (pressed >> PAD_INPUT_CORE_B) & 1;
    }

    switch (mWindowState) {
    case KIZUNA_TALK_TOO_EARLY:
        if (confirm != 0) {
            mSelectNum = 2;
            playUISound(3);
            mMoveState = MOVE_STATE_CLOSING;
            mSysWin.close();
        } else if (cancel != 0) {
            mSelectNum = 2;
            mMoveState = MOVE_STATE_CLOSING;
            playUISound(6);
            mSysWin.close();
        }
        break;
    case KIZUNA_TALK_CONDITIONS:
        if (confirm != 0) {
            mSelectNum = 2;
            playUISound(3);
            mMoveState = MOVE_STATE_CLOSING;
        } else if (cancel != 0) {
            mSelectNum = 2;
            mMoveState = MOVE_STATE_CLOSING;
            playUISound(6);
        }
        break;
    case KIZUNA_TALK_QUESTION:
        if (up != 0) {
            mAnswer = (s8)(mAnswer - 1);
            if (mAnswer < 0) mAnswer = 1;
            playUISound(1);
            nw4r::math::VEC3 cursorPos = CSysWin::getPaneScreenPos(&mSysWin, (u8)mAnswer);
            mCur.setRootPaneTranslate(&cursorPos);
        } else if (down != 0) {
            mAnswer = (s8)(mAnswer + 1);
            if (mAnswer > 1) mAnswer = 0;
            playUISound(1);
            nw4r::math::VEC3 cursorPos = CSysWin::getPaneScreenPos(&mSysWin, (u8)mAnswer);
            mCur.setRootPaneTranslate(&cursorPos);
        } else if (confirm != 0) {
            mSelectNum = mAnswer + 1;
            if (mAnswer == 0) {
                playUISound(0x37);
            } else {
                playUISound(3);
            }
            mMoveState = MOVE_STATE_CLOSING;
            mSysWin.close();
            mCur.SetVisible(0);
        } else if (cancel != 0) {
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
void CMenuKizunaTalk::waitClose() {
    switch (mWindowState) {
    case KIZUNA_TALK_TOO_EARLY:
        if (mSysWin.isIdle()) {
            mRemoveRequest = true;
        }
        break;
    case KIZUNA_TALK_CONDITIONS:
        if (AnimRewindFrame(mAnim, 1.0f) != 0) {
            mRemoveRequest = true;
        }
        break;
    case KIZUNA_TALK_QUESTION:
        if (mSysWin.isIdle()) {
            mRemoveRequest = true;
        }
        break;
    }
}

// Whether the talk can start: the story is far enough, both characters are in front, their affinity is high
// enough and it is the right time of day. Late in the story the Mechon Fiora takes the place of Fiora.
void CMenuKizunaTalk::checkConditions() {
    u16 scenario = BdatGetU16Direct(sKizunaBdatTable, "flag", mTalkId);
    if ((u32)(u16)scenario <= getGameFlag(FLAG_SCENARIO)) {
        u32 firstInParty = 0, secondInParty = 0, affinityReached = 0, timeFits = 0;
        u8 pcId1 = BdatGetU8Direct(sKizunaBdatTable, "chara_01", mTalkId);
        u8 pcId2 = BdatGetU8Direct(sKizunaBdatTable, "chara_02", mTalkId);
        u16 neededAffinity = BdatGetU16Direct(sKizunaBdatTable, "friendly", mTalkId);
        u8 timeOfDay = BdatGetU8Direct(sKizunaBdatTable, "time", mTalkId);
        if (getGameFlag(FLAG_SCENARIO) >= 0x113) {
            if ((u8)pcId1 == cf::CHARA_FIORA) pcId1 = cf::CHARA_FIORA_MECHON;
            if ((u8)pcId2 == cf::CHARA_FIORA) pcId2 = cf::CHARA_FIORA_MECHON;
        }
        int* list = cf::CtrlObjectParamWork::getSlots()->ids.battle;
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
            mWindowState = KIZUNA_TALK_QUESTION;
        } else {
            mWindowState = KIZUNA_TALK_CONDITIONS;
        }
    } else {
        mWindowState = KIZUNA_TALK_TOO_EARLY;
    }
}

// The picture of the conditions, then the table of the talks.
bool CMenuKizunaTalk::OnFileEvent(CEventFile* evt) {
    CFileHandle* handle = evt->mFileHandle;
    if (mArcFile == handle) {
        mtl::ALLOC_HANDLE mem2 = mtl::MemManager::getHandleMEM2();
        mMemRegion.createRegion(
            mem2, 0x2000, "CMenuKizunaTalk", 0);
        CLayoutRegionScope regionHandle(&mMemRegion);
        u8* data = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcAccessor = CLibLayout::createArcResourceAccessor();
        mArcAccessor->Attach(data, "arc");
        buildLayout(&mLayout, mArcAccessor, "mf70_cf60_syswin04.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnim, mArcAccessor, "mf70_cf60_syswin04_in.brlan");

        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(rootPane, fontObj->getFont());

        u8 pcId1 = BdatGetU8Direct(sKizunaBdatTable, "chara_01", mTalkId);
        u8 pcId2 = BdatGetU8Direct(sKizunaBdatTable, "chara_02", mTalkId);
        u16 neededAffinity = BdatGetU16Direct(sKizunaBdatTable, "friendly", mTalkId);
        u8 timeOfDay = BdatGetU8Direct(sKizunaBdatTable, "time", mTalkId);

        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes01",
                      BdatGetStrByTableKey("MNU_sysmes", "name", 0x25), nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02",
                      BdatGetStrByTableKey("MNU_sysmes", "name", 0x26), nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes03",
                      BdatGetStrByTableKey("MNU_sysmes", "name", 0x28), nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04",
                      BdatGetStrByTableKey("MNU_sysmes", "name", 0x27), nullptr);
        char* text = BdatGetStrByTableKey("BTL_pclist", "name", pcId1);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_00", text, nullptr);
        text = BdatGetStrByTableKey("BTL_pclist", "name", pcId2);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_01", text, nullptr);

        // The picture of the affinity that is needed.
        TPLPalette* affinityTex;
        if (neededAffinity < 0x3e8) {
            affinityTex = static_cast<TPLPalette*>(
                mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_e00.tpl", nullptr));
        } else if (neededAffinity < 0x7d0) {
            affinityTex = static_cast<TPLPalette*>(
                mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_d00.tpl", nullptr));
        } else if (neededAffinity < 0xbb8) {
            affinityTex = static_cast<TPLPalette*>(
                mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_c00.tpl", nullptr));
        } else if (neededAffinity < 0x1388) {
            affinityTex = static_cast<TPLPalette*>(
                mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_b00.tpl", nullptr));
        } else {
            affinityTex = static_cast<TPLPalette*>(
                mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_a00.tpl", nullptr));
        }
        if (affinityTex != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_kizicon", affinityTex);
        }

        // The time of day.
        switch (timeOfDay) {
        case 0: /* any */ text = BdatGetStrByTableKey("MNU_sysmes", "name", 0x23); break;
        case TIME_OF_DAY_MORNING: text = BdatGetStrByTableKey("MNU_sysmes", "name", 0x1f); break;
        case TIME_OF_DAY_DAY: text = BdatGetStrByTableKey("MNU_sysmes", "name", 0x20); break;
        case TIME_OF_DAY_EVENING: text = BdatGetStrByTableKey("MNU_sysmes", "name", 0x21); break;
        case TIME_OF_DAY_NIGHT: text = BdatGetStrByTableKey("MNU_sysmes", "name", 0x22); break;
        }
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_00", text, nullptr);

        char* closeText = BdatGetStrByTableKey("MNU_kyeassign", "help", 0x2c);
        LayoutSetTextBoxFmtValue(mLayout, "txt_close00", closeText, nullptr);

        // The classic controller has its own picture.
        const char* name = cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1";
        u16 fileId = BdatGetU16ByTableKey("MNU_kyeassign", name, 0x2c);
        char* texName = MakeTplNameSysFile((u32)fileId);
        nw4r::lyt::ArcResourceAccessor* sys = CUICfManager::getArcResourceAccessor();
        TPLPalette* tex = static_cast<TPLPalette*>(
            sys->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
        if (tex != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_btn00", tex);
            u16 w = tex->descriptorArray[0].textureHeader->width;
            u16 h = tex->descriptorArray[0].textureHeader->height;
            nw4r::lyt::Pane* picPane = mLayout->GetRootPane()->FindPaneByName("pic_btn00", true);
            if (picPane != nullptr) {
                nw4r::lyt::Size size;
                size.width = (f32)w;
                size.height = (f32)h;
                picPane->SetSize(size);
            }
        }

        mAnim->SetFrame(0.0f);
        mLayout->Animate(0);
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    if (mBdatFile == handle) {
        u8* bdatData = mBdatFile->getData();
        CBdat::setBdatEntry(2, bdatData);
        sKizunaBdatTable = CBdat::getInstance()->getFP("JNL_kizunalist");
        mBdatFile = nullptr;
        return true;
    }
    return false;
}

