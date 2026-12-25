// High-level C++ reconstruction for kyoshin/menu/CMenuUpdate
// Retail compiled this TU without inlining (configure.py: -inline off):
// every trivial inline it uses (the IUIWindow / CTTask<IUIWindow> /
// IWorkEvent / IScnRender / entry ctors, Layout::GetRootPane,
// lyt::Size(f32, f32), AnimTransform::SetFrame, the entry copy-assignment and
// the window flag accessors) is called out of line and emitted weak right
// after its first caller.
#include "kyoshin/cf/CfBdat.hpp"
#include <string.h>
#include <types.h>
#include "kyoshin/menu/CMenuUpdate.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
// isKizunaTalk: owner decl (u8 return) lives in
// CfGameManagerUnityHelpers.hpp, which isn't self-contained here; local
// caller-shape copy with the owner's exact signature until that header is
// includable (owner: kyoshin/code_80135FDC).
// int return: retail tests the result with a bare cmpwi (no rlwinm mask).
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/menu/CMenuSkipTimer.hpp"
#include "monolib/util/FixStr.hpp"
#include <revolution/gx/GXPixel.h>
#include <revolution/gx/GXTypes.h>
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_pane.h>
#include <nw4r/lyt/lyt_animation.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include <nw4r/lyt/lyt_resourceAccessor.h>
#include <nw4r/lyt/lyt_arcResourceAccessor.h>
#include "monolib/util/MemManager.hpp"  // canonical mtl::MemManager::allocate
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/menu/CMenuKizunaTalk.hpp"
#include "kyoshin/menu/CMenuQstCnt.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/CUIWindowManager.hpp"

// name-guess: the open window.
CMenuUpdate* gpMenuUpdate;

// CMenuUpdate ctor. Member init list reproduces the retail store order (scene
// store before the compiler's vptr stores, mMemRegion's out-of-line ctor after
// them, then the hook pointers; the compiler then constructs mEntries in a
// loop and mCurrent).
CMenuUpdate::CMenuUpdate(CScn* scene, u32 type, u32 arg1, u32 arg2, u32 arg3)
    : mScene(scene), mAnimIn(NULL), mAnimKizunaIn(NULL), mActiveAnim(NULL) {
    mMode = 2;
    f32 zero = 0.0f;
    mFloat128 = zero;
    mFloat12C = zero;
    memset(mEntries, 0, sizeof(mEntries));
    memset(&mCurrent, 0, sizeof(mCurrent));

    UpsertEntry(type, arg1, arg2, arg3);
}

// CMenuUpdate dtor: member/base destruction in retail order (mMemRegion, then
// the IScnRender / IWorkEvent / IUIWindow bases; the deleting path is the
// compiler's own).
CMenuUpdate::~CMenuUpdate() {}

// Init
void CMenuUpdate::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion(handle, 0x4000, "CMenuUpdate", 0);

    CLayoutRegionScope stackObj(&mMemRegion);

    nw4r::lyt::ArcResourceAccessor* accessor =
        CUICfManager::getArcResourceAccessor();
    buildLayout(&mLayout, accessor, "mf70_cf52_sideinfo.brlyt");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimIn, accessor, "mf70_cf52_sideinfo_in.brlan");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimKizunaIn, accessor, "mf70_cf52_sideinfo_kizuna_in.brlan");

    // One-arg call: retail carries &mAnimKizunaIn into r4 from the preceding
    // bindLayoutAnimTransform argument setup instead of recomputing it here.
    IDeviceFontInfo* fontInfo = CDeviceFont::getFontInfo(1);
    ApplyFontToTxtPanes(mLayout->GetRootPane(), fontInfo->getFont());

    // Disable the alt animation, enable the main one, then tick the layout.
    mLayout->SetAnimationEnable(mAnimKizunaIn, false);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mLayout->Animate(0);

    setField67(0);
    mScene->addRenderCB(this, 7, 0);
    mMemRegion.validateHeap();
    // stackObj destructor called automatically
}

// Term
void CMenuUpdate::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->removeRenderCB(this);
    // Polymorphic delete: dispatches the virtual dtor at vtable+0x8 with the
    // deleting flag 1; the delete expansion's own null-check is the dead
    // second beq in retail.
    if (mLayout != NULL) {
        delete mLayout;
        mLayout = NULL;
    }
    mMemRegion.deleteRegion();
    gpMenuUpdate = 0;
}

