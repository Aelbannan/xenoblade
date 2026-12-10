// Translation unit: monolib/src/coli/code_804B0924


#include <harness_catalog.h>
#include <PowerPC_EABI_Support/MSL_C/MSL_Common/rand.h>
#include <cstring>
#include <new>
#include <monolib/coli/code_804A6C60.hpp>
#include <monolib/coli/CColiProc.hpp> // CColiProc/CColiObjCall/CColiWork hierarchy
#include <monolib/lod/CLODCacheManagerS.hpp>
#include <monolib/math/CVec3.hpp>
#include <monolib/util/MemManager.hpp>
#include <nw4r/math.h>
#include <revolution/mtx/mtx.h>
#include <revolution/mtx/mtxvec.h>
#include <revolution/mtx/vec.h>


// Current-segment global used by ColiDispatchMoveSegment: the active segment point
// (+0x38), scalar (+0x3c), plus a flag byte (+0x40). The +0x3c slot is also
// pointed at by the caller's object as its partner, so it is a real CColiObjCall
// instance (built by the generated static initializer of this TU).
// The CColiObjCall singleton (retail .bss 0x8065D0A0, 72B). MWCC emits this
// TU's static initializer (retail sinit_804B2524, .ctors 0x804FA168) from it:
// run the CColiProc base ctor, install __vt__12CColiObjCall, then the +0x38/
// +0x3C/+0x40 member initializers of the class's inline ctor.
CColiObjCall sColiObjCall;

// Local 0x10-byte collision work object (CColiWork, CColiProc.hpp): the
// /proc entry walkers seed it through its real members and the CColiProc
// unit classifies it. `CColiProcLocal` is kept as the short local alias.
typedef CColiWork CColiProcLocal;

// Local proc seeded by ColiProc_InitQuad and classified by ColiProc_CheckEntries (both
// defined in the sibling CColiProc TU; same-TU stubs are declared below).
// (memberized: ColiProc_InitQuad -> CColiProc::InitQuad; declaration moved into class CColiProc)
extern "C" int ColiProc_CheckEntries(CColiProcLocal* proc, CColiObject* obj);

// Local-proc classifier used by ColiProcessSegmentPair / ColiProcessSegmentSelect (sibling
// CColiProc TU): classifies the linked object against the seeded proc.
extern "C" int ColiProc_ProcessSegments(CColiProcLocal* proc, CColiObject* obj);

// Sibling CColiProc TU helpers used by ColiNodeRebuildClassify: seed/classify the
// local proc (ColiProc_InitTriple, ColiProc_ClassifyEntries) and query its result bits
// (ColiProc_IsTargetFlagged, ColiProc_TestBit18State).
// (memberized: ColiProc_InitTriple -> CColiProc::InitTriple; declaration moved into class CColiProc)
extern "C" int ColiProc_ClassifyEntries(CColiProcLocal* work, u16* outIndex,
                             void** outBuf, void* arg4);

void ColiGrowMoveAabb(CColiObject* self);

// Sibling CColiProc TU helpers used by ColiNodeRefreshAxes / ColiQuerySpecDispatch: the
// segment classifier (ColiProc_RefreshAxes), the local-object classifier
// (ColiProc_DispatchSpec) and the node query helper (ColiQueryNodePoint).
extern "C" void ColiProc_RefreshAxes(CColiProcLocal* proc, f32* a, f32* b, f32* c,
                              u16 d);

extern "C" int ColiProc_DispatchSpec(CColiProcLocal* proc, CColiObject* obj);

extern "C" int ColiQueryNodePoint(CColiObject* self, CColiObject* v, u32 flag);

// Local-proc seed + classify used by ColiDispatchMoveSegment (sibling CColiProc TU).
extern "C" int ColiProc_RunCollideScan(CColiProcLocal* proc, const VEC3* v,
                             CColiObject* obj, u32 bit9);

// Object whose destructor releases an owned buffer (retail __dt__804B095C).
// Only +0x04 (the MemManager-owned allocation) is touched by the teardown;
// the class identity is unknown (placeholder address name).
struct CColi804B095C {
    u8 _00[0x04];
    u8* field_0x4;   // +0x04 owned buffer (mtl::MemManager::deallocate)
};

// Collision list node built by the manager: two 3x4 transforms at
// +0x3c/+0x6c, a keyed doubly-linked list slot at +0x9c..+0xa8 and a
// 12-float axis/AABB block filled with the sdata2 constant. The constant
// is re-read after the identity calls because bl clobbers FPRs.
struct CColiNode804B09C8 {
    u32 field_0x00;                  // +0x00
    u8* field_0x04;                  // +0x04 owned collision-data buffer
    u32 field_0x08;                  // +0x08
    f32 field_0x0c[6];               // +0x0c..+0x23
    f32 field_0x24[6];               // +0x24..+0x3b
    Mtx field_0x3c;                  // +0x3c..+0x6b
    Mtx field_0x6c;                  // +0x6c..+0x9b
    CColiNode804B09C8* field_0x9c;   // +0x9c previous link
    CColiNode804B09C8* field_0xa0;   // +0xa0 next link
    f32 field_0xa4;                  // +0xa4
    u32 field_0xa8;                  // +0xa8 behaviour flags
    u32 field_0xac;                  // +0xac
    u16 field_0xb0;                  // +0xb0
    u16 field_0xb2;                  // +0xb2
};

// Clear the owned collision-data pointer, run the node's init, return self.
void ColiNodeResetAll(CColiNode804B09C8* self);

void ColiNodeRebuildClassify(void* self);

// Kind/behaviour record pointed at by CColiNode804B09C8::field_0x08: the
// word at +0x7a4 carries the collision flags (bits 1/16/26) that gate the
// axis-block refill in ColiNodeRefreshAxes.
struct CColiKind804B0CE8 {
    u8 _00[0x7a4];
    u32 field_0x7a4;
};

// retail: build a {f,f,f} local vec from the SDA2 float and forward the
// caller's r3-r5 to ColiResolveNodeMove with the vec in r6 (passthrough wrapper).
extern "C" bool ColiResolveNodeMove(CColiNode804B09C8* a, VEC3* b, const VEC3* c, const VEC3* v);  // defined below

// Contact resolver (defined below in this TU).
int ColiDispatchMoveSegment(CColiObject* self, VEC3* outVec, CColiObject* obj, f32 f);

// Bare AABB corner pair used as the query box (retail keeps only the two
// rows on the stack; the containment helpers read it through CColiObject*).
struct CColiQueryBox1164 {
    VEC3 maxCorner;
    VEC3 minCorner;
};

