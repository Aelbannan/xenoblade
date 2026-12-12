// Auto-scaffolded catalog TU for kyoshin/CUIErrMesWin
// Replace stubs with high-level C/C++ during decomp.

// IWorkEvent's out-of-line dtor is elided in retail's derived dtors.
#define IWORK_EVENT_INLINE_DTOR

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"

#include "kyoshin/CUIErrMesWin.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfGimmick.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <revolution/gx/GXPixel.h>

// Forward declarations (retail functions defined later in this TU).
// func_802B5148 is declared extern "C" + noinline in CUIErrMesWin.hpp so its
// call sites stay out-of-line. ErrWin_PlayVoice_5254 is a noinline stub (matched in a
// separate session) so ErrWin_UpdateSub_515C's call stays a direct `bl ErrWin_PlayVoice_5254`.
// All three keep C linkage so call-site relocs emit the retail unmangled names.
// (memberized: ErrWin_UpdateSub_515C -> CErrMesSub::Win_UpdateSub; declaration moved into class CErrMesSub)
// (memberized: ErrWin_ClearAllLists_58A4 -> CErrMesSub::Win_ClearAllLists; declaration moved into class CErrMesSub)
__declspec(noinline) void ErrWin_PlayVoice_5254(CErrMesSub* sub,
                                                    CErrMesObjView* player,
                                                    void* candidate, void* d80);
// ErrWin_PickOwnerRand_5AC8 is defined later in this TU; forward-declared so ErrWin_PlayBattleVoice_5970
// (defined before it) can call it. C linkage: the retail symbol is the
// unmangled global name ErrWin_PickOwnerRand_5AC8.
int ErrWin_PickOwnerRand_5AC8(CErrMesOwner* a, CErrMesOwner* b, CErrMesOwner* c);

// ErrWin_ResetRecord_4B84 (us-802b75f4) - reset an error-message record, then hand the
// embedded sub-object to func_802B5148. Defined BEFORE func_802B5148's body so
// MWCC keeps the call out-of-line (retail emits `bl func_802B5148`; placing it
// after the stub definition would inline the empty stub away).
void ErrWin_ResetRecord_4B84(CErrMesEntry* entry) {
    cf::CfGameManager::lookupEffectForResource(0, 0, 0);
    entry->field_0 = 0;
    entry->field_4 = 0;
    entry->field_8 = 0;
    func_802B5148(&entry->sub);
}

// Dispatch the window-state ptmf table (lbl_eu_8053AEB0, indexed by the state
// byte), then advance the embedded system window.
void CUIErrMesWin::Move() {
    (this->*lbl_eu_8053AEB0[field_0x9C])();
    mSysWin.dispatchPhase();
}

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
    lbl_eu_80664C28 = 0;
}

// CUIErrMesWin::cbRenderBefore (us-802b7804) - disable Z testing and draw
// the embedded system window with a layout DrawInfo.

void CUIErrMesWin::cbRenderBefore(CScn*) {
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mSysWin.drawLayout(reinterpret_cast<nw4r::lyt::DrawInfo*>(&drawInfo));
}

// ErrWin_Create (us-802b7864) - CUIErrMesWin singleton creator. Returns 0 when the window already
// exists; otherwise allocates the 0xA4-byte window on the work heap, runs the
// (inlined) constructor and registers it under `parent`. Regist is called even
// when the allocation failed, matching retail.
CUIErrMesWin* ErrWin_Create(CProcess* parent, u32 scene, u16 msgId, u8 kind) {
    if (lbl_eu_80664C28 != 0) {
        return 0;
    }
    CUIErrMesWin* obj =
        new (CWorkThreadSystem::getWorkMem()) CUIErrMesWin(reinterpret_cast<CScn*>(scene), msgId, kind);
    lbl_eu_80664C28 = (u32)obj;
    obj->Regist(parent, false);
    return (CUIErrMesWin*)lbl_eu_80664C28;
}

void ErrWin_SetState1_4EF4(CUIErrMesWin* win) { win->field_0x9C = 1; }