// Move
void CMenuUpdate::Move() {
    CTaskGame* taskGame = CTaskGame::getInstance();
    // Short-circuit OR gate: first test -> bne exit, res flag -> beq continue /
    // b exit (CMenuShopBuy::Move shape).
    if (taskGame->isFlag01Set() || testResInfoFlag(0x200000))
        return;
    if (isMenuEnabled() == 0) return;
    if (CheckBootGates()) return;

    switch ((int)mMode) {
    case 0: EnterMode1Chime(); break;
    case 1: MaintainActive(); break;
    case 2: GuardFirstEntry(); break;
    }

    // Layout::Animate(0) - virtual slot 0x38
    mLayout->Animate(0);
}

// cbRenderBefore
void CMenuUpdate::cbRenderBefore(CScn*) {
    CTaskGame* taskGame = CTaskGame::getInstance();
    // Short-circuit OR gate (CMenuShopBuy::cbRenderBefore shape).
    if (taskGame->isFlag01Set() || testResInfoFlag(0x200000))
        return;
    if (isMenuEnabled() == 0) return;
    if (CheckBootGates()) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);

    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
    // No explicit dtor: the implicit member destruction emits the retail's
    // single __dt__ call (an explicit call would double it).
}

// CMenuUpdate::create - process factory. Mode 2 flags a global; mode 6 checks a
// save-flag resource and marks it dirty. Reuses the existing process if one is
// registered, otherwise allocates a CMenuUpdate (0x130 bytes from work mem).
// The ctor result redefines obj so the pointer stays in r3 across the call.
CMenuUpdate* CMenuUpdate::create(CProcess* process, CScn* scene, int mode, int arg1, int arg2, int arg3) {
    if (mode == 2) { cf::CHelpManager::getInstance()->setKizunaChanged(); }
    if (mode == 6) {
        u16 result = BdatGetU16Direct(getGlobal0E0(), "help", arg1);
        if (!result) return 0;
        if (getGameFlag(arg1 + FLAG_BUFF_HELP)) {
            if (isBuffHelpOnce()) {
                return 0;
            }
        } else {
            setGameFlag(arg1 + FLAG_BUFF_HELP, 1);
        }
    }
    if (gpMenuUpdate != NULL) {
        gpMenuUpdate->UpsertEntry(mode, arg1, arg2, arg3);
        return 0;
    }
    mtl::ALLOC_HANDLE workMem = CWorkThreadSystem::getWorkMem();
    CMenuUpdate* obj = new (workMem)
        CMenuUpdate(scene, mode, arg1, arg2, arg3);
    gpMenuUpdate = obj;
    gpMenuUpdate->Regist(process, 0);
    return gpMenuUpdate;
}

// Retail has these two getters here, between the functions of this unit.
void cf::CHelpManager::setKizunaChanged() { mKizunaChanged = 1; }
cf::CHelpManager* cf::CHelpManager::getInstance() { return cf::CHelpManager::sInstance; }
BdatHeader* getGlobal0E0() { return ::cf::CfBdat::spBtlBuffListFileData; }
void CMenuUpdate::signalField64() {
    if (gpMenuUpdate) {
        gpMenuUpdate->setField64(1);
    }
}

// FormatNotifyText - format a texture name into a FixStr<32> buffer and bind it
// into the layout. The FixStr<32> ctor call links to the CfGameManager.cpp
// specialization (retail 0x8007E130).
void CMenuUpdate::FormatNotifyText(const char* name, const char* fmtArg) {
    CMenuUpdate* obj = this;
    if (!name) return;
    if (!fmtArg) return;

    ml::FixStr<32> buf;
    buf.format("%s.tpl", fmtArg);
    const char* str = buf.c_str();

    nw4r::lyt::ResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
    TPLPalette* text = static_cast<TPLPalette*>(accessor->GetResource(0x74696D67, str, NULL));
    if (text) PaneSetTexPaletteByName(obj->mLayout, name, text);
}

