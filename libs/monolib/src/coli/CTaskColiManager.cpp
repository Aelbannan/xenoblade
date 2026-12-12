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
#include <monolib/coli/CColiProc.hpp>
#include "monolib/coli/code_804B2FF0.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <revolution/MTX.h>

// Segment-query helpers imported from the sibling coli unit (stubs there).
extern "C" void ColiInitPointSpec(void*, const void*, int);
extern "C" void ColiCopyPointPair(void*, const void*);
extern "C" int ColiQueryNodePoint(const void*, const void*, u32);
extern "C" void ColiInitPointRadius(void*, const Vec*, void*, f32);
extern "C" void ColiMakeAabbRadius(void*, const Vec*, f32);
extern "C" int ColiProcessSegmentPair(const CColiQueryNode*, const void*, int);

// Shared per-sector query structures used by the walk funcs below.
// Node in a spatially-split list: an x-sweep bound pair at +0xC/+0x18, a
// forward link at +0x9C, a backward link at +0xA0, a scalar at +0xA4,
// status flags at +0xA8, a 32-bit filter mask at +0xAC and a level index
// at +0xB2.
struct CColiQueryNode {
    char padA[0xC];        //0x0
    f32 minX;              //0xC
    char padB[0x8];        //0x10
    f32 maxX;              //0x18
    char padC[0x80];       //0x1C
    CColiQueryNode* next;  //0x9C
    CColiQueryNode* prev;  //0xA0
    f32 f_a4;              //0xA4
    u32 flags;             //0xA8
    u32 filter;            //0xAC
    u16 field_0xB0;        //0xB0
    u16 level;             //0xB2
};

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
    virtual void Update() {
        nw4r::math::VEC3 delta = *(const nw4r::math::VEC3*)&src - pos;
        f32 dist2 = nw4r::math::VEC3LenSq(&delta);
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

// CRTP task base -- canonical monolib template (declared-only members so the
// explicit out-of-line specializations below emit the retail Move/Draw/dtor
// symbols). The full class definition lives here (single-TU scope) because
// CTaskColiManager's full layout is only needed in this TU.
class CTaskColiManager : public CTTask<CTaskColiManager> {
public:
    // Inlined into create(): the scene/model arguments, an empty node list and
    // AABB, the MEM1 heap handle, then the shared probe pointer.
    CTaskColiManager(void* scene, void* model)
        : mpScene(scene), mpModel(model), mHead(0), mFlags(0),
          mHeap(mtl::MemManager::getHandleMEM1()) {
        f32 z = 0.0f;
        mAabbMin[0] = z;
        mAabbMin[1] = z;
        mAabbMin[2] = z;
        mAabbMax[0] = z;
        mAabbMax[1] = z;
        mAabbMax[2] = z;
        sEneColiProbe = (ColiProbeObj*)this;
    }

    // Overrides from CProcess (pure virtual)
    void Init() override;
    void Term() override;
    void Move() override;
    void Draw() override;

    virtual ~CTaskColiManager();

    // name-guess: create() stores the scene/model arguments at 0x54/0x58,
    // zeroes the six-word AABB at 0x60..0x6F, then clears the walk flag.
    void* mpScene;              //0x54
    void* mpModel;              //0x58
    CColiQueryNode* mHead;      //0x5C
    f32 mAabbMin[3];            //0x60
    f32 mAabbMax[3];            //0x6C
    u32 mFlags;                 //0x78
    u32 mHeap;                  //0x7C MEM1 heap handle
};


// Pair+trailing-word snapshot: same 12 bytes, but the leading u32[2] makes
// MWCC use its pipelined two-word copy expansion.
struct CColiPairCopy {
    u32 xy[2];
    u32 z;
};

// Query scratch filled by ColiMakeAabbMinMax/ColiMakeAabbRadius: component-wise min x
// at +0x0 and max x at +0xC (trailing pad keeps the retail 0x18-byte slot).
struct CColiQuery {
    f32 lo;         //0x0 min x
    f32 pad0[2];    //0x4
    f32 hi;         //0xC max x
    char pad1[0x8]; //0x10
};

// --- Explicit template specializations for CTTask<CTaskColiManager> ---
template<> CTTask<CTaskColiManager>::~CTTask() {}

// Reset the shared walk flag then invoke the base (CProcess) destructor path.
CTaskColiManager::~CTaskColiManager() {
    sEneColiProbe = 0;
}

// The list walkers use the real CTaskColiManager owner and CColiQueryNode:
// mHead (+0x5C), next (+0x9C), prev (+0xA0), swept-distance (+0xA4) and
// status flags (+0xA8) are the fields these helpers touch.

// Append `node` to the back of the list owned by `manager`, conditioning it with
// ColiSetMoveEnableFlag first. If the node is already present it is left untouched.
// Newly-linked nodes have their forward link cleared and their swept-distance
// accumulator (+0xA4) reset to zero.
extern "C" void ColiListAppend(CTaskColiManager* manager, CColiQueryNode* node) {
    ColiSetMoveEnableFlag(node, 1);
    CColiQueryNode* cur = manager->mHead;
    if (cur != 0) {
        CColiQueryNode* tail = cur;
        while (cur != 0) {
            if (node == cur) return; // already linked
            tail = cur;
            cur = cur->next;
        }
        tail->next = node;
        node->prev = tail;
        node->next = 0;
        node->f_a4 = 0.0f;
    } else {
        manager->mHead = node;
        node->next = 0;
        node->prev = 0;
        node->f_a4 = 0.0f;
    }
}

// Remove `findNode` from the list owned by `manager`, relinking neighbours and
// fixing the head when the removed node was the head. Goto-shaped to match
// the retail control flow: pre-check on the head value, entry jump to the
// tail condition, and the found path falling out to the common epilogue.
extern "C" void Coli_ListRemoveNode(CTaskColiManager* manager, CColiQueryNode* findNode) {
    ColiSetMoveEnableFlag(findNode, 0);
    // Declared at function top so the allocator colours prev/next before the
    // loop variable: retail keeps cur in r4 with prev/next sharing r3.
    CColiQueryNode* prev;
    CColiQueryNode* next;
    CColiQueryNode* cur;
    // `head` stays loop-invariant (r0) for the final branch's comparison;
    // the middle branches re-read manager->head because the relink stores may
    // alias it. `cur` is assigned after the pre-check like retail.
    CColiQueryNode* head = manager->mHead;
    if (head == 0) goto done;
    cur = head;
    goto cond;
body:
    if (findNode == cur) {
        prev = cur->prev;
        next = cur->next;
        if (prev != 0) {
            prev->next = next;
            if (next != 0) next->prev = prev;
            if (manager->mHead == findNode) manager->mHead = prev;
            goto done;
        }
        if (next != 0) {
            next->prev = 0;
            if (manager->mHead == findNode) manager->mHead = next;
            goto done;
        }
        if (head == findNode) manager->mHead = 0;
        goto done;
    }
advance:
    cur = cur->next;
cond:
    if (cur != 0) goto body;
done:
    return;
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
    CColiQueryNode* node = mHead;
    mFlags &= ~0x2u;
    if (node != 0) {
        while (node != 0) {
            ColiNodeRefreshAxes(node);
            if (node->flags & 0x2000) {
                mFlags |= 0x2u;
            }
            node = node->next;
        }
        node = mHead;
        while (node != 0) {
            ColiNodeResortKeyed(node);
            node = node->next;
        }
        CColiQueryNode* front = mHead;
        CColiQueryNode* p = mHead->prev;
        while (p != 0) {
            front = p;
            p = p->prev;
        }
        mHead = front;
    }
}

void CTaskColiManager::Draw() {
    // Empty override - no draw-time work required.
}

extern "C" int Coli_WalkQuery(CTaskColiManager* manager, CColiQueryNode* owner, const Vec* a,
                  u32 mask, int arg, int isFirst, f32 val) {
    // val survives every helper call in an FP saved register.
    const f32 v = val;

    // Both direction bits must be set in the owner's flags.
    u32 oflags = owner->flags;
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

    char seg[0x318];
    CColiQuery query;
    ColiInitPointRadius(&seg, a, st, v);
    int found = 0;
    ColiMakeAabbRadius(&query, a, v);

    // Forward pass along the next chain: nodes whose +0x18 bound is below
    // the query low bound are skipped.
    CColiQueryNode* n = owner->next;
    while (n != 0) {
        if (!(mask & n->filter)) {
            if (query.lo >= n->maxX) {
                if ((int)owner->level <= (int)n->level &&
                    ColiTestAabbContains(&query, n) != 0 &&
                    ColiProcessSegmentPair(n, &seg, arg) != 0) {
                    found = 1;
                }
            }
        }
        n = n->next;
    }

    // Reverse pass along the prev chain (ascending f_a4): once the query
    // high bound passes a node's +0xA4 key the walk can stop early.
    for (n = owner->prev; n != 0; n = n->prev) {
        if (!(mask & n->filter)) {
            if (query.hi <= n->minX) {
                if ((int)owner->level <= (int)n->level &&
                    ColiTestAabbContains(&query, n) != 0 &&
                    ColiProcessSegmentPair(n, &seg, arg) != 0) {
                    found = 1;
                }
            } else if (query.hi > n->f_a4) {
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
extern "C" int ColiQuerySegment(CTaskColiManager* manager, const Vec* a, const Vec* b,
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

    char seg[0x318];
    char query[0x18];
    ColiInitSegment(seg, a, b, st);
    int found = 0;
    ColiMakeAabbMinMax(query, a, b);

    CColiQueryNode* n = manager->mHead;
    while (n != 0) {
        if (!(filter & n->filter)) {
            if (ColiTestAabbContains(query, n) != 0 &&
                ColiProcessSegmentSelect(n, seg, 1) != 0) {
                found = 1;
            }
        }
        n = n->next;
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

extern "C" int ColiWalkSegment(CTaskColiManager* manager, CColiQueryNode* owner, const Vec* a,
                  const Vec* b, u32 mask, int arg, int isFirst) {
    // Distinct web for `b`: retail materializes it into a callee-saved
    // register at entry (it must survive the first helper call).
    const Vec* bv;

    // Both direction bits must be set in the owner's flags.
    u32 oflags = owner->flags;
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

    char seg[0x318];
    CColiQuery query;
    bv = b;
    ColiInitSegment(&seg, a, bv, st);
    int found = 0;
    ColiMakeAabbMinMax(&query, a, bv);

    // Forward pass along the next chain: nodes whose +0x18 bound is below
    // the query low bound are skipped.
    CColiQueryNode* n = owner->next;
    while (n != 0) {
        // Nested ifs keep each test's loads at its retail position (the
        // level lhz must stay below the bound fcmpo).
        if (!(mask & n->filter)) {
            if (query.lo >= n->maxX) {
                if ((s16)owner->level <= (s16)n->level &&
                    ColiTestAabbContains(&query, n) != 0 &&
                    ColiProcessSegmentSelect(n, &seg, arg) != 0) {
                    found = 1;
                }
            }
        }
        n = n->next;
    }

    // Reverse pass along the prev chain (ascending f_a4): once the query
    // high bound passes a node's +0xA4 key the walk can stop early.
    for (n = owner->prev; n != 0; n = n->prev) {
        if (!(mask & n->filter)) {
            if (query.hi <= n->minX) {
                if ((int)owner->level <= (int)n->level &&
                    ColiTestAabbContains(&query, n) != 0 &&
                    ColiProcessSegmentSelect(n, &seg, arg) != 0) {
                    found = 1;
                }
            } else if (query.hi > n->f_a4) {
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

// Segment source (two endpoints) fed to the query builders.
struct CColiSeg {
    Vec a; //0x0
    Vec b; //0xC
};

// Sweep a query segment over the node list: walk forward from owner->next
// while the segment start is past each node's max bound, then backward from
// owner->prev while the segment end is before each node's min bound. A node
// that survives the filter/bounds/level checks and both query tests wins.
extern "C" int Coli_SweepSegNodes(u32 unused, CColiQueryNode* owner, const CColiSeg* src,
                  u32 mask, u32 flag) {
    if (!(owner->flags & 4) || !(owner->flags & 2)) return 0;

    u8 big[0x320];
    Vec query[2];

    ColiInitPointSpec(big, src, 0);
    ColiCopyPointPair(query, src);

    for (CColiQueryNode* n = owner->next; n != 0; n = n->next) {
        if (mask & n->filter) continue;
        // Only nodes whose max bound is at/below the segment start qualify.
        if (query[0].x >= n->maxX) {
            if ((int)owner->level > (int)n->level) continue;
            if (ColiTestAabbContains((const void*)query, n) == 0) continue;
            if (ColiQueryNodePoint(n, big, flag) == 0) continue;
            return 1;
        }
    }

    for (CColiQueryNode* n = owner->prev; n != 0; n = n->prev) {
        if (mask & n->filter) continue;
        if (query[1].x <= n->minX) {
            if ((int)owner->level > (int)n->level) continue;
            if (ColiTestAabbContains((const void*)query, n) == 0) continue;
            if (ColiQueryNodePoint(n, big, flag) == 0) continue;
            return 1;
        }
        // Sweep stop: past the node's tail, abandon the search (falls out of
        // the loop to the shared return 0, like retail).
        if (query[1].x > n->f_a4) break;
    }
    return 0;
}


// Coli_WalkReport: gate on the owner's walk-enable flag, reject degenerate
// (equal) vectors, then run the shared segment query over the node list and
// report the accumulated AABB through out1 (min) / out2 (max).
// ---------------------------------------------------------------------------
extern "C" int Coli_WalkReport(CTaskColiManager* manager, Vec* out1, Vec* out2,
                  Vec* a, Vec* b) {
    // Single-exit shape: every zero path breaks to one shared return block
    // (retail merges all li r3,0 sites), success falls out of the block.
    // Nested guards with one shared zero exit (retail's single li r3,0).
    if (manager->mFlags & 2) {
        // Materialized boolean:
        // (li r0,0 / li r0,1 / cmpwi r0,0) instead of short-circuiting.
        int eq = a->x == b->x && a->y == b->y && a->z == b->z;
        if (eq) return 0;

        char seg[0x310];
        char query[0x18];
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
    ColiInitSegment(seg, a, b, st);
    ColiMakeAabbMinMax(query, a, b);

    for (CColiQueryNode* n = manager->mHead; n != 0; n = n->next) {
        if (n->flags & 0x2000) {
            if (ColiTestAabbContains(query, n) != 0) {
                ColiProcessSegmentSelect(n, seg, 1);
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

// ---------------------------------------------------------------------------
// CTaskColiManager::create -- the retail symbol is Fv but the body reads three
// incoming registers (parent / a / b, per the CTaskGame call site: r3 = root
// proc, r4 = field_0x74, r5 = field_0x70). MWCC mangles a global function's
// name with its parameter list, so the exact retail symbol is emitted via
// extern "C" with the pre-mangled name (MWCC_CASES §1g Fv-with-hidden-
// params; the `bl` reloc name stays correct and the extra args pass normally).
// ---------------------------------------------------------------------------
extern "C" CTaskColiManager* create__16CTaskColiManagerFv(CProcess* parent,
                                                          void* a, void* b) {
    CTaskColiManager* obj =
        new (CWorkThreadSystem::getWorkMem()) CTaskColiManager(a, b);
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
ColiProbeObj* sEneColiProbe;
u8 lbl_eu_80665958_pad[4];