// ErrWin_MarkReady_4F00 (us-802b7970) - once the embedded CSysWin is ready, mark the
// window state byte as "ready" (2).
void ErrWin_MarkReady_4F00(CUIErrMesWin* win) {
    if (win->mSysWin.isReady()) {
        win->field_0x9C = 2;
    }
}

// ErrWin_LoadText_4F40 (us-802b79b0) - load the error message text for field_0x9E
// from the string pool, hand it to the embedded CSysWin with the window kind
// from field_0xA0, open it and advance the state byte to 3.
void ErrWin_LoadText_4F40(CUIErrMesWin* win) {
    char* msg = BdatTouchStringCell(lbl_eu_805135E0, lbl_eu_805135E0 + 0xb, win->field_0x9E);
    win->mSysWin.setKindContent(reinterpret_cast<char*>(msg), 0);
    win->mSysWin.applyKind(win->field_0xA0);
    win->mSysWin.openPhase1();
    win->field_0x9C = 3;
}

// ErrWin_MarkActive4_4FA8 (us-802b7a18) - once the embedded CSysWin is active, mark the
// window state byte as "active" (4).
void ErrWin_MarkActive4_4FA8(CUIErrMesWin* win) {
    if (win->mSysWin.isActive()) {
        win->field_0x9C = 4;
    }
}

// ErrWin_OnConfirm_4FE8 (us-802b7a58) - on a confirm press (A on Wii pads / X on the
// classic controller mask when isClassicController reports classic), close the
// embedded CSysWin and advance the state byte to 5.
void ErrWin_OnConfirm_4FE8(CUIErrMesWin* win) {
    CPad* pad = cf::CfGameManager::getCurrentPad();
    // Classic-controller button bit is 0x200000 (retail lis r3, 0x20).
    if (pad->mPressedButtonFlags & (cf::CfGameManager::isClassicController(-1) ? 0x200000 : 0x10)) {
        win->mSysWin.advancePhase3();
        win->field_0x9C = 5;
    }
}

void ErrWin_MarkActive6_5054(CUIErrMesWin* win) {
    if (win->mSysWin.isActive()) {
        win->field_0x9C = 6;
    }
}

// CProcess::mIsRemove is the +0x39 byte this retail helper sets.
void ErrWin_SetFlag39_5094(CProcess* proc) { proc->SetRemove(); }

// func_802B5148 (us-802b7bb8) - if the sub-object's active flag is set, run its
// update (ErrWin_ClearAllLists_58A4); otherwise do nothing.
void func_802B5148(CErrMesSub* sub) {
    if (sub->field_0 != 0) {
        sub->Win_ClearAllLists();
    }
}

// ErrWin_UpdateSub_515C (us-802b7bcc) - per-frame error-message sub-object update.
// With a non-zero `flag`, resolve the player's current action source and, when
// a valid candidate is found, play its voice (ErrWin_PlayVoice_5254); otherwise reset
// the active records (ErrWin_ClearAllLists_58A4). With flag == 0, reset when the
// sub-object is active.
void CErrMesSub::Win_UpdateSub(int flag) {
    if (flag != 0) {
        void* d80 = Scn_FindCamItem((void*)CfRes_getD80Flag(), -1);
        CErrMesObjView* p1 =
            reinterpret_cast<CErrMesObjView*>(
                MapFx_ResolveOwner(cf::CfGameManager::getPlayer(0)));
        CErrMesObjView* p2 =
            reinterpret_cast<CErrMesObjView*>(
                MapFx_ResolveOwner(cf::CfGameManager::getPlayer(0)));
        void* candidate;
        if (p2 == 0) {
            candidate = 0;
        } else {
            BOOL id = p2->objectParam.CObjectParam_getSelfObjectId();
            if (id == 0) {
                candidate = 0;
            } else {
                void* src = MapFx_ResolveOwner(findObjectById(id));
                if (src != 0) {
                    candidate = src;
                } else {
                    candidate = 0;
                }
            }
        }
        if (p1 != 0 && candidate != 0) {
            ErrWin_PlayVoice_5254(this, p1, candidate, d80);
        } else {
            this->Win_ClearAllLists();
        }
    } else {
        if (this->field_0 != 0) {
            this->Win_ClearAllLists();
        }
    }
}

