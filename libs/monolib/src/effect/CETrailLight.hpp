#pragma once

#include <types.h>

// Trail light attachment (CETrailLight.cpp): owns one CLight slot of the
// parent resource's CScnVirtualLight pool for the lifetime of a trail effect.
struct CResHolder;
class CLight;

struct CETrailLightParam {
    f32 m_r;         // 0x0
    f32 m_g;         // 0x4
    f32 m_b;         // 0x8
    f32 m_intensity; // 0xC
};

struct CETrailLight {
    CResHolder* m_parent; // 0x0
    CLight* m_light;      // 0x4
    ~CETrailLight();
    void Drive(void* arg, s32 mode, CETrailLightParam* p, f32 refDist, f32 refBright);
    CETrailLight* Init(CResHolder* parent);
};
