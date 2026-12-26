#pragma once

#include <types.h>
#include <nw4r/math.h>
#include <monolib/math/CVec3.hpp>
#include <revolution/mtx/mtx.h>

namespace ml { namespace coli { struct CColiObject; } }

struct CColiProcTarget;
class CColiProc;
class CScnItemModel;
class CScnItemModelNw4r;

class CColiNode;

// Axis-aligned box.
struct CColiAabb {
    ml::CVec3 mMax; // 0x00
    ml::CVec3 mMin; // 0x0C

    // name-guess: the empty box, which any point grows.
    void SetEmpty() {
        mMax.x = -100000.0f;
        mMax.y = -100000.0f;
        mMax.z = -100000.0f;
        mMin.x = 100000.0f;
        mMin.y = 100000.0f;
        mMin.z = 100000.0f;
    }

    void SetRadius(const nw4r::math::VEC3* centre, f32 radius);
    void SetAsym(const nw4r::math::VEC3* pos, f32 radius, f32 top, f32 bottom);
    CColiAabb* SetMinMax(const nw4r::math::VEC3* a, const nw4r::math::VEC3* b);
    void SetPoint(const nw4r::math::VEC3* p);
    bool Overlaps(const CColiNode* node) const;
};

// name-guess: CColiNode::mFlags.
enum ColiNodeFlag {
    COLI_NODE_CREATED = 0x1,        // shapes just created: skip the next update
    COLI_NODE_ACTIVE = 0x2,         // has been updated since it was enabled
    COLI_NODE_PLACED = 0x4,         // has a position
    COLI_NODE_SHAPES_READY = 0x8,   // the shapes follow the model
    COLI_NODE_COLUMN = 0x10,        // body: an upright cylinder set by the owner
    COLI_NODE_BOX = 0x20,           // body: a box set by the owner
    COLI_NODE_SPEC_BODY = 0x40,     // body: a cylinder from the spec file
    COLI_NODE_SPEC_SOLID = 0x80,    // the same, but only used against another such node: there are solid shapes
    COLI_NODE_OFF = 0x100,
    COLI_NODE_IGNORE_NO_MOVE = 0x200,
    COLI_NODE_INSIDE = 0x400,       // the body keeps others inside
    COLI_NODE_ALWAYS_UPDATE = 0x800, // also while the model isn't drawn
    COLI_NODE_IGNORE_NO_QUERY = 0x1000,
    COLI_NODE_SHADOW = 0x2000,      // CColiWork::receivesShadow
    COLI_NODE_AREAS = 0x4000,       // CColiWork::hasAreas

    COLI_NODE_ANY_COLUMN = COLI_NODE_COLUMN | COLI_NODE_SPEC_BODY,
    COLI_NODE_ANY_BODY = COLI_NODE_ANY_COLUMN | COLI_NODE_BOX | COLI_NODE_SPEC_SOLID
};

// Collision of one object: a simple body (upright cylinder or box) and, with a
// spec file, shapes that follow the bones of its model. CTaskColiManager keeps
// the nodes sorted by the low x of their boxes.
class CColiNode {
public:
    CColiProcTarget* mpSpec;     // 0x00
    u8* mRecords;                // 0x04 of the shapes, see CColiWork
    CScnItemModelNw4r* mpModel;  // 0x08
    CColiAabb mBox;              // 0x0C around everything
    ml::CVec3 mPos;              // 0x24
    ml::CVec3 mBodySize;         // 0x30 radius and height, or half the edges of the box
    nw4r::math::MTX34 mBodyMtx;  // 0x3C box only
    nw4r::math::MTX34 mBodyInvMtx; // 0x6C
    CColiNode* mpNext;           // 0x9C with a higher or equal low x
    CColiNode* mpPrev;           // 0xA0
    f32 mSweepMax;               // 0xA4 highest x of this box and those before it in the list
    u32 mFlags;                  // 0xA8 ColiNodeFlag
    u32 mFilter;                 // 0xAC queries can leave out nodes by these bits
    u16 mBodyNode;               // 0xB0 matrix id of the body's bone
    u16 mLevel;                  // 0xB2 moves only collide with nodes of the same or a higher level

    CColiNode();
    ~CColiNode();

    void setLevel(u16 level) { mLevel = level; }  // name-guess
    int getLevel() const { return mLevel; }       // name-guess

    void reset();
    void setSpec(CColiProcTarget* spec);
    void setModel(CScnItemModel* model);
    void releaseShapes();
    void setBodyColumn(int inside, f32 radius, f32 height);
    void setBodyBox(const ml::CVec3* halfSize, int inside);
    void setPos(const ml::CVec3* pos);
    void setPosRot(const ml::CVec3* pos, const ml::CVec3* rot);
    void setEnabled(int enable);

    // Each step, by CTaskColiManager::Move.
    void update();
    void sort();

    void addBodyBounds();
    void createShapes();

    // Move to `pos` + `move`, or on from there by `move` once the shapes are ready.
    // *out is the push that ends the overlaps with other nodes. True when the node
    // stands on a moving shape.
    bool resolveMove(ml::CVec3* out, const ml::CVec3* pos, const ml::CVec3* move);
    void resolveOverlap(ml::CVec3* out, const ml::CVec3* pos);
    // name-guess: the same with the position by reference.
    void resolveAt(ml::CVec3* out, const ml::CVec3& pos) { resolveOverlap(out, &pos); }

    // Tests of this node alone. The touches* ones leave out the body.
    bool hitSphere(const nw4r::math::VEC3* centre, f32 radius, u32 useBody, CColiProc* proc);
    bool isPointInside(const nw4r::math::VEC3* point, u32 useBody, u32 areas);
    bool touchesSphere(const nw4r::math::VEC3* centre, f32 radius);
    bool touchesPath(const nw4r::math::VEC3* start, const nw4r::math::VEC3* end, f32 radius);
    bool touchesCone(const nw4r::math::VEC3* centre, f32 radius, f32 coneAngle, f32 coneYaw);

    int pushOut(nw4r::math::VEC3* out, ml::coli::CColiObject* obj, f32 bodyScale);
    bool hitObject(ml::coli::CColiObject* sphere, u32 useBody);
    bool hitSegment(ml::coli::CColiObject* segment, u32 useBody);
    bool testPoint(ml::coli::CColiObject* point, u32 useBody);

    ml::CVec3* getBodySize() { return &mBodySize; }

private:
    // name-guess: not taking part in collisions.
    bool isOff() { return (mFlags & COLI_NODE_OFF) || !(mFlags & COLI_NODE_ACTIVE); }
    // name-guess
    bool isIdle() { return isOff() || !(mFlags & COLI_NODE_PLACED); }
};
