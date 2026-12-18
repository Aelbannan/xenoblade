#define CTTASK_INLINE_DTOR
#define IWORK_EVENT_INLINE_DTOR
#define IUIWINDOW_INLINE_DTOR

// CSimpleEveTalkWin - simple event-talk window process (singleton factory
// eveTalkWinCreateRegister). See CSimpleEveTalkWin.hpp for the layout notes.

#include "kyoshin/CSimpleEveTalkWin.hpp"
#include "kyoshin/CTagProcessorBase.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"

#include <revolution/gx/GXPixel.h>
#include <string.h>
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/menu/CMenuPause.hpp"

// ----- typified retail data -----
// .sbss singletons (MWCC auto-routes zero-init small data here).
CSimpleEveTalkWin* spEveTalkWinInstance = 0;
u8 sEveTalkWinTerminated = 0;
// ----- end typified retail data -----

CSimpleEveTalkWin::CSimpleEveTalkWin(CScn* scene, u32 text, u8* msgBuf, u8 flag)
    : mScene(scene), mTagProcessor(0), mIntroAnim(0), mCursorInAnim(0), mCursorDefAnim(0),
      mMsgBuf(msgBuf), mDefaultAnimSetFlag(flag), mWindowState(1), mPageAnimState(CSimpleEveTalkWin::EVE_TALK_PAGE_ANIM_START) {
    mField68 = text;
}

CSimpleEveTalkWin::~CSimpleEveTalkWin() {}

