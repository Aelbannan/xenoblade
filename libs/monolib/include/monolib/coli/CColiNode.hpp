#pragma once

#include <types.h>
#include <monolib/coli/coli_types.hpp>
#include <nw4r/math.h>
#include <monolib/math/CVec3.hpp>
#include <revolution/mtx/mtx.h>

struct CColiProcTarget;
class CColiProc;
class CScnItemModel;
class CScnItemModelNw4r;

// Axis-aligned box as the collision code stores it: the max corner first,
// then the min corner (an empty box is max = -1e5, min = +1e5, grown by
// GrowMoveAabb). The query code fills one on the stack (SetRadius /
// SetMinMax / SetPoint) and tests it against each node's box (Overlaps).
class CColiNode;

struct CColiAabb {
    nw4r::math::VEC3 mMax;   // +0x00
    nw4r::math::VEC3 mMin;   // +0x0C

    // name-guess: the empty box, which any point grows.
    void SetEmpty() {
        mMax.x = -100000.0f;
        mMax.y = -100000.0f;
        mMax.z = -100000.0f;
        mMin.x = 100000.0f;
        mMin.y = 100000.0f;
        mMin.z = 100000.0f;
    }

    // Builders and the overlap test (code_804B06FC; retail calls them via `bl`).
    void SetRadius(const nw4r::math::VEC3* in, f32 d);
    void SetAsym(const nw4r::math::VEC3* in, f32 a, f32 b, f32 c);
    CColiAabb* SetMinMax(const nw4r::math::VEC3* a, const nw4r::math::VEC3* b);
    void SetPoint(const nw4r::math::VEC3* p);
    bool Overlaps(const CColiNode* node) const;
};

// Collision node (0xB4): one movable collider. Embedded in CfObjectMove
// (+0x60C) and CfGimmickLock (+0x8C/+0x140) as a real member. The task manager (CTaskColiManager) keeps
// the live nodes in a list sorted by the min-x key (mMin.x) through
// mpNext/mpPrev; mSweepMax caches the largest max-x seen along the chain.
class CColiNode {
public:
    CColiProcTarget* mpTarget;   // +0x00 collision spec the node classifies against
    u8* mpBuffer;                // +0x04 classification buffer (MemManager-owned)
    CScnItemModelNw4r* mKind;    // +0x08 model the shapes follow (node matrices)
    CColiAabb mBox;              // +0x0C bounds
    ml::CVec3 mPos;              // +0x24 position
    ml::CVec3 mExtent;           // +0x30 radius / height (or box half-extents)
    nw4r::math::MTX34 mMtx;      // +0x3C local->world
    nw4r::math::MTX34 mInvMtx;   // +0x6C world->local
    CColiNode* mpNext;           // +0x9C
    CColiNode* mpPrev;           // +0xA0
    f32 mSweepMax;               // +0xA4
    u32 mFlags;                  // +0xA8 behaviour flags
    u32 mFilter;                 // +0xAC filter mask
    u16 mSelect;                 // +0xB0 classification index
    u16 mLevel;                  // +0xB2 priority level

    CColiNode();
    ~CColiNode();

    void setLevel(u16 level) { mLevel = level; }  // name-guess
    int getLevel() const { return mLevel; }       // name-guess

    void ResetAll();
    void SetTarget(CColiProcTarget* target);
    void SetKind(CScnItemModel* model);
    void ReleaseBuffer();
    void SetMoveVec2(int arg, f32 x, f32 y);
    void SetMoveVecFlagged(const ml::CVec3* v, int flag);
    void SetPos(const ml::CVec3* v);
    void SetPosRot(const ml::CVec3* v, const ml::CVec3* rot);
    void RefreshAxes();
    void ResortKeyed();
    void GrowMoveAabb();
    void RebuildClassify();
    void ResolveMoveDefault(ml::CVec3* out, const ml::CVec3* pos);
    // name-guess: the same with the position by reference.
    void resolveAt(ml::CVec3* out, const ml::CVec3& pos) { ResolveMoveDefault(out, &pos); }
    bool ResolveMove(ml::CVec3* out, const ml::CVec3* pos, const ml::CVec3* move);
    int CheckMoveRadius(const nw4r::math::VEC3* in, f32 d, u32 flag, CColiProc* proc);
    int QuerySpecDispatch(const nw4r::math::VEC3* point, u32 flag, u32 gate);
    bool CheckMoveGate(const nw4r::math::VEC3* v, f32 f);
    bool CheckStateGate(const nw4r::math::VEC3* a, const nw4r::math::VEC3* b, f32 f);
    int CheckMoveScaled(const nw4r::math::VEC3* v, f32 radius, f32 coneAngle, f32 coneYaw);
    void SetMoveEnable(int enable);
    int DispatchMoveSegment(nw4r::math::VEC3* out, ml::coli::CColiObject* obj, f32 f);
    int ProcessSegmentPair(ml::coli::CColiObject* obj, u32 flag);
    int ProcessSegmentSelect(ml::coli::CColiObject* obj, u32 flag);
    int QueryNodePoint(ml::coli::CColiObject* obj, u32 flag);

    // Address of the extent vector; retail accessor emitted in the kyoshin
    // CPartsChange unit.
    ml::CVec3* GetExtent() { return &mExtent; }
};

