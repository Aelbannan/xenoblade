#include <types.h>
#include "libs/monolib/src/scn/CScnIdMan.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/scn/CScnItemPool.hpp"
#include "monolib/scn/code_804BC9EC.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"


CScnIdMan::CScnIdMan(CScn* pScn) {
    mScn = pScn;
    mFlag = 0;
    pScn->addRenderCB(this, 6, 0);
}

CScnIdMan::~CScnIdMan() {
    mScn->removeRenderCB(this);
}

int CScnIdMan::isEmpty() const {
    CScnItemNode* node;
    u32 count;
    CScnItemNode* anchor;
    CScnItemList* list = mScn->mItemPool->lookupSubPool(5);

    anchor = list->mStartNodePtr;
    count = 0;
    node = anchor->mNext;
    while (node != anchor) {
        node = node->mNext;
        count++;
    }
    return count == 0;
}

void CScnIdMan::cbRenderBefore(CScn*) {
    if (mFlag) {
        CScnItemCamera* camItem = mScn->findCamera(-1);
        ml::CMat44 proj;
        CamMan_BuildPerspective(proj.mtx, camItem);
        ml::CMat34* camMtx = mScn->getCameraMtx(-1);
        getScnHandle()->render(*camMtx, proj);
    }
}