// Float view of a node's +0x18 sort-key word (ColiResolveNodeMove prev-chain gate);
// the shared node struct keeps its integer declaration.
struct CColiNodeKey1164 {
    u8 _00[0x18];
    f32 key;   // +0x18
};

// Segment AABB handed to ColiMakeAabbRadius / ColiTestAabbContains: two corner VEC3s.
struct CColiSeg804B192C {
    VEC3 field_0x00[2];   // +0x00..+0x17 max/min corner pair
};

extern "C" int ColiProcessSegmentPair(CColiObject* self, CColiObject* v, u32 flag);

// Node query helper (sibling of ColiProcessSegmentPair): shared flag gate, then the
// proc-seeded classify pass, then an argument-gated geometry dispatch -
// Box-frame matrix lens for ColiQueryNodePoint: the +0x6c matrix of a box-kind
// object (overlaps the segment-kind 0x68..0x90 fields, so it lives here rather
// than in CColiObject).
struct CColiBoxMtxView {
    u8 _00[0x6c]; // 0x00..0x6c
    Mtx mtx6c;    // 0x6c..0x9c
};

u32 g_coliSpecTable;

extern "C" CColiNode804B09C8* ColiNodeInit(CColiNode804B09C8* self) {
    self->field_0x04 = 0;
    ColiNodeResetAll(self);
    return self;
}

extern "C" void* __dt__804B095C(CColi804B095C* self, int deleting) {
    if (self != 0) {
        // Nested null-check on the buffer: MWCC CSEs the load/cmpwi but
        // emits both beqs (retail has the duplicated branch).
        if (self->field_0x4 != 0) {
            if (self->field_0x4 != 0) {
                mtl::MemManager::deallocate(self->field_0x4);
                self->field_0x4 = 0;
            }
        }
        if (deleting > 0) {
            delete self;
        }
    }
    return self;
}

void ColiNodeResetAll(CColiNode804B09C8* self) {
    f32 k = 0.0f;
    self->field_0x00 = 0;
    self->field_0x08 = 0;
    self->field_0xa0 = 0;
    self->field_0x9c = 0;
    self->field_0xa4 = k;
    self->field_0xb2 = 1000;
    self->field_0xa8 = 0;
    self->field_0xb0 = 0;
    self->field_0x24[0] = k;
    self->field_0x24[1] = k;
    self->field_0x24[2] = k;
    self->field_0x24[3] = k;
    self->field_0x24[4] = k;
    self->field_0x24[5] = k;
    self->field_0x0c[0] = k;
    self->field_0x0c[1] = k;
    self->field_0x0c[2] = k;
    self->field_0x0c[3] = k;
    self->field_0x0c[4] = k;
    self->field_0x0c[5] = k;
    PSMTXIdentity(self->field_0x3c);
    PSMTXIdentity(self->field_0x6c);
    self->field_0xa4 = 0.0f;
    self->field_0xac = 1;
}

extern "C" void ColiNodeSetWord0Rebuild(void* self, u32 val) { ((CColiNode804B09C8*)self)->field_0x00 = val; ColiNodeRebuildClassify(self); }

extern "C" void ColiNodeSetWord8Rebuild(void* self, u32 val) { ((CColiNode804B09C8*)self)->field_0x08 = val; ColiNodeRebuildClassify(self); }

// Node reset: clear the +0x08/+0x00 words first, then release the owned
// +0x04 buffer and null it. The doubled emptiness check on the saved buffer
// pointer is retained (MWCC keeps the redundant branch in retail).
extern "C" void ColiNodeReleaseBuffer(CColiNode804B09C8* self) {
    u8* buf = self->field_0x04;
    self->field_0x08 = 0;
    self->field_0x00 = 0;
    if (buf != 0) {
        if (buf != 0) {
            mtl::MemManager::deallocate(buf);
            self->field_0x04 = 0;
        }
    }
}

extern "C" void ColiSetMoveVec2(CColiObject* self, int arg, f32 x, f32 y) {
    u32 flags = self->field_0xa8;
    self->field_0x30.x = x;
    flags = (flags & ~0x20) | 0x10;
    self->field_0x30.y = y;
    self->field_0xa8 = flags;
    if (arg != 0) {
        self->field_0xa8 |= 0x400;
    } else {
        self->field_0xa8 &= ~0x400;
    }
}

extern "C" void ColiSetMoveVecFlagged(CColiObject* self, const _VEC3* v, int flag) {
    // Raw-copy the 3-word vector via u32 (retail lwz/stw, not lfs/stfs),
    // then update the behaviour flags: clear bit 4, set bit 5, and
    // set/clear bit 10 according to the caller-supplied flag.
    u32 flags = self->field_0xa8;
    const u32* src = (const u32*)v;
    u32* dst = (u32*)&self->field_0x30;
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    flags = (flags & ~0x10) | 0x20;
    self->field_0xa8 = flags;
    if (flag != 0) {
        self->field_0xa8 |= 0x400;
    } else {
        self->field_0xa8 &= ~0x400;
    }
}

// Position/state update: raw-copy the 3-word vector into the +0x24 slot and
// set flag bit 2. When bit 5 is set, copy the vector into the +0x3c matrix's
// translation column and invert it into +0x6c; when the object is a fresh
// one (kind 0) with bits 4..7 set, fill the +0x0c..+0x20 axis block with the
// two sdata2 constants. Hand the object to ColiGrowMoveAabb last. The vector is
// copied as words (lwz/stw) so the +0x24 slot keeps the raw bit pattern.
extern "C" void ColiSetAxisBlockInverse(CColiObject* self, const _VEC3* v) {
    const u32* src = (const u32*)v;
    u32* dst = (u32*)&self->field_0x00[3];
    u32 flags = self->field_0xa8;
    dst[0] = src[0];
    u32 nf = flags | 0x4;
    self->field_0xa8 = nf;
    dst[1] = src[1];
    dst[2] = src[2];
    if (nf & 0x20) {
        CColiNode804B09C8* node = (CColiNode804B09C8*)self;
        node->field_0x3c[0][3] = self->field_0x00[3].x;
        node->field_0x3c[1][3] = self->field_0x00[3].y;
        node->field_0x3c[2][3] = self->field_0x00[3].z;
        PSMTXInverse(node->field_0x3c, node->field_0x6c);
    }
    if (self->field_0x04 == 0 && (self->field_0xa8 & 0xf0) != 0) {
        // Declared c2 first (c2->f0) but assigned c1 first (its load is
        // emitted first), matching retail's lfs f1,const1; lfs f0,const2.
        f32 c2;
        f32 c1;
        c1 = -100000.0f;
        c2 = 100000.0f;
        self->field_0x00[1].x = c1;
        self->field_0x00[1].y = c1;
        self->field_0x00[1].z = c1;
        self->field_0x00[2].x = c2;
        self->field_0x00[2].y = c2;
        self->field_0x00[2].z = c2;
    }
    ColiGrowMoveAabb(self);
}

