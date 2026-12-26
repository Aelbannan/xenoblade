// A file with character animations as an item of a scene.

#include "nw4r_g3d.mch"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "monolib/scn/CScnItemPool.hpp"
#include <cstring>
#include <nw4r/db/db_assert.h>
#include <new>

// The models let go of the animations.
CScnItemAnim::~CScnItemAnim() {
    mParent->mItemPool->releaseChrAnims(this);
}

// Index of the animation with this name, or -1.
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

nw4r::g3d::ResAnmChr CScnItemAnim::getChr(int index) {
    return mResFile.GetResAnmChr(index);
}

// Creates the item in the scene's item pool and registers it there.
CScnItemAnim* CScnItemAnim::create(CScn* pScn, nw4r::g3d::ResFileData* data, const char* name) {
    nw4r::g3d::ResFile resFile(data);
    if (!resFile.HasResAnmChr()) {
        return nullptr;
    }
    resFile.Init();
    resFile.Bind(resFile);

    CScnItemAnim* item = new (pScn->mItemPool->allocAnimSlot()) CScnItemAnim(pScn, data);

    pScn->mItemPool->registerItem(item, name);
    return item;
}

const char* CScnItemAnim::getName() { return mName.c_str(); }

void* CScnItemAnim::getResData() { return mResData; }
