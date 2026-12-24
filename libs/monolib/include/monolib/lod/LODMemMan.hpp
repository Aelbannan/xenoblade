#pragma once
#include <types.h>
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"

class CEventFile;
class CFileHandle;
class CScn;
class CLight;

// LOD element and pool-block records shared by the LODMemMan.cpp and
// code_80471450.cpp TUs.
// 0x20-byte LOD element.  The element also participates in an index-linked list: +0x16 holds the next
// element index (sentinel sLodLinkSentinel), +0x1A the element's own index,
// and +0x1C/+0x1E/+0x1F are per-element byte state.
struct LODElem20 {
    u32 field_0x0;                 // 0x00 flag word (checkLodFlagState)
    f32 field_0x4;                 // 0x04 active value
    f32 field_0x8;                 // 0x08 cached value
    s16 field_0xC;                 // 0x0c LOD distance value
    s16 field_0xE;                 // 0x0e LOD kind (0xff = no kind)
    s16 mLinks[3];                 // 0x10 next element index, one per draw chain
    u16 field_0x16;                // 0x16 next element index (list link)
    s16 field_0x18;                // 0x18 resolved type index
    s16 field_0x1A;                // 0x1a own element index (list link)
    u8  field_0x1C;                // 0x1c
    u8  field_0x1D;                // 0x1d
    u8  field_0x1E;                // 0x1e
    u8  field_0x1F;                // 0x1f

    void checkLodFlagState();
};

// 0x48-byte LOD descriptor of one element (also LodDrawRecords48): where the
// element is drawn, its size, and what gates the per-element updates.
struct LODElem48 {
    ml::CVec3 mPos;                // 0x00 base position
    f32 mMtx[9];                   // 0x0c local rotation, row by row
    f32 field_0x30;                // 0x30 billboard width scale
    f32 field_0x34;                // 0x34 billboard height scale
    f32 field_0x38;                // 0x38 culling radius
    s16 field_0x3C;                // 0x3c depth scale (setLodDepthScale)
    u16 field_0x3E;                // 0x3e
    u16 field_0x40;                // 0x40 element id
    u16 field_0x42;                // 0x42 enabled flag (nonzero)
    u16 field_0x44;                // 0x44 flag bits (bit 1: byte param, bit 5: matrix table, bit 6: ps source)
    u8  field_0x46;                // 0x46 byte parameter
    u8  field_0x47;                // 0x47 record index into the +0x98 array
};

// 0x18-byte LOD type descriptor (LOD::UnkClass_8046D144::field_0x94, LodDrawRecords18).  The u16
// at +0x04 gates the element-chain link bits; the f32 at +0x10 is the
// distance threshold used by linkElementToChains.
struct LODTypeDesc18 {
    u32 field_0x0;       // 0x00 resource index, or offset of the draw object in the shared buffer
    u16 mFlags;          // 0x04
    u16 field_0x6;       // 0x06 kind (1: direct model, 0x8000 flag on +4: ResFile)
    u8  mPad_08[0x0C - 0x08];
    f32 field_0xC;       // 0x0C activation distance
    f32 mThreshold;      // 0x10
    u8  mPad_14[0x18 - 0x14];
};

// 0x48-byte record of one animated element (also LodMatrixDataTable): the
// matrix it is drawn with and the state updateLodFrame animates.
struct LODOut48 {
    ml::CMat34 mMtx;           // 0x00 world matrix
    ml::CVec3 mPos;            // 0x30 world position
    f32 field_0x3C;            // 0x3c speed factor of field_0x44 (random)
    f32 field_0x40;            // 0x40 time in the cycle (up to LODDesc74::field_0x44)
    f32 field_0x44;            // 0x44 rotation angle in degrees

    // name-guesses. updateLodFrame reads both through calls that return the value.
    f32 getSpeed() const { return field_0x3C; }
    f32 getTime() const { return field_0x40; }
};

