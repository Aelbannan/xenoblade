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
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/CfMapObjList.hpp"
#include "kyoshin/cf/CItem.hpp"
class CfObjectManager;
struct CfSpawnRecord;

// The name of a mined crystal, announced a little later.
struct MineMsg {
    ml::FixStr<64> mText; // 0x00
    f32 mTime;            // 0x44
};

// A sound to be played a little later.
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
    u8 mMapId;  // 0x4
    u8 mAreaId; // 0x5
};

namespace cf {

class CfMapMineManager {
public:
    // One place where crystals are mined.
    struct MinePoint {
        MinePoint() : mEffect(nullptr), mPointObject(nullptr), mResetTimer(0.0f), mItemId(0), mMapObjId(0) {
            mRow = 0;
            mCount = 0;
        }

        bool isRare() const { return mIsRare; }
        bool canMine() const { return mIsNear && mCount != 0; }

        // Drop the scene objects that are still alive.
        void release() {
            if (mEffect != nullptr && isLiveObject(mEffect)) {
                gmRemoveObject(mEffect);
                mEffect = nullptr;
            }
            if (mPointObject != nullptr && isLiveObject(mPointObject)) {
                gmRemoveObject(mPointObject);
                mPointObject = nullptr;
            }
            mEffect = nullptr;
            mPointObject = nullptr;
        }
        void show(u32 full) const;

        cf::CfObjectEff* mEffect; // 0x00
        cf::CfObjectPoint* mPointObject; // 0x04  what the player selects
        ml::CVec3 mPos;   // 0x08
        f32 mResetTimer;  // 0x14  until it can be mined again ("reset_time")
        u16 mItemId;      // 0x18  "get_id"
        s16 mSelectDelay; // 0x1A  the point cannot be selected before it is 0 (name-guess, only ever 0)
        u16 mMapObjId;    // 0x1C  "obj_id"
        u8 mMapId;        // 0x1E
        u8 mAreaId;       // 0x1F
        u32 mRow : 10;     // 0x20  of the mine list
        u32 mUnkFlag10 : 2;   // cleared when a save is loaded
        u32 mUnkFlag12 : 1;
        u32 mIsInStory : 1; // the story is between sflg1 and eflg1 of the row
        u32 mIsNear : 1;  // the leader stands next to the point
        u32 mIsRare : 1;     // mine_type 2: better crystals; its ore is a LOD group of the map
        u32 mCount : 8;   // times it can still be mined
        u32 mUnkFlag24 : 8;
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

    // The point of a row of the mine list, or null.
    _reslist_node<MinePoint>* findPoint(u16 row, u16 areaId, u16 mapId) {
        _reslist_node<MinePoint>* node;
        for (node = mPoints.mStartNodePtr->mNext; node != mPoints.mStartNodePtr;
             node = node->mNext) {
            if (row == node->mItem.mRow && mapId == node->mItem.mMapId &&
                areaId == node->mItem.mAreaId) {
                return node;
            }
        }
        return nullptr;
    }

    static int rollCount(u32 row);
    void delaySound(u16 id);
    void ReleasePoints();
    int FillPointFromRow(u32 rowId, MinePoint* pt, int isNew);
    int RespawnPoint(MinePoint* pt);
    int MakeCrystal(MinePoint* pt, CItemData* item, u8* isGood);
    void UpdatePoint(MinePoint* pt);
    void UpdateMsgRing();
    void UpdateSounds();
    void UpdateAll();
    void ScanPoints();
    reslist<MinePoint>::iterator findSelectedPoint(reslist<MinePoint>& points,
                                                  const ml::CVec3& pos);
    void PlayMineEffect(u32 element, const ml::CVec3* pos);

    static void resetAll();
    // Whether no rare point at this map object can be mined any more. name-guess
    static bool isRareOreGone(u32 mapObjId, int mapId, int areaId);
    static void saveToRecords(MineSaveRecord* records);
    static void loadFromSave(const MineSaveRecord* records);

    static CfMapMineManager* sInstance;

    f32 mTime;                    // 0x000  until the next point can be mined
    reslist<MinePoint> mPoints;   // 0x004
    mtl::fixed_ring<MineMsg, 16> mMsgs; // 0x044
    mtl::fixed_array<MineSoundTimer, 16> mSnd; // 0x4D4
};

}  // namespace cf
