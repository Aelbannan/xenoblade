#pragma once

#include <types.h>
#include <monolib/scn/CScnItemCamera.hpp>
#include <nw4r/math/math_geometry.h>

/**
 * CScnItemCameraNw4r - scene camera with an nw4r frustum (size 0x2F8?).
 * Appends an nw4r FRUSTUM at 0x2B8, refreshed after every base rebuild.
 */
class CScnItemCameraNw4r : public CScnItemCamera {
public:
    CScnItemCameraNw4r(CScn* pParent, const char* name);
    virtual ~CScnItemCameraNw4r();

    virtual void apply();                           // 0x14
    virtual bool testSphere(const ml::CSphere* sphere);    // 0x20
    virtual void rebuild();                         // 0x24

    nw4r::math::FRUSTUM mFrustum; // 0x2B8
};
