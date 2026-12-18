// monolib/src/scn/CScnEnvLgtCtrl.cpp
#include <harness_catalog.h>
#include "monolib/scn/CScn.hpp"
#include <nw4r/db/db_assert.h>            // nw4r::db::Panic
#include <nw4r/g3d/g3d_anmclr.h>
#include <nw4r/g3d/g3d_anmobj.h>
#include <nw4r/g3d/g3d_anmscn.h>
#include <nw4r/g3d/g3d_anmtexpat.h>
#include <nw4r/g3d/g3d_anmtexsrt.h>
#include <nw4r/g3d/g3d_fog.h>
#include <nw4r/g3d/g3d_scnmdl.h>
#include <nw4r/g3d/g3d_scnobj.h>
#include <nw4r/g3d/g3d_scnroot.h>         // ScnRoot::GetFog / G3DState::SetFog
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resanmchr.h>
#include <nw4r/math/math_arithmetic.h>   // nw4r::math::FrSqrt
#include <nw4r/math/math_triangular.h>   // nw4r::math::SinFIdx / CosFIdx
#include <revolution/MTX.h>              // PSMTXConcat / PSMTXIdentity / PSVECNormalize
#include "monolib/math/CCol3.hpp"        // ml::CCol3::black (CVec3 via CLight.hpp)
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"
#include <new>
#include "monolib/scn/code_804BD8E8.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"  // getScnRootSlot10 / CScn::getFrameDelta queries
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "monolib/scn/CScnBloom.hpp"
#include "monolib/math/CVec4.hpp"       // ml::CVec4 (scnLgtDispatchEnv slot/walk vecs)
#include "monolib/scn/code_804BF59C.hpp"  // CScnEnvLgtData (mAmbColorBase / mFlags)
#include "monolib/util/MemManager.hpp"    // mtl::MemManager (allocate / deallocate)
#include "monolib/util/reslist.hpp"       // reslist<T> (embedded light-item list)

// Float -> u32 bit-pattern helper: forces the retail stfs-to-stack/lwz
// roundtrip per element (scnLgtWriteSlotScale / scnLgtPushSlotBlend).
static inline u32 f32tou32(f32 f) {
    union { f32 f; u32 u; } cv;
    cv.f = f;
    return cv.u;
}

// Float -> u32 bit-cast via address-of: MWCC spills the FPR to a stack temp
// (ascending temp-slot allocation, cf. scnLgtFillTargetBack/6F78 tail roundtrips)
// instead of the union-local form above (descending local slots).
static inline u32 f32tou32b(f32 f) { return *(u32*)&f; }



// Compact light-header builder (defined later in this TU; forward decl so
// the ctor can call it).
void scnLgtBuildHeader(CScnEnvLgtCtrlLgtHeader* dst,
                              const CScnEnvLgtCtrlLgtSrc* src, u32 base);

CScnEnvLgtCtrl::CScnEnvLgtCtrl(const u32* data, void* arg) {
    CScnEnvLgtCtrl* s = this;
    s->field_0x04 = 0;
    s->field_0x08 = 0;
    s->field_0x0C = 0;
    s->rows10 = 0;
    s->field_0x20 = 0;
    s->field_0x24 = 0;
    s->field_0x28 = 0;
    s->field_0x30 = 0;
    s->ctor38.field_0x38 = 0;
    s->alt2.field_0x40 = 0;
    s->alt2.field_0x48 = 0;
    s->alt2.field_0x4C = 0;
    s->alt2.field_0x50 = 0;
    s->field_0xA8 = 0;
    s->field_0x2C = (u8*)data;
    s->lgt2.field_0xBE = 0;
    s->lgt2.field_0xC0 = 0.0f;
    s->lgt2.field_0xC4 = 1.0f;
    s->lgt2.field_0xC8 = 0.0f;
    s->lgt2.field_0xCC = 1.0f;
    s->lgt2.field_0xBC = -1;
    s->mColor90 = ml::CCol3::black;
    s->mColor9C = ml::CCol3::black;
    s->field_0xAC = (s32)arg;
    s->field_0x04 = 0;
    if (data[3] & 1) {
        s->field_0x04 = 0x10000100;
    }
    if (data[3] & 2) {
        s->field_0x04 |= 0x2000;
    }
    // Walk the resource elements at data+0x1C (8-byte stride) and size the
    // work-buffer layout. Each element type contributes item counts (saved
    // in the nXX locals) and the running byte total.
    int total = 0;
    int n0C = 0;
    int n18 = 0;
    int n20 = 0;
    int n24 = 0;
    int n10 = 0;
    int n1C = 0;
    int n14 = 0;
    int n28 = 0;
    if (data[2] != 0) {
        const CScnEnvLgtCtrlCtorElem* elem =
            (const CScnEnvLgtCtrlCtorElem*)(data + 7);
        int i = 0;
        do {
            u8* base = (u8*)data;
            switch (elem->mType) {
            case 1: {
                CScnEnvLgtCtrlCtorCtl* ctl =
                    (CScnEnvLgtCtrlCtorCtl*)(base + elem->mOffset);
                s->field_0x30 = (CScnEnvLgtCtrlLgtParamCtl*)ctl;
                s->field_0x34_ptr = base + ctl->mOff34;
                if (ctl->mFlag38) {
                    s->ctor38.field_0x38 = base + ctl->mOff38;
                    s->ctor38.field_0x3C = base + ctl->mOff3C;
                }
                if (ctl->mCount0C) {
                    n0C = ctl->mCount0C * 0x14;
                    total += n0C;
                }
                if (ctl->mFlags & 1) {
                    n18 = ctl->mCount18 * 0x14;
                    total += n18;
                }
                if (ctl->mFlags & 2) {
                    n20 = ctl->mCount20 * 0x40;
                    total += n20;
                }
                if (!(data[3] & 1)) {
                    n24 = 0xc0;
                    total += 0xc0;
                }
                n28 = 0x28;
                total += 0x28;
                break;
            }
            case 2: {
                CScnEnvLgtCtrlCtorElem2* obj2 =
                    (CScnEnvLgtCtrlCtorElem2*)(base + elem->mOffset);
                s->alt2.field_0x40 = (CScnEnvLgtCtrlFogGate*)obj2;
                s->alt2.field_0x44 = (CScnEnvLgtCtrlFogKey*)(base + obj2->mOff44);
                if (obj2->mCount10) {
                    n10 = obj2->mCount10 * 0x1c;
                    total += n10;
                }
                if (obj2->mFlags & 2) {
                    n1C = obj2->mCount1C * 0x1c;
                    total += n1C;
                }
                break;
            }
            case 3:
                s->alt2.field_0x4C = (CScnEnvLgtCtrlLgtLimit*)(base + elem->mOffset);
                s->field_0x04 |= 0x80;
                break;
            case 5: {
                CScnEnvLgtCtrlCtorElem5* obj5 =
                    (CScnEnvLgtCtrlCtorElem5*)(base + elem->mOffset);
                s->alt2.field_0x48 = (CScnEnvLgtCtrlLgtCtl*)obj5;
                n14 += obj5->mCount14 * 0xd8;
                total += n14;
                if (obj5->mFlags & 1) {
                    s->field_0x04 |= 1;
                }
                if (obj5->mFlags & 2) {
                    s->field_0x04 |= 2;
                }
                if (obj5->mFlags & 4) {
                    s->field_0x04 |= 4;
                }
                break;
            }
            case 6:
                s->alt2.field_0x50 = (f32*)(base + elem->mOffset);
                break;
            }
            elem++;
            i++;
        } while (i < data[2]);
    }
    if (total != 0) {
        s->field_0x08 = mtl::MemManager::allocate_head(
            mtl::MemManager::getHandleMEM1(), total, 0x20);
    }
    // Lay out the sub-buffers inside the allocation (s->field_0x08). The
    // running byte offset reuses `total` (retail keeps it in r31) and the
    // buffer base is reloaded per use (retail `lwz r0, 0x8(r22)` each time).
    total = 0;
    if (n0C != 0) {
        total = n0C;
        s->field_0x0C = (CScnEnvLgtCtrlListNode*)s->field_0x08;
        CScnEnvLgtCtrlLgtItem20* item = (CScnEnvLgtCtrlLgtItem20*)s->field_0x08;
        for (u32 k = 0; k < ((CScnEnvLgtCtrlCtorCtl*)s->field_0x30)->mCount0C; k++) {
            item[k].field_0x10 = 0;
        }
    }
    if (n18 != 0) {
        s->alt14.field_0x18_buf = (u8*)s->field_0x08 + total;
        total += n18;
    }
    if (n20 != 0) {
        s->field_0x20 = (u32)((u8*)s->field_0x08 + total);
        total += n20;
    }
    if (n24 != 0) {
        s->field_0x24 = (CScnEnvLgtCtrlLgtSlot*)((u8*)s->field_0x08 + total);
        total += n24;
        u8* p24 = (u8*)s->field_0x24;
        *(u16*)(p24 + 0x28) = 0;
        *(u16*)(p24 + 0x58) = 0;
        *(u16*)(p24 + 0x88) = 0;
        *(u16*)(p24 + 0xb8) = 0;
    }
    if (n10 != 0 || n1C != 0) {
        s->rows10 = (CScnEnvLgtCtrlRow1C*)((u8*)s->field_0x08 + total);
        CScnEnvLgtCtrlCtorItem1C* it1 =
            (CScnEnvLgtCtrlCtorItem1C*)((u8*)s->field_0x08 + total);
        for (u32 k = 0; k < ((CScnEnvLgtCtrlCtorElem2*)s->alt2.field_0x40)->mCount10; k++) {
            it1[k].field_0x18 = 0;
        }
        total += n10;
        s->field_0x1C_nodes = (CScnEnvLgtCtrlListNode*)((u8*)s->field_0x08 + total);
        CScnEnvLgtCtrlCtorItem1C* it2 =
            (CScnEnvLgtCtrlCtorItem1C*)((u8*)s->field_0x08 + total);
        for (u32 k = 0; k < ((CScnEnvLgtCtrlCtorElem2*)s->alt2.field_0x40)->mCount1C; k++) {
            it2[k].field_0x18 = 0;
        }
        total += n1C;
    }
    if (n14 != 0) {
        s->field_0x14_ptr = (CScnEnvLgtCtrlLgtTypeEntry*)((u8*)s->field_0x08 + total);
        total += n14;
        u8* src2 = (u8*)s->alt2.field_0x48 + 0x10;
        for (u32 k = 0; k < ((CScnEnvLgtCtrlCtorElem5*)s->alt2.field_0x48)->mCount14; k++) {
            scnLgtBuildHeader((CScnEnvLgtCtrlLgtHeader*)((u8*)s->field_0x14_ptr + k * 0xd8),
                          (const CScnEnvLgtCtrlLgtSrc*)(src2 + k * 0x5c),
                          (u32)s->field_0x2C);
        }
    }
    if (n28 != 0) {
        s->field_0x28 = (u32*)((u8*)s->field_0x08 + total);
        memset(s->field_0x28, 0, n28);
    }
    // Set the light-enable bits for every active entry in the four
    // control sub-arrays (strides 0x30/0x3C/0x50/0x64).
    if (s->field_0x30 != 0 && s->field_0x28 != 0) {
        u32* bits = (u32*)s->field_0x28;
        CScnEnvLgtCtrlCtorCtl* ctl = (CScnEnvLgtCtrlCtorCtl*)s->field_0x30;
        u8* e = (u8*)s->field_0x2C + ctl->mBaseA;
        for (u32 k = 0; k < ctl->mCountA; k++) {
            if (*(u32*)(e + 4) & 0x4000) {
                u32 idx = *(u16*)e;
                bits[idx >> 5] |= 1u << (idx & 31);
            }
            e += 0x30;
        }
        e = (u8*)s->field_0x2C + ctl->mBaseB;
        for (u32 k = 0; k < ctl->mCountB; k++) {
            if (*(u32*)(e + 4) & 0x4000) {
                u32 idx = *(u16*)e;
                bits[idx >> 5] |= 1u << (idx & 31);
            }
            e += 0x3c;
        }
        e = (u8*)s->field_0x2C + ctl->mBaseC;
        for (u32 k = 0; k < ctl->mCountC; k++) {
            if (*(u32*)(e + 4) & 0x4000) {
                u32 idx = *(u16*)e;
                bits[idx >> 5] |= 1u << (idx & 31);
            }
            e += 0x50;
        }
        e = (u8*)s->field_0x2C + ctl->mBaseD;
        for (u32 k = 0; k < ctl->mCountD; k++) {
            if (*(u32*)(e + 4) & 0x4000) {
                u32 idx = *(u16*)e;
                bits[idx >> 5] |= 1u << (idx & 31);
            }
            e += 0x64;
        }
    }
    s->field_0x04 |= 0x80000000;
    f32 f0 = 1.0f;
    s->lgtRows.mFlashWeights[0] = f0;
    s->lgtRows.mFlashWeights[1] = f0;
    s->lgtRows.mFlashWeights[2] = f0;
    s->lgtRows.mFlashWeights[3] = f0;
    s->lgtRows.mFlashWeights[4] = f0;
    s->lgtRows.mFlashWeights[5] = f0;
    s->lgtRows.mFlashWeights[6] = f0;
}

// us-804c71c8: full object destructor (key function of CScnEnvLgtCtrl).
// MWCC installs __vt__14CScnEnvLgtCtrl, releases the +0x08 buffer, emits
// the extab unwind record for base IScnEnvCtl::~IScnEnvCtl(), and generates
// the deleting-dtor scaffold. The nested identical null-tests reproduce
// retail's double `beq` before deallocate.
CScnEnvLgtCtrl::~CScnEnvLgtCtrl() {
    void* cache = field_0x08;
    if (cache != 0) {
        if (cache != 0) {
            mtl::MemManager::deallocate(cache);
            field_0x08 = 0;
        }
    }
}

