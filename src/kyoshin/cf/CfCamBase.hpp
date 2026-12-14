#pragma once

#include <types.h>
#include <monolib/math/CVec3.hpp>

// cf::CfCam - base camera object. Split out of CfCam.hpp so TUs that only
// dispatch through the camera vtable (CfCamEvent_1's slot array and the
// dynamic-cast camera) can see the real class without pulling in CfCam.hpp's
// flat extern-C import blocks.

class CScnItemCamera;

namespace cf {

class CfObject;

// Base camera object (+0x00..+0x10). Retail table lbl_eu_805272E8
// (cf::CfCam: dtor + 25 virtuals through +0x6C; zero words are pure
// virtuals overridden by the leaves below).
// __declspec(novtable): the tables live in retail .data (this TU has no
// .data), never emitted here - the ctors store the symbols.txt labels
// manually (this->vtbl() = lbl_eu_...), same as CToken / CHelp. Virtual
// calls emit no relocs, so members mirror the flat retail words (CHelp
// pattern: func_802B7CBC). Pure signatures are forced by the leaf
// overrides (an override must match the base).
// Defined before CfCamFollow so the follow camera can really derive from it
// (the derived dtor must emit the retail `bl __dt__Q22cf5CfCamFv`).
class __declspec(novtable) CfCam {
public:
    virtual ~CfCam();                               // 0x08
    virtual void resetCamEntry(int arg) = 0;        // 0x0C (leaf: reset entry)
    virtual ml::CVec3* cfCam_getPlus1C() = 0;         // 0x10 (leaf: this+0x1C, CfCamFollow::mTarget)
    virtual void setPos(void* src) = 0;      // 0x14 (leaf: copy 3 words to +0x28)
    virtual void cfCam_updFollowPos(void* arg, float f) = 0; // 0x18 (leaf: vector prep)
    virtual ml::CVec3* cfCam_nestedPlus118();             // 0x1C (field_0x0C + 0x118, a vec3)
    // Retail callers (CamEvtCheckAimAngles) dispatch 0x20 with no f1 set up,
    // and the frameDriver body's float test follows two calls without a
    // spill (it reads a call result, not a parameter): the slot is no-arg.
    virtual void frameDriver() = 0;               // 0x20 (leaf: per-frame driver)
    virtual void cfCam_nopVirt24() = 0;               // 0x24 (leaf: no-op)
    virtual void resetCamConsts() = 0;               // 0x28 (leaf: constants reset)
    virtual void* cfCam_copyToPlus10(void* src) = 0;     // 0x2C (leaf: this+0x10 copy)
    virtual void* cfCam_getPlus10();                  // 0x30 (this+0x10)
    virtual ml::CVec3* cfCam_getPlus40() = 0;         // 0x34 (leaf: this+0x40, CfCamFollow::field_0x40)
    virtual void cfCam_initFollowS(void* src) = 0;      // 0x38 (leaf: state-block copy)
    virtual void setFov(float f) = 0;        // 0x3C (leaf: store heading)
    virtual void cfCam_storeUnk08(int arg);            // 0x40 (stores arg at +0x08)
    virtual void* cfCam_returnZero();                  // 0x44 (returns 0)
    virtual void cfCam_copyCamState(CfObject* src) = 0;  // 0x48 (leaf: state copy)
    virtual void setDir(void* vec) {}                    // 0x4C (no-op; emitted in pluginCam)
    virtual void setRotX(f32 rot) {}                     // 0x50 (no-op; emitted in pluginCam)
    virtual void setRotY(f32 rot) {}                     // 0x54 (no-op; emitted in pluginCam)
    virtual float getFov() = 0;              // 0x58 (leaf: +0x1E0 getter)
    virtual void setTarget(void* target) = 0;   // 0x5C (leaf: stash +0x164)
    virtual void* getTarget() = 0;              // 0x60 (leaf: +0x164 handle)
    virtual void setLookat(void* src) {}                 // 0x64 (no-op; emitted in pluginCam)
    virtual void setPosOfs(CfObject* src, ml::CVec3* pos, int sel) {} // 0x68 (no-op; CfCamFollow overrides)
    virtual void setLookatOfs(CfObject* src, ml::CVec3* pos, int sel) {} // 0x6C (no-op; emitted in pluginCam)

    // Overlay on the implicit vptr at +0 so the ctors can store the retail
    // table labels manually (novtable suppresses the compiler store).
    void*& vtbl() {
        return *reinterpret_cast<void**>(this);
    }

    u32 field_0x04;    // 0x04
    u32 field_0x08;    // 0x08
    CScnItemCamera* mCamera;  // 0x0C scene camera (ctor arg)
};

} // namespace cf
