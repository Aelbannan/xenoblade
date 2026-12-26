
#include <harness_catalog.h>

#include "monolib/work/CWorkThread.hpp"
#include "monolib/util/MemManager.hpp"

#include "monolib/work/CWorkSystemCache.hpp"

CWorkSystemCache* CWorkSystemCache::spInstance;

CWorkSystemCache::CWorkSystemCache(const char* pName, CWorkThread* pParent)
    : CWorkThread(pName, pParent, 0) {
    spInstance = this;
    mType = THREAD_CWORKSYSTEMCACHE;
    mCache.reserve(CWorkThreadSystem::getWorkMem(), 32);
}

CWorkSystemCache::~CWorkSystemCache() {
    spInstance = nullptr;
}

u32 CWorkSystemCache::getItemCount() {
    return spInstance->mCache.size();
}

bool CWorkSystemCache::getItem(int index, u8** outData, const char** outName, u32* outSize) {
    int i = 0;
    for (CacheList::iterator it = spInstance->mCache.begin(), end = spInstance->mCache.end(); it != end; ++it, i++) {
        if (i == index) {
            *outData = (*it)->mData;
            *outName = (*it)->mName;
            *outSize = (*it)->mSize;
            return true;
        }
    }
    return false;
}

// Not in the retail image: the game never calls it. Its out-of-line reslist::erase is still there.
void CWorkSystemCache::removeItem(CCacheItem* item) {
    spInstance->mCache.remove(item);
}

void CWorkSystemCache::wkUpdate() {
    for (CacheList::iterator it = spInstance->mCache.begin(); it != spInstance->mCache.end();) {
        CacheList::iterator next = it;
        next++;
        (*it)->countDown();
        if ((*it)->isExpired()) {
            if (*it != nullptr) {
                delete *it;
                *it = nullptr;
            }
            spInstance->mCache.erase(it);
        }
        it = next;
    }
}

bool CWorkSystemCache::wkStandbyLogin() {
    return CWorkThread::wkStandbyLogin();
}

bool CWorkSystemCache::wkStandbyLogout() {
    for (CacheList::iterator it = mCache.begin(); it != mCache.end(); ++it) {
        if (*it != nullptr) {
            delete *it;
            *it = nullptr;
        }
    }
    mCache.destroy();
    return CWorkThread::wkStandbyLogout();
}

void CCacheItem::countDown() {
    if (!mKeep) {
        mFramesLeft--;
    }
}

bool CCacheItem::isExpired() const {
    if (mData == nullptr && mInUse == 0) {
        return true;
    }
    return mFramesLeft <= 0;
}
