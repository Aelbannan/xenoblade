// cf::CfObjectSelectorObj: target selector units and the selector singleton
// (two candidate lists + primary/secondary units).

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/action/CActInput.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "monolib/util/reslist.hpp"
#include <nw4r/math.h>
#include "monolib/util/MemManager.hpp"
class CScn;

// Reach and opening angle of the player's selection cone.
f32 sObjSelectorConeRange = 2.7f;
f32 sObjSelectorConeAngle = 14.0f * (ml::pi / 18.0f);
cf::CfObjectSelectorData* spCfObjectSelectorDataInstance;

cf::CfObjectSelectorObj::~CfObjectSelectorObj() {}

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
        // Mark the entries outside the selection cone and drop them.
        for (u32 i = 0; i < mList.mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* info = mList.getEntryAt(i);
            if (info->object->unk64 & 4) {
                continue;
            }
            if (info->field_14 > mConeRange) {
                info->field_18 |= 0x70;
            }
            if (info->object->unk64 & 0x100) {
                continue;
            }
            f32 range = mConeRange;
            cf::CfObjectMove* aux = func_800BBC0C(info->object);
            if (aux != NULL) {
                range += aux->mColi.mExtent.x;
            }
            ml::CVec3* ownerPos = mOwner->CfObject_getPosVector();
            f32 facing = mOwner->CfObject_getMoveHeadAngle();
            if (!isInCone(*info->object->CfObject_getPosVector(), *ownerPos, range, mConeAngle, facing)) {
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
            mList.findFirstCleanObjectId();
        mResult = got;
        mFlags &= ~0xCu;
        if (got == 0) {
            mFlags |= 0x10;
        }
    } else {
        mList.sortEntriesByScreenX();
        // Find the current result entry's index in the rebuilt list.
        u32 idx;
        for (idx = 0; idx < mList.mObjList.mCount; idx++) {
            if (mList.getObjectIdAt(idx) == mResult) {
                break;
            }
        }
        if (idx == mList.mObjList.mCount) {
            mFlags |= 0x10;
            mResult = 0;
            return;
        }
        // Navigation flags pick the neighbour-scan direction.
        u32 flags = mFlags;
        if (!(flags & 0x20) && !(flags & 0x40)) {
            if (flags & 4) {
                mResult = mList.findNextCleanObjectId(idx);
            } else if (flags & 8) {
                mResult = mList.findPrevCleanObjectId(idx);
            }
        }
        mFlags &= ~0xCu;
    }
}

// ---------------------------------------------------------------------
// CfObjectSelectorObj::create (retail 0x800FE634, size 0xD0).
// Singleton factory: allocate the 0xC188 selector block from MEM2; its ctor
// builds the two candidate lists and both selector units.
// ---------------------------------------------------------------------
void cf::CfObjectSelectorObj::create() {
    if (spCfObjectSelectorDataInstance == NULL) {
        spCfObjectSelectorDataInstance = new (mtl::MemManager::getHandleMEM2()) cf::CfObjectSelectorData;
    }
}

// ---------------------------------------------------------------------
// CfObjectSelectorObj::destroy (retail 0x800FE704, size 0x230).
// Singleton destroy: deleting destructor of the data block (four member
// destructors inlined) then clear the singleton pointer.
// ---------------------------------------------------------------------
void cf::CfObjectSelectorObj::destroy() {
    cf::CfObjectSelectorData* obj = spCfObjectSelectorDataInstance;
    if (obj != NULL) {
        // Fully implicit destructor chain: delete expands to the two leading
        // obj guards (skip-to-clear), the four generated member teardowns,
        // then __dl__FPv.
        delete obj;
        spCfObjectSelectorDataInstance = NULL;
    }
}

