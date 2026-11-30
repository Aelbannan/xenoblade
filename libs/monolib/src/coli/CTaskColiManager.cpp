// CTaskColiManager: the collision task manager TU (retail text
// 0x804B8C7C..0x804B9B24, split off code_804B2FF0). Retail evidence for the
// TU boundary: its .sdata2 pool (0x8066AEC0: 0, 1, 1e6) duplicates values of
// the code_804B2FF0 pool, which MWCC's TU-wide literal dedup rules out inside
// one TU; its extabindex run starts at __dt__26CTTask<16CTaskColiManager>Fv;
// it alone references the .bss walk state, the task vtables/RTTI (.data
// 0x8056F468.., .sdata 0x80663AB0.., .rodata type names) and sEneColiProbe.
// See docs/design/float_pool.md §4.3.

// Suppress MWCC auto-vtable/typeinfo emissions: retail ships no standard RTTI
// for this class (monolib type descriptors are hand-built below, CDesktop
// novtable pattern).
class __declspec(novtable) CTaskColiManager;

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
extern "C" int ColiQueryNodePoint(const void*, const void*, const void*);
extern "C" void ColiInitPointRadius(void*, const Vec*, void*, f32);
extern "C" void ColiMakeAabbRadius(void*, const Vec*, f32);
extern "C" int ColiProcessSegmentPair(const CColiQueryNode*, const void*, int);
// CProcess is abstract (pure virtuals), so the base ctor is invoked via its
// pre-mangled retail symbol like the sibling sinit helpers do.
extern "C" void __ct__8CProcessFv(CProcess* self);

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

// CRTP task base -- canonical monolib template (declared-only members so the
// explicit out-of-line specializations below emit the retail Move/Draw/dtor
// symbols). The full class definition lives here (single-TU scope) because
// CTaskColiManager's full layout is only needed in this TU.
class CTaskColiManager : public CTTask<CTaskColiManager> {
public:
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
};


// Shared walk state (sColiWalkState): accumulated AABB (bbMin +0x38,
// bbMax +0x44), the queried source segment (+0x50), a scalar at +0x5C and
// a flag at +0x60.
// 3-word raw snapshot (u32 members force lwz/stw word copies like retail).
struct CColiSrcVec {
    u32 x, y, z;
};

// Pair+trailing-word snapshot: same 12 bytes, but the leading u32[2] makes
// MWCC use its pipelined two-word copy expansion.
struct CColiPairCopy {
    u32 xy[2];
    u32 z;
};

struct CColiWalkState {
    char pad0[0x38];
    f32 bbMin[3];  //0x38
    f32 bbMax[3];  //0x44
    CColiSrcVec src; //0x50
    f32 f5c;       //0x5C
    u8 flag;       //0x60
};

// Retail .bss object sColiWalkState spans 0x68 bytes: the walk state plus a
// 4-byte retail tail pad. Defined (zero-initialised) in the dissolved block
// at the bottom of this TU so the object owns its retail .bss slice.
struct CColiWalkStateObj : CColiWalkState {
    u8 tail[4]; //0x64..0x67 retail padding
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

// Append `node` to the back of the list owned by `self`, conditioning it with
// ColiSetMoveEnableFlag first. If the node is already present it is left untouched.
// Newly-linked nodes have their forward link cleared and their swept-distance
// accumulator (+0xA4) reset to zero.
extern "C" void ColiListAppend(CTaskColiManager* self, CColiQueryNode* node) {
    ColiSetMoveEnableFlag(node, 1);
    CColiQueryNode* cur = self->mHead;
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
        self->mHead = node;
        node->next = 0;
        node->prev = 0;
        node->f_a4 = 0.0f;
    }
}

