#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/math/CMat33.hpp"
#include "monolib/scn/CVirtualLightObj.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "libs/monolib/src/scn/CVirtualLightAmb.hpp"
#include "monolib/scn/CVirtualLightDir.hpp"
#include "monolib/math/CCol4.hpp"
#include "kyoshin/CTimeLightGrp.hpp"

// Env-controller list owner reached through the scene slot at +0x7C
// (monolib CScnEnvLgtCtrl.hpp; Init ORs 0x80 into its flag word).
struct CScnEnvLgtCtrlResList;

// Global environment manager (retail spTaskEnvironmentManager). Recovered layout:
// +0x68 record index, +0x6C record array (60-byte records).
struct CTaskEnvGlobal {
    u8 field_0x00[0x68];
    u32 field_0x68;   // +0x68 record index
    u8* field_0x6C;   // +0x6C record array (60-byte records)
    u8 field_0x70[0x7C - 0x70];
    u32 field_0x7C;   // +0x7C
};

// Imports used only by CTaskEnvironment::Move (retail unmangled symbols).
class CVirtualLightObj2;
void FogManSetNearFar(CScnFogMan* self, float a, float b);
void FogManCopyFogWords(CScnFogMan* self, const void* src);


// Retail CTaskEnvironment vtables (.data): interim CTask<CTaskEnvironment>
// vtable written right after the raw CProcess base ctor, then the final one.
// Defined as u32 word arrays in CTaskEnvironment.cpp (CTaskManager.cpp
// precedent); the ctor takes their addresses, so the element type is
// codegen-neutral here.
extern u32 sCTaskEnvWordTable9[9];
extern u32 sCTaskEnvironmentTable[9];

// Global null pointer-to-member-function constant (3 words).
extern u32 __ptmf_null[3];

// u32 word-pair / f64 view used to build the 0x43300000-prefixed int->float
// conversion pattern by hand so the pool reloc names the retail constant
// instead of an MWCC-synthesised @N entry (CfTFile.cpp convention).
union F64Conv {
    u32 w[2];
    double d;
};

// Retail global manager pointer (unmangled at global scope - no extern "C").
extern CTaskEnvGlobal* spTaskEnvironmentManager;

// CRTP task base (canonical monolib template). CTaskEnvironment derives from
// CTTask<CTaskEnvironment>; the out-of-line Move/Draw/dtor specializations are
// emitted in the unit cpp, and the derived Move/Draw overrides live here.
#include "monolib/work/CTTask.hpp"

class CTaskEnvironment : public CTTask<CTaskEnvironment> {
public:
    // Retail keeps __ct__CTaskEnvironment out-of-line; declared/defined in
    // the cpp as the retail C-linkage entry point.
    CTaskEnvironment(CProcess* pArg);
    virtual ~CTaskEnvironment();
    void Init();
    void Term();
    void Move();
    void Draw();
    // Progress through the current hour, 0..1.
    float getHourFraction() const {
        return field_0x6C / 60.0f + field_0x70 / 60.0f / 60.0f;
    }
    int getHour() const { return field_0x68; }
    void SetClock(int hour, int minute, int second);
    void AdvanceClock(float delta);
    void BuildLights();

    /* 0x54 */ CScn* mScene;
    /* 0x58 */ u8 field_0x58;
    /* 0x5C */ s32 field_0x5C;      // ctor: 2000
    /* 0x60 */ s32 field_0x60;
    /* 0x64 */ s32 field_0x64;
    /* 0x68 */ s32 field_0x68;      // ctor: 0x10
    /* 0x6C */ s32 field_0x6C;
    /* 0x70 */ f32 field_0x70;
    /* 0x74 */ f32 field_0x74;
    /* 0x78 */ f32 field_0x78;
    /* 0x7C */ ml::CVec3 mSunDir;
    /* 0x88 */ f32 field_0x88;
    /* 0x8C */ f32 field_0x8C;
    /* 0x90 */ ml::CCol4 mFogColor; // fog colour (CScnFogMan +0x64 copy)
    /* 0xA0 */ f32 field_0xA0;      // fog near (CScnFogMan +0x54 copy)
    /* 0xA4 */ f32 field_0xA4;      // fog far (CScnFogMan +0x58 copy)
    /* 0xA8 */ u8 field_0xA8;
    /* 0xAC */ CVirtualLightObj* mLgtAC;  // sun colour light
    /* 0xB0 */ CVirtualLightObj* mLgtB0;  // ambient
    /* 0xB4 */ u32 mPadB4;
    /* 0xB8 */ CVirtualLightObj* mLgtB8;
    /* 0xBC */ CVirtualLightObj* mLgtBC;
    /* 0xC0 */ CVirtualLightObj* mLgtC0;
    /* 0xC4 */ CVirtualLightObj* mLgtC4;
    /* 0xC8 */ CVirtualLightObj* mLgtC8;
    /* 0xCC */ u32 mPadCC;
    /* 0xD0 */ u32 mPadD0;
    /* 0xD4 */ CVirtualLightObj* mLgtD4;
    /* 0xD8 */ CVirtualLightObj* mLgtD8;
    /* 0xDC */ CVirtualLightObj* mLgtDC;
    /* 0xE0 */ CTimeLightGrp* mLightGrp0;  // sun/ambient group
    /* 0xE4 */ CTimeLightGrp* mLightGrp1;  // second group
    /* 0xE8 */ u8 field_0xE8;
    /* 0xE9 */ u8 field_0xE9;
    /* 0xEA */ u8 field_0xEA;
};

// Region code 0/1/2 for the current record column.
u32 Env_RegionCode();
// Allocate (0xEC bytes from the work-thread heap), construct and register a
// CTaskEnvironment under 'parent'.
CTaskEnvironment* Env_CreateTask(CProcess* parent, CProcess* arg);
