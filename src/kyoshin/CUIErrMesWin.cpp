#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"

#include "kyoshin/CUIErrMesWin.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfGimmick.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <revolution/gx/GXPixel.h>

// us-802b7310 - reset an error-message record, then hand the embedded
// sub-object to ErrWin_ClearSubIfActive.
void CErrMesEntry::clear() {
    field_0 = 0;
    field_4 = 0;
    field_8 = 0;
    sub.clearSubIfActive();
}

// us-802b7328 - forward the record's sub-object to ErrWin_UpdateSub_515C,
// passing 1 if the record is marked active (byte 8) in state 2 (word 4), else 0.
void CErrMesEntry::refreshSub() {
    int flag = 0;
    if (field_8 != 0 && field_4 == 2) {
        flag = 1;
    }
    sub.Win_UpdateSub(flag);
}
// ErrWin_RegEntryS1_48E4 (us-802b7354) - (re)register an error-message entry against
// `owner`: keep the record untouched when it is already registered for the
// same owner word; otherwise store the owner word, mark the record active and
// snapshot the battle-active bit. On a fresh registration dispatch 0x29 (or
// 0x24 when battle is not active) with the owner's +0x3E9C sub-object.
void CErrMesEntry::regEntryS1(cf::CfObjectActor* owner) {
    CErrMesEntry* entry = this;
    int flag;
    if (entry->field_4 == 1 && entry->field_0 == owner->field_0x74) {
        flag = 0;
    } else {
        entry->field_0 = owner->field_0x74;
        entry->field_4 = 1;
        entry->field_8 = (u8)((owner->unk64 >> 1) & 1);
        flag = 1;
    }
    if (flag != 0) {
        if (owner->unk64 & 0x2) {
            cf::CfGameManager::createBattleEffect(0x29, owner);
        } else {
            cf::CfGameManager::createBattleEffect(0x24, owner);
        }
    }
}
// ErrWin_RegEntryS2_4968 (us-802b73d8) - register an error-message entry against
// `owner` in state 2 (mirror of ErrWin_RegEntryS1_48E4's state-1 logic). On a fresh
// registration, snapshot the battle-active bit and dispatch 0x27 (or 0x11
// when the actor's battle counter is below 4) with the owner's +0x3E9C
// sub-object.
void CErrMesEntry::regEntryS2(cf::CfObjectActor* owner) {
    CErrMesEntry* entry = this;
    int flag;
    if (entry->field_4 == 2 && entry->field_0 == owner->field_0x74) {
        flag = 0;
    } else {
        entry->field_0 = owner->field_0x74;
        entry->field_4 = 2;
        entry->field_8 = (u8)((owner->unk64 >> 1) & 1);
        flag = 1;
    }
    if (flag != 0) {
        if (owner->unk64 & 0x2) {
            cf::CfObjectActor* src =
                MapFx_ResolveOwner(findObjectById(owner->CObjectParam_getSelfObjectId()));
            // Materialise the battle-counter check as a 0/1 word (retail keeps
            // it in r0 and re-tests it) rather than fusing it into a branch.
            int cond;
            if (src != 0) {
                cond = src->unk15E4 >= 4;
            } else {
                cond = 0;
            }
            if (cond == 0) {
                cf::CfGameManager::createBattleEffect(0x11, owner);
            } else {
                cf::CfGameManager::createBattleEffect(0x27, owner);
            }
        }
    }
}
// ErrWin_RegEntryS3_4A68 (us-802b74d8) - register an error-message entry against
// `owner` in state 3 (mirror of ErrWin_RegEntryS1_48E4's state-1 logic). On a fresh
// registration, snapshot the battle-active bit; when battle is active dispatch
// 0x28 (or 0x12 when the actor's battle counter is below 4) with the owner's
// +0x3E9C sub-object, otherwise dispatch 0x25.
void CErrMesEntry::regEntryS3(cf::CfObjectActor* owner) {
    CErrMesEntry* entry = this;
    int flag;
    if (entry->field_4 == 3 && entry->field_0 == owner->field_0x74) {
        flag = 0;
    } else {
        entry->field_0 = owner->field_0x74;
        entry->field_4 = 3;
        entry->field_8 = (u8)((owner->unk64 >> 1) & 1);
        flag = 1;
    }
    if (flag != 0) {
        if (owner->unk64 & 0x2) {
            cf::CfObjectActor* src =
                MapFx_ResolveOwner(findObjectById(owner->CObjectParam_getSelfObjectId()));
            // Materialise the battle-counter check as a 0/1 word (retail keeps
            // it in r0 and re-tests it) rather than fusing it into a branch.
            int cond;
            if (src != 0) {
                cond = src->unk15E4 >= 4;
            } else {
                cond = 0;
            }
            if (cond == 0) {
                cf::CfGameManager::createBattleEffect(0x12, owner);
            } else {
                cf::CfGameManager::createBattleEffect(0x28, owner);
            }
        } else {
            cf::CfGameManager::createBattleEffect(0x25, owner);
        }
    }
}

// ErrWin_ResetRecord_4B84 (us-802b75f4) - reset an error-message record, then
// clear the embedded sub-object.
void CErrMesEntry::resetRecord() {
    CErrMesEntry* entry = this;
    cf::CfGameManager::lookupEffectForResource(0, 0, 0);
    entry->field_0 = 0;
    entry->field_4 = 0;
    entry->field_8 = 0;
    entry->sub.clearSubIfActive();
}

