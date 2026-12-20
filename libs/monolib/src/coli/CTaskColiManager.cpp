// CTaskColiManager: the collision task manager TU (retail text
// 0x804B8C7C..0x804B9BC4, split off code_804B2FF0). Retail evidence for the
// TU boundary: its .sdata2 pool (0x8066AEC0: 0, 1, 1e6) duplicates values of
// the code_804B2FF0 pool, which MWCC's TU-wide literal dedup rules out inside
// one TU; its extabindex run starts at __dt__26CTTask<16CTaskColiManager>Fv;
// it alone references the .bss walk state, the task vtables/RTTI (.data
// 0x8056F468.., .sdata 0x80663AB0.., .rodata type names) and sEneColiProbe.
// See docs/design/float_pool.md §4.3.

#include <types.h>
#include "monolib/coli/CTaskColiManager.hpp"
#include "monolib/coli/CColiNode.hpp"
#include <monolib/coli/code_804A6C60.hpp>
#include <monolib/coli/CColiProc.hpp>
#include "monolib/coli/code_804B2FF0.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <revolution/MTX.h>


// Shared per-sector query structures used by the walk funcs below.

// 3-word raw snapshot (u32 members force lwz/stw word copies like retail).
struct CColiSrcVec {
    u32 x, y, z;
};

struct CColiBoxW { f32 v[6]; };

// The task manager's shared walk object (retail .bss 0x8065D138, vtable
// {__RTTI__12CColiManCall, 0, Update}). The segment walkers seed the box and
// the query source; Update records the mover's box only once it has moved at
// least the stored distance. The ctor is implicit and Update inline, so MWCC
// emits the vtable with the static initializer and Update after it (retail
// 0x804B9B24, the last function of this TU).
class CColiManCall : public CColiProc {
public:
    // Movement gate: when the squared distance between the query source and
    // the mover position is at least the stored value, record it and save
    // the mover box (pos, field_0x18). The first call always records. The
    // paired-single lowering comes from the inlined nw4r VEC3Sub/VEC3LenSq.
    virtual void Update(u32) {
        nw4r::math::VEC3 delta = *(const nw4r::math::VEC3*)&src - *(const nw4r::math::VEC3*)pos;
        f32 dist2 = ((const ml::CVec3*)&delta)->lenSq();
        if (flag != 0) {
            if (dist2 >= f5c) {
                return;
            }
        } else {
            flag = 1;
        }
            f5c = dist2;
            *(CColiBoxW*)bbMin = *(const CColiBoxW*)&pos;
    }

    f32 bbMin[3];                  // +0x38 box saved from pos
    f32 bbMax[3];                  // +0x44 box saved from field_0x18
    CColiSrcVec src;               // +0x50 query source position (copied as words)
    f32 f5c;                       // +0x5C squared distance at the last record
    u8 flag;                       // +0x60 set once the first box is recorded
};

CColiManCall sColiWalkState;



// Pair+trailing-word snapshot: same 12 bytes, but the leading u32[2] makes
// MWCC use its pipelined two-word copy expansion.
struct CColiPairCopy {
    u32 xy[2];
    u32 z;
};

// --- Explicit template specializations for CTTask<CTaskColiManager> ---
template<> CTTask<CTaskColiManager>::~CTTask() {}

// Reset the shared walk flag then invoke the base (CProcess) destructor path.
CTaskColiManager::~CTaskColiManager() {
    sEneColiProbe = 0;
}

// The list walkers use the real CTaskColiManager owner and CColiNode:
// mHead (+0x5C), next (+0x9C), prev (+0xA0), swept-distance (+0xA4) and
// status flags (+0xA8) are the fields these helpers touch.

// Append `node` to the back of the manager's list, conditioning it with
// SetMoveEnable first. If the node is already present it is left untouched.
// Newly-linked nodes have their forward link cleared and their swept-distance
// accumulator (+0xA4) reset to zero.
void CTaskColiManager::AppendNode(CColiNode* node) {
    node->SetMoveEnable(1);
    CColiNode* cur = mHead;
    if (cur != 0) {
        CColiNode* tail = cur;
        while (cur != 0) {
            if (node == cur) return; // already linked
            tail = cur;
            cur = cur->mpNext;
        }
        tail->mpNext = node;
        node->mpPrev = tail;
        node->mpNext = 0;
        node->mSweepMax = 0.0f;
    } else {
        mHead = node;
        node->mpNext = 0;
        node->mpPrev = 0;
        node->mSweepMax = 0.0f;
    }
}

