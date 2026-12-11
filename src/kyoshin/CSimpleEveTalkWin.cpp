#define CTTASK_INLINE_DTOR
#define IWORK_EVENT_INLINE_DTOR
#define IUIWINDOW_INLINE_DTOR

// CSimpleEveTalkWin - simple event-talk window process (singleton factory
// eveTalkWinCreateRegister). See CSimpleEveTalkWin.hpp for the layout notes.

#include "kyoshin/CSimpleEveTalkWin.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"

#include <revolution/gx/GXPixel.h>
#include <string.h>
#include "monolib/device/CDeviceFont.hpp"

// ----- typified retail data -----
// .sbss singletons (MWCC auto-routes zero-init small data here).
CSimpleEveTalkWin* spEveTalkWinInstance = 0;
u8 sEveTalkWinTerminated = 0;
// ----- end typified retail data -----

CSimpleEveTalkWin::CSimpleEveTalkWin(CScn* scene, u32 text, u8* msgBuf, u8 flag)
    : mScene(scene), field_88(0), field_8C(0), field_90(0), field_94(0),
      mMsgBuf(msgBuf), field_AC(flag), field_AD(1), field_AE(4) {
    mField68 = text;
}

CSimpleEveTalkWin::~CSimpleEveTalkWin() {}

void CSimpleEveTalkWin::Init() {
    mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion((int)mem, 0x4000, "CSimpleEveTalkWin", 0);
    // Retail only ever touches the first word of the guard, so a 4-byte slot
    // keeps the SetTranslate VEC3 temp at r1+0xc like retail.
    u8 regionGuard[4];
    __ct__14Class_8045F858FP17UnkClass_8045F564(
        regionGuard, &mMemRegion);

    // Build the tag processor on a 0x840-byte heap block (retail ctor is
    // C-ABI: __ct__CTagProcessorSE, no class-length mangling; it returns this
    // in r3, which the retail code reuses directly for the message setup).
    void* tagMem = mtl::MemManager::allocate(0x840, mem);
    void* tagProc = tagMem;
    if (tagMem != 0) {
        tagProc = __ct__CTagProcessorSE(tagMem);
    }
    field_88 = (nw4r::lyt::AnimTransform*)tagProc;

    reinterpret_cast<CSimpleTagProc*>(tagProc)
        ->Proc(mMsgBuf, 38.0f, 38.0f, mField68);

    CSimpleTagProc* tagFields =
        reinterpret_cast<CSimpleTagProc*>(field_88);
    if (tagFields->field_0x814 == 1) {
        // Tag processor claims the message needs no layout: play its voice
        // and finish without building the window. Retail loads the 0x81C
        // float before the 0x81A byte.
        f32 voiceVol = tagFields->field_0x81C;
        u8 voiceId = tagFields->field_0x81A;
        CUICfManager_queueFadeMenu(voiceId, 0, voiceVol, -1.0f,
                      -1.0f);
        mField64 = 1;
        __dt__14Class_8045F858Fv(regionGuard, -1);
        return;
    }

    buildLayout(&mLayout, CUICfManager_getArcResourceAccessor(), "mf70_cf01_esywin00.brlyt");
    bindLayoutAnimTransform(mLayout, &field_8C, CUICfManager_getArcResourceAccessor(),
                  "mf70_cf01_esywin00_in.brlan");
    bindLayoutAnimTransform(mLayout, &field_90, CUICfManager_getArcResourceAccessor(),
                  "mf70_cf01_esywin00_cursor_in.brlan");
    bindLayoutAnimTransform(mLayout, &field_94, CUICfManager_getArcResourceAccessor(),
                  "mf70_cf01_esywin00_cursor_def.brlan");

    // Bind the font and hand the loaded font object over to the root pane.
    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    u8* fontObj =
        (u8*)CDeviceFont::getFontInfo(1, mLayout);
    u32 fontResult =
        reinterpret_cast<CSimpleFontObj*>(fontObj)->getFontHandle();
    ApplyFontToTxtPanes(rootPane, (const nw4r::ut::Font*)fontResult);

    // Co-op mode uses the 2P button texture.
    const char* texName;
    if (cf::CfGameManager::isClassicController(-1) != 0)
        texName = "mf00_com00_btn30_anim00.tpl";
    else
        texName = "mf00_com00_btn00_anim00.tpl";
    void* tex = CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, texName, 0);
    if (tex != 0) {
        PaneSetTexPaletteByName(mLayout, (const char*)"pic_cursor00", (TPLPalette*)tex);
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
        reinterpret_cast<nw4r::ut::WideTagProcessor*>(field_88));
    TagProcBuildOpenText(field_88, textPane, 0);

    // Without a talk source the window is a bare frame: pin it to its default
    // position.
    if (mField68 == 0) {
        mLayout->GetRootPane()->SetTranslate(nw4r::math::VEC3(
            0.0f, 193.0f, 0.0f));
    }

    // No ctor-flag: start with the cursor animation disabled and the intro
    // animation at frame 1.
    if (field_AC == 0) {
        mLayout->SetAnimationEnable(field_90, 0);
        mLayout->SetAnimationEnable(field_94, 0);
        mLayout->SetAnimationEnable(field_8C, 1);
        field_8C->SetFrame(0.0f);
    }

    mLayout->Animate(0);
    mScene->addRenderCB(this, 0xa, 0);
    mMemRegion.validateHeap();
    __dt__14Class_8045F858Fv(regionGuard, -1);
}

