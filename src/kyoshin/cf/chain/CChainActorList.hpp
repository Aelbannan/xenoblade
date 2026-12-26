#pragma once

#include <types.h>
#include "monolib/util.hpp"


#include "kyoshin/cf/chain/CChainActorPool.hpp"

namespace cf {
    class CChainActor;
    class CChainMember;
    class CfObjectActor;

    //size: 0x1DB0
    class CChainActorList {
    public:
        CChainActorPool mPool; //0x0
        reslist<CChainActor*> mChainActorList; //0x1D88
        u8 mIsMoveLocked; //0x1DA8 the listed actors are held in place. name-guess

        CChainActorList();
        virtual ~CChainActorList();
        inline CChainActor* findActor(CfObjectActor* obj);
        inline void setMoveLocks(int lock);
        void ClearAll();
        void SweepDeadActors();
        void RebuildLinks();
        void FindOrCreateActor(cf::CfObjectActor* obj);
        int RemoveActor(cf::CfObjectActor* obj);
        void InsertOrdered(cf::CChainActor* actor);
        void CollectChainable(cf::CChainMember* members,
                       cf::CfObjectActor* starter);
        void MergeList(cf::CChainMember* list);
        int CheckActivatable(cf::CfObjectActor* starter);
        bool isAnyActing();
    };

}
