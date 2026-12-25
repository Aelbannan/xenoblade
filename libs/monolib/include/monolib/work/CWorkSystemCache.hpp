#pragma once

#include "monolib/work/CWorkThread.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/reslist.hpp"

// One entry stored in CWorkSystemCache's resource list. The list is a
// _reslist_base<CCacheItem*>, so each node holds a *pointer* to one of these.
class CCacheItem {
public:
    virtual ~CCacheItem();

    char mName[0x38]; // 0x4 file name without extension; name-guess: could be a shorter buffer and more members
    u8* mData; // 0x3c the file data
    u32 mSize; // 0x40 size of the file data
    s32 mFramesLeft; // 0x44 the item goes at 0
    u8 mKeep; // 0x48 name-guess: mFramesLeft does not run
    u8 pad_49[0x4c - 0x49];                // 0x49..0x4c
    u32 mInUse; // 0x4c name-guess: with mData, keeps the item
};

typedef reslist<CCacheItem*> CacheList;

// size: 0x1E8
// Real CWorkThread subclass: MWCC emits the 0xA0 vtable, base list and RTTI.
class CWorkSystemCache : public CWorkThread {
public:
    CWorkSystemCache(const char* pName, CWorkThread* pParent);
    virtual ~CWorkSystemCache();
    virtual void wkUpdate();        // 0x88
    virtual bool wkStandbyLogin();  // 0x94
    virtual bool wkStandbyLogout(); // 0x98

    DECL_WORKTHREAD_CREATE(CWorkSystemCache);

    //0x0: vtable
    //0x0-1c4: CWorkThread
    CacheList mCache;  // 0x1C4
    u32 unk1E4;        // 0x1E4
};

// Retail-unmangled cache helpers (C linkage; defined in CWorkSystemCache.cpp).

void SysCacheDecLoginRef(CCacheItem* item);
u32 SysCacheCountListNodes(void);
bool SysCacheFetchIndexedEntry(int index, u8** outData, const char** outName, u32* outSize);
void SysCacheRemoveItem(CCacheItem* item);
bool SysCacheItemWaitReady(CCacheItem* item);