// Remove `findNode` from the manager's list, relinking neighbours and
// fixing the head when the removed node was the head.
void CTaskColiManager::RemoveNode(CColiNode* findNode) {
    findNode->SetMoveEnable(0);
    // Declared at function top so the allocator colours prev/next before the
    // loop variable: retail keeps cur in r4 with prev/next sharing r3.
    CColiNode* prev;
    CColiNode* next;
    CColiNode* cur;
    // `head` stays loop-invariant (r0) for the final branch's comparison;
    // the middle branches re-read mHead because the relink stores may
    // alias it. `cur` is assigned after the pre-check like retail.
    CColiNode* head = mHead;
    if (head == 0) return;
    cur = head;
    while (cur != 0) {
        if (findNode == cur) {
            prev = cur->mpPrev;
            next = cur->mpNext;
            if (prev != 0) {
                prev->mpNext = next;
                if (next != 0) next->mpPrev = prev;
                if (mHead == findNode) mHead = prev;
                return;
            }
            if (next != 0) {
                next->mpPrev = 0;
                if (mHead == findNode) mHead = next;
                return;
            }
            if (head == findNode) mHead = 0;
            return;
        }
        cur = cur->mpNext;
    }
}

void CTaskColiManager::Init() {
    // Empty override - no initialization required.
}

void CTaskColiManager::Term() {
    // Empty override - no termination required.
}

// Walk the collision-node list every tick: condition the nodes (ColiNodeRefreshAxes),
// fold any node requesting a pass into mFlags bit 1, re-walk for post-pass
// cleanup (ColiNodeResortKeyed), then re-anchor at the front of the list.
void CTaskColiManager::Move() {
    CColiNode* node = mHead;
    mFlags &= ~0x2u;
    if (node != 0) {
        while (node != 0) {
            node->RefreshAxes();
            if (node->mFlags & 0x2000) {
                mFlags |= 0x2u;
            }
            node = node->mpNext;
        }
        node = mHead;
        while (node != 0) {
            node->ResortKeyed();
            node = node->mpNext;
        }
        CColiNode* front = mHead;
        CColiNode* p = mHead->mpPrev;
        while (p != 0) {
            front = p;
            p = p->mpPrev;
        }
        mHead = front;
    }
}

void CTaskColiManager::Draw() {
    // Empty override - no draw-time work required.
}

