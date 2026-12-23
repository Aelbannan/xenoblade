#pragma once

#include <types.h>
#include "monolib/util.hpp"


#include "kyoshin/cf/chain/UnkClass_8027AD70.hpp"

namespace cf {
    class CChainActor;
    class CChainMember;
    class CfObjectActor;

    //size: 0x1DB0
    class CChainActorList {
    public:
        UnkClass_8027AD70 unk0; //0x0
        reslist<CChainActor*> mChainActorList; //0x1D88
        u8 unk1DA8[4];
        //0x1DAC: vtable

        CChainActorList();
        virtual ~CChainActorList();
        inline CChainActor* findActor(CfObjectActor* obj);
        inline void setMoveLocks(int lock);
        void ClearAll();
        void SweepDeadActors();
        void RebuildLinks();
        void FindOrCreateActor(cf::CfObjectActor* obj);
        int RemoveActor(u32 key);
        void InsertOrdered(cf::CChainActor* actor);
        void CollectChainable(cf::CChainMember* other,
                       cf::CfObjectActor* target);
        void MergeList(cf::CChainMember* list);
        int CheckActivatable(cf::CfObjectActor* key);
        int HasValidTarget();
    };

    // Large object manipulated by Chain_EmitCountEvents (u32 flag at 0x3F00).
    class CChainFlag {
    public:
        u8 field_0[0x3F00]; //0x0
        u32 field_0x3F00;   //0x3F00
    };

}
