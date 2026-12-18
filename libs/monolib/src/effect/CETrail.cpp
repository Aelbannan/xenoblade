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
void EffFxBuildTrailSegments(CETrailStrip* strip, CETrail* trail, const u8* color, u32 fade, u32 textured,
                             const ml::CVec4* texOfs, const ml::CVec4* texScale);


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

s32 EffFxShuffleNodeLinks(void* unused, Node2Control* c, Node2** p5, Node2** p6, Node2* volatile* p7, Node2* volatile* p8, Node2** p9);

// us-804da1e8 - trail segment builder (called from Trail_DrawStrip).
// Signature recovered from the Trail_DrawStrip call site:
//   EffFxBuildTrailSegments(&t->m_strip, t, color, t->m_mode != 2, mode != 0,
//                 &t->m_color, &t->m_scale);
// Rebuilds the strip vertices from the trail points. With at least two
// segments per point it walks the points, fetches the neighbour nodes through
// EffFxShuffleNodeLinks (prev, cur, next, next2) and evaluates a cubic Hermite
// curve per edge (control points cur/next, Catmull-Rom tangents) with the
// basis table from EffFxAllocCubicTable; otherwise it copies the points as-is.
// Vertex alpha fades with the point age; texture u follows the age.
// The Hermite sum is an inline helper: retail keeps each edge's operator
// temporaries in their own contiguous stack block.
static inline ml::CVec3 Trail_Hermite(const ml::CVec3* ctrl, const ml::CVec3* tan, const f32* h) {
    return ctrl[0] * h[0] + tan[0] * h[1] + tan[1] * h[2] + ctrl[1] * h[3];
}

