

#include "kyoshin/CSimpleEveTalkWin.hpp"
#include "kyoshin/CTagProcessorBase.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"

#include <revolution/gx/GXPixel.h>
#include <string.h>
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/menu/CMenuPause.hpp"
#include "kyoshin/menu/CMenuFade.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"

CSimpleEveTalkWin* spEveTalkWinInstance = nullptr;
u8 sEveTalkWinTerminated = 0;

CSimpleEveTalkWin::CSimpleEveTalkWin(CScn* scene, u32 text, wchar_t* msgBuf, u8 flag)
    : mScene(scene), mTagProcessor(nullptr), mIntroAnim(nullptr), mCursorInAnim(nullptr), mCursorDefAnim(nullptr),
      mMsgBuf(msgBuf), mDefaultAnimSetFlag(flag), mWindowState(WINDOW_STATE_OPENING), mPageAnimState(CSimpleEveTalkWin::EVE_TALK_PAGE_ANIM_START) {
    mObjectId = text;
}

CSimpleEveTalkWin::~CSimpleEveTalkWin() {}

void CSimpleEveTalkWin::Init() {
    mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion((int)mem, 0x4000, "CSimpleEveTalkWin", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);

    CTagProcessorSE* tagProc = new (mem) CTagProcessorSE();
    mTagProcessor = tagProc;

    tagProc->Proc(mMsgBuf, mObjectId, 38.0f, 38.0f);

    if (mTagProcessor->mParam.mCode == TagParam::TAG_PARAM_CODE_FADE) {
        // The message only asks for a fade: no window.
        f32 fadeTime = mTagProcessor->mParam.mFadeTime;
        u8 fadeKind = mTagProcessor->mParam.mFadeKind;
        CUICfManager::createFadeMenu(fadeKind, CMenuFade::COLOR_BLACK, fadeTime, -1.0f,
                      -1.0f);
        mRemoveRequest = true;
        return;
    }

    createWindow();
    setButtonPicture();

    if (mObjectId != 0) {
        // Real message: fill the five name fields from the talk source.
        const char* msgText = findObjectById(mObjectId)->getObjectName();
        showName(msgText);
    } else {
        // No talk source: leave the name fields empty.
        clearName();
    }

    openText();

    // No ctor-flag: start with the cursor animation disabled and the intro
    // animation at frame 1.
    if (mDefaultAnimSetFlag == 0) {
        mLayout->SetAnimationEnable(mCursorInAnim, 0);
        mLayout->SetAnimationEnable(mCursorDefAnim, 0);
        mLayout->SetAnimationEnable(mIntroAnim, 1);
        mIntroAnim->SetFrame(0.0f);
    }

    mLayout->Animate(0);
    mScene->addRenderCB(this, 0xa, 0);
    mMemRegion.validateHeap();
}

void CSimpleEveTalkWin::Term() {
    if (sEveTalkWinTerminated == 0) {
        CDeviceVI::waitForDrawDone();
        mScene->removeRenderCB(this);
        spEveTalkWinInstance = nullptr;
    } else {
        sEveTalkWinTerminated = 0;
    }

    destroyWindow();
}

void CSimpleEveTalkWin::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;
    if (CMenuPause::isInitialized()) return;

    switch (mWindowState) {
    case WINDOW_STATE_OPENING:
        // Opened: the speaker starts to talk.
        if (advanceAnimTransform(mIntroAnim, 1.0f) != 0) {
            cf::CfObjectModel* src = static_cast<cf::CfObjectModel*>(
                findObjectById(mObjectId));
            if (src != nullptr) {
                src->mModel->setTalking(1, 0);
            }
            mLayout->SetAnimationEnable(mCursorDefAnim, 0);
            mLayout->SetAnimationEnable(mIntroAnim, 0);
            mLayout->SetAnimationEnable(mCursorInAnim, 1);
            mWindowState = WINDOW_STATE_MESSAGE;
        }
        break;
    case WINDOW_STATE_MESSAGE:
        // Message advance (tag-processor page logic in CSimpleEveTalkWin::advancePage).
        advancePage();
        break;
    case WINDOW_STATE_CLOSING:
        if (AnimRewindFrame(mIntroAnim, 1.0f) != 0) {
            CDeviceVI::waitForDrawDone();
            mScene->removeRenderCB(this);
            mRemoveRequest = true;
            spEveTalkWinInstance = nullptr;
            mWindowState = WINDOW_STATE_CLOSED;
            sEveTalkWinTerminated = 1;
        }
        break;
    }
    mLayout->Animate(0);
}

void CSimpleEveTalkWin::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled())
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

