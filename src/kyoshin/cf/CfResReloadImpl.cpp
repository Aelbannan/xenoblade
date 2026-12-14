// Auto-scaffolded catalog TU for kyoshin/cf/CfResReloadImpl
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"  // CfObjectMove_setAnimModeArgs (owner decl)
#include "kyoshin/cf/object/CfObjectActor.hpp"  // CActorParam_getScale on the owning actor
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"  // real owner of parent+0x98 (vfunc64/vfunc88)
#include "kyoshin/cf/IResInfo.hpp"
// Canonical Tok_FormatStr declaration comes from IResInfo.hpp (ml::FixStr).
// The work buffer is the same 0x40-byte lexical token buffer.
//
//

#include "monolib/math/Random.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)

#include <string.h>


// Retail ctor symbol __ct__cf_CfResReloadImpl uses the legacy flattened
// mangling, which a real member ctor cannot reproduce (MWCC would emit
// __ct__Q22cf15CfResReloadImplF...); names starting with "__" are emitted
// verbatim, so the literal name is used (same as the CREvtObj precedent).
extern "C" CfResReloadImplPMF lbl_eu_80530FC0[4] = {
    &cf::CfResReloadImpl::runReloadDrive,
    &cf::CfResReloadImpl::advanceReload,
    &cf::CfResReloadImpl::tickReloadState,
    &cf::CfResReloadImpl::resetReloadIfFlagged,
};

cf::CfResReloadImpl::CfResReloadImpl(cf::CfObjectMove* parent) : CfResImpl(parent), field_1C(3), field_1E(0), field_1F(0) {
    field_08 = 0;
    memset(&field_14, 0, sizeof(field_14));
}

// vtable slot 0x14 - normalized (field_08 >= 3) test (was checkTypeIsValid)
int cf::CfResReloadImpl::ResObj_IsInUse_C860() const {
    const cf::CfResReloadImpl* reloadImpl = this;
    return reloadImpl->field_08 >= 3;
}

// Checks whether the current reload resource is in use: when the parent's
// +0x64 flag bit 2 is set, the timer has expired, the type field is 1 and the
// parent's +0x6C flag bit 5 is set, the lookup entry's +0x04 pointer must
// match the parent resource (+0x70) and the +0x40 vtable slot of the entry
// object must be nonzero. Otherwise returns the normalized (field_08 >= 3)
// flag computed by isReloadTypeOk's expression.
int cf::CfResReloadImpl::CfObjectMove_relaySubB0Slot14() const {
    const cf::CfResReloadImpl* reloadImpl = this;
    // Retail hoists the parent load above the LR spill (const reloadImpl), keeps it
    // in one register for both flag-word tests, then reloads it from reloadImpl
    // only after the lookup call.
    cf::CfResReloadParent* p = reloadImpl->parentView();
    if ((p->field_64 & 0x4) && reloadImpl->field_04 > 0.0f &&
        reloadImpl->field_08 == 1 && (p->field_6C & 0x20)) {
        cf::CfResLookupEntry* e = (cf::CfResLookupEntry*)CfRes_getEntryPtrCol0((s16)reloadImpl->field_0A);
        cf::CfResReloadParent* q = reloadImpl->parentView();
        if (e->field_04 == q->field_70) {
            // slot +0x40 takes the owning entry as r4 (same convention as
            // advanceReload's CfResEntry dispatches)
            if (e->field_2C->isInUse((ResInfoEntry*)e) != 0) {
                return 1;
            }
        }
    }
    return 3 <= reloadImpl->field_08;
}

// FULL_MATCH: vtable slot 6 - returns constant resource type identifier
int cf::CfResReloadImpl::ResObj_DefaultParam_C880() { return 12; }

// Computes a pseudo-random reload byte: calls the secondary-interface slot
// +0x34 with (this, 1), and when both that result and CfRes_getResFileSize are
// nonzero, stores the rounded file-size bucket ((h + 0xBCFFF) / 0xBC000) into
// field_1F. Returns the byte, or 1 when it is zero.
int cf::CfResReloadImpl::CfResObj_true68() {
    cf::CfResReloadImpl* reloadImpl = this;
    int v = reloadImpl->ResObj_GetWork_CCBC(1);
    if (reloadImpl->field_1F == 0 && v != 0) {
        unsigned int h = CfRes_getResFileSize(v);
        if (h != 0) {
            reloadImpl->field_1F = (u8)((h + 0xBCFFFu) / 774144u);
        }
    }
    u8 f = reloadImpl->field_1F;
    if (f == 0) {
        return 1;
    }
    return f;
}

