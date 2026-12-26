#pragma once

// Inline functions of the chain classes that dereference the battle object.
// CChainActor.hpp only forward-declares cf::CfObjectActor (it is pulled into ~90
// TUs through CBattleManager.hpp), so they live here.
#include "kyoshin/cf/chain/CChainActor.hpp"
#include "kyoshin/cf/chain/CChainActorPc.hpp"
#include "kyoshin/cf/chain/CChainMember.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"

namespace cf {
    // name-guess: clears a battle status on every member that has it.
    inline void CChainMember::clearStatus(u32 status) {
        CChainActor* actor;
        for (int i = 0; i < (int)mCount; i++) {
            actor = mActors[i];
            if (actor->mObj->isStatusActive(status)) {
                actor->mObj->clearStatusId(status);
            }
        }
    }

    // Party members (KIND_PC) chain with each other.
    inline bool CChainActorPc::isChainableWith(CfObjectActor* obj) { return (obj->mKindFlags & cf::CfObject::KIND_PC) != 0; }

    inline float getActorStatusRate(CfObjectActor* obj, int id) {
        if (obj->getStatusTable() != nullptr) {
            return 0.01f * (float)obj->getStatusTable()->SumValues(id);
        }
        return 0.0f;
    }
}

// Raises the damage by the rate of one actor status. name-guess
static inline void addDamageRate(cf::CActorMove* damage, cf::CfObjectActor* obj, int id) {
    f32 bonus = (f32)damage->getRoundedDamage() * cf::getActorStatusRate(obj, id);
    damage->mDamage += bonus;
    damage->mDamageRate += cf::getActorStatusRate(obj, id);
}
