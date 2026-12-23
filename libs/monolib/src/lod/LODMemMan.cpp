// Auto-scaffolded catalog TU for monolib/src/lod/LODMemMan
// Replace stubs with high-level C/C++ during decomp.

#include "nw4r_g3d.mch"
#include <harness_catalog.h>
#include "monolib/lod/UnkClass_8046D144.hpp"
#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"
#include "libs/monolib/src/lod/code_80468434.hpp"
#include "monolib/lod/code_804645CC.hpp"
#include "monolib/coli/code_804B59C8.hpp"   // OSSetGQR5
#include "monolib/scn/code_804BD8E8.hpp"
#include "monolib/core/CView.hpp"           // CView::getCurrentView
#include "monolib/core/code_804E36DC.hpp"   // CScn::getFrameDelta (frame delta, C ABI)
#include "nw4r/g3d/g3d_obj.h"               // nw4r::g3d::G3dObj::Destroy
#include <string.h>                         // strlen / strcpy
#include <math.h>                           // tan
#include "monolib/util/MemManager.hpp"      // mtl::MemManager::deallocate
#include "monolib/math/Random.hpp"          // ml::math::mtRand
#include "monolib/math/Utility.hpp"         // ml::degToRad / ml::sin
#include "monolib/device/CDeviceFile.hpp"   // CDeviceFile::cancel
#include <nw4r/g3d/g3d_scnobj.h>            // nw4r::g3d::ScnGroup (Remove at vtable+0x3C)
#include "monolib/work/CEventFile.hpp"   // CEventFile (global) - file-event record
#include <nw4r/g3d/res/g3d_resfile.h>       // nw4r::g3d::ResFile::Init
#include <nw4r/g3d/res/g3d_resmdl.h>        // nw4r::g3d::ResMdl texture-palette queries
#include <nw4r/g3d/g3d_scnmdl.h>           // nw4r::g3d::ScnMdl::Construct
#include <nw4r/math/math_types.h>           // nw4r::math::MTX34
#include <nw4r/math/math_triangular.h>      // SinFIdx / CosFIdx
#include <nw4r/g3d/g3d_scnproc.h>           // nw4r::g3d::ScnProc::Construct
#include <revolution/mtx.h>                 // PSMTXConcat
#include <revolution/GX.h>                  // GXInitLightColor / GXLoadLightObjImm
#include <nw4r/db/db_assert.h>              // nw4r::db::Panic
#include "monolib/scn/code_804BC9EC.hpp"
#include "monolib/scn/CScnMem.hpp"
#include "monolib/scn/CScnRootNw4r.hpp"
#include "monolib/scn/CScn.hpp"           // CScn::mItemPool (scene pool walk)
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "monolib/scn/CScnItemPool.hpp"
#include "libs/monolib/src/scn/CScnLightMan.hpp"
#include "libs/monolib/src/scn/CScnItemLight.hpp"

// The g3d sub-manager's record types.
using LOD::LODChildEntry;
using LOD::LODChildLight;
using LOD::LODG3dMgr;
using LOD::LODG3dSlot;

// ---------------------------------------------------------------------------
// Dissolved retail data (this TU owns these objects).  Bytes/relocs dumped
// from build/us/obj/monolib/src/lod/LODMemMan.o:
//   .rodata 0x10, .data 0x1E0, .sdata 0x20, .sbss 0x8.
// The IWorkEvent-derived LOD::LODMemMan vtable + RTTI records are emitted by
// MWCC in this TU (the out-of-line virtual dtor makes it the key function).
// ---------------------------------------------------------------------------
// name-guess: index-list sentinel pair used by every LOD element link
u32 sLodLinkSentinel[2] = {0x0000FFFF, 0x00000000};
// name-guess: fixed 90.0 divisor used by the per-frame LOD scale update
f32 sLodScaleDivisor = 90.0f;

// .sbss 0x80665828..0x80665830: cached scale / flag byte (the persistent
// buffer handle and the slots after it belong to the code_80471450 TU).
f32 LodMemCachedScale;
s8 LodMemScaleInitFlag;
u8 gap_10_8066582D_sbss;
u8 gap_10_8066582E_sbss;
u8 gap_10_8066582F_sbss;



// Retail data labels used by this TU.  Global-scope data imports keep their
// plain unmangled names, so plain extern declarations suffice (no extern "C").
// .bss global flag array: index 0..2 holds "3/4-kind descriptor seen" flags
// (registerChildSlot writes 1 at [index]).



// TU-internal callees defined later in this file.
// allocSecondaryBuffers / adjustBufferOffsets are LOD::LODMemMan members (header).



// Shared-buffer texture-name group (refreshPaletteBinding): an offset word at +0x70
// of the buffer selects a { count, pad, u32 offsets... } table whose entries
// point at texture name strings (offsets are relative to the group base).
struct LODTexGroup {
    u32 mCount;              // 0x00 entry count
    u8  mPad04[0x10 - 0x04];
    u32 mOffsets[1];  // 0x10 per-entry name-string offsets from the group base
};


// One-time-initialised global scale: the byte flag gates the division
// 1.0f / sLodScaleDivisor, whose result is cached in LodMemCachedScale.


// Recovered LODMemMan field layout.  The shared header only exposes opaque
// padding up to 0x7c plus the 0xabc embedded sub-object, so the fields used
// by the targets below are described here and the object is viewed through
// this struct instead of raw pointer arithmetic.
// ---------------------------------------------------------------------------



// 0x74-byte per-type descriptor (array base at LODMemMan+0x9C).  The u16 at
// +0x04 is the referenced-element count, +0x18 the u16-group offset into the
// shared buffer, +0x24 flag bits (bit 0: skip the value update) and the
// floats at +0x40/+0x44 the scale / limit.
struct LODDesc74 {
    u8  mPad_00[0x4];
    u16 field_0x4;             // 0x04 element count
    u16 field_0x6;             // 0x06 type-index count
    u8  mPad_08[0x18 - 0x8];
    u32 field_0x18;            // 0x18 u16-group offset in shared buffer
    u16 mTypes[4];             // 0x1C type-index list (field_0x6 entries)
    u32 field_0x24;            // 0x24 flags (bit 0: skip value update,
                               //            bits 2-4: rotation applies)
    nw4r::math::VEC3 field_0x28;  // 0x28 default PS scale source
    f32 field_0x34;            // 0x34 rotation angle scale (bit 2)
    f32 field_0x38;            // 0x38 rotation angle scale (bit 3)
    f32 field_0x3C;            // 0x3C rotation angle scale (bit 4)
    f32 field_0x40;            // 0x40 scale
    f32 field_0x44;            // 0x44 limit
    u8  mPad_48[0x74 - 0x48];  // 0x48..0x73 (retail stride is 0x74)
};

// Entry of a box's element list: an element and the type it is drawn as.
struct LODTypedElem {
    u16 mType;                 // 0x00 index into the +0x94 array
    u16 mElem;                 // 0x02 index into the +0x4 and +0x90 arrays
};

// View frame returned by Scn_HasCamItem; +0x9C is handed to the LOD layer
// updates and +0x1E0 holds the scale (mirrors UnkViewFrame in
// code_8047BB54.cpp).
struct LODViewFrame {
    u8  mPad_00[0x9C];             // 0x00..0x9b
    nw4r::math::MTX34 mViewMtx;    // 0x9c
    u8  mPad_CC[0x1E0 - 0xCC];     // 0xcc..0x1df
    f32 field_0x1E0;               // 0x1e0 layer scale
};




// 0x20-byte bounding-box element (element list at field_0x60).
struct LODBoxElem {
    f32 mMinX;               // 0x00
    f32 mMinY;               // 0x04
    f32 mMinZ;               // 0x08
    f32 mMaxX;               // 0x0C
    f32 mMaxY;               // 0x10
    f32 mMaxZ;               // 0x14
    u32 field_0x18;          // 0x18 u16-group offset in shared buffer
    u32 field_0x1C;          // 0x1C u16-group offset in shared buffer
};




// 0x1c-strided record (array base at LODMemMan+0x98).  Bit 2 of the flag
// word gates the u16 threshold at +0xA; bit 1 drives the ColiLodLookupRecordBin
// submit path and bit 0 the submitLodBillMtx billboard helper.
struct LODRec1C {
    u32 field_0x0;    // 0x00 flags (bit 0: billboard, bit 1: submit, bit 2: threshold)
    u8  mPad_04[0x8 - 0x4];
    u16 field_0x8;    // 0x08 index passed to submitLodBillMtx
    u16 field_0xA;    // 0x0A u16 clamp threshold
    u8  mPad_0C[0x1C - 0xC];
};

// ---------------------------------------------------------------------------
// Retail-named imports for the LOD targets.  The Fv-mangled callees that
// receive extra args in retail are declared with the exact mangled names.
// MWCC re-mangles `__`-containing global names by appending the parameter
// signature, so the exact retail names are forced with C linkage (the
// reloc_map tool's approved fix for name drift).
// ---------------------------------------------------------------------------
// TU-internal callees with extra args (retail symbol names).  MWCC appends
// `__F<params>` to plain C++ declarations at call sites, so C linkage keeps
// the exact retail names (the Fv suffix is a decompiler guess).  The func_*
// bodies are the retail-named member stubs / definitions below.
// ScnRes_Notify2Word_E458 returns the scan-query result in r3 (its void-typed
// definition in scn/code_804BD8E8.cpp tail-calls launchRayScan, leaving the
// result live; this TU's prototype exposes it so the refreshGroupFromList
// gate can test it).  Call codegen is identical either way.
// Pool helpers are real LOD::LODMemMan static members (declarations in the header).

// Scene / view helpers defined in other monolib TUs.  Retail kept the plain
// unmangled names; C linkage forces the verbatim names at the call sites.

// updateElementLod's callees: the LOD record helper (coli/code_804A6C60.cpp)
// and the scene resource helpers (scn/code_804BC9EC.cpp).  Retail keeps the
// plain unmangled names (C ABI); the Fv-suffixed names carry explicit ABI
// args (MWCC_CASES "Fv ABI note").
s32 ColiLodLookupRecordBin(void* rec);

// Not decompiled yet (retail body 0x3b8): the callers see only this
// declaration, so the empty member definition below is never inlined into them.



// The ScnProc draw callback and the pool helpers are real LOD::LODMemMan
// static members (declarations in the header).


// --- FULL_MATCH functions ---

// Simple getter: return the float at offset 0x7c.
float LOD::UnkClass_8046D144::getBaseScale() {
    return mFloat_7C;
}

// Tail-forward call to embedded sub-object's setVariation.
void LOD::UnkClass_8046D144::updateSubObject(int type) {
    mSubObject.setVariation(type);
}

// --- Remaining harness stubs (empty bodies) ---

// ---------------------------------------------------------------------------
// LOD manager ctor.  The embedded g3d sub-manager and the LODMemMan seed
// themselves; the body seeds the sub-manager's name string (MWCC stores the
// LODMemMan vtable from its own ctor) and runs the embedded
// UnkClass_8046A530 / resetFrameFields.
// ---------------------------------------------------------------------------
// Inline LODMemMan ctor (folded into the manager ctor below): empty name
// buffer, cleared data/flag/file words, then the name re-seeded from "".
inline LOD::LODMemMan::LODMemMan() : mName(true) {
    mData = 0;
    mSecondaryData = 0;
    mFlags = 0;
    mFile = 0;
    mName = "";
}

LOD::UnkClass_8046D144::UnkClass_8046D144() : mResFile(0) {
    resetFrameFields();
}

// Complete destructor (address-anchored retail symbol __dt__8046D144):
// releases both g3d objects (+0xA8/+0xAC) from their scene groups, tears down
// the +0xCC and +0xA44 sub-managers, keeps only flag bit 0x800 of +0x6C,
// then the implicit member destruction runs ~UnkClass_8046A530 (+0xABC) and
// the empty ~LODMemMan (+0xA44), and frees the instance
// when the deleting flag is positive.
LOD::UnkClass_8046D144::~UnkClass_8046D144() {
    nw4r::g3d::ScnGroup* group;
    if (field_0xA8 != 0) {
        group = getScnGroupChild(mView_1C, 7);
        if (!group->Empty()) {
            group->Remove(field_0xA8);
        }
        field_0xA8->Destroy();
        field_0xA8 = 0;
    }
    if (field_0xAC != 0) {
        group = getScnGroupChild(mView_1C, 8);
        if (!group->Empty()) {
            group->Remove(field_0xAC);
        }
        field_0xAC->Destroy();
        field_0xAC = 0;
    }
    mView_1C = 0;
    field_0x5C = 0;
    mG3dMgr.notifyG3dManager(0);
    mG3dMgr.destroyAllG3dObjects();
    mMemMan.resetManagerState();
    // Keep only bit 0x800 (bit 20) of the enable-flag word.
    field_0x6C &= 0x800u;
}

