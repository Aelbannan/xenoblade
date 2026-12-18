/**
 * CScnItemAnim - Scene animation item
 *
 * Manages a character animation resource (nw4r::g3d::ResFile) within
 * the scene graph. Provides access to the embedded ResFile handle,
 * animation name, and related metadata.
 */

#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "monolib/scn/CScnItemPool.hpp"
#include <cstring>
#include <nw4r/db/db_assert.h>
#include <new>

// Removes the item from the owning host's pool (broadcast over the reslist).
CScnItemAnim::~CScnItemAnim() {
    CScnItemPool_forEachSetLeafAnimTag(mParent->mItemPool, this);
}

// ===========================================================================
// ItemAnim_FindIndex_E648 - find the index of the chr-anm entry whose embedded name
// matches `name`. Returns the index, or -1 when no entry matches. A null
// entry is a data assert (Panic, retail line 0x27).
// ===========================================================================
int ItemAnim_FindIndex_E648(CScnItemAnim* pAnim, const char* name) {
    int count = (int)pAnim->mResFile.GetResAnmChrNumEntries();
    for (int i = 0; i < count; i++) {
        const char* chrName = ResAnmChrName(pAnim->mResFile.GetResAnmChr(i));
        if (std::strcmp(chrName, name) == 0) {
            return i;
        }
    }
    return -1;
}

/**
 * Get a character animation resource by index from the embedded ResFile.
 *
 * Computes `&this->mResFile` (offset 0x0C) and delegates to
 * nw4r::g3d::ResFile::GetResAnmChr(int).  Implemented as a tail
 * call in the original binary.
 */
extern "C" nw4r::g3d::ResAnmChr ItemAnim_GetChr_E708(CScnItemAnim* pAnim, int index) {
    return pAnim->mResFile.GetResAnmChr(index);
}

// __ct__8049E710 - scene animation item factory (retail placeholder symbol).
// Binds the ResFile, creates a CScnItemAnim (kind 2) in the scene's item pool
// and registers it back into the pool. Returns the item, or null when the
// file has no chr-anm data.
extern "C" CScnItemAnim* __ct__8049E710(CScn* pScn, nw4r::g3d::ResFileData* data, const char* name) {
    ResFileAC resFile(data);
    if (!resFile.HasResAnmChr()) {
        return 0;
    }
    resFile.Init();
    resFile.Bind(resFile);

    CScnItemAnim* item =
        new (CScnItemPool_allocSmallSlot((u8*)pScn->mItemPool)) CScnItemAnim(pScn, data);

    CScnItemPool_registerOtherList((u8*)pScn->mItemPool, item, (u32)name);
    return item;
}

const char* CScnItemAnim::getName() { return mName.c_str(); }

void* CScnItemAnim::getResData() { return mResFileCopy.ptr(); }
