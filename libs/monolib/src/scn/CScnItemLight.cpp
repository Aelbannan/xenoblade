#include "libs/monolib/src/scn/CScnItemLight.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"

// CScnItemLightNw4r.cpp
CScnItemLightNw4r* createItemLightNw4r(CScn* scene, int index, void* pUserData);

CScnItemLight::CScnItemLight(CScn* pParent, const char* name, int index, void* pUserData)
    : CScnItem(pParent, 3), mUserData(pUserData), mIndex(index),
      mEnv(pParent->getGroupHandle()), mName(name), mDirty(0) {}

CScnItemLight::~CScnItemLight() {}

void CScnItemLight::update() {
    mParent->mVirtualLight->pushFrame(&mEnv);
}

CScnItemLight* createItemLight(CScn* scene, int val, void* pUserData) {
    return createItemLightNw4r(scene, (s16)val, pUserData);
}

const char* CScnItemLight::getName() { return mName.c_str(); }