// initLodTables and isLodActive are real members (CLODCacheManagerS.hpp, UnkClass_8046A530.hpp).
// Globals published by the element-list walk in updateLodTick (declared in code_80468434.hpp).

// TU-internal callees used by the two rebuild/update passes below.


// Header of the shared buffer handed in r4 (offsets consumed here).
struct LOLDBufHdr {
    u8  mPad_00[0x08];
    u32 field_0x8;             // 0x08 flag bits (bit 4)
    u32 field_0xC;             // 0x0C optional ResFile block offset for B10
    u8  mPad_10[4];
    u32 field_0x14;            // 0x14 size adjustment for adjustBufferOffsets
    u32 field_0x18;            // 0x18 type-descriptor table offset
    u32 field_0x1C;            // 0x1C 0x18-byte record count
    u32 field_0x20;            // 0x20 state-record offset
    u8  mPad_24[4];
    u32 field_0x28;            // 0x28 texture-select record offset
    u8  mPad_2C[4];
    u32 field_0x30;            // 0x30 element-descriptor offset
    u32 field_0x34;            // 0x34 element count
    u32 field_0x38;            // 0x38 box-element array offset
    u8  mPad_3C[0x40 - 0x3C];
    u32 field_0x40;            // 0x40 ResFile data offset
    u32 field_0x44;            // 0x44 ResFile-present flag
    u32 field_0x48;            // 0x48 texture-coordinate array offset
    u8  mPad_4C[4];
    u32 field_0x50;            // 0x50 colour array offset
    u8  mPad_54[4];
    u32 field_0x58;            // 0x58 cache-manager table offset
    u32 field_0x5C;            // 0x5C indirect-matrix record offset
    u8  mPad_60[4];
    u32 field_0x64;            // 0x64 record-table offset
    u32 field_0x68;            // 0x68 descriptor-array offset
    u32 field_0x6C;            // 0x6C descriptor count
    u32 field_0x70;            // 0x70 texture-name group offset (refreshPaletteBinding)
};


void LOD::UnkClass_8046D144::rebuildFromSharedBuffer(u32 arg) {
    LOLDBufHdr* bh = (LOLDBufHdr*)arg;
    u8* buf = (u8*)arg;

    // Detach and destroy both g3d objects through their scene groups.
    if (field_0xA8 != 0) {
        nw4r::g3d::ScnGroup* group = getScnGroupChild(mView_1C, 7);
        if (group->Size() != 0) {
            group->Remove(field_0xA8);
        }
        field_0xA8->Destroy();
        field_0xA8 = 0;
    }
    if (field_0xAC != 0) {
        nw4r::g3d::ScnGroup* group = getScnGroupChild(mView_1C, 8);
        if (group->Size() != 0) {
            group->Remove(field_0xAC);
        }
        field_0xAC->Destroy();
        field_0xAC = 0;
    }

    // Clear per-frame state and adopt the new shared buffer.
    field_0xA8 = 0;
    field_0xAC = 0;
    field_0xB0 = NULL;
    field_0x10 = 0;
    field_0x14 = 0;
    mHeadClr[2] = 0;
    mHeadClr[1] = 0;
    mHeadClr[0] = 0;
    mHeadSet[2] = 0;
    mHeadSet[1] = 0;
    mHeadSet[0] = 0;
    field_0x5C = buf;

    // Sub-tables are buffer-relative.
    field_0x90 = (LODElem48*)(buf + bh->field_0x30);
    field_0x94 = (LODTypeDesc18*)(buf + bh->field_0x18);
    field_0x98 = (LODRec1C*)(buf + bh->field_0x64);

    if (bh->field_0xC != 0) {
        mG3dMgr.initSceneGroup(buf + bh->field_0xC, mView_1C);
    } else {
        mG3dMgr.initSceneGroup(0, mView_1C);
    }

    // Descriptor element-count sum (accumulated in r6, fed to allocSecondaryBuffers).
    u32 total = 0;
    // Descriptor table: base/count live right behind the u16 index list.
    if (bh->field_0x6C != 0) {
        field_0xA0 = field_0x5C + bh->field_0x68;
        u32 words = bh->field_0x34;
        if (words & 1) {
            words++;
        }
        field_0x9C = (LODDesc74*)(field_0xA0 + words * 2);
        field_0xA4 = bh->field_0x6C;

        LODDesc74* d = field_0x9C;
        for (int i = 0; i < bh->field_0x6C; i++, d++) {
            total += d->field_0x4;
        }
    } else {
        field_0x9C = 0;
        field_0xA0 = 0;
        field_0xA4 = 0;
    }

    // Bit 0x2000: the buffer has a texture-name group.  Bit 0x1000 (names
    // resolved) is cleared either way; the group's size goes to
    // allocSecondaryBuffers below.
    u32 accArg = 0;
    if (bh->field_0x8 & 0x10) {
        accArg = *(u32*)(field_0x5C + bh->field_0x70);
        field_0x6C = (field_0x6C | 0x2000) & ~0x1000u;
    } else {
        field_0x6C &= ~0x3000u;
    }

    // Allocate the secondary buffers: count20 elements, count18 0x18-byte
    // records, no 0x48/4-byte blocks yet.  (sum, accArg) ride in as the
    // middle u32 arguments.
    this->mMemMan.allocSecondaryBuffers(
        bh->field_0x34, bh->field_0x1C,
        total, accArg, (u8**)&field_0x4, (u8**)&mPairs,
        (u8**)&field_0xC, (u8**)&field_0xB0);
    this->mMemMan.adjustBufferOffsets(
        bh->field_0x34, bh->field_0x1C, bh->field_0x14);

    // Per-element init pass.
    LODElem48* e = field_0x90;
    LODElem20* rec = field_0x4;
    for (int i = 0; i < bh->field_0x34; i++, rec++, e++) {
        rec->field_0x1A = i;
        rec->field_0x4 = 0.0f;
        rec->field_0x0 = 0;
        rec->field_0xC = 0xFF;
        rec->field_0xE = 0xFF;
        rec->field_0x1E = 0;
        rec->field_0x1F = 0;
        rec->field_0x8 = e->field_0x42;
        if (e->field_0x44 & 4) {
            rec->field_0x0 |= 0x20;
        }
        if (e->field_0x44 & 0x10) {
            rec->field_0x0 |= 0x1000;
        }
        if (e->field_0x44 & 8) {
            u32 w = field_0x98[e->field_0x47].field_0x0;
            if (w & 3) {
                CScnColiHandle* p = getScnHandle();
                rec->field_0x1D = p->getMoverEntry(e->field_0x40);
            }
        }
        rec->field_0x16 = (u16)sLodLinkSentinel[0];
        if (e->field_0x42 == 0) {
            rec->field_0x0 |= 0x40;
        } else {
            // Append to the active-element index list.
            if (field_0x10 == 0) {
                field_0x10 = rec;
            } else {
                field_0x14->field_0x16 = i;
            }
            field_0x14 = rec;
            rec->field_0x0 |= 0x10000;
        }
    }

    // Per-descriptor random initialisation of the output values.  All six
    // constants are (re)loaded at block entry in retail order:
    // f26=E8, f27=C4, f30=C0, f31=D8, f28=D0, f29=C8.
    if (field_0xA4 != 0) {
        LODDesc74* d = field_0x9C;
        LODOut48* o = field_0xC;
        for (int di = 0; di < field_0xA4; di++, d++) {
            int n1000 = (int)d->field_0x44 * 1000;
            for (int j = 0; j < d->field_0x4; j++, o++) {
                if (d->field_0x24 & 2) {
                    o->field_0x40 = 0.001f * ml::math::mtRand(n1000);
                    o->field_0x3C = 1.2f - 0.004 * ml::math::mtRand(100);
                } else {
                    o->field_0x40 = 0.0f;
                    o->field_0x3C = 1.0f;
                }
            }
        }
    }

    mCount_18 = bh->field_0x34;

    // Optional aligned ResFile block appended to the shared buffer.
    if (bh->field_0x44 != 0) {
        mResFile = nw4r::g3d::ResFile(field_0x5C + bh->field_0x40);
        mResFile.Init();
    }

    // Build the two scene procs (opaque / translucent draw callbacks).
    u32 size;
    field_0xA8 = nw4r::g3d::ScnProc::Construct(
        getScnRoot45C(mView_1C), &size,
        (nw4r::g3d::ScnProc::DrawProc)&LOD::UnkClass_8046D144::dispatchViewUpdate,
        true, false, 0);
    field_0xAC = nw4r::g3d::ScnProc::Construct(
        getScnRoot45C(mView_1C), &size,
        (nw4r::g3d::ScnProc::DrawProc)&LOD::LODMemMan::handleViewUpdate,
        false, true, 0);
    field_0xA8->SetUserData(this);
    field_0xAC->SetUserData(this);

    // Register both procs in the scene groups.
    getScnGroupChild(mView_1C, 6)->PushBack(field_0xA8);
    getScnGroupChild(mView_1C, 8)->PushBack(field_0xAC);

    mSubObject.initLodState();

    mFloat_7C = 1.0f;
    field_0x70 = 0;
    mChannels[2] = 0.0f;
    mChannels[1] = 0.0f;
    mChannels[0] = 0.0f;
    field_0xBE = 0;
    field_0x6C |= 6;
}

// ---------------------------------------------------------------------------
// resetAndReload: full reset/reload entry point.  When flag bit 0x4 of +0x6C is
// set the two g3d objects are detached/destroyed and the sub-managers torn
// down first (keeping only flag bit 0x8000); both paths then re-initialise
// the per-frame fields, store `view` into +0x1C, set flag bit 0 and run the
// scene refresh passes.
// ---------------------------------------------------------------------------
bool LOD::UnkClass_8046D144::resetAndReload(u32 arg, CScn* view) {
    if (field_0x6C & 4) {
        if (field_0xA8 != 0) {
            nw4r::g3d::ScnGroup* group = getScnGroupChild(mView_1C, 7);
            if (!group->Empty()) {
                group->Remove(field_0xA8);
            }
            field_0xA8->Destroy();
            field_0xA8 = 0;
        }
        if (field_0xAC != 0) {
            nw4r::g3d::ScnGroup* group = getScnGroupChild(mView_1C, 8);
            if (!group->Empty()) {
                group->Remove(field_0xAC);
            }
            field_0xAC->Destroy();
            field_0xAC = 0;
        }
        this->mG3dMgr.notifyG3dManager(mView_1C);
        this->mMemMan.cancelFileAndRelease();
        mView_1C = 0;
        field_0x5C = 0;
        // Clear flag bits 1,2,7,12,13 (retail mask 0xCF79), then set 0x8000.
        field_0x6C = (field_0x6C & ~0x3086u) | 0x8000u;
    }
    field_0x5C = 0;
    field_0xA8 = 0;
    field_0xAC = 0;
    field_0xB0 = NULL;
    field_0x84 = 1.0f;
    mHeadClr[2] = 0;
    mHeadClr[1] = 0;
    mHeadClr[0] = 0;
    mHeadSet[2] = 0;
    mHeadSet[1] = 0;
    mHeadSet[0] = 0;
    u32 flags = field_0x6C | 1;
    mView_1C = view;
    field_0x6C = flags;
    // Retail passes the embedded archive sub-object (this+0xA44), not the base
    // instance (asm: `addi r3, r29, 2628` before the call), matching the
    // cancelFileAndRelease call above.
    this->mMemMan.setArchiveReadyFlag();
    rebuildFromSharedBuffer(arg);
    return true;
}

void LOD::UnkClass_8046D144::resetFrameFields() {
    // The sdata2 pool constants are const, so the scheduler's alias
    // analysis does not order these loads against the member stores;
    // the stores stay in program order.
    // Locals let MWCC CSE the pool loads into f1 (0.0f) / f0 (1.0f).
    // (Non-const externs create load->store alias edges, which make the
    // first f0 consumer (+0x7C) issue a cycle before the first word store,
    // pulling it ahead of the word stores.)
    f32 v0, v1;
    v1 = 0.0f;
    v0 = 1.0f;
    field_0x4 = 0;
    field_0xC = 0;
    mCount_18 = 0;
    field_0x5C = 0;
    field_0xA8 = 0;
    field_0xAC = 0;
    field_0xB4 = 0;
    field_0x6C = 0;
    field_0xB8 = 9;
    field_0xBA = 0;
    field_0xBC = 0;
    mChannels[2] = v1;
    mChannels[1] = v1;
    mChannels[0] = v1;
    field_0xBE = 0;
    mFloat_7C = v0;
    field_0x1CDC = v0;
    field_0xA4 = 0;
    field_0x84 = v0;
}
// ---------------------------------------------------------------------------
// clearManagers: clear the view/shared-buffer pointers, then reset the +0xCC
// sub-manager (both g3d passes) and the +0xA44 sub-manager, and clear flag
// bits 0x800 (retail keeps li r4,0 for the first call's unused scene arg;
// the u8* self local keeps `self` in r31 so the +0xCC temps recompute per
// call instead of hoisting into a saved register).
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::clearManagers() {
    mView_1C = 0;
    field_0x5C = 0;
    mG3dMgr.notifyG3dManager(0);
    mG3dMgr.destroyAllG3dObjects();
    mMemMan.resetManagerState();
    field_0x6C &= 0x800;
}

