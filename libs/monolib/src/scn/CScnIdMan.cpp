#include <types.h>
#include "libs/monolib/src/scn/CScnIdMan.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/scn/CScnItemPool.hpp"
#include "monolib/scn/CScnColiHandle.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"


CScnIdMan::CScnIdMan(CScn* pScn) {
    mScn = pScn;
    mDrawColi = 0;
    pScn->addRenderCB(this, 6, 0);
}

CScnIdMan::~CScnIdMan() {
    mScn->removeRenderCB(this);
}

bool CScnIdMan::isEmpty() const {
    CScnItemList* list = mScn->mItemPool->lookupSubPool(CScnItem::ITEM_ID);
    return list->size() == 0;
}

void CScnIdMan::cbRenderBefore(CScn*) {
    if (mDrawColi) {
        CScnItemCamera* camItem = mScn->findCamera(-1);
        ml::CMat44 proj;
        CamMan_BuildPerspective(proj.mtx, camItem);
        ml::CMat34* camMtx = mScn->getCameraMtx(-1);
        getScnHandle()->render(*camMtx, proj);
    }
}
