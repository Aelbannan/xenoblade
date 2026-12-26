#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/chain/CChainActor.hpp"

namespace cf {
    // The members of the chain: an array of CChainActor* with its count and a flag. Size 0xEC.
    class CChainMember {
    public:
        CChainActor* mActors[0x38]; //0x0 in the order of their turns
        u32 mCount;                 //0xE0
        bool mIsMemberRemoved;      //0xE4 a member died or left: the chain ends. name-guess

        CChainMember() { Clear(); }
        virtual ~CChainMember() {}

        s16 getCount() const { return mCount; }  // name-guess
        CChainActor* getActor(int index) { return index < (int)mCount ? mActors[index] : nullptr; }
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
        void releaseEffects(cf::CfObjectActor* obj) {
            for (int i = 0; i < (int)mCount; i++) {
                CChainActor* actor = mActors[i];
                actor->releaseEffect(obj);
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
        int removeObject(cf::CfObjectActor* obj);
        void setChainModes(int target);
        bool hasChara(int key);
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
