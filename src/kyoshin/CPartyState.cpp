// Auto-scaffolded catalog TU for kyoshin/CPartyState
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CPartyState.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/CEquipItemBox.hpp"

#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/CUICfManager.hpp"

// Retail rodata prefix: archive path and pane-position table.

// object keeps the retail .sdata indirection.
static const char sPartyStateArcPath[] = "menu/jp/PartyState.arc";
static const char* sPartyStateArcPathPtr = sPartyStateArcPath;
// name-guess: five-entry pane-position table (retail lbl_eu_80507D20).
static const CPartyStateFiveFloats sPartyPanePositions = { { 0.0f, 17.0f, 34.0f, 51.0f, 68.0f } };

// Sets the vtable, builds the scratch memory region, zeroes the panel state
// fields, constructs the embedded cursor, and initializes the byte flags.
CPartyState::CPartyState()
    : mFileHandle(0), mArcResAcc(0), mLayout(0),
      mAnimTrans1(0), mAnimTrans0(0),
      mPanelActive(0), mPanelState(0), mIsPartySettled(0), mIsPartyIdle(1), mCur22(nullptr) {
    mPartySelectIndex = 0;
    mHighlightIndex = -1;
    mCloseRequested = 0;
    mIsPartyReady = 0;
}

// The cursor and scratch-memory sub-objects are real members, so their
// destructors run implicitly in reverse declaration order.
CPartyState::~CPartyState() {
}

// Start the async read of the party-state layout arc. The alloc region is
// picked by file size: MEM1 when small, the common-archive MEM2 region for
// mid sizes, plain MEM2 otherwise.
void CPartyState::loadLayoutArc() {
    int fileSize = CDeviceFile::getFileSize(sPartyStateArcPathPtr, 1);
    int mem1Max = (int)mtl::MemManager::getMaxAllocSize(mtl::MemManager::getHandleMEM1());
    int mem2Max = (int)mtl::MemManager::getMaxAllocSize(gmScene->getBaseHandle());
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    if (fileSize < mem1Max - 0x10000) {
        handle = mtl::MemManager::getHandleMEM1();
    } else if (fileSize < mem2Max - 0x80000) {
        handle = gmScene->getBaseHandle();
    }
    mFileHandle = CDeviceFile::readFile(handle, sPartyStateArcPathPtr,
        this, 0, 0);
    CDeviceFile::setHandleTailAlloc(mFileHandle);
}

// Party-state panel advance: dispatch the per-state animation step, then
// re-animate the layout and update the embedded cursor.
void CPartyState::advancePanel() {
    if (mPanelActive != 0) {
        refreshHeader();
        switch (mPanelState) {
        case 1:
            stepOpenAnim();
            break;
        case 2:
            finishIntroAnim();
            break;
        case 4:
            stepCloseAnim();
            break;
        case 5:
            finishClose();
            break;
        }
        mLayout->Animate(0);
        mCur22.Update();
    }
}

// Layout render (retail mangled name; declared per code_80135FDC.hpp). The
// cursor draw helper is declared in CEquipItemBox.hpp.

// Render the party list when the visible flag is set: draw the bound layout
// with the given draw info (projection off, calc mtx on), then draw the
// embedded cursor.
void CPartyState::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mPanelActive != 0) {
        drawLayout(mLayout, drawInfo, 0, 1);
        mCur22.DrawLayout(drawInfo);
    }
}

// Teardown: release the file handle, destroy the bound layout, release the
// arc accessor, stop the embedded cursor, and tear down the scratch memory
// region. The double null-check below is retail: `delete` re-checks the
// pointer.
void CPartyState::term() {
    closeFileHandle(&mFileHandle);
    nw4r::lyt::Layout* layout = mLayout;
    mPanelActive = 0;
    if (layout != 0) {
        delete layout;
        mLayout = 0;
    }
    releaseArcResourceAccessor(mArcResAcc);
    mCur22.cleanup();
    mMemRegion.deleteRegion();
}

