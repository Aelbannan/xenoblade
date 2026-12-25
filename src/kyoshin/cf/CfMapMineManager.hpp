#pragma once

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CUIWindowManager.hpp"

#include <types.h>
#include <string.h>
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "macros.h"
#include "monolib/math/CVec3.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/util/fixed_array.hpp"
#include "monolib/util/fixed_ring.hpp"
#include "monolib/util/reslist.hpp"

#include "kyoshin/cf/CItemImpl.hpp"

#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CUICfManager.hpp"
class CScn;
#include "monolib/util/MemManager.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/CfMapObjList.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
class CfObjectManager;
struct CfSpawnRecord;

extern u16 gmMapId;                 // sbss: current area id
extern u16 gmAreaId;                 // sbss: current area sub-id

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------

// One on-screen mine message (ring-buffer slot, 0x48 bytes).
struct MineMsg {
    ml::FixStr<64> mText; // 0x00
    f32 mTime;            // 0x44
};

// Sound-effect timeout entry.
struct MineSoundTimer {
    MineSoundTimer() : mId(0), mTime(0.0f) {}

    u32 mId;           // 0x0
    f32 mTime;         // 0x4
};

// One mine point in the save data (CfNandManager keeps 150 of them).
struct MineSaveRecord {
    u16 mTimer; // 0x0
    u8 mCount;  // 0x2
    u8 mRow;    // 0x3  0 ends the list
    u8 mArea;   // 0x4
    u8 mSub;    // 0x5
};


namespace cf {

class CfMapMineManager {
public:
    // One place of ether crystals or items on the map.
    struct MinePoint {
        MinePoint() : mEffect(0), mPointObject(0), mResetTimer(0.0f), mItemId(0), mMapObjId(0) {
            mFlagId = 0;
            mFlagCount = 0;
        }

        bool isLod() const { return mFlagLod; }
        bool canMine() const { return mFlagNearby && mFlagCount != 0; }

        // Drop the scene objects that are still alive.
        void release() {
            if (mEffect != NULL && isLiveObject(mEffect) != 0) {
                gmRemoveObject(mEffect);
                mEffect = NULL;
            }
            if (mPointObject != NULL && isLiveObject(mPointObject) != 0) {
                gmRemoveObject(mPointObject);
                mPointObject = NULL;
            }
            mEffect = NULL;
            mPointObject = NULL;
        }
        void show(u32 full) const;

        cf::CfObjectEff* mEffect; // 0x00  point effect
        cf::CfObjectPoint* mPointObject; // 0x04  point object (createObject 0x4000)
        ml::CVec3 mPos;   // 0x08
        f32 mResetTimer;  // 0x14  until it can be mined again ("reset_time")
        u16 mItemId;      // 0x18  "get_id"
        s16 mSelectDelay; // 0x1A  the point cannot be selected before it is 0 (name-guess, only ever 0)
        u16 mMapObjId;    // 0x1C  "obj_id"
        u8 mMapId;        // 0x1E
        u8 mAreaId;       // 0x1F
        u32 mFlagId : 10;     // 0x20  MNU mine list row
        u32 mUnkFlag10 : 2;   // cleared when a save is loaded
        u32 mUnkFlag12 : 1;
        u32 mFlagInRange : 1; // the party's progress is inside the row's sflg1..eflg1
        u32 mFlagNearby : 1;  // the leader stands next to the point
        u32 mFlagLod : 1;     // the point is shown through a LOD parameter (rare points)
        u32 mFlagCount : 8;   // times it can still be mined
        u32 mFlagLow : 8;
    };

    CfMapMineManager();
    ~CfMapMineManager();

    // Empty the message ring and the sound timers.
    void clearTimers() {
        mMsgs.clear();
        MineSoundTimer init;
        mSnd.fill(init);
        mTime = 0.0f;
    }

    // The point of list row `row` on map `area`/`sub`, or NULL.
    _reslist_node<MinePoint>* findPoint(u16 row, u16 sub, u16 area) {
        _reslist_node<MinePoint>* node;
        for (node = mPoints.mStartNodePtr->mNext; node != mPoints.mStartNodePtr;
             node = node->mNext) {
            if (row == node->mItem.mFlagId && area == node->mItem.mMapId &&
                sub == node->mItem.mAreaId) {
                return node;
            }
        }
        return NULL;
    }

    static int rollCount(u32 row);
    void delaySound(u16 id);
    void ReleasePoints();
    int FillPointFromRow(u32 rowId, MinePoint* pt, int isNew);
    int RespawnPoint(MinePoint* pt);
    int DropItem(MinePoint* pt, CItemData* item, u8* outFlag);
    void UpdatePoint(MinePoint* pt);
    void UpdateMsgRing();
    void UpdateSounds();
    void UpdateAll();
    void ScanPoints();
    reslist<MinePoint>::iterator findNearestPoint(reslist<MinePoint>& points,
                                                  const ml::CVec3& pos);
    void PlayCollectSfx(u32 kind, const ml::CVec3* pos);

    static void resetAll();
    static int hasNoActivePoint(u32 pointId, int area, int sub);
    static void snapshotActivePoints(MineSaveRecord* records);
    static void loadFromSave(const MineSaveRecord* records);

    static CfMapMineManager* sInstance;

    f32 mTime;                    // 0x000
    reslist<MinePoint> mPoints;   // 0x004  (0x40 bytes -> ends at 0x44)
    mtl::fixed_ring<MineMsg, 16> mMsgs; // 0x044  (0x490 bytes -> ends at 0x4D4)
    mtl::fixed_array<MineSoundTimer, 16> mSnd; // 0x4D4..0x554
};

}  // namespace cf
