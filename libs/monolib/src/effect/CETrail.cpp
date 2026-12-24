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
#include "monolib/effect/EffectRoot.hpp"

extern "C" void* __construct_new_array(void* block, void (*ctor)(void*), void (*dtor)(void*), u32 size, u32 count);

// ---------------------------------------------------------------------------
// TU head (retail 0x804DA0C8..0x804DADD4, formerly the code_804CC2B8 tail):
// the cubic table allocator / trail segment builder / node-link shuffle open
// this TU. Retail evidence: their .sdata2 pool 0x8066B158.. (1, 0, 2, 3, -2,
// magic, 0.5, magic) is shared with the CETrail functions below and
// duplicates values of the code_804CC2B8 pool (TU-wide dedup), and the
// extabindex run of this TU starts at EffFxAllocCubicTable.
// ---------------------------------------------------------------------------
// Allocates a table of count*4 floats and fills it with a 4-term
// cubic basis across t in [start,end) stepping by end/count.
extern "C" f32* EffFxAllocCubicTable(f32** unused, s16 count) {
    u32 max = mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle);
    u32 req = (u32)count << 4;
    f32* buf;
    if (req <= max) {
        buf = (f32*)::operator new[](
            req, gEffectSystem.allocHandle);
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

inline void CETrail::SPLINE::setA(reslist<POINT>::iterator* near) {
    ml::CVec3* pos = m_posA;
    ml::CVec3* tan = m_tanA;
    ml::CVec3 before;
    before = near[0]->m_posA;
    pos[0] = near[1]->m_posA;
    pos[1] = near[2]->m_posA;
    ml::CVec3 after;
    after = near[3]->m_posA;
    tan[0] = (pos[1] - before) * 0.5f;
    tan[1] = (after - pos[0]) * 0.5f;
}

inline void CETrail::SPLINE::evalA(ml::CVec3& out, const f32* h) const {
    const ml::CVec3* tan = m_tanA;
    const ml::CVec3* pos = m_posA;
    out = pos[0] * h[0] + tan[0] * h[1] + tan[1] * h[2] + pos[1] * h[3];
}

inline void CETrail::SPLINE::setB(reslist<POINT>::iterator* near) {
    ml::CVec3* pos = m_posB;
    ml::CVec3* tan = m_tanB;
    ml::CVec3 before;
    before = near[0]->m_posB;
    pos[0] = near[1]->m_posB;
    pos[1] = near[2]->m_posB;
    ml::CVec3 after;
    after = near[3]->m_posB;
    tan[0] = (pos[1] - before) * 0.5f;
    tan[1] = (after - pos[0]) * 0.5f;
}

inline void CETrail::SPLINE::evalB(ml::CVec3& out, const f32* h) const {
    const ml::CVec3* tan = m_tanB;
    const ml::CVec3* pos = m_posB;
    out = pos[0] * h[0] + tan[0] * h[1] + tan[1] * h[2] + pos[1] * h[3];
}

typedef reslist<CETrail::POINT> TrailPoints;

// Lays the curves of both edges through the four points around a segment.
inline void CETrail::STRIP::setCurves(TrailPoints::iterator* near) {
    m_spline.setA(near);
    m_spline.setB(near);
}

// Writes the next vertex of each edge: row `i` of the cubic table.
inline void CETrail::STRIP::evalCurves(CETrailVertex& a, CETrailVertex& b, s16 i) {
    m_spline.evalA(a.m_pos, &m_spline.m_buffer[i * 4]);
    m_spline.evalB(b.m_pos, &m_spline.m_buffer[i * 4]);
}

// us-804da1e8 - trail segment builder (called from CETrail::drawStrip).
// Signature recovered from the CETrail::drawStrip call site:
//   EffFxBuildTrailSegments(&m_strip, this, color, m_mode != 2, mode != 0,
//                 &m_color, &m_scale);
// Rebuilds the strip vertices from the trail points. With at least two
// segments per point it walks the points, fetches the neighbour nodes through
// EffFxShuffleNodeLinks (prev, cur, next, next2) and evaluates a cubic Hermite
// curve per edge (control points cur/next, Catmull-Rom tangents) with the
// basis table from EffFxAllocCubicTable; otherwise it copies the points as-is.
// Vertex alpha fades with the point age; texture u follows the age.
void CETrail::STRIP::build(TrailPoints& points, u8* color, bool fade, bool textured,
                           const ml::CVec4& texOfs, const ml::CVec4& texScale) {
    // A bool local: retail tests it as neg/or/srwi.
    bool ok = (m_spline.m_buffer == nullptr) ? false : true;
    if (ok) {
        f32 invSeg = 1.0f / m_segCount;
        f32 fadeRate = fade / points.front().m_age;
        f32 invAge = 1.0f / points.front().m_age;
        m_texOfs = texOfs;
        m_texScale = texScale;
        m_numVerts = 0;
        if (m_segCount >= 2) {
            for (TrailPoints::iterator it = points.begin(); it != points.end(); ++it) {
                TrailPoints::iterator near[4];
                bool last = getNeighbours(points, it, near[0], near[1], near[2], near[3]);
                setCurves(near);
                for (s16 i = 0; i < m_segCount; i++) {
                    evalCurves(m_verts[m_numVerts], m_verts[m_numVerts + 1], i);
                    f32 age = near[1]->m_age + (i * invSeg) * (near[2]->m_age - near[1]->m_age);
                    u8 shade = color[3] * (1.0f - age * fadeRate);
                    m_verts[m_numVerts].m_shade = shade;
                    m_verts[m_numVerts + 1].m_shade = shade;
                    if (textured) {
                        f32 u = age * invAge;
                        m_verts[m_numVerts].m_u = u;
                        m_verts[m_numVerts].m_v = 0.0f;
                        m_verts[m_numVerts + 1].m_u = u;
                        m_verts[m_numVerts + 1].m_v = 1.0f;
                    }
                    m_numVerts += 2;
                    if (last) {
                        break;
                    }
                }
            }
        } else {
            for (TrailPoints::iterator it = points.begin(); it != points.end(); ++it) {
                m_verts[m_numVerts].m_pos = it->m_posA;
                m_verts[m_numVerts + 1].m_pos = it->m_posB;
                u8 shade = color[3] * (1.0f - fadeRate * it->m_age);
                m_verts[m_numVerts].m_shade = shade;
                m_verts[m_numVerts + 1].m_shade = shade;
                if (textured) {
                    f32 u = invAge * it->m_age;
                    m_verts[m_numVerts].m_u = u;
                    m_verts[m_numVerts].m_v = 0.0f;
                    m_verts[m_numVerts + 1].m_u = u;
                    m_verts[m_numVerts + 1].m_v = 1.0f;
                }
                m_numVerts += 2;
            }
        }
    }
}


// Find the points around `it`: the one before, itself and the next two. Past either end of the
// trail the nearest point is used. Returns true when `it` is the newest point.
bool CETrail::STRIP::getNeighbours(TrailPoints& points, TrailPoints::iterator it,
                                   TrailPoints::iterator& prev, TrailPoints::iterator& cur,
                                   TrailPoints::iterator& next, TrailPoints::iterator& next2) {
    prev = it;
    --prev;
    cur = it;
    next = it;
    ++next;
    next2 = it;
    ++next2;
    ++next2;

    if (cur == points.begin()) {
        prev = cur;
    }
    if (next == points.end()) {
        next = cur;
        next2 = cur;
        return true;
    }
    if (next2 == points.end()) {
        next2 = next;
    }
    return false;
}

// Two vertices for every segment of every point; null when the effect heap is too full.
static inline CETrailVertex* Trail_AllocVerts(s32 count, s32 segCount) {
    CETrailVertex* verts;
    if (segCount * sizeof(CETrailVertex) * (count * 2) <=
        mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle)) {
        verts = new (gEffectSystem.allocHandle) CETrailVertex[segCount * count * 2];
    } else {
        verts = nullptr;
    }
    if (verts == nullptr) return nullptr;
    return verts;
}

