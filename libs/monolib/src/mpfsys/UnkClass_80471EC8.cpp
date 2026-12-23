// Auto-scaffolded catalog TU for monolib/src/mpfsys/UnkClass_80471EC8
// Replace stubs with high-level C/C++ during decomp.

#include "monolib/mpfsys/UnkClass_80471EC8.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/mpfsys/MPFDrawDisplayList.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CQuat.hpp"
#include <harness_catalog.h>

#include <revolution/GX.h>
#include <revolution/mtx/mtx.h>
#include <revolution/mtx/vec.h>
#include <revolution/os/OSCache.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <nw4r/db/db_assert.h>
#include <nw4r/g3d/g3d_state.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_restex.h>
#include "monolib/math/CVec3.hpp"
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }

// mpfsys render-state globals (SDA-relative linker symbols). Plain
// global-scope externs - MWCC does not mangle global-scope variable names,
// so they emit the exact retail lbl_eu_* symbols without extern "C".
// Ambient-color / key-color globals used by func_80474E24/E68/74DAC. The
// effective compiled header (libs/monolib/include/...) does not declare
// these, so they are declared here like the other lbl_* externs in this file.

// [.sdata2] 0x8066A728: shared billboard corner count (retail value 32).
// Definition: the canonical declaration lives in the owning mpfsys header.
extern const s32 MpfBillboardCount = 32;
extern const u32 MpfBillboardIndexMask = 0x1F;
extern const f32 MpfBillboardInvCount = 0.03125f;

// Panic file-name / message strings (retail rodata).

// Per-view render state shared by the layer draw path. MpfMapResFile holds
// the active map ResFile handle table (indexed by texture slot),
// sBillboardCornerTable the per-view display-list offset table (12-byte entries),
// and sMpfProbeRefVec3 the scratch camera block used by pushLayerDraw.
extern u8 sMpfProbeRefVec3[];

// sdata2 constants used by the five functions below.
// Random-scale float constants (defined at the bottom of this TU).
extern f32 sMpfWobbleScale;
extern f32 sMpfJitterScale;

// nw4r assertion strings for setupMapTexture.

// Retail-named imports. These resolve against retail symbols (Scn_HasCamItem is
// defined in scn/CScn.cpp, func_80477F80 in MPFDrawDisplayList.cpp,
// pushLayerDraw is still retail at 0x80474064); extern "C" keeps the call-site
// relocs verbatim (MWCC would otherwise re-mangle the `__` names with the
// parameter encoding).
// Current-scene getter (scn TU) and its env-light controller push.
// Layer-draw push: UnkClass_80471EC8::pushLayerDraw (defined below), called
// on the map descriptor with (frame+0x9C, slotChain, drawCfg, scale) from submitDraw.





// Map descriptor overlay: +0x10 is the display-list sub-count used both as the
// gate and as the byte offset to the per-layer list array.
struct MpfsysDescFCC {
    u8 field_0x0[0x10];
    u32 field_0x10;
};

// View frame returned by Scn_HasCamItem; +0x9C is handed to the layer draws,
// +0x1E0 holds the layer scale (mirrors UnkViewFrame in code_8047BB54.cpp).
struct MpfsysViewFrame {
    u8 field_0x0[0x9C];
    u8 field_0x9C[0x1E0 - 0x9C];
    f32 field_0x1E0;
};

// ResFile/camera state tail of UnkClass_80471EC8 (offsets recovered from
// func_80471FCC / func_80471EC8). The compiled class header has no fields.
class CView;
struct MpfsysResState {
    u8 field_0x0[0x2E08];
    CScn* field_0x2E08; // scene (CScn::findViewCamera receiver)
    CView* field_0x2E0C; // view (CScn::findViewCamera arg)
    u8 field_0x2E10;
};

