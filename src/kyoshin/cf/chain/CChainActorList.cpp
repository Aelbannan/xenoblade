#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/chain/CChainChance.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/chain/CChain.hpp"
namespace cf { class CfObjectActor; }
#include "kyoshin/cf/chain/CChainCombo.hpp"
#include "kyoshin/menu/CMenuBattleChain.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/math/Random.hpp"
#include <new>
#include <cstring>
#include "kyoshin/cf/chain/CChainCombo.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"

namespace cf {

    inline CChainActor* CChainActorList::findActor(CfObjectActor* obj) {
        for (reslist<CChainActor*>::iterator it = mChainActorList.begin(), end = mChainActorList.end();
             it != end; ++it) {
            CChainActor* actor = *it;
            if (obj == actor->mObj) return actor;
        }
        return nullptr;
    }

    CChainActorList::CChainActorList(){
        mChainActorList.reserve(CWorkThreadSystem::getWorkMem(), 59);
        // Detach every node of the freshly reserved list through the real
        // reslist API (reslist::clear -> _reslist_base::clearList).
        mChainActorList.clear();
        mPool.resetIndices();
        mIsMoveLocked = 0;
    }


    CChainActorList::~CChainActorList(){
        ClearAll();
        // The list is cleared once more before its nodes are freed.
        mChainActorList.clear();
        // Release the node array through the real reslist API.
        mChainActorList.destroy();
    }

}


void cf::CChainActorList::ClearAll() {
    for (reslist<cf::CChainActor*>::iterator it = mChainActorList.begin(); it != mChainActorList.end(); ++it) {
        (*it)->detach();
    }
    // Pass 2: detach every node (marking each slot free via mNext = 0).
    reslist<cf::CChainActor*>::iterator it = mChainActorList.begin();
    reslist<cf::CChainActor*>::iterator end = mChainActorList.end();
    while (it != end) {
        reslist<cf::CChainActor*>::iterator cur = it++;
        mChainActorList.erase(cur);
    }
    mPool.resetIndices();
    mIsMoveLocked = 0;
}



// Removes the actors whose object is gone.
void cf::CChainActorList::SweepDeadActors() {
    for (reslist<cf::CChainActor*>::iterator it = mChainActorList.begin(); it != mChainActorList.end(); ++it) {
        cf::CfObjectActor* obj0 = (*it)->mObj;
        if (!isLiveObject(static_cast<cf::CfObjectMove*>(obj0))) {
            (*it)->detach();
            mChainActorList.remove(*it);
            --it;
        }
    }
}



// Links @p count actors: a single one on its own, a pair one way, three or
// more in a ring.
static inline void linkActors(cf::CChainActor** actors, int count, int link) {
    if (count == 1) {
        actors[0]->bindEffect(0, nullptr, 0);
    } else if (count == 2) {
        actors[0]->bindEffect(link, actors[1], 1);
        actors[1]->bindEffect(0, nullptr, 0);
    } else if (count >= 3) {
        for (int i = 0; i < count; i++) {
            actors[i]->bindEffect(link, actors[i + 1 < count ? i + 1 : 0], 1);
        }
    }
}

// Rebuilds the links of every run of actors that can chain with each other:
// the ready ones and the rest are linked separately, and the ready ones are
// linked as active when the first of them has stock.
void cf::CChainActorList::RebuildLinks() {
    reslist<cf::CChainActor*>::iterator it;
    reslist<cf::CChainActor*>::iterator cur;
    for (it = mChainActorList.begin(); it != mChainActorList.end(); it = cur) {
        cf::CChainActor* ready[59];
        cf::CChainActor* rest[59];
        int readyCount = 0;
        int restCount = 0;
        int targetId = (*it)->getTargetId();
        cur = it;
        do {
            (*cur)->update();
            if ((*cur)->checkReady(targetId)) {
                ready[readyCount++] = *cur++;
            } else {
                rest[restCount++] = *cur++;
            }
        } while (cur != mChainActorList.end() && (*it)->isChainableWith(*cur));

        if (readyCount >= 2 && (ready[0] != nullptr ? ready[0]->hasStock() : 0)) {
            linkActors(ready, readyCount, 1);
            linkActors(rest, restCount, 0);
        } else {
            linkActors(ready, readyCount, 0);
            linkActors(rest, restCount, 0);
        }
    }
}


void cf::CChainActorList::FindOrCreateActor(cf::CfObjectActor* obj) {
    if (findActor(obj) == nullptr) {
        cf::CChainActor* newActor = mPool.allocActor(obj);
        InsertOrdered(newActor);
        if (mIsMoveLocked) {
            newActor->setMoveLock(1);
        }
    }
}