// Drops the old buffers and allocates the cubic table and the vertices for `count` points.
// False when the vertices did not fit; the trail ctor ignores it.
inline bool CETrail::STRIP::create(s32 count, s32 segCount) {
    DELETE_ARRAY(m_verts);
    DELETE_ARRAY(m_spline.m_buffer);
    m_segCount = segCount;
    DELETE_ARRAY(m_spline.m_buffer);
    m_spline.m_buffer = EffFxAllocCubicTable(&m_spline.m_buffer, segCount);
    m_verts = Trail_AllocVerts(count, segCount);
    if (m_verts == nullptr) return false;
    return true;
}

// ---------------------------------------------------------------------------
// CETrail
// ---------------------------------------------------------------------------
CETrail::CETrail(s32 count, s32 segCount, CSchedule* sched, u8* dataA, u8* dataB, bool flag158,
                 EffectScene* bindSrc) {
    if (count < 2) {
        count = 2;
    }
    m_points.reserve(gEffectSystem.allocHandle, count);
    m_points.clear();

    m_strip.create(count, segCount);

    const char* payloadA;
    if (dataA != nullptr) {
        payloadA = (const char*)(dataA - 8);
    } else {
        payloadA = nullptr;
    }
    u32 typeA;
    if (dataA != nullptr) {
        typeA = dataA[-0x10];
    } else {
        typeA = 0;
    }
    m_link0.setup(sched, typeA, payloadA, false);

    if (dataB != nullptr) {
        m_link1.setup(sched, dataB[0], (const char*)(dataB + 2), false);
    } else {
        m_link1.setup(sched, 0, nullptr, false);
    }

    m_158 = flag158;
    m_bindSrc = bindSrc;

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
    DELETE_ARRAY(m_strip.m_spline.m_buffer);
    m_points.destroy();
}

// ---------------------------------------------------------------------------
// CETrail::releaseLinks: release both link attachments
// ---------------------------------------------------------------------------
void CETrail::releaseLinks() {
    m_link0.refreshPlayer();
    m_link1.refreshPlayer();
}

// Sends one vertex position.
static inline void Trail_SendPos(const ml::CVec3& pos) {
    GXPosition3f32(pos.x, pos.y, pos.z);
}

