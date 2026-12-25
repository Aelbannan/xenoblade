// CScnItemId - scene id item.

#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnItemId.hpp"
#include "monolib/scn/CScnItemPool.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/util/CPathUtil.hpp"
#include "monolib/scn/CScnColiHandle.hpp"

CScnItemId::CScnItemId(CScn* pParent, const char* name, UNKTYPE* data)
    : CScnItem(pParent, CScnItem::ITEM_ID), mName(name), mResData(data) {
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
    CScnItemId* item = nullptr;
    if (pScn->mItemPool->hasFreeSlot(CScnItem::ITEM_ID) == 0) {
        return nullptr;
    }

    // The id list (kind 5) must be empty before a new id item can be created.
    if (pScn->mItemPool->lookupSubPool(CScnItem::ITEM_ID)->size() != 0) {
        return nullptr;
    }

    if (name != nullptr) {
        item = new ((mtl::ALLOC_HANDLE)pScn->getGroupHandle())
            CScnItemId(pScn, ml::CPathUtil::getNoPathExtName(name).c_str(), data);
    } else {
        item = new ((mtl::ALLOC_HANDLE)pScn->getGroupHandle()) CScnItemId(pScn, nullptr, data);
    }

    pScn->mItemPool->registerOtherList(item, data);
    return item;
}