void EffFxBuildTrailSegments(CETrailStrip* strip, CETrail* trail, const u8* color, u32 fade,
                             u32 textured, const ml::CVec4* texOfs, const ml::CVec4* texScale) {
    // A bool local: retail tests it as neg/or/srwi. (IRO-off; see POINT::m_age).
    bool ok = strip->m_buffer != nullptr;
    if (ok) {
        f32 invSeg = 1.0f / strip->m_segCount;
        f32 frontAge = trail->m_points.front().m_age;
        f32 fadeRate = fade / frontAge;
        f32 invAge = 1.0f / frontAge;
        strip->m_texOfs = *texOfs;
        strip->m_texScale = *texScale;
        strip->m_numVerts = 0;
        if (strip->m_segCount >= 2) {
            for (reslist<CETrail::POINT>::iterator it = trail->m_points.begin(); it != trail->m_points.end(); ++it) {
                Node2* n[4];
                reslist<CETrail::POINT>::iterator cur = it;
                s32 last = EffFxShuffleNodeLinks(strip, (Node2Control*)trail, (Node2**)&cur, &n[0], &n[1], &n[2], &n[3]);
                ml::CVec3 prevA;
                prevA = ((CETrailNode*)n[0])->mItem.m_posA;
                strip->m_ctrlA[0] = ((CETrailNode*)n[1])->mItem.m_posA;
                strip->m_ctrlA[1] = ((CETrailNode*)n[2])->mItem.m_posA;
                strip->m_tanA[0] = (strip->m_ctrlA[1] - prevA) * 0.5f;
                ml::CVec3 nextA;
                nextA = ((CETrailNode*)n[3])->mItem.m_posA;
                strip->m_tanA[1] = (nextA - strip->m_ctrlA[0]) * 0.5f;
                ml::CVec3 prevB;
                prevB = ((CETrailNode*)n[0])->mItem.m_posB;
                strip->m_ctrlB[0] = ((CETrailNode*)n[1])->mItem.m_posB;
                strip->m_ctrlB[1] = ((CETrailNode*)n[2])->mItem.m_posB;
                strip->m_tanB[0] = (strip->m_ctrlB[1] - prevB) * 0.5f;
                ml::CVec3 nextB;
                nextB = ((CETrailNode*)n[3])->mItem.m_posB;
                strip->m_tanB[1] = (nextB - strip->m_ctrlB[0]) * 0.5f;
                for (s16 i = 0; i < strip->m_segCount; i++) {
                    strip->m_verts[strip->m_numVerts].m_pos = Trail_Hermite(strip->m_ctrlA, strip->m_tanA, &strip->m_buffer[i * 4]);
                    strip->m_verts[strip->m_numVerts + 1].m_pos = Trail_Hermite(strip->m_ctrlB, strip->m_tanB, &strip->m_buffer[i * 4]);
                    f32 age = ((CETrailNode*)n[1])->mItem.m_age + (i * invSeg) * (((CETrailNode*)n[2])->mItem.m_age - ((CETrailNode*)n[1])->mItem.m_age);
                    u8 shade = color[3] * (1.0f - fadeRate * age);
                    strip->m_verts[strip->m_numVerts].m_shade = shade;
                    strip->m_verts[strip->m_numVerts + 1].m_shade = shade;
                    if (textured) {
                        f32 u = age * invAge;
                        strip->m_verts[strip->m_numVerts].m_u = u;
                        strip->m_verts[strip->m_numVerts].m_v = 0.0f;
                        strip->m_verts[strip->m_numVerts + 1].m_u = u;
                        strip->m_verts[strip->m_numVerts + 1].m_v = 1.0f;
                    }
                    strip->m_numVerts += 2;
                    if (last) {
                        break;
                    }
                }
            }
        } else {
            for (reslist<CETrail::POINT>::iterator it = trail->m_points.begin(); it != trail->m_points.end(); ++it) {
                strip->m_verts[strip->m_numVerts].m_pos = it->m_posA;
                strip->m_verts[strip->m_numVerts + 1].m_pos = it->m_posB;
                u8 shade = color[3] * (1.0f - fadeRate * it->m_age);
                strip->m_verts[strip->m_numVerts].m_shade = shade;
                strip->m_verts[strip->m_numVerts + 1].m_shade = shade;
                if (textured) {
                    f32 u = invAge * it->m_age;
                    strip->m_verts[strip->m_numVerts].m_u = u;
                    strip->m_verts[strip->m_numVerts].m_v = 0.0f;
                    strip->m_verts[strip->m_numVerts + 1].m_u = u;
                    strip->m_verts[strip->m_numVerts + 1].m_v = 1.0f;
                }
                strip->m_numVerts += 2;
            }
        }
    }
}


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
    // Gate: retail materializes the flag per branch and negates a  test
    // (cror + cntlzw), with the alpha converted to f32 (fsubs).
    bool draw;
    if (t->m_strip.m_verts == nullptr) {
        draw = false;
    } else if (t->m_points.size() < 2) {
        draw = false;
    } else {
        draw = !((f32)color[3] <= 0.0f);
    }
    if (!draw) {
        return;
    }

    EffFxBuildTrailSegments(&t->m_strip, t, color, t->m_mode != 2, mode != 0, &t->m_color, &t->m_scale);

    mtl::MemManager::setMemInitFlag(false);

    switch (mode) {
    default:
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, (u16)t->m_strip.m_numVerts);
        for (s16 i = 0; i < t->m_strip.m_numVerts; i++) {
            GXPosition3f32(t->m_strip.m_verts[i].m_pos.x, t->m_strip.m_verts[i].m_pos.y, t->m_strip.m_verts[i].m_pos.z);
            GXColor4u8(color[0], color[1], color[2], (f32)t->m_strip.m_verts[i].m_shade);
        }
        break;
    case 1:
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, (u16)t->m_strip.m_numVerts);
        for (s16 i = 0; i < t->m_strip.m_numVerts; i++) {
            GXPosition3f32(t->m_strip.m_verts[i].m_pos.x, t->m_strip.m_verts[i].m_pos.y, t->m_strip.m_verts[i].m_pos.z);
            GXColor4u8(color[0], color[1], color[2], (f32)t->m_strip.m_verts[i].m_shade);
            GXTexCoord2f32(t->m_strip.m_texScale.x * (t->m_strip.m_texOfs.x + t->m_strip.m_verts[i].m_u),
                           t->m_strip.m_texScale.y * (t->m_strip.m_texOfs.y + t->m_strip.m_verts[i].m_v));
        }
        break;
    case 2:
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, (u16)t->m_strip.m_numVerts);
        for (s16 i = 0; i < t->m_strip.m_numVerts; i++) {
            GXPosition3f32(t->m_strip.m_verts[i].m_pos.x, t->m_strip.m_verts[i].m_pos.y, t->m_strip.m_verts[i].m_pos.z);
            GXColor4u8(color[0], color[1], color[2], (f32)t->m_strip.m_verts[i].m_shade);
            GXTexCoord2f32(t->m_strip.m_texScale.x * (t->m_strip.m_texOfs.x + t->m_strip.m_verts[i].m_u),
                           t->m_strip.m_texScale.y * (t->m_strip.m_texOfs.y + t->m_strip.m_verts[i].m_v));
            GXTexCoord2f32(t->m_strip.m_texScale.z * (t->m_strip.m_texOfs.z + t->m_strip.m_verts[i].m_u),
                           t->m_strip.m_texScale.w * (t->m_strip.m_texOfs.w + t->m_strip.m_verts[i].m_v));
        }
        break;
    }

    mtl::MemManager::setMemInitFlag(true);
}

