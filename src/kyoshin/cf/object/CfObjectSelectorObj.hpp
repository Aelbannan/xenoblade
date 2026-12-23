#pragma once

#include <types.h>
#include "kyoshin/cf/CfObjectEnumList.hpp"

class CScn;

namespace cf{

    class CfObjectMove;
    class CfObjectActor;
    class CfObjectSelectorData;

    // Target selector unit (retail RTTI "cf::CfObjectSelectorObj", size
    // 0x306C): one enum list plus the request it answers. The selector
    // singleton embeds two of them (primary +0x60A0, secondary +0x910C).
    class CfObjectSelectorObj{
    public:
        CfObjectSelectorObj() : mResult(0), mEnumType(0), mScene(NULL), mSource(NULL), mRange(0.0f), mFlags(0) {}
        virtual ~CfObjectSelectorObj();

        static void create();
        static void destroy();

        void runRequest();
        void reset() {
            mResult = 0;
            mEnumType = 0;
            mEnumFilter = 0;
            mScene = NULL;
            mSource = NULL;
            mRange = 0.0f;
            mFlags = 0;
            mList.destroy();
        }

        // Arms a pending request: source object, enum options, result seed.
        void setRequest(CfObjectMove* src, u32 type, u32 filter, u32 seed) {
            mFlags = (mFlags | 1) & 0xFFFFFFF3;
            mSource = src;
            mResult = seed;
            mEnumType = type;
            mEnumFilter = filter;
        }

        // Ends the pending request: returns its result and empties the lists.
        u32 takeResult() {
            if (!(mFlags & 1)) return 0;
            u32 result = mResult;
            mFlags = 0;
            mResult = 0;
            mList.mObjList.mCount = 0;
            mList.mObjInfo.mCount = 0;
            return result;
        }

        // While set, a request keeps its result instead of stepping to a neighbour.
        void setStepLock(u32 lock) {
            if (lock != 0) {
                mFlags |= 0x40;
            } else {
                mFlags &= ~0x40;
            }
        }

        CfObjEnumList mList;     // 0x0004
        u32 mResult;             // 0x3044 selected object id (0 = none)
        u32 mEnumType;           // 0x3048
        u32 mEnumFilter;         // 0x304C (bit 0x4000: distance/cone pass)
        CScn* mScene;            // 0x3050 on-screen filter view
        CfObjectMove* mSource;   // 0x3054 range origin
        f32 mRange;              // 0x3058 (0 = no range filter)
        f32 mConeRange;          // 0x305C
        f32 mConeAngle;          // 0x3060
        CfObjectActor* mOwner;   // 0x3064
        u32 mFlags;              // 0x3068 bit0 pending, 2/3 step dir, 4 lost
    }; //size = 0x306C

    // Selector singleton (0xC188): candidate lists plus the primary and
    // secondary selector units. Owned by CfObjectSelectorObj::create/destroy.
    class CfObjectSelectorData{
    public:
        CfObjectSelectorData() : mFlags(0) {}

        void setFloatPair(float val);
        unsigned long testFlagBit10();
        void setTargetFlag04();
        void setTargetFlag08();
        void setRequestParams(unsigned int a, unsigned int b, unsigned int c);
        bool issueRequest(unsigned int a, unsigned int b, unsigned int c);
        u32 fetchResult();
        bool updateFilter(unsigned int c);
        void reinitState(CfObjectActor* owner, CScn* scene);
        void setActive(u32 active);
        bool reissueRequest();
        void resetState();
        void frameUpdate();
        u32 isStepLocked() const { return mFlags & 0x100; }
        u32 getPrimaryResult() { return mPrimary.mResult; }

        CfObjEnumList mList1;        // 0x0000 candidates in range/cone
        CfObjEnumList mList2;        // 0x3040 secondary candidates
        u32 mPrevCount;              // 0x6080 mList2 count at the last update
        u32 _6084[2];                // 0x6084
        u32 mReqType;                // 0x608C
        u32 _6090;                   // 0x6090
        u32 mReqFilter;              // 0x6094
        u32 mReqSeed;                // 0x6098
        u32 _609C;                   // 0x609C
        CfObjectSelectorObj mPrimary;   // 0x60A0
        CfObjectSelectorObj mSecondary; // 0x910C
        CfObjectSelectorObj* mActive;   // 0xC178 unit the current request runs on
        CfObjectActor* mOwner;          // 0xC17C
        u32 mFlags;                     // 0xC180 low byte = active unit, 0x100 active, 0x400 lock
        CScn* mScene;                   // 0xC184

        // name-guess: id of the object the player has targeted (0 = none).
        u32 getTargetId() const { return mPrimary.mResult; }
    }; //size = 0xC188

} //namespace cf

// Owned by CfObjectSelectorObj.cpp.
cf::CfObjectSelectorData* Selector_GetInstance();
