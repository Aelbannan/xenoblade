// cf::CfObjectSelectorObj: target selector units and the selector singleton
// (two candidate lists + primary/secondary units).

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "monolib/util/reslist.hpp"
#include <nw4r/math.h>
#include "monolib/util/MemManager.hpp"
class CScn;

extern f32 lbl_eu_80661DB0;

// Retail keeps these in split1.s (.sbss 0x80663F10/0x80663F14); declare
// extern so this TU emits no local storage.
extern f32 lbl_eu_80663F10;
extern cf::CfObjectSelectorData* lbl_eu_80663F14;

// Enum-list scan helpers defined in CfObjectEnumList.cpp.
extern "C" {
void sortEntriesByScreenX(cf::CfObjEnumList* list);
u32 findNextCleanObjectId(cf::CfObjEnumList* list, int index);
u32 findPrevCleanObjectId(cf::CfObjEnumList* list, int index);
// testActorStatus / findObjectById / findFirstCleanObjectId come from the
// kyoshin headers already on the include chain.
}

// Player aux block whose radius widens the distance threshold.
struct SelActorAuxView {
    u8 _pad_00[0x63C];
    f32 radius;
};

cf::CfObjectSelectorObj::~CfObjectSelectorObj() {}

void cf::CfObjectSelectorData::setFloatPair(float val) {
    mPrimary.mRange = val;
    mSecondary.mRange = val;
}

unsigned long cf::CfObjectSelectorData::testFlagBit10() {
    return (mFlags >> 10) & 1;
}

void cf::CfObjectSelectorData::setTargetFlag04() {
    mActive->mFlags |= 4;
}

void cf::CfObjectSelectorData::setTargetFlag08() {
    mActive->mFlags |= 8;
}

void cf::CfObjectSelectorData::setRequestParams(unsigned int a, unsigned int b, unsigned int c) {
    mReqType = a;
    mReqFilter = b;
    mReqSeed = c;
    mPrimary.mEnumType = a;
    mPrimary.mEnumFilter = b;
}

cf::CfObjectSelectorData* Selector_GetInstance() {
    return lbl_eu_80663F14;
}

// Common selector-request sequence: make the primary unit active (mFlags low
// byte = 2), arm it with the owner as range origin, run it, report a result.
bool cf::CfObjectSelectorData::issueRequest(unsigned int a, unsigned int b, unsigned int c) {
    u32 sel = mFlags & 0xFFFFFF00;
    mActive = &mPrimary;
    mFlags = sel | 2;
    mPrimary.setRequest(mOwner, a, b, c);
    mPrimary.runRequest();
    return mPrimary.mResult != 0;
}

// Re-issues the current filter values (mReqType/mReqFilter/mReqSeed).
bool cf::CfObjectSelectorData::reissueRequest() {
    u32 sel = mFlags & 0xFFFFFF00;
    mActive = &mPrimary;
    mFlags = sel | 2;
    mPrimary.setRequest(mOwner, mReqType, mReqFilter, mReqSeed);
    mPrimary.runRequest();
    return mPrimary.mResult != 0;
}

u32 cf::CfObjectSelectorData::fetchResult() {
    u32 zero = 0;
    if (mPrimary.mResult == 0) return zero;

    u32 sel = mFlags;
    // Keep only the low byte of mFlags, set bit0, then clear bits 8-11.
    mFlags = ((sel & 0xFFFFFF00) | 1) & ~0xF00;
    mActive = reinterpret_cast<cf::CfObjectSelectorObj*>(zero);
    if ((mSecondary.mFlags & 1) != 0) {
        mSecondary.mFlags = zero;
        mSecondary.mResult = zero;
        mSecondary.mList.mObjList.mCount = zero;
        mSecondary.mList.mObjInfoCount = zero;
    }

    u32 result;
    if (!(mPrimary.mFlags & 1)) {
        result = 0;
    } else {
        result = mPrimary.mResult;
        mPrimary.mFlags = 0;
        mPrimary.mResult = 0;
        mPrimary.mList.mObjList.mCount = 0;
        mPrimary.mList.mObjInfoCount = 0;
    }
    return result;
}

