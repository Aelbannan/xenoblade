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

// CfObjectSelectorObj::runRequest (selector request worker).
// Rebuilds the inner enum list for the pending request, then optionally
// applies the distance/cone filter pass (ENUM_OPT_IN_CONE), and finally
// resolves the requested object id via the projected rebuild + search
// helpers.  Result lands in mResult; status bits land in mFlags.
void cf::CfObjectSelectorObj::runRequest() {
    if (!(mFlags & SEL_PENDING)) {
        return;
    }
    mList.startEnumObjects(mEnumType, mEnumFilter);
    if (0.0f != mRange) {
        ml::CVec3* spot = mSource->getPosVector();
        mList.filterInRange(spot, 0, mRange);
    }

    if (mEnumFilter & cf::CfObjEnumList::ENUM_OPT_IN_CONE) {
        // Mark the entries outside the selection cone and drop them.
        for (u32 i = 0; i < mList.mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* info = mList.getEntryAt(i);
            if (info->object->mKindFlags & cf::CfObject::KIND_ENE) {
                continue;
            }
            if (info->mSortValue > mConeRange) {
                info->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
            }
            if (info->object->mKindFlags & cf::CfObject::KIND_TBOX) {
                continue;
            }
            f32 range = mConeRange;
            cf::CfObjectMove* aux = getMoveObject(info->object);
            if (aux != nullptr) {
                range += aux->mColi.mBodySize.x;
            }
            if (!isInCone(*info->object->getPosVector(), range, mConeAngle, mOwner->getRotY(),
                          *mOwner->getPosVector())) {
                info->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
            }
        }
        mList.removeMarked();
    }

    mList.filterOnScreen(mScene, 1);
    if (mResult == 0) {
        ml::CVec3* spot = mSource->getPosVector();
        mList.sortEntriesByDistance(spot);
        u32 got = mList.findFirstCleanObjectId();
        mResult = got;
        mFlags &= ~(SEL_NEXT | SEL_PREV);
        if (got == 0) {
            mFlags |= SEL_LOST;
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
            mFlags |= SEL_LOST;
            mResult = 0;
            return;
        }
        // Navigation flags pick the neighbour-scan direction.
        u32 flags = mFlags;
        if (!(flags & 0x20) && !(flags & SEL_STEP_LOCK)) {
            if (flags & SEL_NEXT) {
                mResult = mList.findNextCleanObjectId(idx);
            } else if (flags & SEL_PREV) {
                mResult = mList.findPrevCleanObjectId(idx);
            }
        }
        mFlags &= ~(SEL_NEXT | SEL_PREV);
    }
}

// Creates the only instance.
void cf::CfObjectSelectorObj::create() {
    if (spCfObjectSelectorDataInstance == nullptr) {
        spCfObjectSelectorDataInstance = new (mtl::MemManager::getHandleMEM2()) cf::CfObjectSelectorData;
    }
}

// Deletes the only instance.
void cf::CfObjectSelectorObj::destroy() {
    if (spCfObjectSelectorDataInstance != nullptr) {
        // Fully implicit destructor chain: delete expands to the two leading
        // obj guards (skip-to-clear), the four generated member teardowns,
        // then __dl__FPv.
        delete spCfObjectSelectorDataInstance;
        spCfObjectSelectorDataInstance = nullptr;
    }
}

// Starts over with another owner and scene.
void cf::CfObjectSelectorData::reinitState(cf::CfObjectActor* owner, CScn* scene) {
    if (spCfObjectSelectorDataInstance == nullptr) return;

    u32 primaryType = cf::CfObjEnumList::ENUM_TARGET_ANY;
    u32 primaryFilter = cf::CfObjEnumList::ENUM_OPT_VISIBLE | cf::CfObjEnumList::ENUM_OPT_IN_CONE;
    mPrimary.mResult = 0;
    mPrimary.mEnumType = 0;
    mPrimary.mEnumFilter = 0;
    mPrimary.mScene = scene;
    mPrimary.mRange = 0.0f;
    mPrimary.mFlags = 0;
    mSecondary.mResult = 0;
    mSecondary.mEnumType = 0;
    mSecondary.mEnumFilter = 0;
    mSecondary.mScene = scene;
    mSecondary.mRange = 0.0f;
    mSecondary.mFlags = 0;
    mPrimary.mConeRange = sObjSelectorConeRange;
    mSecondary.mConeRange = sObjSelectorConeRange;
    mPrimary.mConeAngle = sObjSelectorConeAngle;
    mSecondary.mConeAngle = sObjSelectorConeAngle;
    mPrimary.mOwner = owner;
    mSecondary.mOwner = owner;
    mScene = scene;
    mActive = nullptr;
    mOwner = owner;
    mPrevCount = 0;
    mFlags = mPrevCount | 1;
    mReqType = primaryType;
    mReqFilter = primaryFilter;
    mReqSeed = 0;
    mPrimary.mEnumType = primaryType;
    mPrimary.mEnumFilter = primaryFilter;
}

