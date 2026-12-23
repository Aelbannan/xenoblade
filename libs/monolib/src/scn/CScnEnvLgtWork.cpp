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
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"  // getScnG3dRoot / CScn::getFrameDelta queries
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "monolib/scn/CScnBloom.hpp"
#include "monolib/math/CVec4.hpp"       // ml::CVec4 (scnLgtDispatchEnv slot/walk vecs)
#include "monolib/scn/code_804BF59C.hpp"  // CScnEnvLgtData (mAmbColorBase / mFlags)
#include "monolib/util/MemManager.hpp"    // mtl::MemManager (allocate / deallocate)
#include "monolib/util/reslist.hpp"       // reslist<T> (embedded light-item list)

// scnLgtBuildHeader (us-804cad04): build a compact light header from a source
// blob: copy the u16 words, copy five float rows of dst->field_0x12
// elements from src->field_0x28, then for each of the two light entries
// selected by src->field_0x00 bits 0/1 push the pointer pair (src +0x04 ->
// dst +0x18, base + src +0x0C -> dst +0x20) and, when source bits 3/4 are
// set, record the running base+0x58 offset into dst +0x28/+0x2C (advancing
// it by count * (dst->field_0x18[i] + 1) * 4). Source bit 2 sets dst flag
// 0x8.
void CScnEnvLgtCtrlLgtTypeEntry::scnLgtBuildHeader(const CScnEnvLgtCtrlLgtSrc* src, u32 base) {
    this->field_0x00 = (u16)src->field_0x00;
    this->field_0x02 = src->field_0x14;
    this->field_0x04w = src->field_0x16;
    this->field_0x06w = src->field_0x18;
    this->field_0x08w = src->field_0x1A;
    this->field_0x0Aw = src->field_0x1C;
    this->field_0x0Cw = src->field_0x1E;
    this->field_0x0Ew = src->field_0x20;
    this->field_0x10w = src->field_0x22;
    this->field_0x12w = src->field_0x24;
    this->field_0x14 = 0;
    this->field_0x16 = src->field_0x26;
    for (int r = 0; r < 5; r++) {
        for (int i = 0; i < this->field_0x12w; i++) {
            this->field_0x38[r][i] = src->field_0x28[i];
        }
    }
    u32 off = base + src->field_0x58;
    for (int i = 0; i < 2; i++) {
        if (src->field_0x00 & (1u << i)) {
            this->field_0x14 |= (u16)(2u << i);
            this->field_0x18[i] = src->field_0x04[i];
            this->field_0x20[i] = reinterpret_cast<CScnEnvLgtCtrlFadeList*>(base + src->field_0x0C[i]);
            if (src->field_0x00 & 0x8) {
                this->field_0x14 |= 0x10;
                this->field_0x28[i][0] = reinterpret_cast<f32*>(off);
                off += this->field_0x12w * (this->field_0x18[i] + 1) * 4;
            }
            if (src->field_0x00 & 0x10) {
                this->field_0x14 |= 0x20;
                this->field_0x28[i][1] = reinterpret_cast<f32*>(off);
                off += this->field_0x12w * (this->field_0x18[i] + 1) * 4;
            }
        }
    }
    if (src->field_0x00 & 0x4) {
        this->field_0x14 |= 0x8;
    }
}