// ErrWin_PlayVoice_5254 (us-802b7cc4) - play the error-message voice. Stub (matched in
// a separate session); noinline keeps ErrWin_UpdateSub_515C's call a direct bl.
__declspec(noinline) void ErrWin_PlayVoice_5254(CErrMesSub* sub,
                                                    CErrMesObjView* player,
                                                    void* candidate, void* d80) {}
// ErrWin_ClearAllLists_58A4 (us-802b8314) - clear the active flag on every live record in
// the voice/actor list, the gimmick list and the enemy list, then clear this
// sub-object's own active flag. The actor-list items point at the embedded
// +0x3E9C sub-object, so the record base is recovered by subtracting 0x3E9C.
void CErrMesSub::Win_ClearAllLists() {
    u8* base;
    CErrMesList* list = getListB28();
    for (CErrMesListNode* node = list->sentinel->next; node != list->sentinel; node = node->next) {
        base = node->object;
        if (base != 0) base -= 0x3E9C;
        reinterpret_cast<CErrMesRecord*>(base)->field_0x4590 = 0;
    }
    CfGimmickList* glist = getReslistB48();
    for (CfGimmickListNode* gnode = glist->head->next; gnode != glist->head; gnode = gnode->next) {
        base = reinterpret_cast<u8*>(gnode->object);
        if (base != 0) base -= 0x3E9C;
        reinterpret_cast<CErrMesRecord*>(base)->field_0x4590 = 0;
    }

    CErrMesList* elist = getReslistC08();
    for (CErrMesListNode* enode = elist->sentinel->next; enode != elist->sentinel; enode = enode->next) {
        reinterpret_cast<CErrMesEnemyObj*>(enode->object)->field_0x6F4 = 0;
    }

    this->field_0 = 0;
}

// ErrWin_PlayBattleVoice_5970 (us-802b83e0) - play an error-message voice for a battle
// triple (owner, attacker, target). Resolves both actors' action sources,
// requires both to exist and be voice-idle, picks a voice id via
// ErrWin_PickOwnerRand_5AC8, verifies the arts-state gate (testActorStatus, mode 0x803)
// and allocates a 0xA0 voice handle before playing through the attacker's
// embedded +0x3E9C sub-object. Always returns 0.
extern "C" int ErrWin_PlayBattleVoice_5970(CErrMesOwner* owner, int actorA, int actorB) {
    CErrMesVoiceHandle* hA = reinterpret_cast<CErrMesVoiceHandle*>(
        MapFx_ResolveOwner(findObjectById(actorA)));
    CErrMesVoiceHandle* hB = reinterpret_cast<CErrMesVoiceHandle*>(
        MapFx_ResolveOwner(findObjectById(actorB)));
    if (hA == 0 || hB == 0) return 0;
    if (reinterpret_cast<cf::CActorParam*>(hA)->CActorParam_isBattleLocked() != 0) return 0;
    if (reinterpret_cast<cf::CActorParam*>(hB)->CActorParam_isBattleLocked() != 0) return 0;
    int voiceId = ErrWin_PickOwnerRand_5AC8(owner, reinterpret_cast<CErrMesOwner*>(hA),
                                reinterpret_cast<CErrMesOwner*>(hB));
    if (voiceId <= 0) return 0;

    // Query the attacker's +4 arts-state sub-object and gate on its word.
    u32 val = *hA->unk4->vf30();
    if (testActorStatus(hA, &val, 0x803) == 0) return 0;
    if (CCharVoiceMan_DispatchById(0xa0, 1) == 0) return 0;

    // Retail upcasts the actor to its +0x3E9C voice base in place (null stays
    // null); the view struct models that base as the `sub` member.
    if (hA != 0) hA = reinterpret_cast<CErrMesVoiceHandle*>(&hA->sub);
    RequestVoicePlayback(reinterpret_cast<cf::CCharVoice*>(hA), voiceId, 0xa0);
    return 0;
}

