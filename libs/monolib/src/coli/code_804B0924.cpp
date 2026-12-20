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


// Sibling CColiProc TU helpers used by ColiNodeRefreshAxes / ColiQuerySpecDispatch: the
// segment classifier (ColiProc_RefreshAxes), the local-object classifier
// (ColiProc_DispatchSpec) and the node query helper (ColiQueryNodePoint).
extern "C" void ColiProc_RefreshAxes(CColiProcLocal* proc, CColiAabb* box, VEC3* pos, VEC3* extent,
                              u16 select);

extern "C" int ColiProc_DispatchSpec(CColiProcLocal* proc, CColiObject* obj);


// Local-proc seed + classify used by ColiDispatchMoveSegment (sibling CColiProc TU).
extern "C" int ColiProc_RunCollideScan(CColiProcLocal* proc, const VEC3* v,
                             CColiObject* obj, u32 bit9);

// Kind/behaviour record pointed at by CColiNode::field_0x08: the
// word at +0x7a4 carries the collision flags (bits 1/16/26) that gate the
// axis-block refill in ColiNodeRefreshAxes.
struct CColiKind804B0CE8 {
    u8 _00[0x7a4];
    u32 field_0x7a4;
};

// Node query helper (sibling of ColiProcessSegmentPair): shared flag gate, then the
// proc-seeded classify pass, then an argument-gated geometry dispatch -
u32 g_coliSpecTable;

extern "C" CColiNode* ColiNodeInit(CColiNode* self) {
    self->mpBuffer = 0;
    self->ResetAll();
    return self;
}

extern "C" void* __dt__804B095C(CColiNode* self, int deleting) {
    if (self != 0) {
        // Nested null-check on the buffer: MWCC CSEs the load/cmpwi but
        // emits both beqs (retail has the duplicated branch).
        if (self->mpBuffer != 0) {
            if (self->mpBuffer != 0) {
                mtl::MemManager::deallocate(self->mpBuffer);
                self->mpBuffer = 0;
            }
        }
        if (deleting > 0) {
            delete self;
        }
    }
    return self;
}

void CColiNode::ResetAll() {
    f32 k = 0.0f;
    mpTarget = 0;
    mKind = 0;
    mpPrev = 0;
    mpNext = 0;
    mSweepMax = k;
    mLevel = 1000;
    mFlags = 0;
    mSelect = 0;
    mPos.x = k;
    mPos.y = k;
    mPos.z = k;
    mExtent.x = k;
    mExtent.y = k;
    mExtent.z = k;
    mBox.mMax.x = k;
    mBox.mMax.y = k;
    mBox.mMax.z = k;
    mBox.mMin.x = k;
    mBox.mMin.y = k;
    mBox.mMin.z = k;
    PSMTXIdentity(mMtx);
    PSMTXIdentity(mInvMtx);
    mSweepMax = 0.0f;
    mFilter = 1;
}

void CColiNode::SetTarget(CColiProcTarget* target) { mpTarget = target; RebuildClassify(); }

void CColiNode::SetKind(CScnItemModel* model) { mKind = (u32)model; RebuildClassify(); }

// Node reset: clear the +0x08/+0x00 words first, then release the owned
// +0x04 buffer and null it. The doubled emptiness check on the saved buffer
// pointer is retained (MWCC keeps the redundant branch in retail).
void CColiNode::ReleaseBuffer() {
    u8* buf = mpBuffer;
    mKind = 0;
    mpTarget = 0;
    if (buf != 0) {
        if (buf != 0) {
            mtl::MemManager::deallocate(buf);
            mpBuffer = 0;
        }
    }
}

void CColiNode::SetMoveVec2(int arg, f32 x, f32 y) {
    u32 flags = mFlags;
    mExtent.x = x;
    flags = (flags & ~0x20) | 0x10;
    mExtent.y = y;
    mFlags = flags;
    if (arg != 0) {
        mFlags |= 0x400;
    } else {
        mFlags &= ~0x400;
    }
}

