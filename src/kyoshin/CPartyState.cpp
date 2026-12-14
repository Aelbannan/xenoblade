#define IWORK_EVENT_INLINE_DTOR // ~CPartyState elides the empty base dtor (retail)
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

int CPartyState::isPartySettled() { return mIsPartySettled; }


int CPartyState::isPartyIdle() { return mIsPartyIdle; }

int CPartyState::isPartyReady() { return mIsPartyReady; }


// Selection page-down / left input: clamp the current member index against
// the party size (2/3-per-row page clamp), then refresh and cue the cursor.
void pageDownPartySelect(CPartyState* partyState) {
    u8 memberCount = code80135FDC_getByte_64077();
    u8 cur = partyState->mPartySelectIndex;
    s8 s = (s8)cur;
    u8 next = (u8)(memberCount - 1);
    if ((u32)(s - 3) > 3u) {
        switch (s) {
        case 0:
            if (s < next) {
                partyState->mPartySelectIndex = 1;
            }
            break;
        case 1:
            if (next >= 3u) {
                partyState->mPartySelectIndex = 3;
            } else if (next >= 2u) {
                partyState->mPartySelectIndex = 2;
            } else {
                partyState->mPartySelectIndex = 0;
            }
            break;
        case 2:
            partyState->mPartySelectIndex = 0;
            break;
        }
    } else {
        partyState->mPartySelectIndex = 2;
    }
    refreshPartyCursor((CPartyState*)partyState);
    playUISound(1);
}

// Selection page-up / right input: clamp the current member index against
// the party size, then refresh and cue the cursor.
void pageUpPartySelect(CPartyState* partyState) {
    u8 memberCount = code80135FDC_getByte_64077();
    u8 cur = partyState->mPartySelectIndex;
    s8 s = (s8)cur;
    u8 next = (u8)(memberCount - 1);
    if ((u32)(s - 3) > 3u) {
        switch (s) {
        case 0:
            partyState->mPartySelectIndex = (next >= 2u) ? 2 : next;
            break;
        case 1:
            partyState->mPartySelectIndex = 0;
            break;
        case 2:
            partyState->mPartySelectIndex = (next >= 3u) ? 3 : 1;
            break;
        }
    } else {
        partyState->mPartySelectIndex = 1;
    }
    refreshPartyCursor((CPartyState*)partyState);
    playUISound(1);
}

// Party-select cancel (page-back): reset the highlight slot, refresh, and cue
// the cancel sound; busy-slot checks match confirmPartySelect.
void cancelPartySelect(CPartyState* partyState) {
    u8 highlight = partyState->mHighlightIndex;
    if ((s8)highlight < 0) {
        partyState->mCloseRequested = 1;
        partyState->mHighlightIndex = -1;
        refreshPartyCursor(partyState);
        playUISound(3);
        return;
    }
    u8 cur = partyState->mPartySelectIndex;
    if ((s8)highlight != (s8)cur) {
        if ((s8)cur == 0) {
            cf::CtrlObjectParamEntry* data = CtrlObjectParam_GetCharEntry(GetCollectedFlagByte(highlight));
            if (data->mParam.unk15F0 == 1) {
                playUISound(5);
                return;
            }
        } else if ((s8)highlight == 0) {
            cf::CtrlObjectParamEntry* data = CtrlObjectParam_GetCharEntry(GetCollectedFlagByte(cur));
            if (data->mParam.unk15F0 == 1) {
                playUISound(5);
                return;
            }
        }
        swapPartyMembers(partyState);
        refreshPartyCursor(partyState);
        playUISound(0x11);
        return;
    }
    partyState->mHighlightIndex = -1;
    refreshPartyCursor(partyState);
    playUISound(6);
}

int CPartyState::isPartyHighlightSet() {
    s8 val = mHighlightIndex;
    // Match rlwinm extraction of sign bit followed by xori
    return ((u32)(val >> 31) & 1) ^ 1;
}

void func_801FD594(void* partyState) {
    ((CPartyState*)partyState)->mHighlightIndex = -1;
    refreshPartyCursor((CPartyState*)partyState);
    playUISound(6);
}