// Compact light-header builder (defined later in this TU; forward decl so
// the ctor can call it).
void scnLgtBuildHeader(CScnEnvLgtCtrlLgtHeader* dst,
                   const CScnEnvLgtCtrlLgtSrc* src, u32 base);

// Forward decls for the two per-frame light-update helpers called at the end
// of scnLgtFrameStep (stubs below; separate targets). extern "C" keeps the flat
// retail name on the call-site relocs; the unit's -inline noauto policy keeps
// the calls out-of-line so the retail `bl`s survive (inlining the empty stubs
// would drop them and the FPR-save prologue would shrink the frame).
void scnLgtDispatchFadeEntries(CScnEnvLgtCtrl* self, float f);
// (memberized: scnLgtStepWorkBlob -> CScnEnvLgtCtrl::StepWorkBlob; declaration moved into class CScnEnvLgtCtrl)

// scnLgtFrameStep (us-804c7244): one-frame step of the env-light controller.
// Guarded by +0x04 bit 31 (MSB, `clrrwi. r0, r4, 31`); the frame delta is
// field_0xCC * f1 (kept in f31 across the virtual call and the two helper
// calls - MWCC FPR-save prologue).
// With +0x04 bits 0x6000 set, advance field_0xB0 by the delta and, when the
// old field_0xB4 no longer exceeds it, dispatch the self vtable slot 0x70
// (item index field_0xBC, arg 0), reset field_0xBC to -1 and clear bits
// 0x6000; otherwise write the remaining-ratio into field_0xB8 (either
// (b4-new)/b4 when bit 0x4000 is set, or new/b4 without it). Then hand the
// delta to the two helper calls.
void CScnEnvLgtCtrl::scnLgtFrameStep(float f1) {
    CScnEnvLgtCtrl* self = this;
    u32 flags = self->field_0x04;
    if (flags & 0x80000000) {
        f32 delta = self->field_0xCC * f1;
        if (flags & 0x6000) {
            f32 newB0 = self->field_0xB0 + delta;
            f32 b4 = self->field_0xB4;
            self->field_0xB0 = newB0;
            if (b4 <= newB0) {
                if (flags & 0x4000) {
                    self->scnLgtSetLightBit(self->field_0xBC, 0);
                }
                self->field_0xBC = -1;
                self->field_0x04 &= ~0x6000;
            } else {
                if (flags & 0x4000)
                    self->field_0xB8 = (b4 - newB0) / b4;
                else
                    self->field_0xB8 = newB0 / b4;
            }
        }
        scnLgtDispatchFadeEntries(self, delta);
        self->StepWorkBlob(delta);
    }
}

// scnLgtBlendCurveSlots (us-804c7324): walk the 4 light-slot entries at +0x24. For
// each slot with bit 0 set in its +0x28 control flags, bit 2 selects a
// curve-blend: the three u16 params (+0x2A/+0x2C/+0x2E, each * 60) frame a
// window around the +0xA8 bound; when the window contains the bound, the
// slot's +0x0C vec3 is scaled by a blend factor (1.0 minus the fraction of
// the curve that overshoots the bound, or the fraction that undershoots it)
// into +0x00 and control bit 3 is set; otherwise bit 3 is cleared. Slots
// with bit 1 set also receive the caller's vec3 at +0x18.
void CScnEnvLgtCtrl::scnLgtBlendCurveSlots(const CScnEnvLgtCtrlLgtVec3* src) {
    CScnEnvLgtCtrl* self = this;
    CScnEnvLgtCtrlLgtSlot* slot = self->field_0x24;
    if (slot == 0) return;
    for (int i = 0; i < 4; i++) {
        u16 flags = slot->field_0x28;
        if (flags & 1) {
            if (flags & 4) {
                int v0 = (int)slot->field_0x2A * 60;
                int v1 = (int)slot->field_0x2C * 60;
                int v2 = (int)slot->field_0x2E * 60;
                int changed = 0;
                f32 f = 1.0f;
                if (v0 > v1) {
                    // The bound is re-read inside each branch (retail
                    // keeps it off the pre-branch path).
                    int bound = self->field_0xA8;
                    if (v0 <= bound) {
                        if (v2 != 0 && v0 + v2 > bound) {
                            f = 1.0f - (f32)(v0 + v2 - bound) / (f32)v2;
                        }
                        changed = 1;
                    } else {
                        if (v1 >= bound) {
                            if (v2 != 0 && v1 - v2 < bound) {
                                f = (f32)(v1 - bound) / (f32)v2;
                            }
                            changed = 1;
                        }
                    }
                } else {
                    int bound = self->field_0xA8;
                    if (v0 <= bound && v1 >= bound) {
                        if (v2 != 0) {
                            if (v0 + v2 > bound) {
                                f = 1.0f - (f32)(v0 + v2 - bound) / (f32)v2;
                            } else if (v1 - v2 < bound) {
                                f = (f32)(v1 - bound) / (f32)v2;
                            }
                        }
                        changed = 1;
                    }
                }
                if (changed) {
                    slot->field_0x28 |= 8;
                    slot->field_0x00.x = f32tou32b(slot->field_0x0C.f.r * f);
                    slot->field_0x00.y = f32tou32b(slot->field_0x0C.f.g * f);
                    slot->field_0x00.z = f32tou32b(slot->field_0x0C.f.b * f);
                } else {
                    slot->field_0x28 &= 0xFFF7;
                }
            }
            if (slot->field_0x28 & 2) {
                slot->field_0x18 = *src;
            }
        }
        slot++;
    }
}

// scnLgtRebuildSlotColors (us-804c75fc): rebuild the four CLightEnv slot colors from
// the resource sub-array A. Each layer (bit 1<<layer) accumulates the
// entries whose id bit is clear and whose flags contain the layer bit;
// entries flagged 0x8000/0x4000 pull precomputed rows instead.
void scnLgtRebuildSlotColors(CScnEnvLgtCtrl* self,
                                                   CLightEnv* env) {
    f32 zeroF = 0.0f;
    // Clear both slot-color quads unconditionally (before the count gate).
    self->lgtRows.lgtColors54[0] = zeroF;
    self->lgtRows.lgtColors54[1] = zeroF;
    self->lgtRows.lgtColors54[2] = zeroF;
    self->lgtRows.lgtColors54[3] = zeroF;
    self->lgtRows.lgtColors64[0] = zeroF;
    self->lgtRows.lgtColors64[1] = zeroF;
    self->lgtRows.lgtColors64[2] = zeroF;
    self->lgtRows.lgtColors64[3] = zeroF;
    if (((CScnEnvLgtCtrlCtorCtl*)self->field_0x30)->mCountA == 0) return;
    f32 oneF = 1.0f;
    for (u32 layer = 0; layer < 4; layer++) {
        u32 bit = 1 << layer;
        CScnEnvLgtCtrlLgtItem30* items =
            (CScnEnvLgtCtrlLgtItem30*)(self->field_0x2C +
                                       ((CScnEnvLgtCtrlCtorCtl*)self->field_0x30)
                                           ->mBaseA);
        CScnEnvLgtCtrlLgtAcc acc;
        acc.x = zeroF;
        acc.y = zeroF;
        acc.z = zeroF;
        acc.w = oneF;
        for (u32 j = 0;
             j < ((CScnEnvLgtCtrlCtorCtl*)self->field_0x30)->mCountA; j++) {
            CScnEnvLgtCtrlLgtItem30* item = &items[j];
            int idx = item->id;
            if (self->field_0x28[idx >> 5] & (1 << (idx & 31))) continue;
            u32 flg = item->flags;
            if (!(flg & bit)) continue;
            // Dead mirror quad: retail keeps these stores; only the flagged
            // paths write it, and each branch gets its own stack slot.
            CScnEnvLgtCtrlLgtSum t;
            if (flg & 0x8000) {
                CScnEnvLgtCtrlLgtEntry40* e =
                    &self->field_0x20_ptr[item->field_0x1E];
                acc.w += oneF;
                acc.x += e->mColor.r;
                acc.y += e->mColor.g;
                acc.z += e->mColor.b;
                t.x = e->mColor.r;
                t.y = e->mColor.g;
                t.z = e->mColor.b;
                t.w = oneF;
            } else if (flg & 0x4000) {
                CScnEnvLgtCtrlLgtItem20* row =
                    &((CScnEnvLgtCtrlLgtItem20*)self->field_0x0C)
                         [item->field_0x20];
                f32 sx = row->mColor.r * row->f;
                f32 sy = row->mColor.g * row->f;
                f32 sz = row->mColor.b * row->f;
                acc.w += oneF;
                acc.x += sx;
                acc.y += sy;
                acc.z += sz;
                t.x = sx;
                t.y = sy;
                t.z = sz;
                t.w = oneF;
            } else {
                acc.x += item->x * item->f;
                acc.y += item->y * item->f;
                acc.z += item->z * item->f;
            }
        }
        acc.w = oneF;
        selectLightSlot(env, layer);
        blendSlotAmbient(env, (const ml::CVec3*)&acc);
        resetLightSlotIndex(env);
        if (layer == 1) {
            self->field_0x04 |= 0x200;
            self->lgtRows.lgtPairs54[0] = acc.pairs[0];
            self->lgtRows.lgtPairs54[1] = acc.pairs[1];
        }
        if (layer == 3) {
            self->field_0x04 |= 0x400;
            self->lgtRows.lgtPairs64[0] = acc.pairs[0];
            self->lgtRows.lgtPairs64[1] = acc.pairs[1];
        }
    }
}

// scnLgtApplyAmbColor (us-804c7560): push the default light value to +0xEC (the
// +0x30 pointer is only null-checked; the value itself is the .sdata2
// constant 0.0f) and the 3-word color triple to +0xD0, then
// refresh the four CLightEnv slot fields: each slot field is copied to +0xE4
// and recomputed by scnLgtRecomputeSlotField. The loop walks a byte offset (off)
// against the env base (p); both inductions stay independent so MWCC keeps
// the five nonvolatile registers (savegpr/restgpr 27) like retail.
void CScnEnvLgtCtrl::scnLgtApplyAmbColor(CLightEnv* env,
                   const u32* data) {
    CScnEnvLgtCtrl* self = this;
    if (self->field_0x30 == 0) return;
    self->field_0xEC = 0.0f;
    self->field_0xD0 = data[0];
    self->field_0xD4 = data[1];
    self->field_0xD8 = data[2];
    u8* p = (u8*)env;
    u32 off;
    u8* row;
    u32 i;
    for (i = 0, off = 0; i < 4; i++, off += 4) {
        // Per-iteration row base: the +0x1140/+0x1160 displacements stay
        // folded into the loads like retail.
        row = p + off;
        u32 res;
        self->field_0xE4 = ((CScnEnvLgtCtrlLightEnvView*)row)->mSlotFields[0];
        res = scnLgtRecomputeSlotField(self, ((CScnEnvLgtCtrlLightEnvView*)row)->mSlotPtrs[0], i, 0);
        ((CScnEnvLgtCtrlLightEnvView*)row)->mSlotFields[0] = res;
    }
}

void CScnEnvLgtCtrl::scnLgtRebuildSlots(CLightEnv* env) {
    CScnEnvLgtCtrl* self = this;
    if (self->field_0x30 == 0)
        return;
    scnLgtRebuildSlotColors(self, env);
}

// scnLgtApplyLightCmd (us-804c78d4): apply a light command with an implicit 1.0
// scale (sibling of scnLgtApplyLightCmdScaled without the f1 parameter). Returns 0 when
// the command's light index bit is already set in the +0x28 bit array, or
// when the fallback path's scnLgtFillLightVec4 rejects the control. The +0x8000
// flag path uses the +0x20 0x40-byte entry rows (indexed by the control's
// u16 at +0x1E), scaling their vec3 by the +0xB8 slot factor when the index
// matches the stored +0xBC slot (else by 1.0).
int scnLgtApplyLightCmd(CScnEnvLgtCtrl* self, CLight* view,
                  CScnEnvLgtCtrlLgtCmd* ctl) {
    u16 index = ctl->field_0x00;
    if (self->field_0x28[index >> 5] &
        (1u << (index & 31))) {
        return 0;
    }
    ml::CCol4 out;
    if (ctl->field_0x04 & 0x8000) {
        CScnEnvLgtCtrlLgtEntry40* entry = &self->field_0x20_ptr[ctl->field_0x1E];
        LightCtlSetAttnMode(view, 1);
        if (ctl->field_0x00 == self->lgt2.field_0xBC) {
            ml::CCol4 col;
            ml::CCol3 tmp = entry->mColor * self->lgt2.field_0xB8;
            col.set(tmp.r, tmp.g, tmp.b, 1.0f);
            LightCtlSetColor(view, &col);
        } else {
            ml::CCol4 col;
            col.r = entry->mColor.r;
            col.g = entry->mColor.g;
            col.b = entry->mColor.b;
            col.a = 1.0f;
            LightCtlSetColor(view, &col);
        }
        LightCtlSetDir(view, (const ml::CVec3*)entry->field_0x0C);
        LightCtlSetEnable(view, 1);
        return 1;
    }
    f32 scale;
    if (ctl->field_0x00 == self->lgt2.field_0xBC) {
        scale = self->lgt2.field_0xB8;
    } else {
        scale = 1.0f;
    }
    if (scnLgtFillLightVec4(self, &out, (const CScnEnvLgtCtrlLgtParamEntry*)ctl, scale)) {
        out.a = 1.0f;
        LightCtlSetAttnMode(view, 1);
        LightCtlSetColor(view, &out);
        LightCtlSetDir(view, (const ml::CVec3*)ctl->field_0x30);
        LightCtlSetEnable(view, 1);
        return 1;
    }
    return 0;
}