extern "C" int Coli_WalkQuery(CTaskColiManager* manager, CColiNode* owner, const VEC3* a,
                  u32 mask, int arg, int isFirst, f32 val) {
    // val survives every helper call in an FP saved register.
    const f32 v = val;

    // Both direction bits must be set in the owner's flags.
    u32 oflags = owner->mFlags;
    if (!(oflags & 4) || !(oflags & 2)) return 0;

    // Walk state arg: retail reuses the incoming isFirst register for the
    // pointer, so a non-first call passes the raw isFirst value through.
    CColiManCall* st = (CColiManCall*)(u32)isFirst;
    int init = 0;
    if (isFirst == 0) {
        // All walk-state accesses are volatile so MWCC keeps the whole
        // sequence in retail order: 1.0f seed load, flag clear, init mark,
        // 1e6 seed, x/y snapshot with y stored first, the zero literal
        // load wedged between the snapshot stores, then z.
        volatile CColiManCall* vs = &sColiWalkState;
        st = &sColiWalkState;
        f32 v5c;
        f32 v4c = 1.0f;
        vs->flag = 0;
        init = 1;
        v5c = *(const volatile f32*)&lbl_eu_8066AEC8;
        const volatile CColiSrcVec* av = (const volatile CColiSrcVec*)a;
        u32 hi;
        u32 lo = av->x;
        hi = av->y;
        vs->src.y = hi;
        f32 zero = 0.0f;
        vs->src.x = lo;
        u32 zv = av->z;
        vs->src.z = zv;
        vs->bbMax[2] = v4c;
        vs->f5c = v5c;
        vs->bbMin[0] = zero;
        vs->bbMin[1] = zero;
        vs->bbMin[2] = zero;
        vs->bbMax[0] = zero;
        vs->bbMax[1] = zero;
        manager->mAabbMin[0] = zero;
        manager->mAabbMin[1] = zero;
        manager->mAabbMin[2] = zero;
        manager->mAabbMax[0] = zero;
        manager->mAabbMax[1] = zero;
        manager->mAabbMax[2] = zero;
    }

    CColiObject seg;
    CColiAabb query;
    ColiInitPointRadius(&seg, a, v, st);
    int found = 0;
    query.SetRadius(a, v);

    // Forward pass along the next chain: nodes whose +0x18 bound is below
    // the query low bound are skipped.
    CColiNode* n = owner->mpNext;
    while (n != 0) {
        if (!(mask & n->mFilter)) {
            if (query.mMax.x >= n->mBox.mMin.x) {
                if ((int)owner->mLevel <= (int)n->mLevel &&
                    query.Overlaps(n) != 0 &&
                    n->ProcessSegmentPair(&seg, arg) != 0) {
                    found = 1;
                }
            }
        }
        n = n->mpNext;
    }

    // Reverse pass along the prev chain (ascending f_a4): once the query
    // high bound passes a node's +0xA4 key the walk can stop early.
    for (n = owner->mpPrev; n != 0; n = n->mpPrev) {
        if (!(mask & n->mFilter)) {
            if (query.mMin.x <= n->mBox.mMax.x) {
                if ((int)owner->mLevel <= (int)n->mLevel &&
                    query.Overlaps(n) != 0 &&
                    n->ProcessSegmentPair(&seg, arg) != 0) {
                    found = 1;
                }
            } else if (query.mMin.x > n->mSweepMax) {
                break;
            }
        }
    }

    if (init != 0) {
        if (found == 0) {
            return 0;
        }
        if (sColiWalkState.flag != 0) {
            // Word copies of the accumulated AABB via the pipelined
            // two-word struct-copy expansion (y stored before x, trailing z).
            *(CColiPairCopy*)&manager->mAabbMin[0] =
                *(const CColiPairCopy*)&sColiWalkState.bbMin[0];
            *(CColiPairCopy*)&manager->mAabbMax[0] =
                *(const CColiPairCopy*)&sColiWalkState.bbMax[0];
            return 1;
        }
        return 0;
    }
    return found;
}

// Walk/traverse helpers (C-linkage retail symbols in the sibling coli unit).