// ---------------------------------------------------------------------------
// teardownG3dObjects: release the two g3d objects (+0xA8 / +0xAC), detaching each
// from the scene's root group (getScnGroupChild index 7/8) first, then tear down
// the +0xCC sub-manager and the +0xA44 sub-manager (plus its clearFlagAndResetName
// pass when `param` is set).  Ends by clearing the view/shared-buffer pointers
// and toggling flag bits 0x3087 -> 0x8000.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::teardownG3dObjects(int param) {
    LOD::UnkClass_8046D144* memMan = this;
    if (memMan->field_0xA8) {
        nw4r::g3d::ScnGroup* group = getScnGroupChild(memMan->mView_1C, 7);
        if (group->Size() != 0) {
            group->Remove((nw4r::g3d::ScnObj*)memMan->field_0xA8);
        }
        memMan->field_0xA8->Destroy();
        memMan->field_0xA8 = 0;
    }
    if (memMan->field_0xAC) {
        nw4r::g3d::ScnGroup* group = getScnGroupChild(memMan->mView_1C, 8);
        if (group->Size() != 0) {
            group->Remove((nw4r::g3d::ScnObj*)memMan->field_0xAC);
        }
        memMan->field_0xAC->Destroy();
        memMan->field_0xAC = 0;
    }
    memMan->mG3dMgr.notifyG3dManager(memMan->mView_1C);
    memMan->mMemMan.cancelFileAndRelease();
    if (param) {
        this->mMemMan.clearFlagAndResetName();
    }
    memMan->mView_1C = 0;
    memMan->field_0x5C = 0;
    memMan->field_0x6C = (memMan->field_0x6C & -0x3087) | 0x8000;
}

// ---------------------------------------------------------------------------
// updateLodTick: per-frame LOD tick.  Release pass (flag bits 0x18000):
// clears the element list at +0x68, drops flag bit 0x1000000, tears down the
// +0xCC sub-manager when bit 0x10000 was held and re-marks bit 0x10000 while
// bit 0x8000 survives.  Load pass otherwise: drives the archive state
// machine, optionally re-runs rebuildFromSharedBuffer, scales the base value by the
// frame delta, walks the element index chain through updateElementLod, runs the
// per-type update, folds the shrink accumulator and finally updates the
// embedded UnkClass_8046A530 when bit 0x10 is clear.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::updateLodTick() {
    LOD::UnkClass_8046D144* memMan = this;
    u32 flags = field_0x6C;
    if (!(flags & 1)) return;
    field_0x6C = flags & ~0x80u;
    field_0x68 = 0;
    u32 f2 = flags & ~0x80u;
    if (flags & 0x18000) {
        // Release pass: tear down the +0xCC sub-manager when requested, then
        // re-mark the reload-request bit (0x10000) if the reset bit survives.
        if (f2 & 0x10000) {
            field_0x6C = f2 & ~0x10000u;
            memMan->mG3dMgr.destroyAllG3dObjects();
        }
        u32 g = field_0x6C;
        if (!(g & 0x8000)) return;
        field_0x6C = (g & ~0x8000u) | 0x10000u;
        return;
    }
    // Load pass.
    memMan->mMemMan.driveArchiveLoadState();
    if (!(field_0x6C & 4)) {
        if (mMemMan.getFlags() & 2) {
            rebuildFromSharedBuffer((u32)mMemMan.getData());
        } else {
            return;
        }
    }
    field_0x80 = mFloat_7C * mView_1C->getFrameDelta();
    if (!(field_0x6C & 8)) {
        field_0x6C |= 0x80;
        LOLDBufHdr* buf = (LOLDBufHdr*)field_0x5C;
        LOD::CLODCacheManagerS::initLodTables(field_0x5C + buf->field_0x58);
        LodDrawRecords18 = field_0x94;
        LodBufferBase = field_0x5C;
        if (field_0x10 != 0) {
            // Walk the index-linked element chain until the sentinel.
            int idx = field_0x10->field_0x1A;
            while ((u32)idx != sLodLinkSentinel[0]) {
                LODElem20* e = &field_0x4[idx];
                updateElementLod(e);
                idx = e->field_0x16;
            }
        }
        updateLodFrame();
        u32 flags2 = field_0x6C;
        if (flags2 & 0x600) {
            field_0x88 += field_0x80;
            // Body runs when the shrink accumulator reaches the limit.
            if (field_0x88 >= field_0x8C) {
                if (flags2 & 0x400) {
                    if (mShrinkElems[0] != 0) mShrinkElems[0]->field_0x0 |= 0x10;
                    if (mShrinkElems[1] != 0) mShrinkElems[1]->field_0x0 |= 0x10;
                }
                // Cleared whenever the limit check passes, even without bit 0x400.
                field_0x6C &= ~0x600u;
            }
        }
        if ((field_0x6C & 0x10) == 0) {
            memMan->mSubObject.isLodActive(field_0x70, field_0x80);
        }
    }
}

// Retail-named imports used only by updateLodLayersForView.
// updateViewLayers: now a real LOD::UnkClass_8046D144 member (declaration in the header).
// rebuildElementChains: now a real LOD::UnkClass_8046D144 member (declaration in the header).
// teardownSubEntries: now a real LOD::UnkClass_8046D144 member (declaration in the header).
extern "C" u8* Coli_GetBitTable_5A68();           // bitmap allocator


// ---------------------------------------------------------------------------
// updateLodLayersForView: per-frame LOD layer update for one view.  Requires flag bits
// 1|0x100 of +0x6C; advances the three distance channels (+0xC0..+0xC8)
// toward or away from their limits (mode byte at +0xBE selects which channel
// grows when bit 0x200 is set), derives the LOD plane distance (+0x38) from
// the view direction and the FOV factor (+0x78) from a tan/FrSqrt pair, then
// resets the used-element bitmap, rebuilds the element chains and refreshes
// texture bindings.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::updateLodLayersForView(const nw4r::math::MTX34* viewMtx, f32 fovy) {
    if ((field_0x6C & 1) == 0) return;
    if ((field_0x6C & 0x80) == 0) return;

    f32 step = field_0x80 * field_0x84;
    if (field_0x6C & 0x100) {
        // Fade in the kind selected by the mode, and the kind both modes show.
        for (int i = 0; i < 2; i++) {
            if (i == field_0xBE) {
                mChannels[i] += step;
                if (mChannels[i] > 1.0f) mChannels[i] = 1.0f;
            } else {
                mChannels[i] -= step;
                if (mChannels[i] < 0.0f) mChannels[i] = 0.0f;
            }
        }
        mChannels[2] += step;
        if (mChannels[2] > 1.0f) mChannels[2] = 1.0f;
    } else {
        for (int i = 0; i < 3; i++) {
            mChannels[i] -= step;
            if (mChannels[i] < 0.0f) mChannels[i] = 0.0f;
        }
    }

    LOLDBufHdr* buf = (LOLDBufHdr*)field_0x5C;
    field_0x70 = 0;
    mViewPos.x = viewMtx->_03;
    mViewPos.y = viewMtx->_13;
    mViewPos.z = viewMtx->_23;
    nw4r::math::MTX34 rot = *viewMtx;
    rot._03 = 0.0f;
    rot._13 = 0.0f;
    rot._23 = 0.0f;
    mViewDir.set(0.0f, 0.0f, -1.0f);
    PSMTXMultVec(rot, mViewDir, mViewDir);
    field_0x38 = 1.0f / ml::CVec3::dot(mViewDir, mViewDir);

    // Slopes of the view cone that refreshGroupFromList culls against.
    field_0x74 = 2.0f * ml::math::sin(0.5f * ml::math::degToRad(fovy));
    f32 rest = 90.0f - fovy;
    if (rest > 0.0f) {
        f32 cot = 1.0f / nw4r::math::TanRad(ml::math::degToRad(rest));
        field_0x78 = ml::math::sqrt(cot * cot + 1.0f);
    } else {
        field_0x78 = 100.0f;
    }

    field_0x60 = (LODBoxElem*)(field_0x5C + buf->field_0x38);
    field_0x64 = (u32*)Coli_GetBitTable_5A68();
    memset(field_0x64, 0, ((mCount_18 >> 5) + 1) * sizeof(u32));
    memset(mPairs, 0, buf->field_0x1C * (6 * sizeof(LODElem20*)));
    mHeadClr[0] = mHeadClr[1] = mHeadClr[2] = 0;
    mHeadSet[0] = mHeadSet[1] = mHeadSet[2] = 0;
    if ((field_0x6C & 0x8) == 0) {
        updateViewLayers(field_0x60);
    }
    rebuildElementChains(buf->field_0x1C);
    mG3dMgr.teardownSubEntries(&mMemMan);

    // Tell the scene when an element of the third chain needs the bloom pass.
    if (field_0x68 & 0x8) {
        LodDistanceLimit = ((field_0xB8 * 60) + field_0xBA) * 60 + field_0xBC;
        LodBufferBase = field_0x5C;
        LodObjectIndex = 2;
        if (mHeadClr[2] != 0) {
            int link = mHeadClr[2]->field_0x1A;
            while (link != sLodLinkSentinel[0]) {
                LODElem20* elem = &field_0x4[link];
                if (LOD::UnkClass_8046368C::dispatchLodPick(&field_0x94[elem->field_0x18])) {
                    CScnRootNw4r* root = getScnRootPtr(mView_1C);
                    root->mRedrawReq = 1;
                    break;
                }
                link = (u16)elem->mLinks[2];
            }
        }
    }
    refreshPaletteBinding();
}

// ---------------------------------------------------------------------------
// updateSubViewFrame: draw one element chain with the view matrix `viewMtx`.
// During the bloom pass that is chain 2 (opaque task only), with the shrinking
// elements drawn at the shrink ratio and put back afterwards; otherwise the
// opaque task draws chain 0 and the other one chain 1.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::updateSubViewFrame(const nw4r::math::MTX34* viewMtx, int opaque) {
    if (!(field_0x6C & 0x1)) return;
    if (!(field_0x6C & 0x2)) return;
    if (!(field_0x68 & 0x1)) return;

    LOLDBufHdr* buf = (LOLDBufHdr*)field_0x5C;
    int chain;
    s16 savedKind0;
    s16 savedKind1;
    if (getScnRootPtr(mView_1C)->mInBloomPass != 0) {
        if (opaque == 0) return;
        if (field_0x68 & 0x8) {
            chain = 2;
            if (field_0x6C & 0x600) {
                s32 value;
                if (field_0x6C & 0x200) {
                    value = 255.0f * (field_0x88 / field_0x8C);
                } else {
                    value = 255.0f * ((field_0x8C - field_0x88) / field_0x8C);
                }
                u16 kind = value;
                if (mShrinkElems[0] != 0) {
                    savedKind0 = mShrinkElems[0]->field_0xE;
                    mShrinkElems[0]->field_0xE = kind;
                    if (mShrinkElems[1] != 0) {
                        savedKind1 = mShrinkElems[1]->field_0xE;
                        mShrinkElems[1]->field_0xE = kind;
                    }
                }
            }
        } else {
            return;
        }
    } else if (opaque != 0) {
        bindLodChildren(viewMtx);
        if (!(field_0x68 & 0x2)) return;
        chain = 0;
    } else {
        if (!(field_0x68 & 0x4)) return;
        chain = 1;
    }

    OSSetGQR5(OS_GQR_TYPE_S16, 14);
    mG3dMgr.initLightScales();
    LodBufferBase = field_0x5C;
    LOD::UnkClass_8046368C::setupLodFrame(
        &viewMtx->m, field_0x94, &mG3dMgr, field_0x5C + buf->field_0x48,
        field_0x5C + buf->field_0x50, &mSubObject, field_0x90, field_0xC, (u16*)field_0xA0);
    LOD::UnkClass_804645CC::setupLodTexFog(mView_1C, &mG3dMgr);

    LodDistanceLimit = ((field_0xB8 * 60) + field_0xBA) * 60 + field_0xBC;
    LodCurrentResFile = &mResFile;
    u8* indTexMtx = field_0x5C + buf->field_0x5C;
    u8* texSel = field_0x5C + buf->field_0x28;
    u8* state = field_0x5C + buf->field_0x20;
    LodStateRecords = (LodStateRec*)state;
    LodTexSelRecords = (LodTexSel*)texSel;
    LodIndTexMtxRecords = (LodIndTexMtxEntry*)indTexMtx;
    if ((field_0x6C & 0x2000) && (field_0x6C & 0x1000)) {
        sLodTexPlttInfo = field_0xB0;
    }
    LOD::CLODCacheManagerS::initLodTables(field_0x5C + buf->field_0x58);
    if (field_0x6C & 0x40) {
        LOD::UnkClass_80466348::setTevSwapRedAlpha();
    } else {
        LOD::UnkClass_80466348::setTevSwapIdentity();
    }
    setLodFadeScalars(field_0xBE, mChannels[0], mChannels[1], mChannels[2]);

    if (mHeadClr[chain] != 0) {
        LodObjectIndex = chain;
        int idx = mHeadClr[chain]->field_0x1A;
        while (idx != sLodLinkSentinel[0]) {
            LODElem20* elem = &field_0x4[idx];
            if (!(elem->field_0x0 & (4 << chain))) {
                f32 dist = elem->field_0x4;
                sLodThresholdDist = dist;
                sLodEntryKeyThreshold = (s16)dist;
                if (elem->field_0x0 & (0x200 << chain)) {
                    LodObjectIndex = chain - 1;
                    LOD::UnkClass_8046368C::dispatchLodDraw(elem);
                    LodObjectIndex = chain;
                    if (elem->field_0x0 & 0x4000) {
                        LOD::UnkClass_8046368C::dispatchLodDraw(elem);
                    }
                } else {
                    LOD::UnkClass_8046368C::dispatchLodDraw(elem);
                }
            }
            idx = (u16)elem->mLinks[chain];
        }
    }
    if (mHeadSet[chain] != 0) {
        LodObjectIndex = chain;
        int idx = mHeadSet[chain]->field_0x1A;
        while (idx != sLodLinkSentinel[0]) {
            LODElem20* elem = &field_0x4[idx];
            f32 dist = elem->field_0x4;
            sLodThresholdDist = dist;
            sLodEntryKeyThreshold = (s16)dist;
            LOD::UnkClass_8046368C::bindLodCache(elem->field_0x18, elem->field_0x1A, 1.0f);
            idx = (u16)elem->mLinks[chain];
        }
    }
    LOD::UnkClass_804645CC::updateLodState();
    OSSetGQR5(OS_GQR_TYPE_S16, 0);

    if (chain == 2 && (field_0x6C & 0x600) && mShrinkElems[0] != 0) {
        mShrinkElems[0]->field_0xE = savedKind0;
        if (mShrinkElems[1] != 0) {
            mShrinkElems[1]->field_0xE = savedKind1;
        }
    }
}

