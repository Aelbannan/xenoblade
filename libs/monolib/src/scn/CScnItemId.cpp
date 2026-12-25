// Translation unit: monolib/src/scn/CScnItemId
// CScnItemId - scene id item. Its vtable makes this the first TU (in link
// order) to emit the weak CScnItem::update/apply copies.

#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnItemId.hpp"
#include "monolib/scn/CScnItemPool.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/util/CPathUtil.hpp"
#include "monolib/scn/CScnColiHandle.hpp"

CScnItemId::CScnItemId(CScn* pParent, const char* name, UNKTYPE* data)
    : CScnItem(pParent, 5), mName(name), mResData(data) {
    getScnHandle()->parseChunks(data);
}

CScnItemId::~CScnItemId() {
    getScnHandle()->reset();
}

// Scene-id item factory (CScn::createItemId). Creates a CScnItemId (kind 5)
// from the scene's item pool, named after `name` without its path or
// extension, and registers it back into the pool. Returns the item, or null
// when the pool is full or the id list is already occupied.
CScnItemId* CScnItemId::create(CScn* pScn, void* data, const char* name) {
    CScnItemId* item = NULL;
    if (pScn->mItemPool->hasFreeSlot(5) == 0) {
        return 0;
    }

    // The id list (kind 5) must be empty before a new id item can be created.
    if (pScn->mItemPool->lookupSubPool(5)->size() != 0) {
        return 0;
    }

    if (name != NULL) {
        item = new ((mtl::ALLOC_HANDLE)pScn->getGroupHandle())
            CScnItemId(pScn, ml::CPathUtil::getNoPathExtName(name).c_str(), data);
    } else {
        item = new ((mtl::ALLOC_HANDLE)pScn->getGroupHandle()) CScnItemId(pScn, NULL, data);
    }

    pScn->mItemPool->registerOtherList(item, data);
    return item;
}