extern "C" int func_801FD5C4(CPartyState* partyState) {
    s8 a = partyState->mHighlightIndex;
    if (a < 0) return 0;
    s8 b = (s8)partyState->mPartySelectIndex;
    return (a - b) != 0 ? 1 : 2;
}

int CPartyState::isPartyCloseRequested() { return mCloseRequested; }

int CPartyState::getPartySelectIndex() { return mPartySelectIndex; }

// Party-select confirm: swap the highlighted member (0x4D) into the current
// slot (0x4C). Refuses when the target slot's character is busy (+0x176C==1);
// a stale highlight (< 0) is re-seeded from the current slot instead.
void confirmPartySelect(CPartyState* partyState) {
    u8 highlight = partyState->mHighlightIndex;
    if ((s8)highlight < 0) {
        partyState->mHighlightIndex = partyState->mPartySelectIndex;
        refreshPartyCursor(partyState);
        playUISound(2);
        return;
    }
    u8 cur = partyState->mPartySelectIndex;
    if ((s8)highlight != (s8)cur) {
        if ((s8)cur == 0) {
            cf::CtrlObjectParamEntry* data = CtrlObjectParam_GetCharEntry(GetCollectedFlagByte(highlight));
            if (data->mParam.unk15F0 == 1) {
                playUISound(5);
                return;
            }
        } else if ((s8)highlight == 0) {
            cf::CtrlObjectParamEntry* data = CtrlObjectParam_GetCharEntry(GetCollectedFlagByte(cur));
            if (data->mParam.unk15F0 == 1) {
                playUISound(5);
                return;
            }
        }
        swapPartyMembers(partyState);
        refreshPartyCursor(partyState);
        playUISound(0x11);
        return;
    }
    partyState->mHighlightIndex = -1;
    refreshPartyCursor(partyState);
    playUISound(6);
}

// Refresh the party-select cursor: format each slot's pane name, look up the
// pane, accumulate its translate, and move the cursor sub-panes onto it.
void refreshPartyCursor(CPartyState* partyState) {
    char buf[0x28];
    sprintf(buf, "nul_pc%02d", partyState->field_0x4F[(s8)partyState->mPartySelectIndex]);
    nw4r::lyt::Pane* pane = partyState->mLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::math::VEC3 tmp;
    AccumPaneWorldPos(&tmp, pane);
    if ((s8)partyState->mPartySelectIndex < 3) {
        partyState->mCur22.PlacePaneByIndex(&tmp, 2);
        partyState->mCur22.HighlightPane(2);
    } else {
        partyState->mCur22.PlacePaneByIndex(&tmp, 3);
        partyState->mCur22.HighlightPane(3);
    }
    if ((s8)partyState->mHighlightIndex >= 0) {
        sprintf(buf, "nul_pc%02d", partyState->field_0x4F[(s8)partyState->mHighlightIndex]);
        nw4r::lyt::Pane* pane2 = partyState->mLayout->GetRootPane()->FindPaneByName(buf, true);
        nw4r::math::VEC3 tmp2;
        AccumPaneWorldPos(&tmp2, pane2);
        tmp = tmp2;
        if ((s8)partyState->mHighlightIndex < 3) {
            partyState->mCur22.PlacePaneByIndex(&tmp, 0);
            partyState->mCur22.ShowPane(0, 1);
        } else {
            partyState->mCur22.PlacePaneByIndex(&tmp, 1);
            partyState->mCur22.ShowPane(1, 1);
        }
    }
}

// Party-state panel advance (opening): when the +0x20 anim transform reaches
// the target frame, bind the panel anims and move to state 2.
// : retail calls these helpers through real `bl`s from
// advancePartyPanel; -inline auto would otherwise inline them into the switch.
void stepPartyOpenAnim(CPartyState* partyState) {
    float target = 1.0f;
    if (advanceAnimTransform(partyState->mAnimTrans1, target) != 0) {
        partyState->mLayout->SetAnimationEnable(partyState->mAnimTrans1, false);
        partyState->mLayout->SetAnimationEnable(partyState->mAnimTrans0, true);
        partyState->mPanelState = 2;
    }
}

