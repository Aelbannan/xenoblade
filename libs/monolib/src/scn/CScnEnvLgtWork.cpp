// monolib/src/scn/CScnEnvLgtWork.cpp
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


static inline f32 u32tof32b(u32 u) { return *(f32*)&u; }

// Bit-read of an f32 lvalue in place: loads the original memory location as
// u32 (lwz), with no stack roundtrip (cf. f32tou32b's by-value spill form).
static inline u32 f32bits_ref(const f32& f) { return *(u32*)&f; }


// scnLgtBuildHeader (us-804cad04): build a compact light header from a source
// blob: copy the u16 words, copy five float rows of dst->field_0x12
// elements from src->field_0x28, then for each of the two light entries
// selected by src->field_0x00 bits 0/1 push the pointer pair (src +0x04 ->
// dst +0x18, base + src +0x0C -> dst +0x20) and, when source bits 3/4 are
// set, record the running base+0x58 offset into dst +0x28/+0x2C (advancing
// it by count * (dst->field_0x18[i] + 1) * 4). Source bit 2 sets dst flag
// 0x8.
void scnLgtBuildHeader(CScnEnvLgtCtrlLgtHeader* dst,
                              const CScnEnvLgtCtrlLgtSrc* src, u32 base) {
    dst->field_0x00 = (u16)src->field_0x00;
    dst->field_0x02 = src->field_0x14;
    dst->field_0x04 = src->field_0x16;
    dst->field_0x06 = src->field_0x18;
    dst->field_0x08 = src->field_0x1A;
    dst->field_0x0A = src->field_0x1C;
    dst->field_0x0C = src->field_0x1E;
    dst->field_0x0E = src->field_0x20;
    dst->field_0x10 = src->field_0x22;
    dst->field_0x12 = src->field_0x24;
    dst->field_0x14 = 0;
    dst->field_0x16 = src->field_0x26;
    for (int r = 0; r < 5; r++) {
        for (int i = 0; i < dst->field_0x12; i++) {
            dst->field_0x38[r][i] = src->field_0x28[i];
        }
    }
    u32 off = base + src->field_0x58;
    for (int i = 0; i < 2; i++) {
        if (src->field_0x00 & (1u << i)) {
            dst->field_0x14 |= (u16)(2u << i);
            dst->field_0x18[i] = src->field_0x04[i];
            dst->field_0x20[i] = base + src->field_0x0C[i];
            if (src->field_0x00 & 0x8) {
                dst->field_0x14 |= 0x10;
                dst->field_0x28[i].off28 = off;
                off += dst->field_0x12 * (dst->field_0x18[i] + 1) * 4;
            }
            if (src->field_0x00 & 0x10) {
                dst->field_0x14 |= 0x20;
                dst->field_0x28[i].off2C = off;
                off += dst->field_0x12 * (dst->field_0x18[i] + 1) * 4;
            }
        }
    }
    if (src->field_0x00 & 0x4) {
        dst->field_0x14 |= 0x8;
    }
}

// scnLgtFillTargetBack (us-804caec0): fill a light target's config from the
// 0xd8-byte entry. Bit 0 of the +0x14 control flags rejects the update; the
// +0x04 switch picks the 4-word config at +0x5C..0x68, +0x58 gets the
// rodata table word for +0x06, and Blend_SetFlag2 toggles the +0x54 flag
// from +0x08. When bits 1-2 of +0x14 are set, blend the selected source row
// (entry + row*0x20 + 0x38, count = +0x12) into the dst row at +0xB8 with
// the constant weight; a dst[3] above the .sdata2 sentinel still returns 0.
// Finally copy dst[0..3] and dst[5..7] as u32 bit patterns to +0x38/+0x48.
int scnLgtFillTargetBack(u8* entry,
                                                    CScnEnvLgtCtrlLgtTarget* out,
                                                    int row) {
    CScnEnvLgtCtrlLgtTypeEntry* e = (CScnEnvLgtCtrlLgtTypeEntry*)entry;
    // Blend temps are declared at their first use below.
    if (e->field_0x14 & 1) return 0;
    switch (e->field_0x04w) {
    case 0:
        out->field_0x5C = 1;
        out->field_0x60 = 4;
        out->field_0x64 = 5;
        out->field_0x68 = 0;
        break;
    case 1:
        out->field_0x5C = 1;
        out->field_0x60 = 4;
        out->field_0x64 = 1;
        out->field_0x68 = 0;
        break;
    case 2:
        out->field_0x5C = 3;
        out->field_0x60 = 4;
        out->field_0x64 = 5;
        out->field_0x68 = 0;
        break;
    case 3:
        out->field_0x5C = 1;
        out->field_0x60 = 3;
        out->field_0x64 = 0;
        out->field_0x68 = 0;
        break;
    }
    out->field_0x58 = sLgtTargetModeTable[e->field_0x06w];
    Blend_SetFlag2((u8*)out, e->field_0x08w != 0);
    f32* dst = e->field_0xB8_row;
    if (e->field_0x14 & 0x6) {
        f32* src;
        f32 f1 = kLgtFadeWeight;
        src = (f32*)((u8*)e + row * 0x20);
        int i = 0;
        while (i < e->field_0x12w) {
            // Load the source value first, then the current row value
            // (retail keeps both live in separate registers across the
            // blend).
            f32 s = src[i + 0x0E];
            f32 d = dst[i];
            dst[i] = d + f1 * (s - d);
            i++;
        }
        if (dst[3] <= kLgtFadeZero) {
            return 0;
        }
    }
    f32 v0, v1, v2, v3;
    v3 = dst[3];
    v2 = dst[2];
    v1 = dst[1];
    v0 = dst[0];
    union { f32 f[4]; u32 u[4]; } cu;
    cu.f[0] = v0;
    cu.f[1] = v1;
    cu.f[2] = v2;
    cu.f[3] = v3;
    out->field_0x38 = cu.u[0];
    out->field_0x3C = cu.u[1];
    out->field_0x40 = cu.u[2];
    out->field_0x44 = cu.u[3];
    f32 w0, w1, w2;
    w2 = dst[6];
    w1 = dst[5];
    w0 = dst[4];
    union { f32 f[3]; u32 u[3]; } cw;
    cw.f[0] = w0;
    cw.f[1] = w1;
    cw.f[2] = w2;
    out->field_0x48 = cw.u[0];
    out->field_0x4C = cw.u[1];
    out->field_0x50 = cw.u[2];
    return 1;
}

