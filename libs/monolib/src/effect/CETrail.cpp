// monolib/src/effect/CETrail.cpp
// Trail effect renderer (retail 0x804DA0C8..0x804DC1F0).
//
// The retail object has no data sections: class vtables live at absolute DOL
// addresses (lbl_eu_8056FC40/FC4C/FC64) and are referenced through external
// relocations, so the classes are modeled as POD structs with explicit
// vtable pointers and the deleting destructors as free functions.

#include <harness_catalog.h>
#include <revolution/MTX.h>
#include <revolution/GX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/effect/CETrail.hpp"

// ---------------------------------------------------------------------------
// External vtables / constants / globals (absolute DOL addresses)
// ---------------------------------------------------------------------------
extern "C" {
extern u32 lbl_eu_8056FC40[]; // CETrail secondary interface vtable
extern u32 lbl_eu_8056FC4C[]; // CETrail vtable
extern u32 lbl_eu_8056FC64[]; // reslist<CETrail::POINT> vtable


struct CETrailHeapInfo {
    u32 m_00;
    mtl::ALLOC_HANDLE m_handle; // 0x4
};
extern u32 gEffectSystem[];


void* __construct_new_array(void* block, void (*ctor)(void*), void (*dtor)(void*), u32 size, u32 count);
}

// ---------------------------------------------------------------------------
// Cross-TU calls (placeholder symbols; extern "C" keeps retail reloc names)
// ---------------------------------------------------------------------------
extern "C" {
void lytBindSetupForPane(void* link, void* arg, u32 type, void* data, void* unk);
void lytBindRefreshPlayer(void* link);
int lytBindCanResolveTarget(void* link);
void lytBindRefreshTrans(void* link, u32 index);

// EffFxAllocCubicTable is defined at the head of this TU (below).

}
void EffFxBuildTrailSegments(void* trailSeg, void* trail, const void* color, u32 a, u32 b, const void* c, const void* d);
void DbgZeroTriple(void* obj);

void EffFxEmptyStub();

// ---------------------------------------------------------------------------
// TU head (retail 0x804DA0C8..0x804DADD4, formerly the code_804CC2B8 tail):
// the cubic table allocator / trail segment builder / node-link shuffle open
// this TU. Retail evidence: their .sdata2 pool 0x8066B158.. (1, 0, 2, 3, -2,
// magic, 0.5, magic) is shared with the CETrail functions below and
// duplicates values of the code_804CC2B8 pool (TU-wide dedup), and the
// extabindex run of this TU starts at EffFxAllocCubicTable.
// ---------------------------------------------------------------------------
// Target 2: singly-linked node and list-control layout.
struct Node2 {
    Node2* m_next; // 0x00: next (cf. CETrailNode::m_next)
    Node2* m_prev; // 0x04: prev (cf. CETrailNode::m_prev)
};

struct Node2Control {
    u8 pad_0x00[0x04];
    Node2* m_head; // 0x04: head node (cf. CETrail::m_head)
};

// Target 2: allocate a (count*4 mock) float table and fill it with a 4-term
// cubic basis across t in [start,end) stepping by end/count.
extern "C" f32* EffFxAllocCubicTable(f32** unused, s32 count) {
    MemManGlob* mg = (MemManGlob*)gEffectSystem;
    u32 max = mtl::MemManager::getMaxAllocSize((mtl::ALLOC_HANDLE)mg->field_0x04);
    u32 req = (u32)count << 4;
    f32* buf;
    if (req <= max) {
        buf = (f32*)mtl::MemManager::allocate_array(
            req, (mtl::ALLOC_HANDLE)mg->field_0x04);
    } else {
        buf = 0;
    }
    if (!buf) return 0;
    // Retail divides end by the raw int count: MWCC's int->float conversion
    // (magic 2^52 pool entry) feeds the single-precision divide directly.
    s16 i = 0;
    f32 f8, dt, t;
    f8 = 1.0f;
    t = 0.0f;
    dt = f8 / count;
    while (t < f8) {
        f32 a2 = t * t;
        f32 a3 = a2 * t;
        buf[i++] = f8 + (2.0f * a3 - 3.0f * a2);
        buf[i++] = t + (a3 - 2.0f * a2);
        buf[i++] = a3 - a2;
        buf[i++] = -2.0f * a3 + 3.0f * a2;
        t += dt;
    }
    return buf;
}