// scnLgtApplyLightCmdScaled (us-804c7a88): apply a light command. Returns 0 when the
// command's light index bit is already set in the +0x28 bit array, or when
// the fallback path's scnLgtFillLightVec4 rejects the control. The +0x8000 flag
// path uses the +0x20 64-byte entry rows (indexed by the control's u16 at
// +0x1E), scaling their vec3 by f1.
int scnLgtApplyLightCmdScaled(CScnEnvLgtCtrl* self, CLight* view,
                  CScnEnvLgtCtrlLgtCmd* ctl, float f1) {
    u16 index = ctl->field_0x00;
    u32* bits = self->field_0x28;
    if (bits[index >> 5] & (1u << (index & 31))) {
        return 0;
    }
    f32 scale = f1;
    if (index == self->lgt2.field_0xBC) {
        scale = f1 * self->lgt2.field_0xB8;
    }
    ml::CCol4 out;
    if (ctl->field_0x04 & 0x8000) {
        CScnEnvLgtCtrlLgtEntry40* entry =
            &self->field_0x20_ptr[ctl->field_0x1E];
        LightCtlSetAttnMode(view, 3);
        ml::CCol4 col;
        ml::CCol3 tmp = entry->mColor * scale;
        col.set(tmp.r, tmp.g, tmp.b, 1.0f);
        LightCtlSetColor(view, &col);
        LightCtlSetPos(view, (const ml::CVec3*)entry);
        LightCtlInitDistAttn(view, entry->field_0x28, entry->field_0x2C,
                             (GXDistAttnFn)entry->field_0x34);
        LightCtlSetEnable(view, 1);
        return 1;
    }
    if (scnLgtFillLightVec4(self, &out, (const CScnEnvLgtCtrlLgtParamEntry*)ctl, scale)) {
        out.a = 1.0f;
        LightCtlSetAttnMode(view, 3);
        LightCtlSetColor(view, &out);
        LightCtlSetPos(view, (const ml::CVec3*)ctl->field_0x30);
        LightCtlInitDistAttn(view, ctl->field_0x48, ctl->field_0x4C, (GXDistAttnFn)ctl->field_0x44);
        LightCtlSetEnable(view, 1);
        return 1;
    }
    return 0;
}

// scnLgtApplyLightCmdEx (us-804c7c24): apply a light command with an explicit f1
// scale (superset of scnLgtApplyLightCmd: the entry path also pushes the row's
// direction pair via LightCtlInitDistAttn/LightCtlInitSpot, and the fallback pushes
// the control's +0x44/+0x50 block). Returns 0 when the index bit is already
// set or scnLgtFillLightVec4 rejects the control.
int scnLgtApplyLightCmdEx(CScnEnvLgtCtrl* self, CLight* view,
                  CScnEnvLgtCtrlLgtCmd* ctl, float f1) {
    u16 index = ctl->field_0x00;
    u32* bits = self->field_0x28;
    if (bits[index >> 5] & (1u << (index & 31))) {
        return 0;
    }
    f32 scale = f1;
    if (index == self->lgt2.field_0xBC) {
        scale = f1 * self->lgt2.field_0xB8;
    }
    ml::CCol4 out;
    if (ctl->field_0x04 & 0x8000) {
        CScnEnvLgtCtrlLgtEntry40* entry = &self->field_0x20_ptr[ctl->field_0x1E];
        LightCtlSetAttnMode(view, 4);
        ml::CCol4 col;
        ml::CCol3 tmp = entry->mColor * scale;
        col.set(tmp.r, tmp.g, tmp.b, 1.0f);
        LightCtlSetColor(view, &col);
        LightCtlSetPos(view, (const ml::CVec3*)entry);
        LightCtlSetDir(view, (const ml::CVec3*)entry->field_0x0C);
        LightCtlInitDistAttn(view, entry->field_0x28, entry->field_0x2C,
                             (GXDistAttnFn)entry->field_0x34);
        LightCtlInitSpot(view, entry->field_0x30, (_GXSpotFn)entry->field_0x38);
        LightCtlSetEnable(view, 1);
        return 1;
    }
    if (scnLgtFillLightVec4(self, &out, (const CScnEnvLgtCtrlLgtParamEntry*)ctl, scale)) {
        out.a = 1.0f;
        LightCtlSetAttnMode(view, 4);
        LightCtlSetColor(view, &out);
        LightCtlSetPos(view, (const ml::CVec3*)ctl->field_0x30);
        LightCtlSetDir(view, (const ml::CVec3*)&ctl->field_0x44);
        LightCtlInitDistAttn(view, ctl->field_0x54, ctl->field_0x58, (GXDistAttnFn)ctl->field_0x50);
        LightCtlInitSpot(view, ctl->field_0x60, (_GXSpotFn)ctl->field_0x5C);
        LightCtlSetEnable(view, 1);
        return 1;
    }
    return 0;
}

// scnLgtPushSlotLights (us-804c7df8): refresh up to two light-slot entries into
// the CLight array. Each active slot entry either projects its position
// onto the attenuation sphere around the ambient color or pushes the raw
// position; accepted lights record a zero priority and bump the count.
void scnLgtPushSlotLights(
    CScnEnvLgtCtrl* self, CLight* lights, int flag) {
    f32 one = 1.0f;
    f32 zero = 0.0f;
    f32 kAtten = kLgtRankWeight;
    CScnEnvLgtCtrlLgtSlot* slot = &self->field_0x24[(flag != 0) * 2];
    // Address-taken by VEC3Sub below; MWCC keeps the address in a reserved
    // NV register hoisted above the loop.
    nw4r::math::VEC3 diff;
    for (int i = 0; i < 2; i++, slot++) {
        u16 fl = slot->field_0x28;
        if (!(fl & 1)) continue;
        CLight* view = &lights[self->field_0xE4];
        if ((fl & 4) && !(fl & 8)) continue;
        if (fl & 2) {
            // Distance path: attenuate toward the ambient color.
            nw4r::math::VEC3Sub(&diff, (const nw4r::math::VEC3*)&self->mAmbX,
                                (const nw4r::math::VEC3*)&slot->field_0x18);
            f32 d2 = nw4r::math::VEC3Dot(&diff, &diff);
            f32 radius = self->field_0xEC + slot->field_0x24;
            if (radius * radius >= d2) continue;
            LightCtlSetAttnMode(view, 3);
            LightCtlSetPos(view, (const ml::CVec3*)&slot->field_0x18);
            LightCtlInitDistAttn(view, kLgtFogTypeScale, kLgtSpotFalloff, GX_DA_OFF);
            f32 inner = kAtten * radius;
            if (inner * inner < d2) {
                // Project onto the inner sphere.
                f32 dist = nw4r::math::FSqrt(d2);
                f32 t = (radius - dist) / (radius - inner);
                // Intermediate scaled color; retail keeps both store waves.
                ml::CCol3 ofs(slot->field_0x18f.r * t, slot->field_0x18f.g * t,
                              slot->field_0x18f.b * t);
                ml::CCol4 pos(ofs.r, ofs.g, ofs.b, one);
                LightCtlSetColor(view, &pos);
            } else {
                ml::CCol4 pos(slot->field_0x18f.r, slot->field_0x18f.g,
                              slot->field_0x18f.b, one);
                LightCtlSetColor(view, &pos);
            }
        } else {
            // Simple path: push the raw slot position.
            LightCtlSetAttnMode(view, 1);
            LightCtlSetDir(view, (const ml::CVec3*)&slot->field_0x18);
            ml::CCol4 pos(slot->field_0x18f.r, slot->field_0x18f.g,
                          slot->field_0x18f.b, one);
            LightCtlSetColor(view, &pos);
        }
        self->field_0x130[self->field_0xE4] = zero;
        LightCtlSetEnable(view, 1);
        self->field_0xE4++;
    }
}

// scnLgtFillLightVec4 (us-804c80b4): fill a 4-float output from a light entry.
// When the param control's +0x04 bit 0x10000 is clear, scale the control's
// own +0x08 vec3 by f1*+0x14. Otherwise pick the 0x14-byte item row at
// +0x0C + index*0x14; bit 0 of its +0x10 flags rejects the update. When
// +0x04 bit 0x8000 and the item's bit 2 are both set, scale the
// controller's +0x90 vec3 and set bit 0x8000; otherwise scale the item's
// own vec3. The +0x0C output word is the shared .sdata2 constant.
int scnLgtFillLightVec4(CScnEnvLgtCtrl* self, ml::CCol4* out,
                  const CScnEnvLgtCtrlLgtParamEntry* ctl, float f1) {
    if (ctl->field_0x04 & 0x10000) {
        CScnEnvLgtCtrlLgtItem20* item =
            (CScnEnvLgtCtrlLgtItem20*)((u8*)self->field_0x0C +
                                       ctl->field_0x20 * 0x14);
        if (item->field_0x10 & 1) return 0;
        if (self->field_0x04 & 0x8000 && item->field_0x10 & 4) {
            ml::CCol3 tmp = self->mColor90 * (f1 * item->f);
            out->set(tmp.r, tmp.g, tmp.b, 1.0f);
            self->field_0x04 |= 0x8000;
        } else {
            ml::CCol3 tmp = item->mColor * (f1 * item->f);
            out->set(tmp.r, tmp.g, tmp.b, 1.0f);
        }
    } else {
        f32 scale = ctl->field_0x14 * f1;
        // Batch the three products before the stores (retail emits all
        // multiplies together, no store/load interleaving).
        f32 sx = ctl->field_0x08 * scale;
        f32 sy = ctl->field_0x0C * scale;
        f32 sz = ctl->field_0x10 * scale;
        out->r = sx;
        out->g = sy;
        out->b = sz;
    }
    return 1;
}


void scnLgtDispatchFadeEntries(CScnEnvLgtCtrl* self, float f) {
    // Three shared loop locals: p = entry cursor, i = index / cached count /
    // slot index, j = the two unconditional counters, q = third-walk offset.
    // i/j are signed so the gate walk compares with `cmp` (the count compares
    // widen to unsigned because the counts are u32 fields).
    u8* p;
    u8* q;
    int i;
    int j;
    if (self->field_0x30_chk != NULL) {
        // Four control sub-arrays
        // with bit 16 set at +0x04 receives the refresh dispatch. The count
        // is re-read from self+0x30 every iteration (the dispatch call may
        // alias the control blob).
        { u8* p; u32 i;
        for (i = 0,
            p = self->field_0x2C +
                ((CScnEnvLgtCtrlCtorCtl*)self->field_0x30)->mBaseA;
             i < ((CScnEnvLgtCtrlCtorCtl*)self->field_0x30)->mCountA;
             i++, p += 0x30) {
            if (*(u32*)(p + 4) & 0x10000) {
                scnLgtRefreshEntryFade(self, (CScnEnvLgtCtrlFadeEntry*)p);
            }
        }
        }
        { u8* p; u32 i;
        for (i = 0,
            p = self->field_0x2C +
                ((CScnEnvLgtCtrlCtorCtl*)self->field_0x30)->mBaseB;
             i < ((CScnEnvLgtCtrlCtorCtl*)self->field_0x30)->mCountB;
             i++, p += 0x3c) {
            if (*(u32*)(p + 4) & 0x10000) {
                scnLgtRefreshEntryFade(self, (CScnEnvLgtCtrlFadeEntry*)p);
            }
        }
        }
        { u8* p; u32 i;
        for (i = 0,
            p = self->field_0x2C +
                ((CScnEnvLgtCtrlCtorCtl*)self->field_0x30)->mBaseC;
             i < ((CScnEnvLgtCtrlCtorCtl*)self->field_0x30)->mCountC;
             i++, p += 0x50) {
            if (*(u32*)(p + 4) & 0x10000) {
                scnLgtRefreshEntryFade(self, (CScnEnvLgtCtrlFadeEntry*)p);
            }
        }
        }
        { u8* p; u32 i;
        for (i = 0,
            p = self->field_0x2C +
                ((CScnEnvLgtCtrlCtorCtl*)self->field_0x30)->mBaseD;
             i < ((CScnEnvLgtCtrlCtorCtl*)self->field_0x30)->mCountD;
             i++, p += 0x64) {
            if (*(u32*)(p + 4) & 0x10000) {
                scnLgtRefreshEntryFade(self, (CScnEnvLgtCtrlFadeEntry*)p);
            }
        }
        }
    }
    if (self->alt2.field_0x40 != NULL) {
        // Fog-gate entry array: unconditional dispatch per entry; the count
        // is cached in i before the loop.
        j = 0;
        q = self->field_0x2C + self->alt2.field_0x40->mOffset;
        i = self->alt2.field_0x40->mCount;
        for (; j < i; j++, q += 0x3c) {
            scnLgtWalkFogGateEntry(self, q);
        }
    }
    if (self->alt2.field_0x48 != NULL) {
        // Entry refresh over the 0xd8-stride array at +0x14; walked by byte
        // offset (kept in p) against a freshly loaded +0x14 base each call.
        // The slot index comes from +0xBE (+1), kept in i, only when flag
        // bit 0x8 is set.
        i = 0;
        if (self->field_0x04 & 0x8) {
            i = self->lgt2.field_0xBE + 1;
        }
        j = 0;
        p = (u8*)0;
        for (; j < self->alt2.field_0x48->mCount; p += 0xd8, j++) {
            scnLgtEvalSlotFade((u8*)self->field_0x14_ptr + (u32)p,
                          self->field_0xA8, i,
                          self->lgt2.field_0xC0);
        }
    }
    // Advance the fog blend accumulator
    f32 lim = 1.0f;
    f32 c0;
    f32 c4;
    c4 = self->lgt2.field_0xC4;
    c0 = self->lgt2.field_0xC0;
    f32 v = f * c4 + c0;
    self->lgt2.field_0xC0 = v;
    if (v > lim) {
        self->lgt2.field_0xC0 = lim;
    }
    self->field_0x04 |= 0x40;
}