// Getter for the 2-entry work-word array at +0x14 (index guarded to < 2;
// out-of-range reads return 0).
u32 cf::CfResReloadImpl::ResObj_GetWork_CCBC(int index) {
    cf::CfResReloadImpl* reloadImpl = this;
    if (index < 2) {
        return reloadImpl->field_14[index];
    }
    return 0;
}

// Resolves the current state's attribute id (field_0A) and, when valid,
// looks up the sound slot; if a live sound object exists, forwards arg3 to
// nw4r BasicSound::SetPlayerPriority. f1/f2 are passed through to
// CfSoundMan_PlayActorParam.
void cf::CfResReloadImpl::ResObj_NotifySound_C888(int arg2, int arg3, int priority, f32 f1, f32 f2) {
    cf::CfResReloadImpl* reloadImpl = this;
    s16 v = reloadImpl->field_0A;
    int id = -1;
    if (v < 0) {
        id = -1;
    } else {
        cf::CfResLookupEntry* e = (cf::CfResLookupEntry*)CfRes_getEntryPtrCol0(v);
        if (e->field_00 & 0x800) {
            id = e->field_32 + 5;
        }
    }
    if (id != -1) {
        cf::SoundSlotEntry* s =
            CfSoundMan_TouchSlotById((u16)CfSoundMan_PlayActorParam(id, arg2, reloadImpl->parentView()->field_74, f1, f2));
        if (s != 0 && priority != 0 && s->field_00 != 0) {
            s->field_00->SetPlayerPriority(priority);
        }
    }
}

// Resolves the current state's attribute id (field_0A) and, when valid,
// forwards it with two caller args to CfSoundMan_StopSlotByMode. Void return - retail
// sets up no return value at the epilogue.
void cf::CfResReloadImpl::CfResObj_noop58(int arg2, int arg3) {
    cf::CfResReloadImpl* reloadImpl = this;
    s16 v = reloadImpl->field_0A;
    int r = -1;
    if (v < 0) {
        r = -1;
    } else {
        cf::CfResLookupEntry* e = (cf::CfResLookupEntry*)CfRes_getEntryPtrCol0(v);
        if (e->field_00 & 0x800) {
            r = e->field_32 + 5;
        }
    }
    if (r != -1) {
        CfSoundMan_StopSlotByMode(r, arg2, arg3);
    }
}

// Same attribute-id resolution as stopReloadSound, forwarding the id with
// three caller args to CfSoundMan_PauseSlotByMode. Void return.
void cf::CfResReloadImpl::CfResObj_unk5C(int arg2, bool arg3, int arg4) {
    cf::CfResReloadImpl* reloadImpl = this;
    s16 v = reloadImpl->field_0A;
    int r = -1;
    if (v < 0) {
        r = -1;
    } else {
        cf::CfResLookupEntry* e = (cf::CfResLookupEntry*)CfRes_getEntryPtrCol0(v);
        if (e->field_00 & 0x800) {
            r = e->field_32 + 5;
        }
    }
    if (r != -1) {
        CfSoundMan_PauseSlotByMode(r, arg2, arg3, arg4);
    }
}

// Returns the attribute id (entry +0x32 + 5) for the current state index, or
// -1 when the index is invalid or the entry's +0x800 flag is clear. The
// redundant r = -1 on the invalid-index path and the trailing != -1 check
// are both present in retail.
// const-qualified reloadImpl: MWCC hoists the first member load (lha) above the
// LR-spill store (see MWCC_CASES "const on the reloadImpl parameter").
int cf::CfResReloadImpl::ResObj_PollActive_C950() const {
    const cf::CfResReloadImpl* reloadImpl = this;
    s16 v = reloadImpl->field_0A;
    int r = -1;
    if (v < 0) {
        r = -1;
    } else {
        cf::CfResLookupEntry* e = (cf::CfResLookupEntry*)CfRes_getEntryPtrCol0(v);
        if (e->field_00 & 0x800) {
            r = e->field_32 + 5;
        }
    }
    // Single-case switch: MWCC lowers it to cmpwi/beq before the
    // redundant-select elimination can fold the identity away.
    switch (r) {
    default:
        return r;
    case -1:
        return -1;
    }
}