// RebindLayout - (re)bind the window layout's textures, animations and pane
// visibility for the current state, then start the active animation.
// Resource/pane names are string literals (pooled in @stringBase0); mLayout is
// reloaded from the object before every use.
void CMenuUpdate::RebindLayout() {
    CMenuUpdate* obj = this;

    obj->mLayout->UnbindAllAnimation();

    // Shared icon texture: message id picked by controller type.
    char* icon = MakeTplNameSysFile(
        BdatGetU16ByTableKey("MNU_kyeassign",
                      cf::CfGameManager::isClassicController(-1) ? "fileID_2"
                                                           : "fileID_1",
                      0x2a));
    TPLPalette* tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                    ->GetResource(0x74696D67 /* 'timg' */, icon, NULL));
    if (tex != NULL) {
        PaneSetTexPaletteByName(obj->mLayout, "pic_button_q", tex);
        PaneSetTexPaletteByName(obj->mLayout, "pic_button_g", tex);
        PaneSetTexPaletteByName(obj->mLayout, "pic_button_b", tex);

        // Size the button panes to the first texture of the palette.
        u32 width = tex->descriptorArray->textureHeader->width;
        u32 height = tex->descriptorArray->textureHeader->height;

        nw4r::lyt::Pane* pane = obj->mLayout->GetRootPane()->FindPaneByName("pic_button_q", true);
        if (pane != NULL) {
            pane->SetSize(nw4r::lyt::Size(width, height));
        }
        pane = obj->mLayout->GetRootPane()->FindPaneByName("pic_button_g", true);
        if (pane != NULL) {
            pane->SetSize(nw4r::lyt::Size(width, height));
        }
        pane = obj->mLayout->GetRootPane()->FindPaneByName("pic_button_b", true);
        if (pane != NULL) {
            pane->SetSize(nw4r::lyt::Size(width, height));
        }
    }

    // Bind the three state animations and hide all four state panes.
    char* animName =
        BdatTouchStringCell("MNU_kyeassign", "help",
                      0x2a);
    LayoutSetTextBoxFmtValue(obj->mLayout, "txt_kakunin_q", animName, 0);
    LayoutSetTextBoxFmtValue(obj->mLayout, "txt_kakunin_g", animName, 0);
    LayoutSetTextBoxFmtValue(obj->mLayout, "txt_kakunin_b", animName, 0);

    nw4r::lyt::Pane* paneA = obj->mLayout->GetRootPane()->FindPaneByName("nul_kizuna", true);
    nw4r::lyt::Pane* paneB = obj->mLayout->GetRootPane()->FindPaneByName("nul_quest", true);
    nw4r::lyt::Pane* paneC = obj->mLayout->GetRootPane()->FindPaneByName("nul_gram", true);
    nw4r::lyt::Pane* paneD = obj->mLayout->GetRootPane()->FindPaneByName("nul_buf", true);
    paneA->SetVisible(false);
    paneB->SetVisible(false);
    paneC->SetVisible(false);
    paneD->SetVisible(false);

    TPLPalette* res;

    switch (obj->mCurrent.mType) {
    case 1:
        paneB->SetVisible(true);
        obj->mActiveAnim = obj->mAnimIn;
        break;

    case 2: {
        paneC->SetVisible(true);
        res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                  ->GetResource(0x74696D67, "mf70_cf52_sideinfo03.tpl", NULL));
        if (res != NULL) {
            PaneSetTexPaletteByName(obj->mLayout, "pic_icon_g", res);
        }
        obj->mActiveAnim = obj->mAnimIn;
        break;
    }

    case 4: {
        const char* faceArea = "mf00_com12_face_area";
        char* s = BdatTouchStringCell("SYS_filelist", "filename", obj->mCurrent.mArg1 + 0x6f);
        obj->FormatNotifyText("pic_face00", faceArea);
        obj->FormatNotifyText("pic_face01", s);

        // Sub-type specific texture over the first text slot.
        res = NULL;
        switch (obj->mCurrent.mArg2) {
        case 1:
            res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                      ->GetResource(0x74696D67, "mf00_com12_face_area01.tpl", NULL));
            break;
        case 2:
            res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                      ->GetResource(0x74696D67, "mf00_com12_face_area02.tpl", NULL));
            break;
        case 3:
            res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                      ->GetResource(0x74696D67, "mf00_com12_face_area03.tpl", NULL));
            break;
        case 4:
            res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                      ->GetResource(0x74696D67, "mf00_com12_face_area04.tpl", NULL));
            break;
        case 5:
            res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                      ->GetResource(0x74696D67, "mf00_com12_face_area05.tpl", NULL));
            break;
        }
        if (res != NULL) {
            PaneSetTexPaletteByName(obj->mLayout, "pic_face00", res);
        }

        // Counter sign selects the countdown vs count-up gauge group; the
        // magnitude picks the number-strip texture bound to the gauge pane.
        if (obj->mCurrent.mArg3 < 0) {
            obj->mLayout->GetRootPane()->FindPaneByName("nul_anim_b", true)->SetVisible(true);
            obj->mLayout->GetRootPane()->FindPaneByName("nul_anim_g", true)->SetVisible(false);
            obj->mLayout->GetRootPane()->FindPaneByName("pic_kiz_b", true)->SetVisible(false);
            obj->mLayout->GetRootPane()->FindPaneByName("pic_rp_b", true)->SetVisible(true);
            if (obj->mCurrent.mArg3 <= -200) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_rp03.tpl",
                    NULL));
            } else if (obj->mCurrent.mArg3 <= -100) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_rp02.tpl",
                    NULL));
            } else {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_rp01.tpl",
                    NULL));
            }
            if (res != NULL) {
                PaneSetTexPaletteByName(obj->mLayout, "pic_rp_b", res);
            }
        } else {
            obj->mLayout->GetRootPane()->FindPaneByName("nul_anim_b", true)->SetVisible(false);
            obj->mLayout->GetRootPane()->FindPaneByName("nul_anim_g", true)->SetVisible(true);
            obj->mLayout->GetRootPane()->FindPaneByName("pic_kiz_g", true)->SetVisible(false);
            obj->mLayout->GetRootPane()->FindPaneByName("pic_rp_g", true)->SetVisible(true);
            if (obj->mCurrent.mArg3 >= 500) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_rp00.tpl",
                    NULL));
            } else if (obj->mCurrent.mArg3 >= 300) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_rp04.tpl",
                    NULL));
            } else if (obj->mCurrent.mArg3 >= 200) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_rp03.tpl",
                    NULL));
            } else if (obj->mCurrent.mArg3 >= 100) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_rp02.tpl",
                    NULL));
            } else {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_rp01.tpl",
                    NULL));
            }
            if (res != NULL) {
                PaneSetTexPaletteByName(obj->mLayout, "pic_rp_g", res);
            }
        }
        paneA->SetVisible(true);
        obj->mActiveAnim = obj->mAnimKizunaIn;
        break;
    }

    case 5: {
        // Wide-vs-narrow number strip chosen by whether 32 digits fit.
        // wideFlag initializes before the len call (retail hoists li r26,0).
        u32 wideFlag = 0;
        u32 len = BdatGetU16ByTableKey("JNL_PCrelatelist",
                                "flg_s1", 5);
        if ((u32)getGameFlag(FLAG_SCENARIO) >= (u32)(u16)len) {
            wideFlag = 1;
        }

        // Face-texture columns of JNL_PClinelist, narrow/wide variant per slot.
        const char* face1Cols[2] = {"face_n01", "face_m01"};
        const char* face2Cols[2] = {"face_n02", "face_m02"};
        u16 faces[2];
        faces[0] = BdatGetU16ByTableKey("JNL_PClinelist", face1Cols[wideFlag], obj->mCurrent.mArg2);
        faces[1] = BdatGetU16ByTableKey("JNL_PClinelist", face2Cols[wideFlag], obj->mCurrent.mArg2);
        char* names[2];
        names[0] = BdatTouchStringCell("SYS_filelist", "filename", faces[0]);
        names[1] = BdatTouchStringCell("SYS_filelist", "filename", faces[1]);
        obj->FormatNotifyText("pic_face00", names[0]);
        obj->FormatNotifyText("pic_face01", names[1]);
        PaneSetVtxColorByName(obj->mLayout, "pic_face00", -1);

        if (obj->mCurrent.mArg3 < 0) {
            obj->mLayout->GetRootPane()->FindPaneByName("nul_anim_b", true)->SetVisible(true);
            obj->mLayout->GetRootPane()->FindPaneByName("nul_anim_g", true)->SetVisible(false);
            obj->mLayout->GetRootPane()->FindPaneByName("pic_kiz_b", true)->SetVisible(true);
            obj->mLayout->GetRootPane()->FindPaneByName("pic_rp_b", true)->SetVisible(false);
            if (obj->mCurrent.mArg3 <= -50) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_kizp04.tpl",
                    NULL));
            } else if (obj->mCurrent.mArg3 <= -16) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_kizp02.tpl",
                    NULL));
            } else {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_kizp01.tpl",
                    NULL));
            }
            if (res != NULL) {
                PaneSetTexPaletteByName(obj->mLayout, "pic_kiz_b", res);
            }
        } else {
            obj->mLayout->GetRootPane()->FindPaneByName("nul_anim_b", true)->SetVisible(false);
            obj->mLayout->GetRootPane()->FindPaneByName("nul_anim_g", true)->SetVisible(true);
            obj->mLayout->GetRootPane()->FindPaneByName("pic_kiz_g", true)->SetVisible(true);
            obj->mLayout->GetRootPane()->FindPaneByName("pic_rp_g", true)->SetVisible(false);
            if (obj->mCurrent.mArg3 >= 300) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_kizp00.tpl",
                    NULL));
            } else if (obj->mCurrent.mArg3 >= 50) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_kizp04.tpl",
                    NULL));
            } else if (obj->mCurrent.mArg3 >= 21) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_kizp03.tpl",
                    NULL));
            } else if (obj->mCurrent.mArg3 >= 16) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_kizp02.tpl",
                    NULL));
            } else {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_kizp01.tpl",
                    NULL));
            }
            if (res != NULL) {
                PaneSetTexPaletteByName(obj->mLayout, "pic_kiz_g", res);
            }
        }
        paneA->SetVisible(true);
        obj->mActiveAnim = obj->mAnimKizunaIn;
        break;
    }

    case 6:
        LayoutSetTextBoxFmtValue(obj->mLayout, "txt_buf",
                      BdatGetPtrDirect(getGlobal0E0(),
                                    "name", obj->mCurrent.mArg1),
                      0);
        paneD->SetVisible(true);
        obj->mActiveAnim = obj->mAnimIn;
        break;

    case 3: {
        paneC->SetVisible(true);
        res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                  ->GetResource(0x74696D67, "mf00_reg00_tut.tpl", NULL));
        if (res != NULL) {
            PaneSetTexPaletteByName(obj->mLayout, "pic_icon_g", res);
        }
        obj->mActiveAnim = obj->mAnimIn;
        break;
    }
    }

    // Start the active animation from its initial frame.
    obj->mLayout->BindAnimation(obj->mActiveAnim);
    obj->mLayout->SetAnimationEnable(obj->mActiveAnim, true);
    obj->mActiveAnim->SetFrame(0.0f);
    obj->mLayout->Animate(0);
}

