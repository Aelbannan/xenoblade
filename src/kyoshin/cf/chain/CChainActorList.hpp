#pragma once

#include <types.h>
#include "monolib/util.hpp"


#include "kyoshin/cf/chain/UnkClass_8027AD70.hpp"

namespace cf {
    class CChainActor;
    class CChainList;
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
        void ClearAll();
        void SweepDeadActors();
        void RebuildLinks();
        cf::CChainActor* FindOrCreateActor(cf::CfObjectActor* obj);
        int RemoveActor(u32 key);
        void InsertOrdered(cf::CChainActor* actor);
        void CollectChainable(cf::CChainList* other,
                       cf::CfObjectActor* target);
        void MergeList(cf::CChainList* list);
        int CheckActivatable(cf::CfObjectActor* key);
        int HasValidTarget();
    };

    // size 0xE8: fixed array of CChainActor* with an element count
    // (field at 0xE0) and a byte flag (field at 0xE4).
    class CChainList {
    public:
        CChainActor* mActors[0x38]; //0x0
        u32 mCount;                 //0xE0
        u8 mFlag;                   //0xE4

        CChainActor* getActor(int index) { return index < (int)mCount ? mActors[index] : 0; }
        // Index after @p index, wrapping to the first.
        int getNext(int index) const { return index + 1 < (int)mCount ? index + 1 : 0; }
        void Clear();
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

    // Large object manipulated by Chain_EmitCountEvents (u32 flag at 0x3F00).
    class CChainFlag {
    public:
        u8 field_0[0x3F00]; //0x0
        u32 field_0x3F00;   //0x3F00
    };

}
