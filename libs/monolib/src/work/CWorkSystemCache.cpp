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
    mCache.reserve(CWorkThreadSystem::getWorkMem(), 32);
}

CWorkSystemCache::~CWorkSystemCache() {
    sCacheInstance = NULL;
}

// Count the nodes currently in the singleton cache list.
u32 SysCacheCountListNodes(void) {
    return sCacheInstance->mCache.size();
}

// Look up the index-th node's item in the singleton cache list and write out
// its fields; returns true on a hit.
bool SysCacheFetchIndexedEntry(int index, u8** outData, const char** outName, u32* outSize) {
    int i = 0;
    for (CacheList::iterator it = sCacheInstance->mCache.begin(), end = sCacheInstance->mCache.end(); it != end; ++it, i++) {
        if (i == index) {
            *outData = (*it)->mData;
            *outName = (*it)->mName;
            *outSize = (*it)->mSize;
            return true;
        }
    }
    return false;
}

// Takes an item out of the list. The game never calls it, so the linker left it out; the
// out-of-line reslist::erase that it leaves behind is still in retail. (name-guess)
void SysCacheRemoveItem(CCacheItem* item) {
    sCacheInstance->mCache.remove(item);
}

void CWorkSystemCache::wkUpdate() {
    for (CacheList::iterator it = sCacheInstance->mCache.begin(); it != sCacheInstance->mCache.end();) {
        CacheList::iterator next = it;
        next++;
        SysCacheDecLoginRef(*it);
        if (SysCacheItemWaitReady(*it)) {
            if (*it != NULL) {
                delete *it;
                *it = NULL;
            }
            sCacheInstance->mCache.erase(it);
        }
        it = next;
    }
}

bool CWorkSystemCache::wkStandbyLogin() {
    return CWorkThread::wkStandbyLogin();
}

bool CWorkSystemCache::wkStandbyLogout() {
    for (CacheList::iterator it = mCache.begin(); it != mCache.end(); ++it) {
        if (*it != NULL) {
            delete *it;
            *it = NULL;
        }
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
