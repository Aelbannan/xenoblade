// Auto-scaffolded catalog TU for kyoshin/makecrystal/CMCCrystalList
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/makecrystal/CMCCrystalList.hpp"

#include <cstdio>
#include <nw4r/lyt.h>
#include "monolib/util/MemManager.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/work/CEventFile.hpp"

#include <revolution/os/OSError.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CQuestWindow_Pane.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <nw4r/ut/ut_PackedFont.h>



// Retail 0x80224580: constructor. Flat C-linkage free function (retail symbol
// is the unmangled __ct__CMCCrystalList, called as such from
// CModelDispMakeCrystal). Stores the retail vtable label, default-constructs
// both mem-region members, zeroes every pointer/flag field, then clears the
// 8 slot states with a rolled u8-counter loop (-O4,s shape).
CMCCrystalList::CMCCrystalList()
{
    mFileHandle1 = nullptr;
    mFileHandle2 = nullptr;
    mArcResAccessor = nullptr;
    mArcResAccessor2 = nullptr;
    mLayout = nullptr;
    mAnimTrans1 = nullptr;
    mAnimTrans2 = nullptr;
    mAnimTrans3 = nullptr;
    mAnimTrans4 = nullptr;
    mAnimRes5 = nullptr;
    mState = 0;
    mStateIdx = CRYSTAL_LIST_STATE_IDLE;
    mDataFlag = 0;
    mIsActive = 1;
    for (u8 i = 0; i < 8; i++) {
        mSlotStates[i] = 0;
    }
}


// Real destructor: the two embedded region members are typed members, so MWCC
// destroys them (+0x14 then +0x04) and runs the retail delete-flag epilogue.
CMCCrystalList::~CMCCrystalList() {}

// Retail 0x80222848: start async loads of the crystal-list layout archive
// (root name) and its secondary archive (+0x1a), then clear mDataFlag.
void CMCCrystalList::crystalListLoadFiles()
{
    mFileHandle1 = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/MCCrystalList.arc", this, 0, 0);
    mFileHandle2 = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/tpl/CrystalIcon.arc", this, 0, 0);
    mDataFlag = 0;
}

