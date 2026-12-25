
// CSimpleEveTalkWin - simple event-talk window process (singleton factory
// CSimpleEveTalkWin::create). See CSimpleEveTalkWin.hpp for the layout notes.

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

// ----- typified retail data -----
// .sbss singletons (MWCC auto-routes zero-init small data here).
CSimpleEveTalkWin* spEveTalkWinInstance = 0;
u8 sEveTalkWinTerminated = 0;
// ----- end typified retail data -----

CSimpleEveTalkWin::CSimpleEveTalkWin(CScn* scene, u32 text, wchar_t* msgBuf, u8 flag)
    : mScene(scene), mTagProcessor(0), mIntroAnim(0), mCursorInAnim(0), mCursorDefAnim(0),
      mMsgBuf(msgBuf), mDefaultAnimSetFlag(flag), mWindowState(1), mPageAnimState(CSimpleEveTalkWin::EVE_TALK_PAGE_ANIM_START) {
    mObjectId = text;
}

CSimpleEveTalkWin::~CSimpleEveTalkWin() {}

void CSimpleEveTalkWin::Init() {
    mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion((int)mem, 0x4000, "CSimpleEveTalkWin", 0);
    // RAII scratch-region guard: constructed over the scratch region and
    // destroyed at scope exit (the retail extab action for this scope
    // names its dtor). The object is one word, so the SetTranslate VEC3
    // temp below keeps its retail stack slot.
    CLayoutRegionScope regionGuard(&mMemRegion);

    CTagProcessorSE* tagProc = new (mem) CTagProcessorSE();
    mTagProcessor = tagProc;

    tagProc->Proc(mMsgBuf, mObjectId, 38.0f, 38.0f);

    CTagProcessorSE* tagFields = mTagProcessor;
    if (tagFields->mParam.mCode == TagParam::TAG_PARAM_CODE_FADE) {
        // The message only asks for a fade: no window.
        f32 fadeTime = tagFields->mParam.mFadeTime;
        u8 fadeKind = tagFields->mParam.mFadeKind;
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

    // Bind the font and hand the loaded font object over to the root pane.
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
    TPLPalette* tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, 0);
    if (tex != 0) {
        PaneSetTexPaletteByName(mLayout, "pic_cursor00", tex);
    }

    if (mObjectId != 0) {
        // Real message: fill the five name fields from the talk source.
        const char* msgText = findObjectById(mObjectId)->CObjectParam_getObjectName();
        LayoutSetTextBoxFmtValue(mLayout, "txt_name", msgText, 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_r", msgText, 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_l", msgText, 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_o", msgText, 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_u", msgText, 0);
    } else {
        // No talk source: leave the name fields empty.
        LayoutSetTextBoxFmtValue(mLayout, "txt_name",
                      "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_r",
                      "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_l",
                      "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_o",
                      "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_u",
                      "", 0);
    }

    // Attach the tag processor to the message text box and show it.
    LayoutSetTextBoxFmtValue(mLayout, "txt_mes", "",
                  0);
    nw4r::lyt::Pane* textPane =
        mLayout->GetRootPane()->FindPaneByName("txt_mes", 1);
    textPane->SetVisible(true);
    static_cast<nw4r::lyt::TextBox*>(textPane)->SetTagProcessor(
        mTagProcessor);
    mTagProcessor->buildOpenText(textPane, 0);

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
        spEveTalkWinInstance = 0;
    } else {
        sEveTalkWinTerminated = 0;
    }

    if (mLayout != 0) {
        delete mLayout;
        mLayout = 0;
    }
    if (mTagProcessor != 0) {
        delete mTagProcessor;
        mTagProcessor = 0;
    }
    mMemRegion.deleteRegion();
}

