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
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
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

// Local-proc classifier used by ColiProcessSegmentPair / ColiProcessSegmentSelect (sibling
// CColiProc TU): classifies the linked object against the seeded proc.

// Sibling CColiProc TU helpers used by ColiNodeRebuildClassify: seed/classify the
// local proc (ColiProc_InitTriple, ColiProc_ClassifyEntries) and query its result bits
// (ColiProc_IsTargetFlagged, ColiProc_TestBit18State).
// (memberized: ColiProc_InitTriple -> CColiProc::InitTriple; declaration moved into class CColiProc)


// Sibling CColiProc TU helpers used by ColiNodeRefreshAxes / ColiQuerySpecDispatch: the
// segment classifier (ColiProc_RefreshAxes), the local-object classifier
// (ColiProc_DispatchSpec) and the node query helper (ColiQueryNodePoint).



// Local-proc seed + classify used by ColiDispatchMoveSegment (sibling CColiProc TU).

// Node query helper (sibling of ColiProcessSegmentPair): shared flag gate, then the
// proc-seeded classify pass, then an argument-gated geometry dispatch -
const char* g_coliSpecTable;

CColiNode::CColiNode() {
    mpBuffer = 0;
    ResetAll();
}

CColiNode::~CColiNode() {
    // Nested null-check on the buffer: MWCC CSEs the load/cmpwi but
    // emits both beqs (retail has the duplicated branch).
    if (mpBuffer != 0) {
        if (mpBuffer != 0) {
            mtl::MemManager::deallocate(mpBuffer);
            mpBuffer = 0;
        }
    }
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

void CColiNode::SetKind(CScnItemModel* model) { mKind = static_cast<CScnItemModelNw4r*>(model); RebuildClassify(); }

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
    mFlags |= 0x4;
    mPos = *v;
    if (mFlags & 0x20) {
        mMtx.m[0][3] = mPos.x;
        mMtx.m[1][3] = mPos.y;
        mMtx.m[2][3] = mPos.z;
        PSMTXInverse(mMtx, mInvMtx);
    }
    if (mpBuffer == 0 && (mFlags & 0xf0) != 0) {
        mBox.SetEmpty();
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
        MTX34RotXYZFIdx(&node->mMtx, k * x, k * y,
                        k * z);
        node->mMtx.m[0][3] = mPos.x;
        node->mMtx.m[1][3] = mPos.y;
        node->mMtx.m[2][3] = mPos.z;
        PSMTXInverse(node->mMtx, node->mInvMtx);
    }
    if (mpBuffer == 0 && (mFlags & 0xf0) != 0) {
        mBox.SetEmpty();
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
        u32 w = mKind->flags7A4.mFlags;
        if (((w & 0x2) && !(w & 0x10000) && !(w & 0x4000000)) ||
            (mFlags & 0x800)) {
            mBox.SetEmpty();
            CColiProcLocal proc;
            proc.InitQuad(mpTarget, mKind, mpBuffer);
            proc.RefreshAxes(&mBox, &mPos, &mExtent, mSelect);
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
// box by its magnitude the same way.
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
            &out, &mMtx,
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
// result.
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
        switch (proc.ClassifyEntries(&mSelect, &mpBuffer, &mExtent)) {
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

void CColiNode::ResolveMoveDefault(ml::CVec3* out, const ml::CVec3* pos) {
    ml::CVec3 v(0.0f, 0.0f, 0.0f);
    ResolveMove(out, pos, &v);
}

// Collision move resolver: move the node to `pos` (or, once it has a position,
// on from it) by `move`, then collect in `out` the push from every overlapping
// node of the same or a higher level. The list is sorted by the box's min x, so
// the walks stop at the first node that can't reach the swept box. Nodes with
// flag 0x400 (six at most) are tested afterwards from the pushed-out position,
// and only the part of their push not already covered by `out` is added.
bool CColiNode::ResolveMove(ml::CVec3* out, const ml::CVec3* pos, const ml::CVec3* move) {
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    // Disabled, or not in the manager's list.
    if ((mFlags & 0x100) || !(mFlags & 0x2)) {
        return false;
    }

    if (!(mFlags & 0x8)) {
        SetPos(&(*pos + *move));
    } else {
        SetPos(&(mPos + *move));
    }

    bool result = false;
    if (mFlags & 0xd0) {
        CColiObject moved(mPos, mExtent.x, mExtent.y);
        if (mFlags & 0x80) {
            moved.field_0x8c |= 0x4;
        }
        CColiAabb box;
        box.SetAsym(mPos, mExtent.x, mExtent.y, 0.0f);

        // Extend both boxes back over the path of the move.
        CColiAabb bounds = mBox;
        if (move->x || move->z || move->y) {
            f32 back = -1.0f;
            ColiMoveAabbThreshold(&box.mMax.x, (*move * back).v);
            for (int i = 0; i < 3; i++) {
                if (move->v[i] > 0.0f) {
                    (&bounds.mMin.x)[i] -= move->v[i];
                } else {
                    (&bounds.mMax.x)[i] -= move->v[i];
                }
            }
        }

        CColiNode* hits[6];
        ml::CVec3 push;
        int count = 0;

        CColiNode* node = mpNext;
        f32 maxX = bounds.mMax.x;
        for (; node != 0; node = node->mpNext) {
            if (!(maxX >= node->mBox.mMin.x)) {
                break;
            }
            if ((int)mLevel <= (int)node->mLevel && box.Overlaps(node)) {
                if (node->mFlags & 0x400) {
                    if (count < 6) {
                        hits[count++] = node;
                    }
                } else if (node->DispatchMoveSegment(push, &moved, (int)mLevel == (int)node->mLevel ? 0.5f : 1.0f)) {
                    nw4r::math::VEC3Add(*out, *out, push);
                }
            }
        }

        node = mpPrev;
        f32 minX = bounds.mMin.x;
        for (; node != 0; node = node->mpPrev) {
            if (minX <= node->mBox.mMax.x) {
                if ((int)mLevel <= (int)node->mLevel && box.Overlaps(node)) {
                    if (node->mFlags & 0x400) {
                        if (count < 6) {
                            hits[count++] = node;
                        }
                    } else if (node->DispatchMoveSegment(push, &moved, (int)mLevel == (int)node->mLevel ? 0.5f : 1.0f)) {
                        nw4r::math::VEC3Add(*out, *out, push);
                    }
                }
            } else if (minX > node->mSweepMax) {
                break;
            }
        }

        if ((moved.field_0x8c >> 15) & 1) {
            result = true;
        }

        if (count != 0) {
            ml::CVec3 pushSum(0.0f, 0.0f, 0.0f);
            bool hit = false;
            CColiObject pushed(mPos + *out, mExtent.x, mExtent.y);
            pushed.field_0x74 = *pos;
            pushed.field_0x8c |= 0x10;
            for (int i = 0; i < count; i++) {
                if (hits[i]->DispatchMoveSegment(push, &pushed, (int)mLevel == (int)hits[i]->mLevel ? 0.5f : 1.0f)) {
                    nw4r::math::VEC3Add(pushSum, pushSum, push);
                    hit = true;
                }
            }
            if (hit) {
                if (out->x || out->y || out->z) {
                    if (ml::CVec3::dot(pushSum, *out) < 0.0f) {
                        // Opposing pushes: drop the part of `out` along the new one.
                        ml::CVec3 dir(pushSum);
                        dir.normalizeSub();
                        nw4r::math::VEC3Scale(dir, dir, nw4r::math::VEC3Dot(dir, *out));
                        nw4r::math::VEC3Sub(*out, *out, dir);
                        nw4r::math::VEC3Add(*out, *out, pushSum);
                    } else {
                        nw4r::math::VEC3Add(*out, *out, pushSum);
                    }
                } else {
                    *out = pushSum;
                }
            }
        }
    }
    return result;
}

// Move test: build the segment AABB around (in, d) at +0x8 and, when it is
// contained in self's box, sample the partner segment at +0x20 and process
// it, forwarding the helper's status. The seg local is 0x18 bytes so the
// second local lands at sp+0x20 exactly like the retail frame.
int CColiNode::CheckMoveRadius(const VEC3* in, f32 d, u32 flag, CColiProc* proc) {
    CColiAabb seg;
    seg.SetRadius(in, d);
    if (seg.Overlaps(this)) {
        CColiObject local(in, d, proc);
        return ProcessSegmentPair(&local, flag);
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
    if (gate == 0) goto tail;
    if (!(mFlags & 0x4000)) goto ret_gate;
    {
        CColiObject local(point); // +0x330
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
            if (proc.DispatchSpec(&local) != 0) return 1;
        }
        return 0;
    }
ret_gate:
    return 0;
tail:
    CColiObject local2(point); // +0x18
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
    {
        CColiObject local(v, f);
        local.field_0x314 = (u32)this;
        proc.InitQuad(mpTarget, mKind, mpBuffer);
        if (proc.CheckEntries(&local) == 0) goto fail;
        return true;
    }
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
            CColiObject local(a, b, f); // +0x18 (0x318 bytes)
            local.field_0x314 = (u32)this;
            CColiProcTarget* tgt = mpTarget;
            proc.InitQuad(tgt, mKind, mpBuffer);
            if (proc.CheckEntries(&local) != 0) return true;
        }
    }
    return false;
}

// Segment move-check gate (sibling of ColiCheckMoveGate): require a non-zero
// kind and the shared +0xa8 flag combination, then build the segment AABB
// around (v, f1), verify it is contained in self's box, construct a local
// object from the same sub-spec via ColiInitScaledSpec, link it to self and
// classify it through the local proc, returning the classifier's status.
int CColiNode::CheckMoveScaled(const VEC3* v, f32 radius, f32 coneAngle, f32 coneYaw) {
    CColiProcLocal proc;   // +0x8
    CColiAabb seg;  // +0x18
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
    seg.SetRadius(v, radius);
    if (!seg.Overlaps(this)) goto fail;
    {
        CColiObject local(v, radius, coneAngle, coneYaw); // +0x30
        local.field_0x314 = (u32)this;
        proc.InitQuad(mpTarget, mKind, mpBuffer);
        if (proc.CheckEntries(&local) == 0) goto fail;
        return 1;
    }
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
        result = (result | proc.RunCollideScan(outVec, obj, (mFlags >> 9) & 1)) != 0;
    }

    u32 fl = mFlags;
    if (!((fl & 0x50) || ((fl & 0x80) && (obj->field_0x8c & 0x4)))) {
        goto block60F4;
    }
    obj->SetProc(&sColiObjCall);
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
        obj->SetProc(&sColiObjCall);
        sColiObjCall.field_0x3c = 1.0f;
        sColiObjCall.field_0x38 = outVec;
        if (mFlags & 0x400) {
            result = (result | obj->SweepBoxContact(mExtent,
                          mMtx,
                          mInvMtx)) != 0;
        } else {
            result = (result | obj->BoxSweepClassify(mExtent,
                          mMtx,
                          mInvMtx)) != 0;
        }
    }
exit:
    return result;
}