// Back to the state after the creation, and the four lists are freed.
void cf::CfObjectSelectorData::resetState() {
    if (spCfObjectSelectorDataInstance != nullptr) {
        mPrimary.reset();
        mSecondary.reset();
        mList1.destroy();
        mList2.destroy();
        mActive = nullptr;
        mOwner = nullptr;
        // Written with mOwner, the constant alone changes the code.
        mFlags = (u32)mOwner | 1;
    }
}

// CfObjectSelectorData::frameUpdate: per-frame selector update. Refreshes both inner request
// lists, honours pending clear flags on the 0xC174 / 0x9108 state words,
// then rebuilds the candidate list (mList2) and either confirms the
// current selection, scans for it, or resets the singleton's primary
// request when no valid candidate survives.

void cf::CfObjectSelectorData::frameUpdate() {
    if (mOwner == nullptr || mOwner->mImpl == nullptr) return;

    mPrimary.runRequest();
    mSecondary.runRequest();

    // The unit a request ran on gives up once it has lost its target.
    if (mFlags & FLAG_SECONDARY) {
        if (mSecondary.mFlags & cf::CfObjectSelectorObj::SEL_LOST) {
            mSecondary.takeResult();
            mFlags = (mFlags & 0xFFFFFF00) | FLAG_PRIMARY;
        }
    }
    if (mFlags & FLAG_PRIMARY) {
        if (mPrimary.mFlags & cf::CfObjectSelectorObj::SEL_LOST) {
            mPrimary.takeResult();
            mFlags = ((mFlags & 0xFFFFFF00) | FLAG_NO_UNIT) & 0xFFFFF0FF;
        }
    }

    if (mOwner->hasActorStatus(cf::ACTOR_STATE_IDLE)) {
        cf::CfObject* target = findObjectById(spCfObjectSelectorDataInstance->mPrimary.mResult);
        if (!(mFlags & FLAG_NO_AUTO_TARGET) && !(mFlags & FLAG_STEP_LOCK) && (target == nullptr ||
            !(target->mKindFlags & cf::CfObject::KIND_ENE))) {
            mList1.startEnumObjects(cf::CfObjEnumList::ENUM_ENE | cf::CfObjEnumList::ENUM_NPC |
                    cf::CfObjEnumList::ENUM_POINT, cf::CfObjEnumList::ENUM_OPT_VISIBLE |
                            cf::CfObjEnumList::ENUM_OPT_ALIVE | cf::CfObjEnumList::ENUM_OPT_BIT_15);
            mList2.startEnumObjects(cf::CfObjEnumList::ENUM_TBOX, cf::CfObjEnumList::ENUM_OPT_VISIBLE);
            ml::CVec3* pos = mOwner->getPosVector();
            mList1.rebuildByDistanceCone(pos, 0, sObjSelectorConeRange, sObjSelectorConeAngle,
                                         mOwner->getRotY());
            mList2.filterInRange(mOwner->getPosVector(), 0, sObjSelectorConeRange);
            mList1.appendEnumEntries(&mList2);
            mList1.sortEntriesByDistance(mOwner->getPosVector());

            if (mList1.mObjList.mCount != 0) {
                if (!mOwner->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_AUTO_TARGET) || mOwner->getController()->mMoveRate > 0.01f ||
                    mPrevCount != mList2.mObjList.mCount) {
                    u32 flags = findObjectById(mList1.getObjectIdAt(0))->mKindFlags;
                    if ((flags & cf::CfObject::KIND_NPC) || (flags & cf::CfObject::KIND_TBOX) ||
                        (flags & cf::CfObject::KIND_POINT) || (flags & cf::CfObject::KIND_ATTR)) {
                        spCfObjectSelectorDataInstance->fetchResult();
                        spCfObjectSelectorDataInstance->issueRequest(cf::CfObjEnumList::ENUM_TARGET_ANY,
                                cf::CfObjEnumList::ENUM_OPT_VISIBLE |
                                        cf::CfObjEnumList::ENUM_OPT_IN_CONE, mList1.getObjectIdAt(0));
                        mOwner->mImpl->setObjectFlags(cf::CfObjectImpl::FLAG_CAN_INTERACT, true);
                    }
                    mOwner->mImpl->setObjectFlags(cf::CfObjectImpl::FLAG_AUTO_TARGET, true);
                } else {
                    bool found = false;
                    cf::CfObject* current = findObjectById(spCfObjectSelectorDataInstance->mPrimary.mResult);
                    for (u32 i = 0; i < mList1.mObjList.mCount; i++) {
                        cf::CfObject* obj = findObjectById(mList1.getObjectIdAt(i));
                        if (obj == current) {
                            u32 flags = obj->mKindFlags;
                            if ((flags & cf::CfObject::KIND_NPC) || (flags & cf::CfObject::KIND_TBOX) ||
                                (flags & cf::CfObject::KIND_POINT) || (flags & cf::CfObject::KIND_ATTR)) {
                                found = true;
                                break;
                            }
                        }
                    }
                    mOwner->mImpl->setObjectFlags(cf::CfObjectImpl::FLAG_CAN_INTERACT, found);
                }
            } else {
                mOwner->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_CAN_INTERACT);
                mOwner->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_AUTO_TARGET);
            }
            mPrevCount = mList2.mObjList.mCount;
        } else {
            mOwner->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_CAN_INTERACT);
        }
    } else {
        mOwner->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_CAN_INTERACT);
    }

    setActive(0);
}