void CSimpleEveTalkWin::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (isMenuEnabled() == 0) return;
    if (CMenuPause::isInitialized()) return;

    switch (mWindowState) {
    case 1:
        // Intro animation finished: play the message voice, then cross-fade
        // to the cursor animation set and enter the advance state.
        if (advanceAnimTransform(mIntroAnim, 1.0f) != 0) {
            cf::CfObjectModel* src = static_cast<cf::CfObjectModel*>(
                findObjectById(mObjectId));
            if (src != 0) {
                src->mModel->setTalking(1, 0);
            }
            mLayout->SetAnimationEnable(mCursorDefAnim, 0);
            mLayout->SetAnimationEnable(mIntroAnim, 0);
            mLayout->SetAnimationEnable(mCursorInAnim, 1);
            mWindowState = 2;
        }
        break;
    case 2:
        // Message advance (tag-processor page logic in CSimpleEveTalkWin::advancePage).
        advancePage();
        break;
    case 3:
        // Closing animation finished: unregister the render callback and hand
        // control back to the caller.
        if (AnimRewindFrame(mIntroAnim, 1.0f) != 0) {
            CDeviceVI::waitForDrawDone();
            mScene->removeRenderCB(this);
            mRemoveRequest = 1;
            spEveTalkWinInstance = 0;
            mWindowState = 0;
            sEveTalkWinTerminated = 1;
        }
        break;
    }
    mLayout->Animate(0);
}


void CSimpleEveTalkWin::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (isMenuEnabled() == 0)
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

// Creates the singleton CSimpleEveTalkWin on the work heap and registers it as
// a CProcess under `parent`. If the singleton already exists the message is
// handed to CSimpleEveTalkWin::setReuseText instead and 0 is returned.
CSimpleEveTalkWin* CSimpleEveTalkWin::create(CProcess* parent, CScn* scene, u32 text,
                                 const char* msgSrc, u8 flag) {
    wchar_t buf[0x400];
    memset(buf, 0, sizeof(buf));
    Utf8ToWcsCopyFix(msgSrc, buf, 0x400);

    if (spEveTalkWinInstance != 0) {
        spEveTalkWinInstance->setReuseText(text, buf);
        return 0;
    }

    CSimpleEveTalkWin* obj =
        new (CWorkThreadSystem::getWorkMem()) CSimpleEveTalkWin(scene, text, buf, flag);
    spEveTalkWinInstance = obj;
    obj->Regist(parent, 0);
    return spEveTalkWinInstance;
}

// --- this-adjusting thunks (retail vtable dispatch: "this" lands at the
// embedded IWorkEvent/IScnRender subobject; back off to the object base and
// forward to the real member). CSimpleEveTalkWin::setReuseText / CSimpleEveTalkWin::advancePage remain stubs.

