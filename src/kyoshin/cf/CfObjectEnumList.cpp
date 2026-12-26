#include "kyoshin/cf/CfGameFlag.hpp"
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

// Adds copies of all entries of another list.
void cf::CfObjEnumList::appendEnumEntries(cf::CfObjEnumList* src) {
    for (u32 i = 0; i < src->mObjList.mCount; i++) {
        mObjInfo.push_back(*src->mObjList[i]);
        mObjList.push_back(&mObjInfo.back());
    }
}

// name-guess: attributes of ground that does not hide what is behind it; the queries leave it out.
enum { COLI_SEE_THROUGH = 0x44A45 };

// name-guess. Puts an entry back into the list, unless a filter rejects it (see FilterOption).
inline void cf::CfObjEnumList::keepOrMark(sObjInfo* info, bool rejected, u32 mark, u32 options) {
    if (options & FILTER_INVERT) {
        rejected = !rejected;
    }
    if (rejected) {
        info->mMarks |= mark;
        if (options & FILTER_KEEP) {
            mObjList.push_back(info);
        }
    } else {
        mObjList.push_back(info);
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

// name-guess: the tests that all kinds of objects share.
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

// name-guess: the tests on the state of an actor. SKIP_E5, SKIP_E6: status 0xE5 or 0xE6, ALIVE: neither dead nor
// playing dead.
static inline void rejectByStatus(bool& rejected, cf::CfObjectActor* actor, u32 options) {
    if (!rejected && (options & cf::CfObjEnumList::ENUM_OPT_SKIP_E5) && actor->isStatusActive(0xE5)) {
        rejected = true;
    }
    if (!rejected && (options & cf::CfObjEnumList::ENUM_OPT_SKIP_E6)) {
        if (actor->isStatusActive(0xE6)) {
            rejected = true;
        } else if (actor->mTarget[0] == nullptr || !actor->mTarget[0]->isRunning()) {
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
}

// name-guess: the tests for the actors of a battle.
static inline void rejectBattleActor(bool& rejected, cf::CfObject* object, cf::CfObjectActor* actor, u32 options) {
    rejectHiddenActor(rejected, object, actor, options);
    rejectByStatus(rejected, actor, options);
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
            rejectByStatus(rejected, actor, options);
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
            rejectByStatus(rejected, actor, options);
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
    } else if (flags & ENUM_ENE_NOT_LISTED) {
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
        flags &= ~ENUM_ENE_NOT_LISTED;
    } else if (flags & ENUM_NPC) {
        getInstance();
        object = firstNpcObject();
        while (object != nullptr) {
            bool rejected = false;
            cf::CfObjectMove* move = getMoveObject(object);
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
                (object->mDataIndex == 0x12F || object->mDataIndex == 0x130)) {
                rejected = true;
            }
            if (!rejected) {
                // Warp points only count once the map has been explained.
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
        cf::CfObjectActor* source = manager->getFirstActor();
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
        cf::CfObjectActor* source = manager->getFirstActor();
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
        cf::CfObjectActor* source = manager->getFirstActor();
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
        cf::CfObjectActor* source = manager->getFirstActor();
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

// Id of the first object that no filter has marked, or 0. The list may hold marked ones with FILTER_KEEP.
u32 cf::CfObjEnumList::findFirstUnmarkedId() {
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
        cf::CfObjEnumList::sObjInfo* info = mObjList[i];
        ml::CVec3 delta = *info->object->getPosVector() - *spot;
        info->mSortValue = PSVECMag(delta);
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
    CView* view = mScene->getView(0);
    CScnItemCamera* camera = mScene->findCamera(0);

    for (u32 i = 0; i < mObjList.mCount; i++) {
        cf::CfObject* obj = mObjList[i]->object;
        cf::CfObjEnumList::sObjInfo* info = mObjList[i];
        if ((info->mMarks & MARK_DONE) != 0) {
            continue;
        }
        ml::CMat34* mtx = obj->findNodeMatrix("move");
        ml::CVec3 center = mtx != nullptr ? mtx->getTranslation() : *obj->getPosVector();
        CamMan_ProjectToScreen(&info->mScreenPos, camera, center);
        info->mMarks |= MARK_DONE;
    }

    // From the middle of the screen.
    s16 half = view->getRect().mSize.x / 2;
    for (u32 i = 0; i < mObjList.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* info = mObjList[i];
        info->mSortValue = info->mScreenPos.x - (float)half;
    }

    mObjList.mReverse = 0;
    mObjList.sort(0, mObjList.mCount - 1);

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

    cf::CfObjEnumList::OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    for (u32 i = 0; i < entries.mCount; i++) {
        mObjList.push_back(entries[(start + i) % entries.mCount]);
    }
}

// Sorts by HP, highest first.
void cf::CfObjEnumList::sortEntriesByHp() {
    if (mObjList.mCount < 2) {
        return;
    }
    for (u32 i = 0; i < mObjList.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* info = mObjList[i];
        cf::CfObjectActor* actor = getObjectActor(info->object);
        if (actor != nullptr) {
            info->mSortValue = actor->getHp();
        }
    }
    mObjList.mReverse = 1;
    mObjList.sort(0, mObjList.mCount - 1);
}

// Keeps the objects that the camera sees. Two points of each are tried, its middle and a lower one: one of them has to
// be on the screen, or up to 20 pixels outside, with neither the ground nor a collision object in front of it.
void cf::CfObjEnumList::filterOnScreen(CScn* scene, u32 options) {
    mScene = scene;
    u32 count = mObjList.mCount;
    if (count == 0) {
        return;
    }
    CScnItemCamera* camera = scene->findCamera(0);
    CView* view = scene->getView(0);
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    for (u32 i = 0; i < entries.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObject* obj = info->object;
        ml::CVec3 points[2];
        ml::CMat34* mtx = obj->getMoveNodeMatrix();
        ml::CVec3& screenPos = info->mScreenPos;
        if (mtx != nullptr) {
            ml::CVec3 pos = mtx->getTranslation();
            points[0] = pos;
            points[1] = pos;
            points[1].y = obj->getPosVector()->y + (points[1].y - obj->getPosVector()->y) * 0.2f;
        } else {
            points[0] = *obj->getPosVector();
            points[1] = points[0];
        }
        int visible;
        for (int k = 0; k < 2; k++) {
            visible = CamMan_ProjectToScreen(&screenPos, camera, points[k]);
            info->mMarks |= MARK_DONE;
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
                if (ScnColi_QuerySegment(&camera->mTransform.mPrevPos, &raised, COLI_SEE_THROUGH, 0, 0) != 0) {
                    visible = false;
                }
                if (visible) {
                    visible = !sColiManager->querySegment(&camera->mTransform.mPrevPos, &points[k], 1, nullptr);
                }
            }
            if (visible) {
                break;
            }
        }
        bool rejected = !visible;
        keepOrMark(info, rejected, MARK_HIDDEN, options);
    }
}

// Keeps the objects that can be seen from `eye`.
void cf::CfObjEnumList::filterLineOfSight(ml::CVec3* eye, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    u32 n = entries.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObject* obj = info->object;
        ml::CMat34* mtx = obj->getEffectPointMatrix(100);
        if (mtx == nullptr) {
            mtx = obj->getMoveNodeMatrix();
        }
        ml::CVec3 pos = mtx != nullptr ? mtx->getTranslation() : *obj->getPosVector();
        bool rejected = false;
        if (ScnColi_QuerySegment(eye, &pos, COLI_SEE_THROUGH, 0, 0) != 0) {
            rejected = true;
        }
        if (!rejected) {
            rejected |= sColiManager->querySegment(&pos, eye, 1, nullptr);
        }
        keepOrMark(info, rejected, MARK_HIDDEN, options);
    }
}

// Keeps the objects whose body is within `range` of `spot`.
void cf::CfObjEnumList::filterInRange(ml::CVec3* spot, u32 options, float range) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    for (u32 i = 0; i < entries.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObject* obj = info->object;
        cf::CfObjectMove* move = getMoveObject(obj);
        ml::CVec3 diff;
        diff.set(*obj->getPosVector() - *spot);
        info->mSortValue = PSVECMag(diff);
        if (move != nullptr) {
            float radius = move->mColi.mBodySize.x;
            info->mSortValue -= radius;
        }
        bool rejected = info->mSortValue > range;
        if ((obj->mObjectFlags & cf::CfObject::OBJ_DISTANCE_TO_BODY) && rejected && move != nullptr) {
            rejected = !move->mColi.touchesSphere(*spot, range);
        }
        if (!rejected && (options & FILTER_LINE_FREE)) {
            rejected = isLineFree(move, spot) == 0;
        }
        keepOrMark(info, rejected, MARK_OUT_OF_RANGE, options);
    }
}

// Keeps the objects within `range` of `spot` and within the angle `cone` around the heading `angle`.
void cf::CfObjEnumList::filterInCone(ml::CVec3* spot, u32 options, float range, float cone, float angle) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    for (u32 i = 0; i < entries.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObject* obj = info->object;
        float reach = range;
        cf::CfObjectMove* move = getMoveObject(obj);
        if (move != nullptr) {
            reach += move->mColi.mBodySize.x;
        }
        bool rejected = !isInCone(*obj->getPosVector(), reach, cone, angle, *spot);
        if ((obj->mObjectFlags & cf::CfObject::OBJ_DISTANCE_TO_BODY) && rejected && move != nullptr) {
            rejected = !move->mColi.touchesCone(*spot, range, cone, angle);
        }
        if (!rejected && (options & FILTER_LINE_FREE)) {
            rejected = isLineFree(move, spot) == 0;
        }
        keepOrMark(info, rejected, MARK_OUT_OF_CONE, options);
    }
}

// The same for two cones; an object in either stays.
void cf::CfObjEnumList::filterInTwoCones(ml::CVec3* spot, u32 options, float range, float cone, float angle,
                                         float cone2, float angle2) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    for (u32 i = 0; i < entries.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObject* obj = info->object;
        float reach = range;
        cf::CfObjectMove* move = getMoveObject(obj);
        if (move != nullptr) {
            reach += move->mColi.mBodySize.x;
        }
        bool rejected = !isInCone(*obj->getPosVector(), reach, cone, angle, *spot);
        if (rejected) {
            rejected = !isInCone(*obj->getPosVector(), reach, cone2, angle2, *spot);
        }
        if ((obj->mObjectFlags & cf::CfObject::OBJ_DISTANCE_TO_BODY) && rejected && move != nullptr) {
            rejected = !move->mColi.touchesCone(*spot, range, cone, angle) &&
                       !move->mColi.touchesCone(*spot, range, cone2, angle2);
        }
        if (!rejected && (options & FILTER_LINE_FREE)) {
            rejected = isLineFree(move, spot) == 0;
        }
        keepOrMark(info, rejected, MARK_OUT_OF_CONE, options);
    }
}

// Distance in the ground plane from `pos` to the segment a-b.
static inline float distToSegmentXZ(const ml::CVec3& pos, const ml::CVec3& a, const ml::CVec3& b) {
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

// Keeps the objects within `width` of a line that runs in the direction `angle`, from `width` to `range` in front of
// `spot`.
void cf::CfObjEnumList::filterNearLine(ml::CVec3* spot, float range, float width, float angle, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;

    ml::CVec3 start = ml::CMat33().setRotY(angle) * ml::CVec3(0.0f, 0.0f, width) + *spot;
    ml::CVec3 end = ml::CMat33().setRotY(angle) * ml::CVec3(0.0f, 0.0f, range) + *spot;

    for (u32 i = 0; i < entries.mCount; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObject* obj = info->object;
        cf::CfObjectMove* move = getMoveObject(obj);
        float dist = distToSegmentXZ(*obj->getPosVector(), start, end);
        if (move != nullptr) {
            dist -= move->mColi.mBodySize.x;
        }
        bool hit = dist <= width;
        bool rejected = !hit;
        if ((obj->mObjectFlags & cf::CfObject::OBJ_DISTANCE_TO_BODY) && rejected) {
            cf::CfObjectMove* body = getMoveObject(obj);
            if (body != nullptr) {
                rejected = !body->mColi.touchesPath(start, end, width);
            }
        }
        if (!rejected && (options & FILTER_LINE_FREE)) {
            rejected = isLineFree(move, spot) == 0;
        }
        keepOrMark(info, rejected, MARK_REJECTED, options);
    }
}

// Keeps the actors with this battle status.
void cf::CfObjEnumList::filterBattleStatus(u32 status, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    cf::CfObjEnumList::sObjInfo** it = &entries[0];
    u32 invert = options & FILTER_INVERT;
    u32 keep = options & FILTER_KEEP;
    u32 n = entries.mCount;
    for (u32 i = 0; i < n; ++it, i++) {
        cf::CfObjEnumList::sObjInfo* info = *it;
        cf::CfObjectActor* actor = getObjectActor(info->object);
        if (actor == nullptr) {
            continue;
        }
        bool active = actor->isStatusActive(status);
        bool rejected = !active;
        if (invert) {
            rejected = !rejected;
        }
        if (rejected) {
            info->mMarks |= MARK_REJECTED;
            if (!keep) {
                continue;
            }
            mObjList.push_back(info);
        } else {
            mObjList.push_back(info);
        }
    }
}

// Keeps the actors with one of the two.
void cf::CfObjEnumList::filterBattleStatus(u32 status1, u32 status2, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    u32 n = entries.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObjectActor* actor = getObjectActor(info->object);
        if (actor == nullptr) {
            continue;
        }
        bool rejected = false;
        if (!actor->isStatusActive(status1) &&
            !actor->isStatusActive(status2)) {
            rejected = true;
        }
        keepOrMark(info, rejected, MARK_REJECTED, options);
    }
}

// Keeps the actors in this state; a defeated one stays only when the action of its defeat has ended.
void cf::CfObjEnumList::filterActorStatus(u32 status, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    u32 n = entries.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObjectActor* actor = getObjectActor(info->object);
        if (actor == nullptr) {
            continue;
        }
        bool rejected = !actor->hasActorStatus((int)status);
        if (status == cf::ACTOR_STATE_DEFEATED && !rejected && !actor->isActEnd()) {
            rejected = !rejected;
        }
        keepOrMark(info, rejected, MARK_REJECTED, options);
    }
}