// ---------------------------------------------------------------------------
// setPauseFlag: when `param` is zero set bit 3 of the +0x6C flag word,
// otherwise clear bit 6.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::setPauseFlag(int param) {
    LOD::UnkClass_8046D144* memMan = this;
    if (param != 0) {
        field_0x6C &= ~8;
    } else {
        field_0x6C |= 8;
    }
}

// ---------------------------------------------------------------------------
// attachSceneObjects: when `param` is nonzero, attach both g3d objects (+0xA8/
// +0xAC) to the scene groups from getScnGroupChild index 7/8 (notifying the
// group's g3d manager and re-attaching the object with its +0xE4 word), then
// store `param` into +0xB4 and set flag bit 0x800; otherwise clear +0xB4
// and the flag.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::attachSceneObjects(CScnItem* item) {
    LOD::UnkClass_8046D144* memMan = this;
    if (item) {
        if (field_0xA8) {
            nw4r::g3d::ScnGroup* group = getScnGroupChild(mView_1C, 7);
            if (!group->Empty()) {
                group->Remove(field_0xA8);
            }
            group->PushBack(field_0xA8);
        }
        if (field_0xAC) {
            nw4r::g3d::ScnGroup* group = getScnGroupChild(mView_1C, 8);
            if (!group->Empty()) {
                group->Remove(field_0xAC);
            }
            group->PushBack(field_0xAC);
        }
        field_0xB4 = item;
        field_0x6C = (field_0x6C | 0x800) & ~0x1000;
    } else {
        field_0xB4 = 0;
        field_0x6C &= ~0x1800;
    }
}

// ---------------------------------------------------------------------------
// setLodScaleAndRefresh: store the scale into +0x1CDC, then - while the +0x5C buffer
// is present - walk the elements and, for each whose +0x44 has bit 3 set and
// whose +0x47 descriptor's flag bits are nonzero, refresh the element via
// getScnHandle()->getMoverEntry and record the result byte at +0x1D.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::setLodScaleAndRefresh(float scale) {
    LOD::UnkClass_8046D144* memMan = this;
    field_0x1CDC = scale;
    if (field_0x5C == 0) return;
    LODElem48* p48 = field_0x90;
    LODElem20* p20 = field_0x4;
    LOLDBufHdr* buf = (LOLDBufHdr*)field_0x5C;
    u32 i = 0;
    while (i < buf->field_0x34) {
        if ((p48->field_0x44 & 8) &&
            (field_0x98[p48->field_0x47].field_0x0 & 3) != 0) {
            p20->field_0x1D = getScnHandle()->getMoverEntry(p48->field_0x40);
        }
        i++;
        p20++;
        p48++;
    }
}

// ---------------------------------------------------------------------------
// setTimeParams: stores the three short params into the 0xB8..0xBC fields.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::setTimeParams(u32 a, u32 b, u32 c) {
    LOD::UnkClass_8046D144* memMan = this;
    field_0xB8 = a;
    field_0xBA = b;
    field_0xBC = c;
}

// ---------------------------------------------------------------------------
// clearElementFlag: when the LOD system is enabled, walk every element matching
// `task` and clear bit 1 of its flag word (retail keeps one loop copy).
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::clearElementFlag(int task) {
    LOD::UnkClass_8046D144* memMan = this;
    if (!(field_0x6C & 1)) return;
    LODElem48* p48 = field_0x90;
    LODElem20* p20 = field_0x4;
    int i = 0;
    while (i < mCount_18) {
        if (p48->field_0x40 == task) p20->field_0x0 &= ~2u;
        i++;
        p48++;
        p20++;
    }
}

// ---------------------------------------------------------------------------
// setElementFlag: when the LOD system is enabled, walk every element matching
// `task` and set bit 1 of its flag word.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::setElementFlag(int task) {
    LOD::UnkClass_8046D144* memMan = this;
    if (!(field_0x6C & 1)) return;
    LODElem48* p48 = field_0x90;
    LODElem20* p20 = field_0x4;
    int i = 0;
    while (i < mCount_18) {
        if (p48->field_0x40 == task) p20->field_0x0 |= 2u;
        i++;
        p48++;
        p20++;
    }
}

// ---------------------------------------------------------------------------
// toggleElementFlag: when the LOD system is enabled, walk every element matching
// `task` and flip bit 1 of its flag word - set when `flag` is zero, cleared
// otherwise (retail keeps two copies of the loop, one per bit operation).
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::toggleElementFlag(int task, int flag) {
    LOD::UnkClass_8046D144* memMan = this;
    if (flag) {
        if (!(field_0x6C & 1)) return;
        int i = 0;
        LODElem20* p20;
        LODElem48* p48;
        p48 = field_0x90;
        p20 = field_0x4;
        while (i < mCount_18) {
            if (p48->field_0x40 == task) p20->field_0x0 &= ~2u;
            i++;
            p48++;
            p20++;
        }
    } else {
        if (!(field_0x6C & 1)) return;
        int i = 0;
        LODElem20* p20;
        LODElem48* p48;
        p48 = field_0x90;
        p20 = field_0x4;
        while (i < mCount_18) {
            if (p48->field_0x40 == task) p20->field_0x0 |= 2u;
            i++;
            p48++;
            p20++;
        }
    }
}

// ---------------------------------------------------------------------------
// isElementFlagClear: when the LOD system is enabled, walk every element matching
// `task`; on the first match return whether bit 1 of its flag word is clear
// (bool; retail materializes !(flag&2) via rlwinm/cntlzw/srwi).
// ---------------------------------------------------------------------------
bool LOD::UnkClass_8046D144::isElementFlagClear(int task) {
    LOD::UnkClass_8046D144* memMan = this;
    if (field_0x6C & 1) {
        int i = 0;
        LODElem48* p48 = field_0x90;
        LODElem20* p20 = field_0x4;
        while (i < mCount_18) {
            if (p48->field_0x40 == task) {
                return !(p20->field_0x0 & 2);
            }
            i++;
            p48++;
            p20++;
        }
    }
    return false;
}

// ---------------------------------------------------------------------------
// setElementLodLevel: when the LOD system is enabled, compute a fixed-point scale
// (u16 truncation of pool*f1) and store it into field_0xE of every element
// matching `task`.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::setElementLodLevel(int task, f32 value) {
    if (!(field_0x6C & 1)) return;
    u16 v = (u16)(s32)(255.0f * value);
    LODElem48* p48 = field_0x90;
    LODElem20* p20 = field_0x4;
    int i = 0;
    while (i < mCount_18) {
        if (p48->field_0x40 == task) {
            p20->field_0xE = (s16)v;
        }
        i++;
        p48++;
        p20++;
    }
}

// ---------------------------------------------------------------------------
// configureShrinkTargets: per-element enable/disable driven by a distance value.
// While the manager is enabled (bit 0 of +0x6C): when bit 0x400 is set the
// two cached element slots (+0x54/+0x58) get their flag word's bit 0x10
// re-set; then the +0x6C word has its 0x200/0x400 marker bits cleared, and
// a value greater than zero records up to two matching element pointers
// into +0x54/+0x58 (clearing their bit 0x10) and sets the 0x200/0x400 marker
// according to `flag`, while a non-positive value walks the matching
// elements setting/clearing their bit 0x10 per `flag`.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::configureShrinkTargets(f32 val, int task, int flag) {
    u32 flags = field_0x6C;
    if (!(flags & 1)) return;
    if (flags & 0x400) {
        if (mShrinkElems[0] != 0) mShrinkElems[0]->field_0x0 |= 0x10;
        if (mShrinkElems[1] != 0) mShrinkElems[1]->field_0x0 |= 0x10;
    }
    f32 zero = 0.0f;
    // Reloaded after the aliasing |0x10 stores above.
    flags = field_0x6C & ~0x600u;
    field_0x6C = flags;
    if (val <= zero) {
        if (!(flags & 1)) return;
        int i;
        LODElem20* p20;
        LODElem48* p48 = field_0x90;
        p20 = field_0x4;
        i = 0;
        while (i < mCount_18) {
            if (p48->field_0x40 == task) {
                if (flag != 0) {
                    p20->field_0x0 &= ~0x10u;
                } else {
                    p20->field_0x0 |= 0x10u;
                }
            }
            i++;
            p48++;
            p20++;
        }
    } else {
        // Positive value: store the pair and remember up to two matches.
        int found = 0;
        LODElem48* p48 = field_0x90;
        LODElem20* p20 = field_0x4;
        int i = 0;
        field_0x88 = zero;
        field_0x8C = val;
        mShrinkElems[0] = 0;
        mShrinkElems[1] = 0;
        while (i < mCount_18) {
            if (p48->field_0x40 == task) {
                mShrinkElems[found] = p20;
                found++;
                p20->field_0x0 &= ~0x10u;
                if (found >= 2) break;
            }
            i++;
            p48++;
            p20++;
        }
        if (found != 0) {
            if (flag != 0) {
                field_0x6C |= 0x200;
            } else {
                field_0x6C |= 0x400;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// setElementVisibility: when the LOD system is enabled, walk every element matching
// `task` and set/clear bit 0x10 of its flag word according to `flag`.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::setElementVisibility(int task, int flag) {
    LOD::UnkClass_8046D144* memMan = this;
    if (!(field_0x6C & 1)) return;
    LODElem48* p48 = field_0x90;
    LODElem20* p20 = field_0x4;
    int i = 0;
    while (i < mCount_18) {
        if (p48->field_0x40 == task) {
            if (flag != 0) {
                p20->field_0x0 &= ~0x20;
            } else {
                p20->field_0x0 |= 0x20;
            }
        }
        i++;
        p48++;
        p20++;
    }
}

// ---------------------------------------------------------------------------
// setElementScale: if the LOD system is enabled, push the scale value into
// every element whose id matches `task`; elements with the follow-through
// flag bit and a nonzero enable field then refresh their animation state.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::setElementScale(int task, f32 v) {
    if (field_0x6C & 1) {
        LODElem48* p48 = field_0x90;
        LODElem20* p20 = field_0x4;
        int i = 0;
        while (i < mCount_18) {
            if (p48->field_0x40 == task) {
                p20->field_0x4 = v;
                if (p48->field_0x44 & 8) {
                    if (p48->field_0x42 != 0) {
                        p20->checkLodFlagState();
                    }
                }
            }
            i++;
            p48++;
            p20++;
        }
    }
}

// ---------------------------------------------------------------------------
// refreshElementScale: same id walk as setElementScale, but the active value is
// refreshed from the cached value instead of a parameter.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::refreshElementScale(int task) {
    LOD::UnkClass_8046D144* memMan = this;
    if (field_0x6C & 1) {
        LODElem48* p48 = field_0x90;
        LODElem20* p20 = field_0x4;
        int i = 0;
        while (i < mCount_18) {
            if (p48->field_0x40 == task) {
                p20->field_0x4 = p20->field_0x8;
                if (p48->field_0x44 & 8) {
                    if (p48->field_0x42 != 0) {
                        p20->checkLodFlagState();
                    }
                }
            }
            i++;
            p48++;
            p20++;
        }
    }
}