void EffFxEmptyStub(void) {}

// us-804da1e8 - trail segment builder (called from Trail_DrawStrip).
// Signature recovered from the Trail_DrawStrip call site:
//   EffFxBuildTrailSegments(&t->m_segCount, t, color, t->m_mode == 2, mode != 0,
//                 &t->m_color, &t->m_scale);
// Body (retail asm 0x9dd4-0xa91c, NOT yet reconstructed): walks the trail's
// linked list of nodes; per node reads s16 type at +0, copies two 16-word
// matrix blocks to node+0x6c/0x80, normalizes three direction vectors
// (fdivs by magnitude), interpolates tone colors, and emits fixed-stride
// records (28B) into an array grown via EffFxAllocCubicTable; writes byte counts at
// rec+24/rec+52 from a double->s8 conversion. Heavy paired-single use.
void EffFxBuildTrailSegments(void* trailSeg, void* trail, const void* color, u32 mode2,
                   u32 modeNonZero, const void* color2, const void* scale) {}

s32 EffFxShuffleNodeLinks(void* unused, Node2Control* c, Node2** p5, Node2** p6,
               Node2* volatile* p7, // volatile-ok: retail mangling EffFxShuffleNodeLinks__F…PVP5Node2PVP5Node2… encodes volatile
               Node2* volatile* p8, Node2** p9) { // volatile-ok: retail mangling encodes PVP5Node2 for p7/p8
    // Retail reloads *p5 for every output slot (the stores may alias p5), so
    // keep one local per slot pair; the p9 walk chains through the temp.
    // p7/p8 take volatile pointees so each *p7/*p8 read is a real load,
    // matching retail's reloads inside the branches.
    Node2* a = *p5;
    *p6 = a;
    *p6 = a->m_prev;
    *p7 = *p5;
    Node2* b = *p5;
    *p8 = b;
    *p8 = b->m_next;
    Node2* e = *p5;
    *p9 = e;
    e = e->m_next;
    *p9 = e;
    *p9 = e->m_next;
    // Volatile pointee forces the fresh *p7 load retail emits in the body
    // (each *p7 read is a real load, no caching).
    if (*p7 == c->m_head->m_next) {
        *p6 = *p7;
    }
    if (*p8 == c->m_head) {
        *p8 = *p7;
        *p9 = *p7;
        return 1;
    }
    if ((u32)*p9 == (u32)c->m_head) *p9 = *p8;
    return 0;
}

// ---------------------------------------------------------------------------
// CETrail types
// ---------------------------------------------------------------------------

// Trail point payload (0x1C)
struct CETrailPoint {
    ml::CVec3 m_posA; // 0x00
    ml::CVec3 m_posB; // 0x0C
    f32 m_age;        // 0x18
};

// Intrusive list node wrapping a point (0x24)
struct CETrailNode {
    CETrailNode* m_next; // 0x00
    CETrailNode* m_prev; // 0x04
    CETrailPoint m_item; // 0x08
};

// GPU vertex (0x1C)
struct CETrailVertex {
    f32 m_x;     // 0x00
    f32 m_y;     // 0x04
    f32 m_z;     // 0x08
    f32 m_u;     // 0x0C
    f32 m_v;     // 0x10
    u8 m_shade;  // 0x18
    u8 m_pad[3]; // 0x19
};

// Bone/link attachment (0x48)
struct CETrailLink {
    u8 m_pad00[0x24];
    f32 m_mtx00; // 0x24
    u8 m_pad28[0xC];
    f32 m_mtx10; // 0x34
    u8 m_pad38[0xC];
    f32 m_mtx20; // 0x44
};

// Small inline helper slots (0xC each)
struct CETrailSlot {
    u32 m_a;
    u32 m_b;
    u32 m_c;
    void init() {}
};

