#pragma once

#include "monolib/work/CWorkThread.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/reslist.hpp"

// A file that CWorkSystemCache keeps for some frames.
class CCacheItem {
public:
    virtual ~CCacheItem();

    // name-guess: both
    void countDown();
    bool isExpired() const;

    char mName[0x38]; // 0x4 file name without extension; name-guess: could be a shorter buffer and more members
    u8* mData; // 0x3c the file data
    u32 mSize; // 0x40 size of the file data
    s32 mFramesLeft; // 0x44 the item goes at 0
    bool mKeep; // 0x48 name-guess: mFramesLeft does not run
    u8 pad_49[0x4c - 0x49];                // 0x49..0x4c
    u32 mInUse; // 0x4c name-guess: with mData, keeps the item
};

typedef reslist<CCacheItem*> CacheList;

// size: 0x1E8
class CWorkSystemCache : public CWorkThread {
public:
    CWorkSystemCache(const char* pName, CWorkThread* pParent);
    virtual ~CWorkSystemCache();
    virtual void wkUpdate();        // 0x88
    virtual bool wkStandbyLogin();  // 0x94
    virtual bool wkStandbyLogout(); // 0x98

    DECL_WORKTHREAD_CREATE(CWorkSystemCache);

    // name-guess: these three
    static u32 getItemCount();
    // Gives out the file of the item at `index`; false when there is none.
    static bool getItem(int index, u8** outData, const char** outName, u32* outSize);
    static void removeItem(CCacheItem* item);

    //0x0: vtable
    //0x0-1c4: CWorkThread
    CacheList mCache;  // 0x1C4
    u32 pad_1E4;       // 0x1E4

private:
    static CWorkSystemCache* spInstance;
};