void CColiNode::SetMoveVecFlagged(const ml::CVec3* v, int flag) {
    // ml::CVec3 assignment copies the three words (lwz/stw), then update the behaviour flags: clear bit 4, set bit 5, and
    // set/clear bit 10 according to the caller-supplied flag.
    u32 flags = mFlags;
    mExtent = *v;
    flags = (flags & ~0x10) | 0x20;
    mFlags = flags;
    if (flag != 0) {
        mFlags |= 0x400;
    } else {
        mFlags &= ~0x400;
    }
}

// Position/state update: copy the vector into the +0x24 slot and
// set flag bit 2. When bit 5 is set, copy the vector into the +0x3c matrix's
// translation column and invert it into +0x6c; when the object is a fresh
// one (kind 0) with bits 4..7 set, fill the +0x0c..+0x20 axis block with the
// two sdata2 constants. Hand the object to ColiGrowMoveAabb last.
void CColiNode::SetPos(const ml::CVec3* v) {
    u32 nf = mFlags | 0x4;
    mFlags = nf;
    mPos = *v;
    if (nf & 0x20) {
        mMtx[0][3] = mPos.x;
        mMtx[1][3] = mPos.y;
        mMtx[2][3] = mPos.z;
        PSMTXInverse(mMtx, mInvMtx);
    }
    if (mpBuffer == 0 && (mFlags & 0xf0) != 0) {
        // Declared c2 first (c2->f0) but assigned c1 first (its load is
        // emitted first), matching retail's lfs f1,const1; lfs f0,const2.
        f32 c2;
        f32 c1;
        c1 = -100000.0f;
        c2 = 100000.0f;
        mBox.mMax.x = c1;
        mBox.mMax.y = c1;
        mBox.mMax.z = c1;
        mBox.mMin.x = c2;
        mBox.mMin.y = c2;
        mBox.mMin.z = c2;
    }
    GrowMoveAabb();
}

// Position/rotation update: copy the vector into the +0x24 slot and
// set flag bit 2. When bit 5 is set, build the +0x3c matrix from the rotation
// vector scaled by the RAD_TO_FIDX constant, copy the +0x24 vector into its
// translation column and invert it into +0x6c; when the object is a fresh one
// (kind 0) with bits 4..7 set, fill the +0x0c..+0x20 axis block with the two
// sdata2 constants. Hand the object to ColiGrowMoveAabb last.
void CColiNode::SetPosRot(const ml::CVec3* v, const ml::CVec3* rot) {
    u32 nf = mFlags | 0x4;
    mFlags = nf;
    mPos = *v;
    if (nf & 0x20) {
        CColiNode* node = (CColiNode*)this;
        // k born first (f0) but loaded after z: declare it before z yet
        // assign it after z's load so the sdata2 load lands second.
        f32 k;
        f32 z = rot->z;
        k = (128.0f / NW4R_MATH_PI);
        f32 y = rot->y;
        f32 x = rot->x;
        MTX34RotXYZFIdx((nw4r::math::MTX34*)node->mMtx, k * x, k * y,
                        k * z);
        node->mMtx[0][3] = mPos.x;
        node->mMtx[1][3] = mPos.y;
        node->mMtx[2][3] = mPos.z;
        PSMTXInverse(node->mMtx, node->mInvMtx);
    }
    if (mpBuffer == 0 && (mFlags & 0xf0) != 0) {
        // Declared c2 first (c2->f0) but assigned c1 first (its load is
        // emitted first), matching retail's lfs f1,const1; lfs f0,const2.
        f32 c2;
        f32 c1;
        c1 = -100000.0f;
        c2 = 100000.0f;
        mBox.mMax.x = c1;
        mBox.mMax.y = c1;
        mBox.mMax.z = c1;
        mBox.mMin.x = c2;
        mBox.mMin.y = c2;
        mBox.mMin.z = c2;
    }
    GrowMoveAabb();
}