// Work-blob builder (matched, defined below); extern "C" keeps the flat
// retail name on the call-site reloc and -inline noauto keeps the call
// out-of-line (the retail bl must survive).
void scnLgtInitWorkBlob(CScnEnvLgtCtrlWorkBlob* blob, u32 a, u32 b,
                                                    float f, u32 c);
void scnLgtDispatchEntryEvents(CScnEnvLgtCtrlWorkBlob* blob, u8* entry);

// scnLgtStepWorkBlob (us-804c8404): frame-step the env-light controller when
// +0x04 bit 0x80 is set: accumulate the delta into field_0xC8 and clamp it
// to the +0x4C object's +0x08 limit (bit 0x40 selects the limit, otherwise
// the shared .sdata2 constant), build the 0x20-byte work blob, push it to
// the +0x30/+0x20 pair when both exist, then dispatch scnLgtDispatchEntryEvents for
// every entry in the +0x48 control's list (the ctl and the +0x14 base are
// re-loaded per iteration because the dispatch call may alias them).
void CScnEnvLgtCtrl::StepWorkBlob(float f) {
    u32 flags = this->field_0x04;
    if (!(flags & 0x80)) return;
    // reuse the parameter register for the accumulation (retail fadds f1)
    f = this->field_0xC8 + f;
    this->field_0xC8 = f;
    f32 limit = this->alt2.field_0x4C->field_0x08;
    if (limit < f) {
        if (flags & 0x100) {
            this->field_0xC8 = limit;
        } else {
            this->field_0xC8 = 0.0f;
        }
    }
    CScnEnvLgtCtrlWorkBlob blob;
    scnLgtInitWorkBlob(&blob, (u32)this->field_0x2C, (u32)this->alt2.field_0x4C,
                  this->field_0xC8, (u32)this->field_0x0C);
    // The null checks double as argument setup (retail loads field_0x30 /
    // field_0x20 into r4/r5 while testing them, then calls).
    if (this->field_0x30 != 0 && this->field_0x20 != 0) {
        scnLgtPushControlRows(&blob, (CScnEnvLgtCtrlCtorCtl*)this->field_0x30,
                      (u8*)this->field_0x20);
    }
    CScnEnvLgtCtrlLgtCtl* ctl = this->alt2.field_0x48;
    if (ctl != 0 && (ctl->field_0x00 & 0x10)) {
        u32 off;
        u32 i;
        for (i = 0, off = 0; i < this->alt2.field_0x48->mCount;
             off += 0xd8, i++) {
            scnLgtDispatchEntryEvents(&blob, (u8*)&this->field_0x14_ptr[i]);
        }
    }
}

// scnLgtRefreshEntryFade (us-804c8500): per-entry fade refresh dispatched by
// scnLgtDispatchFadeEntries. Phase 1 scans the 0x20-stride rows at self+0x34 starting at
// item->start for the last row whose weight*60 fits under the +0xA8 curve
// bound; the winning row is blended (by the overshoot ratio, when any) into
// the 0x14-stride item row at self+0x0C selected by item->sel20, and the
// row's flash-center fold runs when that row's bit 1 is set and exactly one
// candidate was accepted. Phase 2 (self flags 0x18 + entry flags 0xF00000)
// pulls a precomputed row pair from the table at self+0x50, applies the
// +0xC0 fade factor against another 0x14-stride row picked by item->sel22
// and folds the center triple into the controller's +0x90 vec3.
void scnLgtRefreshEntryFade(CScnEnvLgtCtrl* self,
                                                   CScnEnvLgtCtrlFadeEntry* item) {
    // Phase-1 scan cursors (retail: best r5, prevBest r6, count r7, cur r10).
    CScnEnvLgtCtrlScanRow* best = NULL;
    CScnEnvLgtCtrlScanRow* prevBest = NULL;
    int acc = 0;
    u32 scanOff = item->start * sizeof(CScnEnvLgtCtrlScanRow);
    CScnEnvLgtCtrlScanRow* cur =
        (CScnEnvLgtCtrlScanRow*)((u8*)self->field_0x34_ptr + scanOff);
    for (int i = 0; i < item->count; i++, cur++) {
        // The curve bound is re-read from self every iteration (signed cmp).
        if (cur->weight * 60 > self->field_0xA8) break;
        prevBest = best;
        best = cur;
        acc = i + 1;   // retail keeps the running count tied to the index
    }
    CScnEnvLgtCtrlLgtItem20* dst =
        (CScnEnvLgtCtrlLgtItem20*)((u8*)self->field_0x0C + item->sel20 * 0x14);
    dst->field_0x10 &= ~6u;

    f32 ratio = 0.0f;   // fraction toward the previous candidate
    f32 fadeT = ratio;             // blend weight toward the winning row
    f32 outW;
    // Both triples stay memory-resident like retail (frame spills).
    ml::CCol3 outPos;
    ml::CCol3 center;

    if (best == NULL) {
        // No fitting row: push the entry's own fallback quad.
        outPos.r = item->color[0];
        outPos.g = item->color[1];
        outPos.b = item->color[2];
        outW = item->wPrev;
        if (item->wPrev == 0.0f) {
            dst->field_0x10 |= 1;
        }
    } else if ((int)((best->weight + best->tail) * 60) > self->field_0xA8) {
        // Overshoot: scale by the fraction of the tail window inside the bound.
        ratio = (f32)((int)((best->weight + best->tail) * 60) - self->field_0xA8) /
                (f32)((int)best->tail * 60);
        fadeT = 1.0f - ratio;
        outPos.r = best->x * fadeT;
        outPos.g = best->y * fadeT;
        outPos.b = best->z * fadeT;
        outW = best->f * fadeT;
        if ((dst->field_0x10 & 2) && acc == 1) {
            // Flash-center fold: average the scaled triple, then pull the
            // previous candidate (or the entry's fallback triple) toward it.
            dst->field_0x10 |= 4;
            f32 val = kLgtCurveThird * ((outPos.r + outPos.g) + outPos.b);
            center.b = val;
            center.g = val;
            center.r = val;
            if (prevBest != NULL) {
                center.r = val + prevBest->x * ratio;
                center.g = val + prevBest->y * ratio;
                center.b = val + prevBest->z * ratio;
            } else {
                center.r = val + item->color[0] * ratio;
                center.g = val + item->color[1] * ratio;
                center.b = val + item->color[2] * ratio;
            }
        } else if (prevBest != NULL) {
            outW += prevBest->f * ratio;
            outPos.r += prevBest->x * ratio;
            outPos.g += prevBest->y * ratio;
            outPos.b += prevBest->z * ratio;
        } else {
            outW += item->wPrev * ratio;
            outPos.r += item->color[0] * ratio;
            outPos.g += item->color[1] * ratio;
            outPos.b += item->color[2] * ratio;
        }
    } else {
        // Inside the bound: push the raw winning row.
        outPos.r = best->x;
        outPos.g = best->y;
        outPos.b = best->z;
        outW = best->f;
        if ((dst->field_0x10 & 2) && acc == 1) {
            dst->field_0x10 |= 4;
            f32 val = kLgtCurveThird * ((outPos.r + outPos.g) + outPos.b);
            center.b = val;
            center.g = val;
            center.r = val;
        }
        if (best->flags14 & 1) {
            dst->field_0x10 |= 1;
        }
    }

    // Phase 2: precomputed-row refresh gated on the controller/entry flags
    // (+0x04 bits 0x18 select the feature, bit 8 the immediate mode).
    int mode = 0;
    if ((self->field_0x04 & 0x18) && (item->flags & 0x00F00000) &&
        (self->field_0x04 & 8)) {
        s16 idx = (s16)self->lgt2.field_0xBE;
        if (item->flags & (0x40000000u << idx)) {
            // Count the selected bits above bit 30-idx (the entry word is
            // re-read per iteration like retail).
            u32 cnt = 0;
            for (int j = 0; j < idx; j++) {
                if (item->flags & (0x40000000u >> j)) cnt++;
            }
            f32* tbl = (f32*)((u8*)self->alt2.field_0x50 +
                              ((item->rowBase + cnt * 0x10) << 2));
            f32* rowK = (f32*)((u8*)tbl + acc * 0x10);
            outPos.r = tbl[acc * 4];
            outPos.g = rowK[1];
            outPos.b = rowK[2];
            outW = rowK[3];
            if (ratio != 0.0f) {
                // Blend all four components toward the preceding table row.
                f32* prevRow = (f32*)((u8*)tbl + (acc - 1) * 0x10);
                outPos.r = tbl[(acc - 1) * 4] * ratio + outPos.r * fadeT;
                outPos.g = prevRow[1] * ratio + rowK[1] * fadeT;
                outPos.b = prevRow[2] * ratio + rowK[2] * fadeT;
                outW = prevRow[3] * ratio + rowK[3] * fadeT;
            }
            self->field_0x04 |= 0x10;
            mode = 1;
        }
    }

    // Fade fold: apply the +0xC0 progress against the sel22 row.
    f32 prog = self->lgt2.field_0xC0;
    if (prog < 1.0f) {
        f32 inv = 1.0f - prog;
        outW *= prog;
        outPos.r *= prog;
        outPos.g *= prog;
        outPos.b *= prog;
        CScnEnvLgtCtrlLgtItem20* row22 =
            (CScnEnvLgtCtrlLgtItem20*)((u8*)self->alt14.field_0x18_buf +
                                       item->sel22 * 0x14);
        outPos.r += row22->mColor.r * inv;
        outPos.g += row22->mColor.g * inv;
        outPos.b += row22->mColor.b * inv;
        outW += row22->f * inv;
        if (dst->field_0x10 & 8) {
            // Refresh the flash center: when the controller's reset bit is
            // set the new output seeds it, otherwise the old center decays;
            // either way add the per-channel fade weights scaled by inv.
            if (self->field_0x04 & 8) {
                center.r = outPos.r * prog;
                center.g = outPos.g * prog;
                center.b = outPos.b * prog;
            } else {
                center.r *= prog;
                center.g *= prog;
                center.b *= prog;
            }
            center.r += self->mColor9C.r * inv;
            center.g += self->mColor9C.g * inv;
            center.b += self->mColor9C.b * inv;
        }
    } else {
        if (mode == 0) {
            self->field_0x04 &= ~0x30u;
        }
        if (dst->field_0x10 & 8) {
            self->mColor90 = outPos;
            dst->field_0x10 &= ~0x1Cu;
        }
    }

    dst->mColor = outPos;
    dst->f = outW;
    if (dst->field_0x10 & 8) {
        self->mColor90 = center;
    }
}

// scnLgtBlendRow5 (us-804c8e84): copy the 5-float row selected by (r7, r8) out
// of the light-row array at +0x50 into three outputs (vec3 -> r4, row[3] ->
// r5, row[4] -> r6). Unless the caller's f1 equals the shared .sdata2
// constant, scale the outputs by f2 and blend in the previous row (r8-1)
// scaled by f1 (fmadds).
void scnLgtBlendRow5(CScnEnvLgtCtrl* self, f32* out4, f32* out5, f32* out6,
                   f32 f1, f32 f2, u32 col, u32 rowIdx) {
    f32 v = 0.0f;
    f32* row = self->alt2.field_0x50 + col + rowIdx * 5;
    f32 x = row[0];
    f32 y;
    f32 z;
    z = row[2];
    y = row[1];
    out4[1] = y;
    out4[0] = x;
    out4[2] = z;
    out5[0] = row[3];
    out6[0] = row[4];
    if (v == f1) return;
    // computed before the output rescale so the base/offset math schedules
    // with the first blend block (retail subi/mulli/add right after beqlr)
    f32* prev = self->alt2.field_0x50 + col + (rowIdx - 1) * 5;
    out5[0] *= f2;
    out6[0] *= f2;
    out4[0] *= f2;
    out4[1] *= f2;
    out4[2] *= f2;
    out4[0] += prev[0] * f1;
    out4[1] += prev[1] * f1;
    out4[2] += prev[2] * f1;
    out5[0] += prev[3] * f1;
    out6[0] += prev[4] * f1;
}