// Remove `findNode` from the list owned by `self`, relinking neighbours and
// fixing the head when the removed node was the head. Goto-shaped to match
// the retail control flow: pre-check on the head value, entry jump to the
// tail condition, and the found path falling out to the common epilogue.
extern "C" void Coli_ListRemoveNode(CTaskColiManager* self, CColiQueryNode* findNode) {
    ColiSetMoveEnableFlag(findNode, 0);
    // Declared at function top so the allocator colours prev/next before the
    // loop variable: retail keeps cur in r4 with prev/next sharing r3.
    CColiQueryNode* prev;
    CColiQueryNode* next;
    CColiQueryNode* cur;
    // `head` stays loop-invariant (r0) for the final branch's comparison;
    // the middle branches re-read self->head because the relink stores may
    // alias it. `cur` is assigned after the pre-check like retail.
    CColiQueryNode* head = self->mHead;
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
            if (self->mHead == findNode) self->mHead = prev;
            goto done;
        }
        if (next != 0) {
            next->prev = 0;
            if (self->mHead == findNode) self->mHead = next;
            goto done;
        }
        if (head == findNode) self->mHead = 0;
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

extern "C" int Coli_WalkQuery(CTaskColiManager* self, CColiQueryNode* owner, const Vec* a,
                  u32 mask, int arg, int isFirst, f32 val) {
    // val survives every helper call in an FP saved register.
    const f32 v = val;

    // Both direction bits must be set in the owner's flags.
    u32 oflags = owner->flags;
    if (!(oflags & 4) || !(oflags & 2)) return 0;

    // Walk state arg: retail reuses the incoming isFirst register for the
    // pointer, so a non-first call passes the raw isFirst value through.
    CColiWalkState* st = (CColiWalkState*)(u32)isFirst;
    int init = 0;
    if (isFirst == 0) {
        // All walk-state accesses are volatile so MWCC keeps the whole
        // sequence in retail order: 1.0f seed load, flag clear, init mark,
        // 1e6 seed, x/y snapshot with y stored first, the zero literal
        // load wedged between the snapshot stores, then z.
        volatile CColiWalkState* vs = &sColiWalkState;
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
        self->mAabbMin[0] = zero;
        self->mAabbMin[1] = zero;
        self->mAabbMin[2] = zero;
        self->mAabbMax[0] = zero;
        self->mAabbMax[1] = zero;
        self->mAabbMax[2] = zero;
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
            *(CColiPairCopy*)&self->mAabbMin[0] =
                *(const CColiPairCopy*)&sColiWalkState.bbMin[0];
            *(CColiPairCopy*)&self->mAabbMax[0] =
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
extern "C" int ColiQuerySegment(CTaskColiManager* self, const Vec* a, const Vec* b,
                   u32 filter, int isFirst) {
    // Materialized boolean: retail keeps the && chain result in a temp
    // (li r0,0 / li r0,1 / cmpwi r0,0) instead of short-circuiting straight
    // to the return.
    int eq = a->x == b->x && a->y == b->y && a->z == b->z;
    if (eq) return 0;

    // Walk state arg: retail reuses the incoming isFirst register (r7) for
    // the pointer, so a non-first call passes the raw isFirst value through.
    CColiWalkState* st = (CColiWalkState*)(u32)isFirst;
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
        self->mAabbMin[0] = zero;
        self->mAabbMin[1] = zero;
        self->mAabbMin[2] = zero;
        self->mAabbMax[0] = zero;
        self->mAabbMax[1] = zero;
        self->mAabbMax[2] = zero;
    }

    char seg[0x318];
    char query[0x18];
    ColiInitSegment(seg, a, b, st);
    int found = 0;
    ColiMakeAabbMinMax(query, a, b);

    CColiQueryNode* n = self->mHead;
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
        CColiSrcVec* dmin = (CColiSrcVec*)&self->mAabbMin[0];
        u32 mlo = smin->x;
        u32 mhi = smin->y;
        dmin->y = mhi;
        dmin->x = mlo;
        dmin->z = smin->z;
        const CColiSrcVec* smax =
            (const CColiSrcVec*)&sColiWalkState.bbMax[0];
        CColiSrcVec* dmax = (CColiSrcVec*)&self->mAabbMax[0];
        u32 xlo = smax->x;
        u32 xhi = smax->y;
        dmax->y = xhi;
        dmax->x = xlo;
        dmax->z = smax->z;
        return 1;
    }
    return found;
}