// Iterates the two secondary-interface slots (+0x34 with 0 and 1); when a
// slot reports a live resource id, searches the device table via
// CfRes_findIdInRange and bumps the matching entry's +0x38/+0x3A counters (the
// +0x3A bump only when parent flag bit 0 is set).
void cf::CfResReloadImpl::CfResObj_noop10() {
    u8* inst = (u8*)CfRes_getInstanceField();
    if (inst == 0) {
        return;
    }
    for (int i = 0; i < 2; i++) {
        int v = ResObj_GetWork_CCBC(i);
        if (v != 0) {
            cf::DeviceSearchEntry* e = CfRes_findIdInRange(inst, (u32)v, 0x59, 0x61);
            if (e != 0) {
                e->field_38++;
                if (parentView()->field_6C & 1) {
                    e->field_3A++;
                }
            }
        }
    }
}

// Picks the reload lookup param (5/3/3/4) from a global flag and two parent
// flag words, then queries the table with the caller's arg2 forwarded as the
// middle parameter; sets parent flag bits 0x30 on success and returns whether
// the query succeeded (retail neg/or/srwi normalize reused for branch+return).
int cf::CfResReloadImpl::CfResObj_unk48(u32 arg2) {
    cf::CfResReloadImpl* reloadImpl = this;
    s16 v = reloadImpl->field_0A;
    int p = 5;
    if (gmPauseFlags & 0x20) {
        p = 3;
    } else if (reloadImpl->parentView()->field_68 & 0x04000000) {
        p = 3;
    } else if (reloadImpl->parentView()->field_64 & 0x10000) {
        p = 4;
    }
    int ret = CfRes_tryResolveType0(v, arg2, p);
    int ok = ret != 0;
    if (ok) {
        reloadImpl->parentView()->field_6C |= 0x30;
    }
    return ok;
}

// Picks the lookup param (5 or 3) from parent flag bit 26, queries the
// table with the caller's arg2 forwarded, sets parent flag bit 4 when the
// query succeeds, and returns whether it succeeded.
int cf::CfResReloadImpl::CfResObj_unk4C(int arg2) {
    cf::CfResReloadImpl* reloadImpl = this;
    s16 v = reloadImpl->field_0A;
    int p = 5;
    if (reloadImpl->parentView()->field_68 & 0x04000000) {
        p = 3;
    }
    int ret = CfRes_tryResolveType0(v, arg2, p);
    int ok = ret != 0;
    if (ok) {
        reloadImpl->parentView()->field_6C |= 0x10;
    }
    return ok;
}