// ---------------------------------------------------------------------------
// getElementScale: when the LOD system is enabled, return the +0x4 float of the
// first element matching `task`, else the A6C0 pool constant.
// ---------------------------------------------------------------------------
f32 LOD::UnkClass_8046D144::getElementScale(int task) {
    LOD::UnkClass_8046D144* memMan = this;
    if (field_0x6C & 1) {
        LODElem48* p48 = field_0x90;
        LODElem20* p20 = field_0x4;
        int i = 0;
        while (i < mCount_18) {
            if (p48->field_0x40 == task) {
                return p20->field_0x4;
            }
            i++;
            p48++;
            p20++;
        }
    }
    return 0.0f;
}

// ---------------------------------------------------------------------------
// updateElementVisibility: when the LOD system is enabled, walk every element matching
// `task`; when `flag` is nonzero and the element's +0x42 is nonzero, clear
// bits 0x120 of its flag word; otherwise set bit 0x100 when +0x44 bit 3 is
// set, else bit 0x40.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::updateElementVisibility(int task, int flag) {
    LOD::UnkClass_8046D144* memMan = this;
    if (!(field_0x6C & 1)) return;
    LODElem48* p48 = field_0x90;
    LODElem20* p20 = field_0x4;
    int i = 0;
    while (i < mCount_18) {
        if (p48->field_0x40 == task) {
            if (flag != 0 && p48->field_0x42 != 0) {
                p20->field_0x0 &= ~0x40;
                p20->field_0x0 &= ~0x100;
            } else {
                if (p48->field_0x44 & 8) {
                    p20->field_0x0 |= 0x100;
                } else {
                    p20->field_0x0 |= 0x40;
                }
            }
        }
        i++;
        p48++;
        p20++;
    }
}

// ---------------------------------------------------------------------------
// setElementFlag80: when the LOD system is enabled, walk every element matching
// `task` and set/clear bit 7 of its flag word according to `flag`.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::setElementFlag80(int task, int flag) {
    LOD::UnkClass_8046D144* memMan = this;
    if (!(field_0x6C & 1)) return;
    LODElem48* p48 = field_0x90;
    LODElem20* p20 = field_0x4;
    int i = 0;
    while (i < mCount_18) {
        if (p48->field_0x40 == task) {
            if (flag != 0) {
                p20->field_0x0 |= 0x80;
            } else {
                p20->field_0x0 &= ~0x80;
            }
        }
        i++;
        p48++;
        p20++;
    }
}

// ---------------------------------------------------------------------------
// linkTaskElements: for each element matching `task`, when its byte state (+0x1E)
// differs from `value` and the 0x1000 flag is set, refresh +0x1C/+0x1E/+0x1F
// and link the element into the index-linked list (head/tail at +0x10/+0x14)
// unless it is already linked (0x10000 flag).
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::linkTaskElements(int task, int value) {
    LOD::UnkClass_8046D144* memMan = this;
    if (!(field_0x6C & 1)) return;
    LODElem48* p48 = field_0x90;
    LODElem20* p20 = field_0x4;
    int i = 0;
    while (i < mCount_18) {
        if (p48->field_0x40 == task) {
            int changed;
            if (p20->field_0x1E != value && (p20->field_0x0 & 0x1000)) {
                p20->field_0x0 |= 0x2000;
                changed = 1;
                p20->field_0x1F = p20->field_0x1E;
                p20->field_0x1E = value;
                p20->field_0x1C = 0;
            } else {
                changed = 0;
            }
            if (changed) {
                if (!(p20->field_0x0 & 0x10000)) {
                    LODElem20* tail = field_0x14;
                    if (tail == 0) {
                        field_0x10 = p20;
                    } else {
                        int own = p20->field_0x1A;  // int temp forces retail lha (sign-extend)
                        tail->field_0x16 = own;
                    }
                    field_0x14 = p20;
                    p20->field_0x16 = sLodLinkSentinel[0];
                    p20->field_0x0 |= 0x10000;
                }
            }
        }
        i++;
        p48++;
        p20++;
    }
}

// ---------------------------------------------------------------------------
// getElementState:
// first element matching `task`, or 0.
// ---------------------------------------------------------------------------
u16 LOD::UnkClass_8046D144::getElementState(int task) {
    LOD::UnkClass_8046D144* memMan = this;
    if (field_0x6C & 1) {
        LODElem48* p48 = field_0x90;
        LODElem20* p20 = field_0x4;
        int i = 0;
        while (i < mCount_18) {
            if (p48->field_0x40 == task) {
                return p20->field_0x1E;
            }
            i++;
            p48++;
            p20++;
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// setElementCachedValue: when the LOD system is enabled, store `value` into the +0x8
// float of every element matching `task`.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::setElementCachedValue(int task, f32 value) {
    if (!(field_0x6C & 1)) return;
    LODElem48* p48 = field_0x90;
    LODElem20* p20 = field_0x4;
    int i = 0;
    while (i < mCount_18) {
        if (p48->field_0x40 == task) {
            p20->field_0x8 = value;
        }
        i++;
        p48++;
        p20++;
    }
}

// ---------------------------------------------------------------------------
// getElementCachedValue: when the LOD system is enabled, return the +0x8 float of the
// first element matching `task`, else the A6C0 pool constant.
// ---------------------------------------------------------------------------
f32 LOD::UnkClass_8046D144::getElementCachedValue(int task) {
    LOD::UnkClass_8046D144* memMan = this;
    if (field_0x6C & 1) {
        LODElem48* p48 = field_0x90;
        LODElem20* p20 = field_0x4;
        int i = 0;
        while (i < mCount_18) {
            if (p48->field_0x40 == task) {
                return p20->field_0x8;
            }
            i++;
            p48++;
            p20++;
        }
    }
    return 0.0f;
}

// ---------------------------------------------------------------------------
// updateSingleElement: when the LOD system is enabled, scale the base value by the
// current frame delta and forward the matching element to updateElementLod.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::updateSingleElement(int id) {
    LOD::UnkClass_8046D144* memMan = this;
    if (field_0x6C & 1) {
        f32 dt = mView_1C->getFrameDelta();
        field_0x80 = mFloat_7C * dt;
        LODElem48* p48 = field_0x90;
        LODElem20* p20 = field_0x4;
        int i = 0;
        while (i < mCount_18) {
            if (p48->field_0x40 == id) {
                updateElementLod(p20);
            }
            i++;
            p48++;
            p20++;
        }
    }
}

void LOD::UnkClass_8046D144::setBaseScale(float a) { mSubObject.field_0x120C = a; mFloat_7C = a; }

// ---------------------------------------------------------------------------
// configureFadeMode: when `mode` is nonzero, publish the `value` short into +0xBE
// and set flag bit 0x100 of +0x6C (forcing +0xBE to 1 when value >= 2);
// otherwise clear the flag.  Then scale +0x84 by 1/f1 unless f1 matches the
// A6C0 pool constant (then the stored scale is used as-is).
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::configureFadeMode(int mode, int value, f32 fadeTime) {
    if (mode) {
        field_0xBE = value;
        field_0x6C |= 0x100;
        if ((s16)value >= 2) {
            field_0xBE = 1;
        }
    } else {
        field_0x6C &= ~0x100;
    }
    if (fadeTime) {
        field_0x84 = 1.0f / fadeTime;
    } else {
        field_0x84 = 1.0f;
    }
}

// ---------------------------------------------------------------------------
// updateViewLayers: per-frame update.  A nonzero scene-check result with the
// 0x20 flag of field_0x6C clear sets bit 4 of field_0x68, otherwise it is
// cleared.  Then the view descriptor's u16 group at +0x18 (count followed by
// element indices) refreshes each referenced box element, the +0x1C group
// feeds refreshGroupFromList, and the pass ends with updateElementsByDesc.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::updateViewLayers(LODBoxElem* view) {
    LOD::UnkClass_8046D144* memMan = this;
    if (ScnRes_IsStateActive_E4A0() != 0 && (field_0x6C & 0x20) == 0) {
        field_0x68 |= 0x10;
    } else {
        field_0x68 &= ~0x10;
    }
    if (view->field_0x18 != 0) {
        u8* p = field_0x5C;
        p += view->field_0x18;
        u16* entries = (u16*)(p + 2);
        u16 count = *(u16*)p;
        int i = 0;
        while (i < count) {
            updateBoxElement(&field_0x60[*entries]);
            i++;
            entries++;
        }
    }
    if (view->field_0x1C != 0) {
        u8* group = field_0x5C + view->field_0x1C;
        u16 count = *(u16*)group;
        refreshGroupFromList(count, (LODTypedElem*)(group + 2));
    }
    updateElementsByDesc();
}

// ---------------------------------------------------------------------------
// updateBoxElement: if the element box overlaps the manager's box (a degenerate
// point at +0x20), refresh the element's u16 child groups the same way as
// updateViewLayers.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::updateBoxElement(LODBoxElem* box) {
    if (box->mMinX < mViewPos.x) return;
    if (box->mMinY < mViewPos.y) return;
    if (box->mMinZ < mViewPos.z) return;
    if (box->mMaxX > mViewPos.x) return;
    if (box->mMaxY > mViewPos.y) return;
    if (box->mMaxZ > mViewPos.z) return;
    if (box->field_0x18 != 0) {
        u8* p = field_0x5C;
        p += box->field_0x18;
        u16* entries = (u16*)(p + 2);
        u16 count = *(u16*)p;
        int i = 0;
        while (i < count) {
            updateBoxElement(&field_0x60[*entries]);
            i++;
            entries++;
        }
    }
    if (box->field_0x1C != 0) {
        u8* group = field_0x5C + box->field_0x1C;
        u16 count = *(u16*)group;
        refreshGroupFromList(count, (LODTypedElem*)(group + 2));
    }
}

// refreshGroupFromList: links every element of a box's list that is near enough
// and inside the view cone into the draw chains.  The bitmap at field_0x64
// keeps an element that several boxes list from being handled twice.
void LOD::UnkClass_8046D144::refreshGroupFromList(u16 count, LODTypedElem* list) {
    ml::CVec3 delta;
    ml::CVec3 side;
    for (int i = 0; i < count; i++, list++) {
        u16 idx = list->mElem;
        if (field_0x64[idx >> 5] & (1 << (idx & 0x1F))) {
            continue;
        }
        if (field_0x4[idx].field_0x0 & 2) {
            field_0x64[idx >> 5] |= 1 << (idx & 0x1F);
            continue;
        }
        LODElem48* desc = &field_0x90[idx];
        LODTypeDesc18* type = &field_0x94[list->mType];
        nw4r::math::VEC3Sub(delta, desc->mPos, mViewPos);
        f32 distSq = ml::CVec3::dot(delta, delta);
        if (!(type->field_0xC * type->field_0xC > distSq)) {
            continue;
        }
        if (type->field_0x6 == 1) {
            field_0x64[list->mElem >> 5] |= 1 << (list->mElem & 0x1F);
            mG3dMgr.bindResMdl(mView_1C, type->field_0x0, idx, (const f32*)desc);
            continue;
        }
        LODElem20* elem = &field_0x4[list->mElem];
        s32 slot;
        if (type->mFlags & 0x8000) {
            if (!mG3dMgr.acquireResFileSlot(&mMemMan, type->field_0x0, &slot)) {
                continue;
            }
            elem->field_0x0 |= 1;
        } else {
            slot = list->mType;
            elem->field_0x0 &= ~1;
        }
        field_0x64[list->mElem >> 5] |= 1 << (list->mElem & 0x1F);
        f32 radiusSq = desc->field_0x38 * desc->field_0x38;
        if (radiusSq < distSq) {
            f32 depth = nw4r::math::VEC3Dot(mViewDir, delta);
            if (depth <= 0.0f) {
                f32 along = depth * field_0x38;
                if (radiusSq < along * along) {
                    continue;
                }
                nw4r::math::VEC3Scale(side, mViewDir, along);
                nw4r::math::VEC3Sub(side, delta, side);
                f32 limit = along * field_0x74 + desc->field_0x38 * field_0x78;
                if (ml::CVec3::dot(side, side) > limit * limit) {
                    continue;
                }
            } else {
                f32 along = depth * field_0x38;
                nw4r::math::VEC3Scale(side, mViewDir, along);
                nw4r::math::VEC3Sub(side, delta, side);
                f32 limit = along * field_0x74 + desc->field_0x38 * field_0x78;
                if (ml::CVec3::dot(side, side) > limit * limit) {
                    continue;
                }
            }
            if ((field_0x68 & 0x10) && (desc->field_0x44 & 1)) {
                if (ScnRes_Notify2Word_E458(&mViewPos, desc)) {
                    continue;
                }
            }
        }
        if (elem->field_0xE != 0) {
            elem->field_0x18 = slot;
            linkElementToChains(elem, list->mType, &delta);
        }
    }
}

