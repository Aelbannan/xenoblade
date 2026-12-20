#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec4.hpp"

// Master effect/scene object (0x338 bytes; the node pool in code_804DEDA8 is
// allocated in 0x338 strides). Field offsets are recovered from the retail
// accesses in code_804CC2B8 / code_804C8718.

struct SceneSubObj;
struct SrcMtx;       // source packet (code_804CC2B8.cpp)
class CFBC8Target;   // EffFxApplySceneMatrix target (code_804CC2B8.cpp)

// Flags byte after each animation-processor block pointer (MSB first).
union AnimProcFlags {
    u8 raw;
    struct {
        u8 active : 1;
        u8 mode : 2;
        u8 rest : 5;
    };
    bool isActive() const { return active; }
};

// Bitfield views of the u16 flag word at offset 0x06. MWCC allocates bitfields
// MSB-first, so the first declared member is bit 15 (0x8000). Reads emit the
// rotate-form rlwinm (extrwi) MWCC uses for bitfield access.
struct SceneFlagBits {
    u16 b15 : 1;   // bit 15
    u16 b14 : 1;   // 0x4000
    u16 b13 : 1;   // 0x2000
    u16 b12 : 1;   // 0x1000
    u16 b11 : 1;   // 0x0800
    u16 b10 : 1;   // 0x0400
    u16 b9 : 1;    // 0x0200
    u16 b8 : 1;    // 0x0100
    u16 b7 : 1;    // 0x0080
    u16 b6 : 1;    // 0x0040
    u16 : 4;       // bits 5..2
    u16 b1 : 1;    // 0x0002
    u16 : 1;       // bit 0
};

// Region at scene+0xdc: two vectors followed by the transform matrix used by
// the layout-bind helpers.
struct SceneSubLater {
    Vec field_0x00;          // 0xdc
    Vec field_0x0c;          // 0xe8
    Mtx field_0x18;          // 0xf4
};