struct CETrail {
    void* m_vtable;           // 0x000
    CETrailNode* m_head;      // 0x004 -> &m_startNode
    CETrailNode m_startNode;  // 0x008
    CETrailNode* m_list;      // 0x02C
    u32 m_capacity;           // 0x030
    u8 m_ownsList;            // 0x034
    u8 m_pad035[3];           // 0x035
    s16 m_segCount;           // 0x038
    u8 m_pad03A[2];           // 0x03A
    CETrailVertex* m_verts;   // 0x03C
    f32* m_buffer;            // 0x040
    CETrailSlot m_slots0[2];  // 0x044
    CETrailSlot m_slots1[2];  // 0x05C
    CETrailSlot m_slots2[2];  // 0x074
    CETrailSlot m_slots3[2];  // 0x08C
    s32 m_numVerts;           // 0x0A4
    f32 m_texU0;              // 0x0A8
    f32 m_texV0;              // 0x0AC
    f32 m_texU1;              // 0x0B0
    f32 m_texV1;              // 0x0B4
    f32 m_texU0Scale;         // 0x0B8
    f32 m_texV0Scale;         // 0x0BC
    f32 m_texU1Scale;         // 0x0C0
    f32 m_texV1Scale;         // 0x0C4
    CETrailLink m_link0;      // 0x0C8
    CETrailLink m_link1;      // 0x110
    u8 m_158;                 // 0x158
    u8 m_pad159[3];           // 0x159
    u32 m_15C;                // 0x15C
    u32 m_mode;               // 0x160
    ml::CVec4 m_color;        // 0x164
    ml::CVec4 m_scale;        // 0x174
    void* m_vtable2;          // 0x184
    void AppendPoint(const ml::CVec3* posA, const ml::CVec3* posB,
                     const ml::CVec4* color, const ml::CVec4* scale); // name-guess: memberized from Trail_AppendPoint
};


// ---------------------------------------------------------------------------
// List helpers (inlined into users, mirroring reslist<CETrail::POINT>)
// ---------------------------------------------------------------------------
static u32 trailListSize(CETrail* t) {
    CETrailNode* head = t->m_head;
    CETrailNode* cur = head->m_next;
    u32 n = 0;
    while (cur != head) {
        cur = cur->m_next;
        n++;
    }
    return n;
}

static void trailClearList(CETrail* t) {
    CETrailNode* cur = t->m_head->m_next;
    while (cur != t->m_head) {
        CETrailNode* old = cur;
        cur = old->m_next;
        old->m_next = nullptr;
    }
    t->m_head->m_next = t->m_head;
    t->m_head->m_prev = t->m_head;
}

