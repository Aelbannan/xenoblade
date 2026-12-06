#pragma once

#include <types.h>
#include <nw4r/g3d/g3d_scnroot.h>
#include "libs/monolib/src/scn/CScnRootNw4r.hpp"

// Scene seen by the light items (the factory host and CScnItem::mParent).
struct CScnLightItemHost {
    u8 _00[0x5C];
    void* mVirtualLight;          // +0x5C virtual-light frame stack
    u8* mPool;                    // +0x60 scene-item pool
    u8 _64[0x8C - 0x64];
    CScnRootNw4r* mRoot;          // +0x8C scene root wrapper
};
