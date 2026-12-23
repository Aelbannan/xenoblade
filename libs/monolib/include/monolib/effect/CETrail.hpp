#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/core/CLytBind.hpp"
#include "monolib/util/reslist.hpp"

struct CSchedule;
struct EffectScene;

// Trail strip vertex (0x1C). The empty ctor is defined out of line: retail
// array-news the vertices through __construct_new_array with it.
struct CETrailVertex {
    CETrailVertex();

    ml::CVec3 m_pos; // 0x00
    f32 m_u;     // 0x0C
    f32 m_v;     // 0x10
    u8 m_pad14[4];
    u8 m_shade;  // 0x18
    u8 m_pad19[3];
};


// Sword/weapon trail: a ring of POINTs (reslist member at 0x00), the strip
// geometry, two link attachments. CETrail has no polymorphic base (its RTTI
// has no base list); its own vptr sits after the data at 0x184.
class CETrail {
public:
    struct POINT {
        POINT(ml::CVec3 posA = ml::CVec3::zero, ml::CVec3 posB = ml::CVec3::zero) {
            m_posA = posA;
            m_posB = posB;
            m_age = 0.0f;
        }

        ml::CVec3 m_posA; // 0x00
        ml::CVec3 m_posB; // 0x0C
        f32 m_age;        // 0x18: distance travelled since the point was added
    };

    // Cubic Hermite segment between two points, with Catmull-Rom tangents.
    struct CURVE {
        void set(const ml::CVec3& prev, const ml::CVec3& p0, const ml::CVec3& p1, const ml::CVec3& next);
        // `h`: the four weights of one row of the cubic table.
        void eval(ml::CVec3& out, const f32* h) const;

        ml::CVec3 m_pos[2]; // 0x00
        ml::CVec3 m_tan[2]; // 0x18
    };

    // Strip geometry (0x90), rebuilt from the points for every draw.
    struct STRIP {
        STRIP() {
            m_buffer = nullptr;
            m_verts = nullptr;
        }

        bool create(s32 count, s32 segCount);
        void build(reslist<POINT>& points, u8* color, bool fade, bool textured,
                   const ml::CVec4& texOfs, const ml::CVec4& texScale);
        void setCurves(reslist<POINT>::iterator* near);
        void evalCurves(s16 i);
        bool getNeighbours(reslist<POINT>& points, reslist<POINT>::iterator it,
                           reslist<POINT>::iterator& prev, reslist<POINT>::iterator& cur,
                           reslist<POINT>::iterator& next, reslist<POINT>::iterator& next2);

        // Scrolled and scaled texture coordinates of a vertex, for texture 0 and 1.
        f32 getU0(s16 i) const { return m_texScale.x * (m_texOfs.x + m_verts[i].m_u); }
        f32 getV0(s16 i) const { return m_texScale.y * (m_texOfs.y + m_verts[i].m_v); }
        f32 getU1(s16 i) const { return m_texScale.z * (m_texOfs.z + m_verts[i].m_u); }
        f32 getV1(s16 i) const { return m_texScale.w * (m_texOfs.w + m_verts[i].m_v); }

        s16 m_segCount;           // 0x00
        CETrailVertex* m_verts;   // 0x04
        f32* m_buffer;            // 0x08
        CURVE m_curveA;           // 0x0C: through the m_posA of the points
        CURVE m_curveB;           // 0x3C: through the m_posB of the points
        s32 m_numVerts;           // 0x6C
        ml::CVec4 m_texOfs;       // 0x70
        ml::CVec4 m_texScale;     // 0x80
    };

    CETrail(s32 count, s32 segCount, CSchedule* sched, u8* dataA, u8* dataB, bool flag158, EffectScene* bindSrc);

    void AppendPoint(const ml::CVec3* posA, const ml::CVec3* posB,
                     const ml::CVec4* color, const ml::CVec4* scale);
    void releaseLinks();
    void drawStrip(s32 mode, u8* color);
    void updateGeom(const Mtx* M, const ml::CVec4* color, const ml::CVec4* scale, f32 f);

    // By-reference convenience overload: updateGeom passes CVec3 results
    // straight in, and retail copies each bound temporary into its own slot.
    void AppendPoint(const ml::CVec3& posA, const ml::CVec3& posB, const ml::CVec4& color,
                     const ml::CVec4& scale) {
        AppendPoint(&posA, &posB, &color, &scale);
    }

    reslist<POINT> m_points;  // 0x000
    STRIP m_strip;           // 0x038
    CLytBind m_link0;         // 0x0C8
    CLytBind m_link1;         // 0x110
    u8 m_158;                 // 0x158
    EffectScene* m_bindSrc;   // 0x15C: explicit bind-matrix source for CLytBind::refreshTrans (callers pass none)
    s32 m_mode;               // 0x160 (signed: UpdateGeom's switch uses cmpwi)
    ml::CVec4 m_color;        // 0x164
    ml::CVec4 m_scale;        // 0x174

    // Declared after the data: MWCC places the vptr where the first virtual
    // function is declared, here at 0x184 (retail ctor/dtor store it there).
    virtual ~CETrail();
};