void CSimpleEveTalkWin::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (IsMenuState621F0() == 0) return;
    if (isInitialized__10CMenuPauseFv()) return;

    switch (field_AD) {
    case 1:
        // Intro animation finished: play the message voice, then cross-fade
        // to the cursor animation set and enter the advance state.
        if (advanceAnimTransform(field_8C, 1.0f) != 0) {
            void* src = findObjectById(mField68);
            if (src != 0) {
                reinterpret_cast<CSimpleTalkFields*>(src)->voice98->play(1, 0);
            }
            mLayout->SetAnimationEnable(field_94, 0);
            mLayout->SetAnimationEnable(field_8C, 0);
            mLayout->SetAnimationEnable(field_90, 1);
            field_AD = 2;
        }
        break;
    case 2:
        // Message advance (tag-processor page logic in eveTalkWinAdvancePage).
        eveTalkWinAdvancePage(this);
        break;
    case 3:
        // Closing animation finished: unregister the render callback and hand
        // control back to the caller.
        if (AnimRewindFrame(field_8C, 1.0f) != 0) {
            CDeviceVI::waitForDrawDone();
            mScene->removeRenderCB(this);
            mField64 = 1;
            spEveTalkWinInstance = 0;
            field_AD = 0;
            sEveTalkWinTerminated = 1;
        }
        break;
    }
    mLayout->Animate(0);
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
    if (field_88 != 0) {
        delete field_88;
        field_88 = 0;
    }
    mMemRegion.deleteRegion();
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
    if (owner->field_88 != 0) {
        delete owner->field_88;
        owner->field_88 = 0;
    }
    owner->mMemRegion.deleteRegion();

    // --- rebuild: identical to Init() below this line ---
    mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
    owner->mMemRegion.createRegion((int)mem, 0x4000, "CSimpleEveTalkWin", 0);
    // Retail only ever touches the first word of the guard, so a 4-byte slot
    // keeps the SetTranslate VEC3 temp at r1+0xc like retail.
    u8 regionGuard[4];
    __ct__14Class_8045F858FP17UnkClass_8045F564(
        regionGuard, &owner->mMemRegion);

    void* tagMem = mtl::MemManager::allocate(0x840, mem);
    void* tagProc = tagMem;
    if (tagMem != 0) {
        tagProc = __ct__CTagProcessorSE(tagMem);
    }
    owner->field_88 = (nw4r::lyt::AnimTransform*)tagProc;

    reinterpret_cast<CSimpleTagProc*>(tagProc)
        ->Proc(owner->mMsgBuf, 38.0f, 38.0f,
               owner->mField68);

    CSimpleTagProc* tagFields =
        reinterpret_cast<CSimpleTagProc*>(owner->field_88);
    if (tagFields->field_0x814 == 1) {
        f32 voiceVol = tagFields->field_0x81C;
        u8 voiceId = tagFields->field_0x81A;
        CUICfManager_queueFadeMenu(voiceId, 0, voiceVol, -1.0f,
                      -1.0f);
        owner->mField64 = 1;
        __dt__14Class_8045F858Fv(regionGuard, -1);
        return;
    }

    owner->field_8C = 0;
    owner->field_90 = 0;
    owner->field_94 = 0;

    buildLayout(&owner->mLayout, CUICfManager_getArcResourceAccessor(), "mf70_cf01_esywin00.brlyt");
    bindLayoutAnimTransform(owner->mLayout, &owner->field_8C, CUICfManager_getArcResourceAccessor(),
                  "mf70_cf01_esywin00_in.brlan");
    bindLayoutAnimTransform(owner->mLayout, &owner->field_90, CUICfManager_getArcResourceAccessor(),
                  "mf70_cf01_esywin00_cursor_in.brlan");
    bindLayoutAnimTransform(owner->mLayout, &owner->field_94, CUICfManager_getArcResourceAccessor(),
                  "mf70_cf01_esywin00_cursor_def.brlan");

    // Bind the font and hand the loaded font object over to the root pane.
    nw4r::lyt::Pane* rootPane = owner->mLayout->GetRootPane();
    u8* fontObj = (u8*)CDeviceFont::getFontInfo(
        1, owner->mLayout);
    u32 fontResult =
        reinterpret_cast<CSimpleFontObj*>(fontObj)->getFontHandle();
    ApplyFontToTxtPanes(rootPane, (const nw4r::ut::Font*)fontResult);

    // Start with the cursor animation disabled and the cursor at frame 1.
    owner->mLayout->SetAnimationEnable(owner->field_8C, 0);
    owner->mLayout->SetAnimationEnable(owner->field_94, 0);
    owner->mLayout->SetAnimationEnable(owner->field_90, 1);
    owner->field_90->SetFrame(0.0f);
    owner->field_AE = 4;

    // Co-op mode uses the 2P button texture.
    const char* texName;
    if (cf::CfGameManager::isClassicController(-1) != 0)
        texName = "mf00_com00_btn30_anim00.tpl";
    else
        texName = "mf00_com00_btn00_anim00.tpl";
    void* tex = CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, texName, 0);
    if (tex != 0) {
        PaneSetTexPaletteByName(owner->mLayout, (const char*)"pic_cursor00", (TPLPalette*)tex);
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
        void* src = findObjectById(owner->mField68);
        if (src != 0) {
            reinterpret_cast<CSimpleTalkFields*>(src)->voice98->play(1, 0);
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
        reinterpret_cast<nw4r::ut::WideTagProcessor*>(owner->field_88));
    TagProcBuildOpenText(owner->field_88, textPane, 0);

    // Without a talk source the window is a bare frame: pin it to its default
    // position.
    if (owner->mField68 == 0) {
        owner->mLayout->GetRootPane()->SetTranslate(nw4r::math::VEC3(
            0.0f, 193.0f, 0.0f));
    }

    owner->mMemRegion.validateHeap();
    __dt__14Class_8045F858Fv(regionGuard, -1);
}