extern "C" int ColiWalkSegment(CTaskColiManager* self, CColiQueryNode* owner, const Vec* a,
                  const Vec* b, u32 mask, int arg, int isFirst) {
    // Distinct web for `b`: retail materializes it into a callee-saved
    // register at entry (it must survive the first helper call).
    const Vec* bv;

    // Both direction bits must be set in the owner's flags.
    u32 oflags = owner->flags;
    if (!(oflags & 4) || !(oflags & 2)) return 0;

    // Walk state arg: retail reuses the incoming isFirst register for the
    // pointer, so a non-first call passes the raw isFirst value through.
    CColiWalkState* st = (CColiWalkState*)(u32)isFirst;
    int init = 0;
    if (isFirst == 0) {
        st = &sColiWalkState;
        // All walk-state accesses are volatile so MWCC keeps the whole
        // sequence in retail order (seed load, flag clear, init mark, f5c
        // seed, x/y snapshot with y stored first, z, zero-fill seed).
        volatile CColiWalkState* vs = &sColiWalkState;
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
        self->mAabbMin[0] = zero;
        self->mAabbMin[1] = zero;
        self->mAabbMin[2] = zero;
        self->mAabbMax[0] = zero;
        self->mAabbMax[1] = zero;
        self->mAabbMax[2] = zero;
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
        CColiSrcVec* dmin = (CColiSrcVec*)&self->mAabbMin[0];
        u32 mlo = smin->x;
        u32 mhi = smin->y;
        dmin->y = mhi;
        dmin->x = mlo;
        dmin->z = smin->z;
    }
    {
        const CColiSrcVec* smax =
            (const CColiSrcVec*)&sColiWalkState.bbMax[0];
        CColiSrcVec* dmax = (CColiSrcVec*)&self->mAabbMax[0];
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

// Sweep a query segment over the node list: walk forward from self->next
// while the segment start is past each node's max bound, then backward from
// self->prev while the segment end is before each node's min bound. A node
// that survives the filter/bounds/level checks and both query tests wins.
extern "C" int Coli_SweepSegNodes(u32 unused, CColiQueryNode* self, const CColiSeg* src,
                  u32 mask, void* arg) {
    if (!(self->flags & 4) || !(self->flags & 2)) return 0;

    u8 big[0x320];
    Vec query[2];

    ColiInitPointSpec(big, src, 0);
    ColiCopyPointPair(query, src);

    for (CColiQueryNode* n = self->next; n != 0; n = n->next) {
        if (mask & n->filter) continue;
        // Only nodes whose max bound is at/below the segment start qualify.
        if (query[0].x >= n->maxX) {
            if ((int)self->level > (int)n->level) continue;
            if (ColiTestAabbContains((const void*)query, n) == 0) continue;
            if (ColiQueryNodePoint(n, big, arg) == 0) continue;
            return 1;
        }
    }

    for (CColiQueryNode* n = self->prev; n != 0; n = n->prev) {
        if (mask & n->filter) continue;
        if (query[1].x <= n->minX) {
            if ((int)self->level > (int)n->level) continue;
            if (ColiTestAabbContains((const void*)query, n) == 0) continue;
            if (ColiQueryNodePoint(n, big, arg) == 0) continue;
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
extern "C" int Coli_WalkReport(CTaskColiManager* self, Vec* out1, Vec* out2,
                  Vec* a, Vec* b) {
    // Single-exit shape: every zero path breaks to one shared return block
    // (retail merges all li r3,0 sites), success falls out of the block.
    // Nested guards with one shared zero exit (retail's single li r3,0).
    if (self->mFlags & 2) {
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
    CColiWalkState* st = &sColiWalkState;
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

    for (CColiQueryNode* n = self->mHead; n != 0; n = n->next) {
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
// Raw first-0x80 mirror of the object the retail create() initialises: the
// vtable slot at 0x10, two null member-function-pointer slots (0x3C..0x50)
// filled from __ptmf_null, the caller args at 0x54/0x58, and the remaining
// state fields. The real class has compiler-managed virtuals, so the init
// stores go through this POD.
struct CTaskColiManagerInit {
    char pad0[0x10];
    u32 vtable;      //0x10
    char pad1[0x28]; //0x14
    u32 ptmf[6];     //0x3C
    u32 field_0x54;  //0x54
    u32 field_0x58;  //0x58
    u32 field_0x5C;  //0x5C
    f32 f_0x60[6];   //0x60
    u32 field_0x78;  //0x78
    u32 field_0x7C;  //0x7C
}; //0x80

extern u8 __ptmf_null[12];
extern u32 lbl_eu_8056F4B0[9];
extern u32 lbl_eu_8056F468[9];

extern "C" CTaskColiManager* create__16CTaskColiManagerFv(CProcess* parent,
                                                          void* a, void* b) {
    void* mem =
        mtl::MemManager::allocate(0x80, CWorkThreadSystem::getWorkMem());
    CTaskColiManager* obj = (CTaskColiManager*)mem;
    if (mem != 0) {
        __ct__8CProcessFv((CProcess*)mem);
        CTaskColiManagerInit* init = (CTaskColiManagerInit*)mem;
        // CTTask ctor body (inlined):
        // then the CTaskColiManager vtable. Each null-ptmf member is filled
        // by a 3-word copy from __ptmf_null; retail keeps one materialised
        // base pointer across both copies.
        init->vtable = (u32)lbl_eu_8056F4B0;
        {
            // Shared base pointer: retail materialises __ptmf_null once and
            // keeps it live across both member-func copies.
            const u32* src = (const u32*)__ptmf_null;
            u32 tmp[2];
            tmp[0] = src[0];
            tmp[1] = src[1];
            init->ptmf[0] = tmp[0];
            init->ptmf[1] = tmp[1];
            init->ptmf[2] = src[2];
            tmp[0] = src[0];
            tmp[1] = src[1];
            init->ptmf[3] = tmp[0];
            init->ptmf[4] = tmp[1];
            init->ptmf[5] = src[2];
        }
        init->vtable = (u32)lbl_eu_8056F468;
        init->field_0x54 = (u32)a;
        init->field_0x58 = (u32)b;
        init->field_0x5C = 0;
        init->field_0x78 = 0;
        init->field_0x7C = (u32)mtl::MemManager::getHandleMEM1();
        f32 z = 0.0f;
        init->f_0x60[0] = z;
        init->f_0x60[1] = z;
        init->f_0x60[2] = z;
        init->f_0x60[3] = z;
        init->f_0x60[4] = z;
        init->f_0x60[5] = z;
        sEneColiProbe = (ColiProbeObj*)mem;
    }
    ((CProcess*)obj)->Regist(parent, false);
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

// Static initializer (.ctors) for the shared collision walk object at
// sColiWalkState: run the CColiProc base constructor, then point its default
// target data at the alternate table sColiTargetTable.
struct CColiProcLocal {
    void* field_0x0; //0x0
    u32 field_0x4;   //0x4
};

extern "C" void sinit_804B598C() {
    // Placement-construct CColiProc over the walk-state object's storage,
    // then point its default target data at the alternate table. The address
    // is taken twice, so MWCC keeps only the HA half in r31 and folds the LO
    // half into each use (call arg / store displacement) like retail.
    __ct__9CColiProcFv((CColiProcLocal*)&sColiWalkState);
    ((CColiProcLocal*)&sColiWalkState)->field_0x0 = &sColiTargetTable;
}

// ===== Dissolved retail data (novtable TU) =====
// .rodata 0x80524428 size 0x40 (type-name strings), .data 0x8056F468 size
// 0xA0, .sdata 0x80663AB0 size 0x18, .bss 0x8065D138 size 0x68, .sbss
// 0x80665958 size 0x8. Emitted as extern "C"-named arrays with per-object
// alignment (CDesktop pattern).

// Forward decls for the dissolved blocks (definitions below, retail order).
extern u32 __RTTI__16CTaskColiManager[2];
extern u32 lbl_eu_80663AB8[2];
extern u32 __RTTI__12CColiManCall[2];
extern u32 lbl_eu_8056F48C[9];
extern u32 lbl_eu_8056F4D4[7];
extern u32 lbl_eu_8056F4FC[3];
// Own task vtable slots (defined in this TU under their retail mangled
// member spellings).
extern "C" void __dt__16CTaskColiManagerFv();
extern "C" void Init__16CTaskColiManagerFv();
extern "C" void Term__16CTaskColiManagerFv();
extern "C" void Move__16CTaskColiManagerFv();
extern "C" void Draw__16CTaskColiManagerFv();
extern "C" void Reset__14CChildListNodeFv(CChildListNode* self);
extern "C" void Tail__8CProcessFv(CProcess* self);
extern "C" void gateMoverMove();
// The retail CTask<CTaskColiManager> vtable slots spell the template
// specialization members with <> in the mangled names - not legal C++
// identifiers. Legal stand-ins; the §17.6 UNIT_RULES retarget those three
// slots (tools/postprocess_reloc_names.py "code_804B2FF0.o").
extern "C" void cttask_ctm_dtor();
extern "C" void cttask_ctm_move();
extern "C" void cttask_ctm_draw();
// Shared monolib RTTI hierarchy objects (other TUs / monolibdata splits).
extern u8 __RTTI__15CDoubleListNode[];
extern u8 __RTTI__14CChildListNode[];
extern u8 __RTTI__8CProcess[];
extern u8 __RTTI__9CColiProc[];

// .sdata 0x80663AB0..0x80663AC8: monolib type descriptors
// {name string, hierarchy table}.
extern __attribute__((aligned(8))) u32 __RTTI__16CTaskColiManager[2] = {
    (u32)&"CTaskColiManager"[0], (u32)&lbl_eu_8056F48C,
};
extern __attribute__((aligned(8))) u32 lbl_eu_80663AB8[2] = {
    (u32)&"CTTask<CTaskColiManager>"[0], (u32)&lbl_eu_8056F4D4,
};
extern __attribute__((aligned(8))) u32 __RTTI__12CColiManCall[2] = {
    (u32)&"CColiManCall\0\0\0"[0], (u32)&lbl_eu_8056F4FC,
};

// .data 0x8056F468..0x8056F508: task vtables and monolib RTTI hierarchy
// tables.
u32 lbl_eu_8056F468[9] = {
    (u32)&__RTTI__16CTaskColiManager, 0,
    (u32)&__dt__16CTaskColiManagerFv, (u32)&Reset__14CChildListNodeFv,
    (u32)&Init__16CTaskColiManagerFv, (u32)&Term__16CTaskColiManagerFv,
    (u32)&Move__16CTaskColiManagerFv, (u32)&Draw__16CTaskColiManagerFv,
    (u32)&Tail__8CProcessFv,
};
u32 lbl_eu_8056F48C[9] = {
    (u32)&__RTTI__15CDoubleListNode, 0, (u32)&__RTTI__14CChildListNode, 0,
    (u32)&__RTTI__8CProcess, 0, (u32)&lbl_eu_80663AB8, 0, 0,
};
u32 lbl_eu_8056F4B0[9] = {
    (u32)&lbl_eu_80663AB8, 0,
    (u32)&cttask_ctm_dtor, (u32)&Reset__14CChildListNodeFv,
    0, 0,
    (u32)&cttask_ctm_move, (u32)&cttask_ctm_draw,
    (u32)&Tail__8CProcessFv,
};
u32 lbl_eu_8056F4D4[7] = {
    (u32)&__RTTI__15CDoubleListNode, 0, (u32)&__RTTI__14CChildListNode, 0,
    (u32)&__RTTI__8CProcess, 0, 0,
};
u32 sColiTargetTable[3] = {
    (u32)&__RTTI__12CColiManCall, 0, (u32)&gateMoverMove,
};
u32 lbl_eu_8056F4FC[3] = {
    (u32)&__RTTI__9CColiProc, 0, 0,
};

// .bss 0x8065D138..0x8065D1A0: shared collision walk state (+ tail pad).
CColiWalkStateObj sColiWalkState;

// .sbss 0x80665958..0x80665960: task singleton; the _pad object reproduces
// the retail 8-byte slot.
ColiProbeObj* sEneColiProbe;
u8 lbl_eu_80665958_pad[4];
