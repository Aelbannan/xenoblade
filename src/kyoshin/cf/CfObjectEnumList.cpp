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
#include "kyoshin/cf/CfObjectManager.hpp"
#include "monolib/core/CView.hpp"       // real CView viewport/frame members
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
namespace cf { class CfCamFollow; }

// OBJ_LIST sort key: the entry's mSortValue, negated for a reverse sort.
float cf::CfObjEnumList::OBJ_LIST::value(int idx) {
    if (mReverse == 1) {
        return -mItems[idx]->mSortValue;
    }
    return mItems[idx]->mSortValue;
}

cf::CfObjEnumList::CfObjEnumList() {
    reserve(mtl::MemManager::getHandleMEM1(), 702);
    mScene = nullptr;
    mType = 0;
    mOptions = 0;
}

// appendEnumEntries: append a copy of every source-list entry to this list and
// point a new mObjList.mItems slot at it.
void cf::CfObjEnumList::appendEnumEntries(cf::CfObjEnumList* src) {
    for (u32 i = 0; i < src->mObjList.mCount; i++) {
        mObjInfo.push_back(*src->mObjList[i]);
        // Post-increment: single mObjList.mCount load feeds both the slot address
        // and the stored-back count (a separate count statement would force
        // an aliasing reload).
        mObjList.push_back(&mObjInfo.back());
    }
}

// Collects the objects that `kind` asks for. 0 empties the list; the values from 0x80000000 on are presets.
void cf::CfObjEnumList::startEnumObjects(u32 kind, u32 options) {
    mObjList.mCount = 0;
    mObjInfo.mCount = 0;
    if (kind == 0) {
        return;
    }
    switch (kind) {
    case ENUM_BATTLE_ENE:
        mType = ENUM_ENE;
        mOptions = ENUM_OPT_VISIBLE | ENUM_OPT_ALIVE | ENUM_OPT_IN_BATTLE;
        break;
    case ENUM_BATTLE_NPC:
        mType = ENUM_NPC;
        mOptions = ENUM_OPT_VISIBLE | ENUM_OPT_ALIVE | ENUM_OPT_IN_BATTLE;
        break;
    case ENUM_BATTLE_ENE_2:
        mType = ENUM_ENE;
        mOptions = ENUM_OPT_VISIBLE | ENUM_OPT_ALIVE | ENUM_OPT_IN_BATTLE;
        break;
    case ENUM_TARGET_ENE:
        mType = ENUM_ENE;
        mOptions = ENUM_OPT_VISIBLE | ENUM_OPT_ALIVE;
        break;
    case ENUM_TARGET_ANY:
        mType = ENUM_ENE | ENUM_NPC | ENUM_POINT | ENUM_TBOX;
        mOptions = ENUM_OPT_VISIBLE | ENUM_OPT_ALIVE | ENUM_OPT_BIT_15;
        break;
    default:
        mType = kind;
        mOptions = options;
        break;
    }
    runEnumObjects(mType, mOptions);
}

// name-guess: the tests that all kinds of objects share. options: 1 = also objects that are not ready, 2 = only
// visible ones.
static inline void rejectHidden(bool& rejected, cf::CfObject* object, u32 options) {
    if (!rejected && !(options & cf::CfObjEnumList::ENUM_OPT_NOT_READY) && !object->isReady()) {
        rejected = true;
    }
    if (!rejected && (options & cf::CfObjEnumList::ENUM_OPT_VISIBLE) && (!object->isVisible() ||
        0.0f != object->getTransparency())) {
        rejected = true;
    }
}

// name-guess: the same for actors, which can also fade in or have their model hidden.
static inline void rejectHiddenActor(bool& rejected, cf::CfObject* object, cf::CfObjectActor* actor, u32 options) {
    if (!rejected && !(options & cf::CfObjEnumList::ENUM_OPT_NOT_READY) && !object->isReady()) {
        rejected = true;
    }
    if (!rejected && (options & cf::CfObjEnumList::ENUM_OPT_VISIBLE) &&
        (!actor->isVisible() || 0.0f != actor->getTransparency() || 1.0f != actor->getAppearAlpha() ||
         !actor->isModelShown())) {
        rejected = true;
    }
}

// name-guess: the tests for the actors of a battle.
static inline void rejectBattleActor(bool& rejected, cf::CfObject* object, cf::CfObjectActor* actor, u32 options) {
    rejectHiddenActor(rejected, object, actor, options);
    if (!rejected && (options & cf::CfObjEnumList::ENUM_OPT_SKIP_E5) && actor->isStatusActive(0xE5)) {
        rejected = true;
    }
    if (!rejected && (options & cf::CfObjEnumList::ENUM_OPT_SKIP_E6)) {
        if (actor->isStatusActive(0xE6)) {
            rejected = true;
        } else if (actor->mTarget[0] == nullptr || !actor->mTarget[0]->isSpeedAbove()) {
            rejected = true;
        }
    }
    if (!rejected && (options & cf::CfObjEnumList::ENUM_OPT_ALIVE)) {
        if (actor->isDead()) {
            rejected = true;
        }
        if (actor->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD)) {
            rejected = true;
        }
    }
    if (!rejected && (options & cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN) && actor->isDead() &&
        actor->mTarget[0]->hasReachedEnd(0)) {
        rejected = true;
    }
    if (!rejected && (options & cf::CfObjEnumList::ENUM_OPT_IN_BATTLE) &&
        !cf::CBattleManager::getInstance()->isBattleMember(actor)) {
        rejected = true;
    }
}