// scnLgtFillTargetFront (us-804cb0d4): sibling of scnLgtFillTargetBack writing the target's
// front half. Bit 0 of +0x14 rejects; the +0x04 switch picks the +0x34..0x40
// config; +0x14/+0x28/+0x44 come from the two rodata tables (+0x0A/+0x0C via
// C0, +0x10 via D0) and +0x20 from +0x0E. The same row blend runs on bits
// 1-2 of +0x14, then dst[0..3] go to +0x00 as u32 bit patterns, dst[5] to
// +0x24 as a float, dst[6] to +0x21 as a byte (int-cast) and, when +0x02 is
// 3, dst[7]/dst[8] to +0x11/+0x10 as bytes.
int scnLgtFillTargetFront(u8* entry,
                                                    CScnEnvLgtCtrlLgtTarget* out,
                                                    int row) {
    CScnEnvLgtCtrlLgtTypeEntry* e = (CScnEnvLgtCtrlLgtTypeEntry*)entry;
    if (e->field_0x14 & 1) return 0;
    switch (e->field_0x04w) {
    case 0:
        out->field_0x34 = 1;
        out->field_0x38 = 4;
        out->field_0x3C = 5;
        out->field_0x40 = 0;
        break;
    case 1:
        out->field_0x34 = 1;
        out->field_0x38 = 4;
        out->field_0x3C = 1;
        out->field_0x40 = 0;
        break;
    case 2:
        out->field_0x34 = 3;
        out->field_0x38 = 4;
        out->field_0x3C = 5;
        out->field_0x40 = 0;
        break;
    case 3:
        out->field_0x34 = 1;
        out->field_0x38 = 3;
        out->field_0x3C = 0;
        out->field_0x40 = 0;
        break;
    }
    f32* dst = e->field_0xB8_row;
    out->field_0x14 = sLgtTargetModeTable[e->field_0x0Aw];
    out->field_0x28 = sLgtTargetModeTable[e->field_0x0Cw];
    out->field_0x44 = sLgtTargetMaskTable[e->field_0x10w];
    out->field_0x20 = (u8)e->field_0x0Ew;
    if (e->field_0x14 & 0x6) {
        f32* src;
        f32 f1 = kLgtFadeWeight;
        src = (f32*)((u8*)e + row * 0x20);
        int i = 0;
        while (i < e->field_0x12w) {
            // Load the source value first, then the current row value
            // (retail keeps both live in separate registers across the
            // blend).
            f32 s = src[i + 0x0E];
            f32 d = dst[i];
            dst[i] = d + f1 * (s - d);
            i++;
        }
        if (dst[3] <= kLgtFadeZero) {
            return 0;
        }
    }
    f32 v0, v1, v2, v3;
    v3 = dst[3];
    v2 = dst[2];
    v1 = dst[1];
    v0 = dst[0];
    union { f32 f; u32 u; } cu3, cu2, cu1, cu0;
    cu0.f = v0;
    cu1.f = v1;
    cu2.f = v2;
    cu3.f = v3;
    out->field_0x00 = cu0.u;
    out->field_0x04 = cu1.u;
    out->field_0x08 = cu2.u;
    out->field_0x0C = cu3.u;
    out->field_0x24 = dst[4];
    out->field_0x21 = (u8)(int)dst[5];
    if (e->field_0x02 == 3) {
        out->field_0x11 = (u8)(int)dst[6];
        out->field_0x10 = (u8)(int)dst[7];
    }
    return 1;
}