// scnLgtWalkFogGateEntry (us-804c8ab0): blend one fog-gate entry into its
// +0x10 fog row. The entry's keyframes (self+0x44) are walked up to the +0xA8
// bound; the newest active key fades in over fade*60 frames from the previous
// key (or the entry's own defaults). Flag bit 3 then pulls the per-slot row
// out of the +0x50 table (scnLgtBlendRow5), and a +0xC0 weight below 1.0
// mixes in the saved +0x1C row.
void scnLgtWalkFogGateEntry(CScnEnvLgtCtrl* ctrl, void* entry) {
    CScnEnvLgtCtrlFogEnt* ent = (CScnEnvLgtCtrlFogEnt*)entry;
    u32 row = 0;
    CScnEnvLgtCtrlFogKey* cur = NULL;
    CScnEnvLgtCtrlFogKey* prev = NULL;
    CScnEnvLgtCtrlFogKey* key = &ctrl->alt2.field_0x44[ent->keyStart];
    int count = ent->keyCount;
    int i;
    for (i = 0; i < count; i++, key++) {
        if (key->time * 60 > ctrl->field_0xA8) {
            break;
        }
        prev = cur;
        cur = key;
        row = i + 1;
    }
    CScnEnvLgtCtrlRow1C* dst = &ctrl->rows10[ent->idxSrc];
    f32 t = 0.0f;
    f32 u = t;
    ml::CCol3 color;
    f32 start;
    f32 end;
    if (cur != NULL) {
        int fade = cur->fade;
        int fadeEnd = (cur->time + fade) * 60;
        if (fadeEnd > ctrl->field_0xA8) {
            t = (f32)(fadeEnd - ctrl->field_0xA8) / (f32)(fade * 60);
            u = 1.0f - t;
            color.set(cur->color.r, cur->color.g, cur->color.b);
            start = cur->start * u;
            end = cur->end * u;
            color.b *= u;
            color.r *= u;
            color.g *= u;
            if (prev != NULL) {
                color.r += prev->color.r * t;
                color.g += prev->color.g * t;
                color.b += prev->color.b * t;
                start += prev->start * t;
                end += prev->end * t;
            } else {
                f32 r = color.r + ent->color.r * t;
                f32 g = color.g + ent->color.g * t;
                f32 b = color.b + ent->color.b * t;
                f32 s = start + ent->start * t;
                f32 e = end + ent->end * t;
                color.set(r, g, b);
                start = s;
                end = e;
            }
        } else {
            color.set(cur->color.r, cur->color.g, cur->color.b);
            start = cur->start;
            end = cur->end;
        }
    } else {
        f32 e = ent->end;
        f32 s = ent->start;
        f32 r = ent->color.r;
        f32 g = ent->color.g;
        f32 b = ent->color.b;
        color.set(r, g, b);
        start = s;
        end = e;
    }
    u32 flags = ctrl->field_0x04;
    if ((flags & 0x28) && (ent->flags & 0x1E)) {
        int slot;
        int blended = 0;
        if (flags & 8) {
            slot = ctrl->lgt2.field_0xBE;
            if (ent->flags & (2 << slot)) {
                int n = 0;
                // Column = number of enabled slots below this one. Retail
                // reloads the flags word through the raw entry pointer on
                // every pass and keeps the redundant slot == k exit.
                for (int k = 0; k < slot; k++) {
                    if (slot == k) {
                        break;
                    }
                    if (((CScnEnvLgtCtrlFogEnt*)entry)->flags & (2 << k)) {
                        n++;
                    }
                }
                scnLgtBlendRow5(ctrl, &color.r, &start, &end, t, u,
                                ent->colBase + n * 20, row);
                ctrl->field_0x04 |= 0x20;
                blended = 1;
            }
        }
        f32 w = ctrl->lgt2.field_0xC0;
        if (w >= 1.0f) {
            if (!blended) {
                ctrl->field_0x04 &= ~0x20;
            }
        } else {
            f32 rem = 1.0f - w;
            CScnEnvLgtCtrlRow1C* old = &ctrl->rows1C[ent->idxDst];
            color.r *= w;
            color.g *= w;
            color.b *= w;
            start *= w;
            end *= w;
            ml::CCol3 tmp = old->mColor * rem;
            color.r += tmp.r;
            color.g += tmp.g;
            color.b += tmp.b;
            start += rem * old->field_0x0C;
            end += rem * old->field_0x10;
        }
    }
    dst->mColor = color;
    dst->field_0x0C = start;
    dst->field_0x10 = end;
}

bool CScnEnvLgtCtrl::scnLgtReadLightDataWords(CScnEnvLgtCtrlLgtData* out) {
    if (this->field_0x04 & 0x200) {
        const CScnEnvLgtCtrlLgtData* src =
            (const CScnEnvLgtCtrlLgtData*)this->lgtRows.lgtWords54;
        u32 vC;
        u32 v8;
        u32 v4;
        u32 v0;
        v0 = src->field_0x00;
        v4 = src->field_0x04;
        v8 = src->field_0x08;
        vC = src->field_0x0C;
        out->field_0x0C = vC;
        out->field_0x04 = v4;
        out->field_0x08 = v8;
        out->field_0x00 = v0;
        return true;
    }
    return false;
}

bool CScnEnvLgtCtrl::scnLgtReadLightDataRaw(void* out) {
    CScnEnvLgtCtrlLgtData* dst = (CScnEnvLgtCtrlLgtData*)out;
    if (this->field_0x04 & 0x400) {
        const CScnEnvLgtCtrlLgtData* src = (const CScnEnvLgtCtrlLgtData*)this->lgtRows.lgtWords64;
        u32 vC;
        u32 v8;
        u32 v4;
        u32 v0;
        v0 = src->field_0x00;
        v4 = src->field_0x04;
        v8 = src->field_0x08;
        vC = src->field_0x0C;
        dst->field_0x0C = vC;
        dst->field_0x04 = v4;
        dst->field_0x08 = v8;
        dst->field_0x00 = v0;
        return true;
    }
    return false;
}

// Push the light view's ambient color triple into CScnEnvLgtData::mAmbColorBase.
// Outermost flag (mFlags bit 0) picks between the view's +0x64 triple (bit 0x400)
// and its +0x54 triple (bit 0x200); each path early-returns when its bit is clear.
void CScnEnvLgtCtrl::scnLgtCopyAmbBase(CScnEnvLgtData* data) {
    CScnEnvLgtCtrl* view = this;
    if (data->mFlags & 1) {
        if (view->field_0x04 & 0x400) {
            data->mAmbColorBase[0] = view->lgtRows.lgtColors64[0];
            data->mAmbColorBase[1] = view->lgtRows.lgtColors64[1];
            data->mAmbColorBase[2] = view->lgtRows.lgtColors64[2];
        }
    } else if (view->field_0x04 & 0x200) {
        data->mAmbColorBase[0] = view->lgtRows.lgtColors54[0];
        data->mAmbColorBase[1] = view->lgtRows.lgtColors54[1];
        data->mAmbColorBase[2] = view->lgtRows.lgtColors54[2];
    }
}

// scnLgtRefreshSlot (us-804c93c8): refresh the current light slot. When
// self->field_0xAC (the light-count cap) does not exceed the new index r6,
// return the stored +0xE4 slot field unchanged. Otherwise record the index,
// the r5 color triple and f1, then (when the +0x484 bit-0 path is selected
// and the +0x30 control exists) optionally refresh the control via
// scnLgtPushSlotLights and recompute the slot field via scnLgtRecomputeSlotField; the
// +0x8000 flag is set around the recompute on the bit-0-clear path. The
// return value is the recomputed slot field, or the original r6 when no
// recompute ran.
u32 CScnEnvLgtCtrl::scnLgtRefreshSlot(CScnEnvLgtCtrlLgtEnv484* env,
                  const u32* color, u32 index, float f1) {
    CScnEnvLgtCtrl* self = this;
    if (self->field_0xAC <= (s32)index) {
        return self->field_0xE4;
    }
    u32 ret = index;
    self->field_0xEC = f1;
    self->field_0xE4 = index;
    self->field_0xD0 = color[0];
    self->field_0xD4 = color[1];
    self->field_0xD8 = color[2];
    if (env->field_0x484 & 1) {
        if (self->field_0x30 != 0) {
            if (self->field_0x04 & 0x1000) {
                scnLgtPushSlotLights(self, (CLight*)env, 1);
            }
            ret = scnLgtRecomputeSlotField(
                self, &(&env->mSlot0)[self->field_0xE4], 3, 1);
        }
    } else {
        if (self->field_0x30 != 0) {
            if (self->field_0x04 & 0x800) {
                scnLgtPushSlotLights(self, (CLight*)env, 0);
            }
            self->field_0x04 |= 0x8000;
            ret = scnLgtRecomputeSlotField(
                self, &(&env->mSlot0)[self->field_0xE4], 0, 1);
            self->field_0x04 &= ~0x8000;
        }
    }
    return ret;
}


// scnLgtPushFogView0 (us-804c94dc): push fog view 0 into the scene root's fog
// slot 0. Gated by the +0x40 fog-enable object's bit 0; the FogData fields
// (type/color/start/end) come from mFog view 0 (+0xF8/+0xF0/+0x100/+0x108).
void CScnEnvLgtCtrl::scnLgtPushFogView0(nw4r::g3d::ScnRoot* root) {
    CScnEnvLgtCtrl* self = this;
    CScnEnvLgtCtrlFogGate* gate = self->alt2.field_0x40;
    if (gate != NULL && (gate->mFlags & 1)) {
        nw4r::g3d::Fog fog = root->GetFog(0);
        u32 fogType = self->mFog.mType[0];
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8056EC00, 0x41, lbl_eu_8056EBE0);
        }
        if (fog.ptr() != NULL) {
            fog.ptr()->type = (GXFogType)fogType;
        }
        union { u32 u; GXColor c; } cv;
        cv.u = self->mFog.mColor[0];
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8056EC60, 0x63, lbl_eu_8056EC40);
        }
        if (fog.ptr() != NULL) {
            fog.ptr()->color = cv.c;
        }
        f32 start;
        f32 end;
        end = self->mFog.mEnd[0];
        start = self->mFog.mStart[0];
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8056EC30, 0x4b, lbl_eu_8056EC10);
        }
        if (fog.ptr() != NULL) {
            fog.ptr()->startz = start;
            fog.ptr()->endz = end;
        }
        nw4r::g3d::G3DState::SetFog(fog, 0);
    }
}

// scnLgtPushFogView1 (us-804c9630): mirror of scnLgtPushFogView0 pushing fog view 1
// (+0xF4/+0xFC/+0x104/+0x10C).
void CScnEnvLgtCtrl::scnLgtPushFogView1(nw4r::g3d::ScnRoot* root) {
    CScnEnvLgtCtrl* self = this;
    CScnEnvLgtCtrlFogGate* gate = self->alt2.field_0x40;
    if (gate != NULL && (gate->mFlags & 1)) {
        nw4r::g3d::Fog fog = root->GetFog(0);
        u32 fogType = self->mFog.mType[1];
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8056EC00, 0x41, lbl_eu_8056EBE0);
        }
        if (fog.ptr() != NULL) {
            fog.ptr()->type = (GXFogType)fogType;
        }
        union { u32 u; GXColor c; } cv;
        cv.u = self->mFog.mColor[1];
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8056EC60, 0x63, lbl_eu_8056EC40);
        }
        if (fog.ptr() != NULL) {
            fog.ptr()->color = cv.c;
        }
        f32 start;
        f32 end;
        end = self->mFog.mEnd[1];
        start = self->mFog.mStart[1];
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8056EC30, 0x4b, lbl_eu_8056EC10);
        }
        if (fog.ptr() != NULL) {
            fog.ptr()->startz = start;
            fog.ptr()->endz = end;
        }
        nw4r::g3d::G3DState::SetFog(fog, 0);
    }
}

// Byte -> float through the 0x43300000 double temp (retail subtracts the
// shared 2^52 constant kFogByteToF64Magic).
static inline f32 byteToF_b040(u8 v) {
    union { u32 w[2]; double d; } c;
    c.w[0] = 0x43300000u;
    c.w[1] = (u32)v;
    return (f32)(c.d - kFogByteToF64Magic);
}

// scnLgtPushFogSlot0 (us-804c9784): push this controller's fog state into the
// scene root's fog slot 0 when the +0x40 gate permits it. The fog type word
// (view 0/1 of mFog.mType) is selected by the sign of f; the color bytes at
// mFog.mColor are converted from bytes and blended between view 0 and view 1
// by t = 1.0 - f, clamped to the shared ceiling; start/end get the same
// blend from mFog.mStart/mEnd. The fog slot is asserted free (Panic when a
// fog already exists) before every store.
void CScnEnvLgtCtrl::scnLgtPushFogSlot0(nw4r::g3d::ScnRoot* root,
                              float f) {
    CScnEnvLgtCtrl* self = this;
    // Byte -> float conversion temps: two shared 0x43300000 doubles
    // (retail sp+0x18 / sp+0x20); declared up front so MWCC hoists their
    // init into the prologue like retail.
    union { u32 w[2]; double d; } ta, tb;
    ta.w[0] = 0x43300000u;
    tb.w[0] = 0x43300000u;
    // Nested guards so both checks fall through to the call (retail emits
    // exactly two beq's and no join branch).
    CScnEnvLgtCtrlFogGate* gate = self->alt2.field_0x40;
    if (gate != NULL && (gate->mFlags & 1)) {
        nw4r::g3d::Fog fog = root->GetFog(0);
        // View select: explicit lt||eq comes closest to retail's single
        // fcmpo + cror eq,lt,eq shape.
        u32 type;
        if (f < 0.0f || f == 0.0f) {
            type = self->mFog.mType[1];
        } else {
            type = self->mFog.mType[0];
        }
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8056EC00, 0x41, lbl_eu_8056EBE0);
        }
        if (fog.ptr() != NULL) {
            fog.ptr()->type = (GXFogType)type;
        }
        f32 t = 1.0f - f;
        // Color bytes: each channel blends the two views' bytes (view-0
        // weighted by f, view-1 by t), then clamps to the shared ceiling.
        u8* cb = (u8*)self->mFog.mColor;
        tb.w[1] = cb[4];
        ta.w[1] = cb[0];
        f32 r = (f32)(tb.d - kFogByteToF64Magic) * t +
                (f32)(ta.d - kFogByteToF64Magic) * f;
        tb.w[1] = cb[5];
        ta.w[1] = cb[1];
        f32 g = (f32)(tb.d - kFogByteToF64Magic) * t +
                (f32)(ta.d - kFogByteToF64Magic) * f;
        tb.w[1] = cb[6];
        ta.w[1] = cb[2];
        f32 b = (f32)(tb.d - kFogByteToF64Magic) * t +
                (f32)(ta.d - kFogByteToF64Magic) * f;
        if (r > kLgtByteScale) r = kLgtByteScale;
        if (g > kLgtByteScale) g = kLgtByteScale;
        if (b > kLgtByteScale) b = kLgtByteScale;
        // Retail builds the full GXColor on the stack from a seeded template
        // word (alpha comes along in the struct copy).
        union { u32 u; GXColor c; } cv;
        cv.u = kLgtColorAlphaSeed;
        cv.c.r = (u8)r;
        cv.c.g = (u8)g;
        cv.c.b = (u8)b;
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8056EC60, 0x63, lbl_eu_8056EC40);
        }
        if (fog.ptr() != NULL) {
            fog.ptr()->color = cv.c;
        }
        // Near/far blend across the two views.
        f32 fa = self->mFog.mStart[0] * f + self->mFog.mStart[1] * t;
        f32 fb = self->mFog.mEnd[0] * f + self->mFog.mEnd[1] * t;
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8056EC30, 0x4b, lbl_eu_8056EC10);
        }
        if (fog.ptr() != NULL) {
            fog.ptr()->startz = fa;
            fog.ptr()->endz = fb;
        }
        nw4r::g3d::G3DState::SetFog(fog, 0);
    }
}

