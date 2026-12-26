#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/util/fixed_array.hpp"

struct BdatHeader;
struct CfHikariItemRecord;

namespace cf { class CActorState; }

// Battle-status word probe: tests the actor's status flags against `id`
// (raw bitmask window outside [0x800,0x807], per-category dispatch inside).
// `flags` points at the actor's u32 flag word.
bool testActorStatus(cf::CActorState* obj, u32* flags, u32 id);

// An item on the map.
struct CfMapItem {
    CfHikariItemRecord* mGlow;     // 0x00 the light that shows it, null while it is out of reach
    ml::CVec3 pos;                 // 0x04 world position
    f32 mRespawnTime; // 0x10 frames until the empty place gets an item again
    u16 mItemId; // 0x14 item, 0 for an empty place
    s16 mSettleFrames; // 0x16 name-guess: frames until a new item counts as ready
    u32 mRow : 12;                 // 0x18 bdat row the item came from
    u32 mPick : 3;                 //      drawn item column
    u32 mRespawn : 1;              //      waits for mRespawnTime, then is placed again
    u32 mInRange : 1;              //      passed every row condition this frame
    u32 mReady : 1;                //      shown long enough to be picked up
    u32 mFloating : 1;             //      placed without a ground hit
    u32 mStoryHidden : 1;          //      outside the row's story-flag window
    u32 mQuestHidden : 1;          //      quest step differs from the row's
    u32 mTimeHidden : 1;           //      wrong time slot or weather
    u32 mFlagsLow : 10;

    CfMapItem() : mRespawnTime(0.0f), mItemId(0) {}

    void clear() {
        mItemId = 0;
        mRow = 0;
        mPick = 0;
        mRespawn = 0;
        mGlow = nullptr;
        mRespawnTime = 0.0f;
        mSettleFrames = 0;
        mFloating = 0;
    }
};

namespace cf {

// Items of the map. CfGameManager has two of them: this one (+0xCA4) and the subclass cf::CfValueItemManager (+0xCA8).
// The destructor is not virtual, CfGameManager deletes both as CfMapItemManager. Size 0x3808.
class CfMapItemManager {
public:
    CfMapItemManager();
    ~CfMapItemManager();

    virtual void collectItems();                    // +0x08
    virtual bool isValueItemManager();               // +0x0C name-guess
    virtual int placeItem(u32 row, CfMapItem* item);     // +0x10
    virtual BdatHeader* getItemTable();           // +0x14

    void clearMapItems();
    int placeMapItemPick(u32 row, CfMapItem* item, int pick);
    void setItemEnable(u32 enable);
    int updateMapItems(const ml::CVec3* pos);
    void tryPickupMapItem();
    // Take the glow of an item away; with expireItem it fades out.
    void removeItem(CfMapItem* item);
    void expireItem(CfMapItem* item);
    void tickRespawn(CfMapItem* item);
    void showItem(u32 index);

    /* 0x0004 */ mtl::fixed_array<CfMapItem, 512> mItems;
    /* 0x3804 */ u16 mCount;        // the first entry is not used
    /* 0x3806 */ u16 mShownCount; // items with a glow record
};

// The items of the table of value items: each can be taken once (FLAG_VAL_POP), the others come back after a while.
// Its constructor stands out of line in CfObjectManager.cpp, right after initManager, the only place that makes one.
class CfValueItemManager : public CfMapItemManager {
public:
    CfValueItemManager() {}

    virtual void collectItems();
    virtual bool isValueItemManager();
    virtual int placeItem(u32 row, CfMapItem* item);
    virtual BdatHeader* getItemTable();
};

} // namespace cf

extern u8 gFixedMapItemFlag;