// light-type entry. `idx` selects the slot (0 = fade-finish check, nonzero
// = start a new fade on the layer enabled by bit 0x10 << (idx-1)); `time`
// is the curve bound (frames), `val` the global fade value. For each
// enabled layer (bit 2<<layer in mFlags) the matching curve entry is
// located by scanning start times against `time`; its float row is copied
// or blended into the layer's destination row (+0x38/+0x58), optionally
// overridden by the color-row tables at +0x24+idx*4+layer*8 when this call
// started a fade, and finally cross-blended with the mirror rows (+0x78)
// while the active bit 0x8000 is set.
void scnLgtEvalSlotFade(u8* entryPtr, u32 time,
                                                   int idx, float val) {
    CScnEnvLgtCtrlLgtTypeEntry* e = (CScnEnvLgtCtrlLgtTypeEntry*)entryPtr;
    // Per-layer cursors mirroring the retail walk: counts/lists advance by
    // 4, destination rows by 0x20 and the color-row slot by 8 per layer.
    u8* c6;
    u8* c7;
    u8* c8;
    int changed = 0;
    if (idx != 0) {
        u16 flg = e->field_0x14;
        if (flg & (0x10 << (idx - 1))) {
            e->field_0x14 = flg | 0x8000;
            changed = 1;
        }
    } else {
        u16 flg = e->field_0x14;
        if (flg & 0x8000) {
            // Fade finished: the global value reached this slot's target.
            if (kLgtFadeOne == val) {
                e->field_0x14 = flg & ~0x8000;
            }
        }
    }
    f32 scale = kLgtFadeOne;
    f64 bias = kFadeIntToF64Magic;
    c6 = (u8*)e;
    c7 = (u8*)e;
    c8 = (u8*)e + idx * 4;
    for (int layer = 0; layer < 2; layer++, c6 += 4, c7 += 0x20, c8 += 8) {
        if (!(e->field_0x14 & (2 << layer))) continue;        CScnEnvLgtCtrlFadeList* list = *(CScnEnvLgtCtrlFadeList**)(c6 + 0x20);
        // Scan for the last curve entry whose start time has passed.
        CScnEnvLgtCtrlFadeCurve* cur = NULL;
        CScnEnvLgtCtrlFadeCurve* prev = NULL;
        int pos = 0;
        CScnEnvLgtCtrlFadeCurve* ce = list->mEntries;
        for (u32 k2 = *(u32*)(c6 + 0x18); k2 != 0; k2--) {
            if ((s32)(ce->mStart * 60) > (s32)time) break;
            prev = cur;
            cur = ce;
            pos++;
            ce++;
        }
        if (cur == NULL) {
            // No curve running yet: copy the list's default row.
            f32* dst = (f32*)(c7 + 0x38);
            for (int j = 0; j < e->field_0x12w; j++) dst[j] = list->mDefaults[j];
            if (changed) {
                const f32* rt = *(f32**)(c8 + 0x24);
                for (int j = 0; j < e->field_0x12w; j++) dst[j] = rt[j];
            }
        } else {
            int end60 = cur->mEnd * 60;
            int tot60 = (cur->mStart + cur->mEnd) * 60;
            if (tot60 <= (s32)time) {
                // Past the matched entry's end: copy it out verbatim.
                f32* dst = (f32*)(c7 + 0x38);
                for (int j = 0; j < e->field_0x12w; j++) dst[j] = cur->mVals[j];
                if (changed) {
                    const f32* rt = *(f32**)(c8 + 0x24);
                    for (int j = 0; j < e->field_0x12w; j++)
                        dst[j] = rt[pos * e->field_0x12w + j];
                }
            } else {
                // Inside the entry: blend from the previous key toward the
                // matched one (frac = remaining time fraction).
                union { u32 w[2]; f64 d; } tn, td;
                tn.w[0] = 0x43300000u;
                td.w[0] = 0x43300000u;
                tn.w[1] = (u32)(tot60 - (s32)time) ^ 0x80000000u;
                td.w[1] = (u32)end60 ^ 0x80000000u;
                f32 frac = (f32)((tn.d - bias) / (td.d - bias));
                f32 om = scale - frac;
                f32* dst = (f32*)(c7 + 0x38);
                for (int j = 0; j < e->field_0x12w; j++) dst[j] = om * cur->mVals[j];
                // Blend source: the previous key, or the list's default row
                // when this is the first one (both keep floats at +0x08).
                const CScnEnvLgtCtrlFadeCurve* src2 =
                    prev ? prev : (const CScnEnvLgtCtrlFadeCurve*)(*
                        (CScnEnvLgtCtrlFadeList**)(c6 + 0x20));
                for (int j = 0; j < e->field_0x12w; j++)
                    dst[j] = frac * src2->mVals[j] + dst[j];
                if (changed) {
                    // This call started the fade: fold the color-row table
                    // row (previous row when one exists) into the result.
                    const f32* rt = *(f32**)(c8 + 0x24);
                    const f32* rCur = rt + pos * e->field_0x12w;
                    const f32* rPrv = rt + (prev ? pos - 1 : 0) * e->field_0x12w;
                    for (int j = 0; j < e->field_0x12w; j++)
                        dst[j] = frac * rPrv[j] + om * rCur[j];
                }
            }
        }
        if (e->field_0x14 & 0x8000) {
            // Active fade: cross-blend the destination row with the mirror.
            f32 kf = scale - val;
            f32* dst = (f32*)(c7 + 0x38);
            f32* mir = (f32*)(c7 + 0x78);
            for (int j = 0; j < e->field_0x12w; j++)
                dst[j] = val * dst[j] + kf * mir[j];
        }
    }
}

