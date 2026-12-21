// Auto-scaffolded catalog TU for kyoshin/CPresentWin
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CPresentWin.hpp"
#include "kyoshin/code_80135FDC.hpp"

#include <stdio.h>
#include "kyoshin/code_80135FDC_State.hpp"





// Constructor: zero every field, except mField38 which starts at 1.
CPresentWin::CPresentWin() {
    mAccessor = NULL;
    mpLayout = NULL;
    mpAnimTrans0 = NULL;
    mpAnimTrans1 = NULL;
    mPane14 = NULL;
    mPane18 = NULL;
    mPane1C = NULL;
    mPane20 = NULL;
    mPane24 = NULL;
    mPane28 = NULL;
    mPane2C = NULL;
    mField30 = 0;
    mField31 = 0;
    mField32 = 0;
    mField33 = 0;
    mField34 = 0;
    mField36 = 0;
    mField37 = 0;
    mField38 = 1;
    mDataCount = 0;
}

// Destructor - base object destructor (D2); MWCC emits D1 with delete check
CPresentWin::~CPresentWin() {
}

// Init: load the layout + animation transforms, bind the font, enable the
// default animation and look up the 7 pane handles used by the window.
void CPresentWin::init(nw4r::lyt::ArcResourceAccessor* accessor) {
    mAccessor = accessor;


    buildLayout(&mpLayout, accessor, "mf70_cf60_syswin07.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mAccessor, "mf70_cf60_syswin07_in.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mAccessor, "mf70_cf60_syswin07_ef.brlan");

    ApplyFontToTxtPanes(
        mpLayout->GetRootPane(),
        (const nw4r::ut::Font*)static_cast<IDeviceFontInfo*>(
            CDeviceFont::getFontInfo(1, mpLayout))->getFont());

    mpLayout->SetAnimationEnable(mpAnimTrans1, false);
    mpLayout->SetAnimationEnable(mpAnimTrans0, true);
    mpLayout->Animate(0);

    nw4r::lyt::Pane* root = mpLayout->GetRootPane();
    mPane14 = root->FindPaneByName("nul_proportion", 1);
    mPane18 = root->FindPaneByName("nul_pcface01", 1);
    mPane1C = root->FindPaneByName("nul_pcface02", 1);
    mPane20 = root->FindPaneByName("txt_pcname01", 1);
    mPane24 = root->FindPaneByName("txt_pcname02", 1);
    mPane28 = root->FindPaneByName("pic_pcface01", 1);
    mPane2C = root->FindPaneByName("pic_pcface02", 1);

    setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("nul_slct", 1), 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_sysmes00", "", 0);
    SetLayoutSelfText(mPane20, "", 0);
    SetLayoutSelfText(mPane24, "", 0);

    char* s1 = BdatTouchStringCell("MNU_kyeassign", "help", 0x2b);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_close00", s1, 0);

    const char* msgName1 = cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1";
    char* handle1 = MakeTplNameSysFile(BdatGetU16ByTableKey("MNU_kyeassign", msgName1, 0x2b));
    nw4r::lyt::ArcResourceAccessor* mgr1 = CUICfManager_getArcResourceAccessor();
    void* tex1 = mgr1->GetResource(0x74696D67, handle1, NULL);
    if (tex1) {
        PaneSetTexPaletteByName(mpLayout, "pic_btn00", (TPLPalette*)tex1);
        // Texture dimensions are read before the pane lookup so the loads
        // schedule above the virtual call (retail interleaves them).
        CPresentTexDims* dims1 = ((CPresentTexObj*)tex1)->mChain->mDims;
        u16 h1 = dims1->mH;
        u16 w1 = dims1->mW;
        nw4r::lyt::Pane* pane1 = mpLayout->GetRootPane()->FindPaneByName("pic_btn00", 1);
        if (pane1) {
            nw4r::lyt::Size src1(h1, w1);
            pane1->SetSize(src1);
        }
    }

    char* s2 = BdatTouchStringCell("MNU_kyeassign", "help", 0x9b);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_change00", s2, 0);

    const char* msgName2 = cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1";
    char* handle2 = MakeTplNameSysFile(BdatGetU16ByTableKey("MNU_kyeassign", msgName2, 0x9b));
    nw4r::lyt::ArcResourceAccessor* mgr2 = CUICfManager_getArcResourceAccessor();
    void* tex2 = mgr2->GetResource(0x74696D67, handle2, NULL);
    if (tex2) {
        PaneSetTexPaletteByName(mpLayout, "pic_btn02", (TPLPalette*)tex2);
        CPresentTexDims* dims2 = ((CPresentTexObj*)tex2)->mChain->mDims;
        u16 h2 = dims2->mH;
        u16 w2 = dims2->mW;
        nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName("pic_btn02", 1);
        if (pane2) {
            nw4r::lyt::Size src2(h2, w2);
            pane2->SetSize(src2);
        }
    }
}

