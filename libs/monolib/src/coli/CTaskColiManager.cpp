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
        nw4r::math::VEC3 delta = *(const nw4r::math::VEC3*)mStart - *(const nw4r::math::VEC3*)pos;
        f32 distSq = ((const ml::CVec3*)&delta)->lenSq();
        if (mHit != 0) {
            if (distSq >= mDistSq) {
                return;
            }
        } else {
            mHit = 1;
        }
        mDistSq = distSq;
        mPos = pos;
        mNormal = field_0x18;
    }

    // name-guess: forget the recorded contact and measure from `start`. The three segment walkers and
    // walkQuery all open with this sequence.
    void Start(const ml::CVec3& start) {
        mHit = 0;
        mStart = start;
        mPos.set(0.0f, 0.0f, 0.0f);
        mNormal.set(0.0f, 0.0f, 1.0f);
        mDistSq = 1000000.0f;
    }

    ml::CVec3 mPos;                // +0x38 recorded contact position
    ml::CVec3 mNormal;             // +0x44 recorded contact normal
    ml::CVec3 mStart;              // +0x50 position the distance is measured from
    f32 mDistSq;                   // +0x5C squared distance of the recorded contact
    u8 mHit;                       // +0x60 set once a contact is recorded
};

CColiManCall sColiWalkState;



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

int CTaskColiManager::walkQuery(CColiNode* owner, const ml::CVec3* a,
                                u32 mask, int arg, CColiProc* proc, f32 val) {
    // val survives every helper call in an FP saved register.
    const f32 v = val;

    // Both direction bits must be set in the owner's flags.
    u32 oflags = owner->mFlags;
    if (!(oflags & 4) || !(oflags & 2)) return 0;

    // Caller-supplied collision callback; without one the walk seeds and
    // uses the shared walk state.
    CColiProc* st = proc;
    int init = 0;
    if (proc == 0) {
        sColiWalkState.Start(*a);
        st = &sColiWalkState;
        init = 1;
        mHitPos.set(0.0f, 0.0f, 0.0f);
        mHitNormal.set(0.0f, 0.0f, 0.0f);
    }

    CColiObject seg(*a, v, st);
    CColiAabb query;
    int found = 0;
    query.SetRadius(*a, v);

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
        if (found == 0) return 0;
        if (sColiWalkState.mHit != 0) {
            mHitPos = sColiWalkState.mPos;
            mHitNormal = sColiWalkState.mNormal;
            return 1;
        }
        return 0;
    }
    return found;
}

// Walk/traverse helpers (C-linkage retail symbols in the sibling coli unit).

// Walk the segment query: reject degenerate (equal) vectors, otherwise run
// the segment build + node query and expand the result AABB.
extern "C" int ColiQuerySegment(CTaskColiManager* manager, const ml::CVec3* a, const ml::CVec3* b,
                   u32 filter, CColiProc* proc) {
    // Materialized boolean: retail keeps the && chain result in a temp
    // (li r0,0 / li r0,1 / cmpwi r0,0) instead of short-circuiting straight
    // to the return.
    int eq = a->x == b->x && a->y == b->y && a->z == b->z;
    if (eq) return 0;

    // Caller-supplied collision callback; without one the walk seeds and
    // uses the shared walk state.
    CColiProc* st = proc;
    int init = 0;
    if (proc == 0) {
        sColiWalkState.Start(*a);
        st = &sColiWalkState;
        init = 1;
        manager->mHitPos.set(0.0f, 0.0f, 0.0f);
        manager->mHitNormal.set(0.0f, 0.0f, 0.0f);
    }

    CColiObject seg(*a, *b, st);
    CColiAabb query;
    int found = 0;
    query.SetMinMax(*a, *b);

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
        if (sColiWalkState.mHit != 0) {
            manager->mHitPos = sColiWalkState.mPos;
            manager->mHitNormal = sColiWalkState.mNormal;
            return 1;
        }
        return 0;
    }
    return found;
}

int CTaskColiManager::walkSegment(CColiNode* owner, const ml::CVec3* a,
                                  const ml::CVec3* b, u32 mask, int arg, CColiProc* proc) {
    // Distinct web for `b`: retail materializes it into a callee-saved
    // register at entry (it must survive the first helper call).
    const ml::CVec3* bv;

    // Both direction bits must be set in the owner's flags.
    u32 oflags = owner->mFlags;
    if (!(oflags & 4) || !(oflags & 2)) return 0;

    // Caller-supplied collision callback; without one the walk seeds and
    // uses the shared walk state.
    CColiProc* st = proc;
    int init = 0;
    if (proc == 0) {
        sColiWalkState.Start(*a);
        st = &sColiWalkState;
        init = 1;
        mHitPos.set(0.0f, 0.0f, 0.0f);
        mHitNormal.set(0.0f, 0.0f, 0.0f);
    }

    bv = b;
    CColiObject seg(*a, *bv, st);
    CColiAabb query;
    int found = 0;
    query.SetMinMax(*a, *bv);

    // Forward pass along the next chain: nodes whose +0x18 bound is below
    // the query low bound are skipped.
    CColiNode* n = owner->mpNext;
    while (n != 0) {
        // Nested ifs keep each test's loads at its retail position (the
        // level lhz must stay below the bound fcmpo).
        if (!(mask & n->mFilter)) {
            if (query.mMax.x >= n->mBox.mMin.x) {
                if ((int)owner->mLevel <= (int)n->mLevel &&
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

    if (init != 0) {
        if (found == 0) return 0;
        if (sColiWalkState.mHit != 0) {
            mHitPos = sColiWalkState.mPos;
            mHitNormal = sColiWalkState.mNormal;
            return 1;
        }
        return 0;
    }
    return found;
}

// Sweep a query segment over the node list: walk forward from owner->mpNext
// while the segment start is past each node's max bound, then backward from
// owner->mpPrev while the segment end is before each node's min bound. A node
// that survives the filter/bounds/level checks and both query tests wins.
int CTaskColiManager::sweepSegNodes(CColiNode* owner, const ml::CVec3* point,
                                    u32 mask, u32 flag) {
    if (!(owner->mFlags & 4) || !(owner->mFlags & 2)) return 0;

    CColiObject big(*point);
    CColiAabb query;

    query.SetPoint(*point);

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


// walkReport: gate on the owner's walk-enable flag, reject degenerate
// (equal) vectors, then run the shared segment query over the node list and
// report the accumulated AABB through out1 (min) / out2 (max).
// ---------------------------------------------------------------------------
int CTaskColiManager::walkReport(ml::CVec3* out1, ml::CVec3* out2,
                                 const ml::CVec3* a, const ml::CVec3* b) {
    if (mFlags & 2) {
        bool same = *a == *b;
        if (same) return 0;

        CColiAabb query;
        sColiWalkState.Start(*a);
        CColiObject seg(*a, *b, &sColiWalkState);
        query.SetMinMax(*a, *b);

        for (CColiNode* n = mHead; n != 0; n = n->mpNext) {
            if (n->mFlags & 0x2000) {
                if (query.Overlaps(n) != 0) {
                    n->ProcessSegmentSelect(&seg, 1);
                }
            }
        }
        if (sColiWalkState.mHit != 0) {
            *out1 = sColiWalkState.mPos;
            *out2 = sColiWalkState.mNormal;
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