// MenuUpdate_UpsertEntry - insert/select a window entry.
// r4 = entry type, r5..r7 = payload words. Selects an existing matching entry
// or appends into the first free slot; the general path preserves leading
// entries, clears the table, and re-appends around the new entry.
void CMenuUpdate::UpsertEntry(int type, u32 arg1, u32 arg2, u32 arg3) {
    // Local re-declarations in this order pin MWCC's parameter-save order.
    u32 sArg2 = arg2;
    int sType = type;
    u32 sArg1 = arg1;
    u32 sArg3 = arg3;

    // Free-slot scan over entries[0..6] only (entry 7 is never tested).
    int found = 0;
    if (this->mEntries[0].mType == 0) found = 1;
    else if (this->mEntries[1].mType == 0) found = 1;
    else if (this->mEntries[2].mType == 0) found = 1;
    else if (this->mEntries[3].mType == 0) found = 1;
    else if (this->mEntries[4].mType == 0) found = 1;
    else if (this->mEntries[5].mType == 0) found = 1;
    else if (this->mEntries[6].mType == 0) found = 1;
    if (!found) return;

    if (sType < 4) {
        if (this->mCurrent.mType == sType) return;
        // Counted loop (mtctr shape): match-type test precedes the free-slot
        // insert; inserting fills the slot then clears the one-shot flag.
        for (u8 i = 0; i < 8; i++) {
            CMenuUpdateEntry* e = &this->mEntries[i];
            if (e->mType == sType) return;
            if (e->mType == 0) {
                *e = CMenuUpdateEntry(sType, sArg1, sArg2, sArg3);
                if (!this->isRemoveRequested()) return;
                this->setField64(0);
                return;
            }
        }
        return;
    }

    if (sType == 6) {
        if (this->mCurrent.mArg1 == (int)sArg1) return;
        // Duplicate-substate probe (unrolled x4 by the compiler).
        u8 i;
        for (i = 0; i < 8; i++) {
            CMenuUpdateEntry* e = &this->mEntries[i];
            if (e->mType == 6 && e->mArg1 == (int)sArg1) return;
        }
        for (i = 0; i < 8; i++) {
            CMenuUpdateEntry* e = &this->mEntries[i];
            if (e->mType == 0) {
                *e = CMenuUpdateEntry(sType, sArg1, sArg2, sArg3);
                if (!this->isRemoveRequested()) return;
                this->setField64(0);
                return;
            }
        }
        return;
    }

    // General insert: rebuild the table as [kept tail][new entry][prefix].
    // Each scratch table is built by eight out-of-line entry ctor calls.
    CMenuUpdateEntry keepA[8]; // sp+0xc8..

    // Save the trailing active-window entries (types 4/5) into keepA.
    u8 i;
    u8 nA = 0;
    for (i = 0; i < 8; i++) {
        CMenuUpdateEntry* e = &this->mEntries[i];
        if (e->mType != 4 && e->mType != 5) break;
        keepA[nA++] = *e;
    }

    CMenuUpdateEntry keepB[8]; // sp+0x48..

    // Save the leading non-empty run (starting after the kept tail) keepB.
    u8 idx = nA;
    u8 nB = 0;
    for (; idx < 8; idx++) {
        if (this->mEntries[idx].mType == 0) break;
        keepB[nB++] = this->mEntries[idx];
    }

    // Blank the whole table.
    for (u8 k = 0; k < 8; k++) {
        this->mEntries[k] = CMenuUpdateEntry();
    }

    // Re-file: kept tail, the new entry, then the saved prefix run.
    u8 w = 0;
    for (u8 j = 0; j < nA; j++) {
        this->mEntries[w++] = keepA[j];
    }

    this->mEntries[w++] = CMenuUpdateEntry(sType, sArg1, sArg2, sArg3);

    for (u8 j = 0; j < nB; j++) {
        this->mEntries[w++] = keepB[j];
    }
}

