#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/chain/CChainActor.hpp"

namespace cf {
    //size: 0xEC
    // The member list of the chain: a fixed array of CChainActor* with an
    // element count and a byte flag. Retail's hierarchy for this class is empty
    // (no list base): __vt__Q22cf12CChainMember = {RTTI, 0, dtor}. The inline
    // dtor's weak copy is in CBattleManager.o, the vtable/RTTI in CChain.o (the
    // TU whose CChain ctor constructs the member).
    class CChainMember {
    public:
        CChainActor* mActors[0x38]; //0x0
        u32 mCount;                 //0xE0
        u8 mFlag;                   //0xE4
        //0xE8: vtable

        CChainMember() { Clear(); }
        virtual ~CChainMember() {}

        CChainActor* getActor(int index) { return index < (int)mCount ? mActors[index] : 0; }
        // Index after @p index, wrapping to the first.
        int getNext(int index) const { return index + 1 < (int)mCount ? index + 1 : 0; }
        void Clear();
        // name-guess: releases the effects of every member.
        void releaseEffects(int param) {
            for (int i = 0; i < (int)mCount; i++) {
                CChainActor* actor = mActors[i];
                actor->releaseEffect(param);
            }
        }
        void SweepDead();
        void UpdateAll();
        void PushBack(cf::CChainActor* p);
        int RemoveKey(u32 key);
        void StepTargets(int target);
        int HasCount(int key);
        cf::CChainActor* FindKey(cf::CfObjectActor* key);
        int CheckCondition(int target, int check);
        void LinkList(int target, int index);
    };
}