// Retail 0x802246F8: state-machine dispatcher. When mState != 0, dispatch on
// mStateIdx (1..8) to the per-state animation handlers, then re-animate the
// layout (virtual Animate at vtable+0x38, r4 = 0 option). Index 0 (idle) and
// out-of-range values fall straight through to the same Animate tail.
void CMCCrystalList::crystalListDispatch()
{
    if (mState != 0) {
        switch (mStateIdx) {
        case CMCCrystalList::CRYSTAL_LIST_STATE_IDLE: break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_WAIT_ANIM1: crystalListWaitAnim1To2(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_WAIT_ANIM2: crystalListWaitAnim2To3(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_POLL_SLOTS: crystalListPollSlots(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_REWIND_ANIM2: crystalListRewindAnim2To5(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_REWIND_ANIM1: crystalListRewindAnim1To0(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_WAIT_ANIM3: crystalListWaitAnim3To3(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_REWIND_ANIM3: crystalListRewindAnim3To3(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_WAIT_ANIM4: crystalListWaitAnim4To3(); break;
        }
        mLayout->Animate(0);
    }
}

namespace nw4r { namespace lyt { class DrawInfo; } }

void CMCCrystalList::crystalListDrawIfActive(nw4r::lyt::DrawInfo* drawInfo)
{
    if (mState != 0) {
        drawLayout(mLayout, drawInfo, 0, 1);
    }
}

// Retail 0x80222984: full teardown of the crystal-list UI.
void CMCCrystalList::crystalListTerm() {
    closeFileHandle(&mFileHandle1);
    closeFileHandle(&mFileHandle2);
    mState = 0;
    if (mLayout != nullptr) {
        mLayout->UnbindAllAnimation();
    }
    if (mAnimRes5 != nullptr) {
        delete mAnimRes5;
        mAnimRes5 = nullptr;
    }
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcResAccessor);
    releaseArcResourceAccessor(mArcResAccessor2);
    mArcResAccessor = nullptr;
    mArcResAccessor2 = nullptr;
    mMemRegion1.deleteRegion();
    mMemRegion2.deleteRegion();
}


u32 CMCCrystalList::crystalListGetDataFlag() { return mDataFlag; }

u32 CMCCrystalList::crystalListIsActive() { return mIsActive; }

void CMCCrystalList::crystalListState0To1()
{
    if (mStateIdx == CMCCrystalList::CRYSTAL_LIST_STATE_IDLE) {
        mStateIdx = CMCCrystalList::CRYSTAL_LIST_STATE_WAIT_ANIM1;
        mIsActive = 0;
        crystalListEnableAnim1();
    }
}

void CMCCrystalList::crystalListState3To6()
{
    if (mStateIdx == CMCCrystalList::CRYSTAL_LIST_STATE_POLL_SLOTS) {
        mStateIdx = CMCCrystalList::CRYSTAL_LIST_STATE_WAIT_ANIM3;
        mIsActive = 0;
        crystalListEnableAnim3();
    }
}

void CMCCrystalList::crystalListState3To7()
{
    if (mStateIdx == CMCCrystalList::CRYSTAL_LIST_STATE_POLL_SLOTS) {
        mStateIdx = CMCCrystalList::CRYSTAL_LIST_STATE_REWIND_ANIM3;
        mIsActive = 0;
        crystalListEnableAnim3();
    }
}

void CMCCrystalList::crystalListState3To8()
{
    if (mStateIdx == CMCCrystalList::CRYSTAL_LIST_STATE_POLL_SLOTS) {
        mStateIdx = CMCCrystalList::CRYSTAL_LIST_STATE_WAIT_ANIM4;
        mIsActive = 0;
        crystalListEnableAnim4();
    }
}

void CMCCrystalList::crystalListState3To4()
{
    if (mStateIdx == CMCCrystalList::CRYSTAL_LIST_STATE_POLL_SLOTS) {
        mStateIdx = CMCCrystalList::CRYSTAL_LIST_STATE_REWIND_ANIM2;
        mIsActive = 0;
        crystalListEnableAnim2();
    }
}

// Retail 0x80222B14: stamp one crystal slot's name/count text panes, then
// look up its material/texture description in the BDAT sheet and bind it.
// kind selects which of seven texture-name strings gets resolved.
void CMCCrystalList::crystalListSetSlot(u32 idx, u32 id, u16 countArg) {
    char buf[0x20];
    u32 slot;
    // BDAT name lookup happens BEFORE the slot number is computed.
    char* name = BdatGetPtrDirect((const void*)::cf::CfBdat::spBtlSkillListFileData, "name", id);
    slot = idx + 1;
    sprintf(buf, "txt_listname%02d", slot);
    LayoutSetTextBoxFmtValue(mLayout, buf, name, 0);
    sprintf(buf, "txt_listvalue%02d", slot);
    setLayoutTextBoxNumber(mLayout, buf, countArg);
    sprintf(buf, "txt_listpara%02d", slot);
    char* desc = BdatTouchStringCell("MNU_item", "name", 0x21);
    LayoutSetTextBoxFmtValue(mLayout, buf, desc, 0);

    TPLPalette* tex = NULL;
    switch (BdatGetU8Direct((const void*)::cf::CfBdat::spBtlSkillListFileData, "atr_type", id)) {
    case 0:
        tex = (TPLPalette*)mArcResAccessor2->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys00.tpl", NULL);
        break;
    case 4:
        tex = (TPLPalette*)mArcResAccessor2->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys01.tpl", NULL);
        break;
    case 5:
        tex = (TPLPalette*)mArcResAccessor2->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys02.tpl", NULL);
        break;
    case 6:
        tex = (TPLPalette*)mArcResAccessor2->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys03.tpl", NULL);
        break;
    case 7:
        tex = (TPLPalette*)mArcResAccessor2->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys04.tpl", NULL);
        break;
    case 8:
        tex = (TPLPalette*)mArcResAccessor2->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys05.tpl", NULL);
        break;
    case 9:
        tex = (TPLPalette*)mArcResAccessor2->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys06.tpl", NULL);
        break;
    }
    if (tex != NULL) {
        sprintf(buf, "pic_ethcol%02d", slot);
        PaneSetTexPaletteByName(mLayout, (const char*)buf, tex);
    }
}

// Retail 0x80222D9C: restamp every crystal slot's text panes from the BDAT
// sheet and re-resolve each slot's icon texture. When arg == 0 and the list is
// in an active state, also refresh visibility and clear the slot's active
// flag (note: index runs 1..8, so slot 0 is never cleared - retail quirk).
void CMCCrystalList::crystalListClearSlots(u32 arg) {
    if (arg == 0 && mStateIdx >= CMCCrystalList::CRYSTAL_LIST_STATE_POLL_SLOTS) {
        crystalListDisableAnims();
    }
    for (u8 i = 1; i <= 8; i++) {
        char buf[0x28];
        sprintf(buf, "txt_listname%02d", i);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", 0);
        sprintf(buf, "txt_listvalue%02d", i);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", 0);
        sprintf(buf, "txt_listpara%02d", i);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", 0);

        TPLPalette* tex = (TPLPalette*)mArcResAccessor->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_com00_dmy.tpl", NULL);
        if (tex != NULL) {
            sprintf(buf, "pic_ethcol%02d", i);
            PaneSetTexPaletteByName(mLayout, (const char*)buf, tex);
        }

        if (arg == 0 && mStateIdx >= CMCCrystalList::CRYSTAL_LIST_STATE_POLL_SLOTS) {
            sprintf(buf, "pic_heat%02d", i);
            setPaneVisible(
                mLayout->GetRootPane()->FindPaneByName(buf, true), 0);
            AnimJumpToLast(
                mLayout->GetRootPane()->FindPaneByName(buf, true),
                mAnimRes5);
            mSlotStates[i] = 0;
        }
    }
    mLayout->Animate(0);
}

// Retail 0x80224DA4: format the pane name for slot idx+1, look up two panes
// through the layout root (a fixed label pane and the formatted slot pane),
// then return the resulting world position (ScalePaneWorldPos fills it; the
// by-value VEC3 result uses the caller's hidden r3 pointer).
nw4r::math::VEC3 CMCCrystalList::crystalListAlignSlot(u8 idx)
{
    nw4r::math::VEC3 pos;
    char buf[0x28];
    sprintf(buf, "nul_list%02d", idx + 1);
    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    ScalePaneWorldPos(
        &pos,
        rootPane->FindPaneByName(buf, true),
        rootPane->FindPaneByName("nul_proportion", true),
        rootPane);
    return pos;
}

// Retail 0x80223004: resolve the three text/icon panes for slot idx+1, then
// apply a state update selected by `kind` (0/1/2) with threshold `val`:
// kind 0: >=200 -> mark slot active, bind anim, optionally bind 'itmg' texture
//         < 200 -> clear slot, bind anim only
// kind 1: >=300 -> like kind 0 but with the second texture name;
//         < 300 -> clear slot and (if texture found) rebind via AnimJumpToLast
// kind 2: always clear slot; optional texture + AnimJumpToLast rebind.
// Finally toggles pane visibility: first two panes follow `result`, the third
// gets its inverse.
void CMCCrystalList::crystalListUpdateSlot(u32 idx, u32 val, u8 kind) {
    u32 slot = idx + 1;
    nw4r::lyt::Pane* paneA;
    nw4r::lyt::Pane* paneB;
    nw4r::lyt::Pane* paneC;
    bool result;
    char buf[0x20];

    sprintf(buf, "txt_listpara%02d", slot);
    paneA = mLayout->GetRootPane()->FindPaneByName(buf, true);
    sprintf(buf, "txt_listvalue%02d", slot);
    paneB = mLayout->GetRootPane()->FindPaneByName(buf, true);
    sprintf(buf, "pic_heat%02d", slot);
    paneC = mLayout->GetRootPane()->FindPaneByName(buf, true);

    result = true;
    switch (kind) {
    case 0:
        if (val >= 200) {
            mSlotStates[idx] = 1;
            crystalListDisableAnims();
            AnimResetToFirst(paneC, mAnimRes5);
            TPLPalette* tex = (TPLPalette*)mArcResAccessor->GetResource(
                0x74696D67, "mf10_cry00_heat.tpl", NULL); // 'itmg'
            if (tex != NULL) {
                PaneSetTexPalette(paneC, tex);
            }
            result = false;
        } else {
            mSlotStates[idx] = 0;
            crystalListDisableAnims();
            AnimResetToFirst(paneC, mAnimRes5);
        }
        break;
    case 1:
        if (val >= 300) {
            mSlotStates[idx] = 1;
            crystalListDisableAnims();
            AnimResetToFirst(paneC, mAnimRes5);
            TPLPalette* tex = (TPLPalette*)mArcResAccessor->GetResource(
                0x74696D67, "mf10_cry00_mega.tpl", NULL);
            if (tex != NULL) {
                PaneSetTexPalette(paneC, tex);
            }
            result = false;
        } else {
            mSlotStates[idx] = 0;
            TPLPalette* tex = (TPLPalette*)mArcResAccessor->GetResource(
                0x74696D67, "mf10_cry00_heat.tpl", NULL);
            if (tex != NULL) {
                PaneSetTexPalette(paneC, tex);
                crystalListDisableAnims();
                AnimJumpToLast(paneC, mAnimRes5);
            }
            result = false;
        }
        break;
    case 2:
        mSlotStates[idx] = 0;
        {
            TPLPalette* tex = (TPLPalette*)mArcResAccessor->GetResource(
                0x74696D67, "mf10_cry00_mega.tpl", NULL);
            if (tex != NULL) {
                PaneSetTexPalette(paneC, tex);
                crystalListDisableAnims();
                AnimJumpToLast(paneC, mAnimRes5);
            }
        }
        result = false;
        break;
    }

    setPaneVisible(paneA, result);
    setPaneVisible(paneB, result);
    setPaneVisible(paneC, !result);
}

// Retail 0x802232E4: reset anim trans 4's frame to 0, then re-animate the
// layout (virtual Animate at vtable+0x38, r4 = 0 option).
void CMCCrystalList::crystalListResetAnim4Play()
{
    crystalListEnableAnim4();
    mAnimTrans4->SetFrame(0.0f);
    mLayout->Animate(0);
}

// Retail 0x80223334: switch to anim set 3 (crystalListEnableAnim3), rewind anim trans
// 3 to (frame-size - sentinel) frames, then re-animate the layout.
void CMCCrystalList::crystalListResetAnim3()
{
    crystalListEnableAnim3();
    float f = mAnimTrans3->GetFrameSize();
    f = f - 1.0f;
    mAnimTrans3->SetFrame(f);
    mLayout->Animate(0);
}

// Retail 0x802233AC: wait for anim trans 1 (via advanceAnimTransform) to finish,
// then enter state 2 and run crystalListEnableAnim2.
void CMCCrystalList::crystalListWaitAnim1To2()
{
    if (advanceAnimTransform(mAnimTrans1, 1.0f)) {
        mStateIdx = CMCCrystalList::CRYSTAL_LIST_STATE_WAIT_ANIM2;
        crystalListEnableAnim2();
    }
}

// Retail 0x802233F8: wait for anim trans 2 to finish, then activate state 3.
void CMCCrystalList::crystalListWaitAnim2To3()
{
    if (advanceAnimTransform(mAnimTrans2, 1.0f) != 0) {
        mStateIdx = CMCCrystalList::CRYSTAL_LIST_STATE_POLL_SLOTS;
        mIsActive = 1;
    }
}

// Retail 0x80223444: for each crystal slot in state 1, run crystalListStepSlot.
// u8 loop counter: MWCC masks it once into r4 (clrlwi), which serves both as
// the array-index add operand and the second call argument.
void CMCCrystalList::crystalListPollSlots()
{
    for (u8 i = 0; i < 8; i++) {
        if ((s8)mSlotStates[i] == 1) {
            crystalListStepSlot(i);
        }
    }
}


// Retail 0x80223498: wait for anim trans 2 (via AnimRewindFrame) to finish,
// then enter state 5 and run crystalListEnableAnim1.
void CMCCrystalList::crystalListRewindAnim2To5()
{
    if (AnimRewindFrame(mAnimTrans2, 1.0f) != 0) {
        mStateIdx = CMCCrystalList::CRYSTAL_LIST_STATE_REWIND_ANIM1;
        crystalListEnableAnim1();
    }
}

// Retail 0x802234E4: wait for anim trans 1 (via AnimRewindFrame) to finish,
// then reset to state 0 and activate.
void CMCCrystalList::crystalListRewindAnim1To0()
{
    if (AnimRewindFrame(mAnimTrans1, 1.0f) != 0) {
        mStateIdx = CMCCrystalList::CRYSTAL_LIST_STATE_IDLE;
        mIsActive = 1;
    }
}

// Retail 0x80223530: wait for anim trans 3 to finish, then activate state 3.
void CMCCrystalList::crystalListWaitAnim3To3()
{
    if (advanceAnimTransform(mAnimTrans3, 1.0f) != 0) {
        mStateIdx = CMCCrystalList::CRYSTAL_LIST_STATE_POLL_SLOTS;
        mIsActive = 1;
    }
}

// Retail 0x8022357C: wait for anim trans 3 (via AnimRewindFrame) to finish,
// then activate state 3.
void CMCCrystalList::crystalListRewindAnim3To3()
{
    if (AnimRewindFrame(mAnimTrans3, 1.0f) != 0) {
        mStateIdx = CMCCrystalList::CRYSTAL_LIST_STATE_POLL_SLOTS;
        mIsActive = 1;
    }
}

// Retail 0x802235C8: wait for anim trans 4 (via advanceAnimTransform) to finish,
// then activate state 3.
void CMCCrystalList::crystalListWaitAnim4To3()
{
    if (advanceAnimTransform(mAnimTrans4, 1.0f) != 0) {
        mStateIdx = CMCCrystalList::CRYSTAL_LIST_STATE_POLL_SLOTS;
        mIsActive = 1;
    }
}

// crystalListStepSlot (recovered): format the slot icon pane name (fmt @ 0x13E),
// resolve the pane through the layout root FindPaneByName virtual, and when
// the StepAnimLinkFrame check passes, clear the slot's state byte.
// The -O4,s unit merges the r30/r31 saves into the retail stmw r30 prologue.
void CMCCrystalList::crystalListStepSlot(u32 idx) {
    char buf[0x20];
    sprintf(buf, "pic_heat%02d", idx + 1);
    nw4r::lyt::Pane* pane =
        mLayout->GetRootPane()->FindPaneByName(buf, true);
    if (StepAnimLinkFrame(pane, mAnimRes5) != 0) {
        mSlotStates[idx] = 0;
    }
}

// Retail 0x802254D8: layout animation setup. Disable anim resource 5 across
// the whole pane tree (recursive via the root pane), then toggle the
// per-layout anim transforms: disable 4/3/2, enable 1.
void CMCCrystalList::crystalListEnableAnim1()
{
    mLayout->GetRootPane()->SetAnimationEnable(*mAnimRes5, false, true);
    mLayout->SetAnimationEnable(mAnimTrans4, false);
    mLayout->SetAnimationEnable(mAnimTrans3, false);
    mLayout->SetAnimationEnable(mAnimTrans2, false);
    mLayout->SetAnimationEnable(mAnimTrans1, true);
}

// Retail 0x80225554: same setup, disable 4/3/1, enable 2.
void CMCCrystalList::crystalListEnableAnim2()
{
    mLayout->GetRootPane()->SetAnimationEnable(*mAnimRes5, false, true);
    mLayout->SetAnimationEnable(mAnimTrans4, false);
    mLayout->SetAnimationEnable(mAnimTrans3, false);
    mLayout->SetAnimationEnable(mAnimTrans1, false);
    mLayout->SetAnimationEnable(mAnimTrans2, true);
}

// Retail 0x80225650: same setup, disable 4/1/2, enable 3.
void CMCCrystalList::crystalListEnableAnim3()
{
    mLayout->GetRootPane()->SetAnimationEnable(*mAnimRes5, false, true);
    mLayout->SetAnimationEnable(mAnimTrans4, false);
    mLayout->SetAnimationEnable(mAnimTrans1, false);
    mLayout->SetAnimationEnable(mAnimTrans2, false);
    mLayout->SetAnimationEnable(mAnimTrans3, true);
}

// Retail 0x8022570C: same setup, disable 1/2/3, enable 4.
void CMCCrystalList::crystalListEnableAnim4()
{
    mLayout->GetRootPane()->SetAnimationEnable(*mAnimRes5, false, true);
    mLayout->SetAnimationEnable(mAnimTrans1, false);
    mLayout->SetAnimationEnable(mAnimTrans2, false);
    mLayout->SetAnimationEnable(mAnimTrans3, false);
    mLayout->SetAnimationEnable(mAnimTrans4, true);
}

// Retail 0x802257C8: disable all four layout anim transforms, then enable the
// root-pane animation resource (only once mStateIdx has reached state 3).
void CMCCrystalList::crystalListDisableAnims() {
    if (mStateIdx >= CMCCrystalList::CRYSTAL_LIST_STATE_POLL_SLOTS) {
        mLayout->SetAnimationEnable(mAnimTrans1, false);
        mLayout->SetAnimationEnable(mAnimTrans2, false);
        mLayout->SetAnimationEnable(mAnimTrans3, false);
        mLayout->SetAnimationEnable(mAnimTrans4, false);
        mLayout->GetRootPane()->SetAnimationEnable(*mAnimRes5, true, true);
    }
}

// Retail 0x80225890: file-load callback for the crystal list. Two files can
// load asynchronously: the main crystal-list layout (mFileHandle1) and a
// second resource archive (mFileHandle2). Each branch mirrors the
// CMCCrystalInfo::OnFileEvent shape: region-guarded file buffer, layout
// build (layout + 4 anim transforms + anim resource 5), font pane bind,
// per-slot text stamping, and final activation flags.
// -O4,s: retail uses the stmw r28 multi-save prologue.
bool CMCCrystalList::OnFileEvent(CEventFile* pEventFile)
{
    // One function-scope fileData so both archive branches share the r29 color
    // (per-branch locals were r29 in file 1 and r28 in file 2).
    u8* fileData;
    if (mFileHandle1 == pEventFile->mFileHandle) {
        // === crystal list file 1 loaded ===
        mMemRegion1.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x10000,
            "CMCCrystalList", 0);
        Class_8045F858 regionGuard1(&mMemRegion1);

        fileData = mFileHandle1->mData;
        mFileHandle1->mData = nullptr;
        mtl::MemManager::setMemInitFlag(false);

        mArcResAccessor = CLibLayout::createArcResourceAccessor();
        mArcResAccessor->Attach(fileData, "arc");

        buildLayout(&mLayout, mArcResAccessor, "mf10_cry00_inf01.brlyt");

        bindLayoutAnimTransform(mLayout, &mAnimTrans1, mArcResAccessor, "mf10_cry00_inf01_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimTrans2, mArcResAccessor, "mf10_cry00_inf01_info_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimTrans3, mArcResAccessor, "mf10_cry00_inf01_bl_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimTrans4, mArcResAccessor, "mf10_cry00_inf01_drop.brlan");
        LayoutBindAnimResource(mLayout, &mAnimRes5, mArcResAccessor, "mf10_cry00_inf01_heat.brlan");

        // Bind the loaded font's pane into the layout root.
        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        ApplyFontToTxtPanes(rootPane,
            static_cast<IDeviceFontInfo*>(
                CDeviceFont::getFontInfo(1, mLayout))
                ->getFont());

        // If a character set is loaded, stamp every crystal-slot text pane
        // (8 slots, two text panes each) with it.
        nw4r::ut::PackedFont* font9C = CUICfManager_getPackedFont9C();
        if (font9C != 0) {
            char buf[0x20];
            for (u8 i = 1; i <= 8; i++) {
                sprintf(buf, "txt_listvalue%02d", i);
                setLayoutTextBoxFont(mLayout, buf, font9C);
                sprintf(buf, "txt_listpara%02d", i);
                setLayoutTextBoxFont(mLayout, buf, font9C);
            }
        }

        char* crystalName = BdatTouchStringCell("MNU_crystal", "info", 0x2c);
        LayoutSetTextBoxFmtValue(mLayout, "txt_listname00", crystalName, 0);
        char* crystalValue = BdatTouchStringCell("MNU_crystal", "info", 0x2d);
        LayoutSetTextBoxFmtValue(mLayout, "txt_listvalue00", crystalValue, 0);

        crystalListEnableAnim1();
        mLayout->Animate(0);

        // Second archive present -> mark the list ready.
        if (mArcResAccessor2 != 0) {
            mDataFlag = 1;
            mState = 1;
        }
        mFileHandle1 = nullptr;
        mMemRegion1.validateHeap();
        return true;
    } else if (mFileHandle2 == pEventFile->mFileHandle) {
        // === crystal list file 2 loaded ===
        mMemRegion2.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x100,
            "CItemBoxInfoTex", 0);
        Class_8045F858 regionGuard2(&mMemRegion2);

        fileData = mFileHandle2->mData;
        mFileHandle2->mData = nullptr;
        mtl::MemManager::setMemInitFlag(false);

        mArcResAccessor2 = CLibLayout::createArcResourceAccessor();
        mArcResAccessor2->Attach(fileData, "arc");

        // Main layout already built -> mark the list ready.
        if (mArcResAccessor != 0) {
            mDataFlag = 1;
            mState = 1;
        }
        mFileHandle2 = nullptr;
        mMemRegion2.validateHeap();
        return true;
    }

    return false;
}