// Party-state advance: when the +0x1C gate is set, refresh the shared cursor
// sound state, rebuild the state panel, and reset the visibility flags.
// : retail calls these helpers through real `bl`s; -inline
// auto would otherwise inline them into OnFileEvent and blow the split.
void refreshPartyPanel(CPartyState* partyState) {
    if (partyState->mLayout != 0) {
        BuildSlotItemLists(0);
        rebuildPartySelect(partyState);
        partyState->mIsPartySettled = 1;
        partyState->mPanelActive = 1;
        partyState->mPartySelectIndex = 0;
    }
}

// The cursor and scratch-memory sub-objects are real members, so their
// destructors run implicitly in reverse declaration order.
CPartyState::~CPartyState() {
}

// Intro-animation finish handler: when the +0x24 anim transform reaches the
// target frame, move to state 3, show the cursor, and run the shared tail.
void finishPartyIntroAnim(CPartyState* partyState) {
    if (advanceAnimTransform(partyState->mAnimTrans0, 1.0f) != 0) {
        partyState->mPanelState = 3;
        partyState->mIsPartyIdle = 1;
        partyState->mCur22.SetVisible(1);
        refreshPartyCursor((CPartyState*)partyState);
    }
}

// Party-state panel advance (closing): when the +0x24 anim transform reaches
// the target frame, bind the panel anims and move to state 5.
void stepPartyCloseAnim(CPartyState* partyState) {
    if (AnimRewindFrame(partyState->mAnimTrans0, 1.0f) != 0) {
        partyState->mLayout->SetAnimationEnable(partyState->mAnimTrans0, false);
        partyState->mLayout->SetAnimationEnable(partyState->mAnimTrans1, true);
        partyState->mPanelState = 5;
    }
}

// Party-state panel close finish: once the +0x20 anim transform has rewound,
// re-enable input, return to the idle state and clear the cursor highlight.
void finishPartyPanelClose(CPartyState* partyState) {
    if (AnimRewindFrame(partyState->mAnimTrans1, 1.0f) != 0) {
        partyState->mIsPartyIdle = 1;
        partyState->mPanelState = 0;
        partyState->mCur22.HighlightPane(0xFF);
    }
}

// Advance the party-state panel out of state 3: set state 4, hide the cursor,
// and play the cancel sound unless the +0x4E flag is set.
void startPartyPanelClose(CPartyState* partyState) {
    if (partyState->mPanelState == 3) {
        partyState->mPanelState = 4;
        partyState->mIsPartyIdle = 0;
        partyState->mCur22.HighlightPane(0xff);
        if (partyState->mCloseRequested == 0) {
            playUISound(6);
        }
    }
}

// Selection change: wrap the current selection by one step based on the party
// member count, then run the shared refresh and play the cursor sound.
void stepPartySelectBack(CPartyState* partyState) {
    u8 memberCount = code80135FDC_getByte_64077();
    u8 cur = partyState->mPartySelectIndex;
    s8 s = (s8)cur;
    u8 next = (u8)(memberCount - 1);
    if ((u32)(s - 4) > 2u) {
        if (s == 3) {
            partyState->mPartySelectIndex = next;
        }
    } else {
        partyState->mPartySelectIndex = (u8)(cur - 1);
    }
    refreshPartyCursor((CPartyState*)partyState);
    playUISound(1);
}

// Selection confirm: swap the party member at the highlight slot (0x4D) with
// the selected member (0x4C), reset the highlight, refresh, and mark ready.
void swapPartyMembers(CPartyState* partyState) {
    cf::CtrlObjectParamSlots* party = CtrlObjectParam_GetSlotTableBase();
    // (u8) result cast instead of `& 0xFF` -- same mask, different VR birth.
    u8 slotA = (u8)GetCollectedFlagByte((u8)partyState->mHighlightIndex);
    party->swapValues(slotA, GetCollectedFlagByte(partyState->mPartySelectIndex));
    BuildSlotItemLists(0);
    cf::CfGameManager::func_80080888(GetCollectedFlagByte(0), 0);
    rebuildPartySelect(partyState);
    partyState->mHighlightIndex = -1;
    partyState->mIsPartyReady = 1;
}