// Walk the segment query: reject degenerate (equal) vectors, otherwise run
// the segment build + node query and expand the result AABB.
extern "C" int ColiQuerySegment(CTaskColiManager* manager, const VEC3* a, const VEC3* b,
                   u32 filter, int isFirst) {
    // Materialized boolean: retail keeps the && chain result in a temp
    // (li r0,0 / li r0,1 / cmpwi r0,0) instead of short-circuiting straight
    // to the return.
    int eq = a->x == b->x && a->y == b->y && a->z == b->z;
    if (eq) return 0;

    // Walk state arg: retail reuses the incoming isFirst register (r7) for
    // the pointer, so a non-first call passes the raw isFirst value through.
    CColiManCall* st = (CColiManCall*)(u32)isFirst;
    int init = 0;
    if (isFirst == 0) {
        st = &sColiWalkState;
        st->flag = 0;
        // Local-pointer reads keep FPR coloring and load positions near
        // retail (plain const refs hoist to block start).
        f32 v92 = 1000000.0f;
        init = 1;
        f32 v76 = 1.0f;
        // Src snapshot: load x/y, store y (hi) before x (lo), then z.
        const CColiSrcVec* av = (const CColiSrcVec*)a;
        u32 lo = av->x;
        u32 hi = av->y;
        st->src.y = hi;
        f32 zero = 0.0f;
        st->src.x = lo;
        st->src.z = av->z;
        st->bbMax[2] = v76;
        st->f5c = v92;
        st->bbMin[0] = zero;
        st->bbMin[1] = zero;
        st->bbMin[2] = zero;
        st->bbMax[0] = zero;
        st->bbMax[1] = zero;
        manager->mAabbMin[0] = zero;
        manager->mAabbMin[1] = zero;
        manager->mAabbMin[2] = zero;
        manager->mAabbMax[0] = zero;
        manager->mAabbMax[1] = zero;
        manager->mAabbMax[2] = zero;
    }

    CColiObject seg;
    CColiAabb query;
    ColiInitSegment(&seg, a, b, st);
    int found = 0;
    query.SetMinMax(a, b);

    CColiNode* n = manager->mHead;
    while (n != 0) {
        if (!(filter & n->mFilter)) {
            if (query.Overlaps(n) != 0 &&
                n->ProcessSegmentSelect(&seg, 1) != 0) {
                found = 1;
            }
        }
        n = n->mpNext;
    }

    if (init != 0) {
        if (found == 0) return 0;
        if (sColiWalkState.flag == 0) return 0;
        // Word copies of the accumulated AABB: each 3-word group is a
        // pipelined pair (load x/y, store y/x) plus a trailing z word.
        const CColiSrcVec* smin =
            (const CColiSrcVec*)&sColiWalkState.bbMin[0];
        CColiSrcVec* dmin = (CColiSrcVec*)&manager->mAabbMin[0];
        u32 mlo = smin->x;
        u32 mhi = smin->y;
        dmin->y = mhi;
        dmin->x = mlo;
        dmin->z = smin->z;
        const CColiSrcVec* smax =
            (const CColiSrcVec*)&sColiWalkState.bbMax[0];
        CColiSrcVec* dmax = (CColiSrcVec*)&manager->mAabbMax[0];
        u32 xlo = smax->x;
        u32 xhi = smax->y;
        dmax->y = xhi;
        dmax->x = xlo;
        dmax->z = smax->z;
        return 1;
    }
    return found;
}

