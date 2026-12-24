// Translation unit: monolib/src/scn/UnkClass_8047CD0C
//
// Node-pool manager shared by the scene path/walker classes (UnkClass_8047D2AC,
// UnkClass_8047E064 -- see code_8047D2AC.cpp).  It tracks a single allocation
// in the global sWalkNodeStorage slot, exposes a set of "get/clear" helpers on
// the pool object at sWalkTableLocator, and is zeroed by the TU static initializer (inline UnkClass_8047D02C ctor).

#include <harness_catalog.h>
#include <types.h>
#include <monolib/util/MemManager.hpp>
#include <monolib/scn/UnkClass_8047E110.hpp>
#include <monolib/scn/UnkClass_8047CD0C.hpp>
#include <monolib/scn/UnkClass_8047D2AC.hpp>
#include <monolib/scn/ScnIdFile.hpp>


UnkClass_8047E064* sWalkNodeStorage; // name-guess: storage kept from createGlobalHeap() to freeGlobalHeap()

// name-guess: gives every node its route block. Shared by the two functions below:
// retail numbers the loop counter as in an inline, not as in a loop written out.
inline void UnkClass_8047CD0C::attachNodes() {
    for (s32 i = 0; i < mNodeCount; i++) {
        mNodes[i].attachScnNode(i);
    }
}

// ------------------------------------------------------------------
// initFromConfig -- constructor from a scene-config blob.
// Config magic 0x57504F49: adopt node array (config+0x0C), resize the pool,
// attach nodes.
// ------------------------------------------------------------------

void UnkClass_8047CD0C::initFromConfig(ScnWpoiHeader* config) {
    mData = 0;
    if (config->magic != 'WPOI') {
        return;
    }
    mData = (WalkSpawnDesc*)(config + 1);
    sUnkSceneMgrBlock.init(mData);
    sWalkTableLocator.configurePoolLayout(mData);
    if (mNodeCount != 0) {
        attachNodes();
    }
}
// ------------------------------------------------------------------
// initNodePool -- full pool setup.  Call D038 to (re)allocate the node
// storage, store the count, clear every node object, then attach them.
// Fv-annotated but really takes (handle, size, nodeCount) in r4-r6.
// ------------------------------------------------------------------

void UnkClass_8047CD0C::initNodePool(mtl::ALLOC_HANDLE handle, u32 size,
                                     u32 nodeCount) {
    mNodes = sWalkTableLocator.allocateNodeStorage(handle, size, nodeCount);
    mNodeCount = nodeCount;
    for (s32 i = 0; i < mNodeCount; i++) {
        mNodes[i].resetScnState();
    }
    if (mData) {
        attachNodes();
    }
}

// ------------------------------------------------------------------
// allocFreeNode -- find the first unowned node element, initialise it via
// initScnDefaults, clear its ownership flag, and return it (or NULL).
// ------------------------------------------------------------------

UnkClass_8047E064* UnkClass_8047CD0C::allocFreeNode() {
    if (mData) {
        for (s32 i = 0; i < mNodeCount; i++) {
            if (!(mNodes[i].mFlags & 1)) {
                mNodes[i].initScnDefaults();
                mNodes[i].mFlags &= 0xff83;
                return &mNodes[i];
            }
        }
    }
    return 0;
}

// ------------------------------------------------------------------
// releaseNode -- clear the ownership flag of one node element by pointer
// (or of every element when target is NULL).  Fv-annotated, real arg in r4.
// ------------------------------------------------------------------

void UnkClass_8047CD0C::releaseNode(UnkClass_8047E064* target) {
    if (!mData) return;
    if (target) {
        for (s32 i = 0; i < mNodeCount; i++) {
            if (target == &mNodes[i]) {
                mNodes[i].mFlags &= ~1;
                return;
            }
        }
    } else {
        for (s32 i = 0; i < mNodeCount; i++) {
            mNodes[i].mFlags &= ~1;
        }
    }
}

// ------------------------------------------------------------------
// Pool "clear/reset" helpers
// ------------------------------------------------------------------

// clearPoolData -- clear own data pointer, then clear pool flags
void UnkClass_8047CD0C::clearPoolData() {
    mData = 0;
    sWalkTableLocator.clearPoolFlags();
}

// resetPoolState -- hand pool storage over to D1B0/D02C, clear own state
void UnkClass_8047CD0C::resetPoolState() {
    sWalkTableLocator.freePoolAllocation();
    mNodes = 0;
    mNodeCount = 0;
    mData = 0;
    sWalkTableLocator.clearPoolFlags();
}

// refreshPoolMemory -- tail-call to createGlobalHeap (reallocate pool storage)
void UnkClass_8047CD0C::refreshPoolMemory() {
    UnkClass_8047D02C::createGlobalHeap();
}

// releasePoolMemory -- tail-call to freeGlobalHeap (release pool storage)
void UnkClass_8047CD0C::releasePoolMemory() {
    UnkClass_8047D02C::freeGlobalHeap();
}

// clearPoolFlags -- clear flags word. noinline so the CFBC/CFD0 callers emit a
// tail-call `b` instead of inlining (retail keeps them as separate functions).
void UnkClass_8047D02C::clearPoolFlags() {
    mFlags = 0;
}

