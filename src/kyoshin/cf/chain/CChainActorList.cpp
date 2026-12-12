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

// C-linkage pseudo-imports for this TU now live in the "C-linkage imports"
// section of kyoshin/cf/chain/CChainActorList.hpp (real imports).

// Search helper for Chain_FindOrCreateActor: written with return-inside-loop so MWCC
// inlines it with the retail two-branch shape (bne-next / b-merge).
static cf::CChainActor* findActorByTarget(u32 key, cf::CChainActorList* actorList);
static void sweepChainable(cf::CChainActorList* actorList, cf::CChainList* other,
                           cf::CfObjectActor* target);
static cf::CChainActor* findActorForBB4C(u32 key, cf::CChainActorList* actorList);
static cf::CChainActor* findActorForKey(cf::CChainActorList* actorList, u32 key);
__declspec(noinline) void ChainList_PushBack(cf::CChainList* chainList, cf::CChainActor* p);

static cf::CChainActor* searchActorByKey(cf::CChainActorList* actorList, u32 key);
// Head-pointer variant used by Chain_FindOrCreateActor: taking the sentinel node
// instead of the list keeps no live copy of `actorList` across the inline
// boundary, freeing r5/r6 for head/node like retail.
static cf::CChainActor* searchActorByHead(_reslist_node<cf::CChainActor*>* head, u32 key);
// Retail keeps Chain_EmitTallyEvents as one bare-C function and emits a real
// bl for it from ChainCounter_Drain; noinline keeps MWCC (-inline auto) from
// inlining the same-TU definition at the call site (ChainList_Clear idiom).
__declspec(noinline) void Chain_EmitTallyEvents(unsigned int param);
// noinline: -inline auto would inline this same-TU helper at call sites, but
// retail emits a real bl ChainList_Clear (MWCC_CASES §8720).
__declspec(noinline) void ChainList_Clear(cf::CChainList* chainList);

namespace cf {

    CChainActorList::CChainActorList(){
        mChainActorList.reserve(CWorkThreadSystem::getWorkMem(), 59);
        // Detach every node of the freshly reserved list through the real
        // reslist API (reslist::clear -> _reslist_base::clearList).
        mChainActorList.clear();
        unk0.resetIndices();
        unk1DA8[0] = 0;
    }


    // The participant ctors run the inline CChainActor/CChainTemp ctors, store
    // the final vptr and construct the CChainEffect member last; the dtors are
    // empty (every base/member dtor is an empty inline).
    CChainActorPc::CChainActorPc() {}

    CChainActorPc::~CChainActorPc() {}

    CChainActorEne::CChainActorEne() {}

    CChainActorEne::~CChainActorEne() {}

    CChainActorList::~CChainActorList(){
        // Pass 1: destroy every actor through its manual vtable slot 17
        // (same body as Chain_ClearAll, inlined by retail).
        _reslist_node<cf::CChainActor*>* node =
            mChainActorList.mStartNodePtr->mNext;
        while (node != mChainActorList.mStartNodePtr) {
            cf::CChainActor* actor = node->mItem;
            actor->detach();
            node = node->mNext;
        }
        // Pass 2: unlink every node, marking its slot free (mNext = 0).
        _reslist_node<cf::CChainActor*>* head = mChainActorList.mStartNodePtr;
        node = head->mNext;
        while (node != head) {
            _reslist_node<cf::CChainActor*>* cur = node;
            node = cur->mNext;
            _reslist_node<cf::CChainActor*>* prev = cur->mPrev;
            prev->mNext = node;
            node->mPrev = prev;
            cur->mNext = 0;
        }
        unk0.resetIndices();
        unk1DA8[0] = 0;
        // Retail clears the ring once more before releasing the node array.
        mChainActorList.clear();
        // Release the node array through the real reslist API.
        mChainActorList.destroyList();
    }

}


void Chain_ClearAll(cf::CChainActorList* actorList){
    // Pass 1: call the vtable[5] (destroy/remove) hook on every actor.
    _reslist_node<cf::CChainActor*>* node =
        actorList->mChainActorList.mStartNodePtr->mNext;
    while (node != actorList->mChainActorList.mStartNodePtr) {
        node->mItem->detach();
        node = node->mNext;
    }
    // Pass 2: detach every node (marking each slot free via mNext = 0).
    _reslist_node<cf::CChainActor*>* head = actorList->mChainActorList.mStartNodePtr;
    node = head->mNext;
    while (node != head) {
        _reslist_node<cf::CChainActor*>* cur = node;
        node = cur->mNext;
        _reslist_node<cf::CChainActor*>* prev = cur->mPrev;
        prev->mNext = node;
        node->mPrev = prev;
        cur->mNext = 0;
    }
    actorList->unk0.resetIndices();
    actorList->unk1DA8[0] = 0;
}



