

#include "kyoshin/CSimpleEveTalkWin.hpp"
#include "kyoshin/CTagProcessorBase.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"

#include <revolution/gx/GXPixel.h>
#include <string.h>
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/menu/CMenuPause.hpp"
#include "kyoshin/CUICfManager.hpp"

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
        CUICfManager::queueFadeMenu(fadeKind, 0, fadeTime, -1.0f,
                      -1.0f);
        mRemoveRequest = 1;
        return;
    }

    buildLayout(&mLayout, CUICfManager::getArcResourceAccessor(), "mf70_cf01_esywin00.brlyt");
    bindLayoutAnimTransform(mLayout, &mIntroAnim, CUICfManager::getArcResourceAccessor(),
                  "mf70_cf01_esywin00_in.brlan");
    bindLayoutAnimTransform(mLayout, &mCursorInAnim, CUICfManager::getArcResourceAccessor(),
                  "mf70_cf01_esywin00_cursor_in.brlan");
    bindLayoutAnimTransform(mLayout, &mCursorDefAnim, CUICfManager::getArcResourceAccessor(),
                  "mf70_cf01_esywin00_cursor_def.brlan");

    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    IDeviceFontInfo* fontObj =
        CDeviceFont::getFontInfo(1);
    ApplyFontToTxtPanes(rootPane, fontObj->getFont());

    // Co-op mode uses the 2P button texture.
    const char* texName;
    if (cf::CfGameManager::isClassicController(-1) != 0)
        texName = "mf00_com00_btn30_anim00.tpl";
    else
        texName = "mf00_com00_btn00_anim00.tpl";
    TPLPalette* tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr);
    if (tex != nullptr) {
        PaneSetTexPaletteByName(mLayout, "pic_cursor00", tex);
    }

    if (mObjectId != 0) {
        // Real message: fill the five name fields from the talk source.
        const char* msgText = findObjectById(mObjectId)->getObjectName();
        LayoutSetTextBoxFmtValue(mLayout, "txt_name", msgText, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_r", msgText, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_l", msgText, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_o", msgText, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_u", msgText, nullptr);
    } else {
        // No talk source: leave the name fields empty.
        LayoutSetTextBoxFmtValue(mLayout, "txt_name",
                      "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_r",
                      "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_l",
                      "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_o",
                      "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_u",
                      "", nullptr);
    }

    // Attach the tag processor to the message text box and show it.
    LayoutSetTextBoxFmtValue(mLayout, "txt_mes", "",
                  nullptr);
    nw4r::lyt::Pane* textPane =
        mLayout->GetRootPane()->FindPaneByName("txt_mes", 1);
    textPane->SetVisible(true);
    static_cast<nw4r::lyt::TextBox*>(textPane)->SetTagProcessor(
        mTagProcessor);
    mTagProcessor->buildOpenText(textPane, nullptr);

    // Without a talk source the window is a bare frame: pin it to its default
    // position.
    if (mObjectId == 0) {
        mLayout->GetRootPane()->SetTranslate(nw4r::math::VEC3(
            0.0f, 193.0f, 0.0f));
    }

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