// Stores the new third filter into mReqSeed before re-issuing the request.
bool cf::CfObjectSelectorData::updateFilter(unsigned int c) {
    setRequestParams(mReqType, mReqFilter, c);
    mFlags = (mFlags & 0xFFFFFF00) | 2;
    mActive = &mPrimary;
    mPrimary.setRequest(mOwner, mReqType, mReqFilter, mReqSeed);
    mPrimary.runRequest();
    return mPrimary.mResult != 0;
}

// ---------------------------------------------------------------------
// CfObjectSelectorObj::runRequest (selector request worker).
// Rebuilds the inner enum list for the pending request, then optionally
// applies the distance/cone filter pass (mEnumFilter bit 0x4000), and finally
// resolves the requested object id via the projected rebuild + search
// helpers.  Result lands in mResult; status bits land in mFlags.
// ---------------------------------------------------------------------
void cf::CfObjectSelectorObj::runRequest() {
    if (!(mFlags & 1)) {
        return;
    }
    mList.startEnumObjects(mEnumType, mEnumFilter);
    if (0.0f != mRange) {
        ml::CVec3* spot = mSource->CfObject_getPosVector();
        mList.filterInRange(spot, 0, mRange);
    }

    if (mEnumFilter & 0x4000) {
        // Distance / facing-cone filter pass over the enumerated entries.
        nw4r::math::VEC3 delta;
        nw4r::math::VEC3 d;
        const f32 twoPi = ml::tau;
        nw4r::math::VEC3* dp = &d;
        const f32 pi = ml::pi;
        nw4r::math::VEC3* deltap = &delta;
        for (u32 i = 0; i < mList.mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* info = mList.getEntryAt(i);
            if (static_cast<cf::CfObject*>(info->object)->unk64 & 4) {
                continue;
            }
            // Stale-distance entries are re-marked before the cone test.
            if (info->field_14 > mConeRange) {
                info->field_18 |= 0x70;
            }
            if (static_cast<cf::CfObject*>(info->object)->unk64 & 0x100) {
                continue;
            }
            f32 range = mConeRange; // distance threshold (+ aux radius)
            SelActorAuxView* aux =
                reinterpret_cast<SelActorAuxView*>(func_800BBC0C(info->object));
            if (aux != NULL) {
                range += aux->radius;
            }
            // Player position (CfObjectMove base, slot 0xAC) and
            // facing angle (owner slot 0x5B4).
            const nw4r::math::VEC3* playerPos =
                reinterpret_cast<const nw4r::math::VEC3*>(
                    mOwner->CfObject_getPosVector());
            f32 facing = mOwner->CfObject_getMoveHeadAngle();
            f32 cone = mConeAngle; // half-angle

            nw4r::math::VEC3* pos = reinterpret_cast<nw4r::math::VEC3*>(
                static_cast<cf::CfObject*>(info->object)->CfObject_getPosVector());
            nw4r::math::VEC3Sub(deltap, pos, playerPos);
            d.x = deltap->x;
            d.y = deltap->y;
            d.z = deltap->z;
            f32 dist = PSVECMag((const Vec*)dp);
            f32 ang = 0.024543693f * nw4r::math::Atan2FIdx(d.x, d.z) - facing;
            while (pi <= ang) {
                ang -= twoPi;
            }
            while (ang < -pi) {
                ang += twoPi;
            }
            bool hit = range >= dist && -(cone * 0.5f) <= ang &&
                       ang <= cone * 0.5f;
            if (!hit) {
                info->field_18 |= 0x70;
            }
        }
        mList.removeMarked();
    }

    mList.filterOnScreen(mScene, 1);
    if (mResult == 0) {
        ml::CVec3* spot = mSource->CfObject_getPosVector();
        mList.sortEntriesByDistance(spot);
        u32 got =
            (u32)findFirstCleanObjectId(&mList);
        mResult = got;
        mFlags &= ~0x30000000u;
        if (got == 0) {
            mFlags |= 0x10;
        }
    } else {
        sortEntriesByScreenX(&mList);
        // Find the current result entry's index in the rebuilt list.
        u32 idx = 0;
        do {
            if (mList.getObjectIdAt(idx) == mResult) {
                break;
            }
            idx++;
        } while (idx < mList.mObjList.mCount);
        if (idx == mList.mObjList.mCount) {
            mResult = 0;
            mFlags |= 0x10;
            return;
        }
        // Navigation flags pick the neighbour-scan direction.
        u32 flags = mFlags;
        if (!(flags & 0x20) && !(flags & 0x40)) {
            if (flags & 4) {
                mResult = findNextCleanObjectId(&mList, idx);
            } else if (flags & 8) {
                mResult = findPrevCleanObjectId(&mList, idx);
            }
        }
        mFlags &= ~0x30000000u;
    }
}