cf::CfObjectSelectorData* cf::CfObjectSelectorData::getInstance() {
    return spCfObjectSelectorDataInstance;
}

void cf::CfObjectSelectorData::setFloatPair(float val) {
    mPrimary.mRange = val;
    mSecondary.mRange = val;
}

// Common selector-request sequence: make the primary unit active (mFlags low
// byte = 2), arm it with the owner as range origin, run it, report a result.
bool cf::CfObjectSelectorData::issueRequest(unsigned int type, unsigned int filter, unsigned int seed) {
    mFlags = (mFlags & 0xFFFFFF00) | FLAG_PRIMARY;
    mActive = &mPrimary;
    mPrimary.setRequest(mOwner, type, filter, seed);
    mPrimary.runRequest();
    return mPrimary.mResult != 0;
}

// Re-issues the current filter values (mReqType/mReqFilter/mReqSeed).
bool cf::CfObjectSelectorData::reissueRequest() {
    u32 sel = mFlags & 0xFFFFFF00;
    mActive = &mPrimary;
    mFlags = sel | FLAG_PRIMARY;
    mPrimary.setRequest(mOwner, mReqType, mReqFilter, mReqSeed);
    mPrimary.runRequest();
    return mPrimary.mResult != 0;
}

u32 cf::CfObjectSelectorData::fetchResult() {
    if (mPrimary.mResult == 0) return 0;

    mFlags = ((mFlags & 0xFFFFFF00) | FLAG_NO_UNIT) & ~0xF00;
    mActive = nullptr;
    mSecondary.takeResult();
    return mPrimary.takeResult();
}

// Shows or hides both target marks and sets FLAG_STEP_LOCK, unless that is the state already.
void cf::CfObjectSelectorData::setActive(u32 active) {
    // Proceed only when the request direction differs from the active state.
    u32 flag = isStepLocked();
    // The nested tests are redundant.
    if (flag || active == 0) {
        if (flag == 0) return;
        if (active != 0) return;
    }
    mPrimary.setStepLock(active);
    mSecondary.setStepLock(active);
    if (active == 0) {
        mFlags &= ~FLAG_STEP_LOCK;
    } else {
        mFlags |= FLAG_STEP_LOCK;
    }
}

unsigned long cf::CfObjectSelectorData::testFlagBit10() {
    return (mFlags >> 10) & 1;
}

void cf::CfObjectSelectorData::requestNextTarget() {
    mActive->mFlags |= 4;
}

void cf::CfObjectSelectorData::requestPrevTarget() {
    mActive->mFlags |= 8;
}

void cf::CfObjectSelectorData::setRequestParams(unsigned int type, unsigned int filter, unsigned int seed) {
    mReqType = type;
    mReqFilter = filter;
    mReqSeed = seed;
    mPrimary.mEnumType = type;
    mPrimary.mEnumFilter = filter;
}

// Stores the new third filter into mReqSeed before re-issuing the request.
bool cf::CfObjectSelectorData::updateFilter(unsigned int seed) {
    setRequestParams(mReqType, mReqFilter, seed);
    mFlags = (mFlags & 0xFFFFFF00) | 2;
    mActive = &mPrimary;
    mPrimary.setRequest(mOwner, mReqType, mReqFilter, mReqSeed);
    mPrimary.runRequest();
    return mPrimary.mResult != 0;
}