// Keeps the actors in one of the two states.
void cf::CfObjEnumList::filterActorStatus(u32 status1, u32 status2, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    u32 n = entries.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObjectActor* actor = getObjectActor(info->object);
        if (actor == nullptr) {
            continue;
        }
        bool rejected = false;
        if (!actor->hasActorStatus((int)status1)) {
            if (!actor->hasActorStatus((int)status2)) {
                rejected = true;
            }
        }
        if (status1 == cf::ACTOR_STATE_DEFEATED && !rejected && !actor->isActEnd()) {
            rejected = !rejected;
        }
        keepOrMark(info, rejected, MARK_REJECTED, options);
    }
}

// Keeps the actors whose HP ratio is below `ratio`.
void cf::CfObjEnumList::filterHpRatioBelow(u32 options, float ratio) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    u32 n = entries.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObjectActor* actor = getObjectActor(info->object);
        if (actor == nullptr) {
            continue;
        }
        float value = actor->getHpRatio();
        bool rejected = value >= ratio;
        keepOrMark(info, rejected, MARK_REJECTED, options);
    }
}

// Keeps the actors whose HP ratio is at least `ratio`.
void cf::CfObjEnumList::filterHpRatioAtLeast(u32 options, float ratio) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    u32 n = entries.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObjectActor* actor = getObjectActor(info->object);
        if (actor == nullptr) {
            continue;
        }
        float value = actor->getHpRatio();
        bool rejected = value < ratio;
        keepOrMark(info, rejected, MARK_REJECTED, options);
    }
}