// ResFile container header: magic ('MPFF'), revision, and the relative
// offset + sub-count that gate the ResFile bind.
struct MpfsysResDesc {
    u32 field_0x0; // +0x00 magic
    u32 field_0x4; // +0x04 revision
    u8 field_0x8[0x14 - 0x8];
    u32 field_0x14; // +0x14 relative offset to ResFile data
    u32 field_0x18; // +0x18 sub-count gate
};

// Local layout overlay for the tail of UnkClass_80471EC8 (offsets recovered
// from func_8047230C). The class header shipped with the scaffold has no
// fields, so the layer-scale state is described here instead.
struct MpfsysLayerScaleState {
    u8 field_0x0[0x2DFC];
    f32 field_0x2DFC;
    f32 field_0x2E00;
};

// Local layout overlay for the layer-colour triple at 0x2DE0 and the mode
// field at 0x2E04 (offsets recovered from func_80472870). Same rationale as
// MpfsysLayerScaleState: the compiled class header has no fields.
struct MpfsysLayerColorState {
    u8 field_0x0[0x2DE0];
    f32 field_0x2DE0;
    f32 field_0x2DE4;
    f32 field_0x2DE8;
    u8 field_0x2DEC[0x18];
    s32 field_0x2E04;
};

// Stack ResFile handle: nw4r::g3d::ResFile is a single pointer wrapper
// (ResCommon<ResFileData>). The retail code builds the wrapper directly on
// the stack without emitting ctor calls, so we model the layout with a POD
// handle and reference the retail-named method symbols below.
struct MpfsysResFileHandle {
    void* mpData;
};


// Map attach: validate the descriptor magic/revision, then bind the embedded
// ResFile (alignment-panic, revision/tex checks, Init) and stash the camera /
// view pair, before refreshing the layer state. Returns 1 on success.
bool mpfsys::UnkClass_80471EC8::tryAttach(
    void* data, MpfsysResFileHandle* resHandle, void* scene, u32 view) {
    MpfsysResDesc* d = (MpfsysResDesc*)data;
    if (d->field_0x0 == 0x4D504646 && d->field_0x4 == 0x3EA) {
        if (d->field_0x18 != 0) {
            nw4r::g3d::ResFile resFile((u8*)data + d->field_0x14);
            if (!resFile.CheckRevision()) {
                return false;
            }
            if (!resFile.HasResTex()) {
                return false;
            }
            resFile.Init();
            // Memberwise copy: struct assignment would emit an out-of-line
            // copy-assignment operator call that retail does not have.
            resHandle->mpData = resFile.ptr();
            MpfsysResState* s = (MpfsysResState*)this;
            s->field_0x2E08 = (CScn*)scene;
            s->field_0x2E0C = (CView*)view;
        }
        this->initLayerRecords();
        return true;
    }
    return false;
}

void mpfsys::UnkClass_80471EC8::update(void) { updateLayers(); }

void mpfsys::UnkClass_80471EC8::submitDraw(void* desc, void* slotChain, void* drawCfg, u32 paintMode) {
    // Register this instance in the shared pointer slot, then, when the map
    // descriptor carries display lists, resolve the current view frame and
    // push the layer draws into the MPF display list. The retail leaves r3
    // untouched at the end (the caller re-reads the view frame itself), so
    // this returns void.
    sMpfsysDrawState = this;
    MpfsysResState* s = (MpfsysResState*)this;
    MpfsysDescFCC* d = (MpfsysDescFCC*)desc;
    if (d->field_0x10 != 0) {
        MpfsysViewFrame* vf =
            (MpfsysViewFrame*)s->field_0x2E08->findViewCamera(s->field_0x2E0C);
        f32 scale = vf->field_0x1E0;
        ((mpfsys::UnkClass_80471EC8*)desc)->pushLayerDraw(
            vf->field_0x9C, slotChain, drawCfg, scale);
        mpfsys::MPFDrawDisplayList* inst = mpfsys::MPFDrawDisplayList::getInstance();
        inst->paintDrawNode((MPFDrawNode*)((u8*)desc + d->field_0x10), s->field_0x2E10, paintMode);
    }
    s->field_0x2E10 = 0;
}

