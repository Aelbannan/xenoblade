#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainActor.hpp"



namespace cf {
    class CfObjectEne;
    struct CfPartyInfo;
    // The enemy in a chain attack.
    class CChainActorEne : public CChainActor {
    public:
        CChainActorEne() {}
        virtual void attach(CfObjectActor* obj);
        virtual void detach();
        virtual int checkReady(int target);
        virtual void bindEffect(int link, CChainActor* next, int withSound);
        virtual void makeEffect();
        virtual bool isPrimary() const;
        virtual bool isChainableWith(CChainActor* other) { return isChainableWith(other->mObj); }
        virtual bool isChainableWith(CfObjectActor* obj);
        virtual bool hasStock() const;
        virtual void clearStock() const;
        virtual int getSlotType();
        virtual bool isAlwaysValid() { return true; }
        virtual void releaseEffect(cf::CfObjectActor* obj) { mEffect.unlinkOnOwnerMatch(obj); }
        virtual ~CChainActorEne() {}

        CChainEffect mEffect; // 0x74

        // Inline helpers of CChainActorEne.cpp.
        static inline bool isChainEneSpecial(CfObjectEne* obj);
        static inline CfObjectEne* findChainEneTimeline();
        static inline CfPartyInfo* findChainEneActor(CfObjectEne* obj);
    };
}