void CSimpleEveTalkWin::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0) return;
    if (CMenuPause::isInitialized()) return;

    switch (mWindowState) {
    case WINDOW_STATE_OPENING:
        // Opened: the voice starts.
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
            mRemoveRequest = 1;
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
    if (isMenuEnabled() == 0)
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
    mIsBlocking = 1;
    mObjectId = textId;
    mMsgBuf = msgBuf;

    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    if (mTagProcessor != nullptr) {
        delete mTagProcessor;
        mTagProcessor = nullptr;
    }
    mMemRegion.deleteRegion();

    // --- rebuild: identical to Init() below this line ---
    mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion((int)mem, 0x4000, "CSimpleEveTalkWin", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);

    CTagProcessorSE* tagProc = new (mem) CTagProcessorSE();
    mTagProcessor = tagProc;

    tagProc->Proc(mMsgBuf, mObjectId, 38.0f, 38.0f);

    if (mTagProcessor->mParam.mCode == TagParam::TAG_PARAM_CODE_FADE) {
        f32 voiceVol = mTagProcessor->mParam.mFadeTime;
        u8 voiceId = mTagProcessor->mParam.mFadeKind;
        CUICfManager::queueFadeMenu(voiceId, 0, voiceVol, -1.0f,
                      -1.0f);
        mRemoveRequest = 1;
        return;
    }

    mIntroAnim = nullptr;
    mCursorInAnim = nullptr;
    mCursorDefAnim = nullptr;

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

    // Start with the cursor animation disabled and the cursor at frame 1.
    mLayout->SetAnimationEnable(mIntroAnim, 0);
    mLayout->SetAnimationEnable(mCursorDefAnim, 0);
    mLayout->SetAnimationEnable(mCursorInAnim, 1);
    mCursorInAnim->SetFrame(0.0f);
    mPageAnimState = EVE_TALK_PAGE_ANIM_START;

    // Co-op mode uses the 2P button texture.
    const char* texName;
    if (cf::CfGameManager::isClassicController(-1) != 0)
        texName = "mf00_com00_btn30_anim00.tpl";
    else
        texName = "mf00_com00_btn00_anim00.tpl";
    TPLPalette* tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr);
    if (tex != nullptr) {
        PaneSetTexPaletteByName(mLayout, "pic_cursor00", tex);
    }

    if (mObjectId != 0) {
        // Real message: fill the five name fields from the talk source, then
        // start the voice line.
        const char* msgText = findObjectById(mObjectId)->getObjectName();
        LayoutSetTextBoxFmtValue(mLayout, "txt_name", msgText, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_r", msgText, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_l", msgText, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_o", msgText, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_u", msgText, nullptr);
        cf::CfObjectModel* src = static_cast<cf::CfObjectModel*>(
                findObjectById(mObjectId));
        if (src != nullptr) {
            src->mModel->setTalking(1, 0);
        }
    } else {
        // No talk source: leave the name fields empty.
        LayoutSetTextBoxFmtValue(mLayout, "txt_name",
                      "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_r",
                      "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_l",
                      "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_o",
                      "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_u",
                      "", nullptr);
    }

    // Attach the tag processor to the message text box and show it.
    LayoutSetTextBoxFmtValue(mLayout, "txt_mes",
                  "", nullptr);
    nw4r::lyt::Pane* textPane = mLayout->GetRootPane()
                                    ->FindPaneByName("txt_mes",
                                                     1);
    textPane->SetVisible(true);
    static_cast<nw4r::lyt::TextBox*>(textPane)->SetTagProcessor(
        mTagProcessor);
    mTagProcessor->buildOpenText(textPane, nullptr);

    // Without a talk source the window is a bare frame: pin it to its default
    // position.
    if (mObjectId == 0) {
        mLayout->GetRootPane()->SetTranslate(nw4r::math::VEC3(
            0.0f, 193.0f, 0.0f));
    }

    mMemRegion.validateHeap();
}

// The window is open: the tag processor says what the button does.
void CSimpleEveTalkWin::advancePage() {
    nw4r::lyt::TextBox* pane = static_cast<nw4r::lyt::TextBox*>(
        mLayout->GetRootPane()->FindPaneByName("txt_mes", 1));
    CPad* pad = cf::CfGameManager::getCurrentPad();

    // Button A of the controller in use.
    int confirmBtn;
    if (cf::CfGameManager::isClassicController(-1) != 0)
        confirmBtn = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CLASSIC_A | PAD_INPUT_FLAG_CLASSIC_B)) != 0;
    else
        confirmBtn = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CORE_A | PAD_INPUT_FLAG_CORE_B)) != 0;

    int state;
    if (confirmBtn != 0)
        state = mTagProcessor->pumpMessage(pane);
    else
        state = mTagProcessor->stepMessage(pane);

    if (state == 4) {
        // Selection accepted: play the confirm voice.
        mTagProcessor->startMessage(pane);
        cf::CfObjectModel* src = static_cast<cf::CfObjectModel*>(
                findObjectById(mObjectId));
        if (src != nullptr) {
            src->mModel->setTalking(1, 0);
        }
    } else if (state == 2) {
        // Page transition animations (4 -> 5 -> 6 -> 7 -> 4 loop).
        switch (mPageAnimState) {
        case EVE_TALK_PAGE_ANIM_START:
            mLayout->SetAnimationEnable(mIntroAnim, 0);
            mLayout->SetAnimationEnable(mCursorDefAnim, 0);
            mLayout->SetAnimationEnable(mCursorInAnim, 1);
            mCursorInAnim->SetFrame(0.0f);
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
    } else if (state == 0 || mCloseRequest != 0 || mForceClose != 0) {
        // Stops the voice and goes to the next page.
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
        if (state == 1) {
            if (mCloseRequest == 0) {
                mCloseRequest = 1;
            }
        } else if (state == 3) {
            mIsBlocking = 0;
        }
    }
}
