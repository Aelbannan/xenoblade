// Translation unit: monolib/src/scn/CScnItemId
// CScnItemId - scene id item. Its vtable makes this the first TU (in link
// order) to emit the weak CScnItem::update/apply copies.

#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnItemId.hpp"
#include "monolib/scn/CScnItemPool.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/util/CPathUtil.hpp"
#include "monolib/scn/code_804BC9EC.hpp"

CScnItemId::CScnItemId(CScn* pParent, const char* name, UNKTYPE* data)
    : CScnItem(pParent, 5), mName(name), mResData(data) {
    Coli_ParseChunks(getScnHandle(), data);
}

CScnItemId::~CScnItemId() {
    resetScnData(getScnHandle());
}

// __ct__804820F8 - scene-id item factory (retail placeholder name). Creates a
// CScnItemId (kind 5) from the host's item pool, named after `name` without
// its path or extension, and registers it back into the pool. Returns the
// item, or null when the pool is full or the id list is already occupied.
CScnItemId* __ct__804820F8(CScn* self, void* data, const char* name) {
    CScnItemId* item = NULL;
    if (CScnItemPool_hasFreeSlot((u8*)self->mItemPool, 5) == 0) {
        return 0;
    }

    // The id list (kind 5) must be empty before a new id item can be created.
    CScnItemIdListSlot* slot = (CScnItemIdListSlot*)CScnItemPool_lookupSubPool(self->mItemPool, 5);
    CScnItemIdNode* node;
    u32 count;
    CScnItemIdNode* anchor;
    anchor = slot->mAnchor;
    count = 0;
    node = anchor->next;
    while (node != anchor) {
        node = node->next;
        count++;
    }
    if (count != 0) {
        return 0;
    }

    if (name != NULL) {
        // Retail does not default-construct the FixStr before getNoPathExtName
        // fills it (no ctor call in the retail body).
        u8 nameBuf[0x44];
        ml::CPathUtil::getNoPathExtName(*(ml::FixStr<64>*)nameBuf, name);
        item = new ((mtl::ALLOC_HANDLE)self->getGroupHandle())
            CScnItemId((CScn*)self, ((ml::FixStr<64>*)nameBuf)->mString, data);
    } else {
        item = new ((mtl::ALLOC_HANDLE)self->getGroupHandle()) CScnItemId((CScn*)self, name, data);
    }

    CScnItemPool_registerOtherList((u8*)self->mItemPool, item, (u32)data);
    return item;
}
