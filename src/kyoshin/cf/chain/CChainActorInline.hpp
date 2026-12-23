#pragma once

// Inline functions of the chain classes that dereference the battle object.
// CChainActor.hpp only forward-declares cf::CfObjectActor (it is pulled into ~90
// TUs through CBattleManager.hpp), so they live here.
#include "kyoshin/cf/chain/CChainActor.hpp"
#include "kyoshin/cf/chain/CChainActorPc.hpp"
#include "kyoshin/cf/chain/CChainMember.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/code_8025FB10.hpp"

namespace cf {
    // name-guess: clears a battle status on every member that has it.
    inline void CChainMember::clearStatus(u32 status) {
        CChainActor* actor;
        for (int i = 0; i < (int)mCount; i++) {
            actor = mActors[i];
            if (actor->unk0->CBattleState_isStatusActive(status) != 0) {
                actor->unk0->CBattleState_clearStatusId(status);
            }
        }
    }

    // Party actors chain while CfObject +0x64 bit 1 is set.
    inline int CChainActorPc::isChainableWith(CfObjectActor* obj) { return (obj->unk64 >> 1) & 1; }

    inline float getActorStatusRate(CfObjectActor* obj, int id) {
        if (obj->CActorParam_getStatusTable() != 0) {
            return 0.01f * (float)obj->CActorParam_getStatusTable()->SumValues(id);
        }
        return 0.0f;
    }
}