// Map header / tail overlays used by the display-list builder.
struct MpfsysMapHead {
    u8 field_0x0[0x10];
    s32 field_0x10; // byte offset to the tail record, also the item-count gate
};
struct MpfsysMapTail {
    u32 blkOfs;    // +0 relative offset to the first source block
    u32 itemCount; // +4 number of 0x300-byte records to emit
};
// Output buffer: 0x20-byte header followed by the packed GX command stream.
struct MpfsysDlBuf {
    u8 field_0x0[8];
    u16 field_08;
    u16 pad;
    u32 field_0C;
    u32 field_10; // end pointer of the emitted region
    u8 pad2[0xC];
    u8 data[0xE00];
};

// Builds the packed primitive display list consumed by MPFDrawDisplayList:
// for each of the tail's items a 0x300-byte record is emitted into out+0x20
// - a 3-byte command header (81 00 FC) followed by 63 twelve-byte chunks
// interleaving two running index counters with the block's four palette
// bytes, then zero fill up to the 0x300 boundary. Finally the whole region
// is flushed from the data cache.
void mpfsys::UnkClass_80471EC8::buildDisplayList(
    MpfsysMapHead* src, MpfsysDlBuf* out, u32 total) {
    s32 cnt = src->field_0x10;
    out->field_08 = 0;
    out->field_0C = 0;
    if (cnt == 0) {
        return;
    }
    MpfsysMapTail* tail = (MpfsysMapTail*)((u8*)src + cnt);
    u8* blocks = (u8*)src + tail->blkOfs;

    // The item count is re-read from the tail every iteration (the output
    // buffer writes may alias it), so no local copy is kept.
    u32 size = tail->itemCount * 0xF00 + 0x20;
    out->field_10 = (u32)((u8*)out + size);
    out->field_0C = (total - size) / 0xFF;

    u8* bufBase = (u8*)out + 0x20;
    // Command header bytes; retail pins both in registers for the whole fn.
    u8 cmd = 0x81;
    u8 term = 0xFC;
    u32 recOff = 0;
    for (u32 item = 0; item < tail->itemCount; item++) {
        const u8* blk = blocks;
        u8* p = bufBase + recOff;
        p[0] = cmd;
        p[1] = 0;
        p[2] = term;
        // Each 12-byte chunk carries monotonically increasing index bytes
        // around the four fixed palette bytes read from the block header.
        // One running offset drives the chunk writes and the tail fill.
        // Palette bytes are cached in locals; MWCC sinks these loads into
        // the first unrolled iteration and pins them in registers.
        u8 c0 = blk[0xc];
        u8 c1 = blk[0xd];
        u8 c2 = blk[0xe];
        u8 c3 = blk[0xf];
        int b = 0;
        int a = 0;
        int off = 3;
        for (int c = 0; c < 21; c++) {
            p[off++] = a++;
            p[off++] = b;
            p[off++] = c0;
            p[off++] = a++;
            p[off++] = b;
            p[off++] = c1;
            p[off++] = a++;
            p[off++] = b;
            p[off++] = c2;
            p[off++] = a++;
            p[off++] = b;
            b++;
            p[off++] = c3;
            p[off++] = a++;
            p[off++] = b;
            p[off++] = c0;
            p[off++] = a++;
            p[off++] = b;
            p[off++] = c1;
            p[off++] = a++;
            p[off++] = b;
            p[off++] = c2;
            p[off++] = a++;
            p[off++] = b;
            b++;
            p[off++] = c3;
            p[off++] = a++;
            p[off++] = b;
            p[off++] = c0;
            p[off++] = a++;
            p[off++] = b;
            p[off++] = c1;
            p[off++] = a++;
            p[off++] = b;
            p[off++] = c2;
            p[off++] = a++;
            p[off++] = b;
            b++;
            p[off++] = c3;
        }
        // Zero-fill the record tail up to the 0x300 boundary; the same
        // running offset drives this loop, matching retail's register flow.
        for (; off < 0x300; off++) {
            p[off] = 0;
        }
        recOff += 0x300;
        blocks += 0x4C;
    }
    DCStoreRange(bufBase, tail->itemCount * 0x300);
}