// CheckBootGates - pause/transition guard; decrements a fade timer in 0x12C
int CMenuUpdate::CheckBootGates() {
    CMenuUpdate* obj = this;
    if (!isKizunaTalk() && !cf::CfGameManager::isGlobalCamFlagSet(0x1000000) &&
        cf::CfGameManager::isGlobalCamFlagSet((int)0xBFE40000)) {
        return 1;
    }
    if (CMenuTutorial::isCreated()) obj->mFloat12C = 4.0f;
    if (cf::CfGameManager::isSceneLoading()) return 1;
    if (cf::CfGameManager::isSceneActive()) return 1;
    if (!cf::CfGameManager::isSceneReadyForInput()) return 1;
    if (CMenuKizunaTalk::isCreated()) return 1;
    if (CMenuSkipTimer::isCreated()) return 1;
    // Clamp: subtract the fade step into the field, then clamp.
    // 0.0f is const-qualified so the load may hoist above the
    // member store, reproducing retail's sub/store/cmp/store order.
    obj->mFloat12C = obj->mFloat12C - 1.0f;
    if (obj->mFloat12C < 0.0f) {
        obj->mFloat12C = 0.0f;
    }
    return 0;
}

// EnterMode1Chime
void CMenuUpdate::EnterMode1Chime() {
    CMenuUpdate* obj = this;
    playUISound(0x1F);
    obj->mMode = 1;
}