// ---------------------------------------------------------------------
// CfObjectSelectorData::reinitState (retail 0x800FE934, size 0xAC).
// Re-initialises the selector state when the singleton exists.
// ---------------------------------------------------------------------
void cf::CfObjectSelectorData::reinitState(cf::CfObjectActor* owner, CScn* scene) {
    if (lbl_eu_80663F14 == NULL) return;

    u32 zero = 0;
    u32 v608C = 0x80000004;
    u32 v6094 = 0x4002;
    mPrimary.mResult = zero;
    mPrimary.mEnumType = zero;
    mPrimary.mEnumFilter = zero;
    mPrimary.mScene = scene;
    mPrimary.mRange = 0.0f;
    mPrimary.mFlags = zero;
    mSecondary.mResult = zero;
    mSecondary.mEnumType = zero;
    mSecondary.mEnumFilter = zero;
    mSecondary.mScene = scene;
    mSecondary.mRange = 0.0f;
    mSecondary.mFlags = zero;
    mPrimary.mConeRange = lbl_eu_80661DB0;
    mSecondary.mConeRange = lbl_eu_80661DB0;
    mPrimary.mConeAngle = lbl_eu_80663F10;
    mSecondary.mConeAngle = lbl_eu_80663F10;
    mPrimary.mOwner = owner;
    mSecondary.mOwner = owner;
    mScene = scene;
    mActive = NULL;
    mOwner = owner;
    mPrevCount = zero;
    mFlags = mPrevCount | 1;
    mReqType = v608C;
    mReqFilter = v6094;
    mReqSeed = zero;
    mPrimary.mEnumType = v608C;
    mPrimary.mEnumFilter = v6094;
}

// ---------------------------------------------------------------------
// CfObjectSelectorObj::create (retail 0x800FE634, size 0xD0).
// Singleton factory: allocate the 0xC188 selector block from MEM2; its ctor
// builds the two candidate lists and both selector units.
// ---------------------------------------------------------------------
void cf::CfObjectSelectorObj::create() {
    if (lbl_eu_80663F14 == NULL) {
        lbl_eu_80663F14 = new (mtl::MemManager::getHandleMEM2()) cf::CfObjectSelectorData;
    }
}

// ---------------------------------------------------------------------
// CfObjectSelectorObj::destroy (retail 0x800FE704, size 0x230).
// Singleton destroy: deleting destructor of the data block (four member
// destructors inlined) then clear the singleton pointer.
// ---------------------------------------------------------------------
void cf::CfObjectSelectorObj::destroy() {
    cf::CfObjectSelectorData* obj = lbl_eu_80663F14;
    if (obj != NULL) {
        // Fully implicit destructor chain: delete expands to the two leading
        // obj guards (skip-to-clear), the four generated member teardowns,
        // then __dl__FPv.
        delete obj;
        lbl_eu_80663F14 = NULL;
    }
}

// ---------------------------------------------------------------------
// CfObjectSelectorData::resetState (retail 0x800FE9E0, size 0x20C).
// Non-deleting reset: re-initialise the scalar state and clear the four
// resource lists (walk + free + reset capacity) when the singleton exists.
// ---------------------------------------------------------------------
void cf::CfObjectSelectorData::resetState() {
    if (lbl_eu_80663F14 != NULL) {
        mPrimary.reset();
        mSecondary.reset();
        mList1.destroyList();
        mList2.destroyList();
        u32 zero = 0;
        mActive = (cf::CfObjectSelectorObj*)zero;
        mOwner = (cf::CfObjectActor*)zero;
        // Store-forwarding of mOwner is what yields retail's ori r0,r4,1.
        mFlags = (u32)mOwner | 1;
    }
}