void CSimpleEveTalkWin::setReuseText(u32 textId, wchar_t* msgBuf) {
    mIsBlocking = 1;
    mObjectId = textId;
    mMsgBuf = msgBuf;

    // Drop the old layout and tag processor (nested null checks are the
    // retail D2-inline shape, same as Term).
    if (mLayout != 0) {
        delete mLayout;
        mLayout = 0;
    }
    if (mTagProcessor != 0) {
        delete mTagProcessor;
        mTagProcessor = 0;
    }
    mMemRegion.deleteRegion();

    // --- rebuild: identical to Init() below this line ---
    mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion((int)mem, 0x4000, "CSimpleEveTalkWin", 0);
    // RAII scratch-region guard: constructed over the scratch region and
    // destroyed at scope exit (the retail extab action for this scope
    // names its dtor). The object is one word, so the SetTranslate VEC3
    // temp below keeps its retail stack slot.
    CLayoutRegionScope regionGuard(&mMemRegion);

    CTagProcessorSE* tagProc = new (mem) CTagProcessorSE();
    mTagProcessor = tagProc;

    tagProc->Proc(mMsgBuf, mObjectId, 38.0f, 38.0f);

    CTagProcessorSE* tagFields = mTagProcessor;
    if (tagFields->mParam.mCode == TagParam::TAG_PARAM_CODE_FADE) {
        f32 voiceVol = tagFields->mParam.mFadeTime;
        u8 voiceId = tagFields->mParam.mFadeKind;
        CUICfManager::queueFadeMenu(voiceId, 0, voiceVol, -1.0f,
                      -1.0f);
        mRemoveRequest = 1;
        return;
    }

    mIntroAnim = 0;
    mCursorInAnim = 0;
    mCursorDefAnim = 0;

    buildLayout(&mLayout, CUICfManager::getArcResourceAccessor(), "mf70_cf01_esywin00.brlyt");
    bindLayoutAnimTransform(mLayout, &mIntroAnim, CUICfManager::getArcResourceAccessor(),
                  "mf70_cf01_esywin00_in.brlan");
    bindLayoutAnimTransform(mLayout, &mCursorInAnim, CUICfManager::getArcResourceAccessor(),
                  "mf70_cf01_esywin00_cursor_in.brlan");
    bindLayoutAnimTransform(mLayout, &mCursorDefAnim, CUICfManager::getArcResourceAccessor(),
                  "mf70_cf01_esywin00_cursor_def.brlan");

    // Bind the font and hand the loaded font object over to the root pane.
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
    TPLPalette* tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, 0);
    if (tex != 0) {
        PaneSetTexPaletteByName(mLayout, "pic_cursor00", tex);
    }

    if (mObjectId != 0) {
        // Real message: fill the five name fields from the talk source, then
        // start the voice line.
        const char* msgText = findObjectById(mObjectId)->CObjectParam_getObjectName();
        LayoutSetTextBoxFmtValue(mLayout, "txt_name", msgText, 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_r", msgText, 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_l", msgText, 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_o", msgText, 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_u", msgText, 0);
        cf::CfObjectModel* src = static_cast<cf::CfObjectModel*>(
                findObjectById(mObjectId));
        if (src != 0) {
            src->mModel->setTalking(1, 0);
        }
    } else {
        // No talk source: leave the name fields empty.
        LayoutSetTextBoxFmtValue(mLayout, "txt_name",
                      "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_r",
                      "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_l",
                      "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_o",
                      "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_name_u",
                      "", 0);
    }

    // Attach the tag processor to the message text box and show it.
    LayoutSetTextBoxFmtValue(mLayout, "txt_mes",
                  "", 0);
    nw4r::lyt::Pane* textPane = mLayout->GetRootPane()
                                    ->FindPaneByName("txt_mes",
                                                     1);
    textPane->SetVisible(true);
    static_cast<nw4r::lyt::TextBox*>(textPane)->SetTagProcessor(
        mTagProcessor);
    mTagProcessor->buildOpenText(textPane, 0);

    // Without a talk source the window is a bare frame: pin it to its default
    // position.
    if (mObjectId == 0) {
        mLayout->GetRootPane()->SetTranslate(nw4r::math::VEC3(
            0.0f, 193.0f, 0.0f));
    }

    mMemRegion.validateHeap();
}

// Message-advance step (window state 2): re-fetch the message text box, ask
// the tag processor which page action the confirm button triggered and run it
// (4 = select accepted, 2 = page animation, 0/1/3 = page/close logic).
void CSimpleEveTalkWin::advancePage() {
    nw4r::lyt::TextBox* pane = static_cast<nw4r::lyt::TextBox*>(
        mLayout->GetRootPane()->FindPaneByName("txt_mes", 1));
    CPad* pad = cf::CfGameManager::getCurrentPad();

    // In co-op the confirm button is Classic A (bit 21), otherwise Wiimote A
    // (bit 4); the pad flag fields are 2-bit counters, so test the extracted
    // pair for non-zero.
    int confirmBtn;
    if (cf::CfGameManager::isClassicController(-1) != 0)
        confirmBtn = (pad->mPressedButtonFlags & 0x00600000) != 0;
    else
        confirmBtn = (pad->mPressedButtonFlags & 0x00000030) != 0;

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
        if (src != 0) {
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
        // Page advance: stop the current voice, switch to the next page's
        // animation set and let the window close when the page ends.
        cf::CfObjectModel* src = static_cast<cf::CfObjectModel*>(
                findObjectById(mObjectId));
        if (src != 0) {
            src->mModel->setTalking(0, 0);
        }
        mLayout->SetAnimationEnable(mCursorDefAnim, 0);
        mLayout->SetAnimationEnable(mCursorInAnim, 0);
        mLayout->SetAnimationEnable(mIntroAnim, 1);
        mWindowState = 3;
    } else {
        // Still waiting on the page: re-arm the cursor (state 1) or close the
        // window (state 3). The redundant mCloseRequest re-check is retail shape.
        if (state == 1) {
            if (mCloseRequest == 0) {
                mCloseRequest = 1;
            }
        } else if (state == 3) {
            mIsBlocking = 0;
        }
    }
}