int CPartyState::isPartySettled() { return mIsPartySettled; }

int CPartyState::isPartyIdle() { return mIsPartyIdle; }

int CPartyState::isPartyReady() { return mIsPartyReady; }

// One-time member-list setup: skip if the advance/state word is already
// active; otherwise mark it active, clear the panel flags, and run the shared
// slot-table refresh.
void CPartyState::setupSelect() {
    if (mPanelState != 0)
        return;
    mPanelState = 1;
    mIsPartyIdle = 0;
    mCloseRequested = 0;
    rebuildSelect();
}

// Advance the party-state panel out of state 3: set state 4, hide the cursor,
// and play the cancel sound unless the +0x4E flag is set.
void CPartyState::startClose() {
    if (mPanelState == 3) {
        mPanelState = 4;
        mIsPartyIdle = 0;
        mCur22.HighlightPane(0xff);
        if (mCloseRequested == 0) {
            playUISound(6);
        }
    }
}

// Selection change: wrap the current selection by one step based on the party
// member count, then run the shared refresh and play the cursor sound.
void CPartyState::stepSelectBack() {
    u8 memberCount = getPartyCount();
    u8 cur = mPartySelectIndex;
    s8 s = (s8)cur;
    u8 next = (u8)(memberCount - 1);
    if ((u32)(s - 4) > 2u) {
        if (s == 3) {
            mPartySelectIndex = next;
        }
    } else {
        mPartySelectIndex = (u8)(cur - 1);
    }
    refreshCursor();
    playUISound(1);
}

// Selection advance: if the current member index is within the party range,
// step forward by one (clamping to 3 once it passes the last member), then
// run the shared refresh and play the confirm sound.
void CPartyState::stepSelectForward() {
    u8 memberCount = getPartyCount();
    u8 cur = mPartySelectIndex;
    s8 s = (s8)cur;
    u8 next = (u8)(memberCount - 1);
    if ((u32)(s - 3) <= 3u) {
        if (s < next) {
            mPartySelectIndex = (u8)(cur + 1);
        } else {
            mPartySelectIndex = 3;
        }
    }
    refreshCursor();
    playUISound(1);
}

// Selection page-down / left input: clamp the current member index against
// the party size (2/3-per-row page clamp), then refresh and cue the cursor.
void CPartyState::pageDown() {
    u8 memberCount = getPartyCount();
    u8 cur = mPartySelectIndex;
    s8 s = (s8)cur;
    u8 next = (u8)(memberCount - 1);
    if ((u32)(s - 3) > 3u) {
        switch (s) {
        case 0:
            if (s < next) {
                mPartySelectIndex = 1;
            }
            break;
        case 1:
            if (next >= 3u) {
                mPartySelectIndex = 3;
            } else if (next >= 2u) {
                mPartySelectIndex = 2;
            } else {
                mPartySelectIndex = 0;
            }
            break;
        case 2:
            mPartySelectIndex = 0;
            break;
        }
    } else {
        mPartySelectIndex = 2;
    }
    refreshCursor();
    playUISound(1);
}

// Selection page-up / right input: clamp the current member index against
// the party size, then refresh and cue the cursor.
void CPartyState::pageUp() {
    u8 memberCount = getPartyCount();
    u8 cur = mPartySelectIndex;
    s8 s = (s8)cur;
    u8 next = (u8)(memberCount - 1);
    if ((u32)(s - 3) > 3u) {
        switch (s) {
        case 0:
            mPartySelectIndex = (next >= 2u) ? 2 : next;
            break;
        case 1:
            mPartySelectIndex = 0;
            break;
        case 2:
            mPartySelectIndex = (next >= 3u) ? 3 : 1;
            break;
        }
    } else {
        mPartySelectIndex = 1;
    }
    refreshCursor();
    playUISound(1);
}

