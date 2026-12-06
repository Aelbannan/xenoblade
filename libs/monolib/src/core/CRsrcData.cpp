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
    mAltPath[0] = 0;
    mAltPathLength = 0;
    mPath[0] = 0;
    mPathLength = 0;
    mCacheData = nullptr;
    mCacheLength = 0;
    mRefCount = 0;
    mFlags4DC = 0;
    unk4E0 = 0;
    unk4E2 = 0;
    unk4E4 = 0;
    mType = CWorkThread::THREAD_CRSRCDATA;
}

// Load-bearing: without optimize_for_size MWCC grows the dtor by 8 bytes (retail size 0x7C).
#pragma optimize_for_size on
CRsrcData::~CRsrcData() {
    // MWCC virtual dtors already null-check `this`; an extra guard adds a dead beq.
    if (mCacheData != nullptr) {
        mtl::MemManager::deallocate(mCacheData);
        mCacheData = nullptr;
    }
}
#pragma optimize_for_size reset

// Load-bearing: retail wkUpdate calls destruct out of line; -ipa file would inline it.
void CRsrcData::destruct(int arg) {
    if (mRefCount != 0) {
        mRefCount--;
    }

    if (mRefCount != 0) {
        return;
    }

    if (arg == 0) {
        return;
    }

    wkSetEvent(EVT_NONE);
}

bool CRsrcData::releaseCache(const void* data) {
    if (mCacheData == data) {
        wkSetEvent(EVT_NONE);
        return true;
    }

    return false;
}

void CRsrcData::setRsrcFile(const char* name, void* path, void* data, u32 length, bool flag) {
    mNameLength = strlen(name);
    strcpy(mName, name);

    if (flag) {
        mAltPathLength = strlen(mName);
        strcpy(mAltPath, mName);
    } else {
        // Retail walks the already-copied mName buffer, not the original pointer.
        const char* filePtr = ml::CPathUtil::getFilePtrFromPath(mName);
        mAltPathLength = strlen(filePtr);
        strcpy(mAltPath, filePtr);
    }

    unk4E0 = flag;
    mPathLength = strlen(static_cast<const char*>(path));
    strcpy(mPath, static_cast<const char*>(path));

    mCacheData = data;
    mCacheLength = length;
    mRefCount = 0;
    mFlags4DC |= 2;
    if (data == nullptr) {
        mFlags4DC |= 1;
    }
}

void CRsrcData::build(void* pParent, const char* name, void* path, void* data, u32 length, bool flag) {
    CRsrcData* rsrc = CREATE_WORKTHREAD(CRsrcData, static_cast<CWorkThread*>(pParent));
    rsrc->setRsrcFile(name, path, data, length, flag);
}

// int (not bool): MWCC bool-return converts cntlzw/srwi via neg/or (+0x18).
int CRsrcData::isSameName(const char* name) const {
    int cmp;

    if (unk4E0 != 0) {
        cmp = strcmp(mAltPath, name);
        return static_cast<u32>(__cntlzw(cmp)) >> 5;
    }

    cmp = strcmp(mAltPath, ml::CPathUtil::getFilePtrFromPath(name));
    return static_cast<u32>(__cntlzw(cmp)) >> 5;
}

void CRsrcData::wkUpdate() {
    s16 t = unk4E2;

    if (t == 0) {
        return;
    }

    t = t - 1;
    unk4E2 = t;
    if (t > 0) {
        return;
    }

    destruct((mFlags4DC >> 3) & 1);
}

bool CRsrcData::wkStandbyLogin() {
    if (!hasChild(this) && (mFlags4DC & 2) != 0) {
        return CWorkThread::wkStandbyLogin();
    }

    return false;
}

bool CRsrcData::wkStandbyLogout() {
    if (!hasChild(this) && (((mFlags4DC & 2) != 0 && mRefCount == 0) || (mFlags4DC & 1) != 0)) {
        return CWorkThread::wkStandbyLogout();
    }

    return false;
}
