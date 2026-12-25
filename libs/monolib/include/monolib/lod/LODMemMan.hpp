#pragma once
#include <types.h>
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"
#include <nw4r/math/math_types.h>

class CEventFile;
class CFileHandle;
class CScn;
class CLight;

// name-guess (all records of this header and their members).

// State of one map element. The elements link to each other by index; a list
// ends with sLodLinkSentinel.
struct LODElem {
    // name-guess
    enum Flag {
        FLAG_IN_BLOCK = 0x1,         // mSlot is a child block
        FLAG_HIDDEN = 0x2,
        FLAG_SKIP_OPAQUE = 0x4,      // not drawn in draw chain 0; the next two: chains 1 and 2
        FLAG_SKIP_TRANSLUCENT = 0x8,
        FLAG_SKIP_BLOOM = 0x10,
        FLAG_NO_LOOP = 0x20,
        FLAG_STOPPED = 0x40,
        FLAG_REVERSE = 0x80,         // plays backwards
        FLAG_STOP_NEXT = 0x100,      // stops at the next frame
        FLAG_OPAQUE_LATE = 0x400,    // the translucent pass draws its opaque part (0x200 << draw chain)
        FLAG_HAS_GROUPS = 0x1000,
        FLAG_GROUP_FADE = 0x2000,
        FLAG_DRAW_BOTH = 0x4000,     // with FLAG_OPAQUE_LATE: draws its translucent part, too
        FLAG_FADED = 0x8000,
        FLAG_ACTIVE = 0x10000,       // in the active list
        FLAG_FRAME_SET = 0x20000     // the frame was set from outside
    };

    u32 mFlags;                // 0x00 Flag
    f32 mFrame;                // 0x04 animation frame
    f32 mEndFrame;             // 0x08 last animation frame
    s16 mNearAlpha;            // 0x0C fades out close to the camera (0..255)
    s16 mAlpha;                // 0x0E (0..255)
    s16 mLinks[3];             // 0x10 next element of each draw chain
    u16 mNextActive;           // 0x16 next element of the active list
    s16 mSlot;                 // 0x18 type index, or child block
    s16 mIndex;                // 0x1A own index
    u8  mGroupFrame;           // 0x1C frames since the group changed
    u8  mMoverEntry;           // 0x1D its entry in the scene collision
    u8  mGroup;                // 0x1E
    u8  mPrevGroup;            // 0x1F

    void checkLodFlagState();
};

// Where an element is placed, and how it is animated.
struct LODElemDesc {
    // name-guess
    enum Flag {
        FLAG_CAN_BE_HIDDEN = 0x1, // not drawn behind the collision
        FLAG_HAS_SPEED = 0x2,     // has mSpeed
        FLAG_NO_LOOP = 0x4,
        FLAG_HAS_COLI = 0x8,      // has mColiIndex
        FLAG_HAS_GROUPS = 0x10,
        FLAG_MOVING = 0x20,       // drawn with an LODAnimElem
        FLAG_OWN_MOVE_DIR = 0x40
    };

    ml::CVec3 mPos;            // 0x00
    f32 mMtx[9];               // 0x0C rotation, row by row
    f32 mScaleX;               // 0x30 billboard width scale
    f32 mScaleY;               // 0x34 billboard height scale
    f32 mRadius;               // 0x38 culling radius
    s16 mAmbientScale;         // 0x3C fixed point (setAmbientScale)
    u16 mLightScale;           // 0x3E fixed point (LODG3dMgr::setLightScale)
    u16 mId;                   // 0x40
    u16 mFrameCount;           // 0x42 0: not animated
    u16 mFlags;                // 0x44 Flag
    u8  mSpeed;                // 0x46 in tenths
    u8  mColiIndex;            // 0x47 LODColiRecord index
};

// What an element is drawn as. An element can have one per distance.
struct LODTypeDesc {
    // name-guess
    enum Flag {
        FLAG_OPAQUE = 0x1,      // draw chains it is in
        FLAG_TRANSLUCENT = 0x2,
        FLAG_BLOOM = 0x4,
        FLAG_WANDER = 0x8,      // follows LODSwing::mWalks
        FLAG_SWING_1 = 0x10,    // follow the three sets of LODSwing::mElems
        FLAG_SWING_2 = 0x20,
        FLAG_SWING_3 = 0x40,
        FLAG_NEAR_FADE = 0x80,  // fades out near the camera
        FLAG_IN_BLOCK = 0x8000
    };

