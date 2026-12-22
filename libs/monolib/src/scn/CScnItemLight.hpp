#pragma once

#include <types.h>
#include <monolib/scn/CScnItem.hpp>
#include "monolib/scn/CScn.hpp"
#include <monolib/util/FixStr.hpp>
#include "libs/monolib/src/scn/CScnItemLightNw4r.hpp"
#include "libs/monolib/src/scn/CVirtualLightObj.hpp"

namespace nw4r {
namespace g3d {
class ScnRoot;
}
} // namespace nw4r

/**
 * CScnItemLight - scene light item (kind 3, 0x1220 bytes): a named light
 * environment the scene pushes into its virtual-light frame on update.
 */
class CScnItemLight : public CScnItem {
public:
    CScnItemLight(CScn* pParent, const char* name, int index, void* pUserData);
    virtual ~CScnItemLight();

    virtual void update();          // 0x0C
    virtual const char* getName(); // 0x18

    void* mUserData;       // 0x0C
    s16 mIndex;            // 0x10
    CLightEnv mEnv;        // 0x14
    ml::FixStr<64> mName;  // 0x11D8
    u8 mDirty;             // 0x121C
}; // 0x1220

/**
 * CScnItemLightNw4r - light item that imports its light setting into the
 * nw4r scene root on apply (0x1224 bytes).
 */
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

// Light factory wrapper (retail-catalog name).
CScnItemLight* constructItemLightNw4r(CScn* scene, int val, void* pUserData);