// ---------------------------------------------------------------------------
// updateElementsByDesc: the same pass for the animated elements, which can be
// anywhere and are not in a box.  Each takes the first type of its descriptor
// that is near enough, and gets the matrix it is drawn with.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::updateElementsByDesc() {
    if (field_0xA4 == 0) {
        return;
    }
    LODOut48* out = field_0xC;
    LODDesc74* d = field_0x9C;
    ml::CVec3 delta;
    ml::CVec3 side;
    for (int i = 0; i < field_0xA4; i++, d++) {
        int typeCount = d->field_0x6;
        u16* elems = (u16*)(field_0x5C + d->field_0x18);
        for (int j = 0; j < d->field_0x4; j++, out++) {
            LODElem20* elem = &field_0x4[elems[j]];
            if (elem->field_0x0 & 2) {
                continue;
            }
            LODElem48* desc = &field_0x90[elems[j]];
            nw4r::math::VEC3Sub(delta, out->mPos, mViewPos);
            f32 distSq = ml::CVec3::dot(delta, delta);
            for (int k = 0; k < typeCount; k++) {
                LODTypeDesc18* type = &field_0x94[d->mTypes[k]];
                if (!(type->field_0xC * type->field_0xC > distSq)) {
                    continue;
                }
                s32 slot;
                if (type->field_0x6 == 1) {
                    mG3dMgr.bindResMdl(mView_1C, type->field_0x0, elems[j], (const f32*)desc);
                    break;
                }
                if (type->mFlags & 0x8000) {
                    if (!mG3dMgr.acquireResFileSlot(&mMemMan, type->field_0x0, &slot)) {
                        continue;
                    }
                    elem->field_0x0 |= 1;
                } else {
                    slot = d->mTypes[k];
                    elem->field_0x0 &= ~1;
                }
                f32 radiusSq = desc->field_0x38 * desc->field_0x38;
                if (radiusSq < distSq) {
                    f32 depth = nw4r::math::VEC3Dot(mViewDir, delta);
                    if (depth <= 0.0f) {
                        f32 along = depth * field_0x38;
                        if (radiusSq < along * along) {
                            continue;
                        }
                        nw4r::math::VEC3Scale(side, mViewDir, along);
                        nw4r::math::VEC3Sub(side, delta, side);
                        f32 limit = along * field_0x74 + desc->field_0x38 * field_0x78;
                        if (ml::CVec3::dot(side, side) > limit * limit) {
                            continue;
                        }
                    } else {
                        f32 along = depth * field_0x38;
                        nw4r::math::VEC3Scale(side, mViewDir, along);
                        nw4r::math::VEC3Sub(side, delta, side);
                        f32 limit = along * field_0x74 + desc->field_0x38 * field_0x78;
                        if (ml::CVec3::dot(side, side) > limit * limit) {
                            continue;
                        }
                    }
                }
                if (elem->field_0xE == 0) {
                    continue;
                }
                elem->field_0x18 = slot;
                linkElementToChains(elem, d->mTypes[k], &delta);
                if (d->field_0x24 & 0x1C) {
                    f32 angle = out->field_0x44;
                    bool rotated = false;
                    ml::CMat34 rot;
                    out->mMtx.set(
                        desc->mMtx[0], desc->mMtx[1], desc->mMtx[2], 0.0f,
                        desc->mMtx[3], desc->mMtx[4], desc->mMtx[5], 0.0f,
                        desc->mMtx[6], desc->mMtx[7], desc->mMtx[8], 0.0f);
                    if (d->field_0x24 & 0x4) {
                        rot.setRotX(ml::math::degToRad(angle * d->field_0x34));
                        rotated = true;
                    }
                    if (d->field_0x24 & 0x8) {
                        if (rotated) {
                            rot.addRotY(ml::math::degToRad(angle * d->field_0x38));
                        } else {
                            rot.setRotY(ml::math::degToRad(angle * d->field_0x38));
                            rotated = true;
                        }
                    }
                    if (d->field_0x24 & 0x10) {
                        if (rotated) {
                            rot.addRotZ(ml::math::degToRad(angle * d->field_0x3C));
                        } else {
                            rot.setRotZ(ml::math::degToRad(angle * d->field_0x3C));
                        }
                    }
                    ml::CMat34::mul(out->mMtx, rot, out->mMtx);
                    out->mMtx.m[0][3] = out->mPos.x;
                    out->mMtx.m[1][3] = out->mPos.y;
                    out->mMtx.m[2][3] = out->mPos.z;
                } else {
                    out->mMtx.set(
                        desc->mMtx[0], desc->mMtx[1], desc->mMtx[2], out->mPos.x,
                        desc->mMtx[3], desc->mMtx[4], desc->mMtx[5], out->mPos.y,
                        desc->mMtx[6], desc->mMtx[7], desc->mMtx[8], out->mPos.z);
                }
                break;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// refreshPaletteBinding: texture-palette binding refresh.  While flag bits 0x800 and
// 0x2000 are set, walk the scene's model list looking for the model registered
// at +0xB4; when found (and the 0x1000 bit was still clear), set it and resolve
// every texture name of the shared-buffer texture table against the model's
// ResMdl, storing each resolved ResTexPlttInfo pointer into the u32 array at
// +0xB0.  If no model matched, clear +0xB4 and drop flag bits 0x180000.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::refreshPaletteBinding() {
    u32 flags = field_0x6C;
    if (!(flags & 0x800)) return;
    if (!(flags & 0x2000)) return;
    bool notFound = true;
    // The item-pool sub-list lives behind the scene's +0x60 pointer.
    CScnItemList* items = mView_1C->mItemPool->lookupSubPool(1);
    _reslist_node<CScnItem*>* anchor = items->mStartNodePtr;
    for (_reslist_node<CScnItem*>* node = anchor->mNext; node != anchor; node = node->mNext) {
        if (node->mItem != field_0xB4) continue;
        notFound = false;
        if (field_0x6C & 0x1000) break;
        field_0x6C |= 0x1000;
        u8* buf = field_0x5C;
        LODTexGroup* group = (LODTexGroup*)(buf + ((LOLDBufHdr*)buf)->field_0x70);
        u32* names = group->mOffsets;
        CScnItemModelNw4r* model = dynamic_cast<CScnItemModelNw4r*>(node->mItem);
        if (model == NULL) break;
        nw4r::g3d::ResMdl mdl(model->field_0x146C);
        int numEntries = mdl.GetResTexPlttInfoOffsetFromTexNameNumEntries();
        int count = group->mCount;
        for (int i = 0; i < count; i++) {
            const char* name = (const char*)group + names[i];
            for (int j = 0; j < numEntries; j++) {
                nw4r::g3d::ResTexPlttInfoOffset offset =
                    mdl.GetResTexPlttInfoOffsetFromTexName((u32)j);
                field_0xB0[i] = offset.GetResTexPlttInfo(0);
                if (strcmp(field_0xB0[i].GetName(), name) == 0) break;
            }
        }
        break;
    }
    if (notFound) {
        field_0x6C &= ~0x1800u;
        field_0xB4 = 0;
    }
}

// ---------------------------------------------------------------------------
// unlinkElement: unlink `elem` from the index-linked list.  Each element's
// +0x16 holds the next element index (sentinel sLodLinkSentinel) and +0x1A the
// element's own index; head removal advances the head, empty-list removal
// clears both pointers, and mid-list removal splices the successor into the
// predecessor's link.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::unlinkElement(LODElem20* elem) {
    if (!(elem->field_0x0 & 0x10000)) return;
    elem->field_0x0 &= ~0x10000;
    if (field_0x14 == 0 || field_0x10 == 0) {
        elem->field_0x16 = sLodLinkSentinel[0];
        return;
    }
    if (field_0x10 == elem) {
        int next = elem->field_0x16;
        if (next != sLodLinkSentinel[0]) {
            field_0x10 = &field_0x4[next];
        } else {
            field_0x10 = 0;
            field_0x14 = 0;
        }
    } else {
        // Mid-list removal: walk from the head via +0x1A indices until the
        // predecessor of `elem` is found.  The sentinel is kept live across
        // the loop; field_0x4 and elem->field_0x16 are re-read per iteration.
        u32 sentinel;
        s16 elemIdx = elem->field_0x1A;
        int idx = field_0x10->field_0x1A;
        sentinel = sLodLinkSentinel[0];
        while ((u32)idx != sentinel) {
            LODElem20* p = &field_0x4[idx];
            if (p->field_0x16 == elemIdx) {
                p->field_0x16 = elem->field_0x16;
                if (field_0x14 == elem) field_0x14 = p;
                break;
            }
            idx = p->field_0x16;
        }
    }
    elem->field_0x16 = sLodLinkSentinel[0];
}

// ---------------------------------------------------------------------------
// linkElementToChains: per-element chain update.  The element is linked into the
// +0x8 pair array (six pointers per id: {elem,next} for each of the three
// chain slots).  The descriptor's flag bits select the chain slots; bits 0/1
// of the +0x4 flags also drive the +0x0 flag-word update.  When the 0x80
// descriptor bit is set the element's +0xC distance is nudged toward the
// 0..0xff range based on the squared horizontal length of `v`.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::linkElementToChains(
    LODElem20* elem, u16 id, const ml::CVec3* v)
{

    LODTypeDesc18* desc = &field_0x94[id];
    int base = id * 6;
    s32 flag1 = 0;
    s32 flag2 = 0;
    field_0x70 |= desc->mFlags;
    field_0x68 |= 1;
    if (elem->field_0xE != 0xff) {
        flag1 = 1;
        flag2 = 1;
    } else if (elem->field_0x0 & 0x8000) {
        flag1 = 1;
    }
    if (desc->mFlags & 0x80) {
        f32 dist2 = v->x * v->x + v->z * v->z;
        s32 t = elem->field_0xC;
        if (dist2 < desc->mThreshold) {
            t -= 26;
            if (t < 0) {
                t = 0;
            } else {
                flag1 = 1;
                flag2 = 1;
            }
        } else {
            t += 51;
            if (t > 0xff) {
                t = 0xff;
            } else {
                flag1 = 1;
                flag2 = 1;
            }
        }
        elem->field_0xC = (s16)t;
    }
    if (flag1) {
        if (flag2 && (desc->mFlags & 1)) {
            elem->field_0x0 |= 0x8404;
            if (desc->mFlags & 2) {
                elem->field_0x0 |= 0x4000;
            } else {
                elem->field_0x0 &= ~0x4000u;
                field_0x68 |= 4;
                if (mPairs[base + 2] != 0) {
                    mPairs[base + 3]
                        ->mLinks[1] = elem->field_0x1A;
                } else {
                    mPairs[base + 2] = elem;
                }
                mPairs[base + 3] = elem;
                return;
            }
        } else {
            elem->field_0x0 &= ~0x8000u;
            elem->field_0x0 &= ~0x4u;
            elem->field_0x0 &= ~0x400u;
            elem->field_0x0 &= ~0x4000u;
        }
    }
    for (int i = 0, w = base; i < 3; i++, w += 2) {
        if (desc->mFlags & (1 << i)) {
            field_0x68 |= (2 << i);
            if (mPairs[w] != 0) {
                mPairs[w + 1]
                    ->mLinks[i] = elem->field_0x1A;
            } else {
                mPairs[w] = elem;
            }
            mPairs[w + 1] = elem;
        }
    }
}