// Position/rotation update: raw-copy the 3-word vector into the +0x24 slot and
// set flag bit 2. When bit 5 is set, build the +0x3c matrix from the rotation
// vector scaled by the RAD_TO_FIDX constant, copy the +0x24 vector into its
// translation column and invert it into +0x6c; when the object is a fresh one
// (kind 0) with bits 4..7 set, fill the +0x0c..+0x20 axis block with the two
// sdata2 constants. Hand the object to ColiGrowMoveAabb last.
extern "C" void ColiSetAxisBlockRotInverse(CColiObject* self, const _VEC3* v, const _VEC3* rot) {
    const u32* src = (const u32*)v;
    u32* dst = (u32*)&self->field_0x00[3];
    u32 flags = self->field_0xa8;
    dst[0] = src[0];
    u32 nf = flags | 0x4;
    self->field_0xa8 = nf;
    dst[1] = src[1];
    dst[2] = src[2];
    if (nf & 0x20) {
        CColiNode804B09C8* node = (CColiNode804B09C8*)self;
        // k born first (f0) but loaded after z: declare it before z yet
        // assign it after z's load so the sdata2 load lands second.
        f32 k;
        f32 z = rot->z;
        k = (128.0f / NW4R_MATH_PI);
        f32 y = rot->y;
        f32 x = rot->x;
        MTX34RotXYZFIdx((nw4r::math::MTX34*)node->field_0x3c, k * x, k * y,
                        k * z);
        node->field_0x3c[0][3] = self->field_0x00[3].x;
        node->field_0x3c[1][3] = self->field_0x00[3].y;
        node->field_0x3c[2][3] = self->field_0x00[3].z;
        PSMTXInverse(node->field_0x3c, node->field_0x6c);
    }
    if (self->field_0x04 == 0 && (self->field_0xa8 & 0xf0) != 0) {
        // Declared c2 first (c2->f0) but assigned c1 first (its load is
        // emitted first), matching retail's lfs f1,const1; lfs f0,const2.
        f32 c2;
        f32 c1;
        c1 = -100000.0f;
        c2 = 100000.0f;
        self->field_0x00[1].x = c1;
        self->field_0x00[1].y = c1;
        self->field_0x00[1].z = c1;
        self->field_0x00[2].x = c2;
        self->field_0x00[2].y = c2;
        self->field_0x00[2].z = c2;
    }
    ColiGrowMoveAabb(self);
}

// Behaviour-flag / axis-refill update: clears the bit-1 flag and returns
// early, otherwise clears bit 3 and - when the node is valid and either its
// kind record's +0x7a4 flags are in the active combination (bit 1 set, bits
// 16/26 clear) or behaviour bit 11 is set - refills the +0x0c axis block
// with the two sdata2 constants, re-seeds the local proc and classifies the
// segment via ColiProc_RefreshAxes, then runs ColiGrowMoveAabb when behaviour bits
// 7-8 are set. Always ends by setting bit 1.
extern "C" void ColiNodeRefreshAxes(CColiNode804B09C8* self) {
    u32 flags = self->field_0xa8;
    if (flags & 0x1) {
        self->field_0xa8 = flags & ~0x1;
        return;
    }
    self->field_0xa8 = flags & ~0x8;
    if (self->field_0x00 != 0 && self->field_0x08 != 0 &&
        self->field_0x04 != 0) {
        u32 w = ((CColiKind804B0CE8*)self->field_0x08)->field_0x7a4;
        if (((w & 0x2) && !(w & 0x10000) && !(w & 0x4000000)) ||
            (self->field_0xa8 & 0x800)) {
            // Axis-block refill (8066AE8C x3, 8066AE90 x3); c2 declared
            // first but c1 assigned first so its load lands first (retail
            // lfs f1,const1; lfs f0,const2).
            f32 c2;
            f32 c1;
            c1 = -100000.0f;
            c2 = 100000.0f;
            self->field_0x0c[0] = c1;
            self->field_0x0c[1] = c1;
            self->field_0x0c[2] = c1;
            self->field_0x0c[3] = c2;
            self->field_0x0c[4] = c2;
            self->field_0x0c[5] = c2;
            CColiProcLocal proc;
            proc.InitQuad((CColiProcTarget*)(CColiObject*)self->field_0x00, self->field_0x08, (u32)self->field_0x04);
            ColiProc_RefreshAxes(&proc, self->field_0x0c, self->field_0x24,
                          &self->field_0x24[3], self->field_0xb0);
            if (self->field_0xa8 & 0xC0) {
                ColiGrowMoveAabb((CColiObject*)self);
            }
            self->field_0xa8 |= 0xc;
        }
    }
    self->field_0xa8 |= 0x2;
}

// Re-sort self into the keyed list after its +0x18 key changed: walk from
// the head and relink self after the last node whose key is still greater.
// The tail updates the +0xa4 scalar from +0x0c, clamped up to the next
// node's value. Skipped entirely when the +0xa8 bit-1 flag is set.
extern "C" void ColiNodeResortKeyed(CColiNode804B09C8* self) {
    if (!(self->field_0xa8 & 0x2)) return;
    CColiNode804B09C8* oldNext = self->field_0xa0;
    CColiNode804B09C8* prev;
    CColiNode804B09C8* ins = 0;
    CColiNode804B09C8* next = oldNext;
    if (oldNext != 0) {
        while (next != 0) {
            if (self->field_0x0c[3] >= next->field_0x0c[3]) break;
            ins = next;
            next = next->field_0xa0;
        }
        if (ins != 0) {
            prev = self->field_0x9c;
            if (prev != 0) {
                prev->field_0xa0 = oldNext;
            }
            self->field_0xa0->field_0x9c = prev;
            CColiNode804B09C8* n6 = ins->field_0xa0;
            if (n6 != 0) {
                n6->field_0x9c = self;
            }
            self->field_0xa0 = n6;
            self->field_0x9c = ins;
            ins->field_0xa0 = self;
        }
    }
    CColiNode804B09C8* n = self->field_0xa0;
    f32 key = self->field_0x0c[0];
    self->field_0xa4 = key;
    // The clamp reads the successor's key into its own named local and keeps the
    // compare nested: with the one-line `if (n && key < n->field_0xa4) ...` form
    // MWCC 1.1 colours the two FPRs the other way round (key in f1, successor
    // key in f0) and the function sticks at 88.4%; the split form puts key in
    // f0 / successor key in f1 and matches retail byte-for-byte.
    if (n != 0) {
        f32 nKey = n->field_0xa4;
        if (key < nKey) {
            self->field_0xa4 = nKey;
        }
    }
}

