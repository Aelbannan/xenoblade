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
        CChainActor* mActors[0x38]; //0x0 in the order of their turns
        u32 mCount;                 //0xE0
        u8 mIsMemberRemoved;        //0xE4 a member died or left: the chain ends. name-guess
        //0xE8: vtable

        CChainMember() { Clear(); }
        virtual ~CChainMember() {}

        s16 getCount() const { return mCount; }  // name-guess
        CChainActor* getActor(int index) { return index < (int)mCount ? mActors[index] : 0; }
        // Index after @p index, wrapping to the first.
        int getNext(int index) const { return index + 1 < (int)mCount ? index + 1 : 0; }
        // Index after @p index, or before it, wrapping around. name-guess
        s8 stepIndex(s8 index, u8 backward) const {
            if (backward == 0) {
                index++;
                if (!(getCount() > index)) index = 0;
            } else {
                index--;
                if (index < 0) index = getCount() - 1;
            }
            return index;
        }
        void Clear();
        // name-guess: releases the effects of every member.
        void releaseEffects(int param) {
            for (int i = 0; i < (int)mCount; i++) {
                CChainActor* actor = mActors[i];
                actor->releaseEffect(param);
            }
        }
        // name-guess: points every member at the same target.
        void setTargetIds(int key) {
            for (int i = 0; i < (int)mCount; i++) {
                mActors[i]->setTargetId(key);
            }
        }
        inline void clearStatus(u32 status);
        void SweepDead();
        void UpdateAll();
        void PushBack(cf::CChainActor* p);
        // name-guess: the six below.
        int removeObject(u32 key);
        void setChainModes(int target);
        int hasChara(int key);
        cf::CChainActor* findActor(cf::CfObjectActor* key);
        int checkStatus(int target, int check);
        void bindEffects(int target, int index);
    };

    // name-guess: locks or frees every listed actor and keeps the state.
    inline void CChainActorList::setMoveLocks(int lock) {
        for (reslist<CChainActor*>::iterator it = mChainActorList.begin(); it != mChainActorList.end(); ++it) {
            (*it)->setMoveLock(lock);
        }
        mIsMoveLocked = lock;
    }
}
