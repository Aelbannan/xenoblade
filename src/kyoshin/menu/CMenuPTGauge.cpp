#define CTTASK_INLINE_DTOR
#define IWORK_EVENT_INLINE_DTOR

// CTaskGame_setLoadScreen must be declared extern "C" before any include chain pulls
// in functions.hpp's plain C++ copy (MWCC rejects the reverse redeclaration),
// so this header goes first.
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/menu/CMenuPTGauge.hpp"

#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
// Owner headers (single winning decls):
// - getArtsSlotRC / getArtsParamRC2 / IdTable_SumValues -> CChainActorList.hpp
//   (int/const void* arts-query forms match the CActorParam.cpp definitions;
//   IdTable_SumValues extern "C" int form is the single winning decl).
// - func_800F3970 -> single shared import on CBattleManager.hpp (pulled in
//   via CBattleManager.hpp below; CChain.hpp's copy is gone).
// - getReloadParam0 -> canonical extern "C" u16() form (CAIAction.hpp,
//   matching CfMapEffectManager.hpp / code_80135FDC.hpp).
#include "kyoshin/cf/chain/CChainActorList.hpp"
// (MWCC -ipa file quirk: keep at least one line between the two includes -
// dropping the remap block's lines outright perturbs pool/regalloc in
// PTGaugeEntAct/PTGaugeClsAnm; see docs/MWCC_CASES.md IPA line-count note.)
#include "kyoshin/cf/CBattleManager.hpp"
// code_80135FDC.hpp declares ml::epsilon as u32 (line 188), conflicting
// with the const float epsilon copies elsewhere; rename it out of the way.
// This TU uses none of them.
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include "decomp.h"
#include <revolution/GX.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

// Batch 2026-07-14e: menu-ptgauge-move and menu-ptgauge-cbrender own their methods exclusively.
// Batch 2026-07-14l: menu-ptgauge-init owns Init exclusively.
// CLEANUP: renamed all unk fields to descriptive names.

extern "C" {
extern u32 gmPauseFlags; // Secondary mode bitfield (bit 21/IBM bit 10 = realtime event busy)
extern char lbl_eu_805039C8[]; // String table base; offsets used for layout/animation/pane names

// Unmangled retail names (distinct from C++-mangled decls in code_80135FDC.hpp).
// Layout/anim helpers: declared extern "C" where the retail symbol is unmangled.
}

extern void playUISound(u32);


// Per-action / per-value PTMF dispatch tables (indexed by mActionIdx and
// mGaugeBase).
CMenuPTGaugePtmf sPTGaugeActionDispatch[] = {
    &CMenuPTGauge::PTGaugeDispat,
    &CMenuPTGauge::PTGaugeTickDn,
    &CMenuPTGauge::PTGaugeSpecUp,
};
CMenuPTGaugePtmf sPTGaugeValueDispatch[] = {
    &CMenuPTGauge::PTGaugeClsAct,
    &CMenuPTGauge::PTGaugeEntAct,
    &CMenuPTGauge::PTGaugeClsAnm,
    &CMenuPTGauge::PTGaugeIdlAct,
};

CMenuPTGauge::CMenuPTGauge(CScn* scene)
    : mScn(scene), mLayout(NULL), mAnimDefault(NULL), mAnimOpen(NULL),
      mAnimClose(NULL), mAnimIdle(NULL), mAnimSpecial(NULL), mPhase(0),
      mActionIdx(0), mGaugeBase(0), mGaugePrev(0), mSpecialGaugeTimer(0), mGaugeInit(-1) {}
CMenuPTGauge::~CMenuPTGauge() {}

/**
 * Initialises the PT Gauge layout, loads five animations, binds the default
 * animation, registers the IScnRender render-before callback, and configures
 * the font renderer on the root pane.
 *
 * Layout region: 0x1200 bytes from MEM2. Animations loaded from the shared
 * ARC via string-table offsets (PTGauge_00 through PTGauge_04). Render
 * callback registered at priority 0xa (below standard HUD).
 *
 * @param  none
 * @return none
 */