// Party-select cancel (page-back): reset the highlight slot, refresh, and cue
// the cancel sound; busy-slot checks match CPartyState::confirmSelect.
void CPartyState::cancelSelect() {
    u8 highlight = mHighlightIndex;
    if ((s8)highlight < 0) {
        mCloseRequested = 1;
        mHighlightIndex = -1;
        refreshCursor();
        playUISound(3);
        return;
    }
    u8 cur = mPartySelectIndex;
    if ((s8)highlight != (s8)cur) {
        if ((s8)cur == 0) {
            cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(highlight));
            if (data->mParam.mNamed == 1) {
                playUISound(5);
                return;
            }
        } else if ((s8)highlight == 0) {
            cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(cur));
            if (data->mParam.mNamed == 1) {
                playUISound(5);
                return;
            }
        }
        swapMembers();
        refreshCursor();
        playUISound(0x11);
        return;
    }
    mHighlightIndex = -1;
    refreshCursor();
    playUISound(6);
}

int CPartyState::isPartyHighlightSet() {
    s8 val = mHighlightIndex;
    // Match rlwinm extraction of sign bit followed by xori
    return ((u32)(val >> 31) & 1) ^ 1;
}

void CPartyState::clearHighlight() {
    mHighlightIndex = -1;
    refreshCursor();
    playUISound(6);
}

u8 CPartyState::getHighlightState() {
    s8 a = mHighlightIndex;
    if (a < 0) return 0;
    s8 b = (s8)mPartySelectIndex;
    if (a != b) return 1;
    return 2;
}

int CPartyState::isPartyCloseRequested() { return mCloseRequested; }

int CPartyState::getPartySelectIndex() { return mPartySelectIndex; }

// Party-select confirm: swap the highlighted member (0x4D) into the current
// slot (0x4C). Refuses when the target slot's character is busy (+0x176C==1);
// a stale highlight (< 0) is re-seeded from the current slot instead.
void CPartyState::confirmSelect() {
    u8 highlight = mHighlightIndex;
    if ((s8)highlight < 0) {
        mHighlightIndex = mPartySelectIndex;
        refreshCursor();
        playUISound(2);
        return;
    }
    u8 cur = mPartySelectIndex;
    if ((s8)highlight != (s8)cur) {
        if ((s8)cur == 0) {
            cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(highlight));
            if (data->mParam.mNamed == 1) {
                playUISound(5);
                return;
            }
        } else if ((s8)highlight == 0) {
            cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(cur));
            if (data->mParam.mNamed == 1) {
                playUISound(5);
                return;
            }
        }
        swapMembers();
        refreshCursor();
        playUISound(0x11);
        return;
    }
    mHighlightIndex = -1;
    refreshCursor();
    playUISound(6);
}

// Party-state panel advance (opening): when the +0x20 anim transform reaches
// the target frame, bind the panel anims and move to state 2.
// : retail calls these helpers through real `bl`s from
// CPartyState::advancePanel; -inline auto would otherwise inline them into the switch.
void CPartyState::stepOpenAnim() {
    float target = 1.0f;
    if (advanceAnimTransform(mAnimTrans1, target) != 0) {
        mLayout->SetAnimationEnable(mAnimTrans1, false);
        mLayout->SetAnimationEnable(mAnimTrans0, true);
        mPanelState = 2;
    }
}

// Intro-animation finish handler: when the +0x24 anim transform reaches the
// target frame, move to state 3, show the cursor, and run the shared tail.
void CPartyState::finishIntroAnim() {
    if (advanceAnimTransform(mAnimTrans0, 1.0f) != 0) {
        mPanelState = 3;
        mIsPartyIdle = 1;
        mCur22.SetVisible(1);
        refreshCursor();
    }
}