static void trailClearListDerived(CETrail* t) {
    CETrailNode* head = t->m_head;
    CETrailNode* cur = head->m_next;
    while (cur != head) {
        CETrailNode* old = cur;
        cur = old->m_next;
        old->m_next = nullptr;
    }
    head->m_next = head;
    head->m_prev = head;
}
// ---------------------------------------------------------------------------
// __dt__804D6C60: CETrail constructor (retail placeholder name)
// ---------------------------------------------------------------------------
extern "C" void* __dt__804D6C60(CETrail* t, u32 count, s16 segCount, void* linkArg,
                                u8* dataA, u8* dataB, u8 flag158, u32 id15C) {
    t->m_vtable2 = (void*)lbl_eu_8056FC40;
    t->m_vtable = (void*)lbl_eu_8056FC64;

    ml::CVec3 za;
    za.x = ml::CVec3::zero.x;
    za.y = ml::CVec3::zero.y;
    za.z = ml::CVec3::zero.z;
    ml::CVec3 zb;
    zb.x = ml::CVec3::zero.x;
    zb.y = ml::CVec3::zero.y;
    zb.z = ml::CVec3::zero.z;
    t->m_startNode.m_item.m_posA = za;
    t->m_startNode.m_item.m_posB = zb;
    t->m_startNode.m_item.m_age = 0.0f;
    t->m_list = nullptr;
    t->m_capacity = 0;
    t->m_ownsList = false;
    t->m_head = &t->m_startNode;
    t->m_startNode.m_next = &t->m_startNode;
    t->m_startNode.m_prev = &t->m_startNode;
    t->m_vtable = (void*)lbl_eu_8056FC4C;

    for (CETrailSlot* p = &t->m_slots0[0]; p < &t->m_slots0[2]; p++) {
        p->init();
    }
    for (CETrailSlot* p = &t->m_slots1[0]; p < &t->m_slots1[2]; p++) {
        p->init();
    }
    for (CETrailSlot* p = &t->m_slots2[0]; p < &t->m_slots2[2]; p++) {
        p->init();
    }
    for (CETrailSlot* p = &t->m_slots3[0]; p < &t->m_slots3[2]; p++) {
        p->init();
    }

    t->m_buffer = nullptr;
    t->m_verts = nullptr;

    DbgZeroTriple((char*)&t->m_link0 + 0xC);
    DbgZeroTriple((char*)&t->m_link1 + 0xC);

    if ((s32)count < 2) {
        count = 2;
    }

    // MemManager handle is re-read from the global at every use (never cached).
    void* block = mtl::MemManager::allocate_array(count * 0x24 + 0x10, *(u32*)&gEffectSystem[1]);
    t->m_list = (CETrailNode*)__construct_new_array(block, (void (*)(void*))TrailNode_Init, nullptr, 0x24, count);

    for (u32 i = 0; i < count; i++) {
        t->m_list[i].m_next = nullptr;
    }
    t->m_capacity = count;

    // Inline clear: head pointer is re-read through t every iteration.
    {
        CETrailNode* cur = t->m_head->m_next;
        while (cur != t->m_head) {
            CETrailNode* old = cur;
            cur = old->m_next;
            old->m_next = nullptr;
        }
        t->m_head->m_next = t->m_head;
        t->m_head->m_prev = t->m_head;
    }

    // Nested identical null-tests survive in retail codegen.
    if (t->m_verts != nullptr) {
        if (t->m_verts != nullptr) {
            operator delete[]((char*)t->m_verts - 16);
        }
        t->m_verts = nullptr;
    }

    if (t->m_buffer != nullptr) {
        operator delete[](t->m_buffer);
        t->m_buffer = nullptr;
    }

    t->m_segCount = segCount;

    if (t->m_buffer != nullptr) {
        operator delete[](t->m_buffer);
        t->m_buffer = nullptr;
    }

    t->m_buffer = EffFxAllocCubicTable(&t->m_buffer, (s16)segCount);

    u32 need = ((u32)segCount * 0x1C) * (count * 2);
    CETrailVertex* verts;
    if (need <= mtl::MemManager::getMaxAllocSize(*(u32*)&gEffectSystem[1])) {
        u32 n2 = segCount * count * 2;
        void* block2 = mtl::MemManager::allocate_array(n2 * 0x1C + 0x10, *(u32*)&gEffectSystem[1]);
        verts = (CETrailVertex*)__construct_new_array(block2, (void (*)(void*))EffFxEmptyStub, nullptr, 0x1C, n2);
    } else {
        verts = nullptr;
    }
    if (verts == nullptr) {
        verts = nullptr;
    }
    t->m_verts = verts;

    u8* payloadA;
    if (dataA != nullptr) {
        payloadA = dataA - 8;
    } else {
        payloadA = nullptr;
    }
    u32 typeA;
    if (dataA != nullptr) {
        typeA = dataA[-0x10];
    } else {
        typeA = 0;
    }
    lytBindSetupForPane(&t->m_link0, linkArg, typeA, payloadA, nullptr);

    if (dataB != nullptr) {
        lytBindSetupForPane(&t->m_link1, linkArg, dataB[0], dataB + 2, nullptr);
    } else {
        lytBindSetupForPane(&t->m_link1, linkArg, 0, nullptr, nullptr);
    }

    t->m_158 = flag158;
    t->m_15C = id15C;

    u32 mode;
    if (dataB == nullptr) {
        mode = 0;
    } else {
        u32 type = (dataA != nullptr) ? dataA[-0xE] : 0;
        mode = (type == 7) ? 2 : 1;
    }
    t->m_mode = mode;

    t->m_scale = ml::CVec4::zero;
    t->m_color = ml::CVec4::zero;

    return t;
}

// ---------------------------------------------------------------------------
// TrailNode_Init: POINT node constructor
// ---------------------------------------------------------------------------
// POINT node ctor: build a zero position via the copy ctor (per-component
// float stores), assign it to m_posB, then repeat for m_posA, then the age.
void TrailNode_Init(CETrailNode* node) {
    ml::CVec3 posA, posB;
    posB.set(ml::CVec3::zero);
    posA.set(ml::CVec3::zero);
    node->m_item.m_posA = posA;
    node->m_item.m_posB = posB;
    node->m_item.m_age = 0.0f;
}