void CMenuPTGauge::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mLayoutMem.createRegion(handle, 0x1200, lbl_eu_805039C8, 0); // 0x1200 = layout region budget
    Class_8045F858 regionGuard(&mLayoutMem);

    nw4r::lyt::ArcResourceAccessor* accessor;

    accessor = CUICfManager_getArcResourceAccessor();
    buildLayout(&mLayout, accessor, lbl_eu_805039C8 + 0xd);

    accessor = CUICfManager_getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimDefault, accessor, lbl_eu_805039C8 + 0x29);

    accessor = CUICfManager_getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimOpen, accessor, lbl_eu_805039C8 + 0x48);

    accessor = CUICfManager_getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimClose, accessor, lbl_eu_805039C8 + 0x6f);

    accessor = CUICfManager_getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimIdle, accessor, lbl_eu_805039C8 + 0x96);

    accessor = CUICfManager_getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimSpecial, accessor, lbl_eu_805039C8 + 0xb7);

    // Retail: layout+0x10 is the root pane (GetRootPane inlines to this load).
    // CDeviceFont::getFontInfo(1, layout) returns an object whose vt+0x24
    // (no explicit args) yields the u32 passed to ApplyFontToTxtPanes. The virtual
    // call through CMenuPTGaugeFont makes MWCC emit retail's r12 dispatch.
    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    CMenuPTGaugeFont* fontObj =
        static_cast<CMenuPTGaugeFont*>(CDeviceFont::getFontInfo(1, mLayout));
    u32 fontResult = fontObj->sf9();
    ApplyFontToTxtPanes(rootPane, (const nw4r::ut::Font*)fontResult);

    mLayout->Animate(0);
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimDefault);
    mLayout->SetAnimationEnable(mAnimDefault, true);

    mScn->addRenderCB(this, 0xa, 0); // priority 0xa = HUD render layer

    mLayoutMem.validateHeap();
}

/**
 * Teardown: wait for VI draw done, unregister the render callback, free the
 * layout (polymorphic delete -> vtable+0x8 deleting-dtor dispatch with flag
 * 1), release the layout memory region, and clear the global instance.
 */
void CMenuPTGauge::Term() {
    CDeviceVI::waitForDrawDone();
    mScn->removeRenderCB(this);

    if (mLayout != NULL) {
        // Retail re-checks the pointer before the deleting-dtor dispatch
        // (dead doubled beq from D2-inlined-into-D1 shape).
        delete mLayout;
        mLayout = NULL;
    }

    mLayoutMem.deleteRegion();
    spPTGaugeInstance = NULL;
}

/**
 * Per-frame update driving a 4-phase FSM for the PT Gauge widget.
 *
 * Gate sequence (shared with cbRenderBefore):
 *   1. CTaskGame pause (isFlag01Set) -> skip
 *   2. gmPauseFlags bit 21 (IBM bit 10; realtime event busy) -> skip
 *   3. IsMenuState621F0 (battle inactive) -> skip
 *   4. gmGameFlags & 0xAFA40000 (UI suppress mask) -> skip
 *
 * FSM phases (mPhase):
 *   0: Count battle actors; if none, idle. Otherwise init gauge panel width,
 *      set mPhase=1, play open SE (0xa0).
 *   1: Wait for default animation finish, advance to mPhase=2.
 *   2: Dispatch PTMF action (mActionIdx). On party wipe or empty actor list,
 *      transition to mPhase=3 with close SE (0xa1). On chain == 5, switch
 *      mActionIdx=2 and play special animation.
 *   3: Wait for close/default animation finish, reset to mPhase=0.
 *
 * @param  none
 * @return none
 */
