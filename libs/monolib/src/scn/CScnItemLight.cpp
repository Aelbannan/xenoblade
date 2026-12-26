#include "libs/monolib/src/scn/CScnItemLight.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"

CScnItemLight::CScnItemLight(CScn* pParent, const char* name, int index, void* pUserData)
    : CScnItem(pParent, CScnItem::ITEM_LIGHT), mUserData(pUserData), mIndex(index),
      mEnv(pParent->getGroupHandle()), mName(name), mDirty(0) {}

CScnItemLight::~CScnItemLight() {}

void CScnItemLight::update() {
    mParent->mVirtualLight->pushFrame(&mEnv);
}

CScnItemLight* createItemLight(CScn* scene, int index, void* pUserData) {
    return createItemLightNw4r(scene, (s16)index, pUserData);
}

const char* CScnItemLight::getName() { return mName.c_str(); }