// Rebuild the party-select screen: mix the .sdata2 seed bytes into the slot
// table (0x4F/0x56), then format each member slot's panes (name, level, HP,
// face texture) and the party-list tail slots.
void rebuildPartySelect(CPartyState* partyState) {
    // Local order mirrors the retail frame: buf78@0x78, buf58@0x58, buf38@0x38,
    // buf18@0x18, dst[7]@0x10, seed blob@0x08 (word+halfword+byte).
    char buf78[0x20];
    char buf58[0x20];
    char buf38[0x20];
    char buf18[0x20];
    u8 dst[7] = {0};
    PartyStateSeed seed;

    seed.f.h = lbl_eu_8066821C;
    seed.f.b = lbl_eu_8066821E;
    seed.f.w = lbl_eu_80668220;
    memset(partyState->field_0x4F, 0, 7);
    partyState->mSlotWriteCount = 0;
    u8 j = 0;

    u8 count = code80135FDC_getByte_64077();
    for (u32 i = 0; i < 3; i++) {
        if ((u32)(u8)i >= count) {
            dst[j++] = seed.bytes[4 + i];
        } else {
            partyState->field_0x4F[partyState->mSlotWriteCount] = seed.bytes[4 + i];
            partyState->mSlotWriteCount++;
        }
    }
    s8 lim = (s8)(4 - (count - 3));
    if (lim < 0) lim = 0;
    for (u32 i = 0; i < 4; i++) {
        if ((s32)(u8)i < lim) {
            dst[j++] = seed.bytes[i];
        } else {
            partyState->field_0x4F[partyState->mSlotWriteCount] = seed.bytes[i];
            partyState->mSlotWriteCount++;
        }
    }
    if (j > 0) {
        for (u32 k = 0; k < j; k++) {
            partyState->field_0x4F[partyState->mSlotWriteCount] = dst[k];
            partyState->mSlotWriteCount++;
        }
    }


    for (u32 i = 0; i < 7; i++) {
        u8 slotByte = partyState->field_0x4F[i];
        sprintf(buf78, "nul_pc%02d", slotByte);
        if ((u32)i >= count) {
            nw4r::lyt::Pane* pane = partyState->mLayout->GetRootPane()->FindPaneByName(buf78, true);
            setPaneVisible(pane, 0);
            continue;
        }
        u8 member = GetCollectedFlagByte(i);
        cf::CtrlObjectParamEntry* data = CtrlObjectParam_GetCharEntry(member);
        cf::CActorParam* s = &data->mParam;
        s32 v0 = s->CActorParam_getActorLevel();
        s32 v1 = (int)s->CActorParam_getHp();
        s32 v2 = (int)s->CActorParam_getDamageScale();
        u32 v3 = s->CActorParam_getSpentCurrency();
        u32 v4 = s->CActorParam_getLevelExp();
        char* v5 = (char*)s->CObjectParam_getParamPtr();

        sprintf(buf58, "%02d", v0);
        if (v0 >= 0x63) {
            v3 = 0;
            v4 = 0;
        }
        if (v1 > 0x270f) v1 = 0x270f;
        if (v2 > 0x270f) v2 = 0x270f;
        sprintf(buf78, "txt_pc%02dvalue700", slotByte);
        LayoutSetTextBoxText(partyState->mLayout, buf78, buf58, 0);
        sprintf(buf78, "txt_pc%02dvalue703", slotByte);
        setLayoutTextBoxNumber(partyState->mLayout, buf78, v1);
        sprintf(buf78, "txt_pc%02dvalue704", slotByte);
        setLayoutTextBoxNumber(partyState->mLayout, buf78, v2);
        sprintf(buf78, "txt_pc%02dpara705", slotByte);
        LayoutSetTextBoxFmtValue(partyState->mLayout, buf78, v5, 0);
        sprintf(buf78, "pic_gage_skl%02d", slotByte);
        scalePartySlotPane(partyState, member, buf78);
        sprintf(buf78, "pic_gage_exp%02d", slotByte);
        // Retail converts the two counters via unsigned-int-to-float.
        positionPartyPane(partyState, (float)v3, (float)v4, member, (u32)buf78);

        if (i >= 3) {
            u16 id = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", member);
            char* name = MakeTplNameSysFile((u16)id);
            u32 tex = (u32)partyState->mArcResAcc->GetResource(0x74696D67, name, 0);
            if (tex != 0) {
                sprintf(buf78, "pic_face%02d", slotByte);
                PaneSetTexPaletteByName(partyState->mLayout, (const char*)buf78, (TPLPalette*)tex);
            }
        } else {
            cf::CtrlObjectParamEntry* data2 = CtrlObjectParam_GetCharEntry(member);
            u32 next = i + 1;
            sprintf(buf78, "nul_sklcat%02d", next);
            nw4r::lyt::Pane* pane = partyState->mLayout->GetRootPane()->FindPaneByName(buf78, true);
            if (data2->mParam.unk15F0 == 1 || CtrlRemote_TouchBitByArg(0x3356) == 0) {
                setPaneVisible(pane, 0);
            } else {
                setPaneVisible(pane, 1);
                sprintf(buf78, "mf20_skl01_pc%02dcat%02d.tpl", member, data2->mStatusTable.field_0x89C + 1);
                u32 tex = (u32)partyState->mArcResAcc->GetResource(0x74696D67, buf78, 0);
                if (tex != 0) {
                    sprintf(buf78, "pic_sklcat%02d", next);
                    PaneSetTexPaletteByName(partyState->mLayout, (const char*)buf78, (TPLPalette*)tex);
                }
            }
        }
    }

    u8 count2 = code80135FDC_getByte_6407E();
    for (u32 k = 0; k < 3; k++) {
        if ((u32)(u8)k >= count2) {
            sprintf(buf38, "pic_guest%02d_bs", k + 1);
            nw4r::lyt::Pane* pane = partyState->mLayout->GetRootPane()->FindPaneByName(buf38, true);
            setPaneVisible(pane, 0);
            continue;
        }
        u8 m2 = GetCollectedFlagWord8(k);
        if (m2 == 0) continue;
        u16 id = BdatGetU16Direct(::cf::CfBdat::spFldNpcListFileData, "rlt_texture", m2);
        char* name = MakeTplNameSysFile((u16)id);
        u32 tex = (u32)CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, name, 0);
        if (tex != 0) {
            sprintf(buf18, "pic_guest%02d_face", k + 1);
            PaneSetTexPaletteByName(partyState->mLayout, (const char*)buf18, (TPLPalette*)tex);
        }
    }
}