// MaintainActive
void CMenuUpdate::MaintainActive() {
    CMenuUpdate* obj = this;

    if (cf::CfGameManager::isGlobalCamFlagSet(0x1000000) && obj->mCurrent.mType != 4 && obj->mCurrent.mType != 5) {
        // Active-window maintenance: compact the table around the active
        // entries (types 4/5) and re-file the saved header block after them.
        obj->mMode = 2;
        obj->mActiveAnim->SetFrame(0.0f);

        u8 nAct, iA, nRest, iB, k, w, j, iRest;
        CMenuUpdateEntry act[8]; // sp+0xa8
        nAct = 0;
        iA = 0;
        for (; iA < 8; iA++) {
            s32 f = obj->mEntries[iA].mType;
            if (f != 4 && f != 5) break;
            act[nAct++] = obj->mEntries[iA];
        }

        CMenuUpdateEntry rest[8]; // sp+0x28
        iB = nAct;
        nRest = 0;
        while (iB < 8) {
            if (obj->mEntries[iB].mType == 0) break;
            rest[nRest++] = obj->mEntries[iB];
            iB++;
        }

        for (k = 0; k < 8; k++) {
            obj->mEntries[k] = CMenuUpdateEntry();
        }

        w = 0;
        for (j = 0; j < nAct; j++) {
            obj->mEntries[w++] = act[j];
        }
        // Re-file the saved header block right after the active entries.
        obj->mEntries[w++] = obj->mCurrent;
        for (iRest = 0; iRest < nRest; iRest++) {
            obj->mEntries[w++] = rest[iRest];
        }

        obj->mCurrent = CMenuUpdateEntry();
    } else {
        // Confirm-button handling on the state-machine side.
        CPad* pad = cf::CfGameManager::getCurrentPad();
        if (pad->mPressedButtonFlags & 0x200) {
            if (isKizunaTalk() || CUICfManager::hasQuestRequest() || hasQuestWindow() ||
                CMenuQstCnt::isCreated()) {
                playUISound(5);
            } else {
                f32 v = getSceneFadeRemain(CfRes_getGameScene());
                // Retail tests each failure condition with a cror merge
                // ((v >= C4), (mFloat12C <= 0)) and exits to the common tail
                // when either negated test holds.
                if (!(v >= 1.0f) || !(obj->mFloat12C <= 0.0f)) {
                } else {
                    switch (obj->mCurrent.mType) {
                    case 1: CUICfManager::queueQuestLogMenu(obj->mCurrent.mArg1 & 0xFFFF); break;
                    case 2: CUICfManager::queueKizunagramMenu(0); break;
                    case 6: CUIWindowManager::createSysWinBuff(obj->mCurrent.mArg1 & 0xFFFF); break;
                    case 3: CUICfManager::queueTutorialListMenu(obj->mCurrent.mArg1 & 0xFFFF); break;
                    }
                }
            }
        }
        if (advanceAnimTransform(obj->mActiveAnim, 1.0f))
            obj->mMode = 2;
    }
}