// ---------------------------------------------------------------------
// CfObjectSelectorData::setActive (retail 0x800FF348, size 0xB0).
// Toggles the 0x40 "selected" bits on both selector-target states and the
// 0x100 "active" bit, but only when the request direction matches the
// current activation state.
// ---------------------------------------------------------------------
void cf::CfObjectSelectorData::setActive(u32 active) {
    // Proceed only when the request direction differs from the active state.
    u32 flag = mFlags & 0x100;
    // Redundant-looking nested guards are preserved because MWCC keeps the
    // inner checks as separate compares (no cross-block folding).
    if (flag || active == 0) {
        if (flag == 0) return;
        if (active != 0) return;
    }
    if (active != 0) {
        mPrimary.mFlags |= 0x40;
    } else {
        mPrimary.mFlags &= ~0x40;
    }
    if (active != 0) {
        mSecondary.mFlags |= 0x40;
    } else {
        mSecondary.mFlags &= ~0x40;
    }
    if (active == 0) {
        mFlags &= ~0x100;
    } else {
        mFlags |= 0x100;
    }
}

// ---------------------------------------------------------------------
// CfObjectSelectorData::frameUpdate: per-frame selector update. Refreshes both inner request
// lists, honours pending clear flags on the 0xC174 / 0x9108 state words,
// then rebuilds the candidate list (mList2) and either confirms the
// current selection, scans for it, or resets the singleton's primary
// request when no valid candidate survives.
// ---------------------------------------------------------------------

// Result of owner+0x3E9C slot 0x110: carries a cached distance at +0x14.
struct SelAuxInfo {
    u8 _pad00[0x14];
    f32 dist; // 0x14
};