// Reset overlay for the layer-state tail of UnkClass_80471EC8.
struct MpfsysInitLayout {
    u8 pad[0x2D00];
    f32 w[56];                    // 0x2D00 weight table (through 0x2DE0)
    f32 lod0[3];                  // 0x2DE0
    f32 lod1[4];                  // 0x2DEC..0x2DF8
    u8 gap[0x2E04 - 0x2DFC];
    s32 field_0x2E04;             // layer colour mode
    u8 gap2[0x2E10 - 0x2E08];
    u8 field_0x2E10;
    u16 field_0x2E12;
};

// Self-referential offset table on UnkClass_80471EC8 used by
// drawMapLayer: each field holds an offset to a u32 that itself holds an
// offset from `this` (two-level pointer chase into the embedded state).
struct MpfsysDlRefSrc {
    u8 pad0[0xC];
    u32 offC;
    u8 pad1[0x1C - 0x10];
    u32 off1C;
    u8 pad2[0x24 - 0x20];
    u32 off24;
    u8 pad3[0x2C - 0x28];
    u32 off2C;
};

// Scene object tail consumed by the env-light refresh in drawMapLayer.
void mpfsys::UnkClass_80471EC8::setLayerScale(f32 scale) {
    MpfsysLayerScaleState* state = (MpfsysLayerScaleState*)this;
    f32 limit = 8.0f;
    state->field_0x2DFC = scale;
    if (scale < limit) {
        state->field_0x2E00 = scale - 0.25f * scale;
    } else {
        state->field_0x2E00 = scale - 2.0f;
    }
}

// Bit-array flag accessors. The retail symbols are annotated Fv but the
// functions take (self, index) - the index arrives in r4 (see callers in
// code_8047BB54.cpp). The literal mangled names are kept (MWCC emits
// `__`-containing identifiers verbatim), matching the func_8047230C
// precedent in this file.
void mpfsys::UnkClass_80471EC8::clearFlag(int index) {
    if (index > 0xFF) {
        index = 0xFF;
    }
    mFlags[index >> 5] &= ~(1 << (index & 31));
}

void mpfsys::UnkClass_80471EC8::setFlag(int index) {
    if (index > 0xFF) {
        index = 0xFF;
    }
    mFlags[index >> 5] |= 1 << (index & 31);
}

// Colour quads owned by the bound animation object: two RGBA f32 quads at
// +0x11A8 / +0x11C8 behind the pointer chain self->0x2E08 -> +0x64 -> +0x8.
struct MpfsysColorBlock {
    u8 field_0x0[0x11A8];
    f32 quad0[4]; // 0x11A8
    u8 gap[0x11C8 - 0x11B8];
    f32 quad1[4]; // 0x11C8
};
struct MpfsysColorSrcPtr {
    u8 field_0x0[0x8];
    MpfsysColorBlock* field_0x8;
};
struct MpfsysAnimObj64 {
    u8 field_0x0[0x64];
    MpfsysColorSrcPtr* field_0x64;
};

// Scale one RGBA f32 quad by `scale` and truncate each component to a byte.
// Written as a by-value-returning helper so MWCC inlines it with the retail
// return-temp shape (bytes built in a local, returned in r3).
static inline GXColor ColorFromQuad(const f32* quad, f32 scale) {
    GXColor c;
    c.r = (u8)(scale * quad[0]);
    c.g = (u8)(scale * quad[1]);
    c.b = (u8)(scale * quad[2]);
    c.a = (u8)(scale * quad[3]);
    return c;
}