extern "C" int ColiWalkSegment(CTaskColiManager* manager, CColiNode* owner, const VEC3* a,
                  const VEC3* b, u32 mask, int arg, int isFirst) {
    // Distinct web for `b`: retail materializes it into a callee-saved
    // register at entry (it must survive the first helper call).
    const VEC3* bv;

    // Both direction bits must be set in the owner's flags.
    u32 oflags = owner->mFlags;
    if (!(oflags & 4) || !(oflags & 2)) return 0;

    // Walk state arg: retail reuses the incoming isFirst register for the
    // pointer, so a non-first call passes the raw isFirst value through.
    CColiManCall* st = (CColiManCall*)(u32)isFirst;
    int init = 0;
    if (isFirst == 0) {
        st = &sColiWalkState;
        // All walk-state accesses are volatile so MWCC keeps the whole
        // sequence in retail order (seed load, flag clear, init mark, f5c
        // seed, x/y snapshot with y stored first, z, zero-fill seed).
        volatile CColiManCall* vs = &sColiWalkState;
        f32 v76 = 1.0f;
        vs->flag = 0;
        init = 1;
        f32 v92 = 1000000.0f;
        const volatile CColiSrcVec* av = (const volatile CColiSrcVec*)a;
        u32 lo = av->x;
        u32 hi = av->y;
        vs->src.y = hi;
        vs->src.x = lo;
        u32 zv = av->z;
        vs->src.z = zv;
        f32 zero = 0.0f;
        vs->bbMax[2] = v76;
        vs->f5c = v92;
        vs->bbMin[0] = zero;
        vs->bbMin[1] = zero;
        vs->bbMin[2] = zero;
        vs->bbMax[0] = zero;
        vs->bbMax[1] = zero;
        manager->mAabbMin[0] = zero;
        manager->mAabbMin[1] = zero;
        manager->mAabbMin[2] = zero;
        manager->mAabbMax[0] = zero;
        manager->mAabbMax[1] = zero;
        manager->mAabbMax[2] = zero;
    }

    CColiObject seg;
    CColiAabb query;
    bv = b;
    ColiInitSegment(&seg, a, bv, st);
    int found = 0;
    query.SetMinMax(a, bv);

    // Forward pass along the next chain: nodes whose +0x18 bound is below
    // the query low bound are skipped.
    CColiNode* n = owner->mpNext;
    while (n != 0) {
        // Nested ifs keep each test's loads at its retail position (the
        // level lhz must stay below the bound fcmpo).
        if (!(mask & n->mFilter)) {
            if (query.mMax.x >= n->mBox.mMin.x) {
                if ((s16)owner->mLevel <= (s16)n->mLevel &&
                    query.Overlaps(n) != 0 &&
                    n->ProcessSegmentSelect(&seg, arg) != 0) {
                    found = 1;
                }
            }
        }
        n = n->mpNext;
    }

    // Reverse pass along the prev chain (ascending f_a4): once the query
    // high bound passes a node's +0xA4 key the walk can stop early.
    for (n = owner->mpPrev; n != 0; n = n->mpPrev) {
        if (!(mask & n->mFilter)) {
            if (query.mMin.x <= n->mBox.mMax.x) {
                if ((int)owner->mLevel <= (int)n->mLevel &&
                    query.Overlaps(n) != 0 &&
                    n->ProcessSegmentSelect(&seg, arg) != 0) {
                    found = 1;
                }
            } else if (query.mMin.x > n->mSweepMax) {
                break;
            }
        }
    }

    if (!init) return found;
    if (found == 0) return 0;
    if (sColiWalkState.flag == 0) return 0;
    // Word copies of the accumulated AABB: pipelined pairs (load x/y, store
    // y/x) plus a trailing z word.
    {
        const CColiSrcVec* smin =
            (const CColiSrcVec*)&sColiWalkState.bbMin[0];
        CColiSrcVec* dmin = (CColiSrcVec*)&manager->mAabbMin[0];
        u32 mlo = smin->x;
        u32 mhi = smin->y;
        dmin->y = mhi;
        dmin->x = mlo;
        dmin->z = smin->z;
    }
    {
        const CColiSrcVec* smax =
            (const CColiSrcVec*)&sColiWalkState.bbMax[0];
        CColiSrcVec* dmax = (CColiSrcVec*)&manager->mAabbMax[0];
        u32 xlo = smax->x;
        u32 xhi = smax->y;
        dmax->y = xhi;
        dmax->x = xlo;
        dmax->z = smax->z;
    }
    return 1;
}

// Sweep a query segment over the node list: walk forward from owner->mpNext
// while the segment start is past each node's max bound, then backward from
// owner->mpPrev while the segment end is before each node's min bound. A node
// that survives the filter/bounds/level checks and both query tests wins.
extern "C" int Coli_SweepSegNodes(u32 unused, CColiNode* owner, const VEC3* point,
                  u32 mask, u32 flag) {
    if (!(owner->mFlags & 4) || !(owner->mFlags & 2)) return 0;

    CColiObject big;
    CColiAabb query;

    ColiInitPointSpec(&big, point, 0);
    query.SetPoint(point);

    for (CColiNode* n = owner->mpNext; n != 0; n = n->mpNext) {
        if (mask & n->mFilter) continue;
        // Only nodes whose max bound is at/below the segment start qualify.
        if (query.mMax.x >= n->mBox.mMin.x) {
            if ((int)owner->mLevel > (int)n->mLevel) continue;
            if (query.Overlaps(n) == 0) continue;
            if (n->QueryNodePoint(&big, flag) == 0) continue;
            return 1;
        }
    }

    for (CColiNode* n = owner->mpPrev; n != 0; n = n->mpPrev) {
        if (mask & n->mFilter) continue;
        if (query.mMin.x <= n->mBox.mMax.x) {
            if ((int)owner->mLevel > (int)n->mLevel) continue;
            if (query.Overlaps(n) == 0) continue;
            if (n->QueryNodePoint(&big, flag) == 0) continue;
            return 1;
        }
        // Sweep stop: past the node's tail, abandon the search (falls out of
        // the loop to the shared return 0, like retail).
        if (query.mMin.x > n->mSweepMax) break;
    }
    return 0;
}