// Removes the actor of the object. Returns whether there was one.
int cf::CChainActorList::RemoveActor(cf::CfObjectActor* obj) {
    for (reslist<cf::CChainActor*>::iterator it = mChainActorList.begin(); it != mChainActorList.end(); ++it) {
        if (obj == (*it)->mObj) {
            (*it)->detach();
            mChainActorList.remove(*it);
            return 1;
        }
    }
    return 0;
}


// Puts the actor behind those that it can chain with and that do not come after it (getSlotType), or at the
// end. The last lines are reslist::insert written out: with a call of it this function is short enough that the
// compiler inlines it into its two callers, and retail calls it.
void cf::CChainActorList::InsertOrdered(cf::CChainActor* actor) {
    int myVal = actor->getSlotType();
    _reslist_node<cf::CChainActor*>* pre =
        mChainActorList.mStartNodePtr->mNext;
    while (pre != mChainActorList.mStartNodePtr) {
        if (pre->mItem->isChainableWith(actor)) {
            while (pre != mChainActorList.mStartNodePtr &&
                   pre->mItem->isChainableWith(actor)) {
                if (myVal < pre->mItem->getSlotType()) break;
                pre = pre->mNext;
            }
            break;
        }
        pre = pre->mNext;
    }
    _reslist_node<cf::CChainActor*>* node = mChainActorList.allocNode(actor);
    node->mNext = pre;
    node->mPrev = pre->mPrev;
    pre->mPrev->mNext = node;
    pre->mPrev = node;
}


void cf::CChainActorList::CollectChainable(cf::CChainMember* members,
                   cf::CfObjectActor* starter) {
    cf::CChainActor* found = findActor(starter);
    if (found != nullptr) found->clearStock();
    members->Clear();
    for (reslist<cf::CChainActor*>::iterator it = mChainActorList.begin(); it != mChainActorList.end(); ++it) {
        if ((*it)->isChainableWith(starter) && (*it)->checkReady(starter->getTargetId())) {
            members->PushBack(*it);
            mChainActorList.remove(*it);
            --it;
        }
    }
}


// Puts back the members that are not listed any more and empties the member list.
void cf::CChainActorList::MergeList(cf::CChainMember* list) {
    cf::CChainMember* l = list;
    for (int i = 0; i < (int)l->mCount; i++) {
        cf::CChainActor* actor = (i < (int)list->mCount) ? list->mActors[i] : nullptr;
        if (findActor(actor->mObj) == nullptr)
            InsertOrdered(actor);
    }
    list->Clear();
}


// Whether the object can start a chain: it has stock and usable arts, no status is in the way, and one more
// actor can join.
int cf::CChainActorList::CheckActivatable(cf::CfObjectActor* starter) {
    cf::CChainActor* actor = findActor(starter);
    if (actor == nullptr) return 0;
    int hasStock = actor != nullptr ? actor->hasStock() : 0;
    if (hasStock == 0) return 0;
    if (actor->checkReady(
            starter->getTargetId()) == 0)
        return 0;
    if (actor->isLocked()) return 0;
    if (starter->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE)) return 0;
    if (starter->isStatusActive(cf::BATTLE_STATUS_NO_ARTS)) return 0;
    if (starter->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD)) return 0;
    if (starter->hasActorStatus(cf::ACTOR_STATE_COMMAND)) return 0;
    if (starter->mTarget[0]->getCurrentActionId() == cf::ACTION_BREAK_OFF)
        return 0;
    if (actor->checkArtsUsable(1) == 0) return 0;
    int count = 0;
    typedef reslist<cf::CChainActor*>::iterator ActorIter;
    for (ActorIter it = mChainActorList.begin();
         it != mChainActorList.end(); ++it) {
        if ((*it)->isChainableWith(starter)) {
            if ((*it)->checkReady(
                    starter->getTargetId()) != 0) {
                count++;
            }
        }
    }
    return count > 1;
}

// Whether one of the listed actors is still in an action, so that the chain has to wait. name-guess
bool cf::CChainActorList::isAnyActing() {
    for (reslist<cf::CChainActor*>::iterator it = mChainActorList.begin(); it != mChainActorList.end(); ++it) {
        if (!(*it)->mObj->isStatusActive(0x10c) && !(*it)->mObj->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD)) {
            if ((*it)->mObj->hasActorStatus(cf::ACTOR_STATE_ANY_ACTION)) return true;
        }
    }
    return false;
}