// Keeps the actors whose TP ratio is below `ratio`.
void cf::CfObjEnumList::filterTpRatioBelow(u32 options, float ratio) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    u32 n = entries.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObjectActor* actor = getObjectActor(info->object);
        if (actor == nullptr) {
            continue;
        }
        float value = actor->getTpRatio();
        bool rejected = value >= ratio;
        keepOrMark(info, rejected, MARK_REJECTED, options);
    }
}

// Keeps the actors whose TP ratio is at least `ratio`.
void cf::CfObjEnumList::filterTpRatioAtLeast(u32 options, float ratio) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    u32 n = entries.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObjectActor* actor = getObjectActor(info->object);
        if (actor == nullptr) {
            continue;
        }
        float value = actor->getTpRatio();
        bool rejected = value < ratio;
        keepOrMark(info, rejected, MARK_REJECTED, options);
    }
}

// Keeps the actors of the battle that aim at `actorId`.
void cf::CfObjEnumList::filterTargeting(u32 actorId, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    u32 n = entries.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObjectActor* actor = getObjectActor(info->object);
        if (actor == nullptr) {
            continue;
        }
        bool rejected = false;
        u32 targetId = actor->getTargetId();
        if (targetId != actorId ||
            !cf::CBattleManager::getInstance()->isBattleMember(actor)) {
            rejected = true;
        }
        keepOrMark(info, rejected, MARK_REJECTED, options);
    }
}

