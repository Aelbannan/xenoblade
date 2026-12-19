#include "monolib/core/CRsrc.hpp"
#include "monolib/core/CRsrcData.hpp"
#include "monolib/work/CWorkThread.hpp"
#include "monolib/work/CWorkUtil.hpp"
#include "monolib/work/UnkStruct_80438AF0.hpp"
#include "monolib/util/reslist.hpp"

extern "C" {
size_t strlen(const char* str);
char* strcpy(char* dst, const char* src);
}

s16 CRsrc::sRsrcCount;  // name-guess: loop bound for sRsrcPointerList
CRsrc* CRsrc::sRsrcPointerList[16];

CRsrcData* CRsrc::convertToRsrcData(CWorkThread* pThread) {
    if (pThread == nullptr) {
        return nullptr;
    }

    if (pThread->mType == CWorkThread::THREAD_CRSRCDATA) {
        return static_cast<CRsrcData*>(pThread);
    }

    return nullptr;
}

bool CRsrc::releaseCacheLocal(const void* data) {
    _reslist_node<CWorkThread*>* node;

    for (node = mChildren.mStartNodePtr->mNext; node != mChildren.mStartNodePtr; node = node->mNext) {
        if (convertToRsrcData(node->mItem)->releaseCache(data)) {
            return true;
        }
    }

    return false;
}

bool CRsrc::entry(void* parent, const char* name, void* arg2, void* data, u32 length, bool flag) {
    if (isExistData(data)) {
        return true;
    }

    CRsrcData::build(parent, name, arg2, data, length, flag);
    CRsrc* rsrc = static_cast<CRsrc*>(parent);
    rsrc->mNameLength = strlen(name);
    strcpy(rsrc->mName, name);

    return true;
}

bool CRsrc::isExistFile(const char* name, void** outData, unsigned int* outLength) {
    _reslist_node<CWorkThread*>* node;
    CRsrcData* rsrcData;

    node = mChildren.mStartNodePtr->mNext;

    while (node != mChildren.mStartNodePtr) {
        rsrcData = convertToRsrcData(node->mItem);

        if ((rsrcData->mFlags & CWorkThread::THREAD_FLAG_NO_EVENT) == 0) {
            if (rsrcData->isSameName(name)) {
                if (outData != nullptr) {
                    *outData = rsrcData->mCacheData;
                }

                if (outLength != nullptr) {
                    *outLength = rsrcData->mCacheLength;
                }

                return true;
            }
        }

        node = node->mNext;
    }

    return false;
}

bool hasChild(CWorkThread* pThread) {
    _reslist_node<CWorkThread*>* head;
    _reslist_node<CWorkThread*>* first;
    u32 diff;
    u32 diff2;

    head = pThread->mChildren.mStartNodePtr;
    first = head->mNext;
    diff = (u32)head - (u32)first;
    diff2 = (u32)first - (u32)head;

    return (diff | diff2) >> 31;
}

CRsrc* CRsrc::getRsrc(u32 id) {
    CRsrc* entry;
    s16 index;
    u32 off;

    // Decl order: entry before index -> retail r6/r7 coloring.
    index = 0;
    while (index < sRsrcCount) {
        off = (u32)index;
        entry = sRsrcPointerList[off];
        if (id == entry->mId) {
            return entry;
        }
        index++;
    }

    return nullptr;
}

bool CRsrc::releaseCache(const void* data) {
    for (s16 index = 0; index < sRsrcCount; index++) {
        if (sRsrcPointerList[index]->releaseCacheLocal(data)) {
            return true;
        }
    }

    return false;
}

bool CRsrc::isExistData(const void* data) {
    for (s16 index = 0; index < sRsrcCount; index++) {
        if (sRsrcPointerList[index]->isExistDataLocal(data)) {
            return true;
        }
    }

    return false;
}

bool CRsrc::isExistDataLocal(const void* data) {
    _reslist_node<CWorkThread*>* node;
    CRsrcData* rsrcData;
    int flag;

    for (node = reinterpret_cast<_reslist_node<CWorkThread*>*>(
             CWorkUtil::getData(reinterpret_cast<UnkStruct_80438AF0*>(&mChildren)));
         node != mChildren.mStartNodePtr; node = node->mNext) {
        rsrcData = convertToRsrcData(node->mItem);
        if (rsrcData->mCacheData == data) {
            // Match when cache==data and NOT (non-null && refCount==0).
            flag = 0;
            if (rsrcData->mCacheData != nullptr) {
                if (rsrcData->mRefCount == 0) {
                    flag = 1;
                }
            }
            if (flag == 0) {
                return true;
            }
        }
    }

    return false;
}
