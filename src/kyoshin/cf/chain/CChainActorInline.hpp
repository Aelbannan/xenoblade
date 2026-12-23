#pragma once

// Inline bodies of the cf::CChainActor virtuals that dereference the battle
// object (cf::CfObjectActor). CChainActor.hpp only forward-declares the actor
// (it is pulled into ~90 TUs through CBattleManager.hpp), so these live here
// and are included by the TUs that call them or emit their weak copies
// (CChain.o, CChainActor.o, CChainActorList.o, CChainActorPc.o, CChainActorEne.o).
// CChainActorPc::isChainableWith(CfObjectActor*) is here for the same reason.
#include "kyoshin/cf/chain/CChainActor.hpp"
#include "kyoshin/cf/chain/CChainActorPc.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/code_8025FB10.hpp"

namespace cf {
    // Chara id of the battle object (CfObjectModel +0x8C).
    inline int CChainActor::getCharaId() { return unk0->unk8C_3; }
    // Run key of the battle object's CfObjectMove sub-object (+0x3E9C).
    inline int CChainActor::getRunKey() { return unk0->CObjectParam_getSelfObjectId(); }
    inline void CChainActor::setRunKey(int key) { unk0->CObjectParam_signalActionEnd(key); }
    inline int CChainActor::isBusy() { return unk0->CActorParam_isBattleLocked(); }

    // Party actors chain while CfObject +0x64 bit 1 is set.
    inline int CChainActorPc::isChainableWith(CfObjectActor* obj) { return (obj->unk64 >> 1) & 1; }

    inline float getActorStatusRate(CfObjectActor* obj, int id) {
        if (obj->CActorParam_getStatusTable() != 0) {
            return 0.01f * (float)obj->CActorParam_getStatusTable()->SumValues(id);
        }
        return 0.0f;
    }
}