// scnLgtBindType1Entry (us-804c9a34): when the light-count control at +0x48 exists
// and +0x04 bit 0 is set, scan the 0xd8-byte entry array at +0x14 for the
// first entry whose u16 type word is 1, hand it to scnLgtFillTargetBack and toggle
// arg +0x08 bit 1 on the result; return 1 on a hit, 0 otherwise. The loop
// keeps the byte-offset (off) and index (i) double induction so MWCC emits
// the add-for-the-type-check / mulli-for-the-call pair like retail.
int CScnEnvLgtCtrl::scnLgtBindType1Entry(CScnEnvLgtCtrlLgtTarget* arg,
                              int row) {
    CScnEnvLgtCtrlLgtCtl* ctl = this->alt2.field_0x48;
    if (ctl != 0 && (this->field_0x04 & 1)) {
        u32 off = 0;
        u32 count = ctl->mCount;
        u32 i = 0;
        for (; i < count; off += 0xd8, i++) {
            if (*(u16*)((u8*)this->field_0x14_ptr + i * 0xd8 + 2) == 1) {
                // Forward the caller's row value (retail leaves r5 undefined
                // at this call - both sides treat it as don't-care).
                if (scnLgtFillTargetBack((u8*)this->field_0x14_ptr + i * 0xd8, arg, row)) {
                    arg->field_0x08 |= 2;
                } else {
                    arg->field_0x08 &= ~2u;
                }
                return 1;
            }
        }
    }
    return 0;
}

// scnLgtBindType2Entry (us-804c9aec): twin of scnLgtBindType1Entry with +0x04 bit 1 as
// the guard, u16 type word 2 as the selector, scnLgtFillTargetFront as the dispatch
// and arg +0x64 bit 0 toggled on the result.
int CScnEnvLgtCtrl::scnLgtBindType2Entry(CScnEnvLgtCtrlLgtTarget* arg,
                              int row) {
    CScnEnvLgtCtrlLgtCtl* ctl = this->alt2.field_0x48;
    if (ctl != 0 && (this->field_0x04 & 2)) {
        u32 off = 0;
        u32 count = ctl->mCount;
        u32 i = 0;
        for (; i < count; off += 0xd8, i++) {
            if (*(u16*)((u8*)this->field_0x14_ptr + i * 0xd8 + 2) == 2) {
                // See scnLgtBindType1Entry: forward the caller's row value.
                if (scnLgtFillTargetFront((u8*)this->field_0x14_ptr + i * 0xd8, arg, row)) {
                    arg->field_0x64b |= 1;
                } else {
                    arg->field_0x64b &= ~1;
                }
                return 1;
            }
        }
    }
    return 0;
}

// scnLgtBindType3Entry (us-804c9ba4): twin of scnLgtBindType1Entry with +0x04 bit 2 as
// the guard, u16 type word 3 as the selector, scnLgtFillTargetFront as the dispatch
// and arg +0x50 bit 1 toggled on the result.
int CScnEnvLgtCtrl::scnLgtBindType3Entry(CScnEnvLgtCtrlLgtTarget* arg,
                              int row) {
    CScnEnvLgtCtrlLgtCtl* ctl = this->alt2.field_0x48;
    if (ctl != 0 && (this->field_0x04 & 4)) {
        u32 off = 0;
        u32 count = ctl->mCount;
        u32 i = 0;
        for (; i < count; off += 0xd8, i++) {
            if (*(u16*)((u8*)this->field_0x14_ptr + i * 0xd8 + 2) == 3) {
                // See scnLgtBindType1Entry: forward the caller's row value.
                if (scnLgtFillTargetFront((u8*)this->field_0x14_ptr + i * 0xd8, arg, row)) {
                    arg->field_0x50 |= 2;
                } else {
                    arg->field_0x50 &= ~2u;
                }
                return 1;
            }
        }
    }
    return 0;
}

// scnLgtSetFlashSlot (us-804c9c5c): toggle the +0x04 bit-0x8 light-control flag
// (set when r4 != 0, clear otherwise) and update the s16 slot index at
// +0xBE (clamped to 1 when r4 != 0). Both paths run a light refresh through
// scnLgtRefreshLightRows when +0x04 bit 0x40 is set - the bit-0x8-set path only when
// the stored +0xBE index differs from the new one - and otherwise reset the
// +0xC0 color to the shared .sdata2 constant. Then the +0xC0/+0xC4 color
// pair is derived from f1 (B014/f1, or both set to B014 when f1 equals the
// 1.0 constant).
void scnLgtRefreshLightRows(CScnEnvLgtCtrl* self);

void CScnEnvLgtCtrl::scnLgtSetFlashSlot(int enable, int slot, float f1) {
    CScnEnvLgtCtrl* self = this;
    if (enable != 0) {
        if (slot >= 2) slot = 1;
        u32 flags = self->field_0x04;
        if (flags & 0x40) {
            if (flags & 0x8) {
                if (slot != self->lgt2.field_0xBE) {
                    scnLgtRefreshLightRows(self);
                }
            } else {
                scnLgtRefreshLightRows(self);
            }
        } else {
            self->lgt2.field_0xC0 = 1.0f;
        }
        self->lgt2.field_0xBE = slot;
        self->field_0x04 |= 0x8;
    } else {
        u32 flags = self->field_0x04;
        if (flags & 0x40) {
            if (flags & 0x8) {
                scnLgtRefreshLightRows(self);
            }
        } else {
            self->lgt2.field_0xC0 = 1.0f;
        }
        self->field_0x04 &= ~0x8;
    }
    f32 z = 0.0f;
    if (f1 != z) {
        self->lgt2.field_0xC4 = 1.0f / f1;
    } else {
        f32 v = 1.0f;
        self->lgt2.field_0xC0 = v;
        self->lgt2.field_0xC4 = v;
    }
}


// Set/clear one bit in the +0x28 bit array. bit is validated < 0x140 (320 bits);
// `clear` non-zero clears the bit (andc), zero sets it (or).
void CScnEnvLgtCtrl::scnLgtSetLightBit(int bit, int clear) {
    CScnEnvLgtCtrl* self = this;
    u32* arr = self->field_0x28;
    if (arr == 0) return;
    if (bit >= 0x140) return;
    if (clear != 0) {
        arr[bit >> 5] &= ~(1u << (bit & 31));
    } else {
        arr[bit >> 5] |= (1u << (bit & 31));
    }
}

// scnLgtStartFlash (us-804c9dc8): update the light-flash state. With +0x04 bit
// 0x4000 set, re-dispatch the stored s16 slot index through the controller
// vtable slot 0x70; then clear +0x04 bits 0xC000 and, unless f1 exceeds the
// shared .sdata2 bound, dispatch v26(r4, r5) and reset +0xBC to -1.
// Otherwise store the new slot index, dispatch v26((s16)r4, 1), reset the
// +0xB0/+0xB4/+0xB8 timers and record the direction bit (0x2000 when
// r5 != 0, else 0x4000).
void CScnEnvLgtCtrl::scnLgtStartFlash(int slot, int dir, float f1) {
    CScnEnvLgtCtrl* self = this;
    if (self->field_0x04 & 0x4000) {
        self->scnLgtSetLightBit(self->field_0xBC, 0);
    }
    f32 v = 0.0f;
    self->field_0x04 &= ~0x6000;
    if (f1 <= v) {
        self->scnLgtSetLightBit(slot, dir);
        self->field_0xBC = -1;
    } else {
        self->field_0xBC = slot;
        self->scnLgtSetLightBit((s16)slot, 1);
        f32 w = 0.0f;
        self->field_0xB0 = w;
        self->field_0xB4 = f1;
        self->field_0xB8 = w;
        if (dir != 0) {
            self->field_0x04 |= 0x2000;
        } else {
            self->field_0x04 |= 0x4000;
        }
    }
}


void CScnEnvLgtCtrl::scnLgtGetFogCount(u32* out, int flag) {
    CScnEnvLgtCtrl* self = this;
    CScnEnvLgtCtrlFogGate* gate = self->alt2.field_0x40;
    if (gate == nullptr) return;
    if (!(gate->mFlags & 1)) return;
    *out = gate->mFogCount;
}

// scnLgtSetSlotBits (us-804c9efc): set/clear one of two light-control flag bits
// on the controller (0x1000 when r5 != 0, else 0x800); r4 selects set vs
// clear. No-op while the light-slot array at +0x24 is not yet allocated.
void CScnEnvLgtCtrl::scnLgtSetSlotBits(int set, int bit) {
    CScnEnvLgtCtrl* self = this;
    if (self->field_0x24 == 0) return;
    if (bit != 0) {
        if (set != 0)
            self->field_0x04 |= 0x1000;
        else
            self->field_0x04 &= ~0x1000;
    } else {
        if (set != 0)
            self->field_0x04 |= 0x800;
        else
            self->field_0x04 &= ~0x800;
    }
}

// scnLgtWriteSlotVecs (us-804c9f60): write two vec3s (r7 -> +0x00, r6 -> +0x18)
// into the selected light slot (same index math as scnLgtClearSlotEn) and poke
// the slot's +0x28 flags: set bit 0, clear bit 1. The member accesses are
// written as self->field_0x24[r5] each time: the stores through the slot
// alias the field, so MWCC reloads the base after each (as retail does).
void CScnEnvLgtCtrl::scnLgtWriteSlotVecs(int unit, int sub,
                   const CScnEnvLgtCtrlLgtVec3* pos,
                   const CScnEnvLgtCtrlLgtVec3* base) {
    CScnEnvLgtCtrl* self = this;
    if (self->field_0x24 == 0) return;
    if (sub > 1) sub = 0;
    sub += ((-unit | unit) >> 31) & 2;
    self->field_0x24[sub].field_0x00 = *base;
    self->field_0x24[sub].field_0x18 = *pos;
    self->field_0x24[sub].field_0x28 |= 0x1;
    self->field_0x24[sub].field_0x28 &= ~0x2;
}

// scnLgtWriteSlotScale (us-804c9ff8): same slot-index math as scnLgtWriteSlotVecs with a
// third flavor: the r6 vec3 is copied to both +0x00 and +0x0C, the +0x18
// triple is filled with the shared .sdata2 float's bit pattern, the +0x24
// word receives f1 and the +0x28 flags get bits 0 and 1 set. Each
// float->u32 bit copy goes through its own stack temp, so MWCC emits the
// retail lfs/stfs-to-stack/lwz roundtrip per element.
void CScnEnvLgtCtrl::scnLgtWriteSlotScale(int unit, int sub,
                   const CScnEnvLgtCtrlLgtVec3* base, float f1) {
    CScnEnvLgtCtrl* self = this;
    if (self->field_0x24 == 0) return;
    if (sub > 1) sub = 0;
    f32 v = 0.0f;
    sub += ((-unit | unit) >> 31) & 2;
    // explicit base refetch per member block: the stores through the slot
    // alias field_0x24, so retail reloads and re-adds the stride each time
    CScnEnvLgtCtrlLgtSlot* slot = &self->field_0x24[sub];
    slot->field_0x00 = *base;
    slot = &self->field_0x24[sub];
    slot->field_0x0C.w = *base;
    slot = &self->field_0x24[sub];
    // Each bit-cast uses its own float local so MWCC gives it a dedicated
    // stack temp (retail: x->sp+0x8, y->sp+0xc, z->sp+0x10).
    f32 tz = v;
    f32 ty = v;
    f32 tx = v;
    // Aggregate float triple: natural layout pins the roundtrip temps to
    // sp+0x8/0xc/0x10 like retail. Reference helper avoids per-call copies.
    CScnEnvLgtCtrlLgtSum t;
    t.x = v;
    t.y = v;
    t.z = v;
    slot->field_0x18.x = *(u32*)&t.x;
    slot->field_0x18.y = *(u32*)&t.y;
    slot->field_0x18.z = *(u32*)&t.z;
    slot = &self->field_0x24[sub];
    slot->field_0x24 = f1;
    slot = &self->field_0x24[sub];
    slot->field_0x28 |= 0x1;
    slot = &self->field_0x24[sub];
    slot->field_0x28 |= 0x2;
}

// Clear bit 0 of a light slot's +0x28 flags. Slot index: r5 clamped to 0..1,
// plus 2 when r4 is non-zero (the (r4 | -r4) >> 31 idiom yields -1 iff r4 != 0).
void CScnEnvLgtCtrl::scnLgtClearSlotEn(int unit, int sub) {
    CScnEnvLgtCtrl* self = this;
    CScnEnvLgtCtrlLgtSlot* slot = self->field_0x24;
    if (slot == 0) return;
    if (sub > 1) sub = 0;
    sub += ((-unit | unit) >> 31) & 2;
    slot[sub].field_0x28 &= 0xFFFE;
}

// Set bit 2 of a light slot's +0x28 flags and write the three u16 params at
// +0x2A..+0x2E (curve values: base + idx*60, base + idx*60, and a raw u16).
void CScnEnvLgtCtrl::scnLgtSetSlotCurve(int unit, int sub, int base0, int idx0, int base1, int idx1, int raw) {
    CScnEnvLgtCtrl* self = this;
    CScnEnvLgtCtrlLgtSlot* slot = self->field_0x24;
    if (slot == 0) return;
    if (sub > 1) sub = 0;
    sub += ((-unit | unit) >> 31) & 2;
    CScnEnvLgtCtrlLgtSlot* s = &slot[sub];
    s->field_0x28 |= 0x4;
    s->field_0x2A = (u16)(idx0 + base0 * 0x3C);
    s->field_0x2C = (u16)(idx1 + base1 * 0x3C);
    s->field_0x2E = (u16)raw;
}