// AABB refresh (retail body): when behaviour bits 0xd0 are set, grow the
// embedded corner pair (field_0x00[1] max, field_0x00[2] min) to enclose the
// segment [pos - move, pos + move] (the y-min side only encloses pos); when
// bit 5 is set, transform the +0x30 vector by the +0x3c matrix and grow the
// box by its magnitude the same way. -inline noauto: retail callers
// (ColiSetAxisBlockInverse / ColiSetAxisBlockRotInverse / ColiNodeRefreshAxes) call via `bl`.
void ColiGrowMoveAabb(CColiObject* self) {
    if (self->field_0xa8 & 0xd0) {
        if (self->field_0x00[3].x + self->field_0x30.x > self->field_0x00[1].x) {
            self->field_0x00[1].x = self->field_0x00[3].x + self->field_0x30.x;
        }
        if (self->field_0x00[3].x - self->field_0x30.x < self->field_0x00[2].x) {
            self->field_0x00[2].x = self->field_0x00[3].x - self->field_0x30.x;
        }
        if (self->field_0x00[3].z + self->field_0x30.x > self->field_0x00[1].z) {
            self->field_0x00[1].z = self->field_0x00[3].z + self->field_0x30.x;
        }
        if (self->field_0x00[3].z - self->field_0x30.x < self->field_0x00[2].z) {
            self->field_0x00[2].z = self->field_0x00[3].z - self->field_0x30.x;
        }
        if (self->field_0x00[3].y + self->field_0x30.y > self->field_0x00[1].y) {
            self->field_0x00[1].y = self->field_0x00[3].y + self->field_0x30.y;
        }
        if (self->field_0x00[3].y < self->field_0x00[2].y) {
            self->field_0x00[2].y = self->field_0x00[3].y;
        }
    }
    if (self->field_0xa8 & 0x20) {
        VEC3 out;
        nw4r::math::VEC3TransformNormal(
            &out, (const nw4r::math::MTX34*)&self->field_0x3c,
            (const VEC3*)&self->field_0x30);
        f32 mag = PSVECMag((const Vec*)&out);
        if (self->field_0x00[1].x < mag + self->field_0x00[3].x) {
            self->field_0x00[1].x = mag + self->field_0x00[3].x;
        }
        if (self->field_0x00[2].x > self->field_0x00[3].x - mag) {
            self->field_0x00[2].x = self->field_0x00[3].x - mag;
        }
        if (self->field_0x00[1].y < mag + self->field_0x00[3].y) {
            self->field_0x00[1].y = mag + self->field_0x00[3].y;
        }
        if (self->field_0x00[2].y > self->field_0x00[3].y - mag) {
            self->field_0x00[2].y = self->field_0x00[3].y - mag;
        }
        {
            _VEC3* box = self->field_0x00;
            if (box[1].z < mag + box[3].z) {
                box[1].z = mag + box[3].z;
            }
            if (box[2].z > box[3].z - mag) {
                box[2].z = box[3].z - mag;
            }
        }
    }
}

// Collision-node refresh: when the +0x00/+0x08 words are set, free the owned
// +0x04 buffer, clear the +0xa8 status bits, then rebuild the local proc and
// classify the node (ColiProc_ClassifyEntries writes the selection index into +0xb0 and
// the new buffer into +0x04). The status bits are set from the classification
// result. -inline noauto: retail callers (ColiNodeSetWord0Rebuild/804B0A74) call via
// `b`.
void ColiNodeRebuildClassify(void* self) {
    CColiNode804B09C8* node = (CColiNode804B09C8*)self;
    if (node->field_0x08 != 0 && node->field_0x00 != 0) {
        if (node->field_0x04 != 0) {
            if (node->field_0x04 != 0) {
                mtl::MemManager::deallocate(node->field_0x04);
                node->field_0x04 = 0;
            }
        }
        node->field_0xa8 &= 0xFFFFBB01;
        CColiProcLocal proc;
        proc.InitTriple((CColiProcTarget*)(CColiObject*)node->field_0x00, node->field_0x08);
        switch (ColiProc_ClassifyEntries(&proc, &node->field_0xb0,
                              (void**)&node->field_0x04, &node->field_0x24[3])) {
        case 1:
            node->field_0xa8 |= 0x80;
            break;
        case 2:
            node->field_0xa8 |= 0x40;
            break;
        }
        node->field_0xa8 |= 0x1;
        if (proc.IsTargetFlagged()) {
            node->field_0xa8 |= 0x2000;
        }
        if (proc.TestBit18State()) {
            node->field_0xa8 |= 0x4000;
        }
    }
}

extern "C" void ColiResolveMoveDefault(void* a, void* b, u32 c) {
    VEC3 v(0.0f, 0.0f, 0.0f);
    ColiResolveNodeMove((CColiNode804B09C8*)a, (VEC3*)b, (const VEC3*)c, &v);
}