// ---------------------------------------------------------------------------
// __dt___reslist_base_CETrail_POINT: reslist base deleting destructor
// ---------------------------------------------------------------------------
extern "C" CETrail* __dt___reslist_base_CETrail_POINT(CETrail* t, int deleting) {
    if (t != nullptr) {
        t->m_vtable = (void*)lbl_eu_8056FC64;
        trailClearList(t);
        if (!t->m_ownsList && t->m_list != nullptr) {
            delete[] t->m_list;
            t->m_list = nullptr;
        }
        if (deleting > 0) {
            operator delete(t);
        }
    }
    return t;
}

// Base-dtor body without the deleting call; the derived deleting dtor inlines
// this whole shape (including its own null check) in retail.
static void reslistBaseCleanup(CETrail* t) {
    if (t != nullptr) {
        t->m_vtable = (void*)lbl_eu_8056FC64;
        CETrailNode* old;
        CETrailNode* cur = t->m_head->m_next;
        while (cur != t->m_head) {
            old = cur;
            cur = old->m_next;
            old->m_next = 0;
        }
        t->m_head->m_next = t->m_head;
        t->m_head->m_prev = t->m_head;
        if (!t->m_ownsList && t->m_list != nullptr) {
            delete[] t->m_list;
            t->m_list = nullptr;
        }
    }
}

// ---------------------------------------------------------------------------
// __dt__reslist_CETrail_POINT: reslist deleting destructor
// ---------------------------------------------------------------------------
extern "C" CETrail* __dt__reslist_CETrail_POINT(CETrail* t, int deleting) {
    if (t != nullptr) {
        reslistBaseCleanup(t);
        if (deleting > 0) {
            operator delete(t);
        }
    }
    return t;
}

// Derived-half cleanup, spelled as a helper: when MWCC inlines it, the
// callee's own null-test survives next to the caller's, giving retail's
// doubled `beq` after the m_capacity store.
static inline void reslistDerivedCleanup(CETrail* t) {
    // && form on a register value keeps retail's duplicated null-test branch
    if (t != nullptr && t != nullptr) {
        t->m_vtable = (void*)lbl_eu_8056FC64;
        CETrailNode* cur = t->m_head->m_next;
        while (cur != t->m_head) {
            CETrailNode* old = cur;
            cur = old->m_next;
            old->m_next = nullptr;
        }
        t->m_head->m_next = t->m_head;
        t->m_head->m_prev = t->m_head;
        if (t->m_ownsList == 0 && t->m_list != nullptr) {
            if (t->m_list != nullptr) {
                operator delete[]((char*)t->m_list - 16);
            }
            t->m_list = nullptr;
        }
    }
}

// ---------------------------------------------------------------------------
// __dt__7CETrailFv: CETrail deleting destructor
// ---------------------------------------------------------------------------
extern "C" CETrail* __dt__7CETrailFv(CETrail* t, int deleting) {
    if (t != nullptr) {
        t->m_vtable2 = (void*)lbl_eu_8056FC40;

        if (t->m_verts != nullptr) {
            // retail re-tests the pointer before the array-deleter call
            if (t->m_verts != nullptr) {
                operator delete[]((char*)t->m_verts - 16);
            }
            t->m_verts = nullptr;
        }
        if (t->m_buffer != nullptr) {
            operator delete[](t->m_buffer);
            t->m_buffer = nullptr;
        }

        trailClearList(t);
        if (t->m_ownsList == 0 && t->m_list != nullptr) {
            if (t->m_list != nullptr) {
                operator delete[]((char*)t->m_list - 16);
            }
            t->m_list = nullptr;
        }
        t->m_capacity = 0;

        reslistDerivedCleanup(t);

        if (deleting > 0) {
            operator delete(t);
        }
    }
    return t;
}

// ---------------------------------------------------------------------------
// Trail_ReleaseLinks: release both link attachments
// ---------------------------------------------------------------------------
void Trail_ReleaseLinks(CETrail* t) {
    lytBindRefreshPlayer(&t->m_link0);
    lytBindRefreshPlayer(&t->m_link1);
}