// Reload driver: gated by the game-manager state flag, either decrements the
// reload counter or performs a full reload: dispatch the secondary-interface
// slot +0x34, query the resource instance table (findResEntry /
// CfRes_findLowEntryOrMark depending on parent flag bit 0x10000), install the found
// row's values into field_0C/field_0A, set parent flag bits 0x30 and dispatch
// the +0x10 vtable slot. A failed lookup can instead seed the 0x40 reload
// flag and run the effect helper. All parent accesses go through
// self->field_00 directly (retail reloads it at every site).
// All parent accesses go through self->field_00 directly (retail reloads it
// at every call boundary); the post-instance-check parent copy stays live in
// a register across the flag tests and the lookup-param selection.
void cf::CfResReloadImpl::runReloadDrive() {
    cf::CfResReloadImpl* self = this;
    reinterpret_cast<cf::CfObjectModel*>(self->field_00)->CfObjectModel_releaseModelList();
    CfModel_ReattachTrg((cf::CfObjectModel*)self->field_00);
    reinterpret_cast<cf::CfObjectModel*>(self->field_00)->CfObjectModel_releaseModelSub();
    self->parentView()->field_90 = 0;
    // Local introduced after the first clear: MWCC reuses this load for both
    // the field_94 store and the game-manager call (no reload before bl).
    cf::CfResReloadParent* mgr = self->parentView();
    mgr->field_94 = 0;
    if (cf::CfGameManager::getEffectFlagState() == 0) {
        return;
    }
    if (!(self->parentView()->field_68 & 0x00100000)) {
        return;
    }
    u32 f6c = self->parentView()->field_6C;
    if (f6c & 0x2) {
        // Retail reloads field_6C for the store instead of clearing the
        // cached copy.
        self->parentView()->field_6C = self->parentView()->field_6C & ~0x3u;
        return;
    }
    if (!(f6c & 0x1)) {
        return;
    }
    if (self->field_1C > 0) {
        self->field_1C--;
        return;
    }
    int v = self->ResObj_GetWork_CCBC(1);
    u8* inst = (u8*)CfRes_getInstanceField();
    if (inst == 0) {
        return;
    }
    cf::CfResReloadParent* pB = self->parentView();
    int altLoad = (pB->field_64 >> 16) & 1;
    if (altLoad == 0) {
        // Two independent SDA reads, both hoisted above the tests (retail
        // issues lwz r3/lwz r4 back to back). Empty then-branch keeps
        // MWCC's beq-next/b-exit pair.
        u32 chkA = gmGameFlags;
        u32 chkB = gmGameFlags;
        if (!((chkA & 0x02000000) | (chkA & 0x400)) && !(chkB & 0x40000)) {
            ;
        } else {
            return;
        }
    }
    int p = 5;
    if (gmPauseFlags & 0x20) {
        p = 3;
    } else if (pB->field_68 & 0x04000000) {
        p = 3;
    } else if (altLoad != 0) {
        p = 4;
    }
    int ret;
    if (altLoad != 0) {
        // retail hardcodes 4 here (li r4,0x4), overriding p
        ret = CfRes_tryDelegateLoad1(v, 4);
    } else {
        // retail passes p in r4 (no reload before the call)
        ret = CfRes_tryDelegateLoad0(v, p);
    }
    cf::ResReloadFindEntry* found = 0;
    if (ret != 0) {
        u32 spC;
        u32 sp8;
        if (self->parentView()->field_64 & 0x10000) {
            found = findResEntry(inst, v, &spC, &sp8);
        } else {
            found = CfRes_findLowEntryOrMark(inst, v, &spC, &sp8);
        }
        if (found != 0) {
            self->field_0C = (u16)spC;
            self->field_0A = (u16)sp8;
            self->parentView()->field_6C |= 0x30;
            self->field_08 = 1;
            self->CfResObj_noop10();
            found->field_0C = 0;
        }
    }
    if (found == 0) {
        if (cf::CfGameManager::isSceneLoading() == 0) {
            if (gmPauseFlags & 0x40) {
                if (self->parentView()->field_64 & 0x4) {
                    CfRes_getResFileSize((s32)v);
                    gmPauseFlags |= 0x40;
                }
            }
        }
    }
    if (evtTypeSlot7E(self->parentView()) != 0) {
        if (found == 0) {
            maybeNullThenFlag(1);
        }
    }
}