void mpfsys::UnkClass_80471EC8::getLayerColors(GXColor* outMat, GXColor* outFog) {
    // Build two GXColors from the animation object's colour quads; both alphas
    // are forced to 0xFF only after both colours have been copied out.
    MpfsysResState* s = (MpfsysResState*)this;
    MpfsysAnimObj64* obj = (MpfsysAnimObj64*)s->field_0x2E08;
    MpfsysColorSrcPtr* src = obj->field_0x64;
    MpfsysColorBlock* cb = src->field_0x8;
    f32 scale = 255.0f;

    // Copies are named ahead of their sources so MWCC places each colour copy
    // above its byte-built source on the stack (retail layout); the copy
    // itself goes through a u32 pun so no operator= call is emitted.
    GXColor matC;
    GXColor fogC;
    GXColor mat;
    GXColor fog;

    mat.r = (u8)(scale * cb->quad0[0]);
    mat.g = (u8)(scale * cb->quad0[1]);
    mat.b = (u8)(scale * cb->quad0[2]);
    mat.a = (u8)(scale * cb->quad0[3]);
    *(u32*)&matC = *(u32*)&mat;
    outMat->r = matC.r;
    outMat->g = matC.g;
    outMat->b = matC.b;
    outMat->a = matC.a;

    fog.r = (u8)(scale * cb->quad1[0]);
    fog.g = (u8)(scale * cb->quad1[1]);
    fog.b = (u8)(scale * cb->quad1[2]);
    fog.a = (u8)(scale * cb->quad1[3]);
    *(u32*)&fogC = *(u32*)&fog;
    outFog->r = fogC.r;
    outFog->g = fogC.g;
    outFog->b = fogC.b;
    outFog->a = fogC.a;

    outMat->a = 0xFF;
    outFog->a = 0xFF;
}

void mpfsys::UnkClass_80471EC8::initLayerRecords() {
    MpfsysLayerRec* rec = mLayers;
    for (int i = 0; i < 0x40; i++) {
        for (int j = 0; j < 3; j++) {
            rec->mPos[j].set(0.0f, j, 0.0f);
            rec->mVel[j] = ml::CVec3::zero;
        }
        PSMTXIdentity(rec->mMtxA);
        PSMTXIdentity(rec->mMtxB);
        rec->mDir.set(0.01f * (rand() % 100) - 0.5f, 0.0f, 0.01f * (rand() % 100) - 0.5f);
        if (rec->mDir.x || rec->mDir.y || rec->mDir.z) {
            rec->mDir.normalizeSub();
        } else {
            rec->mDir.set(0.0f, 0.0f, 1.0f);
        }
        rec++;
    }

    // Reset the shared layer-state tail: weight table, LOD constants and the
    // colour-mode fields. The memset below clears w[0..7], so only the
    // surviving weights are stored.
    MpfsysInitLayout* st = (MpfsysInitLayout*)this;
    for (int i = 8; i < 56; i++) {
        st->w[i] = (-100000.0f);
    }
    st->lod0[0] = 0.3f;
    st->lod0[1] = 0.1f;
    st->lod0[2] = 0.6f;
    st->lod1[0] = 1.0f;
    st->lod1[1] = 1.0f;
    st->lod1[2] = 10.0f;
    st->lod1[3] = 10.0f;
    st->field_0x2E12 = 0;
    st->field_0x2E04 = 0xA;
    st->field_0x2E10 = 0;
    memset(st->w, 0, 0x20);
}

void mpfsys::UnkClass_80471EC8::markDirty() { ((MpfsysResState*)this)->field_0x2E10 = 1; }