// Refresh the party-state header text: format the frame-timer counters and
// bind them to the panel's text panes. The timer >> 12 is the minute counter
// (clamped to 99/999); the low field (raw >> 6 & 0x3f, max 59) is the seconds.
void refreshPartyHeader(CPartyState* partyState) {
    u32 raw = CfT_FrameTimerGet();
    u32 t = raw >> 12;
    char buf[8];
    if (t > 0x63) {
        sprintf(buf, "%02d", (t > 0x3e7) ? 0x3e7 : t);
    } else {
        sprintf(buf, "%02d", (t > 0x63) ? 0x63 : t);
    }
    LayoutSetTextBoxText(partyState->mLayout, "txt_othval02", buf, 0);
    sprintf(buf, "%02d", (t > 0x3e7) ? 0x3b : ((raw >> 6) & 0x3f));
    LayoutSetTextBoxText(partyState->mLayout, "txt_othval03", buf, 0);
}

// Scale a party-slot pane's position by the ratio of the slot's play-time
// value to the current party member's progress. The ratio is clamped to
// [0, 1] and applied to the pane X translate.
void scalePartySlotPane(CPartyState* partyState, u32 memberIdx, const char* paneName) {
    cf::CtrlObjectParamEntry* data = CtrlObjectParam_GetCharEntry(memberIdx);
    u8 slot = (u8)data->mStatusTable.field_0x89C;
    s32 cur = data->mStatusTable.data888[slot];
    u32 found = 0;
    for (u8 i = 1; i <= 5; i++) {
        if (data->mStatusTable.slots[slot].entries[i].word == 0) {
            found = BdatGetU8ByTableKey("BTL_PSVskill", "point_PP",
                                  (u8)(i + slot * 5 + (memberIdx - 1) * 0x19)) * 100;
            break;
        }
    }
    float fCur = (float)cur;
    float fFound = (float)found;
    float ratio;
    if (fCur != 0.0f && fFound != 0.0f) {
        ratio = fCur / fFound;
    } else {
        ratio = 0.0f;
    }
    if (ratio > 1.0f) {
        ratio = 1.0f;
    }
    nw4r::lyt::Pane* pane = partyState->mLayout->GetRootPane()->FindPaneByName(paneName, true);
    if (pane != NULL) {
        nw4r::lyt::Size tmp = pane->GetSize();
        tmp.width = lbl_eu_80668234 * ratio;
        pane->SetSize(tmp);
    }
}