// Keeps the opponents of `actorId` that do not aim at it.
void cf::CfObjEnumList::filterFreeOpponents(u32 actorId, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    cf::CfObject* obj = findObjectById(actorId);
    u32 flags = obj->mKindFlags;
    u32 n = entries.mCount;
    bool isPc = flags & cf::CfObject::KIND_PC;
    bool isEne = flags & cf::CfObject::KIND_ENE;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObjectActor* actor = getObjectActor(info->object);
        if (actor == nullptr) {
            continue;
        }
        bool rejected = false;
        if (isPc && (actor->mKindFlags & cf::CfObject::KIND_PC)) {
            rejected = true;
        } else if (isEne && (actor->mKindFlags & cf::CfObject::KIND_ENE)) {
            rejected = true;
        }
        u32 targetId = actor->getTargetId();
        if (targetId == actorId) {
            rejected = true;
        }
        keepOrMark(info, rejected, MARK_REJECTED, options);
    }
}

// Keeps the actors that nobody in the battle but `actorId` aims at.
void cf::CfObjEnumList::filterUntargeted(u32 actorId, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    u32 n = entries.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObjectActor* actor = getObjectActor(info->object);
        if (actor == nullptr) {
            continue;
        }
        u32 ownId;
        bool targeted = false;
        cf::CfObject* object = cf::CBattleManager::getInstance()->getFirstActor();
        while (object != nullptr) {
            cf::CfObjectActor* other = getObjectActor(object);
            if (other == nullptr || other == actor) {
                object = cf::CBattleManager::getInstance()->getNextActor(object);
            } else if (other->mObjectId == actorId) {
                object = cf::CBattleManager::getInstance()->getNextActor(object);
            } else {
                ownId = actor->mObjectId;
                if (ownId == other->getTargetId() &&
                    cf::CBattleManager::getInstance()->isBattleMember(other)) {
                    targeted = true;
                    break;
                }
                object = cf::CBattleManager::getInstance()->getNextActor(object);
            }
        }
        keepOrMark(info, targeted, MARK_REJECTED, options);
    }
}

