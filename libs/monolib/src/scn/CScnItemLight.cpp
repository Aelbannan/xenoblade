// Translation unit: monolib/src/scn/CScnItemLight
// Scene light item base class.

#include "libs/monolib/src/scn/CScnItemLight.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"

// Opaque retail helpers resolved by the symbol map (C linkage keeps the
// retail symbol names).
extern "C" {
    CScnItemLightNw4r* __ct__CScnItemLightNw4r(CScn* scene, int index, void* pUserData);
}

CScnItemLight::CScnItemLight(CScn* pParent, const char* name, int index, void* pUserData)
    : CScnItem(pParent, 3), mUserData(pUserData), mIndex(index),
      mEnv(pParent->getGroupHandle()), mName(name), mDirty(0) {}

CScnItemLight::~CScnItemLight() {}

// Push this light's environment into the scene's virtual-light frame.
void CScnItemLight::update() {
    mParent->mVirtualLight->pushFrame(&mEnv);
}

CScnItemLight* constructItemLightNw4r(CScn* scene, int val, void* pUserData) {
    return __ct__CScnItemLightNw4r(scene, (s16)val, pUserData);
}

const char* CScnItemLight::getName() { return mName.c_str(); }