    u32 mData;                 // 0x00 model index, draw object offset or block index, by mKind and mFlags
    u16 mFlags;                // 0x04 Flag
    u16 mKind;                 // 0x06 1: model of the ResFile, else LodDrawDispatchTable index + 2
    u8  mPad_08[0x0C - 0x08];
    f32 mDrawDistance;         // 0x0C
    f32 mFadeDistanceSq;       // 0x10
    u8  mPad_14[0x18 - 0x14];
};

// Element indices, or box indices.
struct LODIndexList {
    u16 mCount;
    u16 mEntries[1];           // mCount entries
};

// An element and what it is drawn as.
struct LODTypedElem {
    u16 mType;                 // LODTypeDesc index
    u16 mElem;                 // LODElem and LODElemDesc index
};

struct LODTypedElemList {
    u16 mCount;
    LODTypedElem mEntries[1];  // mCount entries
};

// Box of the visibility tree: its elements are looked at while the camera is
// inside.
struct LODBoxElem {
    ml::CVec3 mMax;            // 0x00
    ml::CVec3 mMin;            // 0x0C
    u32 mBoxListOffset;        // 0x18 LODIndexList of the boxes inside, 0: none
    u32 mElemListOffset;       // 0x1C LODTypedElemList, 0: none
};

// Moves its elements along a line and turns them.
struct LODAnimDesc {
    // name-guess
    enum Flag {
        FLAG_STILL = 0x1,
        FLAG_RANDOM_START = 0x2,
        FLAG_TURN_X = 0x4,
        FLAG_TURN_Y = 0x8,
        FLAG_TURN_Z = 0x10,
        FLAG_TURN = 0x1C
    };

    u8  mPad_00[0x4];
    u16 mElemCount;            // 0x04
    u16 mTypeCount;            // 0x06 used entries of mTypes
    u8  mPad_08[0x18 - 0x8];
    u32 mElemOffset;           // 0x18 element indices
    u16 mTypes[4];             // 0x1C types by distance
    u32 mFlags;                // 0x24 Flag
    nw4r::math::VEC3 mMoveDir; // 0x28
    f32 mTurnX;                // 0x34 turns per cycle
    f32 mTurnY;                // 0x38
    f32 mTurnZ;                // 0x3C
    f32 mDistance;             // 0x40 way moved in one cycle
    f32 mPeriod;               // 0x44 frames of a cycle
    u8  mPad_48[0x74 - 0x48];
};

// Texture names whose palettes a scene model provides.
struct LODTexNameGroup {
    u32 mCount;                // 0x00
    u8  mPad_04[0x10 - 0x04];
    u32 mNameOffsets[1];       // 0x10 mCount entries, from the start of the group
};

// Header of a map LOD file. The offsets count from the start of the file.
struct LODFileHeader {
    enum { MAGIC = 'LODI', SIZE = 0xC00 };

    // name-guess
    enum Flag {
        FLAG_TEX_NAMES = 0x10  // has mTexNameOffset
    };

    u32 mMagic;                // 0x00
    u32 mVersion;              // 0x04
    u32 mFlags;                // 0x08 Flag
    u32 mMdlFileOffset;        // 0x0C ResFile of the models, 0: none
    u8  mPad_10[0x14 - 0x10];
    u32 mSize;                 // 0x14 up to the first block
    u32 mTypeOffset;           // 0x18 LODTypeDesc
    u32 mTypeCount;            // 0x1C
    u32 mStateOffset;          // 0x20 LodStateRec
    u8  mPad_24[0x28 - 0x24];
    u32 mTexSelOffset;         // 0x28 LodTexSel
    u8  mPad_2C[0x30 - 0x2C];
    u32 mElemOffset;           // 0x30 LODElemDesc
    u32 mElemCount;            // 0x34
    u32 mBoxOffset;            // 0x38 LODBoxElem
    u8  mPad_3C[0x40 - 0x3C];
    u32 mTexFileOffset;        // 0x40 ResFile of the textures
    u32 mHasTexFile;           // 0x44
    u32 mTexCoordOffset;       // 0x48
    u8  mPad_4C[0x50 - 0x4C];
    u32 mColorOffset;          // 0x50
    u8  mPad_54[0x58 - 0x54];
    u32 mCurveOffset;          // 0x58 LOD::LODCacheHeader
    u32 mIndTexMtxOffset;      // 0x5C LodIndTexMtxEntry
    u8  mPad_60[0x64 - 0x60];
    u32 mColiOffset;           // 0x64 LODColiRecord
    u32 mAnimOffset;           // 0x68 u16 LODAnimElem index per element, then LODAnimDesc
    u32 mAnimDescCount;        // 0x6C
    u32 mTexNameOffset;        // 0x70 LODTexNameGroup
    u32 mBlocks[2];            // 0x74 offset and size per block (loaded when an element comes near)