// ------------------------------------------------------------------
// allocateNodeStorage -- (re)allocate the pool node storage.  If the global
// owned slot is already populated, reuse it; otherwise free the current
// allocation and allocate a fresh block sized for `nodeCount` 0x28-byte
// elements.  Returns the storage pointer in r3.  Fv-annotated (another
// TU calls it via CDBC), real args in r4-r6.  noinline so CDBC emits a
// real `bl` to it (retail keeps it a separate function).
// ------------------------------------------------------------------

UnkClass_8047E064* UnkClass_8047D02C::allocateNodeStorage(mtl::ALLOC_HANDLE handle,
                                                          u32 size, u32 nodeCount) {
    if (!sWalkNodeStorage) {
        // Nested identical null-tests -> one cmp + two beq (dead second
        // branch), matching retail's double-beq shape.
        if (mData) {
            if (mData) {
                mtl::MemManager::deallocate(mData);
                mData = 0;
            }
        }
        mData = static_cast<UnkClass_8047E064*>(
            mtl::MemManager::allocate_head(handle, size, 0x20));
    } else {
        mData = sWalkNodeStorage;
    }
    mNodeCount = nodeCount;
    mTableSize = size - nodeCount * sizeof(UnkClass_8047E064);
    mWorkTable = (u16*)(mData + nodeCount);
    mFlags |= 1;
    return mData;
}

// ------------------------------------------------------------------
// configurePoolLayout -- (re)size the pool geometry from a node header's counts:
// align a computed capacity, store it as the node-array base, and derive
// the element stride from the leftover space.  Fv-annotated, real arg in r4.
// noinline so the CD0C constructor emits a real `bl` to it.
// ------------------------------------------------------------------

void UnkClass_8047D02C::configurePoolLayout(const WalkSpawnDesc* desc) {
    if (!(mFlags & 1)) return;

    u32 cap = desc->nodeCount;
    // count*4 + 0x28 must stay unfolded as slwi+add+addi (retail shape): any
    // single-expression multiply form (count*4, (count*2)*2, count*2+count*2,
    // (count+count)*2) is folded by MWCC into one rlwinm count,2.  Only a
    // compound self-add survives; keeping the doubled value in short-lived t
    // (dead after the +0x28) lets the add reuse t's register in place.
    u32 t = desc->walkTableEntryCount * 2;
    t += t;
    u32 base = t + 0x28;
    // Retail defaults sel to cap>>1 and only overrides with cap when cap < 0x1f4
    // (bge skips the copy); the select is evaluated inline so shr is born late.
    u32 grow = (cap + ((cap < 0x1f4) ? cap : (cap >> 1)) * 2) * 2;
    if (grow > base) {
        base = grow;
    }
    base += 0x1f - (base & 0x1f);

    mNodes = (u16*)((u8*)mWorkTable + base);
    mStride = ((mTableSize - base) / mNodeCount) >> 1;
    // Written LAST (with the plain `= |` form) so the mFlags web is born last and
    // colored first (r0) like retail; the scheduler keeps the mFlags store first
    // because the field offsets don't alias.
    mFlags = mFlags | 2;
}

// ------------------------------------------------------------------
// getNodeBlock -- resolve node subset pointer for an index.
// ------------------------------------------------------------------

u16* UnkClass_8047D02C::getNodeBlock(u32 index) {
    // Success block falls through into the shared return-0 tail, matching retail's
    // compute-in-the-middle / li r3,0-at-the-end layout.
    if ((mFlags & 2) && mNodeCount > index) {
        return mNodes + (index * mStride);
    }
    return 0;
}

// freePoolAllocation -- release owned allocation and reset pool fields
void UnkClass_8047D02C::freePoolAllocation() {
    if (!sWalkNodeStorage) {
        if (mData) {
            mtl::MemManager::deallocate(mData);
            mData = 0;
        }
    }
    mData = 0;
    mFlags = 0;
}

// createGlobalHeap -- (re)allocate the pool storage slot. noinline so refreshPoolMemory
// emits a tail-call `b` rather than inlining this body. The duplicated `lbl || lbl`
// makes MWCC CSE the null-test into one cmp + two beq (dead second branch).
void UnkClass_8047D02C::createGlobalHeap() {
    // Nested identical null-tests so MWCC emits two beq-skip branches (dead second
    // branch) before the deallocate, matching retail's double-beq shape.
    if (sWalkNodeStorage) {
        if (sWalkNodeStorage) {
            mtl::MemManager::deallocate(sWalkNodeStorage);
            sWalkNodeStorage = 0;
        }
    }
    sWalkNodeStorage = static_cast<UnkClass_8047E064*>(
        mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM1(), 0xAF000, 0x20));
}

// freeGlobalHeap -- release the pool storage slot. noinline so releasePoolMemory
// emits a tail-call `b` rather than inlining this body. Same duplicate-null-test
// trick as D208 for the retail dead-beq shape.
void UnkClass_8047D02C::freeGlobalHeap() {
    // Nested identical null-tests -> two beq-skip branches (dead second branch),
    // matching retail's double-beq before deallocate.
    if (sWalkNodeStorage) {
        if (sWalkNodeStorage) {
            mtl::MemManager::deallocate(sWalkNodeStorage);
        }
    }
    sWalkNodeStorage = 0;
}

UnkClass_8047D02C sWalkTableLocator; // the global walk-node pool
