#pragma once

#include "monolib/work/CWorkThread.hpp"
#include "monolib/util/MemManager.hpp"

// size: 0x4E8
class CRsrcData : public CWorkThread {
public:
    CRsrcData(const char* pName, CWorkThread* pParent);
    virtual ~CRsrcData();

    DECL_WORKTHREAD_CREATE(CRsrcData);

    virtual void wkUpdate();
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();

    void destruct(int arg);
    bool releaseCache(const void* data);
    // Retail mangling takes the parent thread as void*.
    static void build(void* pParent, const char* name, void* path, void* data, u32 length, bool flag);
    void setRsrcFile(const char* name, void* path, void* data, u32 length, bool flag);
    int isSameName(const char* name) const;

    // Layout matches retail stores (CWorkThread ends at 0x1C4).
    char mName[0x100];     // 0x1C4
    u32 mNameLength;       // 0x2C4
    char mAltPath[0x100];  // 0x2C8
    u32 mAltPathLength;    // 0x3C8
    char mPath[0x100];     // 0x3CC
    u32 mPathLength;       // 0x4CC
    void* mCacheData;      // 0x4D0 (opaque file/resource cache blob; written from void* data param)
    u32 mCacheLength;      // 0x4D4
    u32 mRefCount;         // 0x4D8
    u32 mRsrcFlags; // 0x4DC 1 no data, 2 file set, 8 ends with the last reference
    u8 mHasFullPath; // 0x4E0 isSameName compares the whole path, else the file name
    s16 mReleaseTimer; // 0x4E2 name-guess: frames until destruct; never started
    s16 unk4E4; // 0x4E4 only cleared
};