struct EffectScene {
    u16 field_0x00;
    u16 field_0x02;
    union {
        struct {
            s16 field_0x04;
            union {
                u16 field_0x06;      // flags bitfield
                SceneFlagBits flags;
            };
        };
        struct {
            u32 : 16;
            u32 : 1;
            u32 b17 : 1;         // 0x06 bit 1, in a 0x04-based u32 container
            u32 : 14;
        };
    };
    u32 field_0x08;
    SceneSubObj* field_0x0c; // pointer to a sub-object
    f32 field_0x10;          // 0x10 scene time
    u32 field_0x14;
    f32 field_0x18;
    f32 field_0x1c ALIGN(4); // fade countdown; aligned: retail compiles its readers without the IR optimizer
    u8 pad_0x20[0xa0 - 0x20];
    ml::CVec3 field_0xa0;    // 0xa0,0xa4,0xa8
    ml::CVec3 field_0xac;    // 0xac,0xb0,0xb4
    ml::CVec3 field_0xb8;    // 0xb8,0xbc,0xc0 (CVec3: PS-vector accumulate target)
    ml::CVec3 field_0xc4;    // 0xc4,0xc8,0xcc
    ml::CVec3 field_0xd0;    // 0xd0,0xd4,0xd8
    SceneSubLater field_0xdc; // 0xdc..0x124 layout vectors + matrix
    ml::CVec3 field_0x124;   // 0x124,0x128,0x12c
    ml::CMat34 field_0x130;  // 0x130..0x160 local matrix
    ml::CMat34 field_0x160;  // 0x160..0x190 target matrix
    Vec field_0x190;         // 0x190,0x194,0x198
    ml::CMat34 field_0x19c;  // 0x19c..0x1cc node matrix
    f32 field_0x1cc;         // 0x1cc color R
    f32 field_0x1d0;         // 0x1d0
    f32 field_0x1d4;         // 0x1d4
    f32 field_0x1d8;         // 0x1d8
    Mtx field_0x1dc;         // 0x1dc..0x20c
    f32 field_0x20c;       // CSchedAnimItem frame: light-processor block A
    AnimProcFlags field_0x210;
    u8 pad_0x211[0x21c - 0x211];
    ml::CVec3 field_0x21c;   // 0x21c,0x220,0x224
    u8 pad_0x228[0x234 - 0x228];
    f32 field_0x234;         // 0x234
    f32 field_0x238;       // CSchedAnimItem frame: light-processor block B
    AnimProcFlags field_0x23c;
    u8 pad_0x23d[0x248 - 0x23d];
    f32 field_0x248;
    f32 field_0x24c;       // CSchedAnimItem frame: light-processor block C
    AnimProcFlags field_0x250;
    u8 pad_0x251[0x258 - 0x251];
    s16 field_0x258;
    s16 field_0x25a;
    f32 field_0x25c;       // CSchedAnimItem frame: light-processor block D
    AnimProcFlags field_0x260; // 0x260 block D flags: mode bit 1/2 = scroll texture A/B
    u8 pad_0x261[0x268 - 0x261];
    ml::CVec4 field_0x268;   // 0x268 texture scroll: xy = texgen 0, zw = texgen 1
    f32 field_0x278;           // CSchedAnimItem frame: 0x278 tone-copy dest / processor block
    AnimProcFlags field_0x27c;
    u8 field_0x27d;
    u8 field_0x27e;
    u8 field_0x27f;
    f32 field_0x280;
    ml::CVec3 field_0x284;
    ml::CVec3 field_0x290;
    ml::CVec3 field_0x29c;             // 0x29c..0x2a4
    f32 field_0x2a8;           // CSchedAnimItem frame: 0x2a8 anim block (CSchedAnimItem::InitPosDir target)
    AnimProcFlags field_0x2ac;              // 0x2ac gate byte (CSchedAnimItem::AdvanceQuad block)
    u8 field_0x2ad;
    u8 field_0x2ae;
    u8 field_0x2af;
    f32 field_0x2b0;
    f32 field_0x2b4;
    ml::CVec3 field_0x2b8;
    ml::CVec3 field_0x2c4;
    ml::CVec3 field_0x2d0;       // rotation (radians) for EffFxSetupAxisRotation
    ml::CVec3 field_0x2dc;
    f32 field_0x2e8;             // CSchedAnimItem frame: 0x2e8 tone-copy dest 2 / processor input
    AnimProcFlags field_0x2ec;
    u8 field_0x2ed;
    u8 field_0x2ee;
    u8 field_0x2ef;
    u8 pad_0x2f0[0x2f4 - 0x2f0];
    u32 field_0x2f4;
    u32 field_0x2f8;
    u32 field_0x2fc;
    u32 field_0x300;
    u32 field_0x304;
    f32 field_0x308;
    f32 field_0x30c;
    f32 field_0x310;           // CSchedAnimItem frame: processor block E
    AnimProcFlags field_0x314;   // 0x314 flags for processor block E
    u8 pad_0x315[0x31c - 0x315];
    f32 field_0x31c;             // 0x31c
    f32 field_0x320;
    f32 field_0x324;
    void* field_0x328;
    void* field_0x32c;
    void* field_0x330;
    void* field_0x334;
    void EffFxSceneTickDispatch();
    void EffFxSetupSceneXforms(const SrcMtx* src);
    void EffFxApplySceneMatrix(CFBC8Target* obj, const ml::CMat34* a, Vec* d, const f32* c, bool flag);

    // Per-frame scene helpers (code_804CC2B8).
    void EffFxUpdateSceneAim();
    void EffFxAccumToneVec();
    void EffFxAccumSubObjDir(Vec* p1);
    void EffFxTestSegmentRegionA(const Vec* p2, const Vec* p3);
    void EffFxTestSegmentRegionB(const Vec* p2, const Vec* p3);
    void EffFxCondClearFlag15();
    void EffFxNormalizeDirDelta(const ml::CVec3* a, const ml::CVec3* b);
    void EffFxSetupSceneMatrices(Vec* p1, Vec* p3);
    void EffFxDriveAttachedLight(Vec* p);
    void EffFxArmNodeFlag40();
    void EffFxTransformStoredDir(Vec* out);
    void EffFxSetupAxisRotation(Mtx* a, u32 type, Vec* p3);
    void EffFxComputeInheritDir(Vec* out, u32 type);
    void EffFxSetupMatrixPair(Mtx* a, Mtx* b, s32 type, Vec* p1, Mtx* spA, Vec* spB);
    void EffFxUpdateLightColor(f32* out, Vec* p1);
    void EffFxBuildScaleMatrix(f32* out, s32 i5, s32 i6, s32 i7);

    // Render-dispatch targets (called from EffFxRenderDispatch, code_804D3F60).
    void EffFxRenderSceneQuad(void* res);
    void EffFxRenderChainStrip(s32 index);
};