// Party-state panel advance (closing): when the +0x24 anim transform reaches
// the target frame, bind the panel anims and move to state 5.
void CPartyState::stepCloseAnim() {
    if (AnimRewindFrame(mAnimTrans0, 1.0f) != 0) {
        mLayout->SetAnimationEnable(mAnimTrans0, false);
        mLayout->SetAnimationEnable(mAnimTrans1, true);
        mPanelState = 5;
    }
}

// Party-state panel close finish: once the +0x20 anim transform has rewound,
// re-enable input, return to the idle state and clear the cursor highlight.
void CPartyState::finishClose() {
    if (AnimRewindFrame(mAnimTrans1, 1.0f) != 0) {
        mIsPartyIdle = 1;
        mPanelState = 0;
        mCur22.HighlightPane(0xFF);
    }
}

// Party-state advance: when the +0x1C gate is set, refresh the shared cursor
// sound state, rebuild the state panel, and reset the visibility flags.
// : retail calls these helpers through real `bl`s; -inline
// auto would otherwise inline them into OnFileEvent and blow the split.
void CPartyState::refreshPanel() {
    if (mLayout != 0) {
        updatePartyList(0);
        rebuildSelect();
        mIsPartySettled = 1;
        mPanelActive = 1;
        mPartySelectIndex = 0;
    }
}

// Refresh the party-select cursor: format each slot's pane name, look up the
// pane, accumulate its translate, and move the cursor sub-panes onto it.
void CPartyState::refreshCursor() {
    char buf[0x28];
    sprintf(buf, "nul_pc%02d", field_0x4F[(s8)mPartySelectIndex]);
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::math::VEC3 tmp = AccumPaneWorldPos(pane);
    if ((s8)mPartySelectIndex < 3) {
        mCur22.PlacePaneByIndex(&tmp, 2);
        mCur22.HighlightPane(2);
    } else {
        mCur22.PlacePaneByIndex(&tmp, 3);
        mCur22.HighlightPane(3);
    }
    if ((s8)mHighlightIndex >= 0) {
        sprintf(buf, "nul_pc%02d", field_0x4F[(s8)mHighlightIndex]);
        nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName(buf, true);
        nw4r::math::VEC3 tmp2 = AccumPaneWorldPos(pane2);
        tmp = tmp2;
        if ((s8)mHighlightIndex < 3) {
            mCur22.PlacePaneByIndex(&tmp, 0);
            mCur22.ShowPane(0, 1);
        } else {
            mCur22.PlacePaneByIndex(&tmp, 1);
            mCur22.ShowPane(1, 1);
        }
    }
}