// ---------------------------------------------------------------------------
// Trail_DrawStrip: draw the trail strip
// ---------------------------------------------------------------------------
void Trail_DrawStrip(CETrail* t, s32 mode, const u8* color) {

    // Gate: valid vertex buffer, at least two counted nodes (the rotated
    // while counts the head sentinel once), and non-zero alpha.
    bool draw;
    if (t->m_verts != nullptr) {
        CETrailNode* cur = t->m_head->m_next;
        u32 n = 0;
        CETrailNode* head = t->m_head;
        while (cur != head) {
            cur = cur->m_next;
            n++;
        }
        if (n >= 2) {
            // Alpha through the integer->double round-trip, compared > 0.
            f64 gate = (f64)(u32)color[3];
            draw = gate > 0.0f;
        } else {
            draw = false;
        }
    } else {
        draw = false;
    }
    if (!draw) {
        return;
    }

    EffFxBuildTrailSegments(&t->m_segCount, t, color, t->m_mode == 2, mode != 0, &t->m_color, &t->m_scale);

    mtl::MemManager::setMemInitFlag(false);

    switch (mode) {
    default: {
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, (u16)t->m_numVerts);
        for (s16 i = 0; i < t->m_numVerts; i++) {
            CETrailVertex* v = &t->m_verts[i];
            WGPIPE.f = v->m_x;
            WGPIPE.f = v->m_y;
            WGPIPE.f = v->m_z;
            WGPIPE.uc = color[0];
            WGPIPE.uc = color[1];
            WGPIPE.uc = color[2];
            WGPIPE.uc = (u8)(s32)(f64)(u32)v->m_shade;
        }
        break;
    }
    case 1: {
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, (u16)t->m_numVerts);
        for (s16 i = 0; i < t->m_numVerts; i++) {
            CETrailVertex* v = &t->m_verts[i];
            WGPIPE.f = v->m_x;
            WGPIPE.f = v->m_y;
            WGPIPE.f = v->m_z;
            WGPIPE.uc = color[0];
            WGPIPE.uc = color[1];
            WGPIPE.uc = color[2];
            WGPIPE.uc = (u8)(s32)(f64)(u32)v->m_shade;
            WGPIPE.f = t->m_texU0Scale * (t->m_texU0 + v->m_u);
            WGPIPE.f = t->m_texV0Scale * (t->m_texV0 + v->m_v);
        }
        break;
    }
    case 2: {
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, (u16)t->m_numVerts);
        for (s16 i = 0; i < t->m_numVerts; i++) {
            CETrailVertex* v = &t->m_verts[i];
            WGPIPE.f = v->m_x;
            WGPIPE.f = v->m_y;
            WGPIPE.f = v->m_z;
            WGPIPE.uc = color[0];
            WGPIPE.uc = color[1];
            WGPIPE.uc = color[2];
            WGPIPE.uc = (u8)(s32)(f64)(u32)v->m_shade;
            WGPIPE.f = t->m_texU0Scale * (t->m_texU0 + v->m_u);
            WGPIPE.f = t->m_texV0Scale * (t->m_texV0 + v->m_v);
            WGPIPE.f = t->m_texU1Scale * (t->m_texU1 + v->m_u);
            WGPIPE.f = t->m_texV1Scale * (t->m_texV1 + v->m_v);
        }
        break;
    }
    }

    mtl::MemManager::setMemInitFlag(true);
}