// Collision move resolver: advance the node's stored position (+0x24) by the
// per-axis move vector, refresh its inverse matrix and AABB, then walk the
// keyed neighbour chains (prev chain below the min-x key, next chain above
// the max-x key), collecting up to six overlapping nodes whose box lies in
// the query box. Push vectors from those contacts (ColiDispatchMoveSegment) are summed;
// if the accumulated push on `out` is non-parallel to the contact normal it
// is projected back onto the unit sphere, otherwise it is added directly.
// -inline noauto: retail callers (ColiResolveMoveDefault and external TUs) call via
// `bl`.
extern "C" bool ColiResolveNodeMove(CColiNode804B09C8* self, VEC3* out, const VEC3* pos,
                              const VEC3* move) {
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    u32 flags = self->field_0xa8;
    // Bits 0x100 / 0x2 disable movement resolution entirely.
    if ((flags & 0x100) || (flags & 0x2)) {
        return false;
    }

    CColiObject objA;            // contact object for the collected-node pass
    CColiObject objB;            // contact object for the chain-walk pass
    CColiQueryBox1164 box;       // query box built around the moved position
    VEC3 bounds[2];              // copy of the axis block (min/max triples)
    CColiNode804B09C8* hits[6];  // parked overlapping nodes
    VEC3 push;                   // scratch contact vector

    // New position: current stored point (bit 2 set) or the caller's point,
    // plus the move vector. Bit 2 records that a position now exists.
    VEC3 base;
    if (!(flags & 0x4)) {
        base.x = pos->x;
        base.y = pos->y;
        base.z = pos->z;
    } else {
        base.x = self->field_0x24[0];
        base.y = self->field_0x24[1];
        base.z = self->field_0x24[2];
    }
    self->field_0xa8 |= 0x4;
    VEC3 sum;
    sum.x = base.x + move->x;
    sum.y = base.y + move->y;
    sum.z = base.z + move->z;
    f32 sx = sum.x;
    f32 sy = sum.y;
    f32 sz = sum.z;
    self->field_0x24[0] = sx;
    self->field_0x24[1] = sy;
    self->field_0x24[2] = sz;
    if (!(self->field_0xa8 & 0x20)) {
        // Refresh the embedded transform: translation column from the new
        // position, then invert into the secondary matrix slot.
        self->field_0x3c[0][3] = sx;
        self->field_0x3c[1][3] = sy;
        self->field_0x6c[2][3] = sz;
        PSMTXInverse(self->field_0x3c, self->field_0x6c);
    }
    if (self->field_0x04 == 0 && (self->field_0xa8 & 0xF0)) {
        // No collision data: refill the axis block with the default extents.
        f32 c2;
        f32 c1;
        c1 = -100000.0f;
        c2 = 100000.0f;
        self->field_0x0c[0] = c1;
        self->field_0x0c[1] = c1;
        self->field_0x0c[2] = c1;
        self->field_0x0c[3] = c2;
        self->field_0x0c[4] = c2;
        self->field_0x0c[5] = c2;
    }
    ColiGrowMoveAabb((CColiObject*)self);

    bool result = false;
    flags = self->field_0xa8;
    if (flags & 0xd0) {
        ColiInitAngleSpec(&objB, (const CColiSubSpec804A7878*)&self->field_0x24,
                      self->field_0x24[3], self->field_0x24[4], 0);
        if (flags & 0x80) {
            objB.field_0x8c |= 0x4;
        }
        // Query box around the new position with the node's half-extents.
        ColiMakeAabbAsym((CColiObject*)&box, (const VEC3*)&self->field_0x24,
                      self->field_0x24[3], self->field_0x24[4],
                      0.0f);

        // Copy of the axis block: bounds[0] min triple, bounds[1] max triple.
        const VEC3* ax = (const VEC3*)self->field_0x0c;
        bounds[0] = ax[0];
        bounds[1] = ax[1];

        if (move->x != 0.0f || move->y != 0.0f ||
            move->z != 0.0f) {
            // Scale the move by the global factor, shrink the query box along
            // it (ColiMoveAabbThreshold moves both corners) and tighten the copied
            // bounds so the chain walks only cover the swept region.
            f32 s = -1.0f;
            VEC3 scaled;
            scaled.x = move->x * s;
            scaled.y = move->y * s;
            scaled.z = move->z * s;
            VEC3 scaledCopy;
            scaledCopy.x = scaled.x;
            scaledCopy.y = scaled.y;
            scaledCopy.z = scaled.z;
            ColiMoveAabbThreshold((f32*)&box, (const f32*)&scaledCopy);
            if (move->x > 0.0f) {
                bounds[1].x -= move->x;
            } else {
                bounds[0].x -= move->x;
            }
            if (move->y > 0.0f) {
                bounds[1].y -= move->y;
            } else {
                bounds[0].y -= move->y;
            }
            if (move->z > 0.0f) {
                bounds[1].z -= move->z;
            } else {
                bounds[0].z -= move->z;
            }
        }

        u32 count = 0;

        // Shared contact processing: priority gate, box containment, then
        // either park the node for the deferred pass or take its push now.
        // Written as a block duplicated per loop so MWCC schedules each copy
        // against its own loop's colours (retail shape).
#define XENO_COLI_PROCESS(node_)                                              \
    do {                                                                      \
        CColiNode804B09C8* other_ = (node_);                                  \
        if (self->field_0xb2 <= other_->field_0xb2 &&                         \
            ColiTestAabbContains((CColiObject*)&box, (CColiObject*)other_)) {                      \
            if (other_->field_0xa8 & 0x40) {                                  \
                if (count < 6) {                                              \
                    hits[count++] = other_;                                   \
                }                                                             \
            } else {                                                          \
                f32 k = (self->field_0xb2 == other_->field_0xb2)              \
                            ? 0.5f                                 \
                            : 1.0f;                                \
                if (ColiDispatchMoveSegment((CColiObject*)other_, &push, &objB, k)) {   \
                    out->x += push.x;                                         \
                    out->y += push.y;                                         \
                    out->z += push.z;                                         \
                }                                                             \
            }                                                                 \
        }                                                                     \
    } while (0)

        // Prev chain: nodes with ascending +0x18 sort keys below bounds min-x.
        f32 keyMin = bounds[0].x;
        CColiNode804B09C8* node = self->field_0x9c;
        while (node != 0 && keyMin < ((CColiNodeKey1164*)node)->key) {
            XENO_COLI_PROCESS(node);
            node = node->field_0x9c;
        }

        // Next chain: nodes with descending keys while inside [key, a4].
        f32 keyMax = bounds[1].x;
        node = self->field_0xa0;
        while (node != 0 && keyMax > node->field_0x0c[0]) {
            if (keyMax <= node->field_0xa4) {
                break;
            }
            XENO_COLI_PROCESS(node);
            node = node->field_0xa0;
        }
#undef XENO_COLI_PROCESS

        if (objB.field_0x8c & 0x10000) {
            result = true;
        }
        if (count == 0) {
            return result;
        }

        // Deferred pass: rebuild the contact object at the pushed-out position
        // (+0x24 plus `out`) and re-test each parked node against it.
        VEC3 basePos;
        basePos.x = self->field_0x24[0] + out->x;
        basePos.y = self->field_0x24[1] + out->y;
        basePos.z = self->field_0x24[2] + out->z;
        VEC3 pushSum;
        pushSum.x = 0.0f;
        pushSum.y = 0.0f;
        pushSum.z = 0.0f;
        ColiInitAngleSpec(&objA, (const CColiSubSpec804A7878*)&basePos,
                      self->field_0x24[3], self->field_0x24[4], 0);
        objA.field_0x8c |= 0x10;
        objA.field_0x74.x = pos->x;
        objA.field_0x74.y = pos->y;
        objA.field_0x74.z = pos->z;
        bool hitAny = false;
        for (u32 i = 0; i < count; i++) {
            CColiNode804B09C8* other = hits[i];
            f32 k = (self->field_0xb2 == other->field_0xb2) ? 0.5f
                                                            : 1.0f;
            if (ColiDispatchMoveSegment((CColiObject*)other, &push, &objA, k)) {
                pushSum.x += push.x;
                pushSum.y += push.y;
                pushSum.z += push.z;
                hitAny = true;
            }
        }
        if (!hitAny) {
            return result;
        }
        if (out->x == 0.0f && out->y == 0.0f &&
            out->z == 0.0f) {
            // First contact: the summed push is the answer verbatim.
            out->x = pushSum.x;
            out->y = pushSum.y;
            out->z = pushSum.z;
            return result;
        }
        f32 dot = pushSum.x * out->x + pushSum.y * out->y + pushSum.z * out->z;
        if (dot < 0.0f) {
            // Push opposes `out`: project the excess onto the unit sphere so
            // the resolved direction stays normalised.
            VEC3 n;
            n.x = pushSum.x;
            n.y = pushSum.y;
            n.z = pushSum.z;
            if (dot == 0.0f) {
                n.x = ml::CVec3::zero.x;
                n.y = ml::CVec3::zero.y;
                n.z = ml::CVec3::zero.z;
            } else {
                PSVECNormalize((Vec*)&n, (Vec*)&n);
            }
            f32 d2 = n.x * out->x + n.y * out->y + n.z * out->z;
            n.x *= d2;
            n.y *= d2;
            n.z *= d2;
            out->x = out->x - n.x + pushSum.x;
            out->y = out->y - n.y + pushSum.y;
            out->z = out->z - n.z + pushSum.z;
        } else {
            out->x += pushSum.x;
            out->y += pushSum.y;
            out->z += pushSum.z;
        }
        return result;
    }
    return result;
}