void cf::CfObjectSelectorData::frameUpdate() {
    // Early guards: owner pointer only lives in a scratch register here.
    cf::CfObjectActor* probe = mOwner;
    if (probe == NULL || probe->mSubObj38 == NULL) return;

    mPrimary.runRequest();
    mSecondary.runRequest();

    // Pending-clear flag A: bit 29 of 0xC180 gates the 0xC174 clear word.
    if (mFlags & 0x4) {
        u32 v = mSecondary.mFlags; // abs 0xC174
        if ((v & 0x10) && (v & 1)) {
            mSecondary.mFlags = 0;
            mSecondary.mResult = 0;
            mSecondary.mList.mObjList.mCount = 0;
            mSecondary.mList.mObjInfoCount = 0;
        }
        mFlags = (mFlags & 0xFFFFFF00) | 2;
    }
    // Pending-clear flag B: bit 30 of 0xC180 gates the 0x9108 clear word.
    if (mFlags & 0x2) {
        u32 v = mPrimary.mFlags; // abs 0x9108
        if ((v & 0x10) && (v & 1)) {
            mPrimary.mFlags = 0;
            mPrimary.mResult = 0;
            mPrimary.mList.mObjList.mCount = 0;
            mPrimary.mList.mObjInfoCount = 0;
        }
        mFlags = ((mFlags & 0xFFFFFF00) | 1) & 0xFFFFF0FF;
    }

    {
        cf::CfObjectActor* owner = mOwner;
        u32 token = *(u32*)static_cast<cf::CObjectState*>(owner->cf::CActorState::unk4)->getStateData();
        if (testActorStatus(reinterpret_cast<void*>(owner), &token, 3) == 0) {
            goto l_ff100;
        }
    }

    {
        cf::CfObjectSelectorData* sel = lbl_eu_80663F14;
        cf::CfObject* obj = static_cast<cf::CfObject*>(
            findObjectById((int)sel->mPrimary.mResult));
        u32 f180 = mFlags;
        if ((f180 & 0x400) || (f180 & 0x100) ||
            (obj != NULL && (obj->unk64 & 0x4))) {
            goto l_ff0dc;
        }

        mList1.startEnumObjects(0xB00, 0x8802);
        mList2.startEnumObjects(0x1000, 2);
        ml::CVec3* pos = mOwner->CfObject_getPosVector();
        f32 facing = mOwner->CfObject_getMoveHeadAngle();
        mList1.rebuildByDistanceCone(pos, 0, lbl_eu_80661DB0, lbl_eu_80663F10, facing);
        pos = mOwner->CfObject_getPosVector();
        mList2.filterInRange(pos, 0, lbl_eu_80661DB0);
        mList1.appendEnumEntries(&mList2);
        pos = mOwner->CfObject_getPosVector();
        mList1.sortEntriesByDistance(pos);

        if (mList1.mObjList.mCount == 0) goto l_ff090;

        if (mOwner->mSubObj38->hasAnyFlags(2) == 0)
            goto l_fee90;
        SelAuxInfo* aux = static_cast<SelAuxInfo*>(mOwner->CfObject_getCurrentTarget());
        if (aux->dist > 0.01f) goto l_fee90;
        if (mPrevCount == mList2.mObjList.mCount) goto l_ffeff4;
        goto l_fee90;
    }

l_fee90:
    // Current selection lost or invalid.
    {
        u32 fl = static_cast<cf::CfObject*>(
            findObjectById(mList1.getObjectIdAt(0)))->unk64;
        if ((fl & (0x8 | 0x100 | 0x4000)) || (fl & 0x8000)) {
            // Tear down pending request state on the singleton.
            cf::CfObjectSelectorData* s = lbl_eu_80663F14;
            if (s->mPrimary.mResult != 0) {
                u32 c = s->mFlags;
                s->mFlags = ((c & 0xFFFFFF00) | 1) & 0xFFFFF0FF;
                s->mActive = NULL;
                u32 v = s->mSecondary.mFlags;
                if (v & 1) {
                    s->mSecondary.mFlags = 0;
                    s->mSecondary.mResult = 0;
                    s->mSecondary.mList.mObjList.mCount = 0;
                    s->mSecondary.mList.mObjInfoCount = 0;
                }
                if (s->mPrimary.mFlags & 1) {
                    s->mPrimary.mFlags = 0;
                    s->mPrimary.mResult = 0;
                    s->mPrimary.mList.mObjList.mCount = 0;
                    s->mPrimary.mList.mObjInfoCount = 0;
                }
            }
            // Reissue a fresh request on the primary inner list.
            u32 cur = mList1.getObjectIdAt(0);
            s->mFlags = (s->mFlags & 0xFFFFFF00) | 2;
            s->mActive = &s->mPrimary;
            s->mPrimary.setRequest(s->mOwner, 0x80000004, 0x4002, cur);
            s->mPrimary.runRequest();
            mOwner->mSubObj38->toggleObjectMask8(4, 1);
        }
        mOwner->mSubObj38->toggleObjectMask8(2, 1);
        goto l_ff0d0;
    }

l_ffeff4:
    // Scan the rebuilt candidates for the currently highlighted entry.
    {
        void* target = findObjectById((int)lbl_eu_80663F14->mPrimary.mResult);
        u32 found = 0;
        for (u32 i = 0; i < mList1.mObjList.mCount; i++) {
            cf::CfObject* o = static_cast<cf::CfObject*>(
                findObjectById(mList1.getObjectIdAt(i)));
            if ((void*)o == target) {
                u32 fl = o->unk64;
                if ((fl & (0x8 | 0x100 | 0x4000)) || (fl & 0x8000)) {
                    found = 1;
                    break;
                }
            }
        }
        mOwner->mSubObj38->toggleObjectMask8(4, found);
        goto l_ff0d0;
    }

l_ff090:
    // No candidates at all: notify both manager channels.
    {
        mOwner->mSubObj38->clearObjectMask8(4);
        mOwner->mSubObj38->clearObjectMask8(2);
        goto l_ff0d0;
    }

l_ff100:
    mOwner->mSubObj38->clearObjectMask8(4);
    goto l_end;

l_ff0dc:
    mOwner->mSubObj38->clearObjectMask8(4);
    goto l_end;

l_ff0d0:
    mPrevCount = mList2.mObjList.mCount;
l_end:
    // Retire one-shot bits once the request cycle has drained.
    u32 c = mFlags;
    if (c & 0x100) {
        mPrimary.mFlags &= 0xFFFFFFBF;
        mSecondary.mFlags &= 0xFFFFFFBF;
        mFlags = c & 0xFFFFFEFF;
    }
}

void sinit_800FEA14() {
    lbl_eu_80663F10 = 14.0f * (ml::pi / 18.0f);
}