// Keeps the actors that use an art of the type `group`.
void cf::CfObjEnumList::filterArtsGroup(int group, u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    u32 n = entries.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObjectActor* actor = getObjectActor(info->object);
        if (actor == nullptr) {
            continue;
        }
        bool rejected = !actor->hasActorStatus(cf::ACTOR_STATE_ANY_CAST);
        if (!rejected) {
            cf::CAttackParam* arts = actor->getMove()->mArts;
            if (arts != nullptr) {
                if (group != arts->mArtsType) {
                    rejected = true;
                }
            } else {
                rejected = true;
            }
        }
        keepOrMark(info, rejected, MARK_REJECTED, options);
    }
}

// Keeps the actors that use an ether art, an effect art or an ether aura.
void cf::CfObjEnumList::filterArtsKind(u32 options) {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    u32 n = entries.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        cf::CfObjectActor* actor = getObjectActor(info->object);
        if (actor == nullptr) {
            continue;
        }
        bool rejected = true;
        if (actor->hasActorStatus(cf::ACTOR_STATE_ARTS)) {
            cf::CAttackParam* arts = actor->getMove()->mArts;
            if (arts != nullptr) {
                int type = arts->mAtkType;
                if (type == cf::CAttackParam::ARTS_ATK_TYPE_ETHER || type == cf::CAttackParam::ARTS_ATK_TYPE_EFFECT ||
                    type == cf::CAttackParam::ARTS_ATK_TYPE_AURA_ETHER) {
                    rejected = false;
                }
            }
        }
        keepOrMark(info, rejected, MARK_REJECTED, options);
    }
}