void mpfsys::UnkClass_80471EC8::setColorMode(s32 mode) {
    // Layer colour-mode setter: mode is stored at 0x2E04 and selects one of
    // three fixed RGB colours written to the f32 triple at 0x2DE0.
    MpfsysLayerColorState* state = (MpfsysLayerColorState*)this;
    state->field_0x2E04 = mode;
    if (mode == 0) {
        f32 f = 0.0f;
        state->field_0x2DE0 = f;
        state->field_0x2DE4 = f;
        state->field_0x2DE8 = f;
    } else if (mode == 1) {
        // Reused component held in a named local, single-use component read
        // directly (matches the retail f1/f0 split).
        f32 f = 0.3f;
        state->field_0x2DE0 = f;
        state->field_0x2DE4 = 0.1f;
        state->field_0x2DE8 = f;
    } else if (mode == 2) {
        f32 f = 0.5f;
        state->field_0x2DE0 = f;
        state->field_0x2DE4 = 0.1f;
        state->field_0x2DE8 = f;
    } else {
        f32 f = 1.5f;
        state->field_0x2DE0 = f;
        state->field_0x2DE4 = 0.5f;
        state->field_0x2DE8 = f;
    }
}

// Layer spring simulation step. Retail symbol is Fv-annotated but receives
// (self, rec, dt): rec points at one 0xB4 layer record (points P[3] at +0,
// targets Q[3] at +0x24, dir at +0x48, matrices at +0x54/+0x84). Applies
// distance constraints along the P-chain, randomised jitter, clamps the
// targets, integrates positions, and re-derives both orientation quaternions
// from the point chain.
void mpfsys::UnkClass_80471EC8::simulateLayer(MpfsysLayerRec* rec, f32 rate) {
    ml::CVec3 dir;
    ml::CVec3 rnd;
    ml::CVec3 diff;
    ml::CVec3 velDiff;
    ml::CVec3 force;
    ml::CQuat quat;
    ml::CVec3 axis;

    f32 step = mTimeStep * rate;
    f32 strength = step;
    // Half the force on a full-rate layer that is nearly at rest.
    if (mPushScale <= 0.3f && rate == 1.0f && ml::CVec3::dot(rec->mVel[2], rec->mVel[2]) <= 0.0001f) {
        strength = step * 0.5f;
    }
    f32 push = mPushScale * (sMpfWobbleScale * (rand() % 500));
    rnd.set(mTimeStep * (0.4f * (sMpfWobbleScale * (rand() % 500) - 0.5f)),
            0.0f,
            mTimeStep * (0.4f * (sMpfWobbleScale * (rand() % 500) - 0.5f)));
    nw4r::math::VEC3Add(rec->mDir, rec->mDir, rnd);
    rec->mDir.normalizeSub();
    dir.y = rec->mDir.y * push;
    dir.x = rec->mDir.x * push;
    dir.z = rec->mDir.z * push;

    // Springs of rest length 1 between neighbouring points, damped along the spring.
    for (int i = 0; i < 2; i++) {
        nw4r::math::VEC3Sub(diff, rec->mPos[i], rec->mPos[i + 1]);
        f32 len = PSVECMag(diff);
        f32 stretch = 0.4f * (len - 1.0f);
        nw4r::math::VEC3Sub(velDiff, rec->mVel[i], rec->mVel[i + 1]);
        f32 dot = ml::CVec3::dot(velDiff, diff);
        f32 inv;
        if (len >= 0.0001f) {
            inv = 1.0f / len;
        } else {
            inv = 10000.0f;
        }
        f32 drag = inv * (0.5f * dot);
        nw4r::math::VEC3Scale(force, diff, inv);
        nw4r::math::VEC3Scale(force, force, -(stretch + drag) * strength);
        nw4r::math::VEC3Add(rec->mVel[i], rec->mVel[i], force);
        nw4r::math::VEC3Sub(rec->mVel[i + 1], rec->mVel[i + 1], force);
    }

    // Pull the two moving points back to their rest positions.
    for (int i = 1; i < 3; i++) {
        diff.set(-rec->mPos[i].x, i - rec->mPos[i].y, -rec->mPos[i].z);
        f32 len = PSVECMag(diff);
        if (len >= 0.0001f) {
            f32 pull = 0.13f * len;
            nw4r::math::VEC3Scale(force, diff, 1.0f / len);
            nw4r::math::VEC3Scale(force, force, pull * strength);
            nw4r::math::VEC3Add(rec->mVel[i], rec->mVel[i], force);
        }
    }

    // Push the end point along the random direction, and the middle one by a random part of it.
    nw4r::math::VEC3Scale(force, dir, 0.033333335f * strength);
    nw4r::math::VEC3Add(rec->mVel[2], rec->mVel[2], force);
    force.x *= sMpfJitterScale * (rand() % 100 + 100);
    force.y *= sMpfJitterScale * (rand() % 100 + 100);
    force.z *= sMpfJitterScale * (rand() % 100 + 100);
    nw4r::math::VEC3Add(rec->mVel[1], rec->mVel[1], force);

    f32 damp = 1.0f - 0.02f * step;
    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale(rec->mVel[i], rec->mVel[i], damp);
        rec->mVel[i].clamp(0.3f);
    }

    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale(dir, rec->mVel[i], step);
        nw4r::math::VEC3Add(rec->mPos[i], rec->mPos[i], dir);
    }

    // Orient both matrices along the lines from the fixed point.
    nw4r::math::VEC3Sub(axis, rec->mPos[2], rec->mPos[0]);
    axis.normalizeSub();
    quat.setFromTo(ml::CVec3::unitY, axis);
    PSMTXQuat(rec->mMtxA, quat);

    nw4r::math::VEC3Sub(axis, rec->mPos[1], rec->mPos[0]);
    axis.normalizeSub();
    quat.setFromTo(ml::CVec3::unitY, axis);
    PSMTXQuat(rec->mMtxB, quat);

    rec->mPos[0].setZero();
    rec->mVel[0].setZero();
}

