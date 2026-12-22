#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/chain/CChainChance.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/chain/CChain.hpp"
// NOTE: CfObjectActor.hpp deliberately not included - it drags in
// CAIAction.hpp whose C-linkage import decls (testActorStatus/CtrlObjectParam_GetCharEntry)
// conflict with the owner declarations in CfMapItemManager.hpp.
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
#include "kyoshin/cf/chain/CChainActorListImports.hpp"
#include "kyoshin/cf/chain/CChainCombo.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"

// C-linkage pseudo-imports for this TU now live in the "C-linkage imports"
// section of kyoshin/cf/chain/CChainActorList.hpp (real imports).

namespace cf {

    inline CChainActor* CChainActorList::findActor(CfObjectActor* obj) {
        for (reslist<CChainActor*>::iterator it = mChainActorList.begin(), end = mChainActorList.end();
             it != end; ++it) {
            CChainActor* actor = *it;
            if (obj == actor->unk0) return actor;
        }
        return 0;
    }

    CChainActorList::CChainActorList(){
        mChainActorList.reserve(CWorkThreadSystem::getWorkMem(), 59);
        // Detach every node of the freshly reserved list through the real
        // reslist API (reslist::clear -> _reslist_base::clearList).
        mChainActorList.clear();
        unk0.resetIndices();
        unk1DA8[0] = 0;
    }


    CChainActorList::~CChainActorList(){
        ClearAll();
        // Retail clears the ring once more before releasing the node array.
        mChainActorList.clear();
        // Release the node array through the real reslist API.
        mChainActorList.destroy();
    }

}


void cf::CChainActorList::ClearAll() {
    // Pass 1: call the vtable[5] (destroy/remove) hook on every actor.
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
    unk0.resetIndices();
    unk1DA8[0] = 0;
}



// Removes every reslist actor whose referenced object is dead.
void cf::CChainActorList::SweepDeadActors() {
    _reslist_node<cf::CChainActor*>* node = mChainActorList.mStartNodePtr->mNext;
    while (node != mChainActorList.mStartNodePtr) {
        cf::CfObjectActor* obj0 = node->mItem->unk0;
        if (lookupWorkAtAddr(static_cast<cf::CfObjectMove*>(obj0)) == 0) {
            cf::CChainActor* actor = node->mItem;
            actor->detach();
            // Pass the node's own item slot so the inlined remove compares
            // curr->mItem against a re-read r30->mItem (retail shape).
            mChainActorList.remove(node->mItem);
            node = node->mPrev;
        }
        node = node->mNext;
    }
}



// Links @p count actors: a single one on its own, a pair one way, three or
// more in a ring.
static inline void linkActors(cf::CChainActor** actors, int count, int link) {
    if (count == 1) {
        actors[0]->bindEffect(0, 0, 0);
    } else if (count == 2) {
        actors[0]->bindEffect(link, actors[1], 1);
        actors[1]->bindEffect(0, 0, 0);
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
        int key = (*it)->getRunKey();
        cur = it;
        do {
            (*cur)->update();
            if ((*cur)->checkReady(key)) {
                ready[readyCount++] = *cur++;
            } else {
                rest[restCount++] = *cur++;
            }
        } while (cur != mChainActorList.end() && (*it)->isChainableWith(*cur));

        if (readyCount >= 2 && (ready[0] != 0 ? ready[0]->hasStock() : 0)) {
            linkActors(ready, readyCount, 1);
            linkActors(rest, restCount, 0);
        } else {
            linkActors(ready, readyCount, 0);
            linkActors(rest, restCount, 0);
        }
    }
}


cf::CChainActor* cf::CChainActorList::FindOrCreateActor(cf::CfObjectActor* obj) {
    // Inlined search: testing the call result directly keeps the value in
    // the return register r3 at the merge, matching retail.
    cf::CChainActor* found =
        findActor(obj);
    if (found == 0) {
        cf::CChainActor* newActor = unk0.allocActor(obj);
        InsertOrdered(newActor);
        if (unk1DA8[0]) {
            newActor->setMoveLock(1);
        }
    } else {
        // Returning the found actor here colors the merged search result
        // into r3 (the return register), like retail; the not-found path
        // still falls through with unspecified r3.
        return found;
    }
}


// Removes the first actor whose unk0 matches @p key: destroys it via
// vtable[5] and unlinks its reslist node. Returns 1 if found, else 0.
int cf::CChainActorList::RemoveActor(u32 key) {
    _reslist_node<cf::CChainActor*>* head = mChainActorList.mStartNodePtr;
    _reslist_node<cf::CChainActor*>* node = head->mNext;
    while (node != head) {
        cf::CChainActor* actor = node->mItem;
        if (key == (u32)actor->unk0) {
            actor->detach();
            // Pass the node's own item slot: the inlined remove re-reads
            // node->mItem each iteration (retail keeps the node in r31).
            mChainActorList.remove(node->mItem);
            return 1;
        }
        node = node->mNext;
    }
    return 0;
}