    template <typename T> T* getData(u32 offset) { return (T*)((u8*)this + offset); }
};

// Header of a block: like the file, with one draw object.
struct LODBlockHeader {
    u8  mPad_00[0x04];
    u32 mStateOffset;          // 0x04 LodStateRec
    u8  mPad_08[0x0C - 0x08];
    u32 mTexSelOffset;         // 0x0C LodTexSel
    u8  mPad_10[0x14 - 0x10];
    u32 mTexFileOffset;        // 0x14 ResFile of the textures
    u8  mPad_18[0x1C - 0x18];
    u32 mDrawObjOffset;        // 0x1C LOD::LodDrawObject
    u32 mCurveOffset;          // 0x20 LOD::LODCacheHeader
    u32 mIndTexMtxOffset;      // 0x24 LodIndTexMtxEntry

    template <typename T> T* getData(u32 offset) { return (T*)((u8*)this + offset); }
};

// Position, rotation (Euler angles in radians) and scale, in the
// order the animation curves address the nine values.
struct LodTransform {
    nw4r::math::VEC3 mPos;     // 0x00
    nw4r::math::VEC3 mRot;     // 0x0C
    nw4r::math::VEC3 mScale;   // 0x18
};

// Node of a draw object's hierarchy.
struct LodNode {
    // name-guess
    enum Flag {
        FLAG_DRAWN = 0x1,      // something is drawn with it
        FLAG_HAS_MTX = 0x2,
        FLAG_MOVES_COLI = 0x4
    };

    u16 mFlags;                // 0x00 Flag
    u8  mXformType;            // 0x02 sColiXformDispatch index: which values are not at rest
    u8  mMtxSlot;              // 0x03 GX matrix slot
    u16 mParent;               // 0x04 1-based, 0 = none
    u16 mCurveList;            // 0x06 list of the animated values (sLodCurveListOffsets)
    nw4r::math::VEC3 mPos;     // 0x08 added to the animated position
    nw4r::math::VEC3 mRot;     // 0x14 start values of the transform
    nw4r::math::VEC3 mScale;   // 0x20
    Mtx mMtx;                  // 0x2C
    u8  mPad_5C[0x68 - 0x5C];
};

// Collision of a moving element.
struct LODColiRecord {
    // name-guess
    enum Flag {
        FLAG_MOVES = 0x1,      // with a draw object
        FLAG_VISIBILITY = 0x2, // has a visibility curve
        FLAG_LOOP_FRAME = 0x4  // mLoopFrame is set
    };

    u32 mFlags;                // 0x00 Flag
    u32 mCurveList;            // 0x04 list of the visibility curve (sLodCurveListOffsets)
    u16 mTypeIndex;            // 0x08 type whose draw object moves
    u16 mLoopFrame;            // 0x0A start of the looping part
    u8  mPad_0C[0x1C - 0x0C];
};

// Collision side of the records (coli/ColiLodXform.cpp).
void ColiLodBuildRecordMatrix(ml::CMat34* mtx, LodNode* node);
s32 ColiLodLookupRecordBin(const LODColiRecord* record);

// An element that an LODAnimDesc moves.
struct LODAnimElem {
    ml::CMat34 mMtx;           // 0x00
    ml::CVec3 mPos;            // 0x30
    f32 mSpeed;                // 0x3C factor of mAngle (random)
    f32 mTime;                 // 0x40 frame of the cycle (up to LODAnimDesc::mPeriod)
    f32 mAngle;                // 0x44 in degrees

    // updateAnimElements reads both through calls that return the value.
    f32 getSpeed() const { return mSpeed; }
    f32 getTime() const { return mTime; }
};