// Message-advance step (window state 2): re-fetch the message text box, ask
// the tag processor which page action the confirm button triggered and run it
// (4 = select accepted, 2 = page animation, 0/1/3 = page/close logic).
void eveTalkWinAdvancePage(CSimpleEveTalkWin* self) {
    nw4r::lyt::Pane* pane =
        self->mLayout->GetRootPane()->FindPaneByName("txt_mes",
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
        state = TagProcPumpSEMessage(self->field_88, pane);
    else
        state = TagProcStepSEMessage(self->field_88, pane);

    if (state == 4) {
        // Selection accepted: play the confirm voice.
        TagProcStartMessage(self->field_88, pane);
        void* src = findObjectById(self->mField68);
        if (src != 0) {
            reinterpret_cast<CSimpleTalkFields*>(src)->voice98->play(1, 0);
        }
    } else if (state == 2) {
        // Page transition animations (4 -> 5 -> 6 -> 7 -> 4 loop).
        switch (self->field_AE) {
        case 4:
            self->mLayout->SetAnimationEnable(self->field_8C, 0);
            self->mLayout->SetAnimationEnable(self->field_94, 0);
            self->mLayout->SetAnimationEnable(self->field_90, 1);
            self->field_90->SetFrame(0.0f);
            self->field_AE = 5;
            break;
        case 5:
            if (advanceAnimTransform(self->field_90, 1.0f) != 0) {
                self->mLayout->SetAnimationEnable(self->field_8C, 0);
                self->mLayout->SetAnimationEnable(self->field_90, 0);
                self->mLayout->SetAnimationEnable(self->field_94, 1);
                self->field_94->SetFrame(0.0f);
                self->field_AE = 6;
            }
            break;
        case 6:
            advanceAnimTransform(self->field_94, 1.0f);
            break;
        case 7:
            if (AnimRewindFrame(self->field_90, 1.0f) != 0) {
                self->mLayout->SetAnimationEnable(self->field_8C, 0);
                self->mLayout->SetAnimationEnable(self->field_94, 0);
                self->mLayout->SetAnimationEnable(self->field_90, 1);
                self->field_90->SetFrame(0.0f);
                self->field_AE = 4;
            }
            break;
        }
    } else if (state == 0 || self->mField65 != 0 || self->mField66 != 0) {
        // Page advance: stop the current voice, switch to the next page's
        // animation set and let the window close when the page ends.
        void* src = findObjectById(self->mField68);
        if (src != 0) {
            reinterpret_cast<CSimpleTalkFields*>(src)->voice98->play(0, 0);
        }
        self->mLayout->SetAnimationEnable(self->field_94, 0);
        self->mLayout->SetAnimationEnable(self->field_90, 0);
        self->mLayout->SetAnimationEnable(self->field_8C, 1);
        self->field_AD = 3;
    } else {
        // Still waiting on the page: re-arm the cursor (state 1) or close the
        // window (state 3). The redundant mField65 re-check is retail shape.
        if (state == 1) {
            if (self->mField65 == 0) {
                self->mField65 = 1;
            }
        } else if (state == 3) {
            self->mField67 = 0;
        }
    }
}