// 0x20-byte pool block (allocatePoolBlock / findPoolBlockById list node).
struct LODPoolBlock {
    u32 mFlags;              // 0x00 (bit 0: in use, bit 1: ready)
    u32 mSize;               // 0x04
    LODPoolBlock* mNext;     // 0x08
    u32 field_0xC;           // 0x0C
    u32 mId;                 // 0x10
    u32 field_0x14;          // 0x14 block size (acquireResFileSlot checks alignment)
    u8  mPad_18[0x20 - 0x18];// 0x18..0x1F

    u32 getSize() const { return mSize; }
};

namespace nw4r {
namespace g3d {
class ResFile;
class ScnProc;
}
}

namespace LOD {

class UnkClass_8046D144;

/**
 * LOD file / element-pool manager.  0x78 bytes, IWorkEvent-derived; the retail
 * RTTI record at 0x80663848 (name string "LOD::LODMemMan", base list
 * IWorkEvent) belongs to this object's vtable (retail .data 0x8056DB08), which
 * code_80471450.cpp emits with OnFileEvent, the first out-of-line virtual.
 *
 * It is embedded at LOD::UnkClass_8046D144 +0xA44 and drives the asynchronous
 * archive read (CDeviceFile callbacks + OnFileEvent) and the per-id pool
 * block bookkeeping.  Its low fields have nothing to do with the enclosing
 * manager's fields at the same offsets - the two objects are distinct.
 */
class LODMemMan : public IWorkEvent {
public:
    LODMemMan();
    virtual ~LODMemMan() {}
    virtual bool OnFileEvent(CEventFile* evt);

    void initElementBuffers(u32 handle, u32 size);
    void driveArchiveLoadState();
    u8* getOrCreatePoolData(int id);
    static void allocPersistentBuffer(u32 handle, u32 size);
    static void freePersistentBuffer();
    void resetManagerState();
    void cancelFileAndRelease();
    void clearFlagAndResetName();
    void setArchiveReadyFlag();
    u32 getFlags() const { return mFlags; }
    u8* getData() const { return mData; }
    void allocSecondaryBuffers(u32 count20, u32 count18, u32 count48,
                               u32 count4, u8** outBase, u8** out18,
                               u8** out48, u8** out4);
    void adjustBufferOffsets(int unused, int unused2, int delta);

    static void handleViewUpdate(nw4r::g3d::ScnProc* proc, int param);
    static void delegateMergeToSub(LODMemMan* memMan, u32 target);
    static void freePoolBlock(LODPoolBlock* list, u32 target);
    static u8* allocatePoolBlock(LODPoolBlock* memMan, u32 size, int id);
    static LODPoolBlock* findPoolBlockById(LODPoolBlock* memMan, int id);
    static void markPoolBlockReady(LODPoolBlock* list, u32 target);
    static void initPool(LODPoolBlock* list, u32 size);

private:
    /* 0x04 */ u8* mData;            // archive header / element data buffer
    /* 0x08 */ u8* mSecondaryData;   // secondary (element-record) buffer
    /* 0x0C */ LODPoolBlock* mPool;  // first pool block
    /* 0x10 */ u32 field_0x10;        // (not used by the matched functions)
    /* 0x14 */ u32 field_0x14;        // (not used by the matched functions)
    /* 0x18 */ s32 mCount_18;        // element count
    /* 0x1C */ u8* mView_1C;         // view pointer
    /* 0x20 */ u32 mFlags;           // archive/state flag word
    /* 0x24 */ u8* mBlock;           // allocated pool block
    /* 0x28 */ u32 mBlockOffset;     // size-table offset of mBlock
    /* 0x2C */ u32 mBlockSize;       // size-table size of mBlock
    /* 0x30 */ CFileHandle* mFile;   // archive file handle
    /* 0x34 */ ml::FixStr<64> mName; // archive name string
};

} // namespace LOD