// Scene-side time-step provider (returns a scalar in f1).

#pragma push
void mpfsys::UnkClass_80471EC8::updateLayers() {
    // Decay the shared scale by the scene-provided step; when it bottoms out,
    // re-randomise both the scale and the wobble amplitude.
    f32 decay = field_0x2DF0 * mCamera->getFrameDelta();
    mTimeStep = decay;
    f32 next = field_0x2DF8 - decay;
    field_0x2DF8 = next;
    if (next <= 0.0f) {
        f32 t = (f32)(rand() % 1000) / 1000.0f;
        field_0x2DF8 = field_0x2DF4 * t;
        f32 u = (f32)(rand() % 20) / 20.0f;
        mPushScale = field_0x2DE0 * u + field_0x2DE4;
    }

    // Step all 64 layer records: the first half at unit rate, the second half
    // (base + 0x1680) at the scaled rate.
    MpfsysLayerRec* rec = mLayers;
    for (int i = 0; i < 0x20; i++) {
        simulateLayer(
            rec, 1.0f);
        rec++;
    }
    rec = &mLayers[32];
    for (int i = 0x20; i < 0x40; i++) {
        simulateLayer(
            rec, 0.4f);
        rec++;
    }
}
#pragma pop

// Half of the 64-record layer array: 32 records at the 0xB4 record stride
// (32 * 0xB4 = 0x1680), the stride getLayerRecord indexes by.
struct MpfsysLayerHalf {
    MpfsysLayerRec mRec[32];
};

void* mpfsys::UnkClass_80471EC8::getLayerRecord(u8 layerIndex) {
    return (u8*)((MpfsysLayerHalf*)this + layerIndex);
}

// [.sdata] 0x80663850-0x80663858. The word pair before it (0x80663848) is
// LOD::LODMemMan's RTTI, owned by LODMemMan.o.
// Float constants shared with initLayerRecords/simulateLayer. Retail bit
// patterns are 0x3B03126F / 0x3BA3D70A; use decimal literals (which round to
// exactly those bits) - writing the hex ints as f32 would int->float convert
// them into entirely different values.
f32 sMpfWobbleScale = 0.002f; // name-guess: 0.002f random wobble scale in simulateLayer
f32 sMpfJitterScale = 0.005f; // name-guess: 0.005f random dx/dy/dz scale in updateLayerPositions