void CMenuPTGauge::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & (1u << 21)) != 0) { // IBM bit 10 = realtime event busy
        return;
    }
    if (!IsMenuState621F0()) {
        return;
    }
    if (gmGameFlags & 0xAFA40000u) { // UI suppress composite mask (event/talk/vision)
        return;
    }

    switch (mPhase) {
    case 0: {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        _reslist_node<cf::CfObjectActor*>* actorNode;
        u32 actorCount;
        _reslist_node<cf::CfObjectActor*>* actorEnd;
        actorEnd = bm->mActorList1.mStartNodePtr;
        actorNode = actorEnd->mNext;
        actorCount = 0;
        while (actorNode != actorEnd) {
            actorNode = actorNode->mNext;
            ++actorCount;
        }
        if (actorCount == 0) {
            break;
        }

        mGaugeBase = 0;
        mActionIdx = 0;
        mPhase = 1;

        if (mLayout != NULL) {
            if (mGaugeInit != 0) {
                mGaugeInit = 0;
                nw4r::lyt::Pane* pane =
                    mLayout->GetRootPane()->FindPaneByName(lbl_eu_805039C8 + 0xd8, true); // +0xd8 = pane name for width fixup
                if (pane != NULL) {
                    nw4r::lyt::Size size;
                    // Collapse the gauge pane using the zeroed gauge value.
                    f32 gaugeZero = 0.0f;
                    f32 ratio = gaugeZero / 300.0f;
                    size.width = ratio * 128.0f;
                    size.height = pane->GetSize().height;
                    pane->SetSize(size);
                }
            }
        }
        playUISound(0xa0); // SE: gauge open
        break;
    }
    case 1: {
        if (advanceAnimTransform(mAnimDefault, 1.0f) != 0) {
            mPhase = 2;
        }
        break;
    }
    case 2: {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        s32 partyVal = *reinterpret_cast<s32*>(&bm->unk194);

        (this->*sPTGaugeActionDispatch[mActionIdx])(partyVal);

        if (partyVal <= 0) {
            bm = cf::CBattleManager::getInstance();
            _reslist_node<cf::CfObjectActor*>* actorNode;
            u32 actorCount;
            _reslist_node<cf::CfObjectActor*>* actorEnd;
            actorEnd = bm->mActorList1.mStartNodePtr;
            actorNode = actorEnd->mNext;
            actorCount = 0;
            while (actorNode != actorEnd) {
                actorNode = actorNode->mNext;
                ++actorCount;
            }
            if (actorCount == 0) {
                mPhase = 3;
                mLayout->Animate(0);
                mLayout->UnbindAllAnimation();
                mLayout->BindAnimation(mAnimDefault);
                mLayout->SetAnimationEnable(mAnimDefault, true);
                playUISound(0xa1); // SE: gauge close
                break;
            }
        }

        if (mActionIdx >= 1) { // only action 0 checks chain; actions 1/2 skip
            break;
        }

        bm = cf::CBattleManager::getInstance();
        s32 flag;
        u8 byte = bm->mChain.unk0[2];
        u16 lowerByte = byte;
        u32 upperByte = byte;
        flag = 0;
        if (lowerByte < 1) { // chain value range: [1, 0x18]
            goto range_done;
        }
        if (upperByte > 0x18) {
            goto range_done;
        }
        flag = 1;
    range_done:
        if (flag == 0) {
            goto not_five;
        }
        if (byte != 5) { // chain == 5 triggers special animation path
            goto not_five;
        }
        flag = 1;
        goto after_five;
    not_five:
        flag = 0;
    after_five:
        if (flag == 0) {
            break;
        }

        mActionIdx = 2;
        mLayout->Animate(0);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimSpecial);
        mLayout->SetAnimationEnable(mAnimSpecial, true);
        mAnimSpecial->SetFrame(0.0f);
        mLayout->Animate(0);
        mGaugePrev = mGaugeBase;
        break;
    }
    case 3: {
        if (AnimRewindFrame(mAnimDefault, 1.0f) != 0) {
            mPhase = 0;
        }
        break;
    }
    default:
        break;
    }

    mLayout->Animate(0);
}

/**
 * Render-before callback: draws the PT Gauge layout with Z-test disabled.
 *
 * Reuses the same four gate checks as Move (CTaskGame pause, realtime event,
 * battle active, UI suppress). Also skips when mPhase==0 (no gauge visible).
 *
 * When active, disables Z comparison (always pass via GXSetZMode), sets up
 * a lyt::DrawInfo, and renders the full layout tree.
 *
 * @param  none
 * @return none
 */
void CMenuPTGauge::cbRenderBefore(CScn*) {
    // getInstance result discarded; feeds static isFlag01Set call schedule
    CTaskGame::getInstance();
    // OR-combined guard: MWCC emits the second disjunct as the unreduced
    // `beq cont; b done` pair (retail shape, MWCC_CASES RFCOMM OR-guard).
    if (CTaskGame::isFlag01Set() != 0 ||
        (gmPauseFlags & 0x200000) != 0) { // IBM bit 10 = realtime event busy
        return;
    }
    if (!IsMenuState621F0()) {
        return;
    }
    if (mPhase == 0) { // gauge not initialised yet
        return;
    }
    if (gmGameFlags & 0xAFA40000u) { // UI suppress composite mask (event/talk/vision)
        return;
    }

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE); // disable Z compare, always pass
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