void CSimpleEveTalkWin::Init() {
    mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion((int)mem, 0x4000, "CSimpleEveTalkWin", 0);
    // RAII scratch-region guard: constructed over the scratch region and
    // destroyed at scope exit (the retail extab action for this scope
    // names its dtor). The object is one word, so the SetTranslate VEC3
    // temp below keeps its retail stack slot.
    Class_8045F858 regionGuard(&mMemRegion);

    CTagProcessorSE* tagProc = new (mem) CTagProcessorSE();
    mTagProcessor = (nw4r::lyt::AnimTransform*)tagProc;

    tagProc->Proc(mMsgBuf, mField68, 38.0f, 38.0f);

    CTagProcessorSE* tagFields =
        reinterpret_cast<CTagProcessorSE*>(mTagProcessor);
    if (tagFields->field_814.field_00 == TagParam::TAG_PARAM_CODE_FADE) {
        // Tag processor claims the message needs no layout: play its voice
        // and finish without building the window. Retail loads the 0x81C
        // float before the 0x81A byte.
        f32 voiceVol = tagFields->field_814.field_08;
        u8 voiceId = tagFields->field_814.field_06;
        CUICfManager_queueFadeMenu(voiceId, 0, voiceVol, -1.0f,
                      -1.0f);
        mField64 = 1;
        return;
    }

    buildLayout(&mLayout, CUICfManager_getArcResourceAccessor(), "mf70_cf01_esywin00.brlyt");
    bindLayoutAnimTransform(mLayout, &mIntroAnim, CUICfManager_getArcResourceAccessor(),
                  "mf70_cf01_esywin00_in.brlan");
    bindLayoutAnimTransform(mLayout, &mCursorInAnim, CUICfManager_getArcResourceAccessor(),
                  "mf70_cf01_esywin00_cursor_in.brlan");
    bindLayoutAnimTransform(mLayout, &mCursorDefAnim, CUICfManager_getArcResourceAccessor(),
                  "mf70_cf01_esywin00_cursor_def.brlan");

    // Bind the font and hand the loaded font object over to the root pane.
    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    IDeviceFontInfo* fontObj =
        static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(1, mLayout));
    ApplyFontToTxtPanes(rootPane, fontObj->getFont());

    // Co-op mode uses the 2P button texture.
    const char* texName;
    if (cf::CfGameManager::isClassicController(-1) != 0)
        texName = "mf00_com00_btn30_anim00.tpl";
    else
        texName = "mf00_com00_btn00_anim00.tpl";
    TPLPalette* tex = (TPLPalette*)CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, texName, 0);
    if (tex != 0) {
        PaneSetTexPaletteByName(mLayout, (const char*)"pic_cursor00", tex);
    }

    if (mField68 != 0) {
        // Real message: fill the five name fields from the talk source.
        char* msgText = reinterpret_cast<char*>(
            reinterpret_cast<cf::CfObject*>(findObjectById(mField68))
                ->CObjectParam_getParamPtr());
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
    reinterpret_cast<nw4r::lyt::TextBox*>(textPane)->SetTagProcessor(
        reinterpret_cast<nw4r::ut::WideTagProcessor*>(mTagProcessor));
    TagProcBuildOpenText(mTagProcessor, textPane, 0);

    // Without a talk source the window is a bare frame: pin it to its default
    // position.
    if (mField68 == 0) {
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
    if (IsMenuState621F0() == 0) return;
    if (CMenuPause::isInitialized()) return;

    switch (mWindowState) {
    case 1:
        // Intro animation finished: play the message voice, then cross-fade
        // to the cursor animation set and enter the advance state.
        if (advanceAnimTransform(mIntroAnim, 1.0f) != 0) {
            CSimpleTalkFields* src = reinterpret_cast<CSimpleTalkFields*>(
                findObjectById(mField68));
            if (src != 0) {
                src->voice98->play(1, 0);
            }
            mLayout->SetAnimationEnable(mCursorDefAnim, 0);
            mLayout->SetAnimationEnable(mIntroAnim, 0);
            mLayout->SetAnimationEnable(mCursorInAnim, 1);
            mWindowState = 2;
        }
        break;
    case 2:
        // Message advance (tag-processor page logic in eveTalkWinAdvancePage).
        eveTalkWinAdvancePage(this);
        break;
    case 3:
        // Closing animation finished: unregister the render callback and hand
        // control back to the caller.
        if (AnimRewindFrame(mIntroAnim, 1.0f) != 0) {
            CDeviceVI::waitForDrawDone();
            mScene->removeRenderCB(this);
            mField64 = 1;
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
    if (IsMenuState621F0() == 0)
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

// Creates the singleton CSimpleEveTalkWin on the work heap and registers it as
// a CProcess under `parent`. If the singleton already exists the message is
// handed to eveTalkWinSetReuseText instead and 0 is returned.
CSimpleEveTalkWin* eveTalkWinCreateRegister(CProcess* parent, CScn* scene, u32 text,
                                 const u8* msgSrc, u8 flag) {
    u8 buf[0x800];
    memset(buf, 0, 0x800);
    Utf8ToWcsCopyFix((const char*)msgSrc, (u16*)buf, 0x400);

    if (spEveTalkWinInstance != 0) {
        eveTalkWinSetReuseText(spEveTalkWinInstance, text, buf);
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
// forward to the real member). eveTalkWinSetReuseText / eveTalkWinAdvancePage remain stubs.

void eveTalkWinSetReuseText(CSimpleEveTalkWin* owner,
                                                    u32 textId, u8* msgBuf) {
    owner->mField67 = 1;
    owner->mField68 = textId;
    owner->mMsgBuf = msgBuf;

    // Drop the old layout and tag processor (nested null checks are the
    // retail D2-inline shape, same as Term).
    if (owner->mLayout != 0) {
        delete owner->mLayout;
        owner->mLayout = 0;
    }
    if (owner->mTagProcessor != 0) {
        delete owner->mTagProcessor;
        owner->mTagProcessor = 0;
    }
    owner->mMemRegion.deleteRegion();

    // --- rebuild: identical to Init() below this line ---
    mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
    owner->mMemRegion.createRegion((int)mem, 0x4000, "CSimpleEveTalkWin", 0);
    // RAII scratch-region guard: constructed over the scratch region and
    // destroyed at scope exit (the retail extab action for this scope
    // names its dtor). The object is one word, so the SetTranslate VEC3
    // temp below keeps its retail stack slot.
    Class_8045F858 regionGuard(&owner->mMemRegion);

    CTagProcessorSE* tagProc = new (mem) CTagProcessorSE();
    owner->mTagProcessor = (nw4r::lyt::AnimTransform*)tagProc;

    tagProc->Proc(owner->mMsgBuf, owner->mField68, 38.0f, 38.0f);

    CTagProcessorSE* tagFields =
        reinterpret_cast<CTagProcessorSE*>(owner->mTagProcessor);
    if (tagFields->field_814.field_00 == TagParam::TAG_PARAM_CODE_FADE) {
        f32 voiceVol = tagFields->field_814.field_08;
        u8 voiceId = tagFields->field_814.field_06;
        CUICfManager_queueFadeMenu(voiceId, 0, voiceVol, -1.0f,
                      -1.0f);
        owner->mField64 = 1;
        return;
    }

    owner->mIntroAnim = 0;
    owner->mCursorInAnim = 0;
    owner->mCursorDefAnim = 0;

    buildLayout(&owner->mLayout, CUICfManager_getArcResourceAccessor(), "mf70_cf01_esywin00.brlyt");
    bindLayoutAnimTransform(owner->mLayout, &owner->mIntroAnim, CUICfManager_getArcResourceAccessor(),
                  "mf70_cf01_esywin00_in.brlan");
    bindLayoutAnimTransform(owner->mLayout, &owner->mCursorInAnim, CUICfManager_getArcResourceAccessor(),
                  "mf70_cf01_esywin00_cursor_in.brlan");
    bindLayoutAnimTransform(owner->mLayout, &owner->mCursorDefAnim, CUICfManager_getArcResourceAccessor(),
                  "mf70_cf01_esywin00_cursor_def.brlan");

    // Bind the font and hand the loaded font object over to the root pane.
    nw4r::lyt::Pane* rootPane = owner->mLayout->GetRootPane();
    IDeviceFontInfo* fontObj = static_cast<IDeviceFontInfo*>(
        CDeviceFont::getFontInfo(1, owner->mLayout));
    ApplyFontToTxtPanes(rootPane, fontObj->getFont());

    // Start with the cursor animation disabled and the cursor at frame 1.
    owner->mLayout->SetAnimationEnable(owner->mIntroAnim, 0);
    owner->mLayout->SetAnimationEnable(owner->mCursorDefAnim, 0);
    owner->mLayout->SetAnimationEnable(owner->mCursorInAnim, 1);
    owner->mCursorInAnim->SetFrame(0.0f);
    owner->mPageAnimState = CSimpleEveTalkWin::EVE_TALK_PAGE_ANIM_START;

    // Co-op mode uses the 2P button texture.
    const char* texName;
    if (cf::CfGameManager::isClassicController(-1) != 0)
        texName = "mf00_com00_btn30_anim00.tpl";
    else
        texName = "mf00_com00_btn00_anim00.tpl";
    TPLPalette* tex = (TPLPalette*)CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, texName, 0);
    if (tex != 0) {
        PaneSetTexPaletteByName(owner->mLayout, (const char*)"pic_cursor00", tex);
    }

    if (owner->mField68 != 0) {
        // Real message: fill the five name fields from the talk source, then
        // start the voice line.
        char* msgText = reinterpret_cast<char*>(
            reinterpret_cast<cf::CfObject*>(findObjectById(owner->mField68))
                ->CObjectParam_getParamPtr());
        LayoutSetTextBoxFmtValue(owner->mLayout, "txt_name", msgText, 0);
        LayoutSetTextBoxFmtValue(owner->mLayout, "txt_name_r", msgText, 0);
        LayoutSetTextBoxFmtValue(owner->mLayout, "txt_name_l", msgText, 0);
        LayoutSetTextBoxFmtValue(owner->mLayout, "txt_name_o", msgText, 0);
        LayoutSetTextBoxFmtValue(owner->mLayout, "txt_name_u", msgText, 0);
        CSimpleTalkFields* src = reinterpret_cast<CSimpleTalkFields*>(
            findObjectById(owner->mField68));
        if (src != 0) {
            src->voice98->play(1, 0);
        }
    } else {
        // No talk source: leave the name fields empty.
        LayoutSetTextBoxFmtValue(owner->mLayout, "txt_name",
                      "", 0);
        LayoutSetTextBoxFmtValue(owner->mLayout, "txt_name_r",
                      "", 0);
        LayoutSetTextBoxFmtValue(owner->mLayout, "txt_name_l",
                      "", 0);
        LayoutSetTextBoxFmtValue(owner->mLayout, "txt_name_o",
                      "", 0);
        LayoutSetTextBoxFmtValue(owner->mLayout, "txt_name_u",
                      "", 0);
    }

    // Attach the tag processor to the message text box and show it.
    LayoutSetTextBoxFmtValue(owner->mLayout, "txt_mes",
                  "", 0);
    nw4r::lyt::Pane* textPane = owner->mLayout->GetRootPane()
                                    ->FindPaneByName("txt_mes",
                                                     1);
    textPane->SetVisible(true);
    reinterpret_cast<nw4r::lyt::TextBox*>(textPane)->SetTagProcessor(
        reinterpret_cast<nw4r::ut::WideTagProcessor*>(owner->mTagProcessor));
    TagProcBuildOpenText(owner->mTagProcessor, textPane, 0);

    // Without a talk source the window is a bare frame: pin it to its default
    // position.
    if (owner->mField68 == 0) {
        owner->mLayout->GetRootPane()->SetTranslate(nw4r::math::VEC3(
            0.0f, 193.0f, 0.0f));
    }

    owner->mMemRegion.validateHeap();
}

// Message-advance step (window state 2): re-fetch the message text box, ask
// the tag processor which page action the confirm button triggered and run it
// (4 = select accepted, 2 = page animation, 0/1/3 = page/close logic).
void eveTalkWinAdvancePage(CSimpleEveTalkWin* owner) {
    nw4r::lyt::Pane* pane =
        owner->mLayout->GetRootPane()->FindPaneByName("txt_mes",
                                                      1);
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
        state = TagProcPumpSEMessage(owner->mTagProcessor, pane);
    else
        state = TagProcStepSEMessage(owner->mTagProcessor, pane);

    if (state == 4) {
        // Selection accepted: play the confirm voice.
        TagProcStartMessage(owner->mTagProcessor, pane);
        CSimpleTalkFields* src = reinterpret_cast<CSimpleTalkFields*>(
            findObjectById(owner->mField68));
        if (src != 0) {
            src->voice98->play(1, 0);
        }
    } else if (state == 2) {
        // Page transition animations (4 -> 5 -> 6 -> 7 -> 4 loop).
        switch (owner->mPageAnimState) {
        case CSimpleEveTalkWin::EVE_TALK_PAGE_ANIM_START:
            owner->mLayout->SetAnimationEnable(owner->mIntroAnim, 0);
            owner->mLayout->SetAnimationEnable(owner->mCursorDefAnim, 0);
            owner->mLayout->SetAnimationEnable(owner->mCursorInAnim, 1);
            owner->mCursorInAnim->SetFrame(0.0f);
            owner->mPageAnimState = CSimpleEveTalkWin::EVE_TALK_PAGE_ANIM_CURSOR_IN;
            break;
        case CSimpleEveTalkWin::EVE_TALK_PAGE_ANIM_CURSOR_IN:
            if (advanceAnimTransform(owner->mCursorInAnim, 1.0f) != 0) {
                owner->mLayout->SetAnimationEnable(owner->mIntroAnim, 0);
                owner->mLayout->SetAnimationEnable(owner->mCursorInAnim, 0);
                owner->mLayout->SetAnimationEnable(owner->mCursorDefAnim, 1);
                owner->mCursorDefAnim->SetFrame(0.0f);
                owner->mPageAnimState = CSimpleEveTalkWin::EVE_TALK_PAGE_ANIM_CURSOR_DEFAULT;
            }
            break;
        case CSimpleEveTalkWin::EVE_TALK_PAGE_ANIM_CURSOR_DEFAULT:
            advanceAnimTransform(owner->mCursorDefAnim, 1.0f);
            break;
        case CSimpleEveTalkWin::EVE_TALK_PAGE_ANIM_REWIND:
            if (AnimRewindFrame(owner->mCursorInAnim, 1.0f) != 0) {
                owner->mLayout->SetAnimationEnable(owner->mIntroAnim, 0);
                owner->mLayout->SetAnimationEnable(owner->mCursorDefAnim, 0);
                owner->mLayout->SetAnimationEnable(owner->mCursorInAnim, 1);
                owner->mCursorInAnim->SetFrame(0.0f);
                owner->mPageAnimState = CSimpleEveTalkWin::EVE_TALK_PAGE_ANIM_START;
            }
            break;
        }
    } else if (state == 0 || owner->mField65 != 0 || owner->mField66 != 0) {
        // Page advance: stop the current voice, switch to the next page's
        // animation set and let the window close when the page ends.
        CSimpleTalkFields* src = reinterpret_cast<CSimpleTalkFields*>(
            findObjectById(owner->mField68));
        if (src != 0) {
            src->voice98->play(0, 0);
        }
        owner->mLayout->SetAnimationEnable(owner->mCursorDefAnim, 0);
        owner->mLayout->SetAnimationEnable(owner->mCursorInAnim, 0);
        owner->mLayout->SetAnimationEnable(owner->mIntroAnim, 1);
        owner->mWindowState = 3;
    } else {
        // Still waiting on the page: re-arm the cursor (state 1) or close the
        // window (state 3). The redundant mField65 re-check is retail shape.
        if (state == 1) {
            if (owner->mField65 == 0) {
                owner->mField65 = 1;
            }
        } else if (state == 3) {
            owner->mField67 = 0;
        }
    }
}