// Behaviour-flag / axis-refill update: clears the bit-1 flag and returns
// early, otherwise clears bit 3 and - when the node is valid and either its
// kind record's +0x7a4 flags are in the active combination (bit 1 set, bits
// 16/26 clear) or behaviour bit 11 is set - refills the +0x0c axis block
// with the two sdata2 constants, re-seeds the local proc and classifies the
// segment via ColiProc_RefreshAxes, then runs ColiGrowMoveAabb when behaviour bits
// 7-8 are set. Always ends by setting bit 1.
void CColiNode::RefreshAxes() {
    u32 flags = mFlags;
    if (flags & 0x1) {
        mFlags = flags & ~0x1;
        return;
    }
    mFlags = flags & ~0x8;
    if (mpTarget != 0 && mKind != 0 &&
        mpBuffer != 0) {
        u32 w = ((CColiKind804B0CE8*)mKind)->field_0x7a4;
        if (((w & 0x2) && !(w & 0x10000) && !(w & 0x4000000)) ||
            (mFlags & 0x800)) {
            // Axis-block refill (8066AE8C x3, 8066AE90 x3); c2 declared
            // first but c1 assigned first so its load lands first (retail
            // lfs f1,const1; lfs f0,const2).
            f32 c2;
            f32 c1;
            c1 = -100000.0f;
            c2 = 100000.0f;
            mBox.mMax.x = c1;
            mBox.mMax.y = c1;
            mBox.mMax.z = c1;
            mBox.mMin.x = c2;
            mBox.mMin.y = c2;
            mBox.mMin.z = c2;
            CColiProcLocal proc;
            proc.InitQuad(mpTarget, mKind, mpBuffer);
            ColiProc_RefreshAxes(&proc, &mBox, mPos, mExtent, mSelect);
            if (mFlags & 0xC0) {
                GrowMoveAabb();
            }
            mFlags |= 0xc;
        }
    }
    mFlags |= 0x2;
}

// Re-sort self into the keyed list after its +0x18 key changed: walk from
// the head and relink self after the last node whose key is still greater.
// The tail updates the +0xa4 scalar from +0x0c, clamped up to the next
// node's value. Skipped entirely when the +0xa8 bit-1 flag is set.
void CColiNode::ResortKeyed() {
    if (!(mFlags & 0x2)) return;
    CColiNode* oldNext = mpPrev;
    CColiNode* prev;
    CColiNode* ins = 0;
    CColiNode* next = oldNext;
    if (oldNext != 0) {
        while (next != 0) {
            if (mBox.mMin.x >= next->mBox.mMin.x) break;
            ins = next;
            next = next->mpPrev;
        }
        if (ins != 0) {
            prev = mpNext;
            if (prev != 0) {
                prev->mpPrev = oldNext;
            }
            mpPrev->mpNext = prev;
            CColiNode* n6 = ins->mpPrev;
            if (n6 != 0) {
                n6->mpNext = this;
            }
            mpPrev = n6;
            mpNext = ins;
            ins->mpPrev = this;
        }
    }
    CColiNode* n = mpPrev;
    f32 key = mBox.mMax.x;
    mSweepMax = key;
    // The clamp reads the successor's key into its own named local and keeps the
    // compare nested: with the one-line `if (n && key < n->mSweepMax) ...` form
    // MWCC 1.1 colours the two FPRs the other way round (key in f1, successor
    // key in f0) and the function sticks at 88.4%; the split form puts key in
    // f0 / successor key in f1 and matches retail byte-for-byte.
    if (n != 0) {
        f32 nKey = n->mSweepMax;
        if (key < nKey) {
            mSweepMax = nKey;
        }
    }
}