// Singleton factory: creates the PT Gauge on the work-thread heap, registers
// it as a child of `parent`, and caches it in the global pointer. Returns
// NULL when the gauge already exists.
CMenuPTGauge* PTGaugeCreate(CProcess* parent, CScn* scene) {
    if (spPTGaugeInstance != NULL) {
        return NULL;
    }
    CMenuPTGauge* gauge = new (CWorkThreadSystem::getWorkMem()) CMenuPTGauge(scene);
    spPTGaugeInstance = gauge;
    gauge->Regist(parent, false);
    return spPTGaugeInstance;
}

int getPTGaugeWord() {
    return (int)spPTGaugeInstance;
}



void PTGaugeTickSP() {
    // When the gauge is active (phase 2) on the default action and the party
    // value hits 300, switch to the special action with a 300-frame counter.
    CMenuPTGauge* self = spPTGaugeInstance;
    if (self->mPhase == 2) {
        if (self->mActionIdx < 1) {
            cf::CBattleManager* bm = cf::CBattleManager::getInstance();
            if (*reinterpret_cast<s32*>(&bm->unk194) == 0x12c) {
                self->mActionIdx = 1;
                self->mSpecialGaugeTimer = 0x12c;
            }
        }
    }
}
// Gauge refresh
// the gauge pane proportionally to the party value, then always dispatch the
// per-state handler selected by mGaugeBase.
void CMenuPTGauge::PTGaugeDispat(s32 partyVal) {
    if (mLayout != NULL && mGaugeInit != partyVal) {
        mGaugeInit = partyVal;
        nw4r::lyt::Pane* pane =
            mLayout->GetRootPane()->FindPaneByName(lbl_eu_805039C8 + 0xd8, true); // +0xd8 = gauge pane name
        if (pane != NULL) {
            nw4r::lyt::Size size;
            // 128.0f scaled by partyVal / 300.0f. The int->float cast expands
            // to MWCC's 0x43300000/xoris magic (see MWCC_PATTERNS 7i).
            size.width = 128.0f * ((float)partyVal / 300.0f);
            size.height = pane->GetSize().height;
            pane->SetSize(size);
        }
    }
    (this->*sPTGaugeValueDispatch[mGaugeBase])(partyVal);
}

// The int->float conversions in this TU are plain casts; MWCC emits the
// 0x4330000080000000 correction double as a compiler literal.