// Memory of a block. The pool is a list of them; the data follows the header.
struct LODPoolBlock {
    // name-guess
    enum Flag {
        FLAG_USED = 0x1,
        FLAG_LOADED = 0x2
    };

    u32 mFlags;                // 0x00 Flag
    u32 mSize;                 // 0x04 with this header
    LODPoolBlock* mNext;       // 0x08
    u32 field_0xC;             // 0x0C
    u32 mId;                   // 0x10
    u8  mPad_14[0x20 - 0x14];

    u32 getSize() const { return mSize; }
    LODBlockHeader* getData() { return (LODBlockHeader*)(this + 1); }
};

namespace nw4r {
namespace g3d {
class ResFile;
class ResTexPlttInfo;
class ScnProc;
}
}

namespace LOD {

/**
 * Memory and loading of a map LOD file: the file itself, the tables made from
 * it, and the pool its blocks are loaded into when an element comes near.
 * The class name is from RTTI; the member names are guesses.
 */
class LODMemMan : public IWorkEvent {
public:
    // name-guess: loading state (mFlags)
    enum Flag {
        FLAG_CREATED = 0x1,
        FLAG_LOADED = 0x2,
        FLAG_NAME_VALID = 0x4,    // mName is the file that is loaded
        FLAG_LOAD_HEADER = 0x10,  // what is loaded
        FLAG_LOAD_FILE = 0x20,
        FLAG_LOAD_BLOCK = 0x40,
        FLAG_LOAD = 0x70,
        FLAG_READING = 0x10000,
        FLAG_READ_DONE = 0x20000,
        FLAG_GIVEN = 0x40000000   // the file is given from outside, nothing is loaded
    };

    LODMemMan() : mName(true) {
        mData = nullptr;
        mSecondaryData = nullptr;
        mFlags = 0;
        mFile = nullptr;
        mName = "";
    }
    virtual ~LODMemMan() {}
    virtual bool OnFileEvent(CEventFile* evt);

    void initElementBuffers(u32 handle, u32 size);
    void driveArchiveLoadState();
    LODBlockHeader* getOrCreatePoolData(int id);
    static void allocPersistentBuffer(u32 handle, u32 size);
    static void freePersistentBuffer();
    void resetManagerState();
    void cancelFileAndRelease();
    void clearFlagAndResetName();
    void setArchiveReadyFlag();
    u32 getFlags() const { return mFlags; }
    LODFileHeader* getData() const { return mData; }
    void allocSecondaryBuffers(u32 elemCount, u32 typeCount, u32 animCount, u32 texNameCount,
                               LODElem** elems, LODElem*** chains, LODAnimElem** anims,
                               nw4r::g3d::ResTexPlttInfo** texPlttInfos);
    void adjustBufferOffsets(int elemCount, int typeCount, int fileSize);

    static void handleViewUpdate(nw4r::g3d::ScnProc* proc, bool opa);
    static void freeBlock(LODMemMan* memMan, LODBlockHeader* data);
    static void freePoolBlock(LODPoolBlock* list, LODBlockHeader* data);
    static LODBlockHeader* allocatePoolBlock(LODPoolBlock* list, u32 size, int id);
    static LODPoolBlock* findPoolBlockById(LODPoolBlock* list, int id);
    static void markPoolBlockReady(LODPoolBlock* list, LODBlockHeader* data);
    static void initPool(LODPoolBlock* list, u32 size);

private:
    /* 0x04 */ LODFileHeader* mData;  // the file
    /* 0x08 */ u8* mSecondaryData;    // tables made from it (allocSecondaryBuffers)
    /* 0x0C */ LODPoolBlock* mPool;   // first pool block
    /* 0x10 */ u32 pad_10;
    /* 0x14 */ u32 pad_14;
    /* 0x18 */ s32 mPoolSize;
    /* 0x1C */ u32 mDataSize;         // size of the memory at mData, pool included
    /* 0x20 */ u32 mFlags;            // loading state
    /* 0x24 */ LODBlockHeader* mBlock; // block that is being loaded
    /* 0x28 */ u32 mBlockOffset;      // its place in the file
    /* 0x2C */ u32 mBlockSize;
    /* 0x30 */ CFileHandle* mFile;
    /* 0x34 */ ml::FixStr<64> mName;  // path of the file
};

} // namespace LOD