// ---------------------------------------------------------------------------
// Trail_UpdateGeom: update trail geometry from link matrices
// ---------------------------------------------------------------------------
// M * v by value. The result is copied out of the PSMTXMultVec target (retail
// keeps both slots: the target among the inline temporaries, the copy with the
// caller's bound temporaries).
static inline ml::CVec3 Trail_MulVec(const Mtx* m, const ml::CVec3& v) {
    ml::CVec3 r;
    PSMTXMultVec(*m, v, r);
    ml::CVec3 out(r);
    return out;
}

extern "C" void Trail_UpdateGeom(CETrail* t, const Mtx* M, const ml::CVec4* color, const ml::CVec4* scale, f32 f) {
    if (lytBindCanResolveTarget(&t->m_link0) == 0) {
        return;
    }
    if (lytBindCanResolveTarget(&t->m_link1) == 0) {
        return;
    }

    switch (t->m_mode) {
    default: {
        ml::CVec3 off;
        off.x = 0.0f;
        off.y = 0.5f * f;
        off.z = 0.0f;
        f32 c = -1.0f;
        t->AppendPoint(Trail_MulVec(M, off), Trail_MulVec(M, off * c), *color, *scale);
        break;
    }
    case 1: {
        lytBindRefreshTrans(&t->m_link0, t->m_15C);
        ml::CVec3 pos0 = t->m_link0.getTrans();
        lytBindRefreshTrans(&t->m_link1, t->m_15C);
        ml::CVec3 pos1 = t->m_link1.getTrans();
        t->AppendPoint(&pos0, &pos1, color, scale);
        break;
    }
    case 2: {
        ml::CVec3 off;
        if (t->m_158 == 0) {
            off.x = 0.0f;
            off.y = 0.5f * f;
            off.z = 0.0f;
        } else {
            off.x = 0.5f * f;
            off.y = 0.0f;
            off.z = 0.0f;
        }
        lytBindRefreshTrans(&t->m_link0, t->m_15C);
        ml::CVec3 pos0 = t->m_link0.getTrans();
        lytBindRefreshTrans(&t->m_link1, t->m_15C);
        ml::CVec3 pos1 = t->m_link1.getTrans();

        t->AppendPoint(pos0 + off, pos0 - off, *color, *scale);
        t->AppendPoint(pos1 + off, pos1 - off, *color, *scale);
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
