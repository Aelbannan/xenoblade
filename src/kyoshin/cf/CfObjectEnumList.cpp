#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "monolib/math.hpp"      // ml::CVec3
#include "monolib/util/MemManager.hpp"  // mtl::operator new[](size, ALLOC_HANDLE)
#include <nw4r/math.h>            // VEC3Sub (paired-single) + PSVECMag
#include <nw4r/math/math_arithmetic.h>  // FrSqrt
#include <nw4r/db/db_assert.h>    // nw4r::db::Warning
#include <revolution/mtx/vec.h>   // PSVECAdd
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/code_800B06A4.hpp"
#include "monolib/core/CView.hpp"       // real CView viewport/frame members
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
// Forward decl (was pulled in via CfCam.hpp, which now conflicts with this
// TU's extern "C" declarations of MapFx_ResolveOwner/func_800BBC0C).
namespace cf { class CfCamFollow; }

// OBJ_LIST sort key: the entry's field_14, negated for a reverse sort.
float cf::CfObjEnumList::OBJ_LIST::value(int idx) {
    if (mReverse == 1) {
        return -mItems[idx]->field_14;
    }
    return mItems[idx]->field_14;
}

namespace cf {
    u32 CfObjEnumList::getObjectIdAt(int index) {
        return mObjList.mItems[index]->objectId;
    }

    CfObjEnumList::sObjInfo* CfObjEnumList::getEntryAt(int index) {
        return mObjList.mItems[index];
    }

    void* CfObjEnumList::getObjectAt(u32 idx) {
        return mObjList.mItems[idx]->object;
    }
}

cf::CfObjEnumList::CfObjEnumList() {
    reserve(mtl::MemManager::getHandleMEM1(), 702);
    field_303C = 0;
    field_3034 = 0;
    field_3038 = 0;
}

// appendEnumEntries: append a copy of every source-list entry to this list and
// point a new mObjList.mItems slot at it.
void cf::CfObjEnumList::appendEnumEntries(cf::CfObjEnumList* src) {
    for (u32 i = 0; i < src->mObjList.mCount; i++) {
        mObjInfo.push_back(*src->mObjList.mItems[i]);
        // Post-increment: single mObjList.mCount load feeds both the slot address
        // and the stored-back count (a separate count statement would force
        // an aliasing reload).
        mObjList.push_back(&mObjInfo.back());
    }
}

// startEnumObjects: reset the list counts, then normalize the flags/options pair
// (param - 0x80000000 selects one of five presets) and hand off to the main
// enumerator runEnumObjects as a tail call.  An unset param (0) just clears the
// lists.  The default case passes the raw (param, param2) pair through.
void cf::CfObjEnumList::startEnumObjects(u32 param, u32 param2) {
    mObjList.mCount = 0;
    mObjInfo.mCount = 0;
    if (param == 0) {
        return;
    }
    switch (param) {
    case 0x80000000:
        field_3034 = 0x100;
        field_3038 = 0x2802;
        break;
    case 0x80000001:
        field_3034 = 0x200;
        field_3038 = 0x2802;
        break;
    case 0x80000002:
        field_3034 = 0x100;
        field_3038 = 0x2802;
        break;
    case 0x80000003:
        field_3034 = 0x100;
        field_3038 = 0x802;
        break;
    case 0x80000004:
        field_3034 = 0x1b00;
        field_3038 = 0x8802;
        break;
    default:
        field_3034 = param;
        field_3038 = param2;
        break;
    }
    runEnumObjects(field_3034, field_3038);
}


int probePartnerSegment(cf::CfObjEnumList* list, cf::CfObjectMove* aux,
ml::CVec3* spot);

#define ENUM_BASIC_FILTERS(rejected_, object_, options_, compare_)           \
    do {                                                                     \
        if (!(rejected_) && !((options_) & 1) &&                             \
            !(object_)->CfObject_isMoveActiveNow()) {                        \
            (rejected_) = true;                                              \
        }                                                                    \
        if (!(rejected_) && ((options_) & 2) &&                              \
            (!(object_)->CfObject_checkSubReady() ||                         \
             (compare_) != (object_)->CfObject_getProgressLow())) {           \
            (rejected_) = true;                                              \
        }                                                                    \
    } while (false)

#define ENUM_ACTOR_CORE_FILTERS(rejected_, object_, actor_, options_, zero_, one_) \
    do {                                                                           \
        if (!(rejected_) && !((options_) & 1) && !(object_)->CfObject_isMoveActiveNow()) {        \
            (rejected_) = true;                                                    \
        }                                                                          \
        if (!(rejected_) && ((options_) & 2) &&                                    \
            (!(actor_)->CfObject_checkSubReady() || (zero_) != (actor_)->CfObject_getProgressLow() ||             \
             (one_) != (actor_)->CfObject_getProgressHigh() || !(actor_)->CfObject_isVisibleFlag())) {             \
            (rejected_) = true;                                                    \
        }                                                                          \
    } while (false)

#define ENUM_ACTOR_FILTERS(rejected_, object_, actor_, options_, zero_, one_) \
    do {                                                                      \
        ENUM_ACTOR_CORE_FILTERS(                                              \
            rejected_, object_, actor_, options_, zero_, one_);              \
        if (!(rejected_) && ((options_) & 0x100) &&                           \
            (actor_)->CBattleState_isStatusActive(0xE5)) {                       \
            (rejected_) = true;                                               \
        }                                                                     \
        if (!(rejected_) && ((options_) & 0x200)) {                           \
            if ((actor_)->CBattleState_isStatusActive(0xE6)) {                   \
                (rejected_) = true;                                           \
            } else if ((actor_)->mTarget[0] == 0 ||                            \
                       !(actor_)->mTarget[0]->isSpeedAbove()) {                 \
                (rejected_) = true;                                           \
            }                                                                 \
        }                                                                     \
        if (!(rejected_) && ((options_) & 0x800)) {                           \
            if ((actor_)->CActorParam_isBattleLocked()) {                           \
                (rejected_) = true;                                           \
            }                                                                 \
            if ((actor_)->CBattleState_isStatusActive(0xF8)) {                   \
                (rejected_) = true;                                           \
            }                                                                 \
        }                                                                     \
        if (!(rejected_) && ((options_) & 0x1000) &&                          \
            (actor_)->CActorParam_isBattleLocked() &&                               \
            (actor_)->mTarget[0]->calcAnimBlendWeight(0)) {                                    \
            (rejected_) = true;                                               \
        }                                                                     \
        if (!(rejected_) && ((options_) & 0x2000) &&                          \
            !cf::CBattleManager::getInstance()->listHasValue(actor_)) { \
            (rejected_) = true;                                               \
        }                                                                     \
    } while (false)