// Reload advance: dispatches the secondary-interface +0x28 slot when parent
// flag bit 1 is set or the entry's resource pointer no longer matches, then
// runs the reload machinery: in-use validation (+0x40 slot), game-manager
// flag gates, timer decrement, resource-object creation (slots +0x18/+0x1C),
// entry re-install (+0x28) and the object/sound cleanup tail. The `ok` bit
// (r29) is also reused for the +0x68 flag extracted near the end.
void cf::CfResReloadImpl::advanceReload() {
    cf::CfResReloadImpl* self = this;
    // retail signs the index (lha) when passing it straight through
    cf::CfResLookupEntry* entry = (cf::CfResLookupEntry*)CfRes_getEntryPtrCol0((s16)self->field_0A);
    int ok = 1;
    u32 f6c = self->parentView()->field_6C;
    if ((f6c & 0x2) != 0) {
        self->CfResObj_noop28();
        return;
    }
    if (entry->field_04 != self->parentView()->field_70) {
        self->CfResObj_noop28();
        CfRes_stub_63990();
        cf::CfObjectEff::notifyDetach_((cf::CfObjectModel*)self->field_00);
        return;
    }
    if ((f6c & 0x2) != 0) {  // redundant re-test, kept for byte-identity (cr1)
        self->CfResObj_noop28();
        return;
    }
    if (f6c & 0x20) {
        if (entry->field_2C->isInUse((ResInfoEntry*)entry) == 0) {
            ok = 0;
        }
    }
    cf::CfResReloadParent* parent = self->parentView();
    u32 f64 = parent->field_64;
    if (!(f64 & 0x10000)) {
        if (gmGameFlags & 0x09800000) {
            return;
        }
    }
    if (ok == 0) {
        return;
    }
    if (f64 & 0x4) {
        ok = 0;
        // retail keeps this pointer in r3 across these calls: it is `parent`
        // if evtTypeSlot7E was never called, else B4A24's return value.
        cf::CfGameManager* mgr = (cf::CfGameManager*)parent;
        if (gmPauseFlags & 0x10) {
            mgr = (cf::CfGameManager*)evtTypeSlot7E(parent);
            if (mgr == 0) {
                ok = 1;
            }
        }
        if (ok == 0 && self->field_04 > 0.0f) {
            if (mgr->isSceneReadyForInput() == 0) {
                return;
            }
            if (self->field_04 > 0.0f) {
                self->field_04 -= CfT_PlayRateGet();
                return;
            }
        }
        self->field_04 = 0.0f;
    }
    self->field_08++;
    mtl::MemManager::setMemInitFlag(false);
    if (self->parentView()->field_6C & 0x20) {
        if (self->parentView()->field_98 == 0) {
            u8* slot18 = entry->field_2C->lookupNameSlot0((ResInfoEntry*)entry);
            self->parentView()->field_90 = slot18;
            CScnItemModelNw4r* h = scnImN4BuildByIdx(gmScene, (nw4r::g3d::ResFileData*)self->parentView()->field_90, -1, 1, 0, 0x76);
            CfModel_InstallSub((cf::CfObjectModel*)self->field_00, (CScnItemModelNw4r*)h);
        }
    }
    if (self->parentView()->field_6C & 0x10) {
        if (self->parentView()->field_9C == 0) {
            // single object: retail has buf at sp+8 and the dead word at
            // sp+0x48; a real local word keeps the dead store alive and pins
            // the two stores' relative order (stb before stw)
            struct {
                u8 buf[0x40];
                u32 tail;
            } work;
            u8* wp = &work.buf[0];
            wp[0] = 0;
            work.tail = 0;
            Tok_FormatStr(reinterpret_cast<ml::FixStr<64>&>(wp), (u32)(uintptr_t)entry->field_04, 1, 0);
            u8* slot1C = entry->field_2C->lookupNameSlot1((ResInfoEntry*)entry);
            self->parentView()->field_94 = slot1C;
            // three-arg call: getD80Flag result lands in r3 like retail
            self->parentView()->field_9C =
                initMcaFile(CfRes_getScene(), self->parentView()->field_94, (const char*)work.buf);
        }
    }
    if (entry->field_2C->lookupNameSlot2cached((ResInfoEntry*)entry) != 0) {
        self->parentView()->field_6DC = entry;
        cf::CfResReloadParent* par = self->parentView();
        if (par->field_64 & 0x8) {
            par->field_6E0 = ((u32)entry->field_04 & 0x07FFFFFF) | 0x88000000;
        } else {
            par->field_6E0 = ((u32)entry->field_04 & 0x07FFFFFF) | 0x80000000;
        }
    }
    mtl::MemManager::setMemInitFlag(true);
    int ok2 = (self->parentView()->field_68 >> 20) & 1;
    if (ok2 != 0) {
        CfModel_SyncVisFlag((cf::CfObjectModel*)self->field_00, 0);
reinterpret_cast<cf::CfObject*>(self->field_00)->CfObject_syncModelRate(1.0f);
    }
    ((cf::CfObjectMove*)self->field_00)->initAnimTarget();
    // Both stores and the parent read pin retail's order:
    // stb 1e / lwz parent / sth 1c
    self->field_1E = 0;
    cf::CfResReloadParent* pv = self->parentView();
    self->field_1C = 0;
    if (!(pv->field_64 & 0x08000000)) {
        self->field_1E = 1;
    }
    if (gmGameFlags & 0x40000) {
        CfObjectMove_setRegionAttached(self->field_00, 0);
    } else if (self->parentView()->field_C4 != 0) {
        u8* slot30 = entry->field_2C->lookupNameSlot3((ResInfoEntry*)entry);
        if (slot30 != 0) {
            ColiNodeSetWord0Rebuild(&self->parentView()->field_60C, slot30);
        }
    }
    if (ok2 != 0) {
        self->parentView()->field_68 |= 0x00100000;
    }
    if (self->parentView()->field_64 & 0x8) {
        reinterpret_cast<cf::CfObjectMove*>(self->field_00)->setAnimModeArgs(self->parentView()->field_6C4, 0, -1, 1);
    }
    // x & -3 lowers to the retail wrap-mask rlwinm(0,31,29)
    self->parentView()->field_6C &= -3;
    if (self->parentView()->field_98 != 0) {
        reinterpret_cast<CScnItemModel*>(self->parentView()->field_98)->vfunc64(0);
    }
    if (self->parentView()->field_64 & 0x4) {
        cf::CfResReloadParent* p = self->parentView();
        cf::CfObjectEne* ene = static_cast<cf::CfObjectEne*>(reinterpret_cast<cf::CfObjectMove*>(p));
        if (ene->field_0x45ca & 0x6) {
            // retail performs no null check on field_98 here
            reinterpret_cast<CScnItemModel*>(p->field_98)->vfunc88(0);
            // fresh parent load: retail does not keep the pointer live
            // across the virtual call above
            ((cf::CfObjectMove*)self->field_00)->setMoveSpeedGated(2.0f);
        }
    }
    self->ResObj_Noop_CD64();
}