// Position a party panel pane by name: compute a ratio (0 when either input
// is zero), index a 5-float position table by it, and write the pane's X
// translate (Y/Z kept from the pane's size field). arg4 is unused.
void positionPartyPane(CPartyState* partyState, float f1, float f2, u32 arg4, u32 name) {
    u32 flag = 0;
    if (f1 != lbl_eu_80668230 && f2 != lbl_eu_80668230) {
        flag = 1;
    }
    float ratio;
    if (flag != 0) {
        ratio = f1 / f2;
    } else {
        ratio = lbl_eu_80668230;
    }
    nw4r::lyt::Pane* pane = partyState->mLayout->GetRootPane()->FindPaneByName((const char*)name, true);
    if (pane != NULL) {
        int idx = (int)((lbl_eu_80668244 * ratio) * lbl_eu_80668240);
        CPartyStateFiveFloats table = sPartyPanePositions;
        float value = lbl_eu_80668248 * ratio + table.f[(u8)idx];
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
        Class_8045F858 memHost(&mMemRegion);

        u8* fileData = (u8*)mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(fileData, "arc");
        buildLayout(&mLayout, mArcResAcc, "mf02_pt00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTrans1, mArcResAcc, "mf02_pt00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimTrans0, mArcResAcc, "mf02_pt00_info_in.brlan");

        // Bind the font: root pane + font object slot 7, push back onto root.
        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* font = static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(1, mLayout));
        ApplyFontToTxtPanes(rootPane, font->getFont());

        u32 textVal = (u32)CUICfManager_getPackedFont9C();
        if (textVal != 0) {
            setLayoutTextBoxFont(mLayout, "txt_othval02", textVal);
            setLayoutTextBoxFont(mLayout, "txt_othval03", textVal);
            setLayoutTextBoxFont(mLayout, "txt_othunit02", textVal);
            setLayoutTextBoxFont(mLayout, "txt_othval01", textVal);
            for (u8 i = 1; i <= 7; i++) {
                sprintf(buf68, "txt_pc%02dpara704", i);
                setLayoutTextBoxFont(mLayout, buf68, textVal);
                sprintf(buf68, "txt_pc%02dvalue700", i);
                setLayoutTextBoxFont(mLayout, buf68, (u32)CUICfManager_getPackedFontD8());
                sprintf(buf68, "txt_pc%02dpara700", i);
                setLayoutTextBoxFont(mLayout, buf68, (u32)CUICfManager_getPackedFontD8());
                sprintf(buf68, "txt_pc%02dvalue703", i);
                setLayoutTextBoxFont(mLayout, buf68, textVal);
                sprintf(buf68, "txt_pc%02dvalue704", i);
                setLayoutTextBoxFont(mLayout, buf68, textVal);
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
        refreshPartyHeader(this);
        char* s8 = BdatTouchStringCell("MNU_party", "name", 8);
        sprintf(buf28, "%d%s", CItemBlock_getPtr20E8(), s8);
        LayoutSetTextBoxText(mLayout, "txt_othval01", buf28, 0);
        char* s9 = BdatTouchStringCell("MNU_party", "name", 9);
        LayoutSetTextBoxFmtValue(mLayout, "txt_othunit02", s9, 0);

        mCur22 = CCur22(mArcResAcc);
        reinterpret_cast<CPartyStateCur*>(&mCur22)->vfn0();

        refreshPartyPanel(this);
        mFileHandle = 0;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}

// Start the async read of the party-state layout arc. The alloc region is
// picked by file size: MEM1 when small, the common-archive MEM2 region for
// mid sizes, plain MEM2 otherwise.
void loadPartyLayoutArc(CPartyState* partyState) {
    int fileSize = CDeviceFile::getFileSize(sPartyStateArcPathPtr, 1);
    int mem1Max = (int)mtl::MemManager::getMaxAllocSize(mtl::MemManager::getHandleMEM1());
    int mem2Max = (int)mtl::MemManager::getMaxAllocSize(gmScene->getBaseHandle());
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    if (fileSize < mem1Max - 0x10000) {
        handle = mtl::MemManager::getHandleMEM1();
    } else if (fileSize < mem2Max - 0x80000) {
        handle = gmScene->getBaseHandle();
    }
    partyState->mFileHandle = CDeviceFile::readFile(handle, sPartyStateArcPathPtr,
        reinterpret_cast<IWorkEvent*>(partyState), 0, 0);
    CDeviceFile::setHandleFlag1(partyState->mFileHandle);
}

// Party-state panel advance: dispatch the per-state animation step, then
// re-animate the layout and update the embedded cursor.
void advancePartyPanel(CPartyState* partyState) {
    if (partyState->mPanelActive != 0) {
        refreshPartyHeader(partyState);
        switch (partyState->mPanelState) {
        case 1:
            stepPartyOpenAnim(partyState);
            break;
        case 2:
            finishPartyIntroAnim(partyState);
            break;
        case 4:
            stepPartyCloseAnim(partyState);
            break;
        case 5:
            finishPartyPanelClose(partyState);
            break;
        }
        partyState->mLayout->Animate(0);
        partyState->mCur22.Update();
    }
}

// Layout render (retail mangled name; declared per code_80135FDC.hpp). The
// cursor draw helper is declared in CEquipItemBox.hpp.

// Render the party list when the visible flag is set: draw the bound layout
// with the given draw info (projection off, calc mtx on), then draw the
// embedded cursor.
void drawPartyState(CPartyState* partyState, nw4r::lyt::DrawInfo* drawInfo) {
    if (partyState->mPanelActive != 0) {
        drawLayout(partyState->mLayout, drawInfo, 0, 1);
        partyState->mCur22.DrawLayout(drawInfo);
    }
}

// One-time member-list setup: skip if the advance/state word is already
// active; otherwise mark it active, clear the panel flags, and run the shared
// slot-table refresh.
void setupPartySelect(CPartyState* partyState) {
    if (partyState->mPanelState != 0)
        return;
    partyState->mPanelState = 1;
    partyState->mIsPartyIdle = 0;
    partyState->mCloseRequested = 0;
    rebuildPartySelect(partyState);
}

// Selection advance: if the current member index is within the party range,
// step forward by one (clamping to 3 once it passes the last member), then
// run the shared refresh and play the confirm sound.
void stepPartySelectFwd(CPartyState* partyState) {
    u8 memberCount = code80135FDC_getByte_64077();
    u8 cur = partyState->mPartySelectIndex;
    s8 s = (s8)cur;
    u8 next = (u8)(memberCount - 1);
    if ((u32)(s - 3) <= 3u) {
        if (s < next) {
            partyState->mPartySelectIndex = (u8)(cur + 1);
        } else {
            partyState->mPartySelectIndex = 3;
        }
    }
    refreshPartyCursor((CPartyState*)partyState);
    playUISound(1);
}

// Teardown: release the file handle, destroy the bound layout, release the
// arc accessor, stop the embedded cursor, and tear down the scratch memory
// region. The double null-check below is retail: `delete` re-checks the
// pointer (see the matched CBgTex::BgTex_Release_3D9C for the same shape).
void termPartyState(CPartyState* partyState) {
    closeFileHandle(&partyState->mFileHandle);
    nw4r::lyt::Layout* layout = partyState->mLayout;
    partyState->mPanelActive = 0;
    if (layout != 0) {
        delete layout;
        partyState->mLayout = 0;
    }
    releaseArcResourceAccessor(partyState->mArcResAcc);
    reinterpret_cast<CPartyStateCur*>(&partyState->mCur22)->checkDeactivate();
    partyState->mMemRegion.deleteRegion();
}