void CPresentWin::update() {
    if (mField30 == 0) {
        return;
    }
    switch (mField37) {
    case 1:
        stepOpenAnim();
        break;
    case 3:
        stepCloseAnim();
        break;
    case 4:
        stepResultAnim();
        break;
    }
    mpLayout->Animate(0);
}

// Draw the present window layout if active and in the right state
void CPresentWin::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mField30 == 0) return;
    if (mField37 == 0) return;
    drawLayout(mpLayout, drawInfo, 0, 1);
}

// Unload: wait for the VI, drop the active flag, destroy the layout through
// its vtable slot-2 virtual (guarded by the retail double null check) and
// clear the layout + accessor pointers.
void CPresentWin::term() {
    CDeviceVI::waitForDrawDone();
    mField30 = 0;
    if (mpLayout != NULL) {
        nw4r::lyt::Layout* p = mpLayout;
        delete p;
        mpLayout = NULL;
    }
    mAccessor = NULL;
}

u32 CPresentWin::isActive() { return mField30; }

u32 CPresentWin::isSettled() { return mField38; }

// Open handler: mark the window active, rebuild the item data, repaint the
// labels, load the "timg" texture for mPane2C and the message texture, then
// position the message pane at the texture's dimensions.
void CPresentWin::open() {
    if (mField37 != 0) return;
    mField37 = 1;
    mField38 = 0;
    mField30 = 1;
    collectData();
    repaintItemA();

    SetLayoutSelfText(mPane24, "", 0);
    void* tex = mAccessor->GetResource(0x74696D67, "mf00_com00_dmy.tpl", NULL);
    if (tex) {
        PaneSetTexPalette(mPane2C, (TPLPalette*)tex);
    }

    char* s1 = BdatTouchStringCell("MNU_kyeassign", "help", 0x2b);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_close00", s1, 0);
    char* s2 = BdatTouchStringCell("MNU_kyeassign", "help", 0x9b);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_change00", s2, 0);

    const char* msgName = cf::CfGameManager::isClassicController(-1)
                              ? "fileID_2"
                              : "fileID_1";
    char* handle = MakeTplNameSysFile(BdatGetU16ByTableKey("MNU_kyeassign", msgName, 0x9b));
    nw4r::lyt::ArcResourceAccessor* mgr = CUICfManager_getArcResourceAccessor();
    void* tex2 = mgr->GetResource(0x74696D67, handle, NULL);
    if (tex2) {
        PaneSetTexPaletteByName(mpLayout, "pic_btn02", (TPLPalette*)tex2);
        // Texture dimensions are read before the pane lookup so the loads
        // schedule above the call (retail interleaves them).
        CPresentTexDims* dims = ((CPresentTexObj*)tex2)->mChain->mDims;
        u16 h = dims->mH;
        u16 w = dims->mW;
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("pic_btn02", 1);
        if (pane) {
            nw4r::lyt::Size src(h, w);
            pane->SetSize(src);
        }
    }
    playUISound(0xd);
}

// State-machine transition: if state == 2, advance to state 3 and clear sub-state
void CPresentWin::advanceState() {
    if (mField37 != 2) return;
    mField37 = 3;
    mField38 = 0;
    playUISound(0xe);
}