// Removes every reslist actor whose referenced object is dead.
void Chain_SweepDeadActors(cf::CChainActorList* actorList){
    _reslist_node<cf::CChainActor*>* node = actorList->mChainActorList.mStartNodePtr->mNext;
    while (node != actorList->mChainActorList.mStartNodePtr) {
        cf::CfObjectActor* obj0 = node->mItem->unk0;
        if (lookupWorkAtAddr(static_cast<cf::CfObjectMove*>(obj0)) == 0) {
            cf::CChainActor* actor = node->mItem;
            actor->detach();
            // Pass the node's own item slot so the inlined remove compares
            // curr->mItem against a re-read r30->mItem (retail shape).
            actorList->mChainActorList.remove(node->mItem);
            node = node->mPrev;
        }
        node = node->mNext;
    }
}



// Walks the actor reslist. For each contiguous run of actors where every
// successor keeps vtable[17](first,next) nonzero, records the run members into
// one of two local arrays (chainable via vtable[8] go to chainArr, the rest to
// otherArr), then drives each array's chain/skill linkage through vtable[12].
void Chain_RebuildLinks(cf::CChainActorList* actorList){
    // Stack order matters: retail puts otherArr at r1+0x8 and chainArr at
    // r1+0xf4; MWCC places the first-declared array at the higher slot.
    cf::CChainActor* chainArr[0x3B];
    cf::CChainActor* otherArr[0x3B];
    _reslist_node<cf::CChainActor*>* node =
        actorList->mChainActorList.mStartNodePtr->mNext;
    while (node != actorList->mChainActorList.mStartNodePtr) {
        int chainCount = 0;
        int otherCount = 0;
        int key = node->mItem->getRunKey();
        _reslist_node<cf::CChainActor*>* cur = node;
        while (true) {
            // Both hooks run on the current node; the member is grabbed after
            // the chainable test so no node temp lives across the calls.
            cur->mItem->update();
            if (cur->mItem->checkReady(key) != 0) {
                cf::CChainActor* actor = cur->mItem;
                cur = cur->mNext;
                chainArr[chainCount++] = actor;
            } else {
                cf::CChainActor* actor = cur->mItem;
                cur = cur->mNext;
                otherArr[otherCount++] = actor;
            }
            if (cur == actorList->mChainActorList.mStartNodePtr) break;
            if (node->mItem->isChainableWith(cur->mItem) == 0) break;
        }

        // Pass: link chainable and non-chainable actors into a ring.  When
        // there are at least two chainable actors AND the first passes its
        // vtable[19] gate, chain links use flag=1; otherwise flag=0.  The
        // last slot wraps around (next = i+1 < count ? i+1 : 0).
        int chk = 0;
        if (chainCount >= 2) {
            cf::CChainActor* first = chainArr[0];
            chk = (first != 0) ? first->hasStock() : 0;
        }
        if (chainCount >= 2 && chk != 0) {
            if (chainCount == 1) {
                chainArr[0]->bindEffect(0, 0, 0);
            } else if (chainCount == 2) {
                chainArr[0]->bindEffect(1, chainArr[1], 1);
                chainArr[1]->bindEffect(0, 0, 0);
            } else if (chainCount >= 3) {
                for (int i = 0; i < chainCount; i++) {
                    int next = (i + 1 < chainCount) ? i + 1 : 0;
                    chainArr[i]->bindEffect(1, chainArr[next], 1);
                }
            }
        } else {
            if (chainCount == 1) {
                chainArr[0]->bindEffect(0, 0, 0);
            } else if (chainCount == 2) {
                chainArr[0]->bindEffect(0, chainArr[1], 1);
                chainArr[1]->bindEffect(0, 0, 0);
            } else if (chainCount >= 3) {
                for (int i = 0; i < chainCount; i++) {
                    int next = (i + 1 < chainCount) ? i + 1 : 0;
                    chainArr[i]->bindEffect(0, chainArr[next], 1);
                }
            }
            // Retail tail-duplicates the non-chainable linkage in both arms.
            if (otherCount == 1) {
                otherArr[0]->bindEffect(0, 0, 0);
            } else if (otherCount == 2) {
                otherArr[0]->bindEffect(0, otherArr[1], 1);
                otherArr[1]->bindEffect(0, 0, 0);
            } else if (otherCount >= 3) {
                for (int i = 0; i < otherCount; i++) {
                    int next = (i + 1 < otherCount) ? i + 1 : 0;
                    otherArr[i]->bindEffect(0, otherArr[next], 1);
                }
            }
        }
        if (otherCount == 1) {
            otherArr[0]->bindEffect(0, 0, 0);
        } else if (otherCount == 2) {
            otherArr[0]->bindEffect(0, otherArr[1], 1);
            otherArr[1]->bindEffect(0, 0, 0);
        } else if (otherCount >= 3) {
            for (int i = 0; i < otherCount; i++) {
                int next = (i + 1 < otherCount) ? i + 1 : 0;
                otherArr[i]->bindEffect(0, otherArr[next], 1);
            }
        }

        node = cur;
    }
}