// Move test: build the segment AABB around (in, d) at +0x8 and, when it is
// contained in self's box, sample the partner segment at +0x20 and process
// it, forwarding the helper's status. The seg local is 0x18 bytes so the
// second local lands at sp+0x20 exactly like the retail frame.
extern "C" int ColiCheckMoveRadius(CColiObject* self, const VEC3* in, f32 d, u32 a4, u32 a5) {
    CColiSeg804B192C seg;
    ColiMakeAabbRadius((CColiObject*)&seg, in, d);
    if (ColiTestAabbContains((CColiObject*)&seg, self)) {
        CColiObject local;
        ColiInitPointRadius(&local, in, d, a5);
        return ColiProcessSegmentPair(self, &local, a4);
    }
    return 0;
}

// Move-check gate (sibling of ColiCheckMoveGate with a proc-seeded variant):
// when the last argument is non-zero, require behaviour bit 14, apply the
// shared kind/flag gate, then - when the node is valid and behaviour bit 3
// is set - seed the local proc and classify the local object via
// ColiProc_DispatchSpec, returning 1 on success. Otherwise seed a local object from
// the sub-spec and forward self/local/arg to ColiQueryNodePoint, returning its
// status (retail tail block).
extern "C" int ColiQuerySpecDispatch(CColiObject* self, const CColiSubSpec804A7878* spec,
                  const void* a5, u32 a6) {
    CColiProcLocal proc;   // +0x8
    CColiObject local;     // +0x330
    CColiObject local2;    // +0x18
    if (a6 == 0) goto tail;
    if (!(self->field_0xa8 & 0x4000)) goto ret_gate;
    ColiInitPointSpec(&local, spec, 0);
    {
        int t = 1;
        int w = 1;
        u32 flags = self->field_0xa8;
        if (!(flags & 0x100)) {
            if (flags & 0x2) {
                w = 0;
            }
        }
        if (w == 0) {
            if (flags & 0x4) {
                t = 0;
            }
        }
        if (t != 0) return 0;
        local.field_0x314 = (u32)self;
        if (self->field_0x04 != 0 && (self->field_0xa8 & 0x8)) {
            proc.InitQuad((CColiProcTarget*)self->field_0x00_obj, self->field_0x08, self->field_0x04);
            if (ColiProc_DispatchSpec(&proc, &local) != 0) return 1;
        }
        return 0;
    }
ret_gate:
    return 0;
tail:
    ColiInitPointSpec(&local2, spec, 0);
    return ColiQueryNodePoint(self, &local2, (u32)a5);
}

// Move-check gate: the object must have a non-zero kind and the +0xa8 flag
// combination (bit 8 set) or (bit 1 clear) or (bit 2 clear), with bit 4 set
// and bit 3 set. On success, build the segment AABB around (v, f), verify it
// is contained in self's box, construct a local object via ColiInitPointScalar14,
// link it to self and forward both to ColiProc_CheckEntries, returning its status.
extern "C" bool ColiCheckMoveGate(CColiObject* self, const VEC3* v, f32 f) {
    CColiProcLocal proc;
    CColiSeg804B192C seg;
    CColiObject local;
    if (self->field_0x04 == 0) goto fail;
    int t = 1;
    int w = 1;
    u32 flags = self->field_0xa8;
    if (!(flags & 0x100)) {
        if (flags & 0x2) {
            w = 0;
        }
    }
    if (w == 0) {
        if (flags & 0x4) {
            t = 0;
        }
    }
    if (t != 0) return 0;
    if (!(flags & 0x8)) goto fail;

    ColiMakeAabbRadius((CColiObject*)&seg, v, f);
    if (!ColiTestAabbContains((CColiObject*)&seg, self)) goto fail;
    ColiInitPointScalar14(&local, v, f);
    local.field_0x314 = (u32)self;
    proc.InitQuad((CColiProcTarget*)self->field_0x00_obj, self->field_0x08, self->field_0x04);
    if (ColiProc_CheckEntries(&proc, &local) == 0) goto fail;
    return true;
fail:
    return false;
}

// State-machine check before segment processing: the object must have a
// non-zero kind, and the +0xa8 flag combination must be (bit 8 set) or
// (bit 1 clear) or (bit 2 clear), with bit 4 set. On success, construct a
// local object via ColiInitFlatSegment, link it to self, seed a local proc and
// forward both to ColiProc_CheckEntries, returning its status.
extern "C" bool ColiCheckStateGate(CColiObject* self, const VEC3* a, const VEC3* b, f32 f) {
    CColiProcLocal proc;   // +0x8
    CColiObject local;     // +0x18 (0x318 bytes)
    if (self->field_0x04 == 0) goto fail;
    int v = 1;
    int w = 1;
    u32 flags = self->field_0xa8;
    if (!(flags & 0x100)) {
        if (flags & 0x2) {
            w = 0;
        }
    }
    if (w == 0) {
        if (flags & 0x4) {
            v = 0;
        }
    }
    if (v != 0) return false;
    if (!(flags & 0x8)) goto fail;

    ColiInitFlatSegment(&local, a, b, f);
    local.field_0x314 = (u32)self;
    CColiObject* tgt = self->field_0x00_obj;
    proc.InitQuad((CColiProcTarget*)tgt, self->field_0x08, self->field_0x04);
    if (ColiProc_CheckEntries(&proc, &local) == 0) goto fail;
    return true;
fail:
    return false;
}