// Retail uses the -O4,s shape (_savegpr_29 at only 3 saved GPRs).
// Present-window rank display (state 2): look up the player's time for the
// current item, show the appropriate rank/result panes + textures, then hand
// control to the closing animation.
void CPresentWin::showRank() {
    if (mField37 != 2) return;

    u32 itemId = BdatGetItemId(mField34) & 0xFFFF;

    int rank = lookupRank(mField33);
    if (rank == 8) rank = 3;


    char buf[0x20];
    sprintf(buf, "FSplus%d", rank);

    int res = BdatGetS8Direct((const char*)::cf::CfBdat::spItmCollectListFileData, (const char*)buf, (int)((const char*)itemId));

    if ((s8)res < 0) {
        // Time not met: hide the result panes, show the failure panes and a
        // texture matching how far off the player was.
        setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("nul_anim_b", 1), 1);
        setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("nul_anim_g", 1), 0);
        setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("pic_kiz_b", 1), 1);

        void* tex;
        if ((s8)res <= -0x32) {
            tex = CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_kizp04.tpl", NULL);
        } else if ((s8)res <= -0x10) {
            tex = CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_kizp02.tpl", NULL);
        } else {
            tex = CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_kizp01.tpl", NULL);
        }
        if (tex) {
            PaneSetTexPaletteByName(mpLayout, "pic_kiz_b", (TPLPalette*)tex);
        }
    } else {
        // Time met: show the result panes and a texture matching the rank.
        setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("nul_anim_b", 1), 0);
        setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("nul_anim_g", 1), 1);
        setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("pic_kiz_g", 1), 1);

        void* tex;
        if ((s8)res >= 0x12c) {
            tex = CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_kizp00.tpl", NULL);
        } else if ((s8)res >= 0x32) {
            tex = CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_kizp04.tpl", NULL);
        } else if ((s8)res >= 0x15) {
            tex = CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_kizp03.tpl", NULL);
        } else if ((s8)res >= 0x10) {
            tex = CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_kizp02.tpl", NULL);
        } else {
            tex = CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, "mf00_com00_kizp01.tpl", NULL);
        }
        if (tex) {
            PaneSetTexPaletteByName(mpLayout, "pic_kiz_g", (TPLPalette*)tex);
        }
    }

    // Rank sound + collection bookkeeping (skipped entirely for a 0 result).
    if ((s8)res >= 1 || (s8)res != 0) {
        if ((s8)res >= 1) {
            playUISound(0x34);
        } else {
            playUISound(0x36);
        }
        u32 idxA = lookupRank(mField32);
        u32 idxB = lookupRank(mField33);
        AdjustRelateValue(idxA, idxB, (s8)res);
    }
    // Rebuild the item labels and message texture, then start the close
    // animation.
    char* s1 = BdatTouchStringCell("MNU_kyeassign", "help", 0x2c);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_close00", s1, 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_change00", "", 0);

    void* tex = mAccessor->GetResource(0x74696D67, "mf00_com00_dmy.tpl", NULL);
    if (tex) {
        PaneSetTexPaletteByName(mpLayout, "pic_btn02", (TPLPalette*)tex);
    }

    mField37 = 4;
    mField38 = 0;
    mpLayout->SetAnimationEnable(mpAnimTrans0, false);
    mpLayout->SetAnimationEnable(mpAnimTrans1, true);
    mpAnimTrans1->SetFrame(0.0f);
}

// Store the anim index (+0x34), call the anim loader, then bind the loaded
// frame ("txt_sysmes00" text box) through the +8 layout.
void CPresentWin::setAnimText(u16 idx) {
    mField34 = idx;
    void* anim = BuildItemNameStr(idx);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_sysmes00", (char*)anim, 0);
}

// Step the selected labelled pane counter backwards, wrapping through
// mDataCount; when the two counters collide after a step, step again. Then
// tail-call the repaint helper for the active path.
void CPresentWin::stepCounterBack() {
    if (mField36 != 0) return;
    if (mField31 != 0) {
        mField33 = (u8)(mField33 - 1);
        if ((s8)mField33 < 0) mField33 = mDataCount - 1;
        if ((s8)mField33 == (s8)mField32) {
            mField33 = (u8)(mField33 - 1);
            if ((s8)mField33 < 0) mField33 = mDataCount - 1;
        }
        repaintItemB();
    } else {
        mField32 = (u8)(mField32 - 1);
        if ((s8)mField32 < 0) mField32 = mDataCount - 1;
        repaintItemA();
    }
}

// Advance the present-window frame counter. mField31 selects which counter
// advances; mField32/mField33 wrap around at mDataCount. If the two counters
// collide after an advance, the secondary one steps again.
void CPresentWin::stepCounter() {
    if (mField36 != 0) return;
    if (mField31 != 0) {
        mField33 = (u8)(mField33 + 1);
        if ((s8)mField33 >= mDataCount) mField33 = 0;
        if ((s8)mField33 == (s8)mField32) {
            mField33 = (u8)(mField33 + 1);
            if ((s8)mField33 >= mDataCount) mField33 = 0;
        }
        repaintItemB();
    } else {
        mField32 = (u8)(mField32 + 1);
        if ((s8)mField32 >= mDataCount) mField32 = 0;
        repaintItemA();
    }
}

// retail: tail-branch to stepPresentCounterBack (passes `this` through in r3)
void CPresentWin::dispatchCounterStepBack() { stepCounterBack(); }