// Drops the marked entries.
void cf::CfObjEnumList::removeMarked() {
    if (mObjList.mCount == 0) {
        return;
    }
    OBJ_LIST entries = mObjList;

    mObjList.mCount = 0;
    u32 n = entries.mCount;
    for (u32 i = 0; i < n; i++) {
        cf::CfObjEnumList::sObjInfo* info = entries[i];
        if ((info->mMarks & MARK_REJECTED) == 0) {
            mObjList.push_back(info);
        }
    }
}

// Id of the next object after `index` that is not marked, round the end of the list, or 0.
u32 cf::CfObjEnumList::findNextUnmarkedId(int index) {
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

// The same backwards.
u32 cf::CfObjEnumList::findPrevUnmarkedId(int index) {
    for (int i = (index + mObjList.size() - 1) % mObjList.size(); index != i;
         i = (i + mObjList.size() - 1) % mObjList.size()) {
        if ((mObjList[i]->mMarks & MARK_REJECTED) == 0) {
            return mObjList[i]->objectId;
        }
    }
    if (mObjList[index]->mMarks & MARK_REJECTED) {
        return 0;
    }
    return mObjList[index]->objectId;
}

// name-guess. The registers of isLineFree show the subtraction there inside one more inline function than a
// direct CVec3::sub. Which function that was is not known; CfGimmick.cpp has a helper of the same kind.
static inline void getDifference(ml::CVec3& out, const ml::CVec3& lhs, const ml::CVec3& rhs) {
    ml::CVec3::sub(out, lhs, rhs);
}

// Whether the line between `spot` and the object is free: in the direct line or in one of four that are shifted by one
// unit in x and z.
int cf::CfObjEnumList::isLineFree(cf::CfObjectMove* move, const ml::CVec3* spot) {
    if (move == nullptr) {
        return 1;
    }
    ml::CVec3 objPos;
    ml::CVec3 spotPos;
    ml::CVec3 zero;
    spotPos.x = spot->x;
    spotPos.y = spot->y;
    spotPos.z = spot->z;
    ml::CMat34* mtx = move->getMoveNodeMatrix();
    if (mtx != nullptr) {
        ml::CVec3 trans = mtx->getTranslation();
        objPos = trans;
    } else {
        objPos = *move->getPosVector();
    }
    spotPos.y += 0.1f;
    objPos.y += 0.1f;
    const ml::CVec3* high = &objPos;
    const ml::CVec3* low = &spotPos;
    if (spotPos.y > objPos.y) {
        high = &spotPos;
        low = &objPos;
    }
    if (ScnColi_QuerySegment(high, low, COLI_SEE_THROUGH, 0, 0) == 0) {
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
        if (ScnColi_QuerySegment(&start, &end, COLI_SEE_THROUGH, 0, 0) == 0) {
            return 1;
        }
    }
    return 0;
}

