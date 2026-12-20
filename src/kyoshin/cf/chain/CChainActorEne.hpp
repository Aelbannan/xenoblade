#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainActor.hpp"



namespace cf {
    class CfObjectEne;
    struct CPartsChangeWorkSlot;
    // Enemy chain participant (size 0x80). Its vtable (retail 0x80538458) is
    // emitted by CChainActorEne.o, the key-function TU; the ctor and dtor
    // live in CChainActorList.o, so the dtor is declared after the overrides.
    class CChainActorEne : public CChainActor {
    public:
        CChainActorEne();
        virtual void attach(CfObjectActor* obj);
        virtual void detach();
        virtual int checkReady(int target);
        virtual void bindEffect(int link, CChainActor* next, int arg);
        virtual void makeEffect();
        virtual int isPrimary() const;
        virtual int isChainableWith(CChainActor* other) { return isChainableWith(other->unk0); }
        virtual int isChainableWith(CfObjectActor* obj);
        virtual int hasStock() const;
        virtual void clearStock() const;
        virtual int getSlotType();
        virtual int isAlwaysValid() { return 1; }
        virtual void releaseEffect(int obj) { chainUnlinkOnOwnerMatch(&mEffect, obj); }
        virtual ~CChainActorEne();

        CChainEffect mEffect; // 0x74

        // Inline helpers used by the enemy-chain virtuals. Definitions live
        // in CChainActorEne.cpp next to the view types.
        static inline bool isChainEneSpecial(CfObjectEne* obj);
        static inline CfObjectEne* findChainEneTimeline();
        static inline CPartsChangeWorkSlot* findChainEneActor(CfObjectEne* obj);
    };
}