// Periodic reload tick: dispatches the +0x28 secondary-interface slot when
// the parent's +0x6C bit 1 is set, then - when the type field is nonzero -
// validates the enemy object state (via getEffOwner) and the parent flags,
// possibly stopping or advancing the reload. Ends by nudging the enemy flag
// word, restoring the player heal and bumping the type counter.
// Reload tick. Control flow mirrors retail: when the enemy object exists
// with flag bit 1 set, the parent +0x98 slot gates the tick (nonzero
// CONTINUES after clearing field_1C; zero stops). r5 is derived from parent
// +0x64 bit 27, upgraded by the +0xC4 sub-object's +0x0C bits 16/6.
void cf::CfResReloadImpl::tickReloadState() {
    cf::CfResReloadImpl* reloadImpl = this;
    if (reloadImpl->parentView()->field_6C & 0x2) {
        reloadImpl->CfResObj_noop28();
    }
    if (reloadImpl->field_08 == 0) {
        return;
    }
    cf::CfObjectEne* obj = getEffOwner__(reinterpret_cast<cf::CfObject*>(reloadImpl->field_00));
    if (obj != 0 && (obj->field_0x45ca & 0x2)) {
        if (reinterpret_cast<cf::CfObject*>(reloadImpl->field_00)->CfObject_checkTargetState() != 0) {
            reloadImpl->field_1C = 0;
        } else {
            return;
        }
    }
    // r5: parent +0x64 bit 27, forced to 1 when the +0xC4 sub-object's +0x0C
    // has bit 16 or bit 6 set.
    int skipReload = (reloadImpl->parentView()->field_64 >> 27) & 1;
    if (reloadImpl->parentView()->field_C4 != 0) {
        u32 f = reloadImpl->parentView()->field_C4->field_0C;
        if ((f & 0x10000) || (f & 0x40)) {
            skipReload = 1;
        }
    }
    if (obj != 0) {
        if (reloadImpl->parentView()->field_68 & 0x100000) {
            if (skipReload == 0) {
                // volatile read: retail re-loads 45CA before the clear (first load is
                // clobbered by the rlwinm.), so the CSE must be broken.
                if (!(*(volatile u16*)&obj->field_0x45ca & 0x6)) {
                    obj->field_0x45ca &= 0xFFFE;    // Set flag bit 0 unless the +0xC4 sub-object (+0x0C bit 1) or the object's
                    // own +0x3374 bit 15 suppresses it.
                    if (!(reloadImpl->parentView()->field_C4 != 0 &&
                          (reloadImpl->parentView()->field_C4->field_0C & 0x2))) {
                        if (!(obj->unk3374 & 0x10000)) {
                            obj->field_0x45ca |= 0x1;
                        }
                    }
                    // The +0xC4 sub-object's +0x4EC bit 1 clears the bit again.
                    if (reloadImpl->parentView()->field_C4 != 0 && (reloadImpl->parentView()->field_C4->field_4EC & 0x2)) {
                        obj->field_0x45ca &= 0xFFFE;
                    }
                    if (!(obj->field_0x45ca & 0x1)) {
                        u8 v = reloadImpl->field_1E;
                        reloadImpl->field_1E = (u8)(v - 1);
                        if ((s8)v <= 0) {
                            goto efe8;
                        }
                    }
                    ((cf::CfObjectMove*)reloadImpl->field_00)->resetMoveSpeed();
                    reinterpret_cast<cf::CfObject*>(reloadImpl->field_00)->CfObject_syncModelRate(0.999f);
                    return;
                efe8:
                    reloadImpl->field_1E = 0;
                    obj->field_0x45ca &= 0xFFFE;
                }
            }
        }
    }
    if (obj != 0) {
        obj->field_0x45ca &= 0xFFF9;
    }
    ((cf::CfObjectMove*)reloadImpl->field_00)->setMoveSpeedGated(20.0f);
    reloadImpl->field_08++;
}