// CTTask<CUIErrMesWin>::~CTTask (us-802b7644) - empty body; MWCC emits the
// null check, CProcess base dtor call, and conditional operator delete.
template<>
CTTask<CUIErrMesWin>::~CTTask() {}

// CUIErrMesWin::~CUIErrMesWin (us-802b769c) - destroy the embedded CSysWin,
// then the CProcess base (CTTask's empty dtor inlines down to CProcess), then
// conditional operator delete when the deleting flag is set.
CUIErrMesWin::~CUIErrMesWin() {}

CUIErrMesWin* sErrMesWinActiveFlag;

void (CUIErrMesWin::*CUIErrMesWin::sStateFuncs[7])() = {
    &CUIErrMesWin::setState1,
    &CUIErrMesWin::markReady,
    &CUIErrMesWin::loadText,
    &CUIErrMesWin::markActive4,
    &CUIErrMesWin::onConfirm,
    &CUIErrMesWin::markActive6,
    &CUIErrMesWin::close,
};

// CUIErrMesWin::Init (us-802b770c) - attach the render callback, then build
// the embedded system window layout via its vtable slot 34 (+0x88).
void CUIErrMesWin::Init() {
    mScene->addRenderCB(this, 0xd, 1);
    mSysWin.loadSystemArc();
}

// CUIErrMesWin::Term (us-802b7768) - detach the render callback, release the
// system window, and clear the global active flag.
void CUIErrMesWin::Term() {
    mScene->removeRenderCB(this);
    mSysWin.termLayout();
    sErrMesWinActiveFlag = 0;
}

// Dispatch the window-state ptmf table (sStateFuncs, indexed by the state
// byte), then advance the embedded system window.
void CUIErrMesWin::Move() {
    (this->*sStateFuncs[field_0x9C])();
    mSysWin.dispatchPhase();
}

// CUIErrMesWin::cbRenderBefore (us-802b7804) - disable Z testing and draw
// the embedded system window with a layout DrawInfo.

void CUIErrMesWin::cbRenderBefore(CScn*) {
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mSysWin.drawLayout(&drawInfo);
}

// ErrWin_Create (us-802b7864) - CUIErrMesWin singleton creator. Returns 0 when the window already
// exists; otherwise allocates the 0xA4-byte window on the work heap, runs the
// (inlined) constructor and registers it under `parent`. Regist is called even
// when the allocation failed, matching retail.
CUIErrMesWin* ErrWin_Create(CProcess* parent, CScn* scene, u16 msgId, u8 kind) {
    if (sErrMesWinActiveFlag != 0) {
        return 0;
    }
    CUIErrMesWin* obj =
        new (CWorkThreadSystem::getWorkMem()) CUIErrMesWin(scene, msgId, kind);
    sErrMesWinActiveFlag = obj;
    obj->Regist(parent, false);
    return sErrMesWinActiveFlag;
}

void CUIErrMesWin::setState1() { field_0x9C = 1; }

// ErrWin_MarkReady_4F00 (us-802b7970) - once the embedded CSysWin is ready, mark the
// window state byte as "ready" (2).
void CUIErrMesWin::markReady() {
    CUIErrMesWin* win = this;
    if (win->mSysWin.isReady()) {
        win->field_0x9C = 2;
    }
}

// ErrWin_LoadText_4F40 (us-802b79b0) - load the error message text for field_0x9E
// from the string pool, hand it to the embedded CSysWin with the window kind
// from field_0xA0, open it and advance the state byte to 3.
void CUIErrMesWin::loadText() {
    CUIErrMesWin* win = this;
    char* msg = BdatTouchStringCell("MNU_sysmes", "name", win->field_0x9E);
    win->mSysWin.setKindContent(msg, 0);
    win->mSysWin.applyKind(win->field_0xA0);
    win->mSysWin.openPhase1();
    win->field_0x9C = 3;
}

// ErrWin_MarkActive4_4FA8 (us-802b7a18) - once the embedded CSysWin is active, mark the
// window state byte as "active" (4).
void CUIErrMesWin::markActive4() {
    CUIErrMesWin* win = this;
    if (win->mSysWin.isActive()) {
        win->field_0x9C = 4;
    }
}

// ErrWin_OnConfirm_4FE8 (us-802b7a58) - on a confirm press (A on Wii pads / X on the
// classic controller mask when isClassicController reports classic), close the
// embedded CSysWin and advance the state byte to 5.
void CUIErrMesWin::onConfirm() {
    CUIErrMesWin* win = this;
    CPad* pad = cf::CfGameManager::getCurrentPad();
    // Classic-controller button bit is 0x200000 (retail lis r3, 0x20).
    if (pad->mPressedButtonFlags & (cf::CfGameManager::isClassicController(-1) ? 0x200000 : 0x10)) {
        win->mSysWin.advancePhase3();
        win->field_0x9C = 5;
    }
}

void CUIErrMesWin::markActive6() {
    CUIErrMesWin* win = this;
    if (win->mSysWin.isActive()) {
        win->field_0x9C = 6;
    }
}

// Last state: remove the window's process.
void CUIErrMesWin::close() { SetRemove(); }

template<> void CTTask<CUIErrMesWin>::Move() {
    if (mMoveFunc) {
        (static_cast<CUIErrMesWin*>(this)->*mMoveFunc)();
    }
}

template<> void CTTask<CUIErrMesWin>::Draw() {
    if (mDrawFunc) {
        (static_cast<CUIErrMesWin*>(this)->*mDrawFunc)();
    }
}