// Remaining visibility (1 - fade alpha) of `scene`.
f32 getSceneFadeRemain(CScn* scene) {
    return 1.0f - scene->getFadeColor()->a;
}

// GuardFirstEntry
// GuardFirstEntry - idle-state handler (mode 2): closes the front window and
// compacts the remaining non-empty entries toward the front.
void CMenuUpdate::GuardFirstEntry() {
    CMenuUpdate* obj = this;
    if (cf::CfGameManager::isGlobalCamFlagSet(0x1000000) && obj->mEntries[0].mType != 4 &&
        obj->mEntries[0].mType != 5)
        return;
    if (CUICfManager::hasQuestRequest() || hasQuestWindow() || CMenuQstCnt::isCreated())
        return;

    if (obj->mEntries[0].mType == 0) {
        obj->setField64(1);
        return;
    }

    obj->mFloat128 = 0.0f;
    obj->mMode = 0;
    // Stash the closing entry in the header block, then blank slot 0.
    obj->mCurrent = obj->mEntries[0];
    {
        obj->mEntries[0] = CMenuUpdateEntry();
    }
    RebindLayout();

    // Compact entries[1..7] down over the freed front slots.
    CMenuUpdateEntry tmp[8]; // sp+0x18
    u8 i, n;
    n = 0;
    i = 1;
    for (; i < 8; i++) {
        if (obj->mEntries[i].mType == 0) break;
        tmp[n++] = obj->mEntries[i];
    }
    CMenuUpdateEntry* dst = obj->mEntries;
    CMenuUpdateEntry* src = tmp;
    for (int k = 0; k < 8; k++) {
        *dst = *src;
        src++;
        dst++;
    }
}

// This-adjusting thunks for the IWorkEvent (+0x6C) / IScnRender (+0x70)
// sub-vtables are compiler-emitted now that the bases are real classes.
