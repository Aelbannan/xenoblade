#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/chain/CChainChance.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/chain/CChain.hpp"
#include "kyoshin/menu/CMenuBattleChain.hpp"
// NOTE: CfObjectActor.hpp deliberately not included - it drags in
// CAIAction.hpp whose C-linkage import decls (testActorStatus/CtrlObjectParamWork::getCharEntry)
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

void cf::CChainMember::Clear() {
    memset(mActors, 0, sizeof(mActors));
    mCount = 0;
    mIsMemberRemoved = 0;
}


// Removes the members whose object is gone.
void cf::CChainMember::SweepDead() {
    cf::CChainActor** p;
    int i = 0;
    while (i < (int)mCount) {
        p = &mActors[i];
        cf::CfObjectActor* obj0 = (*p)->mObj;
        if (isLiveObject(static_cast<cf::CfObjectMove*>(obj0)) == 0) {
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


void cf::CChainMember::UpdateAll() {
    for (int i = 0; i < (int)mCount; i++) {
        cf::CChainActor* a = mActors[i];
        a->update();
    }
}


void cf::CChainMember::PushBack(cf::CChainActor* p) {
    mActors[mCount++] = p;
}



// Removes the member of object `key`. Returns whether there was one.
int cf::CChainMember::removeObject(u32 key) {
    for (int i = 0; i < (int)mCount; i++) {
        if ((u32)mActors[i]->mObj == key) {
            cf::CChainActor** p = &mActors[i];
            cf::CChainActor* actor = mActors[i];
            actor->detach();
            if ((int)mCount - i - 1 > 0) {
                memcpy(p, p + 1, ((int)mCount - 1 - i) * 4);
            }
            mCount--;
            mIsMemberRemoved = 1;
            return 1;
        }
    }
    return 0;
}


// Links the actor at @p index to its successor (the last one wraps to the
// first), or every actor in turn when @p index is -1.
void cf::CChainMember::bindEffects(int target, int index) {
    if (index == -1) {
        for (int i = 0; i < (int)mCount; i++) {
            bindEffects(target, i);
        }
    } else {
        cf::CChainActor* actor = getActor(index);
        cf::CChainActor* next = getActor(getNext(index));
        actor->bindEffect(target, next, 0);
    }
}


// Puts every member in or out of the chain mode. Members that go in like their successor a bit more.
void cf::CChainMember::setChainModes(int target) {
    for (int i = 0; i < (int)mCount; i++) {
        mActors[i]->setChainMode(target);
        if (target != 0 && mActors[i]->isEnabled() != 0) {
            int next = (i + 1 < (int)mCount) ? (i + 1) : 0;
            if (i != next) {
                cf::CChainActor* other = mActors[next];
                cf::CfGameManager::addAffinity(
                    mActors[i]->mObj->mDataIndex,
                    other->mObj->mDataIndex, 0xa);
            }
        }
    }
}


// Whether character `key` is a member.
int cf::CChainMember::hasChara(int key) {
    for (int i = 0; i < (int)mCount; i++) {
        cf::CChainActor* actor = mActors[i];
        if (actor->getCharaId() == key)
            return 1;
    }
    return 0;
}


// Member of object `key`, 0 when there is none.
cf::CChainActor* cf::CChainMember::findActor(cf::CfObjectActor* key) {
    for (int i = 0; i < (int)mCount; i++) {
        if (key == mActors[i]->mObj)
            return mActors[i];
    }
    return 0;
}


// Checks (via testActorStatus) whether the resident actors satisfy @p condition;
// the polarity of the result depends on @p check.
int cf::CChainMember::checkStatus(int target, int check) {
    cf::CChainActor** p;
    cf::CfObjectActor* obj;
    if (check == 0) {
        obj = 0;
        p = mActors;
        for (int i = 0; i < (int)mCount; i++) {
            obj = (*p)->mObj;
            if (obj->hasActorStatus(target) != 0) return 1;
            p++;
        }
        return 0;
    }
    obj = 0;
    p = mActors;
    for (int i = 0; i < (int)mCount; i++) {
        obj = (*p)->mObj;
        if (obj->hasActorStatus(target) == 0) return 0;
        p++;
    }
    return 1;
}


// Shows the total damage at the end of the chain.
void cf::CChainCounter::showTotal() {
    if (mValue > 0) {
        CMenuBattleChain::requestCancel();
        CUIWindowManager::getInstance();
        CUIWindowManager::createBattleEnd(mValue);
        emitChainTallyEvents(mValue);
        mValue = 0;
    }
}


void cf::CChainTemp::saveRecasts(cf::CfObjectActor* owner){
    cf::CArtsSet* arts = owner->getArtsSet();
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 8; j++) {
            if (arts->getArtsSlotRC((short)i, (short)j) != 0) {
                mRecasts[i][j] = ((cf::CAttackParam*)arts->getArtsParamRC2(i, j))->mRecastLeft;
            } else {
                mRecasts[i][j] = 0.0f;
            }
        }
    }
    mEnabled = true;
}


void cf::CChainTemp::restoreRecasts(cf::CfObjectActor* owner){
    if (!mEnabled) return;
    cf::CArtsSet* arts = owner->getArtsSet();
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 8; j++) {
            if (arts->getArtsSlotRC((short)i, (short)j) != 0) {
                ((cf::CAttackParam*)arts->getArtsParamRC2(i, j))->mRecastLeft = mRecasts[i][j];
            }
        }
    }
    mEnabled = false;
}