// Rebuild the party-select screen: mix the .sdata2 seed bytes into the slot
// table (0x4F/0x56), then format each member slot's panes (name, level, HP,
// face texture) and the party-list tail slots.
void CPartyState::rebuildSelect() {
    char buf78[0x20];
    char buf58[0x20];
    char buf38[0x20];
    char buf18[0x20];
    // Pane numbers of the three front slots and the four reserve slots.
    u8 frontPanes[3] = {1, 2, 3};
    u8 reservePanes[4] = {4, 5, 6, 7};
    memset(field_0x4F, 0, 7);
    mSlotWriteCount = 0;
    u8 emptyPanes[7] = {0};
    u8 emptyCount = 0;

    u8 count = getPartyCount();
    for (u8 i = 0; i < 3; i++) {
        if (i >= count) {
            emptyPanes[emptyCount++] = frontPanes[i];
        } else {
            field_0x4F[mSlotWriteCount++] = frontPanes[i];
        }
    }
    s8 emptyReserve = 4 - (count - 3);
    if (emptyReserve < 0) emptyReserve = 0;
    for (u8 i = 0; i < 4; i++) {
        if (i < emptyReserve) {
            emptyPanes[emptyCount++] = reservePanes[i];
        } else {
            field_0x4F[mSlotWriteCount++] = reservePanes[i];
        }
    }
    for (u8 i = 0; i < emptyCount; i++) {
        field_0x4F[mSlotWriteCount++] = emptyPanes[i];
    }

    for (u8 i = 0; i < 7; i++) {
        sprintf(buf78, "nul_pc%02d", field_0x4F[i]);
        if (i >= count) {
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(buf78, true);
            pane->SetVisible(false);
            continue;
        }
        u32 member = getPartyPcId(i);
        cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(member);
        cf::CActorParam* s = &data->mParam;
        s32 v0 = s->getLevel();
        s32 v1 = (int)s->getHp();
        s32 v2 = (int)s->getMaxHp();
        s32 v3 = s->getExp();
        s32 v4 = s->getLevelExp();
        const char* v5 = s->CObjectParam_getObjectName();

        sprintf(buf58, "%02d", v0);
        if (v0 >= 0x63) {
            v3 = 0;
            v4 = 0;
        }
        if (v1 > 0x270f) v1 = 0x270f;
        if (v2 > 0x270f) v2 = 0x270f;
        sprintf(buf78, "txt_pc%02dvalue700", field_0x4F[i]);
        LayoutSetTextBoxText(mLayout, buf78, buf58, 0);
        sprintf(buf78, "txt_pc%02dvalue703", field_0x4F[i]);
        setLayoutTextBoxNumber(mLayout, buf78, v1);
        sprintf(buf78, "txt_pc%02dvalue704", field_0x4F[i]);
        setLayoutTextBoxNumber(mLayout, buf78, v2);
        sprintf(buf78, "txt_pc%02dpara705", field_0x4F[i]);
        LayoutSetTextBoxFmtValue(mLayout, buf78, v5, 0);
        sprintf(buf78, "pic_gage_skl%02d", field_0x4F[i]);
        scaleSlotPane(member, buf78);
        sprintf(buf78, "pic_gage_exp%02d", field_0x4F[i]);
        positionPane((float)v3, (float)v4, member, buf78);

        if (i >= 3) {
            u16 id = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", member);
            char* name = MakeTplNameSysFile(id);
            TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696D67, name, 0));
            if (tex != NULL) {
                sprintf(buf78, "pic_face%02d", field_0x4F[i]);
                PaneSetTexPaletteByName(mLayout, buf78, tex);
            }
        } else {
            cf::CtrlObjectParamEntry* data2 = cf::CtrlObjectParamWork::getCharEntry(member);
            sprintf(buf78, "nul_sklcat%02d", i + 1);
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(buf78, true);
            if (data2->mParam.mNamed == 1 || isSkillLocked()) {
                pane->SetVisible(false);
            } else {
                pane->SetVisible(true);
                sprintf(buf78, "mf20_skl01_pc%02dcat%02d.tpl", member, data2->mStatusTable.mActiveSlot + 1);
                TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696D67, buf78, 0));
                if (tex != NULL) {
                    sprintf(buf78, "pic_sklcat%02d", i + 1);
                    PaneSetTexPaletteByName(mLayout, buf78, tex);
                }
            }
        }
    }

    u8 count2 = getPartyNpcCount();
    for (u8 k = 0; k < 3; k++) {
        if (k >= count2) {
            sprintf(buf38, "pic_guest%02d_bs", k + 1);
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(buf38, true);
            pane->SetVisible(false);
            continue;
        }
        u8 m2 = getPartyNpcId(k);
        if (m2 == 0) continue;
        u16 id = BdatGetU16Direct(::cf::CfBdat::spFldNpcListFileData, "rlt_texture", m2);
        char* name = MakeTplNameSysFile(id);
        TPLPalette* tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, name, 0));
        if (tex != NULL) {
            sprintf(buf18, "pic_guest%02d_face", k + 1);
            PaneSetTexPaletteByName(mLayout, buf18, tex);
        }
    }
}

