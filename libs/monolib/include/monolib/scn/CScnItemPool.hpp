#pragma once

#include <types.h>
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/device/CDeviceVICb.hpp"
#include "monolib/util/reslist.hpp"

class CScn;
class CScnRoot;
class CScnItem;
class CScnItemAnim;
class CScnItemModel;
class CScnItemCameraNw4r;
class IEffectAct;

// Item list of one sub-pool and its node.
typedef reslist<CScnItem*> CScnItemList;
typedef _reslist_node<CScnItem*> CScnItemNode;

// CScnItemPool - scene item pool. Layout (from the retail ctor):
//   0x00: IWorkEvent base, 0x04: CDeviceVICb base, 0x08: scene
//   0x0C..0xCC: six reslist sub-pools (0x20 bytes each), by item kind:
//     1 models, 2 anims, 3 lights, 4 cameras, 5 ids; 0xAC = deferred deletes
//   0xCC/0xD0: anim slot pool (flags / 0x58-byte CScnItemAnim slots)
//   0xD4/0xD8: camera slot pool (flags / 0x3A8-byte CScnItemCameraNw4r slots)
// CScn::initSubsystems constructs it by placement new.
class CScnItemPool : public IWorkEvent, public CDeviceVICb {
public:
    CScnItemPool(CScn* scene, u32 cnt0C, u32 cnt2C, u32 cnt4C, u32 cnt6C,
                 u32 cnt8C);
    virtual ~CScnItemPool();

    // CDeviceVICb override (vtable tail entry + @4@ thunk in the sub-group).
    virtual void viAfterDrawDone();

    void updateItemD0();
    void update();
    void cleanupACList();

    CScnItemList* lookupSubPool(int kind);
    CScnItemList* getSubPoolForKind(s32 kind);
    void releaseItemByKind(CScnItem* item);
    bool unlinkAndReleaseItem(CScnItem* item);
    void drainSubPool(int kind);
    void releaseItemByKey(IEffectAct* act);
    void forEachSetLeafAnimTag(CScnItemAnim* anim);
    void forEachClearNodeRefs(CScnItemModel* node);
    void drainAllSubPools();
    void applyAll();
    u32 hasFreeSlot(s32 kind);
    u32 registerOtherList(CScnItem* item, const void* key);
    void pushToList(CScnItemList* list, CScnItem* item);
    CScnItemCameraNw4r* allocBigSlot();
    CScnItemAnim* allocSmallSlot();

    CScn* mScene;                  // 0x08
    reslist<CScnItem*> mList0C;    // 0x0C reslist sub-pool #0
    reslist<CScnItem*> mList2C;    // 0x2C
    reslist<CScnItem*> mList4C;    // 0x4C
    reslist<CScnItem*> mList6C;    // 0x6C
    reslist<CScnItem*> mList8C;    // 0x8C
    reslist<CScnItem*> mListAC;    // 0xAC
    u8* mFlagsCC;                  // 0xCC
    CScnItemAnim* mSlotsD0;        // 0xD0
    u8* mFlagsD4;                  // 0xD4
    CScnItemCameraNw4r* mSlotsD8;  // 0xD8
    u16 mSubCountDC;               // 0xDC
};

// Scene root of `scene` (out-of-line accessor of this TU).
CScnRoot* CScnItemPool_resolveScene(CScn* scene);
