// monolib/src/effect/CETrail.cpp
// Trail effect renderer (retail 0x804DA0C8..0x804DC1F0).
//
// CETrail owns a reslist<CETrail::POINT> member; the reslist/_reslist_base
// vtables, RTTI and deleting dtors are the compiler's template instances.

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
extern "C" f32* EffFxAllocCubicTable(f32** unused, s16 count) {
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

// Out-of-line vertex ctor: the array-new ctor pointer of the strip vertices.
CETrailVertex::CETrailVertex() {}

// us-804da1e8 - trail segment builder (called from Trail_DrawStrip).
// Signature recovered from the Trail_DrawStrip call site:
//   EffFxBuildTrailSegments(&t->m_strip.m_segCount, t, color, t->m_mode == 2, mode != 0,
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
// CETrail
// ---------------------------------------------------------------------------
CETrail::CETrail(s32 count, s32 segCount, void* linkArg, u8* dataA, u8* dataB, bool flag158,
                 u32 id15C) {
    if (count < 2) {
        count = 2;
    }
    m_points.reserve(gEffectSystem[1], count);
    m_points.clear();

    DELETE_ARRAY(m_strip.m_verts);
    DELETE_ARRAY(m_strip.m_buffer);
    m_strip.m_segCount = segCount;
    DELETE_ARRAY(m_strip.m_buffer);
    m_strip.m_buffer = EffFxAllocCubicTable(&m_strip.m_buffer, segCount);

    CETrailVertex* verts;
    if (segCount * sizeof(CETrailVertex) * (count * 2) <=
        mtl::MemManager::getMaxAllocSize(gEffectSystem[1])) {
        verts = new (gEffectSystem[1]) CETrailVertex[segCount * count * 2];
    } else {
        verts = nullptr;
    }
    if (verts == nullptr) {
        verts = nullptr;
    }
    m_strip.m_verts = verts;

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
    lytBindSetupForPane(&m_link0, linkArg, typeA, payloadA, nullptr);

    if (dataB != nullptr) {
        lytBindSetupForPane(&m_link1, linkArg, dataB[0], dataB + 2, nullptr);
    } else {
        lytBindSetupForPane(&m_link1, linkArg, 0, nullptr, nullptr);
    }

    m_158 = flag158;
    m_15C = id15C;

    u32 mode;
    if (dataB == nullptr) {
        mode = 0;
    } else {
        s32 type = (dataA != nullptr) ? dataA[-0xE] : 0;
        mode = (type != 7) ? 1 : 2;
    }
    m_mode = mode;

    m_scale = ml::CVec4::zero;
    m_color = ml::CVec4::zero;
}

CETrail::~CETrail() {
    DELETE_ARRAY(m_strip.m_verts);
    DELETE_ARRAY(m_strip.m_buffer);
    m_points.destroyList();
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
    if (t->m_strip.m_verts != nullptr) {
        if (t->m_points.size() >= 2) {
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

    EffFxBuildTrailSegments(&t->m_strip.m_segCount, t, color, t->m_mode == 2, mode != 0, &t->m_color, &t->m_scale);

    mtl::MemManager::setMemInitFlag(false);

    switch (mode) {
    default: {
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, (u16)t->m_strip.m_numVerts);
        for (s16 i = 0; i < t->m_strip.m_numVerts; i++) {
            CETrailVertex* v = &t->m_strip.m_verts[i];
            WGPIPE.f = v->m_pos.x;
            WGPIPE.f = v->m_pos.y;
            WGPIPE.f = v->m_pos.z;
            WGPIPE.uc = color[0];
            WGPIPE.uc = color[1];
            WGPIPE.uc = color[2];
            WGPIPE.uc = (u8)(s32)(f64)(u32)v->m_shade;
        }
        break;
    }
    case 1: {
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, (u16)t->m_strip.m_numVerts);
        for (s16 i = 0; i < t->m_strip.m_numVerts; i++) {
            CETrailVertex* v = &t->m_strip.m_verts[i];
            WGPIPE.f = v->m_pos.x;
            WGPIPE.f = v->m_pos.y;
            WGPIPE.f = v->m_pos.z;
            WGPIPE.uc = color[0];
            WGPIPE.uc = color[1];
            WGPIPE.uc = color[2];
            WGPIPE.uc = (u8)(s32)(f64)(u32)v->m_shade;
            WGPIPE.f = t->m_strip.m_texU0Scale * (t->m_strip.m_texU0 + v->m_u);
            WGPIPE.f = t->m_strip.m_texV0Scale * (t->m_strip.m_texV0 + v->m_v);
        }
        break;
    }
    case 2: {
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, (u16)t->m_strip.m_numVerts);
        for (s16 i = 0; i < t->m_strip.m_numVerts; i++) {
            CETrailVertex* v = &t->m_strip.m_verts[i];
            WGPIPE.f = v->m_pos.x;
            WGPIPE.f = v->m_pos.y;
            WGPIPE.f = v->m_pos.z;
            WGPIPE.uc = color[0];
            WGPIPE.uc = color[1];
            WGPIPE.uc = color[2];
            WGPIPE.uc = (u8)(s32)(f64)(u32)v->m_shade;
            WGPIPE.f = t->m_strip.m_texU0Scale * (t->m_strip.m_texU0 + v->m_u);
            WGPIPE.f = t->m_strip.m_texV0Scale * (t->m_strip.m_texV0 + v->m_v);
            WGPIPE.f = t->m_strip.m_texU1Scale * (t->m_strip.m_texU1 + v->m_u);
            WGPIPE.f = t->m_strip.m_texV1Scale * (t->m_strip.m_texV1 + v->m_v);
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
// CETrail::AppendPoint
// ---------------------------------------------------------------------------
void CETrail::AppendPoint(const ml::CVec3* posA, const ml::CVec3* posB,
                          const ml::CVec4* color, const ml::CVec4* scale) {
    // Distance from the newest point.
    f32 dist;
    if (m_points.size() != 0) {
        ml::CVec3 d = *posA - m_points.back().m_posA;
        dist = PSVECMag(d);
    } else {
        dist = 0.0f;
    }

    // Trail did not move: drop the oldest point.
    if (m_points.size() != 0 && dist == 0.0f) {
        m_points.pop_front();
        return;
    }

    // Make room when at capacity.
    if (m_points.mCapacity <= m_points.size()) {
        m_points.pop_front();
    }

    m_points.push_back(POINT(*posA, *posB));

    // Age every older point by the step, newest-but-one to oldest.
    f32 frontAge;
    if (m_points.size() >= 2) {
        reslist<POINT>::iterator it = m_points.end();
        --it;
        --it;
        while (true) {
            it->m_age += dist;
            if (it == m_points.begin()) {
                break;
            }
            --it;
        }
        frontAge = m_points.front().m_age;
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