// scnLgtFillTargetBack (us-804caec0): fill a light target's config from the
// 0xd8-byte entry. Bit 0 of the +0x14 control flags rejects the update; the
// +0x04 switch picks the 4-word config at +0x5C..0x68, +0x58 gets the
// rodata table word for +0x06, and CScnBlend::setHalfSize toggles the +0x54 flag
// from +0x08. When bits 1-2 of +0x14 are set, blend the selected source row
// (entry + row*0x20 + 0x38, count = +0x12) into the dst row at +0xB8 with
// the constant weight; a dst[3] above the .sdata2 sentinel still returns 0.
// Finally copy dst[0..3] and dst[5..7] as u32 bit patterns to +0x38/+0x48.
int CScnEnvLgtCtrlLgtTypeEntry::scnLgtFillTargetBack(CScnBlend* out, int row) {
    // Blend temps are declared at their first use below.
    if (this->field_0x14 & 1) return 0;
    switch (this->field_0x04w) {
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
    out->field_0x58 = sLgtTargetModeTable[this->field_0x06w];
    out->setHalfSize(this->field_0x08w != 0);
    f32* dst = this->field_0xB8_row;
    if (this->field_0x14 & 0x6) {
        f32* src;
        f32 f1 = 0.1f;
        src = (f32*)((u8*)this + row * 0x20);
        int i = 0;
        while (i < this->field_0x12w) {
            // Load the source value first, then the current row value
            // (retail keeps both live in separate registers across the
            // blend).
            f32 s = src[i + 0x0E];
            f32 d = dst[i];
            dst[i] = d + f1 * (s - d);
            i++;
        }
        if (dst[3] <= 0.0f) {
            return 0;
        }
    }
    out->mRect.color = ml::CCol4(dst[0], dst[1], dst[2], dst[3]);
    out->mRect.tint = ml::CCol3(dst[4], dst[5], dst[6]);
    return 1;
}

// scnLgtFillTargetFront (us-804cb0d4): sibling of scnLgtFillTargetBack writing the target's
// front half. Bit 0 of +0x14 rejects; the +0x04 switch picks the +0x34..0x40
// config; +0x14/+0x28/+0x44 come from the two rodata tables (+0x0A/+0x0C via
// C0, +0x10 via D0) and +0x20 from +0x0E. The same row blend runs on bits
// 1-2 of +0x14, then dst[0..3] go to +0x00 as u32 bit patterns, dst[5] to
// +0x24 as a float, dst[6] to +0x21 as a byte (int-cast) and, when +0x02 is
// 3, dst[7]/dst[8] to +0x11/+0x10 as bytes.
int CScnEnvLgtCtrlLgtTypeEntry::scnLgtFillTargetFront(CScnBloomBase* out, int row) {
    if (this->field_0x14 & 1) return 0;
    switch (this->field_0x04w) {
    case 0:
        out->mUnk34 = 1;
        out->mUnk38 = 4;
        out->mUnk3C = 5;
        out->mUnk40 = 0;
        break;
    case 1:
        out->mUnk34 = 1;
        out->mUnk38 = 4;
        out->mUnk3C = 1;
        out->mUnk40 = 0;
        break;
    case 2:
        out->mUnk34 = 3;
        out->mUnk38 = 4;
        out->mUnk3C = 5;
        out->mUnk40 = 0;
        break;
    case 3:
        out->mUnk34 = 1;
        out->mUnk38 = 3;
        out->mUnk3C = 0;
        out->mUnk40 = 0;
        break;
    }
    f32* dst = this->field_0xB8_row;
    out->mTexFormat = sLgtTargetModeTable[this->field_0x0Aw];
    out->mBlurSamples = sLgtTargetModeTable[this->field_0x0Cw];
    out->mUnk44 = sLgtTargetMaskTable[this->field_0x10w];
    out->mEnabled = (u8)this->field_0x0Ew;
    if (this->field_0x14 & 0x6) {
        f32* src;
        f32 f1 = 0.1f;
        src = (f32*)((u8*)this + row * 0x20);
        int i = 0;
        while (i < this->field_0x12w) {
            // Load the source value first, then the current row value
            // (retail keeps both live in separate registers across the
            // blend).
            f32 s = src[i + 0x0E];
            f32 d = dst[i];
            dst[i] = d + f1 * (s - d);
            i++;
        }
        if (dst[3] <= 0.0f) {
            return 0;
        }
    }
    out->mColor = ml::CCol4(dst[0], dst[1], dst[2], dst[3]);
    out->mThreshold = dst[4];
    out->mRenderMode = (u8)(int)dst[5];
    if (this->field_0x02 == 3) {
        out->mFilterType = (u8)(int)dst[6];
        out->mBlendMode = (u8)(int)dst[7];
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
void CScnEnvLgtCtrlLgtTypeEntry::scnLgtEvalSlotFade(u32 time, int idx, float val) {
    int changed = 0;
    if (idx != 0) {
        if (field_0x14 & (0x10 << (idx - 1))) {
            field_0x14 |= 0x8000;
            changed = 1;
        }
    } else if ((field_0x14 & 0x8000) && 1.0f == val) {
        field_0x14 &= ~0x8000;
    }

    for (int layer = 0; layer < 2; layer++) {
        if (!(field_0x14 & (2 << layer))) {
            continue;
        }
        CScnEnvLgtCtrlFadeList* list = field_0x20[layer];
        // The last curve entry whose start time has passed.
        CScnEnvLgtCtrlFadeCurve* cur = nullptr;
        CScnEnvLgtCtrlFadeCurve* prev = nullptr;
        int pos = 0;
        CScnEnvLgtCtrlFadeCurve* entry = list->mEntries;
        for (int i = 0; i < field_0x18[layer]; i++) {
            if (entry->mStart * 60 > (int)time) {
                break;
            }
            prev = cur;
            cur = entry;
            pos++;
            entry++;
        }
        if (cur != nullptr) {
            if ((cur->mStart + cur->mEnd) * 60 > (int)time) {
                // Inside the entry: blend from the previous row toward it.
                f32 rest = (f32)((cur->mStart + cur->mEnd) * 60 - (int)time) / (f32)(cur->mEnd * 60);
                f32 done = 1.0f - rest;
                for (int i = 0; i < field_0x12w; i++) {
                    field_0x38[layer][i] = done * cur->mVals[i];
                }
                if (prev != nullptr) {
                    for (int i = 0; i < field_0x12w; i++) {
                        field_0x38[layer][i] += rest * prev->mVals[i];
                    }
                } else {
                    for (int i = 0; i < field_0x12w; i++) {
                        field_0x38[layer][i] += rest * list->mDefaults[i];
                    }
                }
                if (changed) {
                    f32* curRow;
                    f32* prevRow = *(field_0x28[layer] + idx - 1);
                    curRow = prevRow + pos * field_0x12w;
                    if (prev != nullptr) {
                        prevRow += (pos - 1) * field_0x12w;
                    }
                    for (int i = 0; i < field_0x12w; i++) {
                        field_0x38[layer][i] = rest * prevRow[i] + done * curRow[i];
                    }
                }
            } else {
                for (int i = 0; i < field_0x12w; i++) {
                    field_0x38[layer][i] = cur->mVals[i];
                }
                if (changed) {
                    f32* row = *(field_0x28[layer] + idx - 1) + pos * field_0x12w;
                    for (int i = 0; i < field_0x12w; i++) {
                        field_0x38[layer][i] = row[i];
                    }
                }
            }
        } else {
            for (int i = 0; i < field_0x12w; i++) {
                field_0x38[layer][i] = list->mDefaults[i];
            }
            if (changed) {
                f32* row = *(field_0x28[layer] + idx - 1);
                for (int i = 0; i < field_0x12w; i++) {
                    field_0x38[layer][i] = row[i];
                }
            }
        }
        if (field_0x14 & 0x8000) {
            // Active fade: cross-blend the row with the saved one.
            for (int i = 0; i < field_0x12w; i++) {
                field_0x38[layer][i] = val * field_0x38[layer][i] + (1.0f - val) * field_0x38[layer + 2][i];
            }
        }
    }
}

// copy previous-frame light rows (0x38/0x58) to the current frame (0x78/0x98);
// -inline noauto keeps the retail out-of-line call sites intact.
void CScnEnvLgtCtrlLgtTypeEntry::scnLgtCopyPrevRows() {
    for (int i = 0; i < field_0x12w; i++) {
        field_0x38[2][i] = field_0x38[0][i];
        field_0x38[3][i] = field_0x38[1][i];
    }
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetF18(CScnEnvLgtCtrlWorkDst40* dst, float v) {
    dst->mColor.r = v;
    field_0x20 |= 0x8;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetF1C(CScnEnvLgtCtrlWorkDst40* dst, float v) {
    dst->mColor.g = v;
    field_0x20 |= 0x8;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetF20(CScnEnvLgtCtrlWorkDst40* dst, float v) {
    dst->mColor.b = v;
    field_0x20 |= 0x8;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetF24(CScnEnvLgtCtrlWorkDst40* dst, float v) {
    dst->mWeight = v;
    field_0x20 |= 0x8;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF0(CScnEnvLgtCtrlWorkDst40* dst, float v) { dst->mPos.x = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF4(CScnEnvLgtCtrlWorkDst40* dst, float v) { dst->mPos.y = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF8(CScnEnvLgtCtrlWorkDst40* dst, float v) { dst->mPos.z = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetSelf0C(CScnEnvLgtCtrlWorkDst40* dst, float v) {
    mRot.x = v;
    field_0x20 |= 0x1;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetSelf10(CScnEnvLgtCtrlWorkDst40* dst, float v) {
    mRot.y = v;
    field_0x20 |= 0x2;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetSelf14(CScnEnvLgtCtrlWorkDst40* dst, float v) {
    mRot.z = v;
    field_0x20 |= 0x4;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF28(CScnEnvLgtCtrlWorkDst40* dst, float v) { dst->mAttnRef = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF2C(CScnEnvLgtCtrlWorkDst40* dst, float v) { dst->mAttnRefBright = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF30(CScnEnvLgtCtrlWorkDst40* dst, float v) { dst->mCutoff = v; }

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreI34(CScnEnvLgtCtrlWorkDst40* dst, float v) {
    int val = (int)v;
    dst->mAttnFn = (GXDistAttnFn)val;
}

void CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreI38(CScnEnvLgtCtrlWorkDst40* dst, float v) {
    int val = (int)v;
    dst->mSpotFn = (GXSpotFn)val;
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

void scnLgtInitWorkBlob(CScnEnvLgtCtrlWorkBlob* blob, const u8* resource, const CScnEnvLgtCtrlLgtLimit* animCtl,
                        float time, const CScnEnvLgtCtrlLgtItem20* items) {
    blob->mResource = resource;
    blob->mAnimCtl = animCtl;
    blob->mTables = animCtl->mTables;
    blob->mTime = time;
    blob->mItems = items;
}

// scnLgtSampleGradHermite (us-804cb8ec): sample self->mTime against a 16-byte
// keyframe table (time + 3 values per entry, base at CScnEnvLgtCtrl+0x00 +
// grad->field_0x10): below the min bound returns the table's first value,
// above the max bound returns the last entry's first value, otherwise
// cubic-Hermite-interpolates between the flanking entries (prev.b/prev.a
// weighted by h10/h00, cur.a/cur.c by h01/h11) using the shared .sdata2
// coefficients; a sentinel float when no entry applies.
float CScnEnvLgtCtrlWorkBlob::scnLgtSampleGradHermite(const CScnEnvLgtCtrlGrad* grad) {
    const f32* arr = (const f32*)(mResource + grad->field_0x10);
    if (mTime <= grad->field_0x00) {
        return arr[1];
    }
    if (mTime >= grad->field_0x04) {
        return ((const CScnEnvLgtCtrlGrad16Entry*)arr)[grad->field_0x0A - 1].a;
    }
    // Advance one whole 0x10-byte keyframe: keeps the array-base register
    // distinct from the walking cursor register (retail r5 vs r4).
    const CScnEnvLgtCtrlGrad16Entry* p = ((const CScnEnvLgtCtrlGrad16Entry*)arr) + 1;
    for (int i = 1, n = grad->field_0x0A; i < n; i++) {
        // sample compared against the current entry's time (retail loads the
        // sample into f2 first)
        if (mTime < p[0].time) {
            // denominator first: retail evaluates cur.time - prev.time
            // (f1) before the numerator, leaving the sample in f2
            f32 denom = p[0].time - p[-1].time;
            f32 t = (mTime - p[-1].time) / denom;
            f32 t2 = t * t;
            f32 t3 = t * t2;
            f32 h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
            f32 h10 = t3 - 2.0f * t2 + t;
            f32 h01 = -2.0f * t3 + 3.0f * t2;
            f32 h11 = t3 - t2;
            return p[-1].a * h00 + p[-1].b * h10 + p[0].a * h01 + p[0].c * h11;
        }
        p += 1;
    }
    return 0.0f;
}

// scnLgtSampleGradColor (us-804cb9dc): sample self->mTime against the gradient
// table: color of the first entry below the min bound, of the last entry
// above the max bound, otherwise of the highest entry whose time is <= the
// sample; a sentinel float when no entry applies.
float CScnEnvLgtCtrlWorkBlob::scnLgtSampleGradColor(const CScnEnvLgtCtrlGrad* grad) {
    // Entry array base is the object's vtable pointer plus the gradient's
    // byte offset (retail reads this+0x00, not a data member).
    const CScnEnvLgtCtrlGradEntry* arr =
        (const CScnEnvLgtCtrlGradEntry*)(mResource + grad->field_0x10);
    if (mTime <= grad->field_0x00) {
        return arr[0].color;
    }
    if (mTime >= grad->field_0x04) {
        // Byte-scaled index ((count-1)*8) so MWCC emits slwi 3 like retail.
        return arr[grad->field_0x0A - 1].color;
    }
    const CScnEnvLgtCtrlGradEntry* p = &arr[1];
    int n = grad->field_0x0A;
    for (int i = 1; i < n; i++, p++) {
        if (mTime < p->time) {
            return p[-1].color;
        }
    }
    return 0.0f;
}
// scnLgtPushControlRows (us-804cba6c): push the four light-control sub-arrays
// (strides 0x30/0x3C/0x50/0x64, counts/bases in `data`) into the 0x40-byte
// destination rows selected by each item's +0x1E index. Items flagged with
// bit 0x10000 at +0x04 are dispatched: loops 1/2/4 through scnLgtSolveRowDirection
// (loop 2 pre-copies its +0x30 vec3 into dst+0x0C), loop 3 writes its fields
// directly before the dispatch.
void scnLgtPushControlRows(CScnEnvLgtCtrlWorkBlob* blob,
                                                   const CScnEnvLgtCtrlCtorCtl* data,
                                                   CScnEnvLgtCtrlWorkDst40* dst) {
    const CScnEnvLgtCtrlLgtEntry30* pA =
        (const CScnEnvLgtCtrlLgtEntry30*)(blob->mResource + data->mBaseA);
    for (u32 i = 0; i < data->mCountA; i++, pA++) {
        if (pA->mLight.flags & 0x8000) {
            scnLgtSolveRowDirection(blob, &dst[pA->mLight.entry40],
                          &pA->mLight,
                          1.0f);
        }
    }
    const CScnEnvLgtCtrlLgtEntry3C* pB =
        (const CScnEnvLgtCtrlLgtEntry3C*)(blob->mResource + data->mBaseB);
    for (u32 i = 0; i < data->mCountB; i++, pB++) {
        if (pB->mLight.flags & 0x8000) {
            CScnEnvLgtCtrlWorkDst40* d =
                &dst[pB->mLight.entry40];
            blob->setRot(pB->mDir);
            d->mDir = blob->mRot;
            scnLgtSolveRowDirection(blob, d, &pB->mLight,
                          1.0f);
        }
    }
    const CScnEnvLgtCtrlLgtEntry50* pC =
        (const CScnEnvLgtCtrlLgtEntry50*)(blob->mResource + data->mBaseC);
    for (u32 i = 0; i < data->mCountC; i++, pC++) {
        if (pC->mPoint.mLight.flags & 0x8000) {
            CScnEnvLgtCtrlWorkDst40* d =
                &dst[pC->mPoint.mLight.entry40];
            d->mPos = pC->mPoint.mPos;
            d->mAttnRef = pC->attnRef;
            d->mAttnRefBright = pC->attnRefBright;
            d->mAttnFn = pC->attnFn;
            scnLgtSolveRowDirection(blob, d, &pC->mPoint.mLight,
                          1.0f);
        }
    }
    // Loop 4 declares its cursor before the counter: retail allocates the
    // counter to r30 and the item pointer to r31 here (mirrored vs loops 1-3).
    const CScnEnvLgtCtrlLgtEntry64* pD =
        (const CScnEnvLgtCtrlLgtEntry64*)(blob->mResource + data->mBaseD);
    u32 j = 0;
    while (j < data->mCountD) {
        if (pD->mPoint.mLight.flags & 0x8000) {
            CScnEnvLgtCtrlWorkDst40* d =
                &dst[pD->mPoint.mLight.entry40];
            blob->setRot(pD->mDir);
            d->mPos = pD->mPoint.mPos;
            d->mDir = blob->mRot;
            d->mAttnRef = pD->attnRef;
            d->mAttnRefBright = pD->attnRefBright;
            d->mCutoff = pD->cutoff;
            d->mAttnFn = pD->attnFn;
            d->mSpotFn = pD->spotFn;
            scnLgtSolveRowDirection(blob, d, &pD->mPoint.mLight,
                          -1.0f);
        }
        j++;
        pD++;
    }
}

// scnLgtSolveRowDirection (us-804cbcb0): animate one light row. The row starts
// from the light's default colour and intensity, runs the tracks of its handler
// list, turns the animated Euler angles (degrees already converted by the
// tracks) into a direction and multiplies the colour by the intensity. `f` is
// the length of the unrotated Z axis: 1, or -1 for spot lights.
void scnLgtSolveRowDirection(CScnEnvLgtCtrlWorkBlob* blob, CScnEnvLgtCtrlWorkDst40* dst,
                             const CScnEnvLgtCtrlLgtEntry* item, float f) {
    dst->mColor = item->mColor;
    dst->mWeight = item->weight;

    const CScnEnvLgtCtrlWorkTable* tbl = &blob->mTables[item->handler];
    const CScnEnvLgtCtrlGrad* cur = (const CScnEnvLgtCtrlGrad*)(blob->mResource + tbl->offset);
    int count = tbl->count;
    blob->field_0x20 = 0;
    for (int i = 0; i < count; i++, cur++) {
        (blob->*sLgtWorkBlobSetters[cur->field_0x08])(dst, (blob->*sLgtWorkBlobGradFuncs[cur->field_0x0C])(cur));
    }

    if (blob->field_0x20 & 7) {
        ml::CMat34 mtx;
        int rotCount = 0;
        if (blob->mRot.x) {
            mtx.setRotX(blob->mRot.x);
            rotCount++;
        }
        if (blob->mRot.y) {
            if (rotCount) {
                mtx.addRotY(blob->mRot.y);
            } else {
                mtx.setRotY(blob->mRot.y);
                rotCount++;
            }
        }
        if (blob->mRot.z) {
            if (rotCount) {
                mtx.addRotZ(blob->mRot.z);
            } else {
                mtx.setRotZ(blob->mRot.z);
                rotCount++;
            }
        }
        if (rotCount == 0) {
            mtx.setUnit();
        }
        ml::CVec3 dir(0.0f, 0.0f, f);
        nw4r::math::VEC3TransformNormal(dir, mtx, dir);
        dir.normalizeSub();
        dst->mDir = dir;
    }

    dst->mFlags &= ~1;
    if (item->flags & 0x10000) {
        const CScnEnvLgtCtrlLgtItem20* row = &blob->mItems[item->sel20];
        if (row->mFlags.test(1)) {
            dst->mFlags |= 1;
            return;
        }
        dst->mWeight *= row->f;
    }

    f32 weight = dst->mWeight;
    if (weight == 0.0f ||
        (dst->mColor.r == 0.0f && dst->mColor.g == 0.0f && dst->mColor.b == 0.0f)) {
        dst->mFlags |= 1;
    } else {
        ml::CCol3 col = dst->mColor * dst->mWeight;
        if (blob->field_0x20 & 8) {
            if (col.r > 1.0f) col.r = 1.0f;
            if (col.g > 1.0f) col.g = 1.0f;
            if (col.b > 1.0f) col.b = 1.0f;
        }
        dst->mColor = col;
    }
}

// scnLgtDispatchEntryEvents (us-804cc1b0): dispatch a light entry's event handlers.
// Guarded by the +0x14 bit 0x8 flag (bit 0x8000 cleared afterwards): the
// +0x16 index selects a 12-byte table (from the work blob's +0x08 base)
// whose u16 count and u32 offset locate the 0x14-byte item rows (offset
// from the blob's +0x00 base). Every item dispatches two member-function
// pointers (tables sLgtWorkBlobGradFuncs / sLgtWorkBlobStores, indexed by the item's
// +0x0C / +0x08 u16s) with the blob as `this`. Finally the +0xB8..+0xC4
// float quartet decides whether to set the +0x14 bit 0.
void scnLgtDispatchEntryEvents(CScnEnvLgtCtrlWorkBlob* blob, CScnEnvLgtCtrlLgtTypeEntry* e) {
    if (e->checkFlag(8)) {
        // Fresh read-modify-write: retail reloads +0x14 and clears bit 0
        // (rlwinm 16,30), keeping it independent from the gate test above.
        e->field_0x14 &= ~1;
        const CScnEnvLgtCtrlWorkTable* tbl = &blob->mTables[e->field_0x16];
        const CScnEnvLgtCtrlGrad* item =
            (const CScnEnvLgtCtrlGrad*)(blob->mResource + tbl->offset);
        int count = tbl->count;
        for (int i = 0; i < count; i++, item++) {
            (blob->*sLgtWorkBlobStores[item->field_0x08])(e, (blob->*sLgtWorkBlobGradFuncs[item->field_0x0C])(item));
        }
        if ((e->field_0xB8 <= 0.0f && e->field_0xBC <= 0.0f && e->field_0xC0 <= 0.0f) ||
            e->field_0xC4 <= 0.0f) {
            e->field_0x14 |= 1;
        }
    }
}


// Handler tables of the animation tracks; the static initializer fills them.
CScnEnvLgtCtrlSetter sLgtWorkBlobSetters[15] = {
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetF18,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetF1C,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetF20,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetF24,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF0,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF4,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF8,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetSelf0C,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetSelf10,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfSetSelf14,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF28,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF2C,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreF30,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreI34,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreI38,
};

CScnEnvLgtCtrlSetter sLgtWorkBlobStores[18] = {
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS04,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFB8,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFBC,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFC0,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFC4,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFC8,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFCC,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreFD0,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS06,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS08,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS0A,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS0C,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS0E,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmfStoreS10,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmf2StoreC8,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmf2StoreCC,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmf2StoreD0,
    (CScnEnvLgtCtrlSetter)&CScnEnvLgtCtrlWorkBlob::scnLgtPtmf2StoreD4,
};

CScnEnvLgtCtrlSampler sLgtWorkBlobGradFuncs[2] = {
    (CScnEnvLgtCtrlSampler)&CScnEnvLgtCtrlWorkBlob::scnLgtSampleGradHermite,
    (CScnEnvLgtCtrlSampler)&CScnEnvLgtCtrlWorkBlob::scnLgtSampleGradColor,
};
// [.rodata] 0x805244C0-0x805244E0: lookup tables (the four RTTI type-name
// strings ahead of them at 0x80524468..0x805244C0 are compiler-emitted).
const u32 sLgtTargetModeTable[4] = { 4, 5, 6, 0 };
const u32 sLgtTargetMaskTable[4] = { 4, 8, 16, 32 };

// [.sdata] 0x80663AE8-0x80663B20 (0x38): 4 blend bounds + 4 compiler-emitted
// RTTI locators + gErrMesInitFlag.

extern "C" u32 lbl_sd_12[2] = { 0x01000000, 0x00000000 };
