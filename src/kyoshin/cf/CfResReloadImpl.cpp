// Auto-scaffolded catalog TU for kyoshin/cf/CfResReloadImpl
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfResTag.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"  // CfObjectMove_setAnimModeArgs (owner decl)
#include "kyoshin/cf/object/CfObjectActor.hpp"  // CActorParam_getScale on the owning actor
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"  // parent+0x98 model (vfunc64/vfunc88)
#include "kyoshin/cf/CActParamAnimGame.hpp"  // parent+0xC4 anim target flags
#include "kyoshin/cfsys/CfObjectImpl.hpp"  // parent+0x38 driver impl  // parent+0xC4 anim target flags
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
CfResReloadImplPMF sCfResReloadImplStepTable[4] = {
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
    return field_08 >= 3;
}

// Checks whether the current reload resource is in use: when the parent's
// +0x64 flag bit 2 is set, the timer has expired, the type field is 1 and the
// parent's +0x6C flag bit 5 is set, the lookup entry's +0x04 pointer must
// match the parent resource (+0x70) and the +0x40 vtable slot of the entry
// object must be nonzero. Otherwise returns the normalized (field_08 >= 3)
// flag computed by isReloadTypeOk's expression.
int cf::CfResReloadImpl::CfObjectMove_relaySubB0Slot14() const {
    // Retail hoists the parent load above the LR spill, keeps it in one
    // register for both flag-word tests, then reloads it only after the
    // lookup call.
    cf::CfObjectMove* p = field_00;
    if ((p->unk64 & 0x4) && field_04 > 0.0f &&
        field_08 == 1 && (p->field_0x6C & 0x20)) {
        ResInfoEntry* e = CfRes_getEntryPtrCol0((s16)field_0A);
        cf::CfObjectMove* q = field_00;
        if (e->field_0x04 == q->mTarget70) {
            // slot +0x40 takes the owning entry as r4 (same convention as
            // advanceReload's CfResEntry dispatches)
            if (e->field_0x2C->isInUse(e) != 0) {
                return 1;
            }
        }
    }
    return 3 <= field_08;
}

// FULL_MATCH: vtable slot 6 - returns constant resource type identifier
int cf::CfResReloadImpl::ResObj_DefaultParam_C880() { return 12; }

// Computes a pseudo-random reload byte: calls the secondary-interface slot
// +0x34 with (this, 1), and when both that result and CfRes_getResFileSize are
// nonzero, stores the rounded file-size bucket ((h + 0xBCFFF) / 0xBC000) into
// field_1F. Returns the byte, or 1 when it is zero.
int cf::CfResReloadImpl::CfResObj_true68() {
    int v = ResObj_GetWork_CCBC(1);
    if (field_1F == 0 && v != 0) {
        unsigned int h = CfRes_getResFileSize(v);
        if (h != 0) {
            field_1F = (u8)((h + 0xBCFFFu) / 774144u);
        }
    }
    u8 f = field_1F;
    if (f == 0) {
        return 1;
    }
    return f;
}

// Getter for the 2-entry work-word array at +0x14 (index guarded to < 2;
// out-of-range reads return 0).
u32 cf::CfResReloadImpl::ResObj_GetWork_CCBC(int index) {
    if (index < 2) {
        return field_14[index];
    }
    return 0;
}

inline int cf::CfResReloadImpl::resolveReloadAttrId() const {
    s16 v = field_0A;
    int r = -1;
    if (v < 0) {
        return -1;
    } else {
        ResInfoEntry* e = CfRes_getEntryPtrCol0(v);
        if (e->field_0x00 & 0x800) {
            r = e->field_0x32 + 5;
        }
    }
    return r;
}

// Resolves the current state's attribute id (field_0A) and, when valid,
// looks up the sound slot; if a live sound object exists, forwards arg3 to
// nw4r BasicSound::SetPlayerPriority. f1/f2 are passed through to
// CfSoundMan_PlayActorParam.
void cf::CfResReloadImpl::ResObj_NotifySound_C888(int arg2, int arg3, int priority, f32 f1, f32 f2) {
    int id = resolveReloadAttrId();
    if (id != -1) {
        cf::SoundSlotEntry* s =
            CfSoundMan_TouchSlotById((u16)CfSoundMan_PlayActorParam(id, arg2, (u8*)field_00->field_0x74, f1, f2));
        if (s != 0 && priority != 0 && s->field_00 != 0) {
            s->field_00->SetPlayerPriority(priority);
        }
    }
}