// An open window gets the new message and 0 is returned.
CSimpleEveTalkWin* CSimpleEveTalkWin::create(CProcess* parent, CScn* scene, u32 text,
                                 const char* msgSrc, u8 flag) {
    wchar_t buf[0x400];
    memset(buf, 0, sizeof(buf));
    Utf8ToWcsCopyFix(msgSrc, buf, 0x400);

    if (spEveTalkWinInstance != nullptr) {
        spEveTalkWinInstance->setReuseText(text, buf);
        return nullptr;
    }

    CSimpleEveTalkWin* obj =
        new (CWorkThreadSystem::getWorkMem()) CSimpleEveTalkWin(scene, text, buf, flag);
    spEveTalkWinInstance = obj;
    obj->Regist(parent, 0);
    return spEveTalkWinInstance;
}

void CSimpleEveTalkWin::setReuseText(u32 textId, wchar_t* msgBuf) {
    mIsBlocking = true;
    mObjectId = textId;
    mMsgBuf = msgBuf;

    destroyWindow();

    // --- rebuild: identical to Init() below this line ---
    mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion((int)mem, 0x4000, "CSimpleEveTalkWin", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);

    CTagProcessorSE* tagProc = new (mem) CTagProcessorSE();
    mTagProcessor = tagProc;

    tagProc->Proc(mMsgBuf, mObjectId, 38.0f, 38.0f);

    if (mTagProcessor->mParam.mCode == TagParam::TAG_PARAM_CODE_FADE) {
        f32 fadeTime = mTagProcessor->mParam.mFadeTime;
        u8 fadeKind = mTagProcessor->mParam.mFadeKind;
        CUICfManager::createFadeMenu(fadeKind, CMenuFade::COLOR_BLACK, fadeTime, -1.0f, -1.0f);
        mRemoveRequest = true;
        return;
    }

    mIntroAnim = nullptr;
    mCursorInAnim = nullptr;
    mCursorDefAnim = nullptr;

    createWindow();

    // Start with the cursor animation disabled and the cursor at frame 1.
    startCursorIn();
    mPageAnimState = EVE_TALK_PAGE_ANIM_START;

    setButtonPicture();

    if (mObjectId != 0) {
        // Real message: fill the five name fields from the talk source, then
        // let the speaker move its mouth.
        const char* msgText = findObjectById(mObjectId)->getObjectName();
        showName(msgText);
        cf::CfObjectModel* src = static_cast<cf::CfObjectModel*>(
                findObjectById(mObjectId));
        if (src != nullptr) {
            src->mModel->setTalking(1, 0);
        }
    } else {
        // No talk source: leave the name fields empty.
        clearName();
    }

    openText();

    mMemRegion.validateHeap();
}

// name-guess: the layout, its animations and its fonts.
void CSimpleEveTalkWin::createWindow() {
    buildLayout(&mLayout, CUICfManager::getArcResourceAccessor(), "mf70_cf01_esywin00.brlyt");
    bindLayoutAnimTransform(mLayout, &mIntroAnim, CUICfManager::getArcResourceAccessor(),
                  "mf70_cf01_esywin00_in.brlan");
    bindLayoutAnimTransform(mLayout, &mCursorInAnim, CUICfManager::getArcResourceAccessor(),
                  "mf70_cf01_esywin00_cursor_in.brlan");
    bindLayoutAnimTransform(mLayout, &mCursorDefAnim, CUICfManager::getArcResourceAccessor(),
                  "mf70_cf01_esywin00_cursor_def.brlan");

    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
    ApplyFontToTxtPanes(rootPane, fontObj->getFont());
}

// name-guess: the button of the controller in use.
void CSimpleEveTalkWin::setButtonPicture() {
    const char* texName;
    if (cf::CfGameManager::isClassicController(-1))
        texName = "mf00_com00_btn30_anim00.tpl";
    else
        texName = "mf00_com00_btn00_anim00.tpl";
    TPLPalette* tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr);
    if (tex != nullptr) {
        PaneSetTexPaletteByName(mLayout, "pic_cursor00", tex);
    }
}

// name-guess: shows the message. Without a speaker the window goes to its default place.
void CSimpleEveTalkWin::openText() {
    // Attach the tag processor to the message text box and show it.
    LayoutSetTextBoxFmtValue(mLayout, "txt_mes", "", nullptr);
    nw4r::lyt::Pane* textPane = mLayout->GetRootPane()->FindPaneByName("txt_mes", 1);
    textPane->SetVisible(true);
    static_cast<nw4r::lyt::TextBox*>(textPane)->SetTagProcessor(mTagProcessor);
    mTagProcessor->layoutEventPage(textPane, nullptr);

    // Without a talk source the window is a bare frame: pin it to its default
    // position.
    if (mObjectId == 0) {
        mLayout->GetRootPane()->SetTranslate(nw4r::math::VEC3(0.0f, 193.0f, 0.0f));
    }
}

// name-guess: frees everything the message uses.
void CSimpleEveTalkWin::destroyWindow() {
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    if (mTagProcessor != nullptr) {
        delete mTagProcessor;
        mTagProcessor = nullptr;
    }
    mMemRegion.deleteRegion();
}