// Toggle mField31 (which animation path is active). When toggling ON, skip the
// frame if the secondary counter would collide; when OFF, repaint the label
// and (re)load the texture bound to mPane2C.
void CPresentWin::togglePath() {
    mField31 = (u8)((mField31 ^ 1) != 0);
    if (mField31) {
        if ((s8)mField33 == (s8)mField32) {
            mField33 = (u8)(mField32 + 1);
            if ((s8)mField33 >= mDataCount) mField33 = 0;
        }
        repaintItemB();
    } else {
        SetLayoutSelfText(mPane24, "", 0);
        void* tex = mAccessor->GetResource(0x74696D67, "mf00_com00_dmy.tpl", NULL);
        if (tex) {
            PaneSetTexPalette(mPane2C, (TPLPalette*)tex);
        }
    }
}

u32 CPresentWin::getPath() { return mField31; }

u32 CPresentWin::isBusy() { return mField36; }

// Get the world position of the selected pane of another present window and
// scale its x by that window's label pane (+0x14) horizontal scale factor.
nw4r::math::VEC3 getPresentPaneWorldPos(CPresentWin* src) {
    nw4r::math::VEC3 v = AccumPaneWorldPos(src->mField31 != 0 ? src->mPane1C : src->mPane18);
    v.x = v.x * src->mPane14->GetScale().x;
    return v;
}

// retail: lbz r4,0x32(r3); b lookupPresentRank
u8 CPresentWin::getRankA() { return lookupRank(mField32); }

// retail: lbz r4,0x33(r3); b lookupPresentRank
u8 CPresentWin::getRankB() { return lookupRank(mField33); }

void CPresentWin::stepOpenAnim() {
    if (advanceAnimTransform(mpAnimTrans0, 1.0f) != 0) {
        mField37 = 2;
        mField38 = 1;
    }
}

void CPresentWin::stepCloseAnim() {
    if (AnimRewindFrame(mpAnimTrans0, 1.0f)) {
        mField37 = 0;
        mField38 = 1;
        mField31 = 0;
        mField36 = 0;
        mField30 = 0;
    }
}

// Frame-update handler: when animTrans1 finishes, switch to state 2, enable
// both animations, show the window and reset the two labelled panes.
void CPresentWin::stepResultAnim() {
    if (advanceAnimTransform(mpAnimTrans1, 1.0f) != 0) {
        mField37 = 2;
        mField38 = 1;
        mpLayout->SetAnimationEnable(mpAnimTrans1, false);
        mpLayout->SetAnimationEnable(mpAnimTrans0, true);
        mField36 = 1;
        setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("nul_anim_b", 1), 0);
        setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("nul_anim_g", 1), 0);
    }
}

// Retail uses the stmw/lmw block-save frame for these two (-O4,s unit).
// Repaint helper for the mField32 (primary) item: look up the item name and
// message id from the BDAT table, bind the name to pane20's text box and the
// message texture to mPane28.
void CPresentWin::repaintItemA() {
    u8 idx = lookupRank(mField32);
    char* name = BdatGetPtrDirect(::cf::CfBdat::spBtlPcListFileData, "name", idx);
    SetLayoutSelfText(mPane20, name, 0);
    u32 msgId = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", idx) & 0xFFFF;
    void* tex = mAccessor->GetResource(0x74696D67, MakeTplNameSysFile(msgId), NULL);
    if (tex != NULL) {
        PaneSetTexPalette(mPane28, (TPLPalette*)tex);
    }
}

// Same repaint for the mField33 (secondary) item, targeting mPane24/mPane2C.
void CPresentWin::repaintItemB() {
    u8 idx = lookupRank(mField33);
    char* name = BdatGetPtrDirect(::cf::CfBdat::spBtlPcListFileData, "name", idx);
    SetLayoutSelfText(mPane24, name, 0);
    u32 msgId = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", idx) & 0xFFFF;
    void* tex = mAccessor->GetResource(0x74696D67, MakeTplNameSysFile(msgId), NULL);
    if (tex != NULL) {
        PaneSetTexPalette(mPane2C, (TPLPalette*)tex);
    }
}

// Retail uses the stmw/lmw block-save frame (-O4,s unit).
// Retail calls this from openPresentWin rather than inlining it.
void CPresentWin::collectData() {
    mDataCount = 0;
    u8 count = code80135FDC_getByte_64077();
    for (u8 i = 0; i < count; i++) {
        u8 val = GetCollectedFlagByte(i);
        if (val <= 8) {
            u8 idx = mDataCount;
            mDataArray[idx] = val;
            mDataCount = idx + 1;
        }
    }
}

u8 CPresentWin::lookupRank(u32 index) {
    u8 limit = mDataCount;
    if (index >= limit) return 0;
    return mDataArray[index];
}
