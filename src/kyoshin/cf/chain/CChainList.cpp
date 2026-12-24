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
#include "kyoshin/CUIWindowManager.hpp"

// Zeroes the actor list: clears the pointer array, count, and flag.
void cf::CChainMember::Clear() {
    memset(mActors, 0, sizeof(mActors));
    mCount = 0;
    mFlag = 0;
}


// Removes from @p chainList every actor whose referenced object is dead
// (lookupWorkAtAddr), calling vtable[5] and shifting the array down.
void cf::CChainMember::SweepDead() {
    cf::CChainActor** p;
    int i = 0;
    while (i < (int)mCount) {
        p = &mActors[i];
        cf::CfObjectActor* obj0 = (*p)->unk0;
        if (lookupWorkAtAddr(static_cast<cf::CfObjectMove*>(obj0)) == 0) {
            cf::CChainActor* actor = *p;
            actor->detach();
            if ((int)mCount - i - 1 > 0) {
                memcpy(p, p + 1, ((int)mCount - 1 - i) * 4);
            }
            mCount--;
            i--;
        }
        i++;
    }
}


// Calls vtable[4] on every actor in the list (r12 bidirectional dispatch via
// the manual vtable at +0x70).
void cf::CChainMember::UpdateAll() {
    for (int i = 0; i < (int)mCount; i++) {
        cf::CChainActor* a = mActors[i];
        a->update();
    }
}


// Appends @p p to the actor list at index mCount, then increments mCount.
void cf::CChainMember::PushBack(cf::CChainActor* p) {
    mActors[mCount++] = p;
}



// Removes the actor whose unk0 matches @p key (if any); returns whether found.
int cf::CChainMember::RemoveKey(u32 key) {
    for (int i = 0; i < (int)mCount; i++) {
        if ((u32)mActors[i]->unk0 == key) {
            cf::CChainActor** p = &mActors[i];
            cf::CChainActor* actor = mActors[i];
            actor->detach();
            if ((int)mCount - i - 1 > 0) {
                memcpy(p, p + 1, ((int)mCount - 1 - i) * 4);
            }
            mCount--;
            mFlag = 1;
            return 1;
        }
    }
    return 0;
}


// Links the actor at @p index to its successor (the last one wraps to the
// first), or every actor in turn when @p index is -1.
void cf::CChainMember::LinkList(int target, int index) {
    if (index == -1) {
        for (int i = 0; i < (int)mCount; i++) {
            LinkList(target, i);
        }
    } else {
        cf::CChainActor* actor = getActor(index);
        cf::CChainActor* next = getActor(getNext(index));
        actor->bindEffect(target, next, 0);
    }
}


// For each actor while @p target is nonzero, advances the chain combo
// (vtable[6]) and if the actor is chainable (vtable[23]) and there is a
// distinct next actor, accumulates the arts pair via addTableValueWithClamp.
// The actor pointer is re-read from the list before each use (retail reloads
// *r31 after every call), and the next-index saturation is `(i+1 < count)
// ? i+1 : 0` (the retail min idiom yields 0, not count, when i+1 >= count).
void cf::CChainMember::StepTargets(int target) {
    for (int i = 0; i < (int)mCount; i++) {
        mActors[i]->setChainMode(target);
        if (target != 0 && mActors[i]->isEnabled() != 0) {
            int next = (i + 1 < (int)mCount) ? (i + 1) : 0;
            if (i != next) {
                cf::CChainActor* other = mActors[next];
                cf::CfGameManager::addTableValueWithClamp(
                    mActors[i]->unk0->unk8C_3,
                    other->unk0->unk8C_3, 0xa);
            }
        }
    }
}


// Returns 1 if any resident actor's vtable[22] (+0x58) value matches @p key.
int cf::CChainMember::HasCount(int key) {
    for (int i = 0; i < (int)mCount; i++) {
        cf::CChainActor* actor = mActors[i];
        if (actor->getCharaId() == key)
            return 1;
    }
    return 0;
}


// Returns the list entry whose first u32 field matches @p key.
cf::CChainActor* cf::CChainMember::FindKey(cf::CfObjectActor* key) {
    for (int i = 0; i < (int)mCount; i++) {
        if (key == mActors[i]->unk0)
            return mActors[i];
    }
    return 0;
}


// Checks (via testActorStatus) whether the resident actors satisfy @p condition;
// the polarity of the result depends on @p check.
int cf::CChainMember::CheckCondition(int target, int check) {
    cf::CChainActor** p;
    cf::CfObjectActor* obj;
    if (check == 0) {
        obj = 0;
        p = mActors;
        for (int i = 0; i < (int)mCount; i++) {
            obj = (*p)->unk0;
            u32 local = *reinterpret_cast<int*>(static_cast<cf::CObjectState*>(obj->cf::CActorState::unk4)->getStateData());
            if (testActorStatus(obj, &local, target) != 0) return 1;
            p++;
        }
        return 0;
    }
    obj = 0;
    p = mActors;
    for (int i = 0; i < (int)mCount; i++) {
        obj = (*p)->unk0;
        u32 local = *reinterpret_cast<int*>(static_cast<cf::CObjectState*>(obj->cf::CActorState::unk4)->getStateData());
        if (testActorStatus(obj, &local, target) == 0) return 0;
        p++;
    }
    return 1;
}


// If the counter is positive, runs chain update steps and resets it.
void cf::CChainCounter::drain() {
    if (mValue > 0) {
        requestCancelChain();
        CUIWindowManager::getInstance();
        CUIWindowManager::createBattleEnd(mValue);
        Chain_EmitTallyEvents(mValue);
        mValue = 0;
    }
}


// Copies the owner's arts-param tuning values into the 3x8 slot table and
// marks it enabled.
void cf::CChainTemp::saveSlots(cf::CfObjectActor* owner){
    cf::CArtsSet* arts = owner->CActorParam_getArtsSet();
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 8; j++) {
            if (arts->getArtsSlotRC((short)i, (short)j) != 0) {
                mSlots[i][j] = ((cf::CAttackParam*)arts->getArtsParamRC2(i, j))->unk80;
            } else {
                mSlots[i][j] = 0.0f;
            }
        }
    }
    mEnabled = true;
}


// Writes the 3x8 slot table back into the owner's arts-param tuning values
// and clears the enable flag.
void cf::CChainTemp::restoreSlots(cf::CfObjectActor* owner){
    if (!mEnabled) return;
    cf::CArtsSet* arts = owner->CActorParam_getArtsSet();
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 8; j++) {
            if (arts->getArtsSlotRC((short)i, (short)j) != 0) {
                ((cf::CAttackParam*)arts->getArtsParamRC2(i, j))->unk80 = mSlots[i][j];
            }
        }
    }
    mEnabled = false;
}
