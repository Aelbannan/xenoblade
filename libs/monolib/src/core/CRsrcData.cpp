#include <string.h>

#include "monolib/core/CRsrcData.hpp"
#include "monolib/core/CRsrc.hpp"
#include "monolib/util.hpp"
#include "monolib/util/CPathUtil.hpp"
#include "monolib/work/CWorkUtil.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

CRsrcData::CRsrcData(const char* pName, CWorkThread* pParent) : CWorkThread(pName, pParent, 0) {
    mName[0] = 0;
    mNameLength = 0;
    mMatchName[0] = 0;
    mMatchNameLength = 0;
    mPath[0] = 0;
    mPathLength = 0;
    mCacheData = nullptr;
    mCacheLength = 0;
    mRefCount = 0;
    mRsrcFlags = 0;
    mHasFullPath = 0;
    mReleaseTimer = 0;
    unk4E4 = 0;
    mType = CWorkThread::THREAD_CRSRCDATA;
}

CRsrcData::~CRsrcData() {
    if (mCacheData != nullptr) {
        mtl::MemManager::deallocate(mCacheData);
        mCacheData = nullptr;
    }
}

// Drops a reference; with `atLast` the thread ends with the last one.
// Called from wkUpdate and out of line there: the unit is built without automatic inlining.
void CRsrcData::destruct(int atLast) {
    if (mRefCount != 0) {
        mRefCount--;
    }

    if (mRefCount != 0) {
        return;
    }

    if (atLast == 0) {
        return;
    }

    wkSetEvent(EVT_EXIT);
}

bool CRsrcData::releaseCache(const void* data) {
    if (mCacheData == data) {
        wkSetEvent(EVT_EXIT);
        return true;
    }

    return false;
}

void CRsrcData::setRsrcFile(const char* name, const char* path, u8* data, u32 length, bool flag) {
    mNameLength = strlen(name);
    strcpy(mName, name);

    if (flag) {
        mMatchNameLength = strlen(mName);
        strcpy(mMatchName, mName);
    } else {
        // Retail walks the already-copied mName buffer, not the original pointer.
        const char* filePtr = ml::CPathUtil::getFilePtrFromPath(mName);
        mMatchNameLength = strlen(filePtr);
        strcpy(mMatchName, filePtr);
    }

    mHasFullPath = flag;
    mPathLength = strlen(path);
    strcpy(mPath, path);

    mCacheData = data;
    mCacheLength = length;
    mRefCount = 0;
    mRsrcFlags |= 2;
    if (data == nullptr) {
        mRsrcFlags |= 1;
    }
}

void CRsrcData::build(CWorkThread* pParent, const char* name, const char* path, u8* data, u32 length, bool flag) {
    CRsrcData* rsrc = CREATE_WORKTHREAD(CRsrcData, pParent);
    rsrc->setRsrcFile(name, path, data, length, flag);
}

// Whether the resource has this name.
bool CRsrcData::isSameName(const char* name) const {
    int cmp;

    if (mHasFullPath != 0) {
        cmp = strcmp(mMatchName, name);
        return cmp == 0;
    }

    cmp = strcmp(mMatchName, ml::CPathUtil::getFilePtrFromPath(name));
    return cmp == 0;
}

void CRsrcData::wkUpdate() {
    s16 t = mReleaseTimer;

    if (t == 0) {
        return;
    }

    t = t - 1;
    mReleaseTimer = t;
    if (t > 0) {
        return;
    }

    destruct((mRsrcFlags >> 3) & 1);
}

bool CRsrcData::wkStandbyLogin() {
    if (!hasChild(this) && (mRsrcFlags & 2) != 0) {
        return CWorkThread::wkStandbyLogin();
    }

    return false;
}

bool CRsrcData::wkStandbyLogout() {
    if (!hasChild(this) && (((mRsrcFlags & 2) != 0 && mRefCount == 0) || (mRsrcFlags & 1) != 0)) {
        return CWorkThread::wkStandbyLogout();
    }

    return false;
}