// AABB refresh (retail body): when behaviour bits 0xd0 are set, grow the
// embedded corner pair (field_0x00[1] max, field_0x00[2] min) to enclose the
// segment [pos - move, pos + move] (the y-min side only encloses pos); when
// bit 5 is set, transform the +0x30 vector by the +0x3c matrix and grow the
// box by its magnitude the same way. -inline noauto: retail callers
// (ColiSetAxisBlockInverse / ColiSetAxisBlockRotInverse / ColiNodeRefreshAxes) call via `bl`.
void CColiNode::GrowMoveAabb() {
    if (mFlags & 0xd0) {
        if (mPos.x + mExtent.x > mBox.mMax.x) {
            mBox.mMax.x = mPos.x + mExtent.x;
        }
        if (mPos.x - mExtent.x < mBox.mMin.x) {
            mBox.mMin.x = mPos.x - mExtent.x;
        }
        if (mPos.z + mExtent.x > mBox.mMax.z) {
            mBox.mMax.z = mPos.z + mExtent.x;
        }
        if (mPos.z - mExtent.x < mBox.mMin.z) {
            mBox.mMin.z = mPos.z - mExtent.x;
        }
        if (mPos.y + mExtent.y > mBox.mMax.y) {
            mBox.mMax.y = mPos.y + mExtent.y;
        }
        if (mPos.y < mBox.mMin.y) {
            mBox.mMin.y = mPos.y;
        }
    }
    if (mFlags & 0x20) {
        VEC3 out;
        nw4r::math::VEC3TransformNormal(
            &out, (const nw4r::math::MTX34*)&mMtx,
            mExtent);
        f32 mag = PSVECMag((const Vec*)&out);
        // Retail strength-reduces one pointer this + 4*i and reaches the
        // box max (+0x0C), min (+0x18) and pos (+0x24) components through it.
        for (int i = 0; i < 3; i++) {
            f32* base = (f32*)this + i;
            if (base[3] < mag + base[9]) {
                base[3] = mag + base[9];
            }
            if (base[6] > base[9] - mag) {
                base[6] = base[9] - mag;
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
void CColiNode::RebuildClassify() {
    if (mKind != 0 && mpTarget != 0) {
        if (mpBuffer != 0) {
            if (mpBuffer != 0) {
                mtl::MemManager::deallocate(mpBuffer);
                mpBuffer = 0;
            }
        }
        mFlags &= 0xFFFFBB01;
        CColiProcLocal proc;
        proc.InitTriple(mpTarget, mKind);
        switch (ColiProc_ClassifyEntries(&proc, &mSelect,
                              (void**)&mpBuffer, &mExtent.x)) {
        case 1:
            mFlags |= 0x80;
            break;
        case 2:
            mFlags |= 0x40;
            break;
        }
        mFlags |= 0x1;
        if (proc.IsTargetFlagged()) {
            mFlags |= 0x2000;
        }
        if (proc.TestBit18State()) {
            mFlags |= 0x4000;
        }
    }
}

void CColiNode::ResolveMoveDefault(VEC3* out, const VEC3* pos) {
    VEC3 v(0.0f, 0.0f, 0.0f);
    ResolveMove(out, pos, &v);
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
bool CColiNode::ResolveMove(VEC3* out, const VEC3* pos, const VEC3* move) {
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    u32 flags = mFlags;
    // Bits 0x100 / 0x2 disable movement resolution entirely.
    if ((flags & 0x100) || (flags & 0x2)) {
        return false;
    }

    CColiObject objA;            // contact object for the collected-node pass
    CColiObject objB;            // contact object for the chain-walk pass
    CColiAabb box;                  // query box built around the moved position
    VEC3 bounds[2];              // copy of the axis block (min/max triples)
    CColiNode* hits[6];  // parked overlapping nodes
    VEC3 push;                   // scratch contact vector

    // New position: current stored point (bit 2 set) or the caller's point,
    // plus the move vector. Bit 2 records that a position now exists.
    VEC3 base;
    if (!(flags & 0x4)) {
        base.x = pos->x;
        base.y = pos->y;
        base.z = pos->z;
    } else {
        base.x = mPos.x;
        base.y = mPos.y;
        base.z = mPos.z;
    }
    mFlags |= 0x4;
    VEC3 sum;
    sum.x = base.x + move->x;
    sum.y = base.y + move->y;
    sum.z = base.z + move->z;
    f32 sx = sum.x;
    f32 sy = sum.y;
    f32 sz = sum.z;
    mPos.x = sx;
    mPos.y = sy;
    mPos.z = sz;
    if (!(mFlags & 0x20)) {
        // Refresh the embedded transform: translation column from the new
        // position, then invert into the secondary matrix slot.
        mMtx[0][3] = sx;
        mMtx[1][3] = sy;
        mInvMtx[2][3] = sz;
        PSMTXInverse(mMtx, mInvMtx);
    }
    if (mpBuffer == 0 && (mFlags & 0xF0)) {
        // No collision data: refill the axis block with the default extents.
        f32 c2;
        f32 c1;
        c1 = -100000.0f;
        c2 = 100000.0f;
        mBox.mMax.x = c1;
        mBox.mMax.y = c1;
        mBox.mMax.z = c1;
        mBox.mMin.x = c2;
        mBox.mMin.y = c2;
        mBox.mMin.z = c2;
    }
    GrowMoveAabb();

    bool result = false;
    flags = mFlags;
    if (flags & 0xd0) {
        ColiInitAngleSpec(&objB, (const CColiSubSpec804A7878*)&mPos,
                      mExtent.x, mExtent.y, 0);
        if (flags & 0x80) {
            objB.field_0x8c |= 0x4;
        }
        // Query box around the new position with the node's half-extents.
        box.SetAsym(mPos,
                      mExtent.x, mExtent.y,
                      0.0f);

        // Copy of the axis block: bounds[0] min triple, bounds[1] max triple.
        bounds[0] = mBox.mMax;
        bounds[1] = mBox.mMin;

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
        CColiNode* other_ = (node_);                                  \
        if (mLevel <= other_->mLevel &&                         \
            box.Overlaps(other_)) {                    \
            if (other_->mFlags & 0x40) {                                  \
                if (count < 6) {                                              \
                    hits[count++] = other_;                                   \
                }                                                             \
            } else {                                                          \
                f32 k = (mLevel == other_->mLevel)              \
                            ? 0.5f                                 \
                            : 1.0f;                                \
                if (other_->DispatchMoveSegment(&push, &objB, k)) {   \
                    out->x += push.x;                                         \
                    out->y += push.y;                                         \
                    out->z += push.z;                                         \
                }                                                             \
            }                                                                 \
        }                                                                     \
    } while (0)

        // Prev chain: nodes with ascending +0x18 sort keys below bounds min-x.
        f32 keyMin = bounds[0].x;
        CColiNode* node = mpNext;
        while (node != 0 && keyMin < node->mBox.mMin.x) {
            XENO_COLI_PROCESS(node);
            node = node->mpNext;
        }

        // Next chain: nodes with descending keys while inside [key, a4].
        f32 keyMax = bounds[1].x;
        node = mpPrev;
        while (node != 0 && keyMax > node->mBox.mMax.x) {
            if (keyMax <= node->mSweepMax) {
                break;
            }
            XENO_COLI_PROCESS(node);
            node = node->mpPrev;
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
        basePos.x = mPos.x + out->x;
        basePos.y = mPos.y + out->y;
        basePos.z = mPos.z + out->z;
        VEC3 pushSum;
        pushSum.x = 0.0f;
        pushSum.y = 0.0f;
        pushSum.z = 0.0f;
        ColiInitAngleSpec(&objA, (const CColiSubSpec804A7878*)&basePos,
                      mExtent.x, mExtent.y, 0);
        objA.field_0x8c |= 0x10;
        objA.field_0x74.x = pos->x;
        objA.field_0x74.y = pos->y;
        objA.field_0x74.z = pos->z;
        bool hitAny = false;
        for (u32 i = 0; i < count; i++) {
            CColiNode* other = hits[i];
            f32 k = (mLevel == other->mLevel) ? 0.5f
                                                            : 1.0f;
            if (other->DispatchMoveSegment(&push, &objA, k)) {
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
int CColiNode::CheckMoveRadius(const VEC3* in, f32 d, u32 a4, CColiProc* a5) {
    CColiAabb seg;
    seg.SetRadius(in, d);
    if (seg.Overlaps(this)) {
        CColiObject local;
        ColiInitPointRadius(&local, in, d, a5);
        return ProcessSegmentPair(&local, a4);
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
int CColiNode::QuerySpecDispatch(const VEC3* point, u32 flag, u32 gate) {
    CColiProcLocal proc;   // +0x8
    CColiObject local;     // +0x330
    CColiObject local2;    // +0x18
    if (gate == 0) goto tail;
    if (!(mFlags & 0x4000)) goto ret_gate;
    ColiInitPointSpec(&local, point, 0);
    {
        int t = 1;
        int w = 1;
        u32 flags = mFlags;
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
        local.field_0x314 = (u32)this;
        if (mpBuffer != 0 && (mFlags & 0x8)) {
            proc.InitQuad(mpTarget, mKind, mpBuffer);
            if (ColiProc_DispatchSpec(&proc, &local) != 0) return 1;
        }
        return 0;
    }
ret_gate:
    return 0;
tail:
    ColiInitPointSpec(&local2, point, 0);
    return QueryNodePoint(&local2, flag);
}

// Move-check gate: the object must have a non-zero kind and the +0xa8 flag
// combination (bit 8 set) or (bit 1 clear) or (bit 2 clear), with bit 4 set
// and bit 3 set. On success, build the segment AABB around (v, f), verify it
// is contained in self's box, construct a local object via ColiInitPointScalar14,
// link it to self and forward both to ColiProc_CheckEntries, returning its status.
bool CColiNode::CheckMoveGate(const VEC3* v, f32 f) {
    CColiProcLocal proc;
    CColiAabb seg;
    CColiObject local;
    if (mpBuffer == 0) goto fail;
    int t = 1;
    int w = 1;
    u32 flags = mFlags;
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

    seg.SetRadius(v, f);
    if (!seg.Overlaps(this)) goto fail;
    ColiInitPointScalar14(&local, v, f);
    local.field_0x314 = (u32)this;
    proc.InitQuad(mpTarget, mKind, mpBuffer);
    if (ColiProc_CheckEntries(&proc, &local) == 0) goto fail;
    return true;
fail:
    return false;
}

// State-machine check before segment processing: the object must have a
// non-zero kind, and the +0xa8 flag combination must be (bit 8 set) or
// (bit 1 clear) or (bit 2 clear), with bit 4 set. On success, construct a
// local object via ColiInitFlatSegment, link it to obj, seed a local proc and
// forward both to ColiProc_CheckEntries, returning its status.
bool CColiNode::CheckStateGate(const VEC3* a, const VEC3* b, f32 f) {
    CColiProcLocal proc;   // +0x8
    CColiObject local;     // +0x18 (0x318 bytes)
    if (mpBuffer != 0) {
        int v = 1;
        int w = 1;
        u32 flags = mFlags;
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
        if (flags & 0x8) {
            ColiInitFlatSegment(&local, a, b, f);
            local.field_0x314 = (u32)this;
            CColiProcTarget* tgt = mpTarget;
            proc.InitQuad(tgt, mKind, mpBuffer);
            if (ColiProc_CheckEntries(&proc, &local) != 0) return true;
        }
    }
    return false;
}

// Segment move-check gate (sibling of ColiCheckMoveGate): require a non-zero
// kind and the shared +0xa8 flag combination, then build the segment AABB
// around (v, f1), verify it is contained in self's box, construct a local
// object from the same sub-spec via ColiInitScaledSpec, link it to self and
// classify it through the local proc, returning the classifier's status.
int CColiNode::CheckMoveScaled(const VEC3* v, f32 f1, f32 f2, f32 f3) {
    CColiProcLocal proc;   // +0x8
    CColiAabb seg;  // +0x18
    CColiObject local;     // +0x30
    if (mpBuffer == 0) goto fail;
    int t = 1;
    int w = 1;
    u32 flags = mFlags;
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
    seg.SetRadius(v, f1);
    if (!seg.Overlaps(this)) goto fail;
    ColiInitScaledSpec(&local, (const CColiSubSpec804A7878*)v, f1, f2, f3);
    local.field_0x314 = (u32)this;
    proc.InitQuad(mpTarget, mKind, mpBuffer);
    if (ColiProc_CheckEntries(&proc, &local) == 0) goto fail;
    return 1;
fail:
    return 0;
}

void CColiNode::SetMoveEnable(int arg) {
    if (arg != 0) {
        mFlags &= ~0x100;
    } else {
        mFlags = (mFlags | 0x100) & ~0x0E;
    }
}

// Move/segment dispatcher: the shared t/w flag gate, then zero the output
// vector, link the object to self and - when the node is valid and behaviour
// bit 3 is set - seed the local proc and classify the segment
// (ColiProc_RunCollideScan). Then dispatch to the sphere-sweep contact
// (SweepSphereBound / SweepVecToPoint) or the box-sweep contact
// (SweepBoxContact / BoxSweepClassify) depending on the +0xa8 bit combination,
// sharing the current-segment global (sColiObjCall) with the callees.
int CColiNode::DispatchMoveSegment(VEC3* outVec, CColiObject* obj, f32 f) {
    int w = 1;
    int t = 1;
    u32 flags = mFlags;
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
    int result = 0;
    obj->field_0x314 = (u32)this;

    if (mpBuffer != 0 && (mFlags & 0x8)) {
        sColiObjCall.field_0x3c = 1.0f;
        CColiProcLocal proc;
        proc.InitQuad(mpTarget, mKind, mpBuffer);
        proc.field_0xC |= 0x2;
        result = (result | ColiProc_RunCollideScan(&proc, outVec, obj,
                                         (mFlags >> 9) & 1)) != 0;
    }

    u32 fl = mFlags;
    if (!((fl & 0x50) || ((fl & 0x80) && (obj->field_0x8c & 0x4)))) {
        goto block60F4;
    }
    if (&sColiObjCall != 0) {
        obj->field_0x3c_u = (u32)&sColiObjCall;
    } else {
        obj->field_0x3c_u = (u32)((u8*)obj + 4);
    }
    sColiObjCall.field_0x3c = f;
    sColiObjCall.field_0x38 = outVec;
    if (mFlags & 0x400) {
        result = (result | obj->SweepSphereBound(mPos,
                                         mExtent.x,
                                         mExtent.y)) != 0;
    } else {
        sColiObjCall.field_0x40 = 1;
        result = (result | obj->SweepVecToPoint(mPos,
                                         mExtent.x,
                                         mExtent.y)) != 0;
        sColiObjCall.field_0x40 = 0;
    }
    goto exit;
block60F4:
    if (fl & 0x20) {
        if (&sColiObjCall != 0) {
            obj->field_0x3c_u = (u32)&sColiObjCall;
        } else {
            obj->field_0x3c_u = (u32)((u8*)obj + 4);
        }
        sColiObjCall.field_0x3c = 1.0f;
        sColiObjCall.field_0x38 = outVec;
        if (mFlags & 0x400) {
            result = (result | obj->SweepBoxContact(mExtent,
                          (const f32 (*)[4])&mMtx,
                          (const f32 (*)[4])&mInvMtx[0][0])) != 0;
        } else {
            result = (result | obj->BoxSweepClassify(mExtent,
                          (const f32 (*)[4])&mMtx,
                          (const f32 (*)[4])&mInvMtx[0][0])) != 0;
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
// (SweepSphereColumn) and bit 0x20 to the axis-frame clip (FrameSweepClassify).
// -inline noauto: retail callers (ColiCheckMoveRadius) call via `bl`.
int CColiNode::ProcessSegmentPair(CColiObject* v, u32 flag) {
    CColiProcLocal proc;
    int t = 1;
    int w = 1;
    u32 flags = mFlags;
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
    v->field_0x314 = (u32)this;
    int result = 0;
    if (mpBuffer != 0 && (mFlags & 0x8)) {
        proc.InitQuad(mpTarget, mKind, mpBuffer);
        if (mFlags & 0x1000) {
            proc.field_0xC |= 0x4;
        }
        // result is provably 0 here, so MWCC folds `result | r3` into the
        // or-with-zero (ori r3, r3, 0) before the neg/or/srwi booleanize.
        result = (result | ColiProc_ProcessSegments(&proc, v)) != 0;
    }
    if (flag != 0) {
        if (mFlags & 0x50) {
            result = (result | v->SweepSphereColumn(mPos,
                                             mExtent.x,
                                             mExtent.y)) != 0;
        }
        if (mFlags & 0x20) {
            result = (result | v->FrameSweepClassify(mExtent,
                                             (const _VEC3*)&mMtx,
                                             (const _VEC3*)&mInvMtx[0][0])) != 0;
        }
    }
    return result;
}

// Segment-processing helper (sibling of ColiProcessSegmentPair): same gate and
// proc-seed block; behaviour bit 10 selects the capsule clip pair
// (SweepCylinderPair / SweepSegmentAabb) vs the sphere clip pair (SweepSphereClip /
// FrameSweepClip), each with the 0x50/0x20 dispatch inside.
int CColiNode::ProcessSegmentSelect(CColiObject* v, u32 flag) {
    CColiProcLocal proc;
    int t = 1;
    int w = 1;
    u32 flags = mFlags;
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
    v->field_0x314 = (u32)this;
    int result = 0;
    if (mpBuffer != 0 && (mFlags & 0x8)) {
        proc.InitQuad(mpTarget, mKind, mpBuffer);
        if (mFlags & 0x1000) {
            proc.field_0xC |= 0x4;
        }
        // result is provably 0 here, so MWCC folds `result | r3` into the
        // or-with-zero (ori r3, r3, 0) before the neg/or/srwi booleanize.
        result = (result | ColiProc_ProcessSegments(&proc, v)) != 0;
    }
    if (flag != 0) {
        u32 fl = mFlags;
        if (fl & 0x400) {
            if (fl & 0x50) {
                result = (result | v->SweepCylinderPair(mPos,
                                                 mExtent.x,
                                                 mExtent.y)) != 0;
            }
            if (mFlags & 0x20) {
                result = (result | v->SweepSegmentAabb(mExtent,
                                                 (const f32 (*)[4])&mMtx,
                                                 (const f32 (*)[4])&mInvMtx[0][0])) != 0;
            }
        } else {
            if (fl & 0x50) {
                result = (result | v->SweepSphereClip(mPos,
                                                 mExtent.x,
                                                 mExtent.y)) != 0;
            }
            if (mFlags & 0x20) {
                result = (result | v->FrameSweepClip(mExtent,
                                                 (const _VEC3*)&mMtx,
                                                 (const _VEC3*)&mInvMtx[0][0])) != 0;
            }
        }
    }
    return result;
}

// behaviour bits 0x50 select the point-in-cylinder gate (TestPointColumn)
// and bit 0x20 the point-in-box gate (TestPointInBoxHalf).
int CColiNode::QueryNodePoint(CColiObject* v, u32 flag) {
    CColiProcLocal proc;
    int t = 1;
    int w = 1;
    u32 flags = mFlags;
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
    v->field_0x314 = (u32)this;
    if (mpBuffer != 0 && (mFlags & 0x8)) {
        proc.InitQuad(mpTarget, mKind, mpBuffer);
        if (mFlags & 0x1000) {
            proc.field_0xC |= 0x4;
        }
        if (ColiProc_CheckEntries(&proc, v) != 0) return 1;
    }
    if (flag != 0) {
        u32 a8 = mFlags;
        if (a8 & 0x50) {
            return v->TestPointColumn(mPos,
                                 mExtent.x, mExtent.y);
        }
        if (a8 & 0x20) {
            return v->TestPointInBoxHalf(mExtent,
                                 mInvMtx,
                                 (const VEC3*)&mBox.mMax,
                                 (const VEC3*)&mBox.mMin);
        }
    }
    return 0;
}

// CColiObjCall's virtual slot 0: scale the +0x24 offset vector by the +0x3c
// scalar, optionally overwrite v.y with the sdata2 constant when the +0x40
// flag byte is set, then add the result into the accumulator at +0x38.
void CColiObjCall::Update(u32) {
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
