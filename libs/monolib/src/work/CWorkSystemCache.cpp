// Auto-scaffolded catalog TU for monolib/src/work/CWorkSystemCache

#include <harness_catalog.h>

#include "monolib/work/CWorkThread.hpp"
#include "monolib/util/MemManager.hpp"

#include "monolib/work/CWorkSystemCache.hpp"
CWorkSystemCache* sCacheInstance; // name-guess: singleton at retail 0x806659C8; no recovered name in symbols.txt

CWorkSystemCache::CWorkSystemCache(const char* pName, CWorkThread* pParent)
    : CWorkThread(pName, pParent, 0) {
    sCacheInstance = this;
    mType = THREAD_CWORKSYSTEMCACHE;
    mCache.mList = (CacheListNode*)::operator new[](
        0x180, CWorkThreadSystem::getWorkMem());
    for (int i = 0; i < 32; i++) {
        mCache.mList[i].mNext = 0;
    }
    mCache.mCapacity = 32;
}

CWorkSystemCache::~CWorkSystemCache() {
    sCacheInstance = NULL;
}

// Count the nodes currently in the singleton cache list.
u32 SysCacheCountListNodes(void) {
    CacheListNode* curNode;
    CacheListNode* endNode;
    u32 length = 0;
    endNode = sCacheInstance->mCache.mStartNodePtr;
    curNode = endNode->mNext;
    while (curNode != endNode) {
        length++;
        curNode = curNode->mNext;
    }
    return length;
}

// Look up the index-th node's item in the singleton cache list and write out
// its fields; returns true on a hit.
bool SysCacheFetchIndexedEntry(int index, u32* outData, u8** outName, u32* outSize) {
    CacheListNode* end = sCacheInstance->mCache.mStartNodePtr;
    CacheListNode* node = end->mNext;
    int i = 0;
    while (node != end) {
        if (i == index) {
            *outData = node->mItem->mData;
            *outName = &node->mItem->mName;
            *outSize = node->mItem->mSize;
            return true;
        }
        node = node->mNext;
        i++;
    }
    return false;
}

// _reslist_base<CCacheItem*>::erase(iterator): unlink the node and return an
// iterator to its successor.
CacheListIter SysCacheUnlinkFront(CacheList* list, CacheListIter it) {
    CacheListNode* next = it.mNode->mNext;
    CacheListNode* prev = it.mNode->mPrev;
    prev->mNext = next;
    next->mPrev = prev;
    it.mNode->mNext = 0;
    return CacheListIter(next);
}

void CWorkSystemCache::wkUpdate() {
    // Walk the singleton's resource list; logged-in items get released and
    // unlinked. The unlink helper takes &node and advances past the removed
    // entry, so the caller just resumes from the saved 'next' pointer.
    CacheListNode* node = sCacheInstance->mCache.mStartNodePtr->mNext;
    while (node != sCacheInstance->mCache.mStartNodePtr) {
        CacheListNode* next = node->mNext;
        SysCacheDecLoginRef(node->mItem);
        if (SysCacheItemWaitReady(node->mItem)) {
            if (node->mItem != NULL) {
                delete node->mItem;
                node->mItem = NULL;
            }
            SysCacheUnlinkFront(&sCacheInstance->mCache, CacheListIter(node));
        }
        node = next;
    }
}

bool CWorkSystemCache::wkStandbyLogin() {
    return CWorkThread::wkStandbyLogin();
}

bool CWorkSystemCache::wkStandbyLogout() {
    CacheListNode* node = mCache.mStartNodePtr->mNext;
    while (node != mCache.mStartNodePtr) {
        if (node->mItem != NULL) {
            delete node->mItem;
            node->mItem = NULL;
        }
        node = node->mNext;
    }
    mCache.destroy();
    return CWorkThread::wkStandbyLogout();
}

void SysCacheDecLoginRef(CCacheItem* ths) {
    if (ths->mKeep == 0) {
        ths->mFramesLeft -= 1;
    }
}

// Login-wait helper.
 bool SysCacheItemWaitReady(CCacheItem* ths) {
    if (ths->mData == 0 && ths->mInUse == 0) {
        return true;
    }
    return ths->mFramesLeft <= 0;
}

// Compiler-emitted data owns the vtables, base lists, RTTI locators and
// RTTI name strings for CWorkSystemCache, reslist<CCacheItem*> and
// _reslist_base<CCacheItem*>.