// Clear bit 2 of a light slot's +0x28 flags (same slot-index math as scnLgtClearSlotEn).
void CScnEnvLgtCtrl::scnLgtClrSlotCurve(int unit, int sub) {
    CScnEnvLgtCtrl* self = this;
    CScnEnvLgtCtrlLgtSlot* slot = self->field_0x24;
    if (slot == 0) return;
    if (sub > 1) sub = 0;
    sub += ((-unit | unit) >> 31) & 2;
    slot[sub].field_0x28 &= 0xFFFB;
}

// scnLgtToggleItemBit (us-804ca1b0): walk the 0x3C-stride parameter array at
// field_0x2C + mOffset for the first entry with bit 15 set; poke bit 1 of
// the item row (0x14-stride from +0x0C) selected by the entry's u16 index:
// set when r4 != 0, clear otherwise. The two loops are duplicated in the
// source so MWCC emits the two identical retail walk bodies (the branch on
// r4 happens before either walk's setup).
void CScnEnvLgtCtrl::scnLgtToggleItemBit(int set) {
    CScnEnvLgtCtrl* self = this;
    CScnEnvLgtCtrlLgtParamCtl* ctl = self->field_0x30;
    if (ctl == 0) return;
    if (set != 0) {
        u32 off = ctl->mOffset;
        CScnEnvLgtCtrlLgtParamEntry* p =
            (CScnEnvLgtCtrlLgtParamEntry*)(self->field_0x2C + off);
        u32 count = ctl->mCount;
        for (u32 i = 0; i < count; i++, p++) {
            if (p->field_0x04 & 0x10000) {
                u32 idx = p->field_0x20;
                CScnEnvLgtCtrlLgtItem20* item =
                    (CScnEnvLgtCtrlLgtItem20*)((u8*)self->field_0x0C +
                                               idx * 0x14);
                item->field_0x10 |= 2;
                return;
            }
        }
    } else {
        u32 off = ctl->mOffset;
        CScnEnvLgtCtrlLgtParamEntry* p =
            (CScnEnvLgtCtrlLgtParamEntry*)(self->field_0x2C + off);
        u32 count = ctl->mCount;
        for (u32 i = 0; i < count; i++, p++) {
            if (p->field_0x04 & 0x10000) {
                u32 idx = p->field_0x20;
                CScnEnvLgtCtrlLgtItem20* item =
                    (CScnEnvLgtCtrlLgtItem20*)((u8*)self->field_0x0C +
                                               idx * 0x14);
                item->field_0x10 &= ~2u;
                return;
            }
        }
    }
}

// Flat retail name; defined later in this TU (row refresh per 0xD8 entry).
void scnLgtCopyPrevRows(CScnEnvLgtCtrl* self);

// scnLgtRefreshLightRows (us-804ca26c): per-frame light-row refresh. Walks the four
// control sub-arrays (strides 0x30/0x3C/0x50/0x64): entries whose flags have
// any of bits 10-13 set copy their indexed 0x14-byte source row
// (self+0x0C array) into the destination row (self+0x18 array), and when the
// copied row's flag word has bit 30 set the +0x90 color triple rotates into
// +0x9C. Then walks the fog-gate's entry list (+0x3C stride, bits 27-30)
// copying 0x1C rows between the self+0x10 / self+0x1C arrays, and finally
// calls scnLgtCopyPrevRows on every 0xD8 entry of the +0x14 array before storing
// the shared constant into +0xC0.
void scnLgtRefreshLightRows(CScnEnvLgtCtrl* self) {
    // Field accesses go through self (retail colors self r31 and reloads
    // each field instead of caching the view pointer).
#define LGT_VIEW ((CScnEnvLgtCtrlRowsView volatile*)self)
    CScnEnvLgtCtrlCtorCtl* ctl = LGT_VIEW->ctl30;
    if (ctl != NULL) {
        // Passes A-D over the four control sub-arrays; the counts are
        // re-read through self each iteration (retail reloads the +0x30
        // handle every loop test).
        CScnEnvLgtCtrlWorkEnt30* eA =
            (CScnEnvLgtCtrlWorkEnt30*)(LGT_VIEW->base2C + ctl->mBaseA);
        for (u32 i = 0; i < LGT_VIEW->ctl30->mCountA; i++, eA++) {
            if (eA->flags & 0x003C0000) {
                CScnEnvLgtCtrlRow14* src =
                    &LGT_VIEW->rows0C[eA->idxSrc];
                CScnEnvLgtCtrlRow14* dst =
                    &LGT_VIEW->rows18[eA->idxDst];
                dst->field_0x00 = src->field_0x00;
                dst->field_0x04 = src->field_0x04;
                dst->field_0x08 = src->field_0x08;
                dst->field_0x0C = src->field_0x0C;
                dst->field_0x10 = src->field_0x10;
                if (src->field_0x10 & 2) {
                    // Rotate the +0x90 ambient triple into +0x9C.
                    LGT_VIEW->mColor9C.r = LGT_VIEW->mColor90.r;
                    LGT_VIEW->mColor9C.g = LGT_VIEW->mColor90.g;
                    LGT_VIEW->mColor9C.b = LGT_VIEW->mColor90.b;
                }
            }
        }
        CScnEnvLgtCtrlWorkEnt3C* eB =
            (CScnEnvLgtCtrlWorkEnt3C*)(LGT_VIEW->base2C + ctl->mBaseB);
        for (u32 i = 0; i < LGT_VIEW->ctl30->mCountB; i++, eB++) {
            if (eB->flags & 0x003C0000) {
                CScnEnvLgtCtrlRow14* src =
                    &LGT_VIEW->rows0C[eB->idxSrc];
                CScnEnvLgtCtrlRow14* dst =
                    &LGT_VIEW->rows18[eB->idxDst];
                dst->field_0x00 = src->field_0x00;
                dst->field_0x04 = src->field_0x04;
                dst->field_0x08 = src->field_0x08;
                dst->field_0x0C = src->field_0x0C;
                dst->field_0x10 = src->field_0x10;
                if (src->field_0x10 & 2) {
                    LGT_VIEW->mColor9C.r = LGT_VIEW->mColor90.r;
                    LGT_VIEW->mColor9C.g = LGT_VIEW->mColor90.g;
                    LGT_VIEW->mColor9C.b = LGT_VIEW->mColor90.b;
                }
            }
        }
        CScnEnvLgtCtrlWorkEnt50* eC =
            (CScnEnvLgtCtrlWorkEnt50*)(LGT_VIEW->base2C + ctl->mBaseC);
        for (u32 i = 0; i < LGT_VIEW->ctl30->mCountC; i++, eC++) {
            if (eC->flags & 0x003C0000) {
                CScnEnvLgtCtrlRow14* src =
                    &LGT_VIEW->rows0C[eC->idxSrc];
                CScnEnvLgtCtrlRow14* dst =
                    &LGT_VIEW->rows18[eC->idxDst];
                dst->field_0x00 = src->field_0x00;
                dst->field_0x04 = src->field_0x04;
                dst->field_0x08 = src->field_0x08;
                dst->field_0x0C = src->field_0x0C;
                dst->field_0x10 = src->field_0x10;
                if (src->field_0x10 & 2) {
                    LGT_VIEW->mColor9C.r = LGT_VIEW->mColor90.r;
                    LGT_VIEW->mColor9C.g = LGT_VIEW->mColor90.g;
                    LGT_VIEW->mColor9C.b = LGT_VIEW->mColor90.b;
                }
            }
        }
        CScnEnvLgtCtrlWorkEnt64* eD =
            (CScnEnvLgtCtrlWorkEnt64*)(LGT_VIEW->base2C + ctl->mBaseD);
        for (u32 i = 0; i < LGT_VIEW->ctl30->mCountD; i++, eD++) {
            if (eD->flags & 0x003C0000) {
                CScnEnvLgtCtrlRow14* src =
                    &LGT_VIEW->rows0C[eD->idxSrc];
                CScnEnvLgtCtrlRow14* dst =
                    &LGT_VIEW->rows18[eD->idxDst];
                dst->field_0x00 = src->field_0x00;
                dst->field_0x04 = src->field_0x04;
                dst->field_0x08 = src->field_0x08;
                dst->field_0x0C = src->field_0x0C;
                dst->field_0x10 = src->field_0x10;
                if (src->field_0x10 & 2) {
                    LGT_VIEW->mColor9C.r = LGT_VIEW->mColor90.r;
                    LGT_VIEW->mColor9C.g = LGT_VIEW->mColor90.g;
                    LGT_VIEW->mColor9C.b = LGT_VIEW->mColor90.b;
                }
            }
        }
    }
    // Fog-gate pass: copy the gated 0x1C rows between the two arrays.
    CScnEnvLgtCtrlFogGate* gate = LGT_VIEW->gate40;
    if (gate != NULL && gate->mCount != 0) {
        CScnEnvLgtCtrlFogEnt* eF =
            (CScnEnvLgtCtrlFogEnt*)(LGT_VIEW->base2C + gate->mOffset);
        for (u32 i = 0; i < gate->mCount; i++, eF++) {
            if (!(eF->flags & 0x1E)) {
                continue;
            }
            CScnEnvLgtCtrlRow1C* src = &LGT_VIEW->rows10[eF->idxSrc];
            CScnEnvLgtCtrlRow1C* dst = &LGT_VIEW->rows1C[eF->idxDst];
            *dst = *src;
        }
    }
    // Refresh every 0xD8 entry of the +0x14 array (the +0x48 handle and
    // count are re-read from self every iteration - retail shape).
    if (LGT_VIEW->ctl48 != NULL) {
        for (u32 i = 0; i < LGT_VIEW->ctl48->mCount; i++) {
            scnLgtCopyPrevRows((CScnEnvLgtCtrl*)(LGT_VIEW->rows14 + i));
        }
    }
    LGT_VIEW->field_0xC0 = 0.0f;
#undef LGT_VIEW
}

u32 scnLgtRecomputeSlotField(CScnEnvLgtCtrl* ctrl,
                                                    CLight* light, u32 slot,
                                                    u32 reset) {
    ctrl->dcw.field_0xE0 = reset;
    ctrl->dcw.field_0xDC_w = 1 << slot;
    CScnEnvLgtCtrlWorkEnt3C* ent =
        (CScnEnvLgtCtrlWorkEnt3C*)(ctrl->field_0x2C +
                                   ((CScnEnvLgtCtrlCtorCtl*)ctrl->field_0x30)->mBaseB);
    for (u32 i = 0; i < ((CScnEnvLgtCtrlCtorCtl*)ctrl->field_0x30)->mCountB;
         i++, ent++) {
        CScnEnvLgtCtrlLgtCmd* cmd = (CScnEnvLgtCtrlLgtCmd*)ent;
        int idx = cmd->field_0x00;
        if (ctrl->field_0x28[idx >> 5] & (1 << (idx & 31))) continue;
        if (!(cmd->field_0x04 & ctrl->dcw.field_0xDC_w)) continue;
        if (scnLgtApplyLightCmd(ctrl, light, cmd)) {
            ctrl->field_0x130[ctrl->field_0xE4] = 0.0f;
            light++;
            ctrl->field_0xE4++;
            if (ctrl->field_0xAC <= ctrl->field_0xE4) {
                return ctrl->field_0xE4;
            }
        }
    }
    CScnEnvLgtCtrlLgtGate* gate = ctrl->altGate.gate38;
    if (gate != NULL) {
        ctrl->field_0xE8_count = ctrl->field_0xE4;
        scnLgtRankGateLights(ctrl, gate);
        CScnEnvLgtCtrlCtorCtl* ctl = (CScnEnvLgtCtrlCtorCtl*)ctrl->field_0x30;
        u8* rows50 = ctrl->field_0x2C + ctl->mBaseC;
        u8* rows64 = ctrl->field_0x2C + ctl->mBaseD;
        for (int i = ctrl->field_0xE8_count; i < ctrl->field_0xE4; i++) {
            if (ctrl->field_0x160[i] != 0) {
                CScnEnvLgtCtrlLgtCmd* row =
                    (CScnEnvLgtCtrlLgtCmd*)(rows64 + ctrl->field_0x150[i] * 100);
                f32 d2 = ctrl->field_0x110[i];
                f32 scale = 1.0f;
                f32 inner = ctrl->field_0xEC + row->field_0x40;
                if (inner * inner < d2) {
                    f32 dist = nw4r::math::FSqrt(d2);
                    scale = (row->field_0x3C + ctrl->field_0xEC - dist) /
                            (row->field_0x3C - row->field_0x40);
                }
                if (scnLgtApplyLightCmdEx(ctrl, light, row, scale)) light++;
            } else {
                CScnEnvLgtCtrlLgtCmd* row =
                    (CScnEnvLgtCtrlLgtCmd*)(rows50 + ctrl->field_0x150[i] * 80);
                f32 d2 = ctrl->field_0x110[i];
                f32 scale = 1.0f;
                f32 inner = ctrl->field_0xEC + row->field_0x40;
                if (inner * inner < d2) {
                    f32 dist = nw4r::math::FSqrt(d2);
                    scale = (row->field_0x3C + ctrl->field_0xEC - dist) /
                            (row->field_0x3C - row->field_0x40);
                }
                if (scnLgtApplyLightCmdScaled(ctrl, light, row, scale)) light++;
            }
        }
    }
    return ctrl->field_0xE4;
}