void cf::CfObjEnumList::runEnumObjects(int flags, u32 options) {
    cf::CfObject* object;

    if (flags == 0) {
        return;
    }

    if (flags & 1) {
        getInstance();
        object = resetMgrReslist();
        while (object != 0) {
            bool rejected = false;
            if (!(options & 1) && !object->CfObject_isMoveActiveNow()) {
                rejected = true;
            }
            if (!rejected && (options & 2)) {
                if (!object->CfObject_checkSubReady() ||
                    0.0f != object->CfObject_getProgressLow()) {
                    rejected = true;
                }
                if (!rejected && flags == 0x200 &&
                    (object->CfObject_getProgressHigh() < 1.0f ||
                     (object->mFlags68 & 0x4800))) {
                    rejected = true;
                }
            }
            if (rejected) {
                getInstance();
                object = gmInsertObject(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = gmInsertObject(object);
        }
        return;
    } else if (flags & 4) {
        u32 id = Selector_GetInstance()->mPrimary.mResult;
        if (id != 0) {
            cf::CfObject* object = findObjectById(id);
            addObject(object);
        }
        flags &= ~4u;
    } else if (flags & 0x10) {
        cf::CfObject* object = cf::CfGameManager::getPlayer(0);
        if (object != 0) {
            addObject(object);
        }
        flags &= ~0x10u;
    } else if (flags & 0x40000) {
        this->runEnumObjects(4, options);
        if (this->mObjList.mCount == 0) {
            this->runEnumObjects(0x10, options);
        }
        flags &= ~0x40000u;
    } else if (flags & 0x20) {
        getInstance();
        object = firstReslistB28();
        while (object != 0) {
            bool rejected = false;
            cf::CfObjectActor* actor = MapFx_ResolveOwner(object);
            if (!(object->unk64 & 2)) {
                rejected = true;
            }
            ENUM_ACTOR_CORE_FILTERS(rejected, object, actor, options, 0.0f, 1.0f);
            if (!rejected && (options & 0x100) &&
                actor->CBattleState_isStatusActive(0xE5)) {
                rejected = true;
            }
            if (!rejected && (options & 0x200)) {
                if (actor->CBattleState_isStatusActive(0xE6)) {
                    rejected = true;
                } else if (actor->mTarget[0] == 0 ||
                           !actor->mTarget[0]->isSpeedAbove()) {
                    rejected = true;
                }
            }
            if (!rejected && (options & 0x800)) {
                if (actor->CActorParam_isBattleLocked()) {
                    rejected = true;
                }
                if (actor->CBattleState_isStatusActive(0xF8)) {
                    rejected = true;
                }
            }
            if (!rejected && (options & 0x1000) &&
                actor->CActorParam_isBattleLocked()) {
                rejected = true;
            }
            if (rejected) {
                getInstance();
                object = nextReslistB28(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = nextReslistB28(object);
        }
        flags &= ~0x20u;
    } else if (flags & 0x100000) {
        cf::CfObject* object = cf::CfGameManager::getPlayer(1);
        if (object != 0) {
            addObject(object);
        }
        flags &= ~0x100000u;
    } else if (flags & 0x200000) {
        cf::CfObject* object = cf::CfGameManager::getPlayer(2);
        if (object != 0) {
            addObject(object);
        }
        flags &= ~0x200000u;
    } else if (flags & 8) {
        getInstance();
        object = firstReslistBA8();
        while (object != 0) {
            bool rejected = false;
            if (!(object->unk64 & 0x200)) {
                rejected = true;
            }
            ENUM_BASIC_FILTERS(rejected, object, options, 0.0f);
            if (rejected) {
                getInstance();
                object = insertReslistBA8(object);
                continue;
            }
            addObject(object);
            break;
        }
        flags &= ~8u;
    } else if (flags & 0x100) {
        getInstance();
        object = firstReslistB48();
        while (object != 0) {
            bool rejected = false;
            cf::CfObjectActor* actor = MapFx_ResolveOwner(object);
            if (!(object->unk64 & 4)) {
                rejected = true;
            }
            if (!rejected && (actor->unk3374 & 0x2000)) {
                rejected = true;
            }
            if (!rejected && !(options & 1) &&
                (!object->CfObject_isMoveActiveNow() ||
                 (actor->unk3374 & 0x08000000))) {
                rejected = true;
            }
            if (!rejected && (options & 2) &&
                (!actor->CfObject_checkSubReady() ||
                 1.0f != actor->CfObject_getProgressHigh() ||
                 !actor->CfObject_isVisibleFlag())) {
                rejected = true;
            }
            if (!rejected && (options & 0x100) &&
                actor->CBattleState_isStatusActive(0xE5)) {
                rejected = true;
            }
            if (!rejected && (options & 0x200)) {
                if (actor->CBattleState_isStatusActive(0xE6)) {
                    rejected = true;
                } else if (actor->mTarget[0] == 0 ||
                           !actor->mTarget[0]->isSpeedAbove()) {
                    rejected = true;
                }
            }
            if (!rejected && (options & 0x800)) {
                if (actor->CActorParam_isBattleLocked()) {
                    rejected = true;
                }
                if (actor->CBattleState_isStatusActive(0xF8)) {
                    rejected = true;
                }
            }
            if (!rejected && (options & 0x1000) &&
                actor->CActorParam_isBattleLocked() && actor->mTarget[0]->calcAnimBlendWeight(0)) {
                rejected = true;
            }
            if (!rejected && (options & 0x2000) &&
                !cf::CBattleManager::getInstance()->listHasValue(actor)) {
                rejected = true;
            }
            if (rejected) {
                getInstance();
                object = nextReslistB48(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = nextReslistB48(object);
        }
        flags &= ~0x100u;
    } else if (flags & 0x400000) {
        getInstance();
        object = firstReslistB48();
        while (object != 0) {
            bool rejected = false;
            cf::CfObjectActor* actor = MapFx_ResolveOwner(object);
            if (!(object->unk64 & 4)) {
                rejected = true;
            }
            if (!rejected && !(actor->unk3374 & 0x2000)) {
                rejected = true;
            }
            if (!rejected && !(options & 1) &&
                (!object->CfObject_isMoveActiveNow() ||
                 (actor->unk3374 & 0x08000000))) {
                rejected = true;
            }
            if (!rejected && (options & 2) &&
                (!actor->CfObject_checkSubReady() ||
                 1.0f != actor->CfObject_getProgressHigh() ||
                 !actor->CfObject_isVisibleFlag())) {
                rejected = true;
            }
            if (!rejected && (options & 0x2000) &&
                !cf::CBattleManager::getInstance()->listHasValue(actor)) {
                rejected = true;
            }
            if (rejected) {
                getInstance();
                object = nextReslistB48(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = nextReslistB48(object);
        }
        flags &= ~0x400000u;
    } else if (flags & 0x200) {
        getInstance();
        object = firstReslistB68();
        while (object != 0) {
            bool rejected = false;
            cf::CfObjectMove* move =
                func_800BBC0C(object);
            if (!(object->unk64 & 8)) {
                rejected = true;
            }
            if (!rejected && !(options & 1) && !object->CfObject_isMoveActiveNow()) {
                rejected = true;
            }
            if (!rejected && (options & 2) &&
                (!move->CfObject_checkSubReady() || 0.0f != move->CfObject_getProgressLow() ||
                 1.0f != move->CfObject_getProgressHigh() || !move->CfObject_isVisibleFlag())) {
                rejected = true;
            }
            if (rejected) {
                getInstance();
                object = insertReslistB68(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = insertReslistB68(object);
        }
        flags &= ~0x200u;
    } else if (flags & 0x400) {
        getInstance();
        object = firstReslistB88();
        while (object != 0) {
            bool rejected = false;
            if (!(object->unk64 & 0x80)) {
                rejected = true;
            }
            ENUM_BASIC_FILTERS(rejected, object, options, 0.0f);
            if (rejected) {
                getInstance();
                object = insertReslistB88(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = insertReslistB88(object);
        }

        getInstance();
        object = firstReslistB48();
        while (object != 0) {
            bool rejected = false;
            cf::CfObjectActor* actor = MapFx_ResolveOwner(object);
            if (!(object->unk64 & 4)) {
                rejected = true;
            }
            if (!rejected && !(actor->unk3374 & 0x2000)) {
                rejected = true;
            }
            if (!rejected && !(options & 1) && !object->CfObject_isMoveActiveNow()) {
                rejected = true;
            }
            if (!rejected && (options & 2) &&
                (!actor->CfObject_checkSubReady() || 0.0f != actor->CfObject_getProgressLow() ||
                 1.0f != actor->CfObject_getProgressHigh() || !actor->CfObject_isVisibleFlag())) {
                rejected = true;
            }
            if (rejected) {
                getInstance();
                object = nextReslistB48(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = nextReslistB48(object);
        }
        flags &= ~0x400u;
    } else if (flags & 0x80000) {
        getInstance();
        object = firstReslistBE8();
        while (object != 0) {
            bool rejected = false;
            if (!(object->unk64 & 0x20)) {
                rejected = true;
            }
            ENUM_BASIC_FILTERS(rejected, object, options, 0.0f);
            if (rejected) {
                getInstance();
                object = nextReslistBE8(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = nextReslistBE8(object);
        }
        flags &= ~0x80000u;
    } else if (flags & 0x800) {
        getInstance();
        object = firstReslistBC8();
        while (object != 0) {
            bool rejected = false;
            if (!(object->unk64 & 0x4000) &&
                !(object->unk64 & 0x8000)) {
                rejected = true;
            }
            ENUM_BASIC_FILTERS(rejected, object, options, 0.0f);
            if (!rejected && (options & 0x8000) &&
                (u16)(object->unk8C_3 + 0xFED1) <= 1) {
                rejected = true;
            }
            if (!rejected) {
                bool unavailable = CtrlRemote_TouchBitByArg(0x3354) == 0;
                if (unavailable) {
                    cf::CfObjectColl* coll = CollObjHasFlag64Bit15(object);
                    if (coll != 0 && coll->getKind() == 6) {
                        rejected = true;
                    }
                }
            }
            if (rejected) {
                getInstance();
                object = insertReslistBC8(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = insertReslistBC8(object);
        }
        flags &= ~0x800u;
    } else if (flags & 0x1000) {
        getInstance();
        object = firstReslistC08();
        while (object != 0) {
            bool rejected = false;
            if (!(object->unk64 & 0x100)) {
                rejected = true;
            }
            ENUM_BASIC_FILTERS(rejected, object, options, 0.0f);
            if (rejected) {
                getInstance();
                object = insertReslistC08(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = insertReslistC08(object);
        }
        flags &= ~0x1000u;
    } else if (flags & 0x4000) {
        cf::CBattleManager* manager = cf::CBattleManager::getInstance();
        cf::CfObjectActor* source =
            manager->getFirstActor();
        object = source;
        while (object != 0) {
            bool rejected = false;
            cf::CfObjectActor* actor = MapFx_ResolveOwner(object);
            ENUM_ACTOR_FILTERS(rejected, object, actor, options, 0.0f, 1.0f);
            if (rejected) {
                manager = cf::CBattleManager::getInstance();
                source = manager->getNextActor(object);
                object = source;
                continue;
            }
            addObject(object);
            manager = cf::CBattleManager::getInstance();
            source = manager->getNextActor(object);
            object = source;
        }
        flags &= ~0x4000u;
    } else if (flags & 0x8000) {
        cf::CBattleManager* manager = cf::CBattleManager::getInstance();
        cf::CfObjectActor* source =
            manager->getFirstActor();
        object = source;
        while (object != 0) {
            bool rejected = false;
            cf::CfObjectActor* actor = MapFx_ResolveOwner(object);
            if (!(object->unk64 & 2)) {
                rejected = true;
            }
            ENUM_ACTOR_FILTERS(rejected, object, actor, options, 0.0f, 1.0f);
            if (rejected) {
                manager = cf::CBattleManager::getInstance();
                source = manager->getNextActor(object);
                object = source;
                continue;
            }
            addObject(object);
            manager = cf::CBattleManager::getInstance();
            source = manager->getNextActor(object);
            object = source;
        }
        flags &= ~0x8000u;
    } else if (flags & 0x10000) {
        cf::CBattleManager* manager = cf::CBattleManager::getInstance();
        cf::CfObjectActor* source =
            manager->getFirstActor();
        object = source;
        while (object != 0) {
            bool rejected = false;
            cf::CfObjectActor* actor = MapFx_ResolveOwner(object);
            if (object->unk64 & 4) {
                rejected = true;
            }
            ENUM_ACTOR_FILTERS(rejected, object, actor, options, 0.0f, 1.0f);
            if (rejected) {
                manager = cf::CBattleManager::getInstance();
                source = manager->getNextActor(object);
                object = source;
                continue;
            }
            addObject(object);
            manager = cf::CBattleManager::getInstance();
            source = manager->getNextActor(object);
            object = source;
        }
        flags &= ~0x10000u;
    } else if (flags & 0x20000) {
        cf::CBattleManager* manager = cf::CBattleManager::getInstance();
        cf::CfObjectActor* source =
            manager->getFirstActor();
        object = source;
        while (object != 0) {
            bool rejected = false;
            func_800BBC0C(object);
            if (object->unk64 & 8) {
                rejected = true;
            }
            if (!rejected && !(options & 1) && !object->CfObject_isMoveActiveNow()) {
                rejected = true;
            }
            if (rejected) {
                manager = cf::CBattleManager::getInstance();
                source = manager->getNextActor(object);
                object = source;
                continue;
            }
            addObject(object);
            manager = cf::CBattleManager::getInstance();
            source = manager->getNextActor(object);
            object = source;
        }
        flags &= ~0x20000u;
    } else {
        return;
    }

    this->runEnumObjects(flags, options);
}

#undef ENUM_ACTOR_FILTERS
#undef ENUM_ACTOR_CORE_FILTERS
#undef ENUM_BASIC_FILTERS

// appendObjectById: resolve an object by id and append it to this list.  The
// local sObjInfo is only partially initialized (field_18/objectId/object);
// the remaining fields are copied as-is from the local's stack slot, matching
// the retail garbage-field copy.
void cf::CfObjEnumList::appendObjectById(int objectId) {
    cf::CfObject* obj = findObjectById(objectId);
    if (obj == 0) {
        return;
    }
    addObject(obj);
}

// findFirstCleanObjectId: find the first entry (cycling from index 0 through
// count-1) whose field_18 has none of the 0x70 flag bits set; return its
// objectId, or 0 if every entry is flagged.
u32 cf::CfObjEnumList::findFirstCleanObjectId() {
    u32 count = mObjList.size();
    if (count == 0) {
        return 0;
    }
    int last = count - 1;
    for (int i = (last + 1) % count; last != i; i = (i + 1) % mObjList.size()) {
        if ((mObjList.mItems[i]->field_18 & 0x70) == 0) {
            return mObjList.mItems[i]->objectId;
        }
    }
    if (mObjList.mItems[last]->field_18 & 0x70) {
        return 0;
    }
    return mObjList.mItems[last]->objectId;
}

// resortByActorValue: refresh each entry's sort value via the actor's vtable
// 0x128 float accessor (reached through MapFx_ResolveOwner), then quicksort the
// embedded sortable list at +0x624 over [0, count-1].  Needs at least two
// entries to do anything.
void cf::CfObjEnumList::resortByActorValue() {
    if (mObjList.mCount < 2) {
        return;
    }
    for (u32 i = 0; i < mObjList.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = mObjList.mItems[i];
        cf::CfObjectActor* actor = MapFx_ResolveOwner(p->object);
        if (actor != NULL) {
            p->field_14 = actor->CActorParam_getHp();
        }
    }
    mObjList.mReverse = 1;
    mObjList.sort(0, mObjList.mCount - 1);
}

// sortEntriesByDistance: recompute each entry's distance from spot (vtable 0xAC
// position vector minus spot, PSVECMag), clear mObjList.mReverse, then sort over
// [0, count-1] via the recursive quicksort (MWCC auto-inlines the cascade
// here, as in retail).
void cf::CfObjEnumList::sortEntriesByDistance(ml::CVec3* spot) {
    if (mObjList.mCount < 2) {
        return;
    }
    for (u32 i = 0; i < mObjList.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = mObjList.mItems[i];
        ml::CVec3 delta = *p->object->CfObject_getPosVector() - *spot;
        p->field_14 = PSVECMag(delta);
    }
    mObjList.mReverse = 0;
    mObjList.sort(0, mObjList.mCount - 1);
}

// us-800f94c4 | sortEntriesByScreenX: project every entry through the scene view
// transform (marking processed entries with the 0x1 bit), recompute each sort
// value as screen-x minus half the frame origin, quicksort, find the largest
// unflagged |sort value| as a centre, then re-append entries from a stack
// snapshot round-robin.
void cf::CfObjEnumList::sortEntriesByScreenX() {
    if (mObjList.mCount < 2) {
        return;
    }
    CView* vf = field_303C->getView(0);
    CScnItemCamera* pose = field_303C->findCamera(0);

    // Pass 1: view-space transform of each entry without the bit-0 mark.
    for (u32 i = 0; i < mObjList.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = mObjList.mItems[i];
        cf::CfObject* obj = p->object;
        if ((p->field_18 & 1) != 0) {
            continue;
        }
        nw4r::math::MTX34* blk = obj->CfObject_findNodeMatrix("move");
        ml::CVec3 tmp = blk != 0 ? reinterpret_cast<ml::CMat34*>(blk)->getTranslation()
                                 : *obj->CfObject_getPosVector();
        CamMan_ProjectToScreen(&p->mScreenPos, pose, tmp);
        p->field_18 |= 1;
    }

    // Pass 2: sort value = view-space x - frame origin/2.  The halved origin
    // stays an int; the int->float conversion happens inside the loop.
    s16 half = vf->getRect().mSize.x / 2;
    for (u32 i = 0; i < mObjList.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = mObjList.mItems[i];
        p->field_14 = p->mScreenPos.x - (float)half;
    }

    // Pass 3: quicksort the embedded sortable list.
    mObjList.mReverse = 0;
    mObjList.sort(0, mObjList.mCount - 1);

    // Pass 4: find the unmarked entry nearest the screen centre (smallest
    // |sort value|, truncated to int), seeded from entry 0.
    int nearest = (int)ml::math::abs(mObjList.mItems[0]->field_14);
    u32 start = 0;
    for (u32 i = 0; i < mObjList.mCount; i++) {
        if (mObjList.mItems[i]->field_18 & 0x70) {
            continue;
        }
        float c = ml::math::abs(mObjList.mItems[i]->field_14);
        if (nearest > c) {
            nearest = (int)c;
            start = i;
        }
    }

    // Pass 5: snapshot the list, clear it, then re-append every entry
    // rotated so the centre-most one comes first.
    cf::CfObjEnumList::OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    for (u32 i = 0; i < ctx.mCount; i++) {
        mObjList.push_back(*ctx.get((start + i) % ctx.mCount));
    }
}

// filterOnScreen: rebuild the list with a visibility test through the scene's
// camera and view. Two points per entry are tried (the bound node and a lower
// one, or the entry's position twice); an entry is visible when one of them is
// inside the view rectangle widened by 20 pixels and neither the ground nor a
// collision object lies between it and the camera. Options bit 1 inverts the
// test; rejected entries get the 0x10 mark and stay in the list only with
// options bit 0.
void cf::CfObjEnumList::filterOnScreen(CScn* scene, u32 options) {
    // Remember the scene for later refreshes.
    field_303C = scene;
    u32 count = mObjList.mCount;
    if (count == 0) {
        return;
    }
    CScnItemCamera* camera = scene->findCamera(0);
    CView* view = scene->getView(0);
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    for (u32 i = 0; i < ctx.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObject* obj = p->object;
        ml::CVec3 points[2];
        ml::CMat34* mtx = obj->CfObject_getSubPosWord();
        ml::CVec3& screenPos = p->mScreenPos;
        if (mtx != 0) {
            ml::CVec3 pos = mtx->getTranslation();
            points[0] = pos;
            points[1] = pos;
            points[1].y = obj->CfObject_getPosVector()->y +
                          (points[1].y - obj->CfObject_getPosVector()->y) * 0.2f;
        } else {
            points[0] = *obj->CfObject_getPosVector();
            points[1] = points[0];
        }
        int visible;
        for (int k = 0; k < 2; k++) {
            visible = CamMan_ProjectToScreen(&screenPos, camera, points[k]);
            p->field_18 |= 1;
            if (visible) {
                ml::CRect16 rect;
                ml::CPnt16 size;
                rect.mPos = ml::CPnt16(view->mFrame.getViewPos());
                size.set(view->mRectData.mViewSize.x, view->mRectData.mViewSize.y);
                rect.mSize = size;
                rect.mPos.y = -20;
                rect.mPos.x = -20;
                rect.mSize.x += 40;
                rect.mSize.y += 40;
                if (screenPos.x < rect.getLeft() || rect.getRight() < screenPos.x ||
                    screenPos.y < rect.getTop() || rect.getBottom() < screenPos.y) {
                    visible = false;
                }
            }
            if (visible) {
                ml::CVec3 raised = points[k] + ml::CVec3(0.0f, 0.1f, 0.0f);
                if (ScnRes_SegQueryForward_E348(&camera->mTransform.mPrevPos, &raised, 0x44A45,
                                                0, 0) != 0) {
                    visible = false;
                }
                if (visible) {
                    visible = ColiQuerySegment(sEneColiProbe, &camera->mTransform.mPrevPos,
                                               &points[k], 1, 0) == 0;
                }
            }
            if (visible) {
                break;
            }
        }
        bool rejected = !visible;
        if (options & 2) {
            rejected = !rejected;
        }
        if (rejected) {
            p->field_18 |= 0x10;
            if (options & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// filterLineOfSight: rebuild the object list keeping only entries whose position
// is NOT accepted by the collision probe: ScnRes_SegQueryForward_E348(arg1, pos, 0x44A45,
// 0, 0), falling back to ColiQuerySegment(globalProbe, pos, arg1, 1, 0).  The
// position comes from vtable 0x12C(0x64)/0x128 (floats at +0xC/+0x1C/+0x2C)
// or, if those return null, vtable 0xAC (plain vec3).  Mark bit 0x10.
void cf::CfObjEnumList::filterLineOfSight(ml::CVec3* arg1, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObject* objView =
            p->object;
        ml::CMat34* v = objView->CfObject_getPosSample(0x64);
        if (v == 0) {
            v = objView->CfObject_getSubPosWord();
        }
        ml::CVec3 pos = v != 0 ? v->getTranslation() : *objView->CfObject_getPosVector();
        bool flag = false;
        if (ScnRes_SegQueryForward_E348(arg1, &pos, 0x44A45, 0, 0) != 0) {
            flag = true;
        }
        if (!flag) {
            flag |= ColiQuerySegment(sEneColiProbe, &pos, arg1, 1, 0);
        }
        if (options & 2) {
            flag = !flag;
        }
        if (flag) {
            p->field_18 |= 0x10;
            if (options & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// filterInRange: rebuild the object list by distance from spot.  dist =
// PSVECMag(obj->CfObject_getPosVector() - spot), minus aux->field_63C when aux exists.  The
// entry is marked 0x20 / kept when dist < threshold and either the aux cone
// probe accepts (ColiCheckMoveGate on aux+0x60C, accept-on-zero) or the
// probePartnerSegment fallback accepts (also inverted, options bit 3).  Options
// bit 1 inverts the final decision; kept entries are only re-appended when
// options bit 0 is set.
void cf::CfObjEnumList::filterInRange(ml::CVec3* spot, u32 options,
                    float threshold) {
    if (mObjList.mCount == 0) {
        return;
    }
    // Rebuild context: the retail frame places a never-written leading word,
    // then the array snapshot, then the sort descriptor {count, lbl+8, lbl,
    // mObjList.mReverse}.  Taking the array's address (in the copy below) makes the
    // struct address-taken, so the loop re-reads count from the stack each
    // iteration.
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    for (u32 i = 0; i < ctx.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObject* obj = p->object;
        cf::CfObjectMove* aux = func_800BBC0C(obj);
        // Three stacked delta temps (address-taken array keeps the middle
        // dead copy alive): VEC3Sub fills slot 0, scalar copies fill slots
        // 1 and 2, PSVECMag consumes slot 2.
        ml::CVec3 diff;
        diff.set(*obj->CfObject_getPosVector() - *spot);
        p->field_14 = PSVECMag(diff);
        if (aux != 0) {
            float radius = aux->mColi.mExtent.x;
            p->field_14 -= radius;
        }
        bool rejected = p->field_14 > threshold;
        if ((obj->mFlags68 & 0x20000000) && rejected && aux != 0) {
            rejected = aux->mColi.CheckMoveGate(*spot, threshold) == 0;
        }
        if (!rejected && (options & 8)) {
            rejected = probePartnerSegment(this, aux, spot) == 0;
        }
        if (options & 2) {
            rejected = !rejected;
        }
        if (rejected) {
            p->field_18 |= 0x20;
            if (options & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// Whether `pos` lies within `range` of `origin` and inside the sector of width
// `cone` around the heading `angle`.
static inline bool isInCone(
                            const ml::CVec3& pos, const ml::CVec3& origin, float range,
                            float cone, float angle) {
    ml::CVec3 diff = pos - origin;
    float dist = PSVECMag(diff);
    float ang = ml::math::atan2Rad(diff.x, diff.z) - angle;
    while (ml::pi <= ang) {
        ang -= ml::tau;
    }
    while (ang < -ml::pi) {
        ang += ml::tau;
    }
    if (range >= dist && -(cone / 2.0f) <= ang && ang <= cone / 2.0f) {
        return true;
    }
    return false;
}

// us-800fbd58 | rebuildByDistanceCone: rebuild the list by distance + facing cone from
// spot.  dist = PSVECMag(obj->CfObject_getPosVector() - spot); the heading is wrapped into
// [-pi, pi] and must fall inside +-cone*0.5f of angleOffset (arg3) while
// targetDist (range + aux radius) reaches dist.  Options bit 2 inverts the
// keep decision; kept entries get the 0x40 mark and are only re-appended when
// flags bit 0 is set (otherwise appended unconditionally).
void cf::CfObjEnumList::rebuildByDistanceCone(ml::CVec3* spot, u32 flags,
                   float range, float cone, float angleOffset) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    for (u32 i = 0; i < ctx.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObject* obj = p->object;
        float targetDist = range;
        cf::CfObjectMove* aux = func_800BBC0C(obj);
        if (aux != 0) {
            targetDist += aux->mColi.mExtent.x;
        }
        // Entries outside the cone are marked 0x40.
        bool rejected = !isInCone(*obj->CfObject_getPosVector(), *spot, targetDist,
                                  cone, angleOffset);
        // Precise aux-side cone probe rescues coarse rejections (accept on
        // nonzero); the FD3FC fallback double-checks coarse acceptances
        // (reject on zero).
        if ((obj->mFlags68 & 0x20000000) && rejected && aux != 0) {
            rejected = aux->mColi.CheckMoveScaled(*spot, range, cone, angleOffset) == 0;
        }
        if (!rejected && (flags & 8)) {
            rejected = probePartnerSegment(this, aux, spot) == 0;
        }
        if (flags & 2) {
            rejected = !rejected;
        }
        if (rejected) {
            p->field_18 |= 0x40;
            if (flags & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// us-800fc094 | rebuildByDualCone: like rebuildByDistanceCone but with a second probe
// pass: when the first cone test hits, the position/heading are recomputed
// and tested against a second offset (angleMax) with half-angle cone (cone2).
// The aux probe needs BOTH cone pairs to fail before hit is cleared.
void cf::CfObjEnumList::rebuildByDualCone(ml::CVec3* spot, u32 flags,
                   float range, float cone, float angleOffset,
                   float cone2, float angleMax) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    for (u32 i = 0; i < ctx.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObject* obj = p->object;
        float targetDist = range;
        cf::CfObjectMove* aux = func_800BBC0C(obj);
        if (aux != 0) {
            targetDist += aux->mColi.mExtent.x;
        }
        // Entries outside both cones are marked 0x40.
        bool rejected = !isInCone(*obj->CfObject_getPosVector(), *spot, targetDist,
                                  cone, angleOffset);
        if (rejected) {
            rejected = !isInCone(*obj->CfObject_getPosVector(), *spot, targetDist,
                                 cone2, angleMax);
        }
        if ((obj->mFlags68 & 0x20000000) && rejected && aux != 0) {
            // Both cone pairs must miss for the entry to stay rejected.
            rejected = aux->mColi.CheckMoveScaled(*spot, range, cone, angleOffset) == 0 &&
                       aux->mColi.CheckMoveScaled(*spot, range, cone2, angleMax) == 0;
        }
        if (!rejected && (flags & 8)) {
            rejected = probePartnerSegment(this, aux, spot) == 0;
        }
        if (flags & 2) {
            rejected = !rejected;
        }
        if (rejected) {
            p->field_18 |= 0x40;
            if (flags & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// `vec` turned by `angle` around the Y axis.
static inline ml::CVec3 rotateY(const ml::CVec3& vec, float angle) {
    ml::CMat33 rot;
    rot.setRotY(angle);
    return rot * vec;
}

// Distance in the ground plane from `pos` to the segment a-b.
static inline float distToSegmentXZ(const ml::CVec3& pos, const ml::CVec3& a,
                                    const ml::CVec3& b) {
    ml::CVec3 dir = b - a;
    float t = (dir.x * (pos.x - a.x) + dir.z * (pos.z - a.z)) /
              (dir.x * dir.x + dir.z * dir.z);
    if (t < 0.0) {
        t = 0.0f;
    }
    if (t > 1.0) {
        t = 1.0f;
    }
    float x = dir.x * t + a.x;
    float z = dir.z * t + a.z;
    float dx = pos.x - x;
    float dz = pos.z - z;
    float distSq = dx * dx + dz * dz;
    return ml::math::sqrt(distSq);
}

// filterInSweep: rebuild the list against a segment probe.  Two points are
// built ahead of spot along heading `angle`: PA at distance `threshold` and PB
// at distance `range` (both via a Y-rotation matrix applied to (0,0,d)).
// Each entry's actor position is projected onto the PA-PB segment (t clamped
// to [0,1] via double literals), the point-segment distance is computed
// (with the retail quirk that pos.y is compared against the closest point's
// Z), guarded by an nw4r::db::Warning non-finite check, reduced by the aux
// radius, and compared against `threshold`.  The ColiCheckStateGate cone probe on
// aux+0x60C rescues coarse rejections when flags64 bit 4 is set; the
// probePartnerSegment fallback (options bit 3) double-checks them.  Options bit 1
// inverts; rejected entries get the 0x70 mark and are only re-appended when
// options bit 0 is set.
void cf::CfObjEnumList::filterInSweep(ml::CVec3* spot, float range,
                    float threshold, float angle, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;

    ml::CVec3 pa = rotateY(ml::CVec3(0.0f, 0.0f, threshold), angle) + *spot;
    ml::CVec3 pb = rotateY(ml::CVec3(0.0f, 0.0f, range), angle) + *spot;

    for (u32 i = 0; i < ctx.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObject* obj = p->object;
        cf::CfObjectMove* aux = func_800BBC0C(obj);
        float dist = distToSegmentXZ(*obj->CfObject_getPosVector(), pa, pb);
        if (aux != NULL) {
            dist -= aux->mColi.mExtent.x;
        }
        bool hit = dist <= threshold;
        bool rejected = !hit;
        if ((obj->mFlags68 & 0x20000000) && rejected) {
            cf::CfObjectMove* aux2 = func_800BBC0C(obj);
            if (aux2 != NULL) {
                rejected = aux2->mColi.CheckStateGate(pa, pb, threshold) == 0;
            }
        }
        if (!rejected && (options & 8)) {
            rejected = probePartnerSegment(this, aux, spot) == 0;
        }
        if (options & 2) {
            rejected = !rejected;
        }
        if (rejected) {
            p->field_18 |= 0x70;
            if (options & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// filterBattleStatus: rebuild the object list filtering entries through the
// arts-state gate: MapFx_ResolveOwner(object) then the actor's CBattleState status test.
// flags bit 1 inverts the accept decision; accepted entries get the 0x70
// mark and are only re-appended when flags bit 0 is set.
void cf::CfObjEnumList::filterBattleStatus(u32 tag, u32 flags) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    // Explicit walk pointer + counter: keeps the pointer-register init at the
    // declaration point, ahead of the flag-mask extraction (retail order).
    cf::CfObjEnumList::sObjInfo** it = &ctx.mItems[0];
    u32 invert = flags & 2;       // accept-hit instead of reject-hit
    u32 appendMarked = flags & 1; // re-append 0x70-marked entries
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; ++it, i++) {
        cf::CfObjEnumList::sObjInfo* p = *it;
        cf::CfObjectActor* actor = MapFx_ResolveOwner(p->object);
        if (actor == 0) {
            continue;
        }
        int hit = actor->CBattleState_isStatusActive(tag);
        bool ok = hit == 0;
        if (invert) {
            ok = !ok;
        }
        if (ok) {
            p->field_18 |= 0x70;
            if (!appendMarked) {
                continue;
            }
            mObjList.push_back(p);
        } else {
            mObjList.push_back(p);
        }
    }
}

// filterBattleStatus(2-tag): rebuild the object list keeping only entries whose actor
// fails BOTH tag probes (isBattleStatusActive with tag1 and tag2).  options bit 1
// inverts the keep decision; rejected entries get the 0x70 mark and are only
// re-appended when options bit 0 is set.
void cf::CfObjEnumList::filterBattleStatus(u32 tag1, u32 tag2, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    // Rebuild context: snapshot of the array plus a sort descriptor
    // {count, b, a, mObjList.mReverse}.  The descriptor stores are never read in
    // retail; taking the array member's address (in the copy below) makes
    // MWCC treat the struct as address-taken, so it keeps the stores.
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObjectActor* actor = MapFx_ResolveOwner(p->object);
        if (actor == 0) {
            continue;
        }
        bool rejected = false;
        if (actor->CBattleState_isStatusActive(tag1) == 0 &&
            actor->CBattleState_isStatusActive(tag2) == 0) {
            rejected = true;
        }
        if (options & 2) {
            rejected = !rejected;
        }
        if (rejected) {
            p->field_18 |= 0x70;
            if (options & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// filterActorStatus: rebuild the object list keeping only entries whose actor's
// arts-state gate (testActorStatus on the slot-0x30 word, queried with arg1)
// reports failure; when arg1 == 0x1C and the gate passed, additionally
// require the embedded move sub-object's vtable-0x84 result to be non-zero.
void cf::CfObjEnumList::filterActorStatus(u32 arg1, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObjectActor* actor = MapFx_ResolveOwner(p->object);
        if (actor == 0) {
            continue;
        }
        u32 val = *actor->CActorState::unk4->getStateData();
        bool rejected = testActorStatus(actor, &val, (int)arg1) == 0;
        if (arg1 == 0x1c && !rejected && actor->CfObject_queryTargetState() == 0) {
            rejected = !rejected;   // rejected is provably 0 here -> becomes 1
        }
        if (options & 2) {
            rejected = !rejected;
        }
        if (rejected) {
            p->field_18 |= 0x70;
            if (options & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// filterActorStatus(2-kind): rebuild the object list keeping only entries whose actor
// fails BOTH arts-state gates (testActorStatus with arg1 and arg2); when
// arg1 == 0x1C and the gates passed, additionally require the embedded move
// sub-object's vtable-0x84 word to be non-zero.
void cf::CfObjEnumList::filterActorStatus(u32 arg1, u32 arg2, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObjectActor* actor = MapFx_ResolveOwner(p->object);
        if (actor == 0) {
            continue;
        }
        bool rejected = false;
        u32 val1 = *actor->CActorState::unk4->getStateData();
        if (testActorStatus(actor, &val1, (int)arg1) == 0) {
            u32 val2 = *actor->CActorState::unk4->getStateData();
            if (testActorStatus(actor, &val2, (int)arg2) == 0) {
                rejected = true;
            }
        }
        if (arg1 == 0x1c && !rejected && actor->CfObject_queryTargetState() == 0) {
            rejected = !rejected;
        }
        if (options & 2) {
            rejected = !rejected;
        }
        if (rejected) {
            p->field_18 |= 0x70;
            if (options & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// filterValueBelow: like filterValueAtLeast but keeps entries whose value() is
// greater-or-equal to the threshold (inverse comparison).
void cf::CfObjEnumList::filterValueBelow(u32 flags, float threshold) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObjectActor* actor = MapFx_ResolveOwner(p->object);
        if (actor == 0) {
            continue;
        }
        float value = actor->CActorParam_getHitRate();
        bool keep = value >= threshold;
        if (flags & 2) {
            keep = !keep;
        }
        if (keep) {
            p->field_18 |= 0x70;
            if (flags & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// filterValueAtLeast: rebuild the object list, keeping only entries whose actor's
// value() compares favourably against a float threshold.  flags bit 1 inverts
// the keep condition; entries that fail get field_18 |= 0x70, and are only
// re-appended when flags bit 0 is set.  The current mObjList.mItems is snapshotted
// to a stack copy first (the count is reloaded from the saved descriptor
// inside the search loop).
void cf::CfObjEnumList::filterValueAtLeast(u32 flags, float threshold) {
    if (mObjList.mCount == 0) {
        return;
    }
    // Rebuild context: snapshot of the array plus a sort descriptor
    // {count, &lbl+8, &lbl, mObjList.mReverse}.  The descriptor stores are never
    // read in retail; taking the array member's address (in the copy below)
    // makes MWCC treat the struct as address-taken, so it keeps the stores
    // and reloads count instead of dead-store-eliminating them.
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObjectActor* actor = MapFx_ResolveOwner(p->object);
        if (actor == 0) {
            continue;
        }
        float value = actor->CActorParam_getHitRate();
        bool keep = value < threshold;
        if (flags & 2) {
            keep = !keep;
        }
        if (keep) {
            p->field_18 |= 0x70;
            if (flags & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// filterValue2Below: like filterValue2AtLeast but keeps entries whose value2() is
// greater-or-equal to the threshold (inverse comparison).
void cf::CfObjEnumList::filterValue2Below(u32 flags, float threshold) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObjectActor* actor = MapFx_ResolveOwner(p->object);
        if (actor == 0) {
            continue;
        }
        float value = actor->CActorParam_getArtsGaugeRatio();
        bool keep = value >= threshold;
        if (flags & 2) {
            keep = !keep;
        }
        if (keep) {
            p->field_18 |= 0x70;
            if (flags & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// filterValue2AtLeast: like filterValueAtLeast but compares value2() (vtable +0x160)
// against the threshold.
void cf::CfObjEnumList::filterValue2AtLeast(u32 flags, float threshold) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObjectActor* actor = MapFx_ResolveOwner(p->object);
        if (actor == 0) {
            continue;
        }
        float value = actor->CActorParam_getArtsGaugeRatio();
        bool keep = value < threshold;
        if (flags & 2) {
            keep = !keep;
        }
        if (keep) {
            p->field_18 |= 0x70;
            if (flags & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// filterNotTargeting: rebuild the object list keeping only entries whose actor's
// embedded move sub-object (vtable 0x4C) does NOT reference the given spot
// AND that the battle manager rejects (CBattleManager::listHasValue == 0).
void cf::CfObjEnumList::filterNotTargeting(u32 spotId, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObjectActor* actor = MapFx_ResolveOwner(p->object);
        if (actor == 0) {
            continue;
        }
        bool rejected = false;
        u32 subId = actor->CObjectParam_getSelfObjectId();
        if (subId != spotId ||
            cf::CBattleManager::getInstance()->listHasValue(actor) == 0) {
            rejected = true;
        }
        if (options & 2) {
            rejected = !rejected;
        }
        if (rejected) {
            p->field_18 |= 0x70;
            if (options & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// filterNotEngaged: rebuild the object list keeping only entries whose actor is
// neither flagged by the player-state word (flags64 bits 1/2 of
// findObjectById(spotId) select the field_3F00 bit test) nor references the
// given spot via the embedded move sub-object (vtable 0x4C).
void cf::CfObjEnumList::filterNotEngaged(u32 spotId, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    cf::CfObject* obj = findObjectById(spotId);
    u32 flags = obj->unk64;
    u32 n = ctx.mCount;
    bool flagBit1 = (flags >> 1) & 1;   // extrwi rD,rS,1,30
    bool flagBit2 = (flags >> 2) & 1;   // extrwi rD,rS,1,29
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObjectActor* actor = MapFx_ResolveOwner(p->object);
        if (actor == 0) {
            continue;
        }
        bool rejected = false;
        if (flagBit1 && (actor->unk64 & 2)) {
            rejected = true;
        } else if (flagBit2 && (actor->unk64 & 4)) {
            rejected = true;
        }
        u32 subId = actor->CObjectParam_getSelfObjectId();
        if (subId == spotId) {
            rejected = true;
        }
        if (options & 2) {
            rejected = !rejected;
        }
        if (rejected) {
            p->field_18 |= 0x70;
            if (options & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// filterHasRival: rebuild the object list keeping only entries whose actor
// has a partner in the battle-manager actor list: a candidate whose
// field_3F10 differs from arg1, whose embedded sub-object (vtable 0x4C) does
// not reference the actor's field_3F10, and who is accepted by
// CBattleManager::listHasValue.  The list walk starts at CBattleManager::getFirstActor() (+0x3E9C)
// and advances via CBattleManager::getNextActor.
void cf::CfObjEnumList::filterHasRival(u32 arg1, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObjectActor* actor = MapFx_ResolveOwner(p->object);
        if (actor == 0) {
            continue;
        }
        // Born before found/cur/cand so MWCC assigns the same saved registers
        // as retail (actorId=r22, found=r21, cur=r20, cand=r19).  The load is
        // only issued inside the partner check below.
        u32 actorId;
        bool found = false;
        // Battle-manager actor list, walked through each actor's
        // CfObjectMove part (null-guarded upcast to cf::CfObject).
        cf::CfObject* cur = cf::CBattleManager::getInstance()->getFirstActor();
        while (cur != 0) {
            cf::CfObjectActor* cand = MapFx_ResolveOwner(cur);
            if (cand == 0 || cand == actor) {
                cur = cf::CBattleManager::getInstance()->getNextActor(cur);
            } else if (cand->field_0x74 == arg1) {
                cur = cf::CBattleManager::getInstance()->getNextActor(cur);
            } else {
                actorId = actor->field_0x74;
                if (actorId == cand->CObjectParam_getSelfObjectId() &&
                    cf::CBattleManager::getInstance()->listHasValue(cand) != 0) {
                    found = true;
                    break;
                }
                cur = cf::CBattleManager::getInstance()->getNextActor(cur);
            }
        }
        if (options & 2) {
            found = !found;
        }
        if (found) {
            p->field_18 |= 0x70;
            if (options & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// filterArtsGroup: rebuild the object list keeping only entries whose actor's
// arts-state gate (testActorStatus, mode 0x806) fails, or whose vf298() battle
// block byte at +0x42 differs from arg1 (or is missing).
void cf::CfObjEnumList::filterArtsGroup(int arg1, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObjectActor* actor = MapFx_ResolveOwner(p->object);
        if (actor == 0) {
            continue;
        }
        u32 val = *actor->CActorState::unk4->getStateData();
        bool rejected = testActorStatus(actor, &val, 0x806) == 0;
        if (!rejected) {
            cf::CAttackParam* blk =
                actor->CActorParam_getBattleStats()->unk50;
            if (blk != 0) {
                if (arg1 != blk->unk42) {
                    rejected = true;
                }
            } else {
                rejected = true;
            }
        }
        if (options & 2) {
            rejected = !rejected;
        }
        if (rejected) {
            p->field_18 |= 0x70;
            if (options & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// filterArtsKind: rebuild the object list keeping only entries whose actor
// fails the arts-state gate testActorStatus(mode 0xA), or whose vf298() battle
// block's +0x3C u16 is not one of {2, 3, 6}.
void cf::CfObjEnumList::filterArtsKind(u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        cf::CfObjectActor* actor = MapFx_ResolveOwner(p->object);
        if (actor == 0) {
            continue;
        }
        bool rejected = true;
        u32 val = *actor->CActorState::unk4->getStateData();
        if (testActorStatus(actor, &val, 0xa) != 0) {
            cf::CAttackParam* blk = actor->CActorParam_getBattleStats()->unk50;
            if (blk != 0) {
                int t = blk->unk3C;
                if (t == 2 || t == 3 || t == 6) {
                    rejected = false;
                }
            }
        }
        if (options & 2) {
            rejected = !rejected;
        }
        if (rejected) {
            p->field_18 |= 0x70;
            if (options & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// removeMarked: rebuild the object list, keeping only entries whose
// field_18 has none of the 0x70 flag bits set.  The current mObjList.mItems is
// snapshotted to a stack context (with the dead sort-descriptor stores the
// retail keeps), then the array is recompacted from index 0.
void cf::CfObjEnumList::removeMarked() {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx.mItems[i];
        if ((p->field_18 & 0x70) == 0) {
            mObjList.push_back(p);
        }
    }
}

// findNextCleanObjectId: search forward from (index + 1) mod count for the first
// entry whose field_18 has none of the 0x70 flag bits set; return its
// objectId, or 0 if the whole cycle is flagged.
u32 cf::CfObjEnumList::findNextCleanObjectId(int index) {
    for (int i = (index + 1) % mObjList.size(); index != i; i = (i + 1) % mObjList.size()) {
        if ((mObjList.mItems[i]->field_18 & 0x70) == 0) {
            return mObjList.mItems[i]->objectId;
        }
    }
    if (mObjList.mItems[index]->field_18 & 0x70) {
        return 0;
    }
    return mObjList.mItems[index]->objectId;
}

// findPrevCleanObjectId: search backward from (index + count - 1) mod count for the
// first entry whose field_18 has none of the 0x70 flag bits set; return its
// objectId, or 0 if the whole cycle is flagged.
u32 cf::CfObjEnumList::findPrevCleanObjectId(int index) {
    for (int i = (index + mObjList.size() - 1) % mObjList.size(); index != i; i = (i + mObjList.size() - 1) % mObjList.size()) {
        if ((mObjList.mItems[i]->field_18 & 0x70) == 0) {
            return mObjList.mItems[i]->objectId;
        }
    }
    if (mObjList.mItems[index]->field_18 & 0x70) {
        return 0;
    }
    return mObjList.mItems[index]->objectId;
}

// us-800fdee4 | probePartnerSegment: list-rebuild partner check.  The `list` param
// is unused (retail never reads r3); aux's position comes from vtable 0x128
// (the bound world MTX34, translation _03/_13/_23) or, if null, vtable 0xAC (plain
// vec3).  The two Ys are nudged by 0.1f and ordered so the first
// arg to ScnRes_SegQueryForward_E348 has the larger Y.  A lazy-initialized 12-float probe
// table (4 diagonal offsets) is added to both corners; any probe hit returns 1.
int probePartnerSegment(cf::CfObjEnumList* list, cf::CfObjectMove* aux,
                             ml::CVec3* spot) {
    if (aux == 0) {
        return 1;
    }
    ml::CVec3 objPos;
    ml::CVec3 spotPos;
    ml::CVec3 zero;
    f32 z = spot->z;
    f32 y = spot->y;
    f32 x = spot->x;
    spotPos.set(x, y, z);
    ml::CMat34* mtx = aux->CfObject_getSubPosWord();
    if (mtx != 0) {
        ml::CVec3 trans = mtx->getTranslation();
        objPos = trans;
    } else {
        objPos = *aux->CfObject_getPosVector();
    }
    spotPos.y += 0.1f;
    objPos.y += 0.1f;
    const ml::CVec3* high = &objPos;
    const ml::CVec3* low = &spotPos;
    if (spotPos.y > objPos.y) {
        high = &spotPos;
        low = &objPos;
    }
    if (ScnRes_SegQueryForward_E348(high, low, 0x44A45, 0, 0) == 0) {
        return 1;
    }
    ml::CVec3::sub(zero, *high, *high);
    static const ml::CVec3 offsets[4] = {
        ml::CVec3(1.0f, 0.0f, 1.0f),
        ml::CVec3(-1.0f, 0.0f, 1.0f),
        ml::CVec3(-1.0f, 0.0f, -1.0f),
        ml::CVec3(1.0f, 0.0f, -1.0f),
    };
    for (int i = 0; i < 4; i++) {
        ml::CVec3 start = offsets[i] + *high;
        ml::CVec3 end = offsets[i] + *low;
        if (ScnRes_SegQueryForward_E348(&start, &end, 0x44A45, 0, 0) == 0) {
            return 1;
        }
    }
    return 0;
}