// Segment move-check gate (sibling of ColiCheckMoveGate): require a non-zero
// kind and the shared +0xa8 flag combination, then build the segment AABB
// around (v, f1), verify it is contained in self's box, construct a local
// object from the same sub-spec via ColiInitScaledSpec, link it to self and
// classify it through the local proc, returning the classifier's status.
extern "C" int ColiCheckMoveScaled(CColiObject* self, const VEC3* v, f32 f1, f32 f2, f32 f3) {
    CColiProcLocal proc;   // +0x8
    CColiSeg804B192C seg;  // +0x18
    CColiObject local;     // +0x30
    if (self->field_0x04 == 0) goto fail;
    int t = 1;
    int w = 1;
    u32 flags = self->field_0xa8;
    if (!(flags & 0x100)) {
        if (flags & 0x2) {
            w = 0;
        }
    }
    if (w == 0) {
        if (flags & 0x4) {
            t = 0;
        }
    }
    if (t != 0) return 0;
    if (!(flags & 0x8)) goto fail;
    ColiMakeAabbRadius((CColiObject*)&seg, v, f1);
    if (!ColiTestAabbContains((CColiObject*)&seg, self)) goto fail;
    ColiInitScaledSpec(&local, (const CColiSubSpec804A7878*)v, f1, f2, f3);
    local.field_0x314 = (u32)self;
    proc.InitQuad((CColiProcTarget*)self->field_0x00_obj, self->field_0x08, self->field_0x04);
    if (ColiProc_CheckEntries(&proc, &local) == 0) goto fail;
    return 1;
fail:
    return 0;
}

extern "C" void ColiSetMoveEnableFlag(u8* self, int arg) {
    int* flags = (int*)&((CColiObject*)self)->field_0xa8;
    if (arg != 0) {
        *flags &= ~0x100;
    } else {
        *flags = (*flags | 0x100) & ~0x0E;
    }
}

// Move/segment dispatcher: the shared t/w flag gate, then zero the output
// vector, link the object to self and - when the node is valid and behaviour
// bit 3 is set - seed the local proc and classify the segment
// (ColiProc_RunCollideScan). Then dispatch to the sphere-sweep contact
// (ColiSweepSphereBound / ColiSweepVecToPoint) or the box-sweep contact
// (ColiSweepBoxContact / ColiBoxSweepClassify) depending on the +0xa8 bit combination,
// sharing the current-segment global (sColiObjCall) with the callees.
int ColiDispatchMoveSegment(CColiObject* self, VEC3* outVec, CColiObject* obj, f32 f) {
    int result = 0;
    int w = 1;
    int t = 1;
    u32 flags = self->field_0xa8;
    if (!(flags & 0x100)) {
        if (flags & 0x2) {
            t = 0;
        }
    }
    if (t == 0) {
        if (flags & 0x4) {
            w = 0;
        }
    }
    if (w != 0) return 0;

    outVec->x = 0.0f;
    outVec->y = 0.0f;
    outVec->z = 0.0f;
    obj->field_0x314 = (u32)self;

    if (self->field_0x04 != 0 && (self->field_0xa8 & 0x8)) {
        sColiObjCall.field_0x3c = 1.0f;
        CColiProcLocal proc;
        proc.InitQuad((CColiProcTarget*)self->field_0x00_obj, self->field_0x08, self->field_0x04);
        proc.field_0xC |= 0x2;
        result = (result | ColiProc_RunCollideScan(&proc, outVec, obj,
                                         (self->field_0xa8 >> 9) & 1)) != 0;
    }

    u32 fl = self->field_0xa8;
    if (!((fl & 0x50) || ((fl & 0x80) && (obj->field_0x8c & 0x4)))) {
        goto block60F4;
    }
    // Behaviour 0x50/0x80 gate: seed the partner slot with the current-segment
    // global (or the embedded proc) and run the sphere-sweep contact. The
    // global address is kept in a local so it survives the callee call (r27).
    CColiObjCall* g = &sColiObjCall;
    if (&sColiObjCall != 0) {
        obj->field_0x3c_u = (u32)&sColiObjCall;
    } else {
        obj->field_0x3c_u = (u32)((u8*)obj + 4);
    }
    g->field_0x3c = f;
    g->field_0x38 = outVec;
    if (self->field_0xa8 & 0x400) {
        result = (result | ColiSweepSphereBound(obj, (const VEC3*)&self->field_0x00[3],
                                         self->field_0x30.x,
                                         self->field_0x30.y)) != 0;
    } else {
        g->field_0x40 = 1;
        result = (result | ColiSweepVecToPoint(obj, (const VEC3*)&self->field_0x00[3],
                                         self->field_0x30.x,
                                         self->field_0x30.y)) != 0;
        g->field_0x40 = 0;
    }
    goto exit;
block60F4:
    if (fl & 0x20) {
        CColiObjCall* g2 = &sColiObjCall;
        if (&sColiObjCall != 0) {
            obj->field_0x3c_u = (u32)&sColiObjCall;
        } else {
            obj->field_0x3c_u = (u32)((u8*)obj + 4);
        }
        g2->field_0x3c = 1.0f;
        g2->field_0x38 = outVec;
        if (self->field_0xa8 & 0x400) {
            result = (result | ColiSweepBoxContact(
                          obj, (const VEC3*)&self->field_0x30,
                          (const f32 (*)[4])&self->field_0x3c,
                          (const f32 (*)[4])&self->field_0x68.y)) != 0;
        } else {
            result = (result | ColiBoxSweepClassify(
                          obj, (const VEC3*)&self->field_0x30,
                          (const f32 (*)[4])&self->field_0x3c,
                          (const f32 (*)[4])&self->field_0x68.y)) != 0;
        }
    }
exit:
    return result;
}