// the .sdata2 double path, clamp at zero (resetting action/base state), then
// when the value changed resize the gauge pane proportionally.
void CMenuPTGauge::PTGaugeTickDn(s32 partyVal) {
    (void)4503601774854144.0; // pool the shared 2^52+2^31 conversion magic first
    s32 v = (s32)((f32)mSpecialGaugeTimer - 30.0f);
    mSpecialGaugeTimer = v;
    if (v < 0) {
        mActionIdx = 0;
        mGaugeBase = 0;
        mSpecialGaugeTimer = 0;
    }
    // Cached in a local (retail keeps it in r31 across the pane lookup).
    s32 cur = mSpecialGaugeTimer;
    if (mLayout != NULL && mGaugeInit != cur) {
        mGaugeInit = cur;
        nw4r::lyt::Pane* pane =
            mLayout->GetRootPane()->FindPaneByName(lbl_eu_805039C8 + 0xd8, true); // +0xd8 = gauge pane name
        if (pane != NULL) {
            nw4r::lyt::Size size;
            // 128.0f scaled by cur / 300.0f.
            size.width = 128.0f * ((f32)cur / 300.0f);
            size.height = pane->GetSize().height;
            pane->SetSize(size);
        }
    }
}
void CMenuPTGauge::PTGaugeSpecUp(s32 partyVal) {
    // Advance the special animation one frame (result unused).
    advanceAnimTransform(mAnimSpecial, 1.0f);

    // Chain gate (shared with Move case 2): when the chain counter is 5,
    // keep the special animation running and skip the reset below.
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    int flag;
    u8 chain = bm->mChain.unk0[2]; // chain value byte at +0x1aa
    // Differently-typed copies keep MWCC from folding the range check.
    u16 lowerByte = chain;
    u32 upperByte = chain;
    flag = 0;
    if (lowerByte < 1) { // chain value range: [1, 0x18]
        goto range_done;
    }
    if (upperByte > 0x18) {
        goto range_done;
    }
    flag = 1;
range_done:
    if (flag == 0) {
        goto not_five;
    }
    if (chain != 5) { // chain == 5 keeps the special animation running
        goto not_five;
    }
    flag = 1;
    goto after_five;
not_five:
    flag = 0;
after_five:
    if (flag == 0) {
        // Reset to the default action and re-bind the gauge animation for the
        // current party gauge value: >= 300 idle, 200..299 close, < 200 open.
        mActionIdx = 0;
        mAnimSpecial->SetFrame(0.0f);
        mLayout->Animate(0);
        mGaugeBase = mGaugePrev;

        if (partyVal >= 300) {
            mLayout->Animate(0);
            mLayout->UnbindAllAnimation();
            mLayout->BindAnimation(mAnimIdle);
            mLayout->SetAnimationEnable(mAnimIdle, true);
            mAnimIdle->SetFrame(0.0f);
            mLayout->Animate(0);
        } else if (partyVal >= 200) {
            mLayout->Animate(0);
            mLayout->UnbindAllAnimation();
            mLayout->BindAnimation(mAnimClose);
            mLayout->SetAnimationEnable(mAnimClose, true);
            mAnimClose->SetFrame(0.0f);
            mLayout->Animate(0);
        } else {
            mLayout->Animate(0);
            mLayout->UnbindAllAnimation();
            mLayout->BindAnimation(mAnimOpen);
            mLayout->SetAnimationEnable(mAnimOpen, true);
            mAnimOpen->SetFrame(0.0f);
            mLayout->Animate(0);
        }
    }
}
// Close-action dispatch entry
// reset the gauge base state to 1 and re-bind the open animation from frame 0
// with SE 0x65.
void CMenuPTGauge::PTGaugeClsAct(s32 partyVal) {
    if ((float)partyVal >= 100.0f) {
        mGaugeBase = 1;
        mLayout->Animate(0);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimOpen);
        mLayout->SetAnimationEnable(mAnimOpen, true);
        mAnimOpen->SetFrame(0.0f);
        mLayout->Animate(0);
        playUISound(0x65); // SE
    }
}
// Entry-action dispatch entry
// switch between close state (value >= 200.0f) or reset-to-entry
// (value < 100) with SE 0x65.
void CMenuPTGauge::PTGaugeEntAct(s32 partyVal) {
    // Retail seeds this frame through the out-of-line helper, not the inline
    // SetFrame accessor.
    advanceAnimTransform(mAnimOpen, 1.0f);
    // MWCC emits the 0x4330000080000000 s32->double correction constant for
    // the plain (float) cast; it is not a source subtraction.
    if ((float)partyVal >= 200.0f) {
        mGaugeBase = 2;
        mLayout->Animate(0);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimClose);
        mLayout->SetAnimationEnable(mAnimClose, true);
        mAnimClose->SetFrame(0.0f);
        mLayout->Animate(0);
        playUISound(0x65); // SE
    } else {
        if (partyVal < 100) {
            mGaugeBase = 0;
            mAnimOpen->SetFrame(0.0f);
        }
    }
}

void CMenuPTGauge::PTGaugeClsAnm(s32 partyVal) {
    // Advance the close animation one frame (result unused).
    advanceAnimTransform(mAnimClose, 1.0f);

    if ((float)partyVal >= 300.0f) {
        mGaugeBase = 3;
        mLayout->Animate(0);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimIdle);
        mLayout->SetAnimationEnable(mAnimIdle, true);
        mAnimIdle->SetFrame(0.0f);
        mLayout->Animate(0);
        playUISound(0x66);
    } else {
        if (partyVal < 200) {
            mGaugeBase = 1;
            mLayout->Animate(0);
            mLayout->UnbindAllAnimation();
            mLayout->BindAnimation(mAnimOpen);
            mLayout->SetAnimationEnable(mAnimOpen, true);
            mAnimOpen->SetFrame(0.0f);
            mLayout->Animate(0);
        }
    }
}

// PTMF dispatch entry: advance the idle animation, then when the party value
// drops below 300 switch the gauge base state to 2 and re-bind the close
// animation from frame 0.
void CMenuPTGauge::PTGaugeIdlAct(s32 partyVal) {
    // Advance the idle animation one frame (result unused).
    advanceAnimTransform(mAnimIdle, 1.0f);

    if (partyVal < 300) {
        mGaugeBase = 2;
        mLayout->Animate(0);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimClose);
        mLayout->SetAnimationEnable(mAnimClose, true);
        mAnimClose->SetFrame(0.0f);
        mLayout->Animate(0);
    }
}

// Live instance
CMenuPTGauge* spPTGaugeInstance;