// Coli_WalkReport: gate on the owner's walk-enable flag, reject degenerate
// (equal) vectors, then run the shared segment query over the node list and
// report the accumulated AABB through out1 (min) / out2 (max).
// ---------------------------------------------------------------------------
extern "C" int Coli_WalkReport(CTaskColiManager* manager, VEC3* out1, VEC3* out2,
                  const VEC3* a, const VEC3* b) {
    // Single-exit shape: every zero path breaks to one shared return block
    // (retail merges all li r3,0 sites), success falls out of the block.
    // Nested guards with one shared zero exit (retail's single li r3,0).
    if (manager->mFlags & 2) {
        // Materialized boolean:
        // (li r0,0 / li r0,1 / cmpwi r0,0) instead of short-circuiting.
        int eq = a->x == b->x && a->y == b->y && a->z == b->z;
        if (eq) return 0;

        CColiObject seg;
        CColiAabb query;
    // Each sdata2 literal is loaded once into a local (retail hoists
    // f2/f1/f0) and reused; the src snapshot is written field-by-field
    // interleaved with the literal loads like retail's schedule.
    // Declarations precede their (scheduled) assignments so MWCC colors
    // tail/big/zero -> f0/f1/f2 and sx/st -> r7/r8 like retail.
    f32 tail;
    f32 big;
    f32 zero;
    u32 sx;
    CColiManCall* st = &sColiWalkState;
        st->flag = 0;
        zero = 0.0f;
        big = 1.0f;
        sx = ((const CColiSrcVec*)a)->x;
        st->src.y = ((const CColiSrcVec*)a)->y;
        tail = 1000000.0f;
        st->src.x = sx;
        st->src.z = ((const CColiSrcVec*)a)->z;
        st->bbMin[0] = zero;
        st->bbMin[1] = zero;
        st->bbMin[2] = zero;
        st->bbMax[0] = zero;
        st->bbMax[1] = zero;
        st->bbMax[2] = big;
        st->f5c = tail;
    ColiInitSegment(&seg, a, b, st);
    query.SetMinMax(a, b);

    for (CColiNode* n = manager->mHead; n != 0; n = n->mpNext) {
        if (n->mFlags & 0x2000) {
            if (query.Overlaps(n) != 0) {
                n->ProcessSegmentSelect(&seg, 1);
            }
        }
    }

    if (sColiWalkState.flag != 0) {
        // Word-wise POD copies via the pair+word snapshot type: the
        // {u32[2], u32} layout makes MWCC emit its pipelined 12-byte
        // copy (load-pair / store-pair / trailing word), like retail.
        *(CColiPairCopy*)out1 = *(const CColiPairCopy*)&sColiWalkState.bbMin[0];
        *(CColiPairCopy*)out2 = *(const CColiPairCopy*)&sColiWalkState.bbMax[0];
        return 1;
    }
    }
    return 0;
}

CTaskColiManager* CTaskColiManager::create(CProcess* parent, CScn* scene, CView* view) {
    CTaskColiManager* obj = new (CWorkThreadSystem::getWorkMem()) CTaskColiManager(scene, view);
    obj->Regist(parent, false);
    return obj;
}

template<> void CTTask<CTaskColiManager>::Move() {
    if (mMoveFunc) {
        (static_cast<CTaskColiManager*>(this)->*mMoveFunc)();
    }
}

template<> void CTTask<CTaskColiManager>::Draw() {
    if (mDrawFunc) {
        (static_cast<CTaskColiManager*>(this)->*mDrawFunc)();
    }
}

// The shared collision walk object. Its static initializer
// (__sinit_\CTaskColiManager_cpp) runs the inline CColiManCall ctor: the
// CColiProc base ctor, then the own vptr. The task, walk-object and RTTI
// tables (.data 0x8056F468.., .sdata 0x80663AB0.., .rodata type names) are
// compiler-emitted from the two classes.

// .sbss 0x80665958..0x80665960: task singleton; the _pad object reproduces
// the retail 8-byte slot.
CTaskColiManager* sEneColiProbe;
u8 lbl_eu_80665958_pad[4];
