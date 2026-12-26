#pragma once

#include <types.h>
#include <monolib/scn/CScnItem.hpp>
#include "monolib/scn/CScn.hpp"
#include <monolib/util/FixStr.hpp>
#include <nw4r/g3d/g3d_scnroot.h>
#include "monolib/scn/CScnRootNw4r.hpp"
#include "libs/monolib/src/scn/LightDraw.hpp"

namespace nw4r {
namespace g3d {
class ScnRoot;
}
} // namespace nw4r

// Item of the scene that holds its lights.
class CScnItemLight : public CScnItem {
public:
    CScnItemLight(CScn* pParent, const char* name, int index, void* pUserData);
    virtual ~CScnItemLight();

    virtual void update();          // 0x0C
    virtual const char* getName(); // 0x18

    CLightEnv* getEnv() { return &mEnv; }

    void* mUserData;       // 0x0C
    s16 mIndex;            // 0x10
    CLightEnv mEnv;        // 0x14
    ml::FixStr<64> mName;  // 0x11D8
    u8 mDirty;             // 0x121C the lights of a model are loaded
}; // 0x1220

// Gives the lights to the nw4r scene on apply.
class CScnItemLightNw4r : public CScnItemLight {
public:
    CScnItemLightNw4r(CScn* pScn, const char* name, int index, void* pUserData)
        : CScnItemLight(pScn, name, index, pUserData) {
        mpScnRoot = static_cast<CScnRootNw4r*>(pScn->mRoot)->mScnRoot;
    }
    virtual ~CScnItemLightNw4r();

    virtual void apply(); // 0x14

    nw4r::g3d::ScnRoot* mpScnRoot; // 0x1220
}; // 0x1224

CScnItemLight* createItemLight(CScn* scene, int index, void* pUserData);
// NULL when the scene has no room for a light.
CScnItemLightNw4r* createItemLightNw4r(CScn* scene, int index, void* pUserData);
