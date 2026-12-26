#pragma once

#include "types.h"
#include "monolib/util.hpp"
#include "monolib/math.hpp"
#include "monolib/monolib_types.hpp"
#include "monolib/math/FloatUtils.hpp"

// A rectangle that hides what is behind it, from the .occ file of the map.
struct CCullFrustum{
    enum Flags{
        FLAG_BLOCKS_ENEMY_LINE = 1 << 0, // name-guess: tested for the line to an enemy (isLineBlocked)
        FLAG_BLOCKS_LINE = 1 << 1,       // name-guess: for the line to anything else
        FLAGS_RAY_BLOCKER = (FLAG_BLOCKS_ENEMY_LINE | FLAG_BLOCKS_LINE)
    };

    void init(const ml::CVec3& pos, const ml::CVec3& rot, const ml::CVec3& scale, u32 flags){
        mPos = pos;
        mRot = rot;
        mScale = ml::CVec3(scale.x, scale.y, 1.0f);
        mIsCulled = true;
        unkC0[0] = 1.0f;
        unkC0[1] = 1.0f;
        unkC0[2] = 1.0f;
        unkC0[3] = 1.0f;
        unk12C = 1;
        mFlags = flags;
    }

    ml::CVec3 mPos; //0x0
    ml::CVec3 mRot; //0xC
    ml::CVec3 mScale; //0x18
    //unsure
    ml::CVec3 mDir; //0x24
    ml::CMat34 mMat; //0x30
    ml::CMat34 mMatInv; //0x60
    ml::CVec3 mCorners[4]; //0x90
    float unkC0[4]; //unused
    ml::CPlane mPlane0; //0xD0 the rectangle itself
    ml::CPlane mPlane1; //0xE0 its four sides
    ml::CPlane mPlane2; //0xF0
    ml::CPlane mPlane3; //0x100
    ml::CPlane mPlane4; //0x110
    bool mIsCulled; //0x120 name-guess: outside the view or behind another occluder, hides nothing this frame
    float mDepth; //0x124 name-guess: sorts mOccluders
    float mRadius; //0x128 name-guess
    u32 unk12C;
    u32 mFlags; //0x130
};

class COccCulling{
public:
    COccCulling();
    virtual ~COccCulling();
    void createHeap(mtl::ALLOC_HANDLE handle, int size);
    DECOMP_DONT_INLINE void clear();
    int addFrustum(const ml::CVec3& pos, const ml::CVec3& rot, const ml::CVec3& scale, u32 flags);
    void setFrustum(CCullFrustum* pFrustum);
    bool update(CScnItemCamera* camera);
    void updateFrustum(CCullFrustum* pFrustum);
    bool isOccluded(const ml::CVec3& vec, float distance);
    bool isRayOccluded(const ml::CVec3& rayStartPos, const ml::CVec3& rayEndPos, UNKWORD flagBits);

    static ml::CVec3 sPlaneCoords[4];

    // 0x0 vtable
    resvector<CCullFrustum*> mOccluders; //0x4
    resvector<CCullFrustum*> mRayBlockers; //0x14
    CScnItemCamera* mCamera;
    mtl::ALLOC_HANDLE mHeap;
    bool mHasOccluders;
    u8 unk2D;
    u8 unk2E;

};