// Selection confirm: swap the party member at the highlight slot (0x4D) with
// the selected member (0x4C), reset the highlight, refresh, and mark ready.
void CPartyState::swapMembers() {
    cf::CtrlObjectParamSlots* party = cf::CtrlObjectParamWork::getSlots();
    // (u8) result cast instead of `& 0xFF` -- same mask, different VR birth.
    u8 slotA = (u8)getPartyPcId((u8)mHighlightIndex);
    party->swapValues(slotA, getPartyPcId(mPartySelectIndex));
    updatePartyList(0);
    cf::CfGameManager::changeLeader(getPartyPcId(0), 0);
    rebuildSelect();
    mHighlightIndex = -1;
    mIsPartyReady = 1;
}

// Refresh the party-state header text: format the frame-timer counters and
// bind them to the panel's text panes. The timer >> 12 is the minute counter
// (clamped to 99/999); the low field (raw >> 6 & 0x3f, max 59) is the seconds.
void CPartyState::refreshHeader() {
    u32 raw = getFrameTimer();
    u32 t = raw >> 12;
    char buf[8];
    if (t > 0x63) {
        sprintf(buf, "%02d", (t > 0x3e7) ? 0x3e7 : t);
    } else {
        sprintf(buf, "%02d", (t > 0x63) ? 0x63 : t);
    }
    LayoutSetTextBoxText(mLayout, "txt_othval02", buf, 0);
    CfFrameTimer timer;
    timer.raw = raw;
    sprintf(buf, "%02d", (t > 0x3e7) ? 0x3b : timer.sec);
    LayoutSetTextBoxText(mLayout, "txt_othval03", buf, 0);
}

// Scale a party-slot pane's position by the ratio of the slot's play-time
// value to the current party member's progress. The ratio is clamped to
// [0, 1] and applied to the pane X translate.
void CPartyState::scaleSlotPane(u16 memberIdx, const char* paneName) {
    cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(memberIdx);
    cf::CActorParamStatusTable* table = &data->mStatusTable;
    u32 required = 0;
    u8 slot = table->mActiveSlot;
    s32 cur = table->getSp(slot);
    for (int i = 1; i <= 5; i++) {
        if (table->getEntry(slot, i).word == 0) {
            required = BdatGetU8ByTableKey("BTL_PSVskill", "point_PP",
                                  (u8)(i + slot * 5 + (memberIdx - 1) * 0x19));
            required *= 100;
            break;
        }
    }
    float fCur = (float)cur;
    float fRequired = (float)required;
    bool valid = false;
    if (fCur && fRequired) {
        valid = true;
    }
    float ratio;
    if (valid) {
        ratio = fCur / fRequired;
    } else {
        ratio = 0.0f;
    }
    if (ratio > 1.0f) {
        ratio = 1.0f;
    }
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(paneName, true);
    if (pane != NULL) {
        float width = 82.0f * ratio;
        nw4r::lyt::Size tmp = pane->GetSize();
        tmp.width = width;
        pane->SetSize(tmp);
    }
}

// Position a party panel pane by name: compute a ratio (0 when either input
// is zero), index a 5-float position table by it, and write the pane's X
// translate (Y/Z kept from the pane's size field). arg4 is unused.
void CPartyState::positionPane(float f1, float f2, u32 arg4, const char* name) {
    u32 flag = 0;
    if (f1 && f2) {
        flag = 1;
    }
    float ratio;
    if (flag != 0) {
        ratio = f1 / f2;
    } else {
        ratio = 0.0f;
    }
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
    if (pane != NULL) {
        int idx = (int)((10.0f * ratio) * 0.5f);
        CPartyStateFiveFloats table = sPartyPanePositions;
        float value = 14.0f * ratio + table.f[(u8)idx];
        nw4r::lyt::Size tmp = pane->GetSize();
        tmp.width = value;
        pane->SetSize(tmp);
    }
}