// ---------------------------------------------------------------------------
// Trail_UpdateGeom: update trail geometry from link matrices
// ---------------------------------------------------------------------------
extern "C" void Trail_UpdateGeom(CETrail* t, const Mtx* M, const ml::CVec4* color, const ml::CVec4* scale, f32 f) {
    if (lytBindCanResolveTarget(&t->m_link0) == 0) {
        return;
    }
    if (lytBindCanResolveTarget(&t->m_link1) == 0) {
        return;
    }

    f32 k = 0.5f;

    switch (t->m_mode) {
    default: {
        ml::CVec3 off;
        off.x = 0.0f;
        off.y = k * f;
        off.z = 0.0f;
        f32 c = -1.0f;
        ml::CVec3 offc = off * c;
        ml::CVec3 raw1;
        PSMTXMultVec(*M, offc, raw1);
        ml::CVec3 v1 = raw1;
        ml::CVec3 raw2;
        PSMTXMultVec(*M, off, raw2);
        ml::CVec3 v2 = raw2;
        t->AppendPoint(&v2, &v1, color, scale);
        break;
    }
    case 1: {
        lytBindRefreshTrans(&t->m_link0, t->m_15C);
        ml::CVec3 pos0;
        pos0.x = t->m_link0.m_mtx00;
        pos0.y = t->m_link0.m_mtx10;
        pos0.z = t->m_link0.m_mtx20;
        lytBindRefreshTrans(&t->m_link1, t->m_15C);
        ml::CVec3 pos1;
        pos1.x = t->m_link1.m_mtx00;
        pos1.y = t->m_link1.m_mtx10;
        pos1.z = t->m_link1.m_mtx20;
        t->AppendPoint(&pos0, &pos1, color, scale);
        break;
    }
    case 2: {
        ml::CVec3 off;
        if (t->m_158 == 0) {
            off.x = 0.0f;
            off.y = k * f;
            off.z = 0.0f;
        } else {
            off.x = k * f;
            off.y = 0.0f;
            off.z = 0.0f;
        }
        lytBindRefreshTrans(&t->m_link0, t->m_15C);
        ml::CVec3 pos0;
        pos0.x = t->m_link0.m_mtx00;
        pos0.y = t->m_link0.m_mtx10;
        pos0.z = t->m_link0.m_mtx20;
        lytBindRefreshTrans(&t->m_link1, t->m_15C);
        ml::CVec3 pos1;
        pos1.x = t->m_link1.m_mtx00;
        pos1.y = t->m_link1.m_mtx10;
        pos1.z = t->m_link1.m_mtx20;

        // Retail computes each sum/diff through the nw4r paired-single
        // VEC3Add/VEC3Sub kernels, then copies the temp into the named local.
        ml::CVec3 sum0 = pos0 + off;
        ml::CVec3 diff0 = pos0 - off;
        t->AppendPoint(&sum0, &diff0, color, scale);

        ml::CVec3 sum1 = pos1 + off;
        ml::CVec3 diff1 = pos1 - off;
        t->AppendPoint(&sum1, &diff1, color, scale);
        break;
    }
    }
}

// ---------------------------------------------------------------------------
// Trail_AppendPoint: append a trail point (reslist<POINT> method shapes)
// ---------------------------------------------------------------------------
// CETrail embeds a reslist<CETrail::POINT>-shaped header, and the retail body
// is built from inlined reslist method templates. Each helper below mirrors
// the corresponding reslist.hpp member INCLUDING its local declaration order,
// because MWCC's register/slot coloring for the inlined loops follows it.

// Iterator view mirroring _reslist_iterator<POINT> (by-ref operator forms
// force MWCC to home the iterator objects to frame slots like retail).
struct TrailIterator {
    CETrailNode* m_node;
    explicit TrailIterator(CETrailNode* n) : m_node(n) {}
    TrailIterator& operator++() {
        m_node = m_node->m_next;
        return *this;
    }
    bool operator!=(const TrailIterator& rhs) const { return m_node != rhs.m_node; }
};

static u32 trailSize(CETrailNode* head) {
    u32 length = 0;

    TrailIterator first(head->m_next);
    TrailIterator last(head);

    while (first != last) {
        length++;
        ++first;
    }

    return length;
}

static void trailPopFront(CETrailNode* head) {
    CETrailNode* prevNode;
    CETrailNode* nextNode;
    CETrailNode* frontNode;

    frontNode = head->m_next;
    nextNode = frontNode->m_next;
    prevNode = frontNode->m_prev;
    prevNode->m_next = nextNode;
    nextNode->m_prev = prevNode;
    frontNode->m_next = nullptr;
}

static s32 trailFindFirstEmptySlotIndex(CETrail* t) {
    s32 i = 0;

    while (i < t->m_capacity) {
        if (t->m_list[i].m_next == nullptr) {
            break;
        }
        i++;
    }

    return i;
}

static void trailSetItem(CETrailNode* node, const CETrailPoint& value) {
    CETrailPoint* ptr = &node->m_item;
    if (ptr != nullptr) {
        try {
            *ptr = value;
        } catch (...) {
            throw;
        }
    }
}

static void trailPushBack(CETrailNode* head, CETrail* t, const CETrailPoint& item) {
    s32 i = trailFindFirstEmptySlotIndex(t);

    CETrailNode* temp = &t->m_list[i];

    trailSetItem(temp, item);
    temp->m_next = head;
    temp->m_prev = head->m_prev;
    head->m_prev->m_next = temp;
    head->m_prev = temp;
}