// ---------------------------------------------------------------------------
// CETrail::drawStrip: draw the trail strip
// ---------------------------------------------------------------------------
void CETrail::drawStrip(s32 mode, u8* color) {
    // Gate: retail materializes the flag per branch and negates a  test
    // (cror + cntlzw), with the alpha converted to f32 (fsubs).
    bool draw;
    if (m_strip.m_verts == nullptr) {
        draw = false;
    } else if (m_points.size() < 2) {
        draw = false;
    } else {
        draw = !((f32)color[3] <= 0.0f);
    }
    if (!draw) {
        return;
    }

    m_strip.build(m_points, color, m_mode != 2, mode != 0, m_color, m_scale);

    mtl::MemManager::setMemInitFlag(false);

    switch (mode) {
    default:
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, (u16)m_strip.m_numVerts);
        for (s16 i = 0; i < m_strip.m_numVerts; i++) {
            Trail_SendPos(m_strip.m_verts[i].m_pos);
            GXColor4u8(color[0], color[1], color[2], (f32)m_strip.m_verts[i].m_shade);
        }
        break;
    case 1:
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, (u16)m_strip.m_numVerts);
        for (s16 i = 0; i < m_strip.m_numVerts; i++) {
            Trail_SendPos(m_strip.m_verts[i].m_pos);
            GXColor4u8(color[0], color[1], color[2], (f32)m_strip.m_verts[i].m_shade);
            GXTexCoord2f32(m_strip.getU0(i), m_strip.getV0(i));
        }
        break;
    case 2:
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, (u16)m_strip.m_numVerts);
        for (s16 i = 0; i < m_strip.m_numVerts; i++) {
            Trail_SendPos(m_strip.m_verts[i].m_pos);
            GXColor4u8(color[0], color[1], color[2], (f32)m_strip.m_verts[i].m_shade);
            GXTexCoord2f32(m_strip.getU0(i), m_strip.getV0(i));
            GXTexCoord2f32(m_strip.getU1(i), m_strip.getV1(i));
        }
        break;
    }

    mtl::MemManager::setMemInitFlag(true);
}

// ---------------------------------------------------------------------------
// CETrail::updateGeom: update trail geometry from link matrices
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

void CETrail::updateGeom(const Mtx* M, const ml::CVec4* color, const ml::CVec4* scale, f32 f) {
    if (!m_link0.canResolveTarget()) {
        return;
    }
    if (!m_link1.canResolveTarget()) {
        return;
    }

    switch (m_mode) {
    default: {
        ml::CVec3 off;
        off.x = 0.0f;
        off.y = 0.5f * f;
        off.z = 0.0f;
        f32 c = -1.0f;
        AppendPoint(Trail_MulVec(M, off), Trail_MulVec(M, off * c), *color, *scale);
        break;
    }
    case 1: {
        m_link0.refreshTrans(m_bindSrc);
        ml::CVec3 pos0 = m_link0.getTrans();
        m_link1.refreshTrans(m_bindSrc);
        ml::CVec3 pos1 = m_link1.getTrans();
        AppendPoint(&pos0, &pos1, color, scale);
        break;
    }
    case 2: {
        ml::CVec3 off;
        if (m_158 == 0) {
            off.x = 0.0f;
            off.y = 0.5f * f;
            off.z = 0.0f;
        } else {
            off.x = 0.5f * f;
            off.y = 0.0f;
            off.z = 0.0f;
        }
        m_link0.refreshTrans(m_bindSrc);
        ml::CVec3 pos0 = m_link0.getTrans();
        m_link1.refreshTrans(m_bindSrc);
        ml::CVec3 pos1 = m_link1.getTrans();

        AppendPoint(pos0 + off, pos0 - off, *color, *scale);
        AppendPoint(pos1 + off, pos1 - off, *color, *scale);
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
        dist = (*posA - m_points.back().m_posA).length();
    } else {
        dist = 0.0f;
    }

    // Trail did not move: drop the oldest point.
    if (m_points.size() != 0 && dist == 0.0f) {
        m_points.erase(m_points.begin());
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
        reslist<POINT>::iterator last = m_points.end();
        last--;
        reslist<POINT>::iterator it = last;
        it--;
        while (true) {
            it->m_age += dist;
            if (it == m_points.begin()) {
                break;
            }
            it--;
        }
        frontAge = m_points.front().m_age;
    } else {
        frontAge = 0.0f;
    }

    m_color = *color;

    if (0.0f < scale->x) {
        m_scale.x = frontAge / scale->x;
    } else {
        m_scale.z = 1.0f;
        m_scale.x = 1.0f;
    }

    if (0.0f < scale->y) {
        m_scale.y = (*posB - *posA).length() / scale->y;
    } else {
        m_scale.y = 1.0f;
    }

    if (0.0f < scale->z) {
        m_scale.z = frontAge / scale->z;
    } else {
        m_scale.z = 1.0f;
    }

    if (0.0f < scale->w) {
        m_scale.w = (*posB - *posA).length() / scale->w;
    } else {
        m_scale.w = 1.0f;
    }
}
