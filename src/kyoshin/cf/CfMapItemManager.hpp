#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/util/fixed_array.hpp"

struct BdatHeader;
struct CfHikariItemRecord;

namespace cf { class CActorState; }

// Owner module header for kyoshin/cf/CfMapItemManager.cpp
// flag/status helpers). These are the single unified declarations; TUs that
// call them include this header.

// Battle-status word probe: tests the actor's status flags against `id`
// (raw bitmask window outside [0x800,0x807], per-category dispatch inside).
// `outFlags` points at the actor's u32 flag word.
bool testActorStatus(cf::CActorState* obj, u32* flags, u32 id);



// One map-item record; the manager's item array is 0x1C-byte strided.
// Layout from the retail ctor: each record gets stws for handle/position,
// an stfs for the +0x10 scale and an sth for the +0x14 kind.
struct CfMapItem {
    CfHikariItemRecord* handle;    // 0x00: hikari item record (NULL = none)
    ml::CVec3 pos;                 // 0x04 world position
    f32 field_10_f;                // 0x10 scale / respawn timer
    u16 field_14;                  // 0x14 kind (0 = timer-only slot)
    s16 field_16;                  // 0x16 respawn countdown
    u32 mRow : 12;                 // 0x18 bdat row the item came from
    u32 mPick : 3;                 //      drawn lottery column
    u32 mRespawn : 1;              //      waits for field_10_f, then is placed again
    u32 mInRange : 1;              //      passed every row condition this frame
    u32 mReady : 1;                //      shown long enough to be picked up
    u32 mFloating : 1;             //      placed without a ground hit
    u32 mStoryHidden : 1;          //      outside the row's story-flag window
    u32 mQuestHidden : 1;          //      quest step differs from the row's
    u32 mTimeHidden : 1;           //      wrong time slot or weather
    u32 mFlagsLow : 10;

    CfMapItem() : field_10_f(0.0f), field_14(0) {}

    // Empty the slot.
    void clear() {
        field_14 = 0;
        mRow = 0;
        mPick = 0;
        mRespawn = 0;
        handle = 0;
        field_10_f = 0.0f;
        field_16 = 0;
        mFloating = 0;
    }
};

namespace cf {

// Map-item manager (RTTI "cf::CfMapItemManager", no bases). Two instances
// live on the game-manager singleton: the map-item manager (+0xCA4) and the
// cf::CfValueItemManager subclass (+0xCA8). The destructor is not virtual
// (the vtables have no destructor slot); the singleton deletes both through
// CfMapItemManager pointers. Retail allocates 0x3808 bytes per manager.
class CfMapItemManager {
public:
    CfMapItemManager();
    ~CfMapItemManager();

    virtual void collectItems();                    // +0x08
    virtual int isEventActive();                    // +0x0C
    virtual int placeItem(u32 row, CfMapItem* item);     // +0x10 lottery + place
    virtual BdatHeader* getItemTable();           // +0x14 bdat table

    void clearMapItems();
    int placeMapItemPick(u32 row, CfMapItem* item, int pick);
    void setItemEnable(u32 enable);
    int updateMapItems(const ml::CVec3* pos);
    void tryPickupMapItem();
    // Release an item's glow record; expireItem lets it fade out first.
    void removeItem(CfMapItem* item);
    void expireItem(CfMapItem* item);
    void tickRespawn(CfMapItem* item);
    void showItem(u32 index);

    /* 0x0004 */ mtl::fixed_array<CfMapItem, 512> mItems;
    /* 0x3804 */ u16 mCount;        // 1-based
    /* 0x3806 */ u16 field_3806;    // active-item count
};

// Value-item manager (RTTI "cf::CfValueItemManager", base cf::CfMapItemManager):
// overrides all four virtuals. Its ctor is out of line in code_800B06A4.cpp,
// right after buildSingleton, the only place that constructs one.
class CfValueItemManager : public CfMapItemManager {
public:
    CfValueItemManager() {}

    virtual void collectItems();
    virtual int isEventActive();
    virtual int placeItem(u32 row, CfMapItem* item);
    virtual BdatHeader* getItemTable();
};

} // namespace cf