// copy previous-frame light rows (0x38/0x58) to the current frame (0x78/0x98);
// -inline noauto keeps the retail out-of-line call sites intact.
void scnLgtCopyPrevRows(CScnEnvLgtCtrl* self) {
    CScnEnvLgtCtrlLgtTypeEntry* e = (CScnEnvLgtCtrlLgtTypeEntry*)self;
    for (int i = 0; i < e->field_0x12w; i++) {
        e->field_0x38[2][i] = e->field_0x38[0][i];
        e->field_0x38[3][i] = e->field_0x38[1][i];
    }
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetF18(CScnEnvLgtCtrlWorkDst40* dst, float v) {
    dst->mF18 = v;
    field_0x20 |= 0x8;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetF1C(CScnEnvLgtCtrlWorkDst40* dst, float v) {
    dst->mF1C = v;
    field_0x20 |= 0x8;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetF20(CScnEnvLgtCtrlWorkDst40* dst, float v) {
    dst->mF20 = v;
    field_0x20 |= 0x8;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetF24(CScnEnvLgtCtrlWorkDst40* dst, float v) {
    dst->field_0x24 = v;
    field_0x20 |= 0x8;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF0(CScnEnvLgtCtrlWorkDst40* dst, float v) { dst->mF00 = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF4(CScnEnvLgtCtrlWorkDst40* dst, float v) { dst->mF04 = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF8(CScnEnvLgtCtrlWorkDst40* dst, float v) { dst->mF08 = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetSelf0C(float v) {
    mF0C = v;
    field_0x20 |= 0x1;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetSelf10(float v) {
    mF10 = v;
    field_0x20 |= 0x2;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetSelf14(float v) {
    mF14 = v;
    field_0x20 |= 0x4;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF28(CScnEnvLgtCtrlWorkDst40* dst, float v) { dst->field_0x28 = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF2C(CScnEnvLgtCtrlWorkDst40* dst, float v) { dst->field_0x2C = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF30(CScnEnvLgtCtrlWorkDst40* dst, float v) { dst->field_0x30 = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreI34(CScnEnvLgtCtrlWorkDst40* dst, float v) {
    int val = (int)v;
    dst->mI34 = val;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreI38(CScnEnvLgtCtrlWorkDst40* dst, float v) {
    int val = (int)v;
    dst->mI38 = val;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS04(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) {
    int val = (int)v;
    entry->field_0x04w = (short)val;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFB8(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) { entry->field_0xB8 = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFBC(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) { entry->field_0xBC = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFC0(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) { entry->field_0xC0 = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFC4(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) { entry->field_0xC4 = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFC8(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) { entry->field_0xC8 = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFCC(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) { entry->field_0xCC = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFD0(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) { entry->field_0xD0 = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS06(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) {
    int val = (int)v;
    entry->field_0x06w = (short)val;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS08(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) {
    int val = (int)v;
    entry->field_0x08w = (short)val;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS0A(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) {
    int val = (int)v;
    entry->field_0x0Aw = (short)val;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS0C(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) {
    int val = (int)v;
    entry->field_0x0Cw = (short)val;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS0E(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) {
    int i = (int)v;
    entry->field_0x0Ew = (short)i;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS10(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) {
    int val = (int)v;
    entry->field_0x10w = (short)val;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmf2StoreC8(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) { entry->field_0xC8 = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmf2StoreCC(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) { entry->field_0xCC = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmf2StoreD0(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) { entry->field_0xD0 = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmf2StoreD4(CScnEnvLgtCtrlLgtTypeEntry* entry, float v) { entry->field_0xD4 = v; }

void scnLgtInitWorkBlob(CScnEnvLgtCtrlWorkBlob* blob, u32 a, u32 b,
                                                    float f, u32 c) {
    blob->field_0x00 = a;
    blob->field_0x04 = b;
    blob->field_0x08 = b + 0x18;
    blob->field_0x1C = f;
    blob->field_0x18 = c;
}

// scnLgtSampleGradHermite (us-804cb8ec): sample self->field_0x1C against a 16-byte
// keyframe table (time + 3 values per entry, base at CScnEnvLgtCtrl+0x00 +
// grad->field_0x10): below the min bound returns the table's first value,
// above the max bound returns the last entry's first value, otherwise
// cubic-Hermite-interpolates between the flanking entries (prev.b/prev.a
// weighted by h10/h00, cur.a/cur.c by h01/h11) using the shared .sdata2
// coefficients; a sentinel float when no entry applies.
float CScnEnvLgtCtrlWorkBlob::scnLgtSampleGradHermite(const CScnEnvLgtCtrlGrad* grad) {
    f32* arr = (f32*)((u8*)field_0x00 + grad->field_0x10);
    if (field_0x1C <= grad->field_0x00) {
        return arr[1];
    }
    if (field_0x1C >= grad->field_0x04) {
        return ((CScnEnvLgtCtrlGrad16Entry*)arr)[grad->field_0x0A - 1].a;
    }
    // Advance one whole 0x10-byte keyframe: keeps the array-base register
    // distinct from the walking cursor register (retail r5 vs r4).
    CScnEnvLgtCtrlGrad16Entry* p = ((CScnEnvLgtCtrlGrad16Entry*)arr) + 1;
    for (int i = 1, n = grad->field_0x0A; i < n; i++) {
        // sample compared against the current entry's time (retail loads the
        // sample into f2 first)
        if (field_0x1C < p[0].time) {
            // denominator first: retail evaluates cur.time - prev.time
            // (f1) before the numerator, leaving the sample in f2
            f32 k;
            f32 denom = p[0].time - p[-1].time;
            f32 t = (field_0x1C - p[-1].time) / denom;
            f32 t2 = t * t;
            f32 t3 = t * t2;
            k = kHermiteThree * t2;
            f32 h00 = kLgtFadeOne + (kHermiteTwo * t3 - k);
            f32 h10 = t + (t3 - kHermiteTwo * t2);
            f32 h01 = kHermiteNegTwo * t3 + k;
            f32 h11 = t3 - t2;
            return p[-1].a * h00 + p[-1].b * h10 + p[0].a * h01 + p[0].c * h11;
        }
        p += 1;
    }
    return kLgtFadeZero;
}

// scnLgtSampleGradColor (us-804cb9dc): sample self->field_0x1C against the gradient
// table: color of the first entry below the min bound, of the last entry
// above the max bound, otherwise of the highest entry whose time is <= the
// sample; a sentinel float when no entry applies.
float CScnEnvLgtCtrlWorkBlob::scnLgtSampleGradColor(const CScnEnvLgtCtrlGrad* grad) {
    // Entry array base is the object's vtable pointer plus the gradient's
    // byte offset (retail reads this+0x00, not a data member).
    const CScnEnvLgtCtrlGradEntry* arr =
        (const CScnEnvLgtCtrlGradEntry*)((u8*)field_0x00 + grad->field_0x10);
    if (field_0x1C <= grad->field_0x00) {
        return arr[0].color;
    }
    if (field_0x1C >= grad->field_0x04) {
        // Byte-scaled index ((count-1)*8) so MWCC emits slwi 3 like retail.
        return arr[grad->field_0x0A - 1].color;
    }
    const CScnEnvLgtCtrlGradEntry* p = &arr[1];
    int n = grad->field_0x0A;
    for (int i = 1; i < n; i++, p++) {
        if (field_0x1C < p->time) {
            return p[-1].color;
        }
    }
    return kLgtFadeZero;
}
// scnLgtPushControlRows (us-804cba6c): push the four light-control sub-arrays
// (strides 0x30/0x3C/0x50/0x64, counts/bases in `data`) into the 0x40-byte
// destination rows selected by each item's +0x1E index. Items flagged with
// bit 0x10000 at +0x04 are dispatched: loops 1/2/4 through scnLgtSolveRowDirection
// (loop 2 pre-copies its +0x30 vec3 into dst+0x0C), loop 3 writes its fields
// directly before the dispatch.
void scnLgtPushControlRows(CScnEnvLgtCtrlWorkBlob* blob,
                                                   const CScnEnvLgtCtrlCtorCtl* data,
                                                   u8* dst) {
    // Retail stages loop-2/loop-4 vec3s through the blob's float slots at
    // +0x0C/+0x10/+0x14 before copying them into the destination rows.
    CScnEnvLgtCtrlWorkBlobF* wf = (CScnEnvLgtCtrlWorkBlobF*)blob;
    CScnEnvLgtCtrlWorkItem30* pA =
        (CScnEnvLgtCtrlWorkItem30*)((u8*)blob->field_0x00 + data->mBaseA);
    for (u32 i = 0; i < data->mCountA; i++, pA++) {
        if (pA->field_0x04 & 0x8000) {
            scnLgtSolveRowDirection(blob, (CScnEnvLgtCtrlWorkDst40*)(dst + pA->field_0x1E * 0x40),
                          (const CScnEnvLgtCtrlWorkItemHead*)pA,
                          kLgtFadeOne);
        }
    }
    CScnEnvLgtCtrlWorkItem3C* pB =
        (CScnEnvLgtCtrlWorkItem3C*)((u8*)blob->field_0x00 + data->mBaseB);
    for (u32 i = 0; i < data->mCountB; i++, pB++) {
        if (pB->field_0x04 & 0x8000) {
            CScnEnvLgtCtrlWorkDst40* d =
                (CScnEnvLgtCtrlWorkDst40*)(dst + pB->field_0x1E * 0x40);
            // Hoist the vec3 loads (retail order 0x38/0x34/0x30), stage them
            // through the blob's float slots, then copy word-wise into d.
            f32 vz = pB->field_0x38;
            f32 vy = pB->field_0x34;
            f32 vx = pB->field_0x30;
            wf->field_0x10 = vy;
            wf->field_0x0C = vx;
            d->field_0x10 = f32bits_ref(wf->field_0x10);
            wf->field_0x14 = vz;
            d->field_0x0C = f32bits_ref(wf->field_0x0C);
            d->field_0x14 = f32bits_ref(wf->field_0x14);
            scnLgtSolveRowDirection(blob, d, (const CScnEnvLgtCtrlWorkItemHead*)pB,
                          kLgtFadeOne);
        }
    }
    CScnEnvLgtCtrlWorkItem50* pC =
        (CScnEnvLgtCtrlWorkItem50*)((u8*)blob->field_0x00 + data->mBaseC);
    for (u32 i = 0; i < data->mCountC; i++, pC++) {
        if (pC->field_0x04 & 0x8000) {
            CScnEnvLgtCtrlWorkDst40* d =
                (CScnEnvLgtCtrlWorkDst40*)(dst + pC->field_0x1E * 0x40);
            u32 w30 = pC->field_0x30;
            u32 w34 = pC->field_0x34;
            d->field_0x00 = w30;
            d->field_0x04 = w34;
            d->field_0x08 = pC->field_0x38;
            d->field_0x28 = pC->field_0x48;
            d->field_0x2C = pC->field_0x4C;
            d->field_0x34 = pC->field_0x44;
            scnLgtSolveRowDirection(blob, d, (const CScnEnvLgtCtrlWorkItemHead*)pC,
                          kLgtFadeOne);
        }
    }
    // Loop 4 declares its cursor before the counter: retail allocates the
    // counter to r30 and the item pointer to r31 here (mirrored vs loops 1-3).
    CScnEnvLgtCtrlWorkItem64* pD =
        (CScnEnvLgtCtrlWorkItem64*)((u8*)blob->field_0x00 + data->mBaseD);
    u32 j = 0;
    while (j < data->mCountD) {
        if (pD->field_0x04 & 0x8000) {
            f32 vz = pD->field_0x4C;
            f32 vx = pD->field_0x44;
            f32 vy = pD->field_0x48;
            CScnEnvLgtCtrlWorkDst40* d =
                (CScnEnvLgtCtrlWorkDst40*)(dst + pD->field_0x1E * 0x40);
            wf->field_0x0C = vx;
            wf->field_0x10 = vy;
            wf->field_0x14 = vz;
            d->field_0x00 = pD->field_0x30;
            d->field_0x04 = pD->field_0x34;
            d->field_0x08 = pD->field_0x38;
            d->field_0x10 = f32bits_ref(wf->field_0x10);
            d->field_0x0C = f32bits_ref(wf->field_0x0C);
            d->field_0x14 = f32bits_ref(wf->field_0x14);
            d->field_0x28 = pD->field_0x54;
            d->field_0x2C = pD->field_0x58;
            d->field_0x30 = pD->field_0x60;
            d->field_0x34 = pD->field_0x50;
            d->field_0x38 = pD->field_0x5C;
            scnLgtSolveRowDirection(blob, d, (const CScnEnvLgtCtrlWorkItemHead*)pD,
                          kLgtNegOne);
        }
        pD++;
        j++;
    }
}

// scnLgtSolveRowDirection (us-804cbcb0): single work-entry refresh dispatched by
// scnLgtPushControlRows. Copies the item's position/scale front half into the
// destination row (word-wise), dispatches the item's member-function handlers
// through the two 12-byte ptmf tables selected by its u16 words at +0x1C
// (table 1, receives the scan cursor) and +0x08 (table 2, receives the
// destination row), then - when the handlers raised status bits 0-2 of the
// blob's +0x20 word - rebuilds the destination direction from the XYZ Euler
// triplet in dst+0x0C/+0x10/+0x14 via rotation matrices and normalization.
// Finally, when the item's flag word has bit 0x8000, the fade weight row is
// consulted: its low bit marks the destination dirty, otherwise it scales
// dst+0x24; the remaining block rescales the stored position vec3 by that
// weight (clamped to 1.0 when item bit 0x8 is set).
// Direct .sdata2 references (MWCC reloads these around the Sin/Cos calls
// like retail instead of caching them in nonvolatile FPRs).
#define kZero kLgtFadeZero
#define kOne kLgtFadeOne
void scnLgtSolveRowDirection(
    CScnEnvLgtCtrlWorkBlob* blob, CScnEnvLgtCtrlWorkDst40* dst,
    const CScnEnvLgtCtrlWorkItemHead* item, float f) {
    // Word-copy the item's vec3 (+0x08..0x10) and weight (+0x14).
    dst->field_0x18 = item->field_0x08;
    dst->field_0x1C = item->field_0x0C;
    dst->field_0x20 = item->field_0x10;
    dst->field_0x24 = item->field_0x14;

    const CScnEnvLgtCtrlWorkTable* tbl =
        (const CScnEnvLgtCtrlWorkTable*)((u8*)blob->field_0x08 +
                                         item->field_0x1C * 0xC);
    int count = tbl->count;
    const CScnEnvLgtCtrlLgtTypeItem* cur =
        (const CScnEnvLgtCtrlLgtTypeItem*)(blob->field_0x00 + tbl->offset);
    blob->field_0x20 = 0;
    for (int i = 0; i < count; i++, cur++) {
        (blob->*sLgtWorkBlobGradFuncs[cur->field_0x0C])((void*)cur);
        (blob->*sLgtWorkBlobSetters.mSlots[cur->field_0x08])(dst);
    }

    if (blob->field_0x20 & 7) {
    int applied = 0;
    nw4r::math::MTX34 rot;
    nw4r::math::MTX34 mtx;

    // X-axis rotation from dst+0x0C.
    f32 ang = u32tof32b(dst->field_0x0C);
    if (ang != kZero) {
        f32 s = nw4r::math::SinFIdx(kRadToSinFIdx[0] * ang);
        f32 c = nw4r::math::CosFIdx(kRadToSinFIdx[0] * ang);
        mtx._00 = kOne;
        mtx._01 = kZero;
        mtx._02 = kZero;
        mtx._03 = kZero;
        mtx._10 = kZero;
        mtx._11 = c;
        mtx._12 = -s;
        mtx._13 = kZero;
        mtx._20 = kZero;
        mtx._21 = s;
        mtx._22 = c;
        mtx._23 = kZero;
        applied = 1;
    }
    // Y-axis rotation from dst+0x10; concatenates onto any earlier rotation.
    ang = u32tof32b(dst->field_0x10);
    if (ang != kZero) {
        f32 s = nw4r::math::SinFIdx(kRadToSinFIdx[0] * ang);
        f32 c = nw4r::math::CosFIdx(kRadToSinFIdx[0] * ang);
        if (applied != 0) {
            rot._00 = c;
            rot._01 = kZero;
            rot._02 = s;
            rot._03 = kZero;
            rot._10 = kZero;
            rot._11 = kOne;
            rot._12 = kZero;
            rot._13 = kZero;
            rot._20 = -s;
            rot._21 = kZero;
            rot._22 = c;
            rot._23 = kZero;
            PSMTXConcat(rot, mtx, mtx);
        } else {
            mtx._00 = c;
            mtx._01 = kZero;
            mtx._02 = s;
            mtx._03 = kZero;
            mtx._10 = kZero;
            mtx._11 = kOne;
            mtx._12 = kZero;
            mtx._13 = kZero;
            mtx._20 = -s;
            mtx._21 = kZero;
            mtx._22 = c;
            mtx._23 = kZero;
            applied = 1;
        }
    }
    // Z-axis rotation from dst+0x14.
    ang = u32tof32b(dst->field_0x14);
    if (ang != kZero) {
        f32 s = nw4r::math::SinFIdx(kRadToSinFIdx[0] * ang);
        f32 c = nw4r::math::CosFIdx(kRadToSinFIdx[0] * ang);
        if (applied != 0) {
            rot._00 = c;
            rot._01 = -s;
            rot._02 = kZero;
            rot._03 = kZero;
            rot._10 = s;
            rot._11 = c;
            rot._12 = kZero;
            rot._13 = kZero;
            rot._20 = kZero;
            rot._21 = kZero;
            rot._22 = kOne;
            rot._23 = kZero;
            PSMTXConcat(rot, mtx, mtx);
        } else {
            mtx._00 = c;
            mtx._01 = -s;
            mtx._02 = kZero;
            mtx._03 = kZero;
            mtx._10 = s;
            mtx._11 = c;
            mtx._12 = kZero;
            mtx._13 = kZero;
            mtx._20 = kZero;
            mtx._21 = kZero;
            mtx._22 = kOne;
            mtx._23 = kZero;
            applied = 1;
        }
    }
    if (applied == 0) {
        PSMTXIdentity(mtx);
    }

    // Rotate the unit Z axis (the float argument) by the composed matrix and
    // normalize the result (falling back to the shared zero vector).
    nw4r::math::VEC3 vec;
    vec.x = kZero;
    vec.y = kZero;
    vec.z = f;
    nw4r::math::VEC3TransformNormal(&vec, &mtx, &vec);
    f32 lenSq = vec.x * vec.x + vec.y * vec.y + vec.z * vec.z;
    if (lenSq == kZero) {
        vec = *(nw4r::math::VEC3*)&ml::CVec3::zero;
    } else {
        PSVECNormalize((Vec*)&vec, (Vec*)&vec);
    }
    dst->field_0x0C = *(u32*)&vec.x;
    dst->field_0x10 = *(u32*)&vec.y;
    dst->field_0x14 = *(u32*)&vec.z;
    }

    // Fade-weight row update (item flag bit 0x8000).
    if (item->field_0x04 & 0x8000) {
        const CScnEnvLgtCtrlScanRow* row =
            (const CScnEnvLgtCtrlScanRow*)((u8*)blob->field_0x18 +
                                           item->field_0x20 * 0x14);
        if (row->weight & 1) {
            dst->field_0x3C |= 1;
            return;
        }
        dst->field_0x24 *= row->f;
    }

    // Rescale the stored position vec3 by the accumulated weight; when all
    // three components are zero the destination is marked done instead.
    f32 w = dst->field_0x24;
    if (w == kZero) {
        dst->field_0x3C |= 1;
        return;
    }
    if (dst->field_0x18 == 0 && dst->field_0x1C == 0 && dst->field_0x20 == 0) {
        dst->field_0x3C |= 1;
        return;
    }
    struct V { f32 x, y, z; } v;
    v.z = u32tof32b(dst->field_0x20) * w;
    v.y = u32tof32b(dst->field_0x1C) * w;
    v.x = u32tof32b(dst->field_0x18) * w;
    if (item->field_0x04 & 0x8) {
        // Clamp each component to the shared 1.0 ceiling.
        if (v.x > kOne) v.x = kOne;
        if (v.y > kOne) v.y = kOne;
        if (v.z > kOne) v.z = kOne;
    }
    dst->field_0x18 = f32bits_ref(v.x);
    dst->field_0x1C = f32bits_ref(v.y);
    dst->field_0x20 = f32bits_ref(v.z);
}
#undef kZero
#undef kOne

// scnLgtDispatchEntryEvents (us-804cc1b0): dispatch a light entry's event handlers.
// Guarded by the +0x14 bit 0x8 flag (bit 0x8000 cleared afterwards): the
// +0x16 index selects a 12-byte table (from the work blob's +0x08 base)
// whose u16 count and u32 offset locate the 0x14-byte item rows (offset
// from the blob's +0x00 base). Every item dispatches two member-function
// pointers (tables sLgtWorkBlobGradFuncs / sLgtWorkBlobStores, indexed by the item's
// +0x0C / +0x08 u16s) with the blob as `this`. Finally the +0xB8..+0xC4
// float quartet decides whether to set the +0x14 bit 0.
void scnLgtDispatchEntryEvents(CScnEnvLgtCtrlWorkBlob* blob, u8* entry) {
    CScnEnvLgtCtrlLgtTypeEntry* e = (CScnEnvLgtCtrlLgtTypeEntry*)entry;
    if (e->field_0x14 & 0x8) {
        // Fresh read-modify-write: retail reloads +0x14 and clears bit 0
        // (rlwinm 16,30), keeping it independent from the gate test above.
        e->field_0x14 = e->field_0x14 & ~1;
        CScnEnvLgtCtrlWorkTable* tbl = (CScnEnvLgtCtrlWorkTable*)(
            (u8*)blob->field_0x08 + e->field_0x16 * 0xC);
        u32 off = tbl->offset;
        u16 count = tbl->count;
        CScnEnvLgtCtrlLgtTypeItem* item =
            (CScnEnvLgtCtrlLgtTypeItem*)(blob->field_0x00 + off);
        for (u16 i = 0; i < count; i++) {
            (blob->*sLgtWorkBlobGradFuncs[item->field_0x0C])(item);
            (blob->*sLgtWorkBlobStores[item->field_0x08])(entry);
            item++;
        }
        f32 v = kLgtFadeZero;
        if ((e->field_0xB8 <= v && e->field_0xBC <= v && e->field_0xC0 <= v) ||
            e->field_0xC4 <= v) {
            e->field_0x14 |= 1;
        }
    }
}


// to the tables' single-argument member-pointer type (the retail call sites
// pass one argument), so MWCC keeps the tables in .bss and materializes the
// 12-byte constants in .data, filling the tables from the TU's static
// initializer (__sinit_\CScnEnvLgtCtrl_cpp).
// The first table keeps its retail .bss symbol span (0xB8 = 15 slots + the
// 4-byte alignment tail MWCC leaves before the next table); the tail is not
// part of the initialiser and stays zero.
CScnEnvLgtCtrlWorkDispatchTable sLgtWorkBlobSetters = {
    {
        (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetF18,
        (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetF1C,
        (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetF20,
        (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetF24,
        (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF0,
        (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF4,
        (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF8,
        (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetSelf0C,
        (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetSelf10,
        (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetSelf14,
        (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF28,
        (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF2C,
        (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF30,
        (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreI34,
        (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreI38},
    0,
};

CScnEnvLgtCtrlWorkBlobFn sLgtWorkBlobStores[18] = {
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS04,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFB8,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFBC,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFC0,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFC4,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFC8,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFCC,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFD0,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS06,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS08,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS0A,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS0C,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS0E,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS10,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmf2StoreC8,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmf2StoreCC,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmf2StoreD0,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmf2StoreD4,
};

CScnEnvLgtCtrlWorkBlobFn sLgtWorkBlobGradFuncs[2] = {
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtSampleGradHermite,
    (CScnEnvLgtCtrlWorkBlobFn)&CScnEnvLgtCtrlWorkBlob::scnLgtSampleGradColor,
};
// [.rodata] 0x805244C0-0x805244E0: lookup tables (the four RTTI type-name
// strings ahead of them at 0x80524468..0x805244C0 are compiler-emitted).
const u32 sLgtTargetModeTable[4] = { 4, 5, 6, 0 };
const u32 sLgtTargetMaskTable[4] = { 4, 8, 16, 32 };

// [.sdata] 0x80663AE8-0x80663B20 (0x38): 4 blend bounds + 4 compiler-emitted
// RTTI locators + gErrMesInitFlag.

extern "C" u32 lbl_sd_12[2] = { 0x01000000, 0x00000000 };



// [.sdata2] 0x8066B058-0x8066B088
const float kLgtFadeWeight = 0.10000000149011612f;
const float kLgtFadeZero = 0.0f;
const float kLgtFadeOne = 1.0f;
const f64 kFadeIntToF64Magic = 4503601774854144.0;
const float kHermiteTwo = 2.0f;   // t^2 coef in h10
const float kHermiteThree = 3.0f;   // t^3 coef in h00
const float kHermiteNegTwo = -2.0f;   // t^3 coef in h01
const float kLgtNegOne = -1.0f;
const f32 kRadToSinFIdx[2] = {40.7436637878418f, 0.0f};