void cf::CfResReloadImpl::ResObj_Noop_CD64() {
    u8* reloadImpl = (u8*)this;
if (!((cf::CObjectParam*)*(void**)reloadImpl)->CObjectParam_hasObjectName()) {
        void* r = ((cf::CfObjectModel*)*(void**)reloadImpl)->CfObjectModel_getModelName();
        ((cf::CObjectParam*)*(void**)reloadImpl)->CObjectParam_setObjectName((const char*)r);
    }
    if (*(void**)((u8*)*(void**)reloadImpl + 0x38))
((cf::CfObject*)*(void**)((u8*)*(void**)reloadImpl + 0x38))->CfObject_getPosTriple();
    if (*(void**)((u8*)*(void**)reloadImpl + 0x98)) {
        float v;
        if (((cf::CfObjectMove*)*(void**)reloadImpl)->CfObjectMove_hasActorScale()) {
            void* b = *(void**)reloadImpl;
            if (b) b = (u8*)b - 0x3e9c;
            v = ((cf::CfObjectActor*)b)->CActorParam_getScale();
        } else {
v = ((cf::CfObject*)*(void**)reloadImpl)->CfObject_getObjScale();
        }
        void* obj = *(void**)((u8*)*(void**)reloadImpl + 0x98);
        *(float*)((u8*)obj + 0x304) = v;
        *(float*)((u8*)obj + 0x308) = v;
        *(float*)((u8*)obj + 0x30c) = v;
    }
}

// Resets the parent flag bits 0x002773F3, restarts the reload counter, and
// clears the state index unless the counter was already zero.
void cf::CfResReloadImpl::CfResObj_noop28() {
    cf::CfResReloadImpl* reloadImpl = this;
    CfModel_ReleaseAll(reinterpret_cast<cf::CfObjectModel*>(reloadImpl->field_00));
    reloadImpl->parentView()->field_6C &= 0xFFD88C0C;  // clears 0x002773F3 flag bits
    reloadImpl->field_1C = 3;
    reloadImpl->field_08 = 0;
    cf::CfObjectEff::notifyDetach_((cf::CfObjectModel*)reloadImpl->field_00);
    if (reloadImpl->field_0C != 0) {
        reloadImpl->field_0C = 0;
        *(s16*)&reloadImpl->field_0A = -1;
    }
}

// EU-only helper: if the state index is valid, notify the parent's resource
// (+0x70) with that index, then dispatch the +0x28 slot of the secondary
// interface.
void cf::CfResReloadImpl::CfResObj_noop2C() {
    cf::CfResReloadImpl* reloadImpl = this;
    s16 v = reloadImpl->field_0A;
    if (v >= 0) {
        CfRes_tryReregisterSlot(v, reloadImpl->parentView()->field_70);
    }
    reloadImpl->CfResObj_noop28();
}

// Early-return unless the parent's +0x6C flag bit 1 (0x2) is set, then
// tail-call through the +0x10 secondary vtable slot +0x28.
void cf::CfResReloadImpl::resetReloadIfFlagged() {
    cf::CfResReloadImpl* reloadImpl = this;
    if (!(reloadImpl->parentView()->field_6C & 0x2)) {
        return;
    }
    reloadImpl->CfResObj_noop28();
}

// PMTF dispatch: u16 field_08 selects one of the 4 member pointers in
// lbl_eu_80530FC0; MWCC lowers the call to mulli/lis/addi + `bl __ptmf_scall`.
void cf::CfResReloadImpl::ResObj_DispatchState_CCE0() {
    cf::CfResReloadImpl* reloadImpl = this;
    u16 idx = reloadImpl->field_08;
    if (idx < 4) {
        (reloadImpl->*lbl_eu_80530FC0[idx])();
    }
}

// FULL_MATCH: vtable slot 23 - returns constant resource sub-type
int cf::CfResReloadImpl::ResObj_ZeroStubA_CD54() { return 1; }

void cf::CfResReloadImpl::ResObj_SetWork_CD68(int index, u32 value) {
    cf::CfResReloadImpl* reloadImpl = this;
    if (index < 2) {
        reloadImpl->field_14[index] = value;
    }
}

cf::CfResReloadImpl::~CfResReloadImpl() {}
