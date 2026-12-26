#pragma once

#include <types.h>
#include <nw4r/math/math_types.h>
#include <monolib/math/CVec3.hpp>

namespace ml { namespace coli { struct CColiObject; } }

// Collision spec file (CColiNode::mpSpec): the shapes that follow the bones of
// a model. Each section is an (offset, count) pair, the offset from the start of
// the file. The later sections are the tables of the mesh shapes.
struct CColiProcTarget {
    template <typename T>
    T* getData(u32 offset) const { return (T*)((u8*)this + offset); }

    u32 magic;                // +0x00
    u16 version;              // +0x04
    u16 flags;                // +0x06 bit 0: see CColiWork::receivesShadow
    u32 entriesOff;           // +0x08 first CColiEntry
    u32 entryCount;           // +0x0C
    u32 verticesOff;          // +0x10
    u32 verticesCount;        // +0x14
    u32 edgeNormalsOff;       // +0x18 three for each triangle, pointing inwards
    u32 edgeNormalsCount;     // +0x1C
    u32 normalsOff;           // +0x20 of the triangles' planes
    u32 normalsCount;         // +0x24
    u32 trianglesOff;         // +0x28
    u32 trianglesCount;       // +0x2C
    u32 extraVerticesOff;     // +0x30
    u32 extraVerticesCount;   // +0x34
    u32 partnerVerticesOff;   // +0x38
    u32 partnerVerticesCount; // +0x3C
    u32 treeOff;              // +0x40 nodes of the meshes' triangle trees
};

// name-guess: CColiEntry::flags.
enum ColiEntryFlag {
    COLI_ENTRY_SOLID = 0x1,         // name-guess: counted by CColiWork::createShapes
    COLI_ENTRY_MOVING = 0x2,        // a second record holds the previous state (platforms)
    COLI_ENTRY_NO_MOVE = 0x4,       // skipped for COLI_WORK_SKIP_NO_MOVE
    COLI_ENTRY_NO_QUERY = 0x8,      // skipped for COLI_WORK_SKIP_NO_QUERY
    COLI_ENTRY_AREA = 0x10          // only for CColiWork::testAreas
};

enum { COLI_ENTRY_TYPE_BODY = 8 }; // sets the node's own body

// One shape of a spec file: this header, ColiSpecPayloadSize[type] bytes of
// payload, then the next entry.
struct CColiEntry {
    u16 type;     // +0x00 index into the ColiSpec* tables
    u16 flags;    // +0x02 ColiEntryFlag
    u32 nameOff;  // +0x04 name of the model's bone, from the start of the file
    u8 pad_08[0x8];
    u8 payload[1]; // +0x10
};

// Matrices of a bone.
struct CColiMtxPair {
    nw4r::math::MTX34 world; //0x0 name-guess
    nw4r::math::MTX34 inverse; //0x30 name-guess
};

// Those of the bone a moving shape follows: now and one step ago.
struct CColiMtxOut {
    CColiMtxPair cur; //0x0
    CColiMtxPair old; //0x60
};

// Receives the contacts of a query object; the base class ignores them.
class CColiProc {
public:
    CColiProc();
    // A contact has been written to the members; `id` is the object's mUserId.
    virtual void Update(u32 id) {}

    // name-guess: the bone the hit shape follows, or "base" for a node's own body.
    void setName(const char* name) { mName = name; }

    u32 field_0x4;                 // +0x04 zeroed by the constructor
    const char* mName;             // +0x08
    ml::CVec3 pos;                 // +0x0C contact position
    ml::CVec3 normal;              // +0x18 of the shape's surface
    ml::CVec3 off;                 // +0x24 the move that ends the overlap
    u8 pad_30[0x38 - 0x30];        // +0x30
};

// Adds up the scaled push of every contact.
class CColiObjCall : public CColiProc {
public:
    CColiObjCall() : mOut(nullptr), mScale(0.0f), mFlat(0) {}
    virtual void Update(u32 id);

    nw4r::math::VEC3* mOut;        // +0x38
    f32 mScale;                    // +0x3C
    u8 mFlat;                      // +0x40 drop the vertical part
    u32 pad_44;                    // +0x44 never used
};

struct CColiAabb;
class CScnItemModelNw4r;

// name-guess: CColiWork::mFlags.
enum ColiWorkFlag {
    COLI_WORK_SKIP_NO_MOVE = 0x1,
    COLI_WORK_CARRY = 0x2,          // test moving shapes at their previous state first
    COLI_WORK_SKIP_NO_QUERY = 0x4,
    COLI_WORK_HAS_AREAS = 0x40000
};

// The shapes of one node: a spec file, the model whose bones they follow and
// their packed records (ColiShape.hpp).
class CColiWork {
public:
    void setup(CColiProcTarget* spec, CScnItemModelNw4r* model);
    void setup(CColiProcTarget* spec, CScnItemModelNw4r* model, u8* records);
    bool receivesShadow(); // name-guess: CTaskColiManager::findShadowGround looks for the ground under a shadow
    bool hasAreas();  // name-guess: valid after createShapes

    // Allocate the records and look up their bones. Returns 0 when no shape sets
    // the node's own body, 1 when one does and there are solid shapes, else 2.
    int createShapes(u16* outBodyNode, u8** outRecords, ml::CVec3* bodySize);
    // Move the records along with the model and collect their bounds.
    void updateShapes(CColiAabb* bounds, ml::CVec3* bodyPos, ml::CVec3* bodySize, u16 bodyNode);
    // Push the object out of the shapes; adds the way to *pos.
    u32 pushOut(nw4r::math::VEC3* pos, ml::coli::CColiObject* obj, s32 skipNoMove);
    int hitShapes(ml::coli::CColiObject* obj);
    int testShapes(ml::coli::CColiObject* obj);
    int testAreas(ml::coli::CColiObject* obj);

    CColiProcTarget* mSpec;    // +0x00
    CScnItemModelNw4r* mModel; // +0x04
    u8* mRecords;              // +0x08
    u32 mFlags;                // +0x0C ColiWorkFlag
};