// Segment-processing helper (sibling of ColiProcessSegmentSelect): the shared flag gate
// (bits 1/2/4 vs 8) and the proc-seed block run first; when the caller flag
// is non-zero, behaviour bit 0x50 dispatches to the 2-point clip
// (SweepSphereColumn) and bit 0x20 to the axis-frame clip (FrameSweepClassify).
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
        result = (result | proc.ProcessSegments(v)) != 0;
    }
    if (flag != 0) {
        if (mFlags & 0x50) {
            result = (result | v->SweepSphereColumn(mPos,
                                             mExtent.x,
                                             mExtent.y)) != 0;
        }
        if (mFlags & 0x20) {
            result = (result | v->FrameSweepClassify(mExtent,
                                             mMtx,
                                             mInvMtx)) != 0;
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
        result = (result | proc.ProcessSegments(v)) != 0;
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
                                                 mMtx,
                                                 mInvMtx)) != 0;
            }
        } else {
            if (fl & 0x50) {
                result = (result | v->SweepSphereClip(mPos,
                                                 mExtent.x,
                                                 mExtent.y)) != 0;
            }
            if (mFlags & 0x20) {
                result = (result | v->FrameSweepClip(mExtent,
                                                 mMtx,
                                                 mInvMtx)) != 0;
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
        if (proc.CheckEntries(v) != 0) return 1;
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