// Segment-processing helper (retail body still to be decompiled); returns
// a status code that ColiCheckMoveRadius forwards to its caller.
// -inline noauto: retail calls this via `bl`.
// Segment-processing helper (sibling of ColiProcessSegmentSelect): the shared flag gate
// (bits 1/2/4 vs 8) and the proc-seed block run first; when the caller flag
// is non-zero, behaviour bit 0x50 dispatches to the 2-point clip
// (func_804AE388) and bit 0x20 to the axis-frame clip (ColiFrameSweepClassify).
// -inline noauto: retail callers (ColiCheckMoveRadius) call via `bl`.
extern "C" int ColiProcessSegmentPair(CColiObject* self, CColiObject* v, u32 flag) {
    CColiProcLocal proc;
    int t = 1;
    int w = 1;
    u32 flags = self->field_0xa8;
    if (!(flags & 0x100)) {
        if (flags & 0x2) {
            w = 0;
        }
    }
    if (w == 0) {
        if (flags & 0x4) {
            t = 0;
        }
    }
    if (t != 0) return 0;
    v->field_0x314 = (u32)self;
    int result = 0;
    if (self->field_0x04 != 0 && (self->field_0xa8 & 0x8)) {
        proc.InitQuad((CColiProcTarget*)self->field_0x00_obj, self->field_0x08, self->field_0x04);
        if (self->field_0xa8 & 0x1000) {
            proc.field_0xC |= 0x4;
        }
        // result is provably 0 here, so MWCC folds `result | r3` into the
        // or-with-zero (ori r3, r3, 0) before the neg/or/srwi booleanize.
        result = (result | ColiProc_ProcessSegments(&proc, v)) != 0;
    }
    if (flag != 0) {
        if (self->field_0xa8 & 0x50) {
            result = (result | func_804AE388(v, &self->field_0x00[3],
                                             self->field_0x30.x,
                                             self->field_0x30.y)) != 0;
        }
        if (self->field_0xa8 & 0x20) {
            result = (result | ColiFrameSweepClassify(v, &self->field_0x30,
                                             (const _VEC3*)&self->field_0x3c,
                                             (const _VEC3*)&self->field_0x68.y)) != 0;
        }
    }
    return result;
}

// Segment-processing helper (sibling of ColiProcessSegmentPair): same gate and
// proc-seed block; behaviour bit 10 selects the capsule clip pair
// (ColiSweepCylinderPair / ColiSweepSegmentAabb) vs the sphere clip pair (ColiSweepSphereClip /
// ColiFrameSweepClip), each with the 0x50/0x20 dispatch inside.
extern "C" int ColiProcessSegmentSelect(CColiObject* self, CColiObject* v, u32 flag) {
    CColiProcLocal proc;
    int t = 1;
    int w = 1;
    u32 flags = self->field_0xa8;
    if (!(flags & 0x100)) {
        if (flags & 0x2) {
            w = 0;
        }
    }
    if (w == 0) {
        if (flags & 0x4) {
            t = 0;
        }
    }
    if (t != 0) return 0;
    v->field_0x314 = (u32)self;
    int result = 0;
    if (self->field_0x04 != 0 && (self->field_0xa8 & 0x8)) {
        proc.InitQuad((CColiProcTarget*)self->field_0x00_obj, self->field_0x08, self->field_0x04);
        if (self->field_0xa8 & 0x1000) {
            proc.field_0xC |= 0x4;
        }
        // result is provably 0 here, so MWCC folds `result | r3` into the
        // or-with-zero (ori r3, r3, 0) before the neg/or/srwi booleanize.
        result = (result | ColiProc_ProcessSegments(&proc, v)) != 0;
    }
    if (flag != 0) {
        u32 fl = self->field_0xa8;
        if (fl & 0x400) {
            if (fl & 0x50) {
                result = (result | ColiSweepCylinderPair(v, &self->field_0x00[3],
                                                 self->field_0x30.x,
                                                 self->field_0x30.y)) != 0;
            }
            if (self->field_0xa8 & 0x20) {
                result = (result | ColiSweepSegmentAabb(v, &self->field_0x30,
                                                 (const f32 (*)[4])&self->field_0x3c,
                                                 (const f32 (*)[4])&self->field_0x68.y)) != 0;
            }
        } else {
            if (fl & 0x50) {
                result = (result | ColiSweepSphereClip(v, &self->field_0x00[3],
                                                 self->field_0x30.x,
                                                 self->field_0x30.y)) != 0;
            }
            if (self->field_0xa8 & 0x20) {
                result = (result | ColiFrameSweepClip(v, &self->field_0x30,
                                                 (const _VEC3*)&self->field_0x3c,
                                                 (const _VEC3*)&self->field_0x68.y)) != 0;
            }
        }
    }
    return result;
}

// behaviour bits 0x50 select the point-in-cylinder gate (ColiTestPointColumn)
// and bit 0x20 the point-in-box gate (ColiTestPointInBoxHalf).
extern "C" int ColiQueryNodePoint(CColiObject* self, CColiObject* v, u32 flag) {
    CColiProcLocal proc;
    int t = 1;
    int w = 1;
    u32 flags = self->field_0xa8;
    if (!(flags & 0x100)) {
        if (flags & 0x2) {
            w = 0;
        }
    }
    if (w == 0) {
        if (flags & 0x4) {
            t = 0;
        }
    }
    if (t != 0) return 0;
    v->field_0x314 = (u32)self;
    if (self->field_0x04 != 0 && (self->field_0xa8 & 0x8)) {
        proc.InitQuad((CColiProcTarget*)self->field_0x00_obj, self->field_0x08, self->field_0x04);
        if (self->field_0xa8 & 0x1000) {
            proc.field_0xC |= 0x4;
        }
        if (ColiProc_CheckEntries(&proc, v) != 0) return 1;
    }
    if (flag != 0) {
        u32 a8 = self->field_0xa8;
        if (a8 & 0x50) {
            return ColiTestPointColumn(v, (const VEC3*)&self->field_0x00[3],
                                 self->field_0x30.x, self->field_0x30.y);
        }
        if (a8 & 0x20) {
            return ColiTestPointInBoxHalf(v, (const VEC3*)&self->field_0x30,
                                 ((CColiBoxMtxView*)self)->mtx6c,
                                 (const VEC3*)&self->field_0x00[1],
                                 (const VEC3*)&self->field_0x00[2]);
        }
    }
    return 0;
}

// CColiObjCall's virtual slot 0: scale the +0x24 offset vector by the +0x3c
// scalar, optionally overwrite v.y with the sdata2 constant when the +0x40
// flag byte is set, then add the result into the accumulator at +0x38.
void CColiObjCall::Update() {
    VEC3 v;
    v.x = off.x;
    v.y = off.y;
    v.z = off.z;
    VEC3Scale(&v, &v, field_0x3c);
    if (field_0x40 != 0) {
        v.y = 0.0f;
    }
    const VEC3& add = v;
    VEC3Add(field_0x38, field_0x38, &add);
}