// ---------------------------------------------------------------------
// CfObjectSelectorData::reinitState (retail 0x800FE934, size 0xAC).
// Re-initialises the selector state when the singleton exists.
// ---------------------------------------------------------------------
void cf::CfObjectSelectorData::reinitState(cf::CfObjectActor* owner, CScn* scene) {
    if (spCfObjectSelectorDataInstance == NULL) return;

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
    mPrimary.mConeRange = sObjSelectorConeRange;
    mSecondary.mConeRange = sObjSelectorConeRange;
    mPrimary.mConeAngle = sObjSelectorConeAngle;
    mSecondary.mConeAngle = sObjSelectorConeAngle;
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
// CfObjectSelectorData::resetState (retail 0x800FE9E0, size 0x20C).
// Non-deleting reset: re-initialise the scalar state and clear the four
// resource lists (walk + free + reset capacity) when the singleton exists.
// ---------------------------------------------------------------------
void cf::CfObjectSelectorData::resetState() {
    if (spCfObjectSelectorDataInstance != NULL) {
        mPrimary.reset();
        mSecondary.reset();
        mList1.destroy();
        mList2.destroy();
        u32 zero = 0;
        mActive = (cf::CfObjectSelectorObj*)zero;
        mOwner = (cf::CfObjectActor*)zero;
        // Store-forwarding of mOwner is what yields retail's ori r0,r4,1.
        mFlags = (u32)mOwner | 1;
    }
}

// ---------------------------------------------------------------------
// CfObjectSelectorData::frameUpdate: per-frame selector update. Refreshes both inner request
// lists, honours pending clear flags on the 0xC174 / 0x9108 state words,
// then rebuilds the candidate list (mList2) and either confirms the
// current selection, scans for it, or resets the singleton's primary
// request when no valid candidate survives.
// ---------------------------------------------------------------------

void cf::CfObjectSelectorData::frameUpdate() {
    if (mOwner == NULL || mOwner->mSubObj38 == NULL) return;

    mPrimary.runRequest();
    mSecondary.runRequest();

    // The unit a request ran on gives up once it has lost its target.
    if (mFlags & 4) {
        if (mSecondary.mFlags & 0x10) {
            mSecondary.takeResult();
            mFlags = (mFlags & 0xFFFFFF00) | 2;
        }
    }
    if (mFlags & 2) {
        if (mPrimary.mFlags & 0x10) {
            mPrimary.takeResult();
            mFlags = ((mFlags & 0xFFFFFF00) | 1) & 0xFFFFF0FF;
        }
    }

    if (mOwner->hasActorStatus(3)) {
        cf::CfObject* target = findObjectById(spCfObjectSelectorDataInstance->mPrimary.mResult);
        if (!(mFlags & 0x400) && !(mFlags & 0x100) && (target == NULL || !(target->unk64 & 4))) {
            mList1.startEnumObjects(0xB00, 0x8802);
            mList2.startEnumObjects(0x1000, 2);
            ml::CVec3* pos = mOwner->CfObject_getPosVector();
            mList1.rebuildByDistanceCone(pos, 0, sObjSelectorConeRange, sObjSelectorConeAngle,
                                         mOwner->CfObject_getMoveHeadAngle());
            mList2.filterInRange(mOwner->CfObject_getPosVector(), 0, sObjSelectorConeRange);
            mList1.appendEnumEntries(&mList2);
            mList1.sortEntriesByDistance(mOwner->CfObject_getPosVector());

            if (mList1.mObjList.mCount != 0) {
                if (!mOwner->mSubObj38->hasAnyFlags(0x20000) || mOwner->CfObject_getCurrentTarget()->mField14 > 0.01f ||
                    mPrevCount != mList2.mObjList.mCount) {
                    u32 flags = findObjectById(mList1.getObjectIdAt(0))->unk64;
                    if ((flags & 8) || (flags & 0x100) || (flags & 0x4000) || (flags & 0x8000)) {
                        spCfObjectSelectorDataInstance->fetchResult();
                        spCfObjectSelectorDataInstance->issueRequest(0x80000004, 0x4002, mList1.getObjectIdAt(0));
                        mOwner->mSubObj38->toggleObjectMask8(0x40000, true);
                    }
                    mOwner->mSubObj38->toggleObjectMask8(0x20000, true);
                } else {
                    bool found = false;
                    cf::CfObject* current = findObjectById(spCfObjectSelectorDataInstance->mPrimary.mResult);
                    for (u32 i = 0; i < mList1.mObjList.mCount; i++) {
                        cf::CfObject* obj = findObjectById(mList1.getObjectIdAt(i));
                        if (obj == current) {
                            u32 flags = obj->unk64;
                            if ((flags & 8) || (flags & 0x100) || (flags & 0x4000) || (flags & 0x8000)) {
                                found = true;
                                break;
                            }
                        }
                    }
                    mOwner->mSubObj38->toggleObjectMask8(0x40000, found);
                }
            } else {
                mOwner->mSubObj38->clearObjectMask8(0x40000);
                mOwner->mSubObj38->clearObjectMask8(0x20000);
            }
            mPrevCount = mList2.mObjList.mCount;
        } else {
            mOwner->mSubObj38->clearObjectMask8(0x40000);
        }
    } else {
        mOwner->mSubObj38->clearObjectMask8(0x40000);
    }

    setActive(0);
}

cf::CfObjectSelectorData* Selector_GetInstance() {
    return spCfObjectSelectorDataInstance;
}

void cf::CfObjectSelectorData::setFloatPair(float val) {
    mPrimary.mRange = val;
    mSecondary.mRange = val;
}

// Common selector-request sequence: make the primary unit active (mFlags low
// byte = 2), arm it with the owner as range origin, run it, report a result.
bool cf::CfObjectSelectorData::issueRequest(unsigned int a, unsigned int b, unsigned int c) {
    mFlags = (mFlags & 0xFFFFFF00) | 2;
    mActive = &mPrimary;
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
    if (mPrimary.mResult == 0) return 0;

    mFlags = ((mFlags & 0xFFFFFF00) | 1) & ~0xF00;
    mActive = NULL;
    mSecondary.takeResult();
    return mPrimary.takeResult();
}

// ---------------------------------------------------------------------
// CfObjectSelectorData::setActive (retail 0x800FF348, size 0xB0).
// Toggles the 0x40 "selected" bits on both selector-target states and the
// 0x100 "active" bit, but only when the request direction matches the
// current activation state.
// ---------------------------------------------------------------------
void cf::CfObjectSelectorData::setActive(u32 active) {
    // Proceed only when the request direction differs from the active state.
    u32 flag = isStepLocked();
    // Redundant-looking nested guards are preserved because MWCC keeps the
    // inner checks as separate compares (no cross-block folding).
    if (flag || active == 0) {
        if (flag == 0) return;
        if (active != 0) return;
    }
    mPrimary.setStepLock(active);
    mSecondary.setStepLock(active);
    if (active == 0) {
        mFlags &= ~0x100;
    } else {
        mFlags |= 0x100;
    }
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

// Stores the new third filter into mReqSeed before re-issuing the request.
bool cf::CfObjectSelectorData::updateFilter(unsigned int c) {
    setRequestParams(mReqType, mReqFilter, c);
    mFlags = (mFlags & 0xFFFFFF00) | 2;
    mActive = &mPrimary;
    mPrimary.setRequest(mOwner, mReqType, mReqFilter, mReqSeed);
    mPrimary.runRequest();
    return mPrimary.mResult != 0;
}