extern "C" cf::CChainActor* Chain_FindOrCreateActor(cf::CChainActorList* actorList, cf::CfObjectActor* obj){
    // Inlined search: testing the call result directly keeps the value in
    // the return register r3 at the merge, matching retail.
    cf::CChainActor* found =
        searchActorByHead(actorList->mChainActorList.mStartNodePtr, (u32)obj);
    if (found == 0) {
        cf::CChainActor* newActor = actorList->unk0.allocActor(obj);
        Chain_InsertOrdered(actorList, newActor);
        if (actorList->unk1DA8[0]) {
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
int Chain_RemoveActor(cf::CChainActorList* actorList, u32 key) {
    _reslist_node<cf::CChainActor*>* head = actorList->mChainActorList.mStartNodePtr;
    _reslist_node<cf::CChainActor*>* node = head->mNext;
    while (node != head) {
        cf::CChainActor* actor = node->mItem;
        if (key == (u32)actor->unk0) {
            actor->detach();
            // Pass the node's own item slot: the inlined remove re-reads
            // node->mItem each iteration (retail keeps the node in r31).
            actorList->mChainActorList.remove(node->mItem);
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
// name Chain_InsertOrdered (call sites must reference it unmangled).
void Chain_InsertOrdered(cf::CChainActorList* actorList, cf::CChainActor* actor) {
    int myVal = actor->getSlotType();
    _reslist_node<cf::CChainActor*>* pre =
        actorList->mChainActorList.mStartNodePtr->mNext;
    while (pre != actorList->mChainActorList.mStartNodePtr) {
        if (pre->mItem->isChainableWith(actor)) {
            while (pre != actorList->mChainActorList.mStartNodePtr &&
                   pre->mItem->isChainableWith(actor)) {
                if (myVal <
                    pre->mItem->getSlotType()) goto place;
                pre = pre->mNext;
            }
            goto place;
        }
        pre = pre->mNext;
    }
place:;
    // Find an empty slot in the preallocated node array and link before @p pre.
    _reslist_node<cf::CChainActor*>* temp;
    int i = actorList->mChainActorList.findFirstEmptySlotIndex();
    temp = &actorList->mChainActorList.mList[i];
    temp->setItem(actor);
    temp->mNext = pre;
    temp->mPrev = pre->mPrev;
    pre->mPrev->mNext = temp;
    pre->mPrev = temp;
}


void Chain_CollectChainable(cf::CChainActorList* actorList, cf::CChainList* other,
                   cf::CfObjectActor* target) {
    // 1. Activate the resident actor whose unk0 references @p target.
    cf::CChainActor* found = findActorByTarget((u32)target, actorList);
    if (found != 0) found->clearStock();
    ChainList_Clear(other);
    // 2. Sweep every actor; the ones chainable against target move into @p other.
    sweepChainable(actorList, other, target);
}


// For each actor in @p list, ensures it is present in @p actorList's reslist
// (adding it via Chain_InsertOrdered when missing), then clears @p list.
void Chain_MergeList(cf::CChainActorList* actorList, cf::CChainList* list){
    cf::CChainList* l = list;
    for (int i = 0; i < (int)l->mCount; i++) {
        cf::CChainActor* actor = (i < (int)list->mCount) ? list->mActors[i] : 0;
        if (findActorForBB4C((u32)actor->unk0, actorList) == 0)
            Chain_InsertOrdered(actorList, actor);
    }
    ChainList_Clear(list);
}

// Removes slave/target actors that have become chainable against @p target.
// First, if an actor directly references @p target (unk0 == target) it is
// activated via its vtable slot 20 and @p other is cleared. Then every
// remaining chainable actor (vtable slot 18 against target, and slot 8
// against target's move subobject) is appended to @p other and removed from
// the reslist.
// Return-inside-loop search helper: when inlined at Chain_CollectChainable's first
// phase, MWCC keeps the key in the caller's incoming param register and emits
// the retail two-branch shape (bne-next / b-merge with li r3,0 at the merge).
static cf::CChainActor* findActorByTarget(u32 key, cf::CChainActorList* actorList) {
    typedef reslist<cf::CChainActor*>::iterator ActorIter;
    for (ActorIter it = actorList->mChainActorList.begin(),
                   end = actorList->mChainActorList.end();
         it != end; ++it) {
        cf::CChainActor* x = *it;
        if (key == (u32)x->unk0) return x;
    }
    return 0;
}

// Sweep body kept as a helper
// parameter web (retail recomputes target+0x3E9C per iteration instead of
// caching it across the loop).
static void sweepChainable(cf::CChainActorList* actorList, cf::CChainList* other,
                           cf::CfObjectActor* target) {
    typedef reslist<cf::CChainActor*>::iterator ActorIter;
    for (ActorIter it = actorList->mChainActorList.begin(),
                   end = actorList->mChainActorList.end();
         it != end; ++it) {
        if ((*it)->isChainableWith(target) != 0) {
            if ((*it)->checkReady(
                    target->CObjectParam_getSelfObjectId()) != 0) {
                ChainList_PushBack(other, *it);
                actorList->mChainActorList.remove(*it);
                --it;
            }
        }
    }
}


// Chain-activation validator
// when the candidate passes its activation gates AND at least two actors in
// the list are chainable against it, else 0.
int Chain_CheckActivatable(cf::CChainActorList* actorList, u32 key){
    cf::CfObjectActor* obj = obj;
    // Locate the actor whose unk0 matches key.
    cf::CChainActor* actor = findActorForKey(actorList, key);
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
    int local = *reinterpret_cast<int*>(static_cast<cf::CObjectState*>(obj->cf::CActorState::unk4)->getStateData());
    if (testActorStatus((void*)key, &local, 0x1f) != 0) return 0;
    if (getAnimModelId(((cf::CChainField3F60*)obj->mTarget[0])) == 0x31)
        return 0;
    if (actor->checkArtsUsable(1) == 0) return 0;
    // Count how many other actors are chainable against the candidate.
    // The end iterator is cached; MWCC keeps the retail sentinel compare.
    int count = 0;
    typedef reslist<cf::CChainActor*>::iterator ActorIter;
    for (ActorIter it = actorList->mChainActorList.begin(),
                   end = actorList->mChainActorList.end();
         it != end; ++it) {
        if ((*it)->isChainableWith(obj) != 0) {
            if ((*it)->checkReady(
                    obj->CObjectParam_getSelfObjectId()) != 0) {
                count++;
            }
        }
    }
    // Retail's bit-twiddled "count >= 2" test: bit 31 of
    // ((count^1)>>1) - ((count^1)&count) is set exactly then.
    int t = count ^ 1;
    return ((u32)((t >> 1) - (t & count))) >> 31;
}

// Head-pointer search body (see forward declaration above).
static cf::CChainActor* searchActorByHead(_reslist_node<cf::CChainActor*>* head,
                                          u32 key) {
    _reslist_node<cf::CChainActor*>* node = head->mNext;
    while (node != head) {
        if (key == (u32)node->mItem->unk0) return node->mItem;
        node = node->mNext;
    }
    return 0;
}
// BB4C-private search: the iterator pair keeps the same inlined walk as the
// original head-pointer form. Best-known shape (banked draft): structural
// bytes match retail exactly; the residual is a fixed r6/r7 Chaitin swap
// between the sentinel and the walker inside the inlined loop (see notes).
// The list API is used here for source shape, not to change codegen.
static cf::CChainActor* findActorForBB4C(u32 key, cf::CChainActorList* actorList) {
    typedef reslist<cf::CChainActor*>::iterator ActorIter;
    for (ActorIter it = actorList->mChainActorList.begin(),
                   end = actorList->mChainActorList.end();
         it != end; ++it) {
        cf::CChainActor* x = *it;
        if (key == (u32)x->unk0) return x;
    }
    return 0;
}


// Returns 1 if some reslist actor is a valid chain-activation target, else 0.
// The target object (actor->unk0) is re-read before each probe so it stays in
// temps across the isBattleStatusActive calls; only the post-check read lives in a
// callee-saved register (retail r31), matching the Chain_SweepDeadActors pattern.
int Chain_HasValidTarget(cf::CChainActorList* actorList){
    _reslist_node<cf::CChainActor*>* node;
    cf::CfObjectActor* obj;
    node = actorList->mChainActorList.mStartNodePtr->mNext;
    while (node != actorList->mChainActorList.mStartNodePtr) {
        if (reinterpret_cast<cf::CfObjectActor*>(node->mItem->unk0)->CBattleState_isStatusActive(0x10c) == 0 &&
            reinterpret_cast<cf::CfObjectActor*>(node->mItem->unk0)->CBattleState_isStatusActive(0xf8) == 0) {
            obj = reinterpret_cast<cf::CfObjectActor*>(node->mItem->unk0);
            int local = *reinterpret_cast<int*>(static_cast<cf::CObjectState*>(reinterpret_cast<cf::CfObjectActor*>(node->mItem->unk0)->cf::CActorState::unk4)->getStateData());
            if (testActorStatus(obj, &local, 0x801) != 0) return 1;
        }
        node = node->mNext;
    }
    return 0;
}

// Same-TU search helper inlined at Chain_CheckActivatable. Argument order (actorList, key)
// reproduces retail's register coloring (the located actor lands in r31).
static cf::CChainActor* findActorForKey(cf::CChainActorList* actorList, u32 key) {
    typedef reslist<cf::CChainActor*>::iterator ActorIter;
    for (ActorIter it = actorList->mChainActorList.begin(),
                   end = actorList->mChainActorList.end();
         it != end; ++it) {
        cf::CChainActor* x = *it;
        if (key == (u32)x->unk0) return x;
    }
    return 0;
}


// When the chain flag bit 1 is set, query a value and emit threshold events.
void Chain_EmitThresholdEvents(cf::CChainFlag* flagObj) {
    if (flagObj->field_0x3F00 & 2) {
        u32 v = SysWinLog_BumpEventValue(0x2f, 1);
        if (v >= 1) {
            SysWinLog_QueueEvent(0x2f);
        }
        if (v >= 0x32) {
            SysWinLog_QueueEvent(0x30);
        }
        if (v >= 0xc8) {
            SysWinLog_QueueEvent(0x31);
        }
        if (v >= 0x3e8) {
            SysWinLog_QueueEvent(0x32);
        }
        lbl_eu_80662A80 = 1;
    }
}


// Emits chain-tally threshold events based on the accumulated counter.
// Single bare-C definition matching retail's bytes; the noinline decl above
// keeps the ChainCounter_Drain call a real bl instead of inlining it here.
// Thresholds 0xBB8/0x7530/0x186A0 queue SysWin events 0x33/0x34/0x35.
void Chain_EmitTallyEvents(unsigned int param) {
    if (param >= 0xBB8) {
        SysWinLog_QueueEvent(0x33);
    }
    if (param >= 0x7530) {
        SysWinLog_QueueEvent(0x34);
    }
    if (param >= 0x186A0) {
        SysWinLog_QueueEvent(0x35);
    }
}


void Chain_EmitCountEvents(cf::CChainFlag* flagObj) {
    if (flagObj->field_0x3F00 & 2) {
        lbl_eu_80662A80++;
        if (lbl_eu_80662A80 >= 4) {
            SysWinLog_QueueEvent(0x36);
        }
        if (lbl_eu_80662A80 >= 5) {
            SysWinLog_QueueEvent(0x37);
        }
    }
}



// Resets the chain-chance state: clears the chain count, both step counters
// and the step flag byte.
extern "C" void ChainChance_Reset(cf::CChainChanceS* chance) {
    chance->mChainCount = 0;
    chance->mField08 = 0;
    chance->mField0A = 0;
    chance->mField0C = 0;
}


// Decrements the chain count; plays the indexed chain sound at the wrap
// point and advances the step counters (field_8 / field_A wraps at 4).
void Chain_TickChanceCount(cf::CChainChanceS* chance) {
    int flag;
    s16 count = chance->mChainCount;
    if (count < 1) {
        flag = 0;
    } else {
        count--;
        chance->mChainCount = count;
        flag = count <= 0;
    }
    if (flag != 0) {
        float snd = lbl_eu_8050EDE0[chance->mField0A];
        CUICfManager_queueFactoryMenu(3, snd);
        // Both counters are read before either store; the wrap check uses
        // the already-updated field0A value.
        int nextB = chance->mField08 + 1;
        int nextA = chance->mField0A + 1;
        chance->mField0A = nextA;
        chance->mField08 = nextB;
        if ((s16)nextA >= 4) chance->mField0A = 3;
    }
}


// Starts a chain message; writes 0xa to the message id on success.
extern "C" int Chain_RollActivation(cf::CChainMsg* msg) {
    // Retail's call site is a stale-register call: no arguments are set up.
    // Route through an unprototyped pointer type so the call passes none;
    // MWCC folds the constant function address back into a direct bl.
    typedef int (*UnprotoChainRollFn)();
    if (((UnprotoChainRollFn)Chain_CheckChanceRoll)() != 0) {  // DEBT(callcast): C symbol with 3 params; retail call site is a stale-register call with no args set up
        chainResolveMemberPtr(0xc3, 0);
        msg->field_0x0 = 0xa;
        return 1;
    }
    return 0;
}


// Rolls the dice on a chain activation between battle objects @p objA and
// @p objB under the chain state in @p chance. The threshold comes from the
// tuning-pool record selected by objA's vtable(+0x308) query, offset by one
// 0x14-byte record when the step flag at +0xC is consumed, and scaled by the
// pair value capped at 5000. Succeeds when mtRand(100) exceeds the score.
// C linkage comes from the Chain_CheckChanceRoll declaration in the TU header
// (retail callers bl the unmangled label; MWCC_CASES CBattleMan_OnActorsEmpty record).
int Chain_CheckChanceRoll(cf::CChainChanceS* chance,
                  cf::CfObjectActor* objA,
                  cf::CfObjectActor* objB) {
    if (chance->mField08 >= 0xf) {
        return 0;
    }
    int tblOff = lbl_eu_8050EDD0[objA->CActorParam_getStatusCount()];
    u32 pair = (u16)getTableValueByPair__Q22cf13CfGameManagerFv(
        objA->unk8C_3, objB->unk8C_3);
    u32 val;
    if (objA->CActorParam_getArtsSlotIds() != 0) {
        objA->CActorParam_getArtsSlotIds();
        val = (u16)IdTable_SumValues((CUnkObj8025FB10*)objA, 0x6b);
    } else {
        val = 0;
    }

    // Consume the step flag: while set, bump the accumulator by 0x14.
    int fv = chance->mField0C;
    chance->mField0C = 0;
    int flagOff = ((-fv | fv) >> 31) & 0x14;

    u32 cnt = pair > 0x1388 ? 0x1388 : pair;
    int off2 = (int)(val + tblOff) + flagOff;
    int q1 = (int)(30.0f * (double)cnt / 5000.0f);
    u32 acc = (u16)(off2 + q1);
    if (pair > 0x1388) {
        u32 over = pair - 0x1388;
        int q2 = (int)(20.0f * (double)over / 5000.0f);
        acc = (u16)(acc + q2);
    }
    int rnd = ml::math::mtRand(100);
    int mixed = (int)acc ^ rnd;
    return (u32)((mixed >> 1) - (mixed & (int)acc)) >> 31;
}


// Reads the current pad press. If a chain-trigger button is held, performs the
// action selected by GetZealResult; writes result to *out and returns 1.
int Chain_ReadPadAction(cf::CChainAction* padState, u8* out){
    if (padState->field_0 > 0) return 0;
    int sel = (int)GetZealObjPtr();
    if (sel == 0) {
        *out = 0;
        return 1;
    }
    CPad* pad = cf::CfGameManager::getCurrentPad();
    // The chain-trigger pad bit depends on controller type (classic vs wii).
    u32 bit = (cf::CfGameManager::isClassicController(-1) != 0)
                  ? (pad->mPressedButtonFlags >> 22) & 1
                  : (pad->mPressedButtonFlags >> 5) & 1;
    if (bit != 0) {
        int action = GetZealResult(sel);
        // Sparse dispatch: goto-chain keeps the retail compare-chain layout with
        // the case bodies appended after the tests (if/else-if would inline them).
        if (action == 1) goto case1;
        if (action == 2) goto case2;
        padState->field_0xc = 0;
        *out = 0;
        return 1;
    case1:
        chainResolveMemberPtr(0xca, 0);
        padState->field_0xc = 0;
        *out = 1;
        return 1;
    case2:
        chainResolveMemberPtr(0xc9, 0);
        padState->field_0xc = 1;
        *out = 1;
        return 1;
    }
    return 0;
}


// Zeroes the actor list: clears the pointer array, count, and flag.
// noinline + extern "C": retail callers emit a real bl to the bare symbol
// ChainList_Clear (MWCC_CASES §8720, §8717).
__declspec(noinline) void ChainList_Clear(cf::CChainList* chainList) {
    memset(chainList->mActors, 0, sizeof(chainList->mActors));
    chainList->mCount = 0;
    chainList->mFlag = 0;
}


// Removes from @p chainList every actor whose referenced object is dead
// (lookupWorkAtAddr), calling vtable[5] and shifting the array down.
void ChainList_SweepDead(cf::CChainList* chainList){
    cf::CChainActor** p;
    int i = 0;
    while (i < (int)chainList->mCount) {
        p = &chainList->mActors[i];
        cf::CfObjectActor* obj0 = (*p)->unk0;
        if (lookupWorkAtAddr(static_cast<cf::CfObjectMove*>(obj0)) == 0) {
            cf::CChainActor* actor = *p;
            actor->detach();
            if ((int)chainList->mCount - i - 1 > 0) {
                memcpy(p, p + 1, ((int)chainList->mCount - 1 - i) * 4);
            }
            chainList->mCount--;
            i--;
        }
        i++;
    }
}


// Calls vtable[4] on every actor in the list (r12 bidirectional dispatch via
// the manual vtable at +0x70).
void ChainList_UpdateAll(cf::CChainList* chainList) {
    for (int i = 0; i < (int)chainList->mCount; i++) {
        cf::CChainActor* a = chainList->mActors[i];
        a->update();
    }
}


// Appends @p p to the actor list at index mCount, then increments mCount.
// noinline + extern "C": retail callers emit a real bl to the bare symbol
// ChainList_PushBack (MWCC_CASES §8720, §8717).
__declspec(noinline) void ChainList_PushBack(cf::CChainList* chainList, cf::CChainActor* p) {
    chainList->mActors[chainList->mCount++] = p;
}



// Removes the actor whose unk0 matches @p key (if any); returns whether found.
int ChainList_RemoveKey(cf::CChainList* chainList, u32 key){
    for (int i = 0; i < (int)chainList->mCount; i++) {
        if ((u32)chainList->mActors[i]->unk0 == key) {
            cf::CChainActor** p = &chainList->mActors[i];
            cf::CChainActor* actor = chainList->mActors[i];
            actor->detach();
            if ((int)chainList->mCount - i - 1 > 0) {
                memcpy(p, p + 1, ((int)chainList->mCount - 1 - i) * 4);
            }
            chainList->mCount--;
            chainList->mFlag = 1;
            return 1;
        }
    }
    return 0;
}


// One chain-link step: fetch the actor at @p slotIdx (null when out of
// range), compute the successor index (the retail min idiom saturates to 0,
// not count, when slotIdx+1 is out of range), and drive the chain vtable[12]
// call. The current actor is fetched through an element pointer (retail's
// strength-reduced moving pointer inside the loops) while the successor uses
// the computed base+index form, exactly like retail.
#define CHAIN_LINK_BODY(idxVar, slotExpr) \
    do { \
        cf::CChainActor* actor = ((idxVar) < (int)chainList->mCount) ? (slotExpr) : 0; \
        int next = (((idxVar) + 1 < (int)chainList->mCount) ? (idxVar) + 1 : 0); \
        cf::CChainActor* nextActor = \
            (next < (int)chainList->mCount) ? chainList->mActors[next] : 0; \
        actor->bindEffect(target, nextActor, 0); \
    } while (0)

// Drives the chain-link call for one slot (@p index), or for every slot when
// @p index is -1: the -1 path nests three slot loops (retail's dead i/j/k ==
// -1 guards fall through, and the != -1 single-slot blocks come after), with
// the innermost re-entering this function per slot.
// extern "C" definition (same idiom as Chain_InsertOrdered/ChainList_Clear): retail's
// symbol is the bare name Chain_LinkList, and the recursive innermost-loop
// call must emit `bl Chain_LinkList` (unmangled) to match retail's reloc.
void Chain_LinkList(cf::CChainList* chainList, int target, int index){
    int i, j, k, m;
    cf::CChainActor** it;
    cf::CChainActor** jt;
    cf::CChainActor** kt;
    if (index == -1) {
        for (i = 0, it = chainList->mActors; i < (int)chainList->mCount; i++, it++) {
            if (i == -1) {
                for (j = 0, jt = chainList->mActors; j < (int)chainList->mCount; j++, jt++) {
                    if (j == -1) {
                        for (k = 0, kt = chainList->mActors; k < (int)chainList->mCount;
                             k++, kt++) {
                            if (k == -1) {
                                for (m = 0; m < (int)chainList->mCount; m++) {
                                    Chain_LinkList(chainList, target, m);
                                }
                            } else {
                                CHAIN_LINK_BODY(k, *kt);
                            }
                        }
                    } else {
                        CHAIN_LINK_BODY(j, *jt);
                    }
                }
            } else {
                CHAIN_LINK_BODY(i, *it);
            }
        }
    } else {
        CHAIN_LINK_BODY(index, chainList->mActors[index]);
    }
}



// For each actor while @p target is nonzero, advances the chain combo
// (vtable[6]) and if the actor is chainable (vtable[23]) and there is a
// distinct next actor, accumulates the arts pair via addTableValueWithClamp.
// The actor pointer is re-read from the list before each use (retail reloads
// *r31 after every call), and the next-index saturation is `(i+1 < count)
// ? i+1 : 0` (the retail min idiom yields 0, not count, when i+1 >= count).
void ChainList_StepTargets(cf::CChainList* chainList, int target){
    for (int i = 0; i < (int)chainList->mCount; i++) {
        chainList->mActors[i]->setChainMode(target);
        if (target != 0 && chainList->mActors[i]->isEnabled() != 0) {
            int next = (i + 1 < (int)chainList->mCount) ? (i + 1) : 0;
            if (i != next) {
                cf::CChainActor* other = chainList->mActors[next];
                addTableValueWithClamp__Q22cf13CfGameManagerFv(
                    reinterpret_cast<cf::CfObjectActor*>(chainList->mActors[i]->unk0)->unk8C_3,
                    reinterpret_cast<cf::CfObjectActor*>(other->unk0)->unk8C_3, 0xa);
            }
        }
    }
}


// Returns 1 if any resident actor's vtable[22] (+0x58) value matches @p key.
int ChainList_HasCount(cf::CChainList* chainList, int key) {
    for (int i = 0; i < (int)chainList->mCount; i++) {
        cf::CChainActor* actor = chainList->mActors[i];
        if (actor->getCharaId() == key)
            return 1;
    }
    return 0;
}


// Returns the list entry whose first u32 field matches @p key.
cf::CChainActor* ChainList_FindKey(cf::CChainList* chainList, u32 key) {
    for (int i = 0; i < (int)chainList->mCount; i++) {
        if ((u32)chainList->mActors[i]->unk0 == key)
            return chainList->mActors[i];
    }
    return 0;
}


// Checks (via testActorStatus) whether the resident actors satisfy @p condition;
// the polarity of the result depends on @p check.
int ChainList_CheckCondition(cf::CChainList* chainList, int target, int check){
    cf::CChainActor** p;
    cf::CfObjectActor* obj;
    if (check == 0) {
        obj = 0;
        p = chainList->mActors;
        for (int i = 0; i < (int)chainList->mCount; i++) {
            obj = reinterpret_cast<cf::CfObjectActor*>((*p)->unk0);
            int local = *reinterpret_cast<int*>(static_cast<cf::CObjectState*>(obj->cf::CActorState::unk4)->getStateData());
            if (testActorStatus(obj, &local, target) != 0) return 1;
            p++;
        }
        return 0;
    }
    obj = 0;
    p = chainList->mActors;
    for (int i = 0; i < (int)chainList->mCount; i++) {
        obj = reinterpret_cast<cf::CfObjectActor*>((*p)->unk0);
        int local = *reinterpret_cast<int*>(static_cast<cf::CObjectState*>(obj->cf::CActorState::unk4)->getStateData());
        if (testActorStatus(obj, &local, target) == 0) return 0;
        p++;
    }
    return 1;
}


// If the counter is positive, runs chain update steps and resets it.
void ChainCounter_Drain(cf::CChainCounter* counter) {
    if (counter->field_0x0 > 0) {
        requestCancelChain__Fv();
        UIWin_GetInstance();
        UIWin_Create6F8B0Win(counter->field_0x0);
        Chain_EmitTallyEvents(counter->field_0x0);
        counter->field_0x0 = 0;
    }
}


// Copies the owner's arts-param tuning values into the 3x8 slot table and
// marks it enabled.
void ChainMusic_SaveSlots(cf::CChainMusic* music, cf::CfObjectActor* owner){
    cf::CArtsSet* arts = reinterpret_cast<cf::CfObjectActor*>(owner)->CActorParam_getArtsSet();
    float fallback = lbl_eu_80668A80[0];
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 8; j++) {
            if (arts->getArtsSlotRC((short)i, (short)j) != 0) {
                music->mSlots[i][j] = ((cf::CAttackParam*)arts->getArtsParamRC2(i, j))->unk80;
            } else {
                music->mSlots[i][j] = fallback;
            }
        }
    }
    music->mEnabled = 1;
}


// Writes the 3x8 slot table back into the owner's arts-param tuning values
// and clears the enable flag.
void ChainMusic_RestoreSlots(cf::CChainMusic* music, cf::CfObjectActor* owner){
    if (music->mEnabled == 0) return;
    cf::CArtsSet* arts = reinterpret_cast<cf::CfObjectActor*>(owner)->CActorParam_getArtsSet();
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 8; j++) {
            if (arts->getArtsSlotRC((short)i, (short)j) != 0) {
                ((cf::CAttackParam*)arts->getArtsParamRC2(i, j))->unk80 = music->mSlots[i][j];
            }
        }
    }
    music->mEnabled = 0;
}

// --- hand-built retail data (splits: .sdata2 80668A80-80668A88) ---
// .sdata2 zero-float pair (retail lbl_eu_80668A80, 8 bytes). Defined at EOF
// so the const value cannot propagate into the functions above (their lfs
// loads stay symbolic, as retail). Zero-initialized: needs the section
// pragma (declspec alone sinks to nobits); the writable flag is immaterial
// (cf. code_80213488's floats, same recipe).
#pragma section data_type ".sdata2" ".sdata2"
extern __declspec(section ".sdata2") float lbl_eu_80668A80[2] = { 0.0f, 0.0f };
#pragma section data_type ".data" ".data"

// --- hand-built retail tables (splits: .rodata 8050ED68-8050EE10,
// .sdata 80662A60-80662A90; the CChainChance/Timer/Member/Actor typeinfo
// before them is compiler-emitted by CChain.o) ---
// Retail keeps RTTI name strings, two tuning tables, ten 8-byte typeinfo
// pairs ({classname, base-or-0}, cf. CScrollBar's RTTI pair) and one s32
// counter in this TU. The TU compiles -RTTI off (configure.py), so MWCC
// emits no __RTTI__/typeinfo names of its own and these definitions own
// .rodata/.sdata outright. .data stays rule-stripped: the compiler vtable
// run for List/reslist/base cannot interleave with the manual vtables, and
// the frozen rule cannot gain the renames; see the t3 report.
// .sdata typeinfo pairs (retail order; E5's second word names the .data
// triple lbl_eu_80538320, still rule-stripped, so it links UNDEF for now).
extern u8 lbl_eu_80538320[];
__declspec(section ".sdata") __attribute__((used)) void* __RTTI__Q22cf15CChainActorList[2] = { (void*)&"cf::CChainActorList"[0], 0 };
__declspec(section ".sdata") __attribute__((used)) void* lbl_eu_80662A68[2] = { (void*)&"reslist<cf::CChainActor *>"[0], lbl_eu_80538320 };
__declspec(section ".sdata") __attribute__((used)) void* lbl_eu_80662A70[2] = { (void*)&"_reslist_base<cf::CChainActor *>"[0], 0 };
__declspec(section ".sdata") __attribute__((used)) void* __RTTI__Q22cf10CChainTemp[2] = { (void*)&"cf::CChainTemp"[0], 0 };
// .sdata event counter (retail initial value 1; the trailing 4 bytes to
// A88 are MWCC's alignment pad for the 8-byte pair that follows).
extern "C" __declspec(section ".sdata") int lbl_eu_80662A80 = 1;

// .rodata tuning tables, emitted after the compiler-pooled name literals.
__declspec(section ".rodata") __attribute__((used)) unsigned short lbl_eu_8050EDD0[8] = { 0, 15, 20, 25, 30, 0, 0, 0 };
extern "C" __declspec(section ".rodata") __attribute__((used)) float lbl_eu_8050EDE0[4] = { 1.0f, 1.2f, 1.4f, 1.6f };

__declspec(section ".rodata") __attribute__((used)) char lbl_eu_8050EDF0[0x20] = "cf::Flusher<cf::CfObjectActor>";
__declspec(section ".sdata") __attribute__((used)) void* lbl_eu_80662A88[2] = { lbl_eu_8050EDF0, 0 };