// ErrWin_PickOwnerRand_5AC8 (us-802b8538) - pick the error-message voice id for a
// battle-relevant triple (owner/attacker/target flag words). Requires the
// attacker flag bit 2 and both other flag bit 1, plus a 25% random gate;
// then maps the two actors' battle states (HpVoice_MapSubState) to a voice id
// (0x900..0x902) or -1. C linkage so the definition emits the retail
// unmangled name ErrWin_PickOwnerRand_5AC8.
int ErrWin_PickOwnerRand_5AC8(CErrMesOwner* a, CErrMesOwner* b, CErrMesOwner* c) {
    if (!(a->field_0x3F00 & 0x4)) return -1;
    if (!(b->field_0x3F00 & 0x2)) return -1;
    if (!(c->field_0x3F00 & 0x2)) return -1;
    if (ml::math::mtRand(100) >= 25) return -1;
    int x = HpVoice_MapSubState((CVoiceHandle*)b);
    int y = HpVoice_MapSubState((CVoiceHandle*)c);
    if (x == 1 && y == 3) return 0x900;
    if (x == 1 && y == 2) return 0x901;
    if (x == 1 && y == 4) return 0x902;
    if (x == 3 && y == 2) return 0x901;
    return -1;
}

// CUIErrMesWin::~CUIErrMesWin (us-802b769c) - destroy the embedded CSysWin,
// then the CProcess base (CTTask's empty dtor inlines down to CProcess), then
// conditional operator delete when the deleting flag is set.
CUIErrMesWin::~CUIErrMesWin() {
    
}

// --- hard-symbol stubs (scaffold_hard_symbols) ---
// CTTask<T> is declared in kyoshin/CTaskGameEff.hpp (via harness_catalog.hpp);
// specializations below emit the retail Move/Draw/dtor symbols.
// Test the ptmf hook at +0x3C / +0x48 and dispatch through __ptmf_scall if
// non-null (static_cast mirrors CTTask.hpp's inline body).
// CTTask<CUIErrMesWin>::~CTTask (us-802b7644) - empty body; MWCC emits the
// null check, CProcess base dtor call, and conditional operator delete.
template<>
CTTask<CUIErrMesWin>::~CTTask() {}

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
// func_802B48A0 (us-802b7310) - reset an error-message record, then hand the
// embedded sub-object to func_802B5148.
void func_802B48A0(CErrMesEntry* entry) {
    entry->field_0 = 0;
    entry->field_4 = 0;
    entry->field_8 = 0;
    func_802B5148(&entry->sub);
}