// Load the party-state layout archive and build the UI: scratch region,
// layout + anim transforms, font binding, member text panes, cursor.
// Structured as an equality-guarded body so MWCC emits the retail
// compare-and-branch-to-tail shape (bne -> return false).
bool CPartyState::OnFileEvent(CEventFile* pEventFile) {
    char buf68[0x20];
    char buf48[0x20];
    char buf28[0x20];
    if (mFileHandle == pEventFile->mFileHandle) {
        // Set up the scratch heap region and attach the exchanged file data as
        // the nw4r layout archive, then build the layout + two animations.
        mtl::ALLOC_HANDLE mem2 = mtl::MemManager::getHandleMEM2();
            mMemRegion.createRegion(mem2, 0x18000, "CPartyState", 1);
        CLayoutRegionScope memHost(&mMemRegion);

        u8* fileData = (u8*)mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(fileData, "arc");
        buildLayout(&mLayout, mArcResAcc, "mf02_pt00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTrans1, mArcResAcc, "mf02_pt00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimTrans0, mArcResAcc, "mf02_pt00_info_in.brlan");

        // Bind the font: root pane + font object slot 7, push back onto root.
        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* font = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(rootPane, font->getFont());

        nw4r::ut::PackedFont* font9C = CUICfManager::getBattleFont02();
        if (font9C != 0) {
            setLayoutTextBoxFont(mLayout, "txt_othval02", font9C);
            setLayoutTextBoxFont(mLayout, "txt_othval03", font9C);
            setLayoutTextBoxFont(mLayout, "txt_othunit02", font9C);
            setLayoutTextBoxFont(mLayout, "txt_othval01", font9C);
            for (u8 i = 1; i <= 7; i++) {
                sprintf(buf68, "txt_pc%02dpara704", i);
                setLayoutTextBoxFont(mLayout, buf68, font9C);
                sprintf(buf68, "txt_pc%02dvalue700", i);
                setLayoutTextBoxFont(mLayout, buf68, CUICfManager::getBattleFont03());
                sprintf(buf68, "txt_pc%02dpara700", i);
                setLayoutTextBoxFont(mLayout, buf68, CUICfManager::getBattleFont03());
                sprintf(buf68, "txt_pc%02dvalue703", i);
                setLayoutTextBoxFont(mLayout, buf68, font9C);
                sprintf(buf68, "txt_pc%02dvalue704", i);
                setLayoutTextBoxFont(mLayout, buf68, font9C);
            }
        }
        mLayout->SetAnimationEnable(mAnimTrans0, false);
        mLayout->SetAnimationEnable(mAnimTrans1, true);
        mLayout->Animate(0);

        char* s2 = BdatTouchStringCell("MNU_party", "name", 2);
        char* s3 = BdatTouchStringCell("MNU_party", "name", 3);
        char* s4 = BdatTouchStringCell("MNU_party", "name", 4);
        BdatTouchStringCell("MNU_party", "name", 5);
        for (u8 i = 1; i <= 7; i++) {
            sprintf(buf48, "txt_pc%02dpara700", i);
            LayoutSetTextBoxFmtValue(mLayout, buf48, s2, 0);
            sprintf(buf48, "txt_pc%02dpara703", i);
            LayoutSetTextBoxFmtValue(mLayout, buf48, s3, 0);
            sprintf(buf48, "txt_pc%02dpara704", i);
            LayoutSetTextBoxFmtValue(mLayout, buf48, s4, 0);
        }
        refreshHeader();
        char* s8 = BdatTouchStringCell("MNU_party", "name", 8);
        sprintf(buf28, "%d%s", CItemBlock::getMoney(), s8);
        LayoutSetTextBoxText(mLayout, "txt_othval01", buf28, 0);
        char* s9 = BdatTouchStringCell("MNU_party", "name", 9);
        LayoutSetTextBoxFmtValue(mLayout, "txt_othunit02", s9, 0);

        mCur22 = CCur22(mArcResAcc);
        mCur22.initLayout();

        refreshPanel();
        mFileHandle = 0;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
