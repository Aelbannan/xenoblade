#pragma once
#include <types.h>
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/util/FixStr.hpp"

struct CEventFile;
struct CFileHandle;
struct CScn;
struct LODElemList;
struct LODChildDesc;

// LOD element and pool-block records shared by the LODMemMan.cpp and
// code_80471450.cpp TUs.
// 0x20-byte LOD element.  The flag word at 0x0 is the embedded
// UnkClass_8046A530 view (checkLodFlagState is called with the element pointer).
// The element also participates in an index-linked list: +0x16 holds the next
// element index (sentinel sLodLinkSentinel), +0x1A the element's own index,
// and +0x1C/+0x1E/+0x1F are per-element byte state.
struct LODElem20 {
    u32 field_0x0;                 // 0x00 flag word (UnkClass_8046A530 view)
    f32 field_0x4;                 // 0x04 active value
    f32 field_0x8;                 // 0x08 cached value
    s16 field_0xC;                 // 0x0c LOD distance value
    s16 field_0xE;                 // 0x0e LOD kind (0xff = no kind)
    u8  mPad_10[0x16 - 0x10];      // 0x10..0x15
    u16 field_0x16;                // 0x16 next element index (list link)
    u16 field_0x18;                // 0x18 resolved type index
    s16 field_0x1A;                // 0x1a own element index (list link)
    u8  field_0x1C;                // 0x1c
    u8  field_0x1D;                // 0x1d
    u8  field_0x1E;                // 0x1e
    u8  field_0x1F;                // 0x1f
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
 * IWorkEvent) belongs to this object's vtable (retail .data 0x8056DB08).
 *
 * It is embedded at LOD::UnkClass_8046D144 +0xA44 and drives the asynchronous
 * archive read (CDeviceFile callbacks + OnFileEvent) and the per-id pool
 * block bookkeeping.  Its low fields have nothing to do with the enclosing
 * manager's fields at the same offsets - the two objects are distinct.
 */
class LODMemMan : public IWorkEvent {
public:
    LODMemMan();
    virtual ~LODMemMan();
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

    static void registerChildSlot(UnkClass_8046D144* memMan, ::LODChildDesc* desc,
                                  u8* mtx, int index);
    static void handleViewUpdate(nw4r::g3d::ScnProc* proc, int param);
    static int bindResMdl(UnkClass_8046D144* memMan, CScn* archive, u32 mdlIdx,
                          u32 packed, const f32* mtxSrc);
    static s32 acquireResFileSlot(UnkClass_8046D144* memMan,
                                  UnkClass_8046D144* pool, s32 id, s32* out);
    static int bindModelToSlot(UnkClass_8046D144* memMan, CScn* archive,
                               nw4r::g3d::ResFile* resFile, u32 id, int mdlIdx,
                               const f32* mtxSrc);
    static void delegateMergeToSub(LODMemMan* memMan, u32 target);
    static void mergeElementList(LODElem20* list, u32 target);
    static u8* allocatePoolBlock(LODPoolBlock* memMan, u32 size, int id);
    static LODPoolBlock* findPoolBlockById(LODPoolBlock* memMan, int id);
    static void markPoolBlockReady(LODPoolBlock* list, u32 target);
    static void initElementList(LODElemList* head, u32 arg);

private:
    /* 0x04 */ u8* mData;            // archive header / element data buffer
    /* 0x08 */ u8* mSecondaryData;   // secondary (element-record) buffer
    /* 0x0C */ u8* mElementList;     // element-list header (pool block list)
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
