// Translation unit: monolib/src/scn/CScnItemLight
// CScnItemLight and the CScnItemLightNw4r virtuals (both vtables live here).

#include <string.h>
#include "libs/monolib/src/scn/CScnItemLight.hpp"
#include <nw4r/g3d/g3d_scnroot.h>

// Opaque retail helpers resolved by the symbol map (C linkage keeps the
// retail symbol names).
extern "C" {
    u32 Scn_CallUnk8C_V8(void* item);
    void scnVlPushFrame(void* a, void* b, void* c);
    // The factory (CScnItemLightNw4r.cpp) also takes the user data, which
    // this wrapper forwards untouched in r5.
    CScnItemLightNw4r* __ct__CScnItemLightNw4r(CScnLightItemHost* host, int index);
}

CScnItemLight::CScnItemLight(CScn* pParent, const char* name, int index, void* pUserData)
    : CScnItem(pParent, 3), mUserData(pUserData), mIndex(index),
      mEnv(Scn_CallUnk8C_V8(pParent)), mName(name), mDirty(0) {}

CScnItemLight::~CScnItemLight() {}

// Push this light's environment into the scene's virtual-light frame.
void CScnItemLight::update() {
    CScnLightItemHost* scn = (CScnLightItemHost*)mParent;
    scnVlPushFrame(scn->mVirtualLight, &mEnv, scn);
}

CScnItemLight* constructItemLightNw4r(u8* pHost, int val) {
    return __ct__CScnItemLightNw4r((CScnLightItemHost*)pHost, (s16)val);
}

const char* CScnItemLight::getName() { return mName.c_str(); }

CScnItemLightNw4r::~CScnItemLightNw4r() {}

// Import this light's nw4r light setting into the scene root, then clear
// the dirty flag.
void CScnItemLightNw4r::apply() {
    reinterpret_cast<nw4r::g3d::ScnRoot*>(mpScnRoot)->mLightSetting.Import(mEnv.mLightSetting);
    mDirty = 0;
}
