#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/util/reslist.hpp"

// Effect-system singleton head (gEffectSystem): the allocation handle
// sits at +0x4.
struct MemManGlob {
    u32 field_0x00;
    const void* field_0x04;
};

// Out-of-line zeroing ctor of the 3-word sub-object at +0xC of a link
// attachment (code_804F0258.cpp).
void DbgZeroTriple(void* obj);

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

// Bone/link attachment (0x48), bound through the lytBind* helpers.
struct CETrailLink {
    CETrailLink() { DbgZeroTriple(m_0C); }

    // Translation column of the bound matrix. Trail_UpdateGeom loads it z, y, x
    // (CVec3 ctor arguments, evaluated right to left) into one by-value result.
    ml::CVec3 getTrans() const { return ml::CVec3(m_mtx[0][3], m_mtx[1][3], m_mtx[2][3]); }

    u8 m_pad00[0xC];
    u32 m_0C[3];     // 0x0C
    Mtx m_mtx;       // 0x18, refreshed by lytBindRefreshTrans
};

// Strip geometry (0x90, CETrail+0x38). Its ctor runs after the member
// vector arrays are built: retail clears m_buffer/m_verts after their loops.
struct CETrailStrip {
    CETrailStrip() {
        m_buffer = nullptr;
        m_verts = nullptr;
    }

    s16 m_segCount;           // 0x00
    CETrailVertex* m_verts;   // 0x04
    f32* m_buffer;            // 0x08
    ml::CVec3 m_ctrlA[2];     // 0x0C: posA of the current and next point
    ml::CVec3 m_tanA[2];      // 0x24: Catmull-Rom tangents for posA
    ml::CVec3 m_ctrlB[2];     // 0x3C: posB of the current and next point
    ml::CVec3 m_tanB[2];      // 0x54: Catmull-Rom tangents for posB
    s32 m_numVerts;           // 0x6C
    ml::CVec4 m_texOfs;       // 0x70
    ml::CVec4 m_texScale;     // 0x80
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
        // 0x18. Aligned: retail compiles AppendPoint and EffFxBuildTrailSegments without the
        // IR optimizer (kept iterator copies; neg/or/srwi bool test; unreduced i*16 indexing).
        // An aligned member read turns it off; this one flips exactly those two functions
        // (aligned(1) sweep over CETrail/reslist/CVec3/CVec4 and the TU, 2026-12-18).
        f32 m_age ALIGN(4);
    };

    CETrail(s32 count, s32 segCount, void* linkArg, u8* dataA, u8* dataB, bool flag158, u32 id15C);

    void AppendPoint(const ml::CVec3* posA, const ml::CVec3* posB,
                     const ml::CVec4* color, const ml::CVec4* scale);
    // By-reference convenience overload: Trail_UpdateGeom passes CVec3 results
    // straight in, and retail copies each bound temporary into its own slot.
    void AppendPoint(const ml::CVec3& posA, const ml::CVec3& posB, const ml::CVec4& color,
                     const ml::CVec4& scale) {
        AppendPoint(&posA, &posB, &color, &scale);
    }

    reslist<POINT> m_points;  // 0x000
    CETrailStrip m_strip;     // 0x038
    CETrailLink m_link0;      // 0x0C8
    CETrailLink m_link1;      // 0x110
    u8 m_158;                 // 0x158
    u32 m_15C;                // 0x15C
    s32 m_mode;               // 0x160 (signed: UpdateGeom's switch uses cmpwi)
    ml::CVec4 m_color;        // 0x164
    ml::CVec4 m_scale;        // 0x174

    // Declared after the data: MWCC places the vptr where the first virtual
    // function is declared, here at 0x184 (retail ctor/dtor store it there).
    virtual ~CETrail();
};

typedef _reslist_node<CETrail::POINT> CETrailNode;

void Trail_ReleaseLinks(CETrail* t);
void Trail_DrawStrip(CETrail* t, s32 mode, const u8* color);
extern "C" void Trail_UpdateGeom(CETrail* t, const Mtx* M, const ml::CVec4* color,
                                 const ml::CVec4* scale, f32 f);