// Resolves the current state's attribute id (field_0A) and, when valid,
// forwards it with two caller args to CfSoundMan_StopSlotByMode. Void return - retail
// sets up no return value at the epilogue.
void cf::CfResReloadImpl::CfResObj_noop58(int arg2, int arg3) {
    int r = resolveReloadAttrId();
    if (r != -1) {
        CfSoundMan_StopSlotByMode(r, arg2, arg3);
    }
}

// Same attribute-id resolution as stopReloadSound, forwarding the id with
// three caller args to CfSoundMan_PauseSlotByMode. Void return.
void cf::CfResReloadImpl::CfResObj_unk5C(int arg2, bool arg3, int arg4) {
    int r = resolveReloadAttrId();
    if (r != -1) {
        CfSoundMan_PauseSlotByMode(r, arg2, arg3, arg4);
    }
}

// Returns the attribute id (entry +0x32 + 5) for the current state index, or
// -1 when the index is invalid or the entry's +0x800 flag is clear.
int cf::CfResReloadImpl::ResObj_PollActive_C950() const {
    int r = resolveReloadAttrId();
    if (r != -1) {
        return r;
    }
    return -1;
}

// Iterates the two secondary-interface slots (+0x34 with 0 and 1); when a
// slot reports a live resource id, searches the device table via
// CfRes_findIdInRange and bumps the matching entry's +0x38/+0x3A counters (the
// +0x3A bump only when parent flag bit 0 is set).
void cf::CfResReloadImpl::CfResObj_noop10() {
    ResInfoTable* inst = CfRes_getInstanceField();
    if (inst == 0) {
        return;
    }
    for (int i = 0; i < 2; i++) {
        int v = ResObj_GetWork_CCBC(i);
        if (v != 0) {
            ResInfoEntry* e = inst->findIdInRange((u32)v, 0x59, 0x61);
            if (e != 0) {
                e->field_0x38++;
                if (field_00->field_0x6C & 1) {
                    e->field_0x3A++;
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
    s16 v = field_0A;
    int p = 5;
    if (gmPauseFlags & 0x20) {
        p = 3;
    } else if (field_00->mFlags68 & 0x04000000) {
        p = 3;
    } else if (field_00->unk64 & 0x10000) {
        p = 4;
    }
    int ret = CfRes_tryResolveType0(v, arg2, p);
    int ok = ret != 0;
    if (ok) {
        field_00->field_0x6C |= 0x30;
    }
    return ok;
}

// Picks the lookup param (5 or 3) from parent flag bit 26, queries the
// table with the caller's arg2 forwarded, sets parent flag bit 4 when the
// query succeeds, and returns whether it succeeded.
int cf::CfResReloadImpl::CfResObj_unk4C(int arg2) {
    s16 v = field_0A;
    int p = 5;
    if (field_00->mFlags68 & 0x04000000) {
        p = 3;
    }
    int ret = CfRes_tryResolveType0(v, arg2, p);
    int ok = ret != 0;
    if (ok) {
        field_00->field_0x6C |= 0x10;
    }
    return ok;
}

// Reload driver: gated by the game-manager state flag, either decrements the
// reload counter or performs a full reload: dispatch the secondary-interface
// slot +0x34, query the resource instance table (findResEntry /
// CfRes_findLowEntryOrMark depending on parent flag bit 0x10000), install the found
// row's values into field_0C/field_0A, set parent flag bits 0x30 and dispatch
// the +0x10 vtable slot. A failed lookup can instead seed the 0x40 reload
// flag and run the effect helper. The parent copy taken after the instance
// check stays live in a register across the flag tests and the lookup-param
// selection.
void cf::CfResReloadImpl::runReloadDrive() {
    field_00->CfObjectModel_releaseModelList();
    CfModel_ReattachTrg(field_00);
    field_00->CfObjectModel_releaseModelSub();
    field_00->field_0x90 = 0;
    field_00->field_0x94 = 0;
    if (cf::CfGameManager::getEffectFlagState() == 0) {
        return;
    }
    if (!(field_00->mFlags68 & 0x00100000)) {
        return;
    }
    // Const view: retail reloads field_0x6C for the store instead of reusing
    // the tested copy (a const load is never CSE'd with a plain one).
    const u32& f6c = field_00->field_0x6C;
    if (f6c & 0x2) {
        field_00->field_0x6C = field_00->field_0x6C & ~0x3u;
        return;
    }
    if (!(f6c & 0x1)) {
        return;
    }
    if (field_1C > 0) {
        field_1C--;
        return;
    }
    ResInfoEntry* found;
    int v = ResObj_GetWork_CCBC(1);
    ResInfoTable* inst = CfRes_getInstanceField();
    if (inst == 0) {
        return;
    }
    int altLoad;
    cf::CfObjectMove* pB = field_00;
    altLoad = (pB->unk64 >> 16) & 1;
    if (altLoad == 0) {
        // Two independent SDA reads, both hoisted above the tests (retail
        // issues lwz r3/lwz r4 back to back; the const view keeps them from
        // merging). Empty then-branch keeps MWCC's beq-next/b-exit pair.
        const u32& flags = gmGameFlags;
        u32 chkA = gmGameFlags;
        u32 chkB = flags;
        if (!((chkA & 0x02000000) | (chkA & 0x400)) && !(chkB & 0x40000)) {
            ;
        } else {
            return;
        }
    }
    int p = 5;
    if (gmPauseFlags & 0x20) {
        p = 3;
    } else if (pB->mFlags68 & 0x04000000) {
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
    found = 0;
    if (ret != 0) {
        u32 spC;
        u32 sp8;
        if (field_00->unk64 & 0x10000) {
            found = inst->findResEntry(v, &spC, &sp8);
        } else {
            found = inst->findLowEntryOrMark(v, &spC, &sp8);
        }
        if (found != 0) {
            field_0C = (u16)spC;
            field_0A = (u16)sp8;
            field_00->field_0x6C |= 0x30;
            field_08 = 1;
            CfResObj_noop10();
            found->field_0x0C = 0;
        }
    }
    if (found == 0) {
        if (cf::CfGameManager::isSceneLoading() == 0) {
            if (gmPauseFlags & 0x10) {
                if (field_00->unk64 & 0x4) {
                    CfRes_getResFileSize((s32)v);
                    gmPauseFlags |= 0x40;
                }
            }
        }
    }
    if (evtTypeSlot7E(field_00) != 0) {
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
    // retail signs the index (lha) when passing it straight through
    ResInfoEntry* entry = CfRes_getEntryPtrCol0((s16)field_0A);
    int ok = 1;
    u32 f6c = field_00->field_0x6C;
    if ((f6c & 0x2) != 0) {
        CfResObj_noop28();
        return;
    }
    if (entry->field_0x04 != field_00->mTarget70) {
        CfResObj_noop28();
        CfRes_stub_63990();
        cf::CfObjectEff::notifyDetach_(field_00);
        return;
    }
    if ((f6c & 0x2) != 0) {  // redundant re-test, kept for byte-identity (cr1)
        CfResObj_noop28();
        return;
    }
    if (f6c & 0x20) {
        if (entry->field_0x2C->isInUse(entry) == 0) {
            ok = 0;
        }
    }
    cf::CfObjectMove* parent = field_00;
    u32 f64 = parent->unk64;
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
        if (gmPauseFlags & 0x10) {
            if (evtTypeSlot7E(field_00) == 0) {
                ok = 1;
            }
        }
        if (ok == 0 && field_04 > 0.0f) {
            if (cf::CfGameManager::isSceneReadyForInput() == 0) {
                return;
            }
            if (field_04 > 0.0f) {
                field_04 -= CfT_PlayRateGet();
                return;
            }
        }
        field_04 = 0.0f;
    }
    field_08++;
    mtl::MemManager::setMemInitFlag(false);
    if (field_00->field_0x6C & 0x20) {
        if (field_00->mSubObj98 == 0) {
            u8* slot18 = entry->field_0x2C->lookupNameSlot0(entry);
            field_00->field_0x90 = slot18;
            CScnItemModelNw4r* h = scnImN4BuildByIdx(gmScene, (nw4r::g3d::ResFileData*)field_00->field_0x90, -1, 1, 0, 0x76);
            field_00->installSub(h);
        }
    }
    if (field_00->field_0x6C & 0x10) {
        if (field_00->field_0x9C == 0) {
            ml::FixStr<64> name;
            Tok_FormatStr(name, entry->field_0x04, 1, 0);
            u8* slot1C = entry->field_0x2C->lookupNameSlot1(entry);
            field_00->mMcaRes94 = slot1C;
            // three-arg call: getD80Flag result lands in r3 like retail
            field_00->field_0x9C =
                initMcaFile(CfRes_getScene(), field_00->mMcaRes94, name.c_str());
        }
    }
    if (entry->field_0x2C->lookupNameSlot2cached(entry) != 0) {
        field_00->mField6DC = entry;
        cf::CfObjectMove* par = field_00;
        if (par->unk64 & 0x8) {
            par->mField6E0 = (entry->field_0x04 & 0x07FFFFFF) | 0x88000000;
        } else {
            par->mField6E0 = (entry->field_0x04 & 0x07FFFFFF) | 0x80000000;
        }
    }
    mtl::MemManager::setMemInitFlag(true);
    int ok2 = (field_00->mFlags68 >> 20) & 1;
    if (ok2 != 0) {
        field_00->syncVisFlag(0);
field_00->CfObject_syncModelRate(1.0f);
    }
    field_00->initAnimTarget();
    // Both stores and the parent read pin retail's order:
    // stb 1e / lwz parent / sth 1c
    field_1E = 0;
    cf::CfObjectMove* pv = field_00;
    field_1C = 0;
    if (!(pv->unk64 & 0x08000000)) {
        field_1E = 1;
    }
    if (gmGameFlags & 0x40000) {
        CfObjectMove_setRegionAttached(field_00, 0);
    } else if (field_00->mTarget[0] != 0) {
        u8* slot30 = entry->field_0x2C->lookupNameSlot3(entry);
        if (slot30 != 0) {
            field_00->mColi.SetTarget((CColiProcTarget*)slot30);
        }
    }
    if (ok2 != 0) {
        field_00->mFlags68 |= 0x00100000;
    }
    if (field_00->unk64 & 0x8) {
        field_00->setAnimModeArgs(field_00->mField6C4, 0, -1, 1);
    }
    // x & -3 lowers to the retail wrap-mask rlwinm(0,31,29)
    field_00->field_0x6C &= -3;
    if (field_00->mSubObj98 != 0) {
        field_00->mSubObj98->vfunc64(0);
    }
    if (field_00->unk64 & 0x4) {
        cf::CfObjectMove* p = field_00;
        cf::CfObjectEne* ene = static_cast<cf::CfObjectEne*>(p);
        if (ene->field_0x45ca & 0x6) {
            // retail performs no null check on field_98 here
            p->mSubObj98->vfunc88(0);
            // fresh parent load: retail does not keep the pointer live
            // across the virtual call above
            field_00->setMoveSpeedGated(2.0f);
        }
    }
    ResObj_Noop_CD64();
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
    if (field_00->field_0x6C & 0x2) {
        CfResObj_noop28();
    }
    if (field_08 == 0) {
        return;
    }
    cf::CfObjectEne* obj = getEffOwner__(field_00);
    if (obj != 0 && (obj->field_0x45ca & 0x2)) {
        if (field_00->CfObject_checkTargetState() != 0) {
            field_1C = 0;
        } else {
            return;
        }
    }
    // r5: parent +0x64 bit 27, forced to 1 when the +0xC4 sub-object's +0x0C
    // has bit 16 or bit 6 set.
    int skipReload = (field_00->unk64 >> 27) & 1;
    if (field_00->mTarget[0] != 0) {
        u32 f = field_00->mTarget[0]->field0C;
        if ((f & 0x10000) || (f & 0x40)) {
            skipReload = 1;
        }
    }
    if (obj != 0) {
        if (field_00->mFlags68 & 0x100000) {
            if (skipReload == 0) {
                // volatile read: retail re-loads 45CA before the clear (first load is
                // clobbered by the rlwinm.), so the CSE must be broken.
                if (!(*(volatile u16*)&obj->field_0x45ca & 0x6)) {
                    obj->field_0x45ca &= 0xFFFE;    // Set flag bit 0 unless the +0xC4 sub-object (+0x0C bit 1) or the object's
                    // own +0x3374 bit 15 suppresses it.
                    if (!(field_00->mTarget[0] != 0 &&
                          (field_00->mTarget[0]->field0C & 0x2))) {
                        if (!(obj->unk3374 & 0x10000)) {
                            obj->field_0x45ca |= 0x1;
                        }
                    }
                    // The +0xC4 sub-object's +0x4EC bit 1 clears the bit again.
                    if (field_00->mTarget[0] != 0 && (field_00->mTarget[0]->field4EC & 0x2)) {
                        obj->field_0x45ca &= 0xFFFE;
                    }
                    if (!(obj->field_0x45ca & 0x1)) {
                        u8 v = field_1E;
                        field_1E = (u8)(v - 1);
                        if ((s8)v <= 0) {
                            goto efe8;
                        }
                    }
                    field_00->resetMoveSpeed();
                    field_00->CfObject_syncModelRate(0.999f);
                    return;
                efe8:
                    field_1E = 0;
                    obj->field_0x45ca &= 0xFFFE;
                }
            }
        }
    }
    if (obj != 0) {
        obj->field_0x45ca &= 0xFFF9;
    }
    field_00->setMoveSpeedGated(20.0f);
    field_08++;
}

void cf::CfResReloadImpl::ResObj_Noop_CD64() {
    if (!field_00->CObjectParam_hasObjectName()) {
        field_00->CObjectParam_setObjectName((const char*)field_00->CfObjectModel_getModelName());
    }
    if (field_00->mSubObj38) {
        field_00->mSubObj38->pushEventId();
    }
    if (field_00->mSubObj98) {
        float v;
        if (field_00->CfObjectMove_hasActorScale()) {
            v = static_cast<cf::CfObjectActor*>(field_00)->CActorParam_getScale();
        } else {
            v = field_00->CfObject_getObjScale();
        }
        CScnItemModelNw4r* model = field_00->mSubObj98;
        model->mScale.x = v;
        model->mScale.y = v;
        model->mScale.z = v;
    }
}

// Resets the parent flag bits 0x002773F3, restarts the reload counter, and
// clears the state index unless the counter was already zero.
void cf::CfResReloadImpl::CfResObj_noop28() {
    CfModel_ReleaseAll(field_00);
    field_00->field_0x6C &= 0xFFD88C0C;  // clears 0x002773F3 flag bits
    field_1C = 3;
    field_08 = 0;
    cf::CfObjectEff::notifyDetach_(field_00);
    if (field_0C != 0) {
        field_0C = 0;
        field_0A = -1;
    }
}

// EU-only helper: if the state index is valid, notify the parent's resource
// (+0x70) with that index, then dispatch the +0x28 slot of the secondary
// interface.
void cf::CfResReloadImpl::CfResObj_noop2C() {
    s16 v = field_0A;
    if (v >= 0) {
        CfRes_tryReregisterSlot(v, (u8*)field_00->mTarget70);
    }
    CfResObj_noop28();
}

// Early-return unless the parent's +0x6C flag bit 1 (0x2) is set, then
// tail-call through the +0x10 secondary vtable slot +0x28.
void cf::CfResReloadImpl::resetReloadIfFlagged() {
    if (!(field_00->field_0x6C & 0x2)) {
        return;
    }
    CfResObj_noop28();
}

// PMTF dispatch: u16 field_08 selects one of the 4 member pointers in
// sCfResReloadImplStepTable; MWCC lowers the call to mulli/lis/addi + `bl __ptmf_scall`.
void cf::CfResReloadImpl::ResObj_DispatchState_CCE0() {
    u16 idx = field_08;
    if (idx < 4) {
        (this->*sCfResReloadImplStepTable[idx])();
    }
}

// FULL_MATCH: vtable slot 23 - returns constant resource sub-type
int cf::CfResReloadImpl::ResObj_ZeroStubA_CD54() { return 1; }

void cf::CfResReloadImpl::ResObj_SetWork_CD68(int index, u32 value) {
    if (index < 2) {
        field_14[index] = value;
    }
}

cf::CfResReloadImpl::~CfResReloadImpl() {}