// scnLgtRankGateLights (us-804ca8e8): rank the gate's phase-1 light rows by
// distance from the controller's ambient position and record the best ones
// into the +0x110/+0x130/+0x150/+0x160 tables (bounded by the +0xAC cap,
// replacing the lowest-priority entry once full), then walk the phase-2
// vec4 rows and recurse into each row whose radius reaches it.
void scnLgtRankGateLights(CScnEnvLgtCtrl* self,
                                                   CScnEnvLgtCtrlLgtGate* gate) {
    u32 count1 = gate->mCount1;
    if (count1 != 0) {
        const CScnEnvLgtCtrlLgtIdPair* ids =
            (const CScnEnvLgtCtrlLgtIdPair*)((const u16*)self->alt6.field_0x3C +
                                             gate->mOff64);
        for (u32 i = 0; i < count1; i++, ids++) {
            // sel picks the control sub-table the row index points into.
            CScnEnvLgtCtrlCtorCtl* ctl =
                (CScnEnvLgtCtrlCtorCtl*)self->field_0x30;
            CScnEnvLgtCtrlLgtRankRow* row;
            if (ids->sel != 0) {
                row = (CScnEnvLgtCtrlLgtRankRow*)(self->field_0x2C + ctl->mBaseD +
                                                  ids->idx * 0x64);
            } else {
                row = (CScnEnvLgtCtrlLgtRankRow*)(self->field_0x2C + ctl->mBaseC +
                                                  ids->idx * 0x50);
            }
            u32 flags = row->field_0x04;
            // Row already driven through one of the two item tables: skip.
            if (flags & 0x4000) {
                CScnEnvLgtCtrlLgtItem20* item =
                    &((CScnEnvLgtCtrlLgtItem20*)self->field_0x0C)[row->field_0x20];
                if (item->field_0x10 & 0x80000000) {
                    continue;
                }
            }
            if (flags & 0x8000) {
                CScnEnvLgtCtrlLgtEntry40* e =
                    &self->field_0x20_ptr[row->field_0x1E];
                if (e->field_0x3C & 0x80000000) {
                    continue;
                }
            }
            // Accept when the mask hits or the top nibble matches the
            // reset selector.
            if (!(flags & self->dcw.field_0xDC_w)) {
                if ((flags >> 28) != self->dcw.field_0xE0) {
                    continue;
                }
            }
            // Distance test against the ambient position; the aggregate
            // local keeps MWCC staging dx/dy/dz through stack temps like
            // retail (psq_st then lfs reloads).
            // Distance test against the ambient position; the aggregate
            // local keeps MWCC staging dx/dy/dz through stack temps like
            // retail (psq_st then lfs reloads).
            ml::CVec3 diff;
            f32 radius = row->field_0x3C;
            diff.x = self->mAmbX - row->px;
            diff.y = self->mAmbY - row->py;
            f32 reach = self->field_0xEC + radius;
            diff.z = self->mAmbZ - row->pz;
            f32 distSq = diff.x * diff.x + diff.y * diff.y +
                         diff.z * diff.z;
            if (!(reach * reach >= distSq)) {
                continue;
            }
            // Weight: constant inside the shared bound, else the distance.
            f32 weight;
            if (row->field_0x3C < kLgtRankGateValue[0]) {
                weight = distSq;
            } else {
                weight = kLgtRankThreshold;
            }
            u32 cap = self->field_0xAC;
            u32 cnt = self->field_0xE4;
            u32 slot;
            bool found = false;
            if (cnt < cap) {
                slot = cnt;
                self->field_0xE4 = cnt + 1;
            } else {
                // Full table: scan the recorded weights for the best
                // replacement slot (lowest weight at/after the saved start).
                for (u32 k = self->field_0xE8_count; k < cap; k++) {
                    f32 p = self->field_0x130[k];
                    if (p >= weight) {
                        if (found && self->field_0x130[slot] > p) {
                            continue;
                        }
                        found = true;
                        slot = k;
                    }
                }
                if (!found) {
                    continue;
                }
            }
            self->field_0x150[slot] = ids->idx;
            self->field_0x110[slot] = distSq;
            self->field_0x130[slot] = weight;
            self->field_0x160[slot] = (u8)ids->sel;
        }
    }
    u32 count2 = gate->mCount2;
    if (count2 == 0) {
        return;
    }
    // The recursive call may alias *gate, so the loop bounds are re-read
    // from gate on every iteration (retail reloads 0x1c/0x14(r31)).
    const u16* ids = (const u16*)self->alt6.field_0x3C + gate->mIdsOff;
    for (u32 i = 0; i < count2; i++, ids++) {
        const CScnEnvLgtCtrlRow20* row =
            (const CScnEnvLgtCtrlRow20*)((const u8*)self->ctor38.field_0x38 +
                                         (*ids) * 0x20);
        ml::CVec3 diff;
        f32 radius = row->w;
        diff.x = self->mAmbX - row->x;
        diff.y = self->mAmbY - row->y;
        f32 reach = self->field_0xEC + radius;
        diff.z = self->mAmbZ - row->z;
        f32 distSq = diff.x * diff.x + diff.y * diff.y +
                     diff.z * diff.z;
        if (!(reach * reach >= distSq)) {
            continue;
        }
        scnLgtRankGateLights(self, (CScnEnvLgtCtrlLgtGate*)row);
    }
}

// scnLgtFactoryCreate (us-804cabcc): 'STGL' resource factory. Validates the magic
// word at data[0], allocates a CScnEnvLgtCtrl (0x168 bytes) on `handle` and
// runs the constructor over the resource header.
// Note: the -O4,p scheduler hoists the magic-check chain into the prologue
// store shadow (retail keeps it after the arg saves); 6 structural + 2
// reg_swap remain in the 8-instruction prologue window (schedule artifact).
// -inline noauto keeps the retail out-of-line `bl scnLgtFactoryCreate` from
// scnLgtCreateEnvController (the factory body would otherwise be inlined there).
// extern "C" keeps the flat retail name on the call-site reloc.
CScnEnvLgtCtrl* scnLgtFactoryCreate(u32 handle, const u32* data, void* arg) {
    CScnEnvLgtCtrl* obj;
    if (data[0] == 0x5354474C) {   // 'STGL'
        obj = new ((mtl::ALLOC_HANDLE)handle) CScnEnvLgtCtrl(data, arg);
    } else {
        obj = 0;
    }
    return obj;
}

// retail: lwz r0,0x4(r3); extrwi r3,r0,1,2 = (x>>29)&1
u32 CScnEnvLgtCtrl::scnLgtGetFlag29() { return (this->field_0x04 >> 29) & 1; }

int CScnEnvLgtCtrl::scnLgtGetFlag28() {
    return (this->field_0x04 >> 28) & 1;
}

void CScnEnvLgtCtrl::scnLgtSetFlag30(int flag) {
    if (flag != 0) {
        this->field_0x04 |= 0x40000000u;
    } else {
        this->field_0x04 &= ~0x40000000u;
    }
}

void CScnEnvLgtCtrl::scnLgtSetFlag31(int flag) {
    if (flag != 0) {
        this->field_0x04 |= 0x80000000u;
    } else {
        this->field_0x04 &= ~0x80000000u;
    }
}

// retail: flags(0x4): return 1 iff bit 0x80000000 set and bit 0x40000000 clear
u32 CScnEnvLgtCtrl::scnLgtIsStepping() {
    u32 flags = this->field_0x04;
    u32 ret = 0;
    if ((flags & 0x80000000) && !(flags & 0x40000000))
        ret = 1;
    return ret;
}


float CScnEnvLgtCtrl::scnLgtGetLimit() {
    CScnEnvLgtCtrlLgtLimit* obj = this->alt2.field_0x4C;
    if (obj != 0)
        return obj->field_0x08;
    return 0.0f;
}

float CScnEnvLgtCtrl::scnLgtGetTime() { return this->field_0xC8; }

void CScnEnvLgtCtrl::scnLgtSetTime(float val) { this->field_0xC8 = val; }

float CScnEnvLgtCtrl::scnLgtGetDelta() { return this->field_0xCC; }

void CScnEnvLgtCtrl::scnLgtSetDelta(float val) { this->field_0xCC = val; }


void CScnEnvLgtCtrl::scnLgtSetBound(u32 val) { this->field_0xA8 = (s32)val; }


// us-804c8f60: fog refresh.
void CScnEnvLgtCtrl::scnLgtRefreshFogList(nw4r::g3d::ScnRoot* root, u32 flag) {
    CScnEnvLgtCtrl* self = this;
    // Fog refresh: walk the 0x3C-stride fog-entry list selected by the
    // +0x40 gate, push each entry's color/start/end into its scene fog slot,
    // then (gate bit 0) fetch the two per-view fog parameter sets into mFog
    // and blend the stored color triples when `flag` is set.
    CScnEnvLgtCtrlFogGate* gate = self->alt2.field_0x40;
    if (gate == NULL) {
        return;
    }
    u8* entries = self->field_0x2C + gate->mOffset;
    f32 scale = *(const f32*)((const u8*)&kLgtByteScale + gate->mOffset);
    for (u32 i = 0; i < gate->mCount; i++, entries += 0x3c) {
        nw4r::g3d::Fog fog = root->GetFog((int) * (u16*)(entries + 0x38));
        CScnEnvLgtCtrlRow1C* row = &self->rows10[*(u16*)(entries + 0x10)];
        GXColor col;
        col.r = (u8)(int)(scale * row->mColor.r);
        col.g = (u8)(int)(scale * row->mColor.g);
        col.b = (u8)(int)(scale * row->mColor.b);
        col.a = 0xff;
        if (*(u32*)&col == 0) {
            nw4r::db::Panic(lbl_eu_8056EC60, 0x63, lbl_eu_8056EC40);
        }
        if (fog.ptr() != NULL) {
            fog.ptr()->color = col;
        }
        f32 endz = row->field_0x10;
        f32 startz = row->field_0x0C;
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8056EC30, 0x4b, lbl_eu_8056EC10);
        }
        if (fog.ptr() != NULL) {
            fog.ptr()->startz = startz;
            fog.ptr()->endz = endz;
        }
        if ((row->field_0x18 & 1) == 0) {
            GXFogType ty;
            fog.GetFog(&ty, NULL, NULL, NULL, NULL, NULL);
            row->field_0x14 = (u32)ty;
            row->field_0x18 |= 1;
        } else {
            void* saved = (void*)row->field_0x14;
            if (fog.ptr() == NULL) {
                nw4r::db::Panic(lbl_eu_8056EC00, 0x41, lbl_eu_8056EBE0);
            }
            if (fog.ptr() != NULL) {
                *(void**)fog.ptr() = saved;
            }
        }
    }
    // Re-fetch the gate: the loop calls may have aliased it.
    gate = self->alt2.field_0x40;
    if ((gate->mFlags & 1) == 0) {
        return;
    }
    nw4r::g3d::Fog fogA = root->GetFog((int) * (u16*)((u8*)gate + 2));
    fogA.GetFog((GXFogType*)&self->mFog.mType[0], &self->mFog.mStart[0],
                &self->mFog.mEnd[0], NULL, NULL,
                (GXColor*)&self->mFog.mColor[0]);
    nw4r::g3d::Fog fogB = root->GetFog(0);
    fogB.GetFog((GXFogType*)&self->mFog.mType[1], &self->mFog.mStart[1],
                &self->mFog.mEnd[1], NULL, NULL,
                (GXColor*)&self->mFog.mColor[1]);
    if (flag == 0) {
        return;
    }
    // Blend each stored color triple into a single clamped byte triple
    // (byte -> double via the 0x43300000 temp, minus the shared 2^52 const).
#define FOG_BLEND_TRIPLE(basePtr)                                              \
    {                                                                          \
        u8* c = (u8*)(basePtr);                                                \
        union { u32 w[2]; double d; } t1, t0, t2;                              \
        t1.w[0] = 0x43300000u;                                                 \
        t1.w[1] = (u32)c[1];                                                   \
        double acc = kLgtLumaB * (t1.d - kFogByteToF64Magic);               \
        t0.w[0] = 0x43300000u;                                                 \
        t0.w[1] = (u32)c[0];                                                   \
        acc = kLgtLumaG * (t0.d - kFogByteToF64Magic) + acc;                \
        t2.w[0] = 0x43300000u;                                                 \
        t2.w[1] = (u32)c[2];                                                   \
        acc = kLgtLumaR * (t2.d - kFogByteToF64Magic) + acc;                \
        int v = (int)acc;                                                      \
        if (v > 255) {                                                         \
            v = 255;                                                           \
        }                                                                      \
        c[0] = (u8)v;                                                          \
        c[1] = (u8)v;                                                          \
        c[2] = (u8)v;                                                          \
    }
    FOG_BLEND_TRIPLE(&self->mFog.mColor[0]);
    FOG_BLEND_TRIPLE(&self->mFog.mColor[1]);
#undef FOG_BLEND_TRIPLE
}
// The three handler tables: every entry converts a concrete handler signature


// [.sdata2] 0x8066B010-0x8066B058
// The first three entries are compiler literals: 0.0f (pooled with FSqrt's),
// 1.0f, and the signed int->float conversion double (0x8066B010..0x8066B01F).
const float kLgtFogTypeScale = 14.0f;
const float kLgtSpotFalloff = 0.4000000059604645f;
const float kLgtRankWeight = 0.8999999761581421f;
const float kLgtCurveThird = 0.3333333432674408f;
const float kLgtByteScale = 255.0f;
const float kLgtLumaR = 0.1144770011305809f;
const float kLgtLumaG = 0.298911988735199f;
const float kLgtLumaB = 0.5866109728813171f;
const f64 kFogByteToF64Magic = 4503599627370496.0;
const u32 kLgtColorAlphaSeed = 0xffu;
const float kLgtRankThreshold = 4.0f;
const f32 kLgtRankGateValue[2] = {100.0f, 0.0f};