// Inserts @p actor into @p actorList's reslist ordered by the actors' priority
// values (vtable +0x54): walk from the head until an actor is chainable
// against @p actor (vtable +0x44), then skip past actors whose priority is
// <= @p actor's. The sentinel pointer is re-read from @p actorList at every compare
// (retail never caches it). Uses an empty node slot from the preallocated
// node array, as reslist::insert does. Retail's symbol is the unmangled C-ABI
// name CChainActorList::InsertOrdered (call sites must reference it unmangled).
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
    // Take a free node for the actor and link it before @p pre.
    _reslist_node<cf::CChainActor*>* temp = mChainActorList.allocNode(actor);
    temp->mNext = pre;
    temp->mPrev = pre->mPrev;
    pre->mPrev->mNext = temp;
    pre->mPrev = temp;
}


void cf::CChainActorList::CollectChainable(cf::CChainList* other,
                   cf::CfObjectActor* target) {
    cf::CChainActor* found = findActor(target);
    if (found != 0) found->clearStock();
    other->Clear();
    for (reslist<cf::CChainActor*>::iterator it = mChainActorList.begin(); it != mChainActorList.end(); ++it) {
        if ((*it)->isChainableWith(target) && (*it)->checkReady(target->CObjectParam_getSelfObjectId())) {
            other->PushBack(*it);
            mChainActorList.remove(*it);
            --it;
        }
    }
}


// For each actor in @p list, ensures it is present in @p actorList's reslist
// (adding it via CChainActorList::InsertOrdered when missing), then clears @p list.
void cf::CChainActorList::MergeList(cf::CChainList* list) {
    cf::CChainList* l = list;
    for (int i = 0; i < (int)l->mCount; i++) {
        cf::CChainActor* actor = (i < (int)list->mCount) ? list->mActors[i] : 0;
        if (findActor(actor->unk0) == 0)
            InsertOrdered(actor);
    }
    list->Clear();
}


// Chain-activation validator
// when the candidate passes its activation gates AND at least two actors in
// the list are chainable against it, else 0.
int cf::CChainActorList::CheckActivatable(cf::CfObjectActor* key) {
    cf::CfObjectActor* obj = key;
    // Locate the actor whose unk0 matches key.
    cf::CChainActor* actor = findActor(key);
    if (actor == 0) return 0;
    // The candidate must pass its own activation gate (vtable[19]).
    int gate = (actor != 0) ? actor->hasStock() : 0;
    if (gate == 0) return 0;
    // ... and must be chainable against the key's voice sub-object.
    if (actor->checkReady(
            obj->CObjectParam_getSelfObjectId()) == 0)
        return 0;
    // ... and must pass the "already chained" anti-gate (vtable[29]).
    if (actor->isLocked() != 0) return 0;
    // The battle object's probed address must not be in any of three states.
    if (obj->CBattleState_isStatusActive(0xeb) != 0) return 0;
    if (obj->CBattleState_isStatusActive(0xcb) != 0) return 0;
    if (obj->CBattleState_isStatusActive(0xf8) != 0) return 0;
    // The battle object's arts-selection state must not match the no-chain id.
    u32 local = *obj->cf::CActorState::unk4->getStateData();
    if (testActorStatus(obj, &local, 0x1f) != 0) return 0;
    if (obj->mTarget[0]->getAnimModelId() == 0x31)
        return 0;
    if (actor->checkArtsUsable(1) == 0) return 0;
    // Count how many other actors are chainable against the candidate.
    int count = 0;
    typedef reslist<cf::CChainActor*>::iterator ActorIter;
    for (ActorIter it = mChainActorList.begin();
         it != mChainActorList.end(); ++it) {
        if ((*it)->isChainableWith(obj) != 0) {
            if ((*it)->checkReady(
                    obj->CObjectParam_getSelfObjectId()) != 0) {
                count++;
            }
        }
    }
    return count > 1;
}

// Returns 1 if some reslist actor is a valid chain-activation target, else 0.
// The target object (actor->unk0) is re-read before each probe so it stays in
// temps across the isBattleStatusActive calls; only the post-check read lives in a
// callee-saved register (retail r31), matching the CChainActorList::SweepDeadActors pattern.
int cf::CChainActorList::HasValidTarget() {
    _reslist_node<cf::CChainActor*>* node;
    cf::CfObjectActor* obj;
    node = mChainActorList.mStartNodePtr->mNext;
    while (node != mChainActorList.mStartNodePtr) {
        if (node->mItem->unk0->CBattleState_isStatusActive(0x10c) == 0 &&
            node->mItem->unk0->CBattleState_isStatusActive(0xf8) == 0) {
            obj = node->mItem->unk0;
            u32 local = *node->mItem->unk0->cf::CActorState::unk4->getStateData();
            if (testActorStatus(obj, &local, 0x801) != 0) return 1;
        }
        node = node->mNext;
    }
    return 0;
}