void CETrail::AppendPoint(const ml::CVec3* posA, const ml::CVec3* posB,
                              const ml::CVec4* color, const ml::CVec4* scale) {
    // Distance between posA and the list's first point (front(), like retail)
    f32 dist;
    if (trailSize(m_head) != 0) {
        ml::CVec3 d = *posA - m_head->m_next->m_item.m_posA;
        dist = PSVECMag(d);
    } else {
        dist = 0.0f;
    }

    // Trail would not advance: drop the oldest point
    if (trailSize(m_head) != 0 && dist == 0.0f) {
        trailPopFront(m_head);
        return;
    }

    // Make room when at capacity
    if (m_capacity <= trailSize(m_head)) {
        trailPopFront(m_head);
    }

    CETrailPoint item;
    item.m_posA = *posA;
    item.m_posB = *posB;
    item.m_age = 0.0f;
    trailPushBack(m_head, this, item);

    // Age every point by walking back from the last node; the loop exits on
    // the front node (head->next re-read each iteration like retail).
    f32 frontAge;
    if (trailSize(m_head) >= 2) {
        CETrailNode* cur = m_head->m_prev;
        while (true) {
            cur->m_item.m_age += dist;
            if (cur == m_head->m_next) {
                break;
            }
            cur = cur->m_prev;
        }
        frontAge = m_head->m_next->m_item.m_age;
    } else {
        frontAge = 0.0f;
    }

    m_color = *color;

    if (scale->x > 0.0f) {
        m_scale.x = frontAge / scale->x;
    } else {
        m_scale.z = 1.0f;
        m_scale.x = 1.0f;
    }

    if (scale->y > 0.0f) {
        ml::CVec3 d = *posB - *posA;
        m_scale.y = PSVECMag(d) / scale->y;
    } else {
        m_scale.y = 1.0f;
    }

    if (scale->z > 0.0f) {
        m_scale.z = frontAge / scale->z;
    } else {
        m_scale.z = 1.0f;
    }

    if (scale->w > 0.0f) {
        ml::CVec3 d = *posB - *posA;
        m_scale.w = PSVECMag(d) / scale->w;
    } else {
        m_scale.w = 1.0f;
    }
}



// [.rodata] 0x80524530-0x80524568 (56B): template typeinfo names.
extern "C" __declspec(align(8)) const char lbl_eu_80524530[0x18] = { 0x72,0x65,0x73,0x6C,0x69,0x73,0x74,0x3C,0x43,0x45,0x54,0x72,0x61,0x69,0x6C,0x3A,0x3A,0x50,0x4F,0x49,0x4E,0x54,0x3E,0x00 };
extern "C" __declspec(align(8)) const char lbl_eu_80524548[0x20] = { 0x5F,0x72,0x65,0x73,0x6C,0x69,0x73,0x74,0x5F,0x62,0x61,0x73,0x65,0x3C,0x43,0x45,0x54,0x72,0x61,0x69,0x6C,0x3A,0x3A,0x50,0x4F,0x49,0x4E,0x54,0x3E,0x00,0x00,0x00 };  // +2B tail pad

// [.sdata] 0x80663B20-0x80663B38 (24B): typeinfo pairs.
extern "C" u32 lbl_eu_8066B190;
extern "C" u32 lbl_eu_8056FC58[3];
extern "C" u32 lbl_eu_80663B20[2] = { (u32)&lbl_eu_8066B190, 0x00000000 };
extern "C" u32 lbl_eu_80663B28[2] = { (u32)&lbl_eu_80524530, (u32)&lbl_eu_8056FC58 };
extern "C" u32 lbl_eu_80663B30[2] = { (u32)&lbl_eu_80524548, 0x00000000 };

// [.data] 0x8056FC40-0x8056FC70 (48B): four 12B vtables. The reslist dtors
// are splitter-shortened template names (foreign weak definitions).
extern "C" u32 lbl_eu_8056FC40[3] = { (u32)&lbl_eu_80663B20, 0x00000000, (u32)&__dt__7CETrailFv };
extern "C" u32 lbl_eu_8056FC4C[3] = { (u32)&lbl_eu_80663B28, 0x00000000, (u32)&__dt__reslist_CETrail_POINT };
extern "C" u32 lbl_eu_8056FC58[3] = { (u32)&lbl_eu_80663B30, 0x00000000, 0x00000000 };
extern "C" u32 lbl_eu_8056FC64[3] = { (u32)&lbl_eu_80663B30, 0x00000000, (u32)&__dt___reslist_base_CETrail_POINT };
