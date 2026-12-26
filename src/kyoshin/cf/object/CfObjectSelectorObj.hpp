#pragma once

#include <types.h>
#include "kyoshin/cf/CfObjectEnumList.hpp"

class CScn;

namespace cf{

    class CfObjectMove;
    class CfObjectActor;
    class CfObjectSelectorData;

    // A search for a target: the list of candidates and the request it answers. Size 0x306C. CfObjectSelectorData has
    // two of them.
    class CfObjectSelectorObj{
    public:
        // name-guess: bits of mFlags. 0x20 keeps the result, too, nothing sets it.
        enum Flag {
            SEL_PENDING = 0x1, // a request waits for its result
            SEL_NEXT = 0x4, // step to the next object
            SEL_PREV = 0x8, // step to the previous one
            SEL_LOST = 0x10, // found nothing, or the object is gone
            SEL_STEP_LOCK = 0x40 // keeps the result, see setStepLock
        };

        CfObjectSelectorObj() : mResult(0), mEnumType(0), mScene(nullptr), mSource(nullptr), mRange(0.0f), mFlags(0) {}
        virtual ~CfObjectSelectorObj();

        static void create();
        static void destroy();

        void runRequest();
        void reset() {
            mResult = 0;
            mEnumType = 0;
            mEnumFilter = 0;
            mScene = nullptr;
            mSource = nullptr;
            mRange = 0.0f;
            mFlags = 0;
            mList.destroy();
        }

        // Starts a request: `src` is the origin of the range, `startId` the object to start from (0 = the nearest one).
        void setRequest(CfObjectMove* src, u32 type, u32 filter, u32 startId) {
            mFlags = (mFlags | SEL_PENDING) & ~(SEL_NEXT | SEL_PREV);
            mSource = src;
            mResult = startId;
            mEnumType = type;
            mEnumFilter = filter;
        }

        // Ends the pending request: returns its result and empties the lists.
        u32 takeResult() {
            if (!(mFlags & SEL_PENDING)) return 0;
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
                mFlags |= SEL_STEP_LOCK;
            } else {
                mFlags &= ~SEL_STEP_LOCK;
            }
        }

        CfObjEnumList mList;     // 0x0004
        u32 mResult;             // 0x3044 selected object id (0 = none)
        u32 mEnumType;           // 0x3048
        u32 mEnumFilter;         // 0x304C (CfObjEnumList::EnumOption)
        CScn* mScene;            // 0x3050 on-screen filter view
        CfObjectMove* mSource;   // 0x3054 range origin
        f32 mRange;              // 0x3058 (0 = no range filter)
        f32 mConeRange;          // 0x305C
        f32 mConeAngle;          // 0x3060
        CfObjectActor* mOwner;   // 0x3064
        u32 mFlags;              // 0x3068 Flag
    }; //size = 0x306C

    // The target selection of the player: what is near, and the two requests. Size 0xC188. The one instance is
    // made and deleted by CfObjectSelectorObj::create/destroy.
    class CfObjectSelectorData{
    public:
        // name-guess: bits of mFlags.
        enum Flag {
            FLAG_NO_UNIT = 0x1, // the low byte: the unit a request runs on
            FLAG_PRIMARY = 0x2,
            FLAG_SECONDARY = 0x4,
            FLAG_STEP_LOCK = 0x100,
            FLAG_NO_AUTO_TARGET = 0x400 // nothing is targeted by itself
        };

        CfObjectSelectorData() : mFlags(0) {}

        // name-guess: setRange, isAutoTargetOff, requestTarget and setup.
        void setRange(float range);
        unsigned long isAutoTargetOff();
        void requestNextTarget();
        void requestPrevTarget();
        void setRequestParams(unsigned int type, unsigned int filter, unsigned int startId);
        bool issueRequest(unsigned int type, unsigned int filter, unsigned int startId);
        u32 fetchResult();
        bool requestTarget(unsigned int startId);
        void setup(CfObjectActor* owner, CScn* scene);
        void lockStep(u32 lock); // name-guess
        bool reissueRequest();
        void resetState();
        void frameUpdate();
        bool isStepLocked() const { return (mFlags & FLAG_STEP_LOCK) != 0; }
        u32 getPrimaryResult() { return mPrimary.mResult; }

        CfObjEnumList mList1;        // 0x0000 candidates in range/cone
        CfObjEnumList mList2;        // 0x3040 secondary candidates
        u32 mPrevCount;              // 0x6080 mList2 count at the last update
        u32 pad_6084[2];             // 0x6084
        u32 mReqType;                // 0x608C
        u32 pad_6090;                // 0x6090
        u32 mReqFilter;              // 0x6094
        u32 mReqStartId;                // 0x6098
        u32 pad_609C;                // 0x609C
        CfObjectSelectorObj mPrimary;   // 0x60A0
        CfObjectSelectorObj mSecondary; // 0x910C
        CfObjectSelectorObj* mActive;   // 0xC178 unit the current request runs on
        CfObjectActor* mOwner;          // 0xC17C
        u32 mFlags;                     // 0xC180 Flag
        CScn* mScene;                   // 0xC184

        // name-guess: id of the object the player has targeted (0 = none).
        u32 getTargetId() const { return mPrimary.mResult; }

        static CfObjectSelectorData* getInstance();
    }; //size = 0xC188

} //namespace cf