// name-guess: the cursor appears.
void CSimpleEveTalkWin::startCursorIn() {
    mLayout->SetAnimationEnable(mIntroAnim, 0);
    mLayout->SetAnimationEnable(mCursorDefAnim, 0);
    mLayout->SetAnimationEnable(mCursorInAnim, 1);
    mCursorInAnim->SetFrame(0.0f);
}

// name-guess: the name of the speaker, with the four copies that make its outline.
void CSimpleEveTalkWin::showName(const char* name) {
    LayoutSetTextBoxFmtValue(mLayout, "txt_name", name, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_name_r", name, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_name_l", name, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_name_o", name, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_name_u", name, nullptr);
}

// name-guess: leaves the name empty.
void CSimpleEveTalkWin::clearName() {
    LayoutSetTextBoxFmtValue(mLayout, "txt_name", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_name_r", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_name_l", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_name_o", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_name_u", "", nullptr);
}

// The window is open: the tag processor says what the button does.
void CSimpleEveTalkWin::advancePage() {
    nw4r::lyt::TextBox* pane = static_cast<nw4r::lyt::TextBox*>(
        mLayout->GetRootPane()->FindPaneByName("txt_mes", 1));
    CPad* pad = cf::CfGameManager::getCurrentPad();

    // Button A of the controller in use.
    int confirmBtn;
    if (cf::CfGameManager::isClassicController(-1))
        confirmBtn = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CLASSIC_A | PAD_INPUT_FLAG_CLASSIC_B)) != 0;
    else
        confirmBtn = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CORE_A | PAD_INPUT_FLAG_CORE_B)) != 0;

    int result; // a CTagProcessorBase::Result
    if (confirmBtn != 0)
        result = mTagProcessor->pumpMessage(pane);
    else
        result = mTagProcessor->stepMessage(pane);

    if (result == CTagProcessorBase::RESULT_NEXT_PAGE) {
        // The next page: the speaker goes on talking.
        mTagProcessor->nextPage(pane);
        cf::CfObjectModel* src = static_cast<cf::CfObjectModel*>(
                findObjectById(mObjectId));
        if (src != nullptr) {
            src->mModel->setTalking(1, 0);
        }
    } else if (result == CTagProcessorBase::RESULT_WAIT) {
        // The cursor, by mPageAnimState.
        switch (mPageAnimState) {
        case EVE_TALK_PAGE_ANIM_START:
            startCursorIn();
            mPageAnimState = EVE_TALK_PAGE_ANIM_CURSOR_IN;
            break;
        case EVE_TALK_PAGE_ANIM_CURSOR_IN:
            if (advanceAnimTransform(mCursorInAnim, 1.0f) != 0) {
                mLayout->SetAnimationEnable(mIntroAnim, 0);
                mLayout->SetAnimationEnable(mCursorInAnim, 0);
                mLayout->SetAnimationEnable(mCursorDefAnim, 1);
                mCursorDefAnim->SetFrame(0.0f);
                mPageAnimState = EVE_TALK_PAGE_ANIM_CURSOR_DEFAULT;
            }
            break;
        case EVE_TALK_PAGE_ANIM_CURSOR_DEFAULT:
            advanceAnimTransform(mCursorDefAnim, 1.0f);
            break;
        case EVE_TALK_PAGE_ANIM_REWIND:
            if (AnimRewindFrame(mCursorInAnim, 1.0f) != 0) {
                mLayout->SetAnimationEnable(mIntroAnim, 0);
                mLayout->SetAnimationEnable(mCursorDefAnim, 0);
                mLayout->SetAnimationEnable(mCursorInAnim, 1);
                mCursorInAnim->SetFrame(0.0f);
                mPageAnimState = EVE_TALK_PAGE_ANIM_START;
            }
            break;
        }
    } else if (result == CTagProcessorBase::RESULT_CLOSE || mCloseRequest != 0 || mForceClose != 0) {
        // The message is over: the speaker stops talking and the window closes.
        cf::CfObjectModel* src = static_cast<cf::CfObjectModel*>(
                findObjectById(mObjectId));
        if (src != nullptr) {
            src->mModel->setTalking(0, 0);
        }
        mLayout->SetAnimationEnable(mCursorDefAnim, 0);
        mLayout->SetAnimationEnable(mCursorInAnim, 0);
        mLayout->SetAnimationEnable(mIntroAnim, 1);
        mWindowState = WINDOW_STATE_CLOSING;
    } else {
        if (result == CTagProcessorBase::RESULT_CLOSE_ALL) {
            if (mCloseRequest == 0) {
                mCloseRequest = 1;
            }
        } else if (result == CTagProcessorBase::RESULT_END) {
            mIsBlocking = false;
        }
    }
}