// ---------------------------------------------------------------------------
// rebuildElementChains: rebuild the six element chains from the pair array at +0x8.
// Each pair is { element, next }; the element's bit-0 flag selects the
// bit0-set chain (heads at +0x48) or the bit0-clear chain (heads at +0x3C).
// Element i of a group links into the group's chain through the u16 link
// field at +0x10+2*i, and each chain's final tail is terminated with the
// sentinel index.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::rebuildElementChains(int count) {
    LOD::UnkClass_8046D144* memMan = this;
    // Retail strength-reduces the inner loop to pointer/offset induction
    // (mtctr/bdnz over 3, pre-advanced tail/head/pair pointers), so the
    // source keeps explicit inductions instead of [i]/[w] indexing.
    // Declaration order drives saved-reg colors (ascending): bo, t1, off,
    // hb, t2, bound, w.  Assignments stay in prologue order (bound first).
    int bo;
    LODElem20** t1;
    int off;
    u8* hb;
    LODElem20** t2;
    int bound;
    int w;
    LODElem20* tail2[3] = { 0, 0, 0 };
    LODElem20* tail1[3] = { 0, 0, 0 };
    bound = count * 6;
    w = 0;
    bo = 0;
    while (w < bound) {
        t1 = tail1;
        off = 0;
        hb = (u8*)memMan;
        t2 = tail2;
        for (int k = 0; k < 3; k++) {
            LODElem20* elem = *(LODElem20**)((u8*)memMan->mPairs + bo);
            if (elem != 0) {
                if (elem->field_0x0 & 1) {
                    if (*t1 != 0) {
                        *(s16*)((u8*)*t1 + 0x10 + off) = elem->field_0x1A;
                    } else {
                        *(LODElem20**)(hb + 0x48) = elem;
                    }
                    *t1 = *(LODElem20**)((u8*)memMan->mPairs + bo + 4);
                } else {
                    if (*t2 != 0) {
                        *(s16*)((u8*)*t2 + 0x10 + off) = elem->field_0x1A;
                    } else {
                        *(LODElem20**)(hb + 0x3C) = elem;
                    }
                    *t2 = *(LODElem20**)((u8*)memMan->mPairs + bo + 4);
                }
            }
            t1++;
            off += 2;
            hb += 4;
            t2++;
            bo += 8;
            w += 2;
        }
    }
    for (int i = 0; i < 3; i++) {
        if (tail2[i] != 0) {
            tail2[i]->mLinks[i] = (u16)sLodLinkSentinel[0];
        }
        if (tail1[i] != 0) {
            tail1[i]->mLinks[i] = (u16)sLodLinkSentinel[0];
        }
    }
}

// ---------------------------------------------------------------------------
// updateElementLod: per-element LOD update.  While both 0x1000/0x2000 flags are
// set the +0x1C byte counts toward 0x5A; reaching it clears 0x2000 and (when
// the element's descriptor has no enable flag) unlinks the element from the
// index list.  The main pass computes the signed frame step (byte param
// scaled by the frame value, or the frame value itself) and clamps the
// element value between the cached upper bound and the zero lower bound;
// with the descriptor's bit-3 flag a +0x98 record supplies both bounds.
// A changed or already-linked element is re-linked (the 0x100 flag restores
// the old value and sets bit 6), the step-scaled value is published to the
// shared LOD distance globals, and the record's render bits drive the
// billboard/submit helpers.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::updateElementLod(LODElem20* elem) {
    if ((elem->field_0x0 & 0x1000) && (elem->field_0x0 & 0x2000)) {
        s32 cnt = elem->field_0x1C;
        if (cnt + 1 >= 0x5A) {
            // Expired element: clear the enable bit; unlink when idle.
            elem->field_0x0 &= ~0x2000;
            LODElem48* d0 = &field_0x90[elem->field_0x1A];
            if (d0->field_0x42 == 0) {
                unlinkElement(elem);
            }
        } else {
            elem->field_0x1C = cnt + 1;
        }
    }
    if ((elem->field_0x0 & 0x40) != 0 || (elem->field_0x0 & 0x2) != 0) {
        return;
    }
    {
        LODElem48* desc = &field_0x90[elem->field_0x1A];
        f32 lo;
        f32 hi = elem->field_0x8;   // upper bound (cached value)
        lo = 0.0f;       // lower bound (0.0f)
        f32 orig;
        f32 step;
        if (desc->field_0x44 & 2) {
            // Integer byte parameter -> float via the 0x4330_0000 exponent
            // trick (MWCC expands the direct cast itself).
            f32 base = 0.1f * (f32)desc->field_0x46;
            step = base * field_0x80;
        } else {
            step = field_0x80;
        }

        if (desc->field_0x44 & 8) {
            orig = elem->field_0x4;
            LODRec1C* rec = &field_0x98[desc->field_0x47];
            if (rec->field_0x0 & 4) {
                // Optional record clamp threshold (u16 -> float).
                f32 th = (f32)rec->field_0xA;
                if (orig >= th) {
                    u32 bit7 = elem->field_0x0 & 0x80;
                    if (bit7) {
                        hi = th;
                    }
                    if (!bit7) {
                        lo = th;
                    }
                }
            }
            if (elem->field_0x0 & 0x80) {
                step = -step;
                elem->field_0x4 += step;
                if (lo > elem->field_0x4) {
                    if (elem->field_0x0 & 0x20) {
                        elem->field_0x4 = lo;
                    } else {
                        elem->field_0x4 = hi - (lo - elem->field_0x4);
                    }
                }
            } else {
                elem->field_0x4 += step;
                if (hi <= elem->field_0x4) {
                    if (elem->field_0x0 & 0x20) {
                        elem->field_0x4 = hi;
                    } else {
                        elem->field_0x4 = lo + (elem->field_0x4 - hi);
                    }
                }
            }
            if (orig != elem->field_0x4 || (elem->field_0x0 & 0x20000)) {
                int changed = 0;
                u32 f0 = elem->field_0x0;
                u32 fn = f0 & ~0x20000;
                elem->field_0x0 = fn;
                if (f0 & 0x100) {
                    // Wrap: restore the old value, trade the direction flag
                    // for the disable bit.
                    elem->field_0x4 = orig;
                    fn &= ~0x100;
                    fn |= 0x40;
                    elem->field_0x0 = fn;
                    changed = 1;
                }
                f32 v0 = elem->field_0x4;
                f32 v = v0 + step * field_0x1CDC;
                sLodThresholdDist = v;
                sLodEntryKeyThreshold = (s16)v;
                if (rec->field_0x0 & 2) {
                    if (ColiLodLookupRecordBin(rec) != 0) {
                        CScnColiHandle* p = getScnHandle();
                        p->clrSeenBit(desc->field_0x40);
                    } else {
                        CScnColiHandle* p = getScnHandle();
                        p->setSeenBit(desc->field_0x40);
                    }
                }
                if (rec->field_0x0 & 1) {
                    LOD::UnkClass_80468434::submitLodBillMtx(
                        rec->field_0x8, desc, elem->field_0x1D);
                    if (changed) {
                        CScnColiHandle* p = getScnHandle();
                        p->clearOutFlag(elem->field_0x1D);
                    }
                }
            } else {
                if (rec->field_0x0 & 1) {
                    CScnColiHandle* p = getScnHandle();
                    p->clearOutFlag(elem->field_0x1D);
                }
            }
        } else {
            if (elem->field_0x0 & 0x80) {
                step = -step;
                elem->field_0x4 += step;
                if (lo > elem->field_0x4) {
                    if (elem->field_0x0 & 0x20) {
                        elem->field_0x4 = lo;
                    } else {
                        elem->field_0x4 = hi - (lo - elem->field_0x4);
                    }
                }
            } else {
                elem->field_0x4 += step;
                if (hi <= elem->field_0x4) {
                    if (elem->field_0x0 & 0x20) {
                        elem->field_0x4 = hi;
                    } else {
                        elem->field_0x4 = lo + (elem->field_0x4 - hi);
                    }
                }
            }
        }
    }
}

// ---------------------------------------------------------------------------
// updateLodFrame: per-frame LOD update.  For each 0x74-byte type descriptor
// the referenced u16 group (shared buffer + desc->field_0x18) drives a
// per-element pass: each element's value is nudged toward its limit, a
// byte-parameter animation value is folded in, and the element's base
// position (plus a scaled PS vector) is written to the 0x48-byte output
// records.  The index field_0xE of the matched element is set from the
// current scale so the caller can pick the LOD kind.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::updateLodFrame() {
    int countA4 = field_0xA4;
    if (countA4 == 0) return;
    LODDesc74* desc = field_0x9C;
    LODOut48* out = field_0xC;
    nw4r::math::VEC3 tmp;
    u8* ps = (u8*)desc + countA4 * 0x74;  // PS vector stream after descriptors
    for (int i = 0; i < field_0xA4; i++, desc++) {
        f32 f2 = 1.0f / desc->field_0x44;
        f32 f3 = desc->field_0x40 * f2;
        u16* group = (u16*)(field_0x5C + desc->field_0x18);
        for (int j = 0; j < desc->field_0x4; j++, group++, out++) {
            LODElem48* d48 = &field_0x90[*group];
            if (!(desc->field_0x24 & 1)) {
                f32 v;
                if (d48->field_0x44 & 2) {
                    // Byte parameter, scaled and folded into the element value.
                    v = d48->field_0x46 * 0.1f * field_0x80 + out->field_0x40;
                } else {
                    v = field_0x80 + out->field_0x40;
                }
                if (desc->field_0x44 <= v) v -= desc->field_0x44;
                out->field_0x40 = v;
                if (LodMemScaleInitFlag == 0) {
                    LodMemScaleInitFlag = 1;
                    LodMemCachedScale = 1.0f / sLodScaleDivisor;
                }
                s32 idx = 0xff;
                LODElem20* elem = &field_0x4[*group];
                if (out->field_0x40 >= desc->field_0x44 - sLodScaleDivisor) {
                    idx = (s32)(LodMemCachedScale *
                                (255.0f * (desc->field_0x44 - out->field_0x40)));
                } else if (out->field_0x40 <= sLodScaleDivisor) {
                    idx = (s32)(LodMemCachedScale * (255.0f * out->field_0x40));
                }
                elem->field_0xE = (s16)idx;
            }
            if (d48->field_0x44 & 0x40) {
                nw4r::math::VEC3Scale(&tmp, (const nw4r::math::VEC3*)ps,
                                      f3 * out->field_0x40);
                ps += 0xc;
            } else {
                nw4r::math::VEC3Scale(&tmp, &desc->field_0x28,
                                      f3 * out->field_0x40);
            }
            out->mPos = ml::CVec3(d48->mPos.x + tmp.x, d48->mPos.y + tmp.y, d48->mPos.z + tmp.z);
            out->field_0x44 = f2 * out->field_0x40 * 360.0f * out->field_0x3C;
        }
    }
}


// ---------------------------------------------------------------------------
// bindLodChildren: per-frame LOD child binding.  Copies the caller's 13-word
// view matrix block onto the stack, inverts it in place (PSMTXInverse),
// resets the three child records (resetChildMasks) and the light color
// (resetLightColor), then for each of the three groups walks its 64-strided
// descriptor array and registers every element with the +0x30 bit 16 set
// (registerChildSlot), recording "seen" (2) vs "unseen" (0) into the two
// per-group .bss arrays.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::bindLodChildren(const nw4r::math::MTX34* viewMtx) {
    Mtx mtx;
    *(nw4r::math::MTX34*)mtx = *viewMtx;
    PSMTXInverse(mtx, mtx);
    mG3dMgr.resetChildMasks();
    mG3dMgr.resetLightColor();

    CLightEnv& env = mView_1C->mLightMan->mLight->mEnv;
    for (int g = 0; g < 3; g++) {
        sLodAttnFnTable[g] = 2;
        CLight* d = env.mSlotPtrs[g + 1];
        s32 count = env.mSlotCounts[g + 1];
        int seen = 0;
        for (int i = 0; i < count; i++, d++) {
            if (d->unk30.test(0x10000)) {
                mG3dMgr.registerChildSlot(d, mtx, g);
                seen++;
            }
        }
        if (seen != 0) {
            sLodDiffuseFnTable[g] = 2;
        } else {
            sLodDiffuseFnTable[g] = 0;
        }
    }
}

// ---------------------------------------------------------------------------
// dispatchViewUpdate: resolve the current view frame and, when the caller passes a
// nonzero task, push the layer scale and the frame data into the sub-manager
// (updateLodLayersForView is skipped while the scene gate byte is set).
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046D144::dispatchViewUpdate(LOD::UnkClass_8046D144* memMan, int task) {
    CView* view = CView::getCurrentView();
    LODViewFrame* frame = (LODViewFrame*)Scn_GetCurrentScene()->findViewCamera(view);
    LOD::UnkClass_8046D144* sub = (LOD::UnkClass_8046D144*)memMan->mG3dMgr.mChildren[2].mBlock;
    if (task != 0) {
        if (getScnRootPtr(Scn_GetCurrentScene())->mInBloomPass == 0) {
            sub->updateLodLayersForView(&frame->mViewMtx, frame->field_0x1E0);
        }
        sub->updateSubViewFrame(&frame->mViewMtx, task);
    }
}