void cf::CfObjEnumList::runEnumObjects(int flags, u32 options) {
    cf::CfObject* object;

    if (flags == 0) {
        return;
    }

    if (flags & ENUM_ALL) {
        getInstance();
        object = gmFirstObject();
        while (object != nullptr) {
            bool rejected = false;
            if (!(options & ENUM_OPT_NOT_READY) && !object->isReady()) {
                rejected = true;
            }
            if (!rejected && (options & ENUM_OPT_VISIBLE)) {
                if (!object->isVisible() ||
                    0.0f != object->getTransparency()) {
                    rejected = true;
                }
                if (!rejected && flags == ENUM_NPC &&
                    (object->getAppearAlpha() < 1.0f ||
                     (object->mObjectFlags & (cf::CfObject::OBJ_FADE_OUT | cf::CfObject::OBJ_DISAPPEAR)))) {
                    rejected = true;
                }
            }
            if (rejected) {
                getInstance();
                object = gmNextObject(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = gmNextObject(object);
        }
        return;
    } else if (flags & ENUM_TARGET) {
        u32 id = cf::CfObjectSelectorData::getInstance()->mPrimary.mResult;
        if (id != 0) {
            cf::CfObject* object = findObjectById(id);
            addObject(object);
        }
        flags &= ~ENUM_TARGET;
    } else if (flags & ENUM_LEADER) {
        cf::CfObject* object = cf::CfGameManager::getPlayer(0);
        if (object != nullptr) {
            addObject(object);
        }
        flags &= ~ENUM_LEADER;
    } else if (flags & ENUM_TARGET_OR_LEADER) {
        this->runEnumObjects(ENUM_TARGET, options);
        if (this->mObjList.mCount == 0) {
            this->runEnumObjects(ENUM_LEADER, options);
        }
        flags &= ~ENUM_TARGET_OR_LEADER;
    } else if (flags & ENUM_PC) {
        getInstance();
        object = firstPcObject();
        while (object != nullptr) {
            bool rejected = false;
            cf::CfObjectActor* actor = getObjectActor(object);
            if (!(object->mKindFlags & cf::CfObject::KIND_PC)) {
                rejected = true;
            }
            rejectHiddenActor(rejected, object, actor, options);
            if (!rejected && (options & ENUM_OPT_SKIP_E5) &&
                actor->isStatusActive(0xE5)) {
                rejected = true;
            }
            if (!rejected && (options & ENUM_OPT_SKIP_E6)) {
                if (actor->isStatusActive(0xE6)) {
                    rejected = true;
                } else if (actor->mTarget[0] == nullptr ||
                           !actor->mTarget[0]->isSpeedAbove()) {
                    rejected = true;
                }
            }
            if (!rejected && (options & ENUM_OPT_ALIVE)) {
                if (actor->isDead()) {
                    rejected = true;
                }
                if (actor->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD)) {
                    rejected = true;
                }
            }
            if (!rejected && (options & ENUM_OPT_NOT_FALLEN) &&
                actor->isDead()) {
                rejected = true;
            }
            if (rejected) {
                getInstance();
                object = nextPcObject(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = nextPcObject(object);
        }
        flags &= ~ENUM_PC;
    } else if (flags & ENUM_MEMBER_2) {
        cf::CfObject* object = cf::CfGameManager::getPlayer(1);
        if (object != nullptr) {
            addObject(object);
        }
        flags &= ~ENUM_MEMBER_2;
    } else if (flags & ENUM_MEMBER_3) {
        cf::CfObject* object = cf::CfGameManager::getPlayer(2);
        if (object != nullptr) {
            addObject(object);
        }
        flags &= ~ENUM_MEMBER_3;
    } else if (flags & ENUM_MAP) {
        getInstance();
        object = firstMapObject();
        while (object != nullptr) {
            bool rejected = false;
            if (!(object->mKindFlags & cf::CfObject::KIND_MAP)) {
                rejected = true;
            }
            rejectHidden(rejected, object, options);
            if (rejected) {
                getInstance();
                object = nextMapObject(object);
                continue;
            }
            addObject(object);
            break;
        }
        flags &= ~ENUM_MAP;
    } else if (flags & ENUM_ENE) {
        getInstance();
        object = firstEneObject();
        while (object != nullptr) {
            bool rejected = false;
            cf::CfObjectActor* actor = getObjectActor(object);
            if (!(object->mKindFlags & cf::CfObject::KIND_ENE)) {
                rejected = true;
            }
            if (!rejected && (actor->mActorFlags & cf::CActorParam::ACTOR_FLAG_NOT_LISTED)) {
                rejected = true;
            }
            if (!rejected && !(options & ENUM_OPT_NOT_READY) &&
                (!object->isReady() ||
                 (actor->mActorFlags & cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE))) {
                rejected = true;
            }
            if (!rejected && (options & ENUM_OPT_VISIBLE) &&
                (!actor->isVisible() ||
                 1.0f != actor->getAppearAlpha() ||
                 !actor->isModelShown())) {
                rejected = true;
            }
            if (!rejected && (options & ENUM_OPT_SKIP_E5) &&
                actor->isStatusActive(0xE5)) {
                rejected = true;
            }
            if (!rejected && (options & ENUM_OPT_SKIP_E6)) {
                if (actor->isStatusActive(0xE6)) {
                    rejected = true;
                } else if (actor->mTarget[0] == nullptr ||
                           !actor->mTarget[0]->isSpeedAbove()) {
                    rejected = true;
                }
            }
            if (!rejected && (options & ENUM_OPT_ALIVE)) {
                if (actor->isDead()) {
                    rejected = true;
                }
                if (actor->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD)) {
                    rejected = true;
                }
            }
            if (!rejected && (options & ENUM_OPT_NOT_FALLEN) &&
                actor->isDead() && actor->mTarget[0]->hasReachedEnd(0)) {
                rejected = true;
            }
            if (!rejected && (options & ENUM_OPT_IN_BATTLE) &&
                !cf::CBattleManager::getInstance()->isBattleMember(actor)) {
                rejected = true;
            }
            if (rejected) {
                getInstance();
                object = nextEneObject(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = nextEneObject(object);
        }
        flags &= ~ENUM_ENE;
    } else if (flags & ENUM_BIT_22) {
        getInstance();
        object = firstEneObject();
        while (object != nullptr) {
            bool rejected = false;
            cf::CfObjectActor* actor = getObjectActor(object);
            if (!(object->mKindFlags & cf::CfObject::KIND_ENE)) {
                rejected = true;
            }
            if (!rejected && !(actor->mActorFlags & cf::CActorParam::ACTOR_FLAG_NOT_LISTED)) {
                rejected = true;
            }
            if (!rejected && !(options & ENUM_OPT_NOT_READY) &&
                (!object->isReady() ||
                 (actor->mActorFlags & cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE))) {
                rejected = true;
            }
            if (!rejected && (options & ENUM_OPT_VISIBLE) &&
                (!actor->isVisible() ||
                 1.0f != actor->getAppearAlpha() ||
                 !actor->isModelShown())) {
                rejected = true;
            }
            if (!rejected && (options & ENUM_OPT_IN_BATTLE) &&
                !cf::CBattleManager::getInstance()->isBattleMember(actor)) {
                rejected = true;
            }
            if (rejected) {
                getInstance();
                object = nextEneObject(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = nextEneObject(object);
        }
        flags &= ~ENUM_BIT_22;
    } else if (flags & ENUM_NPC) {
        getInstance();
        object = firstNpcObject();
        while (object != nullptr) {
            bool rejected = false;
            cf::CfObjectMove* move =
                getMoveObject(object);
            if (!(object->mKindFlags & cf::CfObject::KIND_NPC)) {
                rejected = true;
            }
            if (!rejected && !(options & ENUM_OPT_NOT_READY) && !object->isReady()) {
                rejected = true;
            }
            if (!rejected && (options & ENUM_OPT_VISIBLE) &&
                (!move->isVisible() || 0.0f != move->getTransparency() ||
                 1.0f != move->getAppearAlpha() || !move->isModelShown())) {
                rejected = true;
            }
            if (rejected) {
                getInstance();
                object = nextNpcObject(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = nextNpcObject(object);
        }
        flags &= ~ENUM_NPC;
    } else if (flags & ENUM_OBJ) {
        getInstance();
        object = firstObjKindObject();
        while (object != nullptr) {
            bool rejected = false;
            if (!(object->mKindFlags & cf::CfObject::KIND_OBJ)) {
                rejected = true;
            }
            rejectHidden(rejected, object, options);
            if (rejected) {
                getInstance();
                object = nextObjKindObject(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = nextObjKindObject(object);
        }

        getInstance();
        object = firstEneObject();
        while (object != nullptr) {
            bool rejected = false;
            cf::CfObjectActor* actor = getObjectActor(object);
            if (!(object->mKindFlags & cf::CfObject::KIND_ENE)) {
                rejected = true;
            }
            if (!rejected && !(actor->mActorFlags & cf::CActorParam::ACTOR_FLAG_NOT_LISTED)) {
                rejected = true;
            }
            if (!rejected && !(options & ENUM_OPT_NOT_READY) && !object->isReady()) {
                rejected = true;
            }
            if (!rejected && (options & ENUM_OPT_VISIBLE) &&
                (!actor->isVisible() || 0.0f != actor->getTransparency() ||
                 1.0f != actor->getAppearAlpha() || !actor->isModelShown())) {
                rejected = true;
            }
            if (rejected) {
                getInstance();
                object = nextEneObject(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = nextEneObject(object);
        }
        flags &= ~ENUM_OBJ;
    } else if (flags & ENUM_EFFECT) {
        getInstance();
        object = firstEffectObject();
        while (object != nullptr) {
            bool rejected = false;
            if (!(object->mKindFlags & cf::CfObject::KIND_EFFECT)) {
                rejected = true;
            }
            rejectHidden(rejected, object, options);
            if (rejected) {
                getInstance();
                object = nextEffectObject(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = nextEffectObject(object);
        }
        flags &= ~ENUM_EFFECT;
    } else if (flags & ENUM_POINT) {
        getInstance();
        object = firstAreaObject();
        while (object != nullptr) {
            bool rejected = false;
            if (!(object->mKindFlags & cf::CfObject::KIND_POINT) &&
                !(object->mKindFlags & cf::CfObject::KIND_ATTR)) {
                rejected = true;
            }
            rejectHidden(rejected, object, options);
            if (!rejected && (options & ENUM_OPT_BIT_15) &&
                (u16)(object->mDataIndex + 0xFED1) <= 1) {
                rejected = true;
            }
            if (!rejected) {
                bool unavailable = getGameFlag(FLAG_TUTORIAL_MAP) == 0;
                if (unavailable) {
                    cf::CfObjectColl* coll = toCollObject(object);
                    if (coll != nullptr && coll->getKind() == cf::CfObjectColl::AREA_WARP) {
                        rejected = true;
                    }
                }
            }
            if (rejected) {
                getInstance();
                object = nextAreaObject(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = nextAreaObject(object);
        }
        flags &= ~ENUM_POINT;
    } else if (flags & ENUM_TBOX) {
        getInstance();
        object = firstTboxObject();
        while (object != nullptr) {
            bool rejected = false;
            if (!(object->mKindFlags & cf::CfObject::KIND_TBOX)) {
                rejected = true;
            }
            rejectHidden(rejected, object, options);
            if (rejected) {
                getInstance();
                object = nextTboxObject(object);
                continue;
            }
            addObject(object);
            getInstance();
            object = nextTboxObject(object);
        }
        flags &= ~ENUM_TBOX;
    } else if (flags & ENUM_FIGHTER) {
        cf::CBattleManager* manager = cf::CBattleManager::getInstance();
        cf::CfObjectActor* source =
            manager->getFirstActor();
        object = source;
        while (object != nullptr) {
            bool rejected = false;
            cf::CfObjectActor* actor = getObjectActor(object);
            rejectBattleActor(rejected, object, actor, options);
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
        flags &= ~ENUM_FIGHTER;
    } else if (flags & ENUM_FIGHTER_PC) {
        cf::CBattleManager* manager = cf::CBattleManager::getInstance();
        cf::CfObjectActor* source =
            manager->getFirstActor();
        object = source;
        while (object != nullptr) {
            bool rejected = false;
            cf::CfObjectActor* actor = getObjectActor(object);
            if (!(object->mKindFlags & cf::CfObject::KIND_PC)) {
                rejected = true;
            }
            rejectBattleActor(rejected, object, actor, options);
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
        flags &= ~ENUM_FIGHTER_PC;
    } else if (flags & ENUM_FIGHTER_NOT_ENE) {
        cf::CBattleManager* manager = cf::CBattleManager::getInstance();
        cf::CfObjectActor* source =
            manager->getFirstActor();
        object = source;
        while (object != nullptr) {
            bool rejected = false;
            cf::CfObjectActor* actor = getObjectActor(object);
            if (object->mKindFlags & cf::CfObject::KIND_ENE) {
                rejected = true;
            }
            rejectBattleActor(rejected, object, actor, options);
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
        flags &= ~ENUM_FIGHTER_NOT_ENE;
    } else if (flags & ENUM_FIGHTER_NOT_NPC) {
        cf::CBattleManager* manager = cf::CBattleManager::getInstance();
        cf::CfObjectActor* source =
            manager->getFirstActor();
        object = source;
        while (object != nullptr) {
            bool rejected = false;
            getMoveObject(object);
            if (object->mKindFlags & cf::CfObject::KIND_NPC) {
                rejected = true;
            }
            if (!rejected && !(options & ENUM_OPT_NOT_READY) && !object->isReady()) {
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
        flags &= ~ENUM_FIGHTER_NOT_NPC;
    } else {
        return;
    }

    this->runEnumObjects(flags, options);
}

// Appends the object with the id. Its entry is filled in part, the rest is what the stack holds.
void cf::CfObjEnumList::appendObjectById(int objectId) {
    cf::CfObject* obj = findObjectById(objectId);
    if (obj == nullptr) {
        return;
    }
    addObject(obj);
}

// findFirstCleanObjectId: find the first entry (cycling from index 0 through
// count-1) whose mMarks has none of the 0x70 flag bits set; return its
// objectId, or 0 if every entry is flagged.
u32 cf::CfObjEnumList::findFirstCleanObjectId() {
    u32 count = mObjList.size();
    if (count == 0) {
        return 0;
    }
    int last = count - 1;
    for (int i = (last + 1) % count; last != i; i = (i + 1) % mObjList.size()) {
        if ((mObjList[i]->mMarks & MARK_REJECTED) == 0) {
            return mObjList[i]->objectId;
        }
    }
    if (mObjList[last]->mMarks & MARK_REJECTED) {
        return 0;
    }
    return mObjList[last]->objectId;
}

u32 cf::CfObjEnumList::getObjectIdAt(int index) {
    return mObjList[index]->objectId;
}

cf::CfObject* cf::CfObjEnumList::getObjectAt(u32 idx) {
    return mObjList[idx]->object;
}

cf::CfObjEnumList::sObjInfo* cf::CfObjEnumList::getEntryAt(int index) {
    return mObjList[index];
}

// Sorts by the distance from `spot`, nearest first.
void cf::CfObjEnumList::sortEntriesByDistance(ml::CVec3* spot) {
    if (mObjList.mCount < 2) {
        return;
    }
    for (u32 i = 0; i < mObjList.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = mObjList[i];
        ml::CVec3 delta = *p->object->getPosVector() - *spot;
        p->mSortValue = PSVECMag(delta);
    }
    mObjList.mReverse = 0;
    mObjList.sort(0, mObjList.mCount - 1);
}

// Orders the entries by their place on the screen from left to right, turned so that the one nearest to the middle
// (marked ones left out) comes first.
void cf::CfObjEnumList::sortEntriesByScreenX() {
    if (mObjList.mCount < 2) {
        return;
    }
    CView* vf = mScene->getView(0);
    CScnItemCamera* pose = mScene->findCamera(0);

    // Pass 1: view-space transform of each entry without the bit-0 mark.
    for (u32 i = 0; i < mObjList.mCount; i++) {
        cf::CfObject* obj = mObjList[i]->object;
        cf::CfObjEnumList::sObjInfo* p = mObjList[i];
        if ((p->mMarks & MARK_DONE) != 0) {
            continue;
        }
        ml::CMat34* blk = obj->findNodeMatrix("move");
        ml::CVec3 center = blk != nullptr ? blk->getTranslation()
                                 : *obj->getPosVector();
        CamMan_ProjectToScreen(&p->mScreenPos, pose, center);
        p->mMarks |= MARK_DONE;
    }

    // Pass 2: sort value = view-space x - frame origin/2.  The halved origin
    // stays an int; the int->float conversion happens inside the loop.
    s16 half = vf->getRect().mSize.x / 2;
    for (u32 i = 0; i < mObjList.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = mObjList[i];
        p->mSortValue = p->mScreenPos.x - (float)half;
    }

    // Pass 3: quicksort the embedded sortable list.
    mObjList.mReverse = 0;
    mObjList.sort(0, mObjList.mCount - 1);

    // Pass 4: find the unmarked entry nearest the screen centre (smallest
    // |sort value|, truncated to int), seeded from entry 0.
    int nearest = (int)ml::math::abs(mObjList[0]->mSortValue);
    u32 start = 0;
    for (u32 i = 0; i < mObjList.mCount; i++) {
        if (mObjList[i]->mMarks & MARK_REJECTED) {
            continue;
        }
        float c = ml::math::abs(mObjList[i]->mSortValue);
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
        mObjList.push_back(ctx[(start + i) % ctx.mCount]);
    }
}

// Sorts the list by HP.
void cf::CfObjEnumList::resortByActorValue() {
    if (mObjList.mCount < 2) {
        return;
    }
    for (u32 i = 0; i < mObjList.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = mObjList[i];
        cf::CfObjectActor* actor = getObjectActor(p->object);
        if (actor != nullptr) {
            p->mSortValue = actor->getHp();
        }
    }
    mObjList.mReverse = 1;
    mObjList.sort(0, mObjList.mCount - 1);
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
    mScene = scene;
    u32 count = mObjList.mCount;
    if (count == 0) {
        return;
    }
    CScnItemCamera* camera = scene->findCamera(0);
    CView* view = scene->getView(0);
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    for (u32 i = 0; i < ctx.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObject* obj = p->object;
        ml::CVec3 points[2];
        ml::CMat34* mtx = obj->getMoveNodeMatrix();
        ml::CVec3& screenPos = p->mScreenPos;
        if (mtx != nullptr) {
            ml::CVec3 pos = mtx->getTranslation();
            points[0] = pos;
            points[1] = pos;
            points[1].y = obj->getPosVector()->y +
                          (points[1].y - obj->getPosVector()->y) * 0.2f;
        } else {
            points[0] = *obj->getPosVector();
            points[1] = points[0];
        }
        int visible;
        for (int k = 0; k < 2; k++) {
            visible = CamMan_ProjectToScreen(&screenPos, camera, points[k]);
            p->mMarks |= MARK_DONE;
            if (visible) {
                ml::CRect16 rect;
                rect = view->getRect();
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
                if (ScnColi_QuerySegment(&camera->mTransform.mPrevPos, &raised, 0x44A45,
                                                0, 0) != 0) {
                    visible = false;
                }
                if (visible) {
                    visible = sColiManager->querySegment(&camera->mTransform.mPrevPos,
                                               &points[k], 1, nullptr) == 0;
                }
            }
            if (visible) {
                break;
            }
        }
        bool rejected = !visible;
        if (options & ENUM_OPT_VISIBLE) {
            rejected = !rejected;
        }
        if (rejected) {
            p->mMarks |= MARK_HIDDEN;
            if (options & ENUM_OPT_NOT_READY) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// Marks (0x10) and drops the entries that something hides from `eye`. options: 1 keeps the marked ones in the list, 2
// turns the choice round.
void cf::CfObjEnumList::filterLineOfSight(ml::CVec3* eye, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObject* objView =
            p->object;
        ml::CMat34* v = objView->getEffectPointMatrix(0x64);
        if (v == nullptr) {
            v = objView->getMoveNodeMatrix();
        }
        ml::CVec3 pos = v != nullptr ? v->getTranslation() : *objView->getPosVector();
        bool flag = false;
        if (ScnColi_QuerySegment(eye, &pos, 0x44A45, 0, 0) != 0) {
            flag = true;
        }
        if (!flag) {
            flag |= sColiManager->querySegment(&pos, eye, 1, nullptr);
        }
        if (options & ENUM_OPT_VISIBLE) {
            flag = !flag;
        }
        if (flag) {
            p->mMarks |= MARK_HIDDEN;
            if (options & ENUM_OPT_NOT_READY) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// Marks (0x20) and drops the entries that are farther than `threshold` from `spot`. options: 1 keeps the marked ones in
// the list, 2 turns the choice round, 8 also needs a free line to `spot`.
void cf::CfObjEnumList::filterInRange(ml::CVec3* spot, u32 options,
                    float threshold) {
    if (mObjList.mCount == 0) {
        return;
    }
    // The list is copied and filled again from the copy.
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    for (u32 i = 0; i < ctx.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObject* obj = p->object;
        cf::CfObjectMove* aux = getMoveObject(obj);
        // Three stacked delta temps (address-taken array keeps the middle
        // dead copy alive): VEC3Sub fills slot 0, scalar copies fill slots
        // 1 and 2, PSVECMag consumes slot 2.
        ml::CVec3 diff;
        diff.set(*obj->getPosVector() - *spot);
        p->mSortValue = PSVECMag(diff);
        if (aux != nullptr) {
            float radius = aux->mColi.mBodySize.x;
            p->mSortValue -= radius;
        }
        bool rejected = p->mSortValue > threshold;
        if ((obj->mObjectFlags & cf::CfObject::OBJ_DISTANCE_TO_BODY) && rejected && aux != nullptr) {
            rejected = aux->mColi.touchesSphere(*spot, threshold) == 0;
        }
        if (!rejected && (options & 8)) {
            rejected = probePartnerSegment(aux, spot) == 0;
        }
        if (options & ENUM_OPT_VISIBLE) {
            rejected = !rejected;
        }
        if (rejected) {
            p->mMarks |= MARK_OUT_OF_RANGE;
            if (options & ENUM_OPT_NOT_READY) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// Marks (0x40) and drops the entries that are not within the distance and the angle `cone` around `angleOffset`, seen
// from `spot`. flags: 1 keeps the marked ones in the list, 2 turns the choice round, 8 also needs a free line to
// `spot`.
void cf::CfObjEnumList::rebuildByDistanceCone(ml::CVec3* spot, u32 flags,
                   float range, float cone, float angleOffset) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    for (u32 i = 0; i < ctx.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObject* obj = p->object;
        float targetDist = range;
        cf::CfObjectMove* aux = getMoveObject(obj);
        if (aux != nullptr) {
            targetDist += aux->mColi.mBodySize.x;
        }
        // Entries outside the cone are marked 0x40.
        bool rejected = !isInCone(*obj->getPosVector(), targetDist,
                                  cone, angleOffset, *spot);
        // Precise aux-side cone probe rescues coarse rejections (accept on
        // nonzero); the FD3FC fallback double-checks coarse acceptances
        // (reject on zero).
        if ((obj->mObjectFlags & cf::CfObject::OBJ_DISTANCE_TO_BODY) && rejected && aux != nullptr) {
            rejected = aux->mColi.touchesCone(*spot, range, cone, angleOffset) == 0;
        }
        if (!rejected && (flags & 8)) {
            rejected = probePartnerSegment(aux, spot) == 0;
        }
        if (flags & 2) {
            rejected = !rejected;
        }
        if (rejected) {
            p->mMarks |= MARK_OUT_OF_CONE;
            if (flags & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// As rebuildByDistanceCone, but an entry may be in either of two cones.
void cf::CfObjEnumList::rebuildByDualCone(ml::CVec3* spot, u32 flags,
                   float range, float cone, float angleOffset,
                   float cone2, float angleMax) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    for (u32 i = 0; i < ctx.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObject* obj = p->object;
        float targetDist = range;
        cf::CfObjectMove* aux = getMoveObject(obj);
        if (aux != nullptr) {
            targetDist += aux->mColi.mBodySize.x;
        }
        // Entries outside both cones are marked 0x40.
        bool rejected = !isInCone(*obj->getPosVector(), targetDist,
                                  cone, angleOffset, *spot);
        if (rejected) {
            rejected = !isInCone(*obj->getPosVector(), targetDist,
                                 cone2, angleMax, *spot);
        }
        if ((obj->mObjectFlags & cf::CfObject::OBJ_DISTANCE_TO_BODY) && rejected && aux != nullptr) {
            // Both cone pairs must miss for the entry to stay rejected.
            rejected = aux->mColi.touchesCone(*spot, range, cone, angleOffset) == 0 &&
                       aux->mColi.touchesCone(*spot, range, cone2, angleMax) == 0;
        }
        if (!rejected && (flags & 8)) {
            rejected = probePartnerSegment(aux, spot) == 0;
        }
        if (flags & 2) {
            rejected = !rejected;
        }
        if (rejected) {
            p->mMarks |= MARK_OUT_OF_CONE;
            if (flags & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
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

// Marks (0x70) and drops the entries that are farther than `threshold` from a line in the direction `angle`, which runs
// from `threshold` to `range` in front of `spot`. options as in rebuildByDistanceCone.
void cf::CfObjEnumList::filterInSweep(ml::CVec3* spot, float range,
                    float threshold, float angle, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;

    ml::CVec3 pa = ml::CMat33().setRotY(angle) * ml::CVec3(0.0f, 0.0f, threshold) + *spot;
    ml::CVec3 pb = ml::CMat33().setRotY(angle) * ml::CVec3(0.0f, 0.0f, range) + *spot;

    for (u32 i = 0; i < ctx.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObject* obj = p->object;
        cf::CfObjectMove* aux = getMoveObject(obj);
        float dist = distToSegmentXZ(*obj->getPosVector(), pa, pb);
        if (aux != nullptr) {
            dist -= aux->mColi.mBodySize.x;
        }
        bool hit = dist <= threshold;
        bool rejected = !hit;
        if ((obj->mObjectFlags & cf::CfObject::OBJ_DISTANCE_TO_BODY) && rejected) {
            cf::CfObjectMove* aux2 = getMoveObject(obj);
            if (aux2 != nullptr) {
                rejected = aux2->mColi.touchesPath(pa, pb, threshold) == 0;
            }
        }
        if (!rejected && (options & 8)) {
            rejected = probePartnerSegment(aux, spot) == 0;
        }
        if (options & ENUM_OPT_VISIBLE) {
            rejected = !rejected;
        }
        if (rejected) {
            p->mMarks |= MARK_REJECTED;
            if (options & ENUM_OPT_NOT_READY) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// filterBattleStatus: rebuild the object list filtering entries through the
// arts-state gate: getObjectActor(object) then the actor's CBattleState status test.
// flags bit 1 inverts the accept decision; accepted entries get the 0x70
// mark and are only re-appended when flags bit 0 is set.
void cf::CfObjEnumList::filterBattleStatus(u32 tag, u32 flags) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    cf::CfObjEnumList::sObjInfo** it = &ctx[0];
    u32 invert = flags & 2;       // accept-hit instead of reject-hit
    u32 appendMarked = flags & 1; // re-append 0x70-marked entries
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; ++it, i++) {
        cf::CfObjEnumList::sObjInfo* p = *it;
        cf::CfObjectActor* actor = getObjectActor(p->object);
        if (actor == nullptr) {
            continue;
        }
        int hit = actor->isStatusActive(tag);
        bool ok = hit == 0;
        if (invert) {
            ok = !ok;
        }
        if (ok) {
            p->mMarks |= MARK_REJECTED;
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
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObjectActor* actor = getObjectActor(p->object);
        if (actor == nullptr) {
            continue;
        }
        bool rejected = false;
        if (actor->isStatusActive(tag1) == 0 &&
            actor->isStatusActive(tag2) == 0) {
            rejected = true;
        }
        if (options & ENUM_OPT_VISIBLE) {
            rejected = !rejected;
        }
        if (rejected) {
            p->mMarks |= MARK_REJECTED;
            if (options & ENUM_OPT_NOT_READY) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// Marks (0x70) and drops the actors that are not in the status `kind`; for 0x1C their action must have ended, too. The
// options are those of filterInRange, here and below.
void cf::CfObjEnumList::filterActorStatus(u32 kind, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObjectActor* actor = getObjectActor(p->object);
        if (actor == nullptr) {
            continue;
        }
        bool rejected = actor->hasActorStatus((int)kind) == 0;
        if (kind == 0x1c && !rejected && actor->isActEnd() == 0) {
            rejected = !rejected;   // rejected is provably 0 here -> becomes 1
        }
        if (options & ENUM_OPT_VISIBLE) {
            rejected = !rejected;
        }
        if (rejected) {
            p->mMarks |= MARK_REJECTED;
            if (options & ENUM_OPT_NOT_READY) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// Marks and drops the actors that are in neither of the two statuses.
void cf::CfObjEnumList::filterActorStatus(u32 kind1, u32 kind2, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObjectActor* actor = getObjectActor(p->object);
        if (actor == nullptr) {
            continue;
        }
        bool rejected = false;
        if (actor->hasActorStatus((int)kind1) == 0) {
            if (actor->hasActorStatus((int)kind2) == 0) {
                rejected = true;
            }
        }
        if (kind1 == 0x1c && !rejected && actor->isActEnd() == 0) {
            rejected = !rejected;
        }
        if (options & ENUM_OPT_VISIBLE) {
            rejected = !rejected;
        }
        if (rejected) {
            p->mMarks |= MARK_REJECTED;
            if (options & ENUM_OPT_NOT_READY) {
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
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObjectActor* actor = getObjectActor(p->object);
        if (actor == nullptr) {
            continue;
        }
        float value = actor->getHpRatio();
        bool keep = value >= threshold;
        if (flags & 2) {
            keep = !keep;
        }
        if (keep) {
            p->mMarks |= MARK_REJECTED;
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
// the keep condition; entries that fail get mMarks |= MARK_REJECTED, and are only
// re-appended when flags bit 0 is set.  The current mObjList.mItems is snapshotted
// to a stack copy first (the count is reloaded from the saved descriptor
// inside the search loop).
void cf::CfObjEnumList::filterValueAtLeast(u32 flags, float threshold) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObjectActor* actor = getObjectActor(p->object);
        if (actor == nullptr) {
            continue;
        }
        float value = actor->getHpRatio();
        bool keep = value < threshold;
        if (flags & 2) {
            keep = !keep;
        }
        if (keep) {
            p->mMarks |= MARK_REJECTED;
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
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObjectActor* actor = getObjectActor(p->object);
        if (actor == nullptr) {
            continue;
        }
        float value = actor->getTpRatio();
        bool keep = value >= threshold;
        if (flags & 2) {
            keep = !keep;
        }
        if (keep) {
            p->mMarks |= MARK_REJECTED;
            if (flags & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// Marks and drops the actors whose TP share is below `threshold`.
void cf::CfObjEnumList::filterValue2AtLeast(u32 flags, float threshold) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObjectActor* actor = getObjectActor(p->object);
        if (actor == nullptr) {
            continue;
        }
        float value = actor->getTpRatio();
        bool keep = value < threshold;
        if (flags & 2) {
            keep = !keep;
        }
        if (keep) {
            p->mMarks |= MARK_REJECTED;
            if (flags & 1) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// Marks and drops the actors that do not aim at the object `spotId` or are not in the battle.
void cf::CfObjEnumList::filterNotTargeting(u32 spotId, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObjectActor* actor = getObjectActor(p->object);
        if (actor == nullptr) {
            continue;
        }
        bool rejected = false;
        u32 subId = actor->getTargetId();
        if (subId != spotId ||
            cf::CBattleManager::getInstance()->isBattleMember(actor) == 0) {
            rejected = true;
        }
        if (options & ENUM_OPT_VISIBLE) {
            rejected = !rejected;
        }
        if (rejected) {
            p->mMarks |= MARK_REJECTED;
            if (options & ENUM_OPT_NOT_READY) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// Marks and drops the actors that are on the same side as the object `spotId` or aim at it.
void cf::CfObjEnumList::filterNotEngaged(u32 spotId, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    cf::CfObject* obj = findObjectById(spotId);
    u32 flags = obj->mKindFlags;
    u32 n = ctx.mCount;
    bool flagBit1 = flags & 2;
    bool flagBit2 = flags & 4;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObjectActor* actor = getObjectActor(p->object);
        if (actor == nullptr) {
            continue;
        }
        bool rejected = false;
        if (flagBit1 && (actor->mKindFlags & cf::CfObject::KIND_PC)) {
            rejected = true;
        } else if (flagBit2 && (actor->mKindFlags & cf::CfObject::KIND_ENE)) {
            rejected = true;
        }
        u32 subId = actor->getTargetId();
        if (subId == spotId) {
            rejected = true;
        }
        if (options & ENUM_OPT_VISIBLE) {
            rejected = !rejected;
        }
        if (rejected) {
            p->mMarks |= MARK_REJECTED;
            if (options & ENUM_OPT_NOT_READY) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// Marks and drops the actors that somebody in the battle aims at, other than `actorId`.
void cf::CfObjEnumList::filterHasRival(u32 actorId, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObjectActor* actor = getObjectActor(p->object);
        if (actor == nullptr) {
            continue;
        }
        u32 ownId;
        bool found = false;
        // Battle-manager actor list, walked through each actor's
        // CfObjectMove part (null-guarded upcast to cf::CfObject).
        cf::CfObject* cur = cf::CBattleManager::getInstance()->getFirstActor();
        while (cur != nullptr) {
            cf::CfObjectActor* cand = getObjectActor(cur);
            if (cand == nullptr || cand == actor) {
                cur = cf::CBattleManager::getInstance()->getNextActor(cur);
            } else if (cand->mObjectId == actorId) {
                cur = cf::CBattleManager::getInstance()->getNextActor(cur);
            } else {
                ownId = actor->mObjectId;
                if (ownId == cand->getTargetId() &&
                    cf::CBattleManager::getInstance()->isBattleMember(cand) != 0) {
                    found = true;
                    break;
                }
                cur = cf::CBattleManager::getInstance()->getNextActor(cur);
            }
        }
        if (options & ENUM_OPT_VISIBLE) {
            found = !found;
        }
        if (found) {
            p->mMarks |= MARK_REJECTED;
            if (options & ENUM_OPT_NOT_READY) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// Marks and drops the actors that are not using an art of the type `group`.
void cf::CfObjEnumList::filterArtsGroup(int group, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObjectActor* actor = getObjectActor(p->object);
        if (actor == nullptr) {
            continue;
        }
        bool rejected = actor->hasActorStatus(cf::ACTOR_STATE_ANY_CAST) == 0;
        if (!rejected) {
            cf::CAttackParam* blk =
                actor->getMove()->mArts;
            if (blk != nullptr) {
                if (group != blk->mArtsType) {
                    rejected = true;
                }
            } else {
                rejected = true;
            }
        }
        if (options & ENUM_OPT_VISIBLE) {
            rejected = !rejected;
        }
        if (rejected) {
            p->mMarks |= MARK_REJECTED;
            if (options & ENUM_OPT_NOT_READY) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// Marks and drops the actors that are not using an art of the kinds 2, 3 and 6.
void cf::CfObjEnumList::filterArtsKind(u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        cf::CfObjectActor* actor = getObjectActor(p->object);
        if (actor == nullptr) {
            continue;
        }
        bool rejected = true;
        if (actor->hasActorStatus(cf::ACTOR_STATE_ARTS) != 0) {
            cf::CAttackParam* blk = actor->getMove()->mArts;
            if (blk != nullptr) {
                int t = blk->mAtkType;
                if (t == 2 || t == 3 || t == 6) {
                    rejected = false;
                }
            }
        }
        if (options & ENUM_OPT_VISIBLE) {
            rejected = !rejected;
        }
        if (rejected) {
            p->mMarks |= MARK_REJECTED;
            if (options & ENUM_OPT_NOT_READY) {
                mObjList.push_back(p);
            }
        } else {
            mObjList.push_back(p);
        }
    }
}

// Drops the marked entries.
void cf::CfObjEnumList::removeMarked() {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST ctx = mObjList;

    mObjList.mCount = 0;
    u32 n = ctx.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* p = ctx[i];
        if ((p->mMarks & MARK_REJECTED) == 0) {
            mObjList.push_back(p);
        }
    }
}

// findNextCleanObjectId: search forward from (index + 1) mod count for the first
// entry whose mMarks has none of the 0x70 flag bits set; return its
// objectId, or 0 if the whole cycle is flagged.
u32 cf::CfObjEnumList::findNextCleanObjectId(int index) {
    for (int i = (index + 1) % mObjList.size(); index != i; i = (i + 1) % mObjList.size()) {
        if ((mObjList[i]->mMarks & MARK_REJECTED) == 0) {
            return mObjList[i]->objectId;
        }
    }
    if (mObjList[index]->mMarks & MARK_REJECTED) {
        return 0;
    }
    return mObjList[index]->objectId;
}

// findPrevCleanObjectId: search backward from (index + count - 1) mod count for the
// first entry whose mMarks has none of the 0x70 flag bits set; return its
// objectId, or 0 if the whole cycle is flagged.
u32 cf::CfObjEnumList::findPrevCleanObjectId(int index) {
    for (int i = (index + mObjList.size() - 1) % mObjList.size(); index != i; i = (i + mObjList.size() - 1) % mObjList.size()) {
        if ((mObjList[i]->mMarks & MARK_REJECTED) == 0) {
            return mObjList[i]->objectId;
        }
    }
    if (mObjList[index]->mMarks & MARK_REJECTED) {
        return 0;
    }
    return mObjList[index]->objectId;
}

// name-guess. The registers of probePartnerSegment show the subtraction there inside one more inline function than a
// direct CVec3::sub. Which function that was is not known; CfGimmick.cpp has a helper of the same kind.
static inline void getDifference(ml::CVec3& out, const ml::CVec3& lhs, const ml::CVec3& rhs) {
    ml::CVec3::sub(out, lhs, rhs);
}

// Whether the line between `spot` and the object is free: in the direct line or in one of four that are shifted by one
// unit in x and z. `list` is not used.
int cf::CfObjEnumList::probePartnerSegment(cf::CfObjectMove* aux, const ml::CVec3* spot) {
    if (aux == nullptr) {
        return 1;
    }
    ml::CVec3 objPos;
    ml::CVec3 spotPos;
    ml::CVec3 zero;
    spotPos.x = spot->x;
    spotPos.y = spot->y;
    spotPos.z = spot->z;
    ml::CMat34* mtx = aux->getMoveNodeMatrix();
    if (mtx != nullptr) {
        ml::CVec3 trans = mtx->getTranslation();
        objPos = trans;
    } else {
        objPos = *aux->getPosVector();
    }
    spotPos.y += 0.1f;
    objPos.y += 0.1f;
    const ml::CVec3* high = &objPos;
    const ml::CVec3* low = &spotPos;
    if (spotPos.y > objPos.y) {
        high = &spotPos;
        low = &objPos;
    }
    if (ScnColi_QuerySegment(high, low, 0x44A45, 0, 0) == 0) {
        return 1;
    }
    getDifference(zero, *high, *high);
    static const ml::CVec3 offsets[4] = {
        ml::CVec3(1.0f, 0.0f, 1.0f),
        ml::CVec3(-1.0f, 0.0f, 1.0f),
        ml::CVec3(-1.0f, 0.0f, -1.0f),
        ml::CVec3(1.0f, 0.0f, -1.0f),
    };
    for (int i = 0; i < 4; i++) {
        ml::CVec3 start = offsets[i] + *high;
        ml::CVec3 end = offsets[i] + *low;
        if (ScnColi_QuerySegment(&start, &end, 0x44A45, 0, 0) == 0) {
            return 1;
        }
    }
    return 0;
}

