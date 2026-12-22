#pragma once

#include <types.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/util/reslist.hpp"

// CScnVirtualLight - the scene's virtual-light manager (CScn::mVirtualLight,
// +0x5C). This header carries only the class layout, so any TU can include
// it; the TU-private declarations stay in libs/monolib/src/scn/CScnVirtualLight.hpp.

class CLight;
class CVirtualLightObj;
class CVirtualLightAmb;
class CVirtualLightDir;
class CLightEnv;
class CScn;
class CScnEnvLgtData;
namespace ml {
struct CVec3;
struct CVec4;
struct CCol4;
}
namespace nw4r {
namespace g3d {
class LightObj;
}
}

// Scene light manager: compiler-emitted vtable slot at +0, four
// reslist<CVirtualLightObj*> members (+0x0C..+0x8B) holding the amb/dir
// light nodes, three vec4 blend fields (+0x8C..+0xBB) and the light arrays /
// allocations torn down by the dtor (+0xC0..+0xC8). The virtual dtor is the
// key function and supplies the deleting epilogue (flag > 0 -> __dl__FPv).
class CScnVirtualLight {
public:
    virtual ~CScnVirtualLight();

    CScnVirtualLight(CScn* scene);

    // Light setup: reset(NULL) destroys every light and clears the four
    // reslists (a non-null light is removed from the list holding it);
    // initLights / initLights2 rebuild the default ambient + directional set.
    void reset(CVirtualLightObj* light);
    void initLights();
    void initLights2();
    // Dir-light factory: allocate from value08 and append to `list`.
    CVirtualLightDir* createDir(reslist<CVirtualLightObj*>* list, const ml::CCol4& data,
                                f32 val1, f32 val2, f32 val3);
    void addAmb0C(const ml::CCol4& col, f32 val);
    void addDir0C(const ml::CCol4& col, const ml::CVec3& dir, f32 value);
    void addAmb4C(const ml::CCol4& col, f32 val);
    void addAmb2C(const ml::CCol4& col, f32 val);
    void addDir2C(const ml::CCol4& col, const ml::CVec3& dir, f32 value);
    void addAmb6C(const ml::CCol4& col, f32 val);
    // Per-frame: blend / apply the dir-light colour, push into a light env,
    // update an env-light data block.
    void applyDir4C(const ml::CCol4* src, f32 value);
    void applyDir6C(const ml::CCol4* src, f32 value);
    void pushFrame(CLightEnv* env);
    void dispatchNode(CLightEnv* env, reslist<CVirtualLightObj*>::iterator it);
    void update(CScnEnvLgtData* data, const ml::CVec3* vec, int mode, f32 height);
    void blendStep(int flag);
    float getFade();
    // Light pool: claim / release one of the 128 mCLights records through mLightSlots.
    CLight* allocSlot();
    void freeSlot(CLight* slot);
    u32 getEnabled();

    CScn* mScene;                   // +0x04 owning scene (ctor arg)
    mtl::ALLOC_HANDLE value08;      // +0x08 (erased by the dtor)
    reslist<CVirtualLightObj*> res_0C;  // +0x0C
    reslist<CVirtualLightObj*> res_2C;  // +0x2C
    reslist<CVirtualLightObj*> res_4C;  // +0x4C
    reslist<CVirtualLightObj*> res_6C;  // +0x6C
    ml::CCol4 field_0x8C;           // +0x8C (blend target)
    ml::CCol4 field_0x9C;           // +0x9C (blend start)
    ml::CCol4 field_0xAC;           // +0xAC (blend current)
    f32 field_0xBC;                 // +0xBC (blend factor)
    CLight* mCLights;               // +0xC0 (delete[]'d by the dtor)
    CLight** mLightSlots;           // +0xC4 128 live-light handles into mCLights (deallocated by the dtor)
    nw4r::g3d::LightObj* mLightObjs;  // +0xC8 (delete[]'d by the dtor)
    u32 mSlotCount;                 // +0xCC live handles in mLightSlots (slot bound in CScnVirtualLight::update)
    u8 enabled;                     // +0xD0 (armed flag, set to 1 by the ctor)
    u8 _D1[3];                      // +0xD1
    f32 valueD4;                    // +0xD4
};  // sizeof 0xD8 (CScn::initSubsystems allocates 0xD8)

// Light constructors over one of the manager's reslists (C-linkage retail
// entry points, CScnVirtualLight.cpp): colour + intensity, plus a direction
// vector for the directional variant.
extern "C" CVirtualLightAmb* scnVlCreateAmb(CScnVirtualLight* lightMgr, reslist<CVirtualLightObj*>* list,
                                           const ml::CCol4& data, f32 val);
extern "C" CVirtualLightDir* scnVlDirFromVec(CScnVirtualLight* lightMgr, reslist<CVirtualLightObj*>* list,
                                            const ml::CCol4& data, const ml::CVec3* val, f32 value);