// func_802B48B8 (us-802b7328) - forward the record's sub-object to
// ErrWin_UpdateSub_515C, passing 1 if the record is marked active (byte 8) in state 2
// (word 4), else 0.
void func_802B48B8(CErrMesEntry* entry) {
    int flag = 0;
    if (entry->field_8 != 0 && entry->field_4 == 2) {
        flag = 1;
    }
    entry->sub.Win_UpdateSub(flag);
}
// ErrWin_RegEntryS1_48E4 (us-802b7354) - (re)register an error-message entry against
// `owner`: keep the record untouched when it is already registered for the
// same owner word; otherwise store the owner word, mark the record active and
// snapshot the battle-active bit. On a fresh registration dispatch 0x29 (or
// 0x24 when battle is not active) with the owner's +0x3E9C sub-object.
void ErrWin_RegEntryS1_48E4(CErrMesEntry* entry, CErrMesOwner* owner) {
    int flag;
    if (entry->field_4 == 1 && entry->field_0 == owner->field_0x3F10) {
        flag = 0;
    } else {
        entry->field_0 = owner->field_0x3F10;
        entry->field_4 = 1;
        entry->field_8 = (u8)((owner->field_0x3F00 >> 1) & 1);
        flag = 1;
    }
    if (flag != 0) {
        if (owner->field_0x3F00 & 0x2) {
            // Pass the embedded +0x3E9C sub-object address, or 0 when owner is
            // null. Expressed as default+override so MWCC emits the retail
            // conditional `addi` (no separate null materialization).
            u8* sub = reinterpret_cast<u8*>(owner);
            if (owner != 0) sub = &owner->field_0x3E9C;
            createBattleEffect__Q22cf13CfGameManagerFv(0x29, sub);
        } else {
            u8* sub = reinterpret_cast<u8*>(owner);
            if (owner != 0) sub = &owner->field_0x3E9C;
            createBattleEffect__Q22cf13CfGameManagerFv(0x24, sub);
        }
    }
}
// ErrWin_RegEntryS2_4968 (us-802b73d8) - register an error-message entry against
// `owner` in state 2 (mirror of ErrWin_RegEntryS1_48E4's state-1 logic). On a fresh
// registration, snapshot the battle-active bit and dispatch 0x27 (or 0x11
// when the actor's battle counter is below 4) with the owner's +0x3E9C
// sub-object.
void ErrWin_RegEntryS2_4968(CErrMesEntry* entry, CErrMesOwner* owner) {
    int flag;
    if (entry->field_4 == 2 && entry->field_0 == owner->field_0x3F10) {
        flag = 0;
    } else {
        entry->field_0 = owner->field_0x3F10;
        entry->field_4 = 2;
        entry->field_8 = (u8)((owner->field_0x3F00 >> 1) & 1);
        flag = 1;
    }
    if (flag != 0) {
        if (owner->field_0x3F00 & 0x2) {
            CErrMesActor15E4* src = reinterpret_cast<CErrMesActor15E4*>(
                MapFx_ResolveOwner(findObjectById(
                    reinterpret_cast<CErrMesObjView*>(owner)
                        ->objectParam.CObjectParam_getSelfObjectId())));
            // Materialise the battle-counter check as a 0/1 word (retail keeps
            // it in r0 and re-tests it) rather than fusing it into a branch.
            int cond;
            if (src != 0) {
                cond = src->field_0x15E4 >= 4;
            } else {
                cond = 0;
            }
            if (cond == 0) {
                u8* sub = reinterpret_cast<u8*>(owner);
                if (owner != 0) sub = &owner->field_0x3E9C;
                createBattleEffect__Q22cf13CfGameManagerFv(0x11, sub);
            } else {
                u8* sub = reinterpret_cast<u8*>(owner);
                if (owner != 0) sub = &owner->field_0x3E9C;
                createBattleEffect__Q22cf13CfGameManagerFv(0x27, sub);
            }
        }
    }
}
// ErrWin_RegEntryS3_4A68 (us-802b74d8) - register an error-message entry against
// `owner` in state 3 (mirror of ErrWin_RegEntryS1_48E4's state-1 logic). On a fresh
// registration, snapshot the battle-active bit; when battle is active dispatch
// 0x28 (or 0x12 when the actor's battle counter is below 4) with the owner's
// +0x3E9C sub-object, otherwise dispatch 0x25.
void ErrWin_RegEntryS3_4A68(CErrMesEntry* entry, CErrMesOwner* owner) {
    int flag;
    if (entry->field_4 == 3 && entry->field_0 == owner->field_0x3F10) {
        flag = 0;
    } else {
        entry->field_0 = owner->field_0x3F10;
        entry->field_4 = 3;
        entry->field_8 = (u8)((owner->field_0x3F00 >> 1) & 1);
        flag = 1;
    }
    if (flag != 0) {
        if (owner->field_0x3F00 & 0x2) {
            CErrMesActor15E4* src = reinterpret_cast<CErrMesActor15E4*>(
                MapFx_ResolveOwner(findObjectById(
                    reinterpret_cast<CErrMesObjView*>(owner)
                        ->objectParam.CObjectParam_getSelfObjectId())));
            // Materialise the battle-counter check as a 0/1 word (retail keeps
            // it in r0 and re-tests it) rather than fusing it into a branch.
            int cond;
            if (src != 0) {
                cond = src->field_0x15E4 >= 4;
            } else {
                cond = 0;
            }
            if (cond == 0) {
                u8* sub = reinterpret_cast<u8*>(owner);
                if (owner != 0) sub = &owner->field_0x3E9C;
                createBattleEffect__Q22cf13CfGameManagerFv(0x12, sub);
            } else {
                u8* sub = reinterpret_cast<u8*>(owner);
                if (owner != 0) sub = &owner->field_0x3E9C;
                createBattleEffect__Q22cf13CfGameManagerFv(0x28, sub);
            }
        } else {
            u8* sub = reinterpret_cast<u8*>(owner);
            if (owner != 0) sub = &owner->field_0x3E9C;
            createBattleEffect__Q22cf13CfGameManagerFv(0x25, sub);
        }
    }
}
