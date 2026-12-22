/**
 * CScnItemAnim - Scene animation item
 *
 * Manages a character animation resource (nw4r::g3d::ResFile) within
 * the scene graph. Provides access to the embedded ResFile handle,
 * animation name, and related metadata.
 */

#include "nw4r_g3d.mch"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "monolib/scn/CScnItemPool.hpp"
#include <cstring>
#include <nw4r/db/db_assert.h>
#include <new>

// Removes the item from the owning host's pool (broadcast over the reslist).
CScnItemAnim::~CScnItemAnim() {
    mParent->mItemPool->forEachSetLeafAnimTag(this);
}

// ===========================================================================
// CScnItemAnim::findChrIndex - find the index of the chr-anm entry whose embedded name
// matches `name`. Returns the index, or -1 when no entry matches. A null
// entry is a data assert (Panic, retail line 0x27).
// ===========================================================================
int CScnItemAnim::findChrIndex(const char* name) {
    int count = (int)mResFile.GetResAnmChrNumEntries();
    for (int i = 0; i < count; i++) {
        const char* chrName = ResAnmChrName(mResFile.GetResAnmChr(i));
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
nw4r::g3d::ResAnmChr CScnItemAnim::getChr(int index) {
    return mResFile.GetResAnmChr(index);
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
        new (pScn->mItemPool->allocSmallSlot()) CScnItemAnim(pScn, data);

    pScn->mItemPool->registerOtherList(item, name);
    return item;
}

const char* CScnItemAnim::getName() { return mName.c_str(); }

void* CScnItemAnim::getResData() { return mResFileCopy.ptr(); }