// ---------------------------------------------------------------------------
// handleViewUpdate: when `param` is nonzero and the current scene's gate byte
// is set, resolve the current view frame and hand it (+0x9C) to the +0xF0
// sub-manager's updateSubViewFrame along with `param`.
// ---------------------------------------------------------------------------
void LOD::LODMemMan::handleViewUpdate(nw4r::g3d::ScnProc* proc, int param) {
    if (param == 0) {
        CScn* scn = Scn_GetCurrentScene();
        CScnRootNw4r* root = getScnRootPtr(scn);
        if (root->mInBloomPass != 0) {
            return;
        }
        CView* view = CView::getCurrentView();
        CScn* scn3 = Scn_GetCurrentScene();
        LODViewFrame* vf = (LODViewFrame*)scn3->findViewCamera(view);
        LOD::UnkClass_8046D144* sub = (LOD::UnkClass_8046D144*)proc->GetUserData();
        sub->updateSubViewFrame(&vf->mViewMtx, param);
    }
}

// ---------------------------------------------------------------------------
// initSceneGroup: create the scene group (16 children max) for this manager,
// attach it to the scene's index-7 group, optionally bind the aligned ResFile
// passed in, and clear the g3d object slots and child-manager slots.
// ---------------------------------------------------------------------------
void LOD::LODG3dMgr::initSceneGroup(u8* resBuf, CScn* scene) {
    // getScnRoot45C fetches the scene's allocator; its result feeds Construct.
    MEMAllocator* alloc = getScnRoot45C(scene);
    u32 size;
    nw4r::g3d::ScnGroup* grp = nw4r::g3d::ScnGroup::Construct(alloc, &size, 0x10);
    mGroup = grp;
    nw4r::g3d::ScnGroup* group = getScnGroupChild(scene, 7);
    group->PushBack(grp);
    if (resBuf != 0) {
        mResFile = nw4r::g3d::ResFile(resBuf);
        mResFile.Init();
        mResFile.Bind(mResFile);
    }
    // Clear the per-slot bookkeeping records (retail unrolls both walks into
    // straight-line stores).
    for (int i = 0; i < 16; i++) {
        mSlots[i].mObject = 0;
        mSlots[i].mId = -1;
        mSlots[i].field_0x08 = 0;
        mSlots[i].mFlags = 0;
    }
    for (int i = 0; i < 16; i++) {
        mChildren[i].mBlock = 0;
        mChildren[i].mId = -1;
        mChildren[i].mFlags = 0;
    }
}

// ---------------------------------------------------------------------------
// bindResMdl: thunk into bindModelToSlot.  The retail body is a pure tail
// call that repacks the (mdlIdx, packed) pair into the callee's id: the
// callee's resFile is this+4, its id is `(packed >> 16) | mdlIdx` (the high
// 16 bits of packed moved into the low half, OR'd with the index), its
// mdlIdx is passed through unchanged, and its mtxSrc is the 5th arg.
// ---------------------------------------------------------------------------
int LOD::LODG3dMgr::bindResMdl(CScn* archive, u32 mdlIdx, u32 packed, const f32* mtxSrc) {
    return bindModelToSlot(archive, &mResFile, ((u16)packed << 16) | mdlIdx, mdlIdx, mtxSrc);
}

// ---------------------------------------------------------------------------
// acquireResFileSlot: resolve a ResFile slot for `id`.  A slot whose id already
// matches is marked in-use and its index returned.  Otherwise the id's pool
// block is fetched via getOrCreatePoolData and a free slot (id < 0) is claimed:
// the slot stores the block pointer, sets its id/flags, computes the aligned
// ResFile data end (block + block[+0x14]) and runs ResFile::Init on it.
// ---------------------------------------------------------------------------
s32 LOD::LODG3dMgr::acquireResFileSlot(LOD::LODMemMan* pool, s32 id, s32* out) {
    s32 result = -1;

    for (int i = 0; i < 16; i++) {
        if (mChildren[i].mId == id) {
            result = i;
            mChildren[i].mFlags |= 1;
            break;
        }
    }

    if (result < 0) {
        u8* block = pool->getOrCreatePoolData(id);
        if (block != 0) {
            for (int j = 0; j < 16; j++) {
                if (mChildren[j].mId >= 0) {
                    continue;
                }
                result = j;
                mChildren[j].mId = (s16)id;
                mChildren[j].mBlock = block;
                mChildren[j].mFlags |= 1;
                mChildren[j].mResFile =
                    nw4r::g3d::ResFile(block + ((LODPoolBlock*)block)->field_0x14);
                mChildren[j].mResFile.Init();
                break;
            }
        } else {
            return 0;
        }
    }

    *out = result;
    return 1;
}

// ---------------------------------------------------------------------------
// bindModelToSlot: bind a ResMdl to one of the 16 g3d slots at +0xC8.  A slot
// already holding the requested id just gets its busy bit set and returns 1;
// otherwise the first free slot constructs a ScnMdl from the ResFile model
// (through the scene allocator), notifies the g3d manager via its vtable+0x34
// callback, installs the placement matrix (column 3 from the first three
// floats, the 3x3 from the rest) and records the id.
// ---------------------------------------------------------------------------
int LOD::LODG3dMgr::bindModelToSlot(CScn* archive, nw4r::g3d::ResFile* resFile, u32 id,
                                     int mdlIdx, const f32* mtxSrc) {
    for (int i = 0; i < 16; i++) {
        if (mSlots[i].mObject != 0 && mSlots[i].mId == id) {
            mSlots[i].mFlags |= 1;
            return 1;
        }
    }
    for (int i = 0; i < 16; i++) {
        if (mSlots[i].mObject == 0) {
            nw4r::g3d::ResMdl resMdl = resFile->GetResMdl(mdlIdx);
            u32 p;
            nw4r::g3d::ScnMdl* scnMdl = (mSlots[i].mObject =
                nw4r::g3d::ScnMdl::Construct(getScnRoot44C(archive), &p, resMdl, 0, 2));
            mGroup->PushBack(scnMdl);
            nw4r::math::MTX34 mtx;
            mtx._03 = mtxSrc[0];
            mtx._13 = mtxSrc[1];
            mtx._23 = mtxSrc[2];
            mtx._00 = mtxSrc[3];
            mtx._01 = mtxSrc[4];
            mtx._02 = mtxSrc[5];
            mtx._10 = mtxSrc[6];
            mtx._11 = mtxSrc[7];
            mtx._12 = mtxSrc[8];
            mtx._20 = mtxSrc[9];
            mtx._21 = mtxSrc[10];
            mtx._22 = mtxSrc[11];
            mSlots[i].mObject->SetMtx((nw4r::g3d::ScnObj::ScnObjMtxType)0, mtx);
            mSlots[i].mId = id;
            mSlots[i].mFlags |= 1;
            return 1;
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// teardownSubEntries: walk the 16 g3d slots at +0xC8, destroying objects flagged
// done (bit 2), notifying the manager (vtable+0x3C) for pending ones, and
// clearing a per-slot busy bit.  Then walk the 16 child entries at +0xC and
// reset any active child through delegateMergeToSub.  `self` is the g3d-slot
// region base (object + 0xCC); `sub` is the +0xA44 sub-manager.
// ---------------------------------------------------------------------------
void LOD::LODG3dMgr::teardownSubEntries(LOD::LODMemMan* sub) {
    // Scoped zero constants: keeping them as explicit locals pins the zero
    // register materialization to the points retail chooses (hoisted before
    // the g3d walk, re-materialized at the child-walk head).
    u32 zero = 0;
    int i = 0;
    do {
        if (mSlots[i].mObject != 0) {
            u16 flags = mSlots[i].mFlags;
            if (flags & 4) {
                mSlots[i].mObject->Destroy();
                mSlots[i].mObject = (nw4r::g3d::ScnMdl*)zero;
                mSlots[i].mFlags = zero;
            } else {
                if (!(flags & 1)) {
                    mSlots[i].mFlags = flags | 4;
                    mGroup->Remove(mSlots[i].mObject);
                } else {
                    mSlots[i].mFlags = flags & 0xFFFD;
                }
                // Both paths clear bit 0 via a reload of the stored halfword.
                mSlots[i].mFlags &= ~1;
            }
        }
        i++;
    } while (i < 16);

    i = 0;
    do {
        if (mChildren[i].mBlock != 0) {
            if (!(mChildren[i].mFlags & 1)) {
                LOD::LODMemMan::delegateMergeToSub(sub, (u32)mChildren[i].mBlock);
                mChildren[i].mBlock = 0;
                mChildren[i].mId = -1;
            }
            mChildren[i].mFlags = 0;
        }
        i++;
    } while (i < 16);
}

// Walk view of the slot array: base pointer starts at the object base and each
// step advances 0xC (one slot) while the access reads through the fixed +0xC8
// window (the shape MWCC's folded-displacement pointer walk needs).
struct LODSlotStep {
    u8         mPad[0xC8];
    LODG3dSlot mSlot;
};

// ---------------------------------------------------------------------------
// destroyAllG3dObjects: notify the g3d manager about every live object slot,
// destroy the slots and then the manager's own group object.
// ---------------------------------------------------------------------------
void LOD::LODG3dMgr::destroyAllG3dObjects() {
    int i = 0;
    while (i < 16) {
        if (mSlots[i].mObject) {
            mGroup->Remove(mSlots[i].mObject);
            mSlots[i].mObject->Destroy();
            mSlots[i].mObject = 0;
        }
        i++;
    }
    if (mGroup) {
        mGroup->Destroy();
        mGroup = 0;
    }
}

// ---------------------------------------------------------------------------
// notifyG3dManager: notify the g3d manager (vtable+0x3C) about every live
// object slot, then - when a scene is supplied - remove the manager's group
// from the scene's index-7 group.
// ---------------------------------------------------------------------------
void LOD::LODG3dMgr::notifyG3dManager(CScn* scene) {
    if (mGroup != 0) {
        // Walk the slots through a fixed +0xC8 window on a stepping base (the
        // shape MWCC folds the displacement into).
        LODSlotStep* p = (LODSlotStep*)this;
        int i = 0;
        do {
            if (p->mSlot.mObject != 0) {
                mGroup->Remove(p->mSlot.mObject);
            }
            i++;
            p = (LODSlotStep*)((u8*)p + sizeof(LODG3dSlot));
        } while (i < 16);
    }
    if (scene != 0) {
        if (mGroup != 0) {
            getScnGroupChild(scene, 7)->Remove(mGroup);
        }
    }
}

// ---------------------------------------------------------------------------
// resetChildMasks: clear the slot bookkeeping of the three child light
// records (slot count plus the bound/initialised masks).
// ---------------------------------------------------------------------------
void LOD::LODG3dMgr::resetChildMasks() {
    for (int i = 0; i < 3; i++) {
        mChildLights[i].mSlotCount = 0;
        mChildLights[i].mUsedMask = 0;
        mChildLights[i].mDoneMask = 0;
    }
}

// ---------------------------------------------------------------------------
// resetLightColor: initialise the shared light colour to zero (retail keeps a
// stack zero word passed by address).
// ---------------------------------------------------------------------------
void LOD::LODG3dMgr::resetLightColor() {
    GXColor zero = {0, 0, 0, 0};
    GXInitLightColor(&mLight, zero);
}

// ---------------------------------------------------------------------------
// registerChildSlot: register a light on child `index`'s GX light block.  A
// 3/4-kind light flags the shared .bss array instead of the block's used-mask.
// The slot's colour (rgb scaled by the intensity, alpha kept) is stored, the
// light object is handed to CLight::initGXLight, and the done-mask bit is set
// before the slot count advances.  The cap test reads mChildLights[index]
// directly and the body goes through a separate pointer: retail reloads the
// count after the test (a single pointer CSEs the load).
// (goto kept: retail keeps the kind test as two compares; ||, switch and
// int-local forms all range-fold to subi/cmplwi, and the != && skip form
// inverts the block order.)
// ---------------------------------------------------------------------------
void LOD::LODG3dMgr::registerChildSlot(CLight* light, const Mtx mtx, int index) {
    if (mChildLights[index].mSlotCount >= 8) return;
    LODChildLight* p = &mChildLights[index];
    if (light->unk34 == 3) goto kind34;
    if (light->unk34 != 4) goto otherKind;
kind34:
    sLodAttnFnTable[index] = 1;
    goto floatsDone;
otherKind:
    p->mUsedMask |= 1 << p->mSlotCount;
floatsDone:
    f32 s = light->mIntensity;
    ml::CCol4 col = light->getScaledColor(s);
    p->mSlotColors[p->mSlotCount] = col;
    light->initGXLight(&p->mLightObjs[p->mSlotCount], mtx);
    p->mDoneMask |= 1 << p->mSlotCount;
    p->mSlotCount++;
}
