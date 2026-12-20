// monolib/src/lod/code_80471450.cpp (JP 0x80471450; US text 0x80475420..0x80475E98)
// LODG3dMgr light scales/GX light reload and the LODMemMan pool-block /
// persistent-buffer / archive-load members.
//
// TU boundary evidence (docs/design/float_pool.md 4.1/S5): retail
// .sdata2 0x8066A718..0x8066A728 (1.0f, 0x000000FF, 255.0f) duplicates the
// LODMemMan pool's 1.0f/255 and is used only from initLightScales on; that
// text alone references .rodata 0x80523D90 and .sbss 0x80665830
// (LodMemPersistentBuffer), while everything before it references only
// .sdata2 ..0x8066A714, the vtable and the RTTI name string.

#include <harness_catalog.h>
#include "monolib/lod/UnkClass_8046D144.hpp"
#include "monolib/lod/LODMemMan.hpp"
#include "monolib/mpfsys/UnkClass_80471EC8.hpp"
#include "monolib/util/MemManager.hpp"      // mtl::MemManager
#include "monolib/device/CDeviceFile.hpp"   // CDeviceFile
#include "monolib/work/CEventFile.hpp"      // CEventFile
#include <revolution/GX.h>                  // GXInitLightColor / GXLoadLightObjImm

using LOD::LODChildLight;
using LOD::LODG3dMgr;

// .rodata zeroed reset-name slot ("" seeded into the name buffer by the
// reset/init paths).
extern "C" __declspec(section ".rodata") const char lbl_eu_80523D90[8] = {0};

// .sbss 0x80665830..0x80665860: shared persistent buffer handle and the
// unreferenced slots after it.
int LodMemPersistentBuffer;
u32 lbl_eu_80665834;
mpfsys::UnkClass_80471EC8* sMpfsysDrawState;
u32 lbl_eu_8066583C;
u8* sMpfDrawDataBase;
u8* sDispListPtrTableBase;
nw4r::g3d::ResFile* MpfMapResFile;
Vec* sBillboardCornerTable;
u16* sBillboardTexCoordTable;
s32 MpfTevSetupState;
s16 MpfBoundTextureIndex;
s16 MpfGfxMode;
s16 MpfFogIndex;
u16 gap_10_8066585E_sbss;

// 0x0C-byte element-list header at the shared-buffer base (initElementList).
struct LODElemList {
    LODElem20* mHead;     // 0x00 first element
    u32        mField_4;  // 0x04 payload word (set by the caller)
    LODElem20* mTail;     // 0x08 second element
};

// Buffer at field_0x4: 0x74-byte header followed by a per-id u32 table
// (getOrCreatePoolData reads the two words at id*2 / id*2+1 to size a block).
struct LODBuf74 {
    u8  mPad_00[0x74];     // 0x00..0x73
    u32 mPairs[64];        // 0x74.. per-id u32 table (2 words per id)
};

// ---------------------------------------------------------------------------
// setLightScale: store the halfword param into the base light scale via the
// GQR5 s16 fast cast (retail psq_l f0, 0(r4), 1, qr5 after an sth spill).
#pragma push
#include <revolution/os/OSFastCast.h>
#pragma pop
void LOD::LODG3dMgr::setLightScale(s16 value) {
    mLightScale = __OSs16tof32(&value);
}

// ---------------------------------------------------------------------------
// initLightScales: initialise the high offset scale pair (+0x96C/+0x970) and
// the +0x974 index to -1 (retail store order: 0x970, 0x96C, 0x974).
// ---------------------------------------------------------------------------
void LOD::LODG3dMgr::initLightScales() {
    f32 one = 1.0f;
    mStoredLightScale = one;
    mLightScale = one;
    mLastChildIdx = -1;
}

// ---------------------------------------------------------------------------
// reloadChildGxLights: (re)load the child record's GX light objects.  On a new
// child id the un-used slots are loaded first; then every used slot's colour
// is recomputed from its direction floats (base scale * clamp limit, capped)
// and the light object is re-initialised and loaded.  The manager keeps the
// last-bound child id and the stored scale, so an unchanged repeat load is a
// no-op.
// ---------------------------------------------------------------------------
void LOD::LODG3dMgr::reloadChildGxLights(int childIdx) {
    if (childIdx == -1) return;
    LODChildLight* p = &mChildLights[childIdx];
    if (p->mSlotCount == 0) return;
    if (childIdx == mLastChildIdx) {
        if (mStoredLightScale == mLightScale) return;
    } else {
        int i;
        for (i = 0; i < p->mSlotCount; i++) {
            if (!(p->mUsedMask & (1 << i))) {
                GXLoadLightObjImm(&p->mLightObjs[i], (GXLightID)(1 << i));
            }
        }
    }
    // Retail order: load the base scale, store the child id, load the clamp
    // limit, store the scale, i = 0, load the base colour, then the hoisted
    // shift-one.
    f32 scale = mLightScale;
    mLastChildIdx = childIdx;
    f32 limit = 255.0f;
    mStoredLightScale = scale;
    int i = 0;
    GXColor baseColor = {0, 0, 0, 255};
    for (; i < p->mSlotCount; i++) {
        if (p->mUsedMask & (1 << i)) {
            f32 c0 = mLightScale * (limit * p->mDirScales[i][0]);
            f32 c1 = mLightScale * (limit * p->mDirScales[i][1]);
            f32 c2 = mLightScale * (limit * p->mDirScales[i][2]);
            if (c0 > limit) c0 = limit;
            if (c1 > limit) c1 = limit;
            if (c2 > limit) c2 = limit;
            GXColor color = baseColor;
            color.r = (u8)c0;
            color.g = (u8)c1;
            color.b = (u8)c2;
            GXInitLightColor(&p->mLightObjs[i], color);
            GXLoadLightObjImm(&p->mLightObjs[i], (GXLightID)(1 << i));
        }
    }
}

// ---------------------------------------------------------------------------
// allocatePoolBlock: walk the 0x20-strided block list and carve a free block of
// `size` (+0x20 header) out of the first block whose flag bit 0 is set and
// whose capacity fits.  The block is marked, its tail split off as a new
// block when at least 10240 bytes remain, and a pointer past the header is
// returned.
// ---------------------------------------------------------------------------
u8* LOD::LODMemMan::allocatePoolBlock(LODPoolBlock* head, u32 size, int id) {
    LODPoolBlock* cur = head;
    s32 end = (s32)size + 32;
    while (cur) {
        u32 fl = cur->mFlags;
        if (!(fl & 1)) {
            if ((s32)cur->mSize >= end) {
                cur->mFlags = fl | 1;
                cur->field_0xC = 0;
                cur->mId = (u32)id;
                s32 rem = (s32)cur->mSize - end;
                if (rem >= 10240) {
                    cur->mSize = (u32)end;
                    LODPoolBlock* nb = (LODPoolBlock*)((u8*)cur + end);
                    nb->mFlags = 0;
                    nb->mSize = (u32)rem;
                    nb->mNext = cur->mNext;
                    cur->mNext = nb;
                }
                return (u8*)&cur[1];
            }
        }
        cur = cur->mNext;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// mergeElementList: walk the element list (head at +0x8) and merge the element
// whose +0x20 pointer equals `target` into the previous element: the flag
// word is cleared when there is no previous element, otherwise (previous
// element's flag bit 0 set) the previous element absorbs the target's +0x4
// value and skips it via +0x8.
// ---------------------------------------------------------------------------
void LOD::LODMemMan::mergeElementList(LODElem20* list, u32 target) {
    u32* cur = (u32*)list;
    u32* prev = 0;
    while (cur) {
        if ((u32)&cur[8] == target) {
            cur[0] = 0;
            if (prev == 0) {
                return;
            }
            if ((prev[0] & 1) != 0) {
                return;
            }
            // Read the merge pair in retail load order (cur[1] before prev[1]):
            // the volatile pins the source order (MWCC_CASES sfmps_pesfn
            // load-pair rule - one-time state reads, no aliasing writes in
            // scope), and declaring vp first makes the allocator land prev's
            // word in r0 so the sum reuses it (add r0,r4,r0 like retail).
            u32 vp;
            u32 vc = *(volatile u32*)&cur[1];
            vp = *(volatile u32*)&prev[1];
            prev[1] = vc + vp;
            prev[2] = cur[2];            return;
        }
        prev = cur;
        cur = (u32*)cur[2];
    }
}

// ---------------------------------------------------------------------------
// findPoolBlockById: walk the 0x20-strided block list and return the first block
// whose flag bit 0 is set and whose id matches, or null.
// ---------------------------------------------------------------------------
LODPoolBlock* LOD::LODMemMan::findPoolBlockById(LODPoolBlock* head, int id) {
    LODPoolBlock* cur = head;
    while (cur) {
        if ((cur->mFlags & 1) && id == (int)cur->mId) {
            return cur;
        }
        cur = cur->mNext;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// markPoolBlockReady: walk the 0x20-strided block list; the block whose data area
// (+0x20) matches `target` and whose flag bit 0 is set gets bit 1 set.
// ---------------------------------------------------------------------------
void LOD::LODMemMan::markPoolBlockReady(LODPoolBlock* list, u32 target) {
    LODPoolBlock* cur = list;
    while (cur) {
        if ((cur->mFlags & 1) && (u32)&cur[1] == target) {
            cur->mFlags |= 2;
            return;
        }
        cur = cur->mNext;
    }
}

// ---------------------------------------------------------------------------
// initElementList: initialise the element-list head/tail links and buffer slot.
// Auto-inline off so callers emit a real tail call (retail `b`).
// ---------------------------------------------------------------------------
void LOD::LODMemMan::initElementList(LODElemList* head, u32 arg) {
    head->mHead = 0;
    head->mTail = 0;
    head->mField_4 = arg;
}

// ---------------------------------------------------------------------------
// allocPersistentBuffer: release the shared persistent buffer (LodMemPersistentBuffer) if
// present (retail keeps a redundant inner null-check doubling the beq), then
// allocate a fresh 32-aligned block from `handle` into it.
// ---------------------------------------------------------------------------
void LOD::LODMemMan::allocPersistentBuffer(u32 handle, u32 size) {
    int old = LodMemPersistentBuffer;
    if (old != 0) {
        if (old != 0) {
            mtl::MemManager::deallocate((void*)old);
            LodMemPersistentBuffer = 0;
        }
    }
    LodMemPersistentBuffer = (int)mtl::MemManager::allocate_head(handle, size, 0x20);
}

// ---------------------------------------------------------------------------
// freePersistentBuffer: release the shared persistent buffer (LodMemPersistentBuffer) and
// clear it (retail keeps a redundant inner null-check doubling the beq).
// ---------------------------------------------------------------------------
void LOD::LODMemMan::freePersistentBuffer() {
    int old = LodMemPersistentBuffer;
    if (old != 0) {
        if (old != 0) {
            mtl::MemManager::deallocate((void*)old);
        }
    }
    LodMemPersistentBuffer = 0;
}

// ---------------------------------------------------------------------------
// initElementBuffers: (re)initialise the element buffer.  The secondary buffer
// (+0x8) is released first, then - when `size` is nonzero - the element
// buffer (+0x4) is either adopted from the shared persistent buffer
// (LodMemPersistentBuffer) or freshly allocated from `handle`; a zero size only
// releases the element buffer.  The tail re-seeds the name string and flags
// exactly like resetManagerState.
// ---------------------------------------------------------------------------
void LOD::LODMemMan::initElementBuffers(u32 handle, u32 size) {
    if (mSecondaryData) {
        if (mSecondaryData) {
            mtl::MemManager::deallocate(mSecondaryData);
            mSecondaryData = 0;
        }
    }
    if (size != 0) {
        if (LodMemPersistentBuffer != 0) {
            mData = (u8*)LodMemPersistentBuffer;
        } else {
            if (mData) {
                if (mData) {
                    mtl::MemManager::deallocate(mData);
                    mData = 0;
                }
            }
            mData = (u8*)mtl::MemManager::allocate_head(handle, size, 0x20);
        }
    } else {
        if (mData) {
            if (mData) {
                mtl::MemManager::deallocate(mData);
                mData = 0;
            }
        }
    }
    // Two-step local alias forces MWCC to materialise the full string
    // address into r31 up front (lis@ha + addi@l adjacent) and reuse it via
    // mr for both calls (same recipe as clearFlagAndResetName).
    const char* src = (const char*)&lbl_eu_80523D90;
    const char* name = src;
    mElementList = 0;
    mFlags = 1;
    mView_1C = (u8*)size;
    mFile = 0;
    mName = name;
}

// ---------------------------------------------------------------------------
// resetManagerState: reset the manager.  The element buffers are released back to
// the MemManager only while the global reset flag is clear (retail keeps a
// redundant inner null-check that MWCC emits as a doubled beq), the file
// handle is cancelled, and the reset-time name string is re-seeded into +0x34
// with its length recorded at +0x74.
// ---------------------------------------------------------------------------
void LOD::LODMemMan::resetManagerState() {
    if (LodMemPersistentBuffer == 0) {
        if (mData) {
            if (mData) {
                mtl::MemManager::deallocate(mData);
                mData = 0;
            }
        }
    } else {
        mData = 0;
    }
    if (mSecondaryData) {
        if (mSecondaryData) {
            mtl::MemManager::deallocate(mSecondaryData);
            mSecondaryData = 0;
        }
    }
    if (mFile) {
        CDeviceFile::cancel(mFile);
        mFile = 0;
    }
    mElementList = 0;
    mFlags = 0;
    const char* name = static_cast<const char*>(
        static_cast<const void*>(lbl_eu_80523D90));
    // Reset-name re-seed.  NOTE (open item): retail coalesces &lbl_eu_80523D90
    // into r31 (lis@ha + addi@l adjacent, reused via mr); the Wii backend
    // always splits it (ha-base in r31 + per-use @l folds), one instruction
    // short - the documented adx_fsvr lis/addi coalescing ceiling.
    mName = name;
}

// ---------------------------------------------------------------------------
// cancelFileAndRelease: cancel the file handle at +0x30, clear flag bits of +0x20
// (mask 0xFFFCFF8D), then release the +0x8 buffer (retail keeps a redundant
// inner null-check doubling the beq).
// ---------------------------------------------------------------------------
void LOD::LODMemMan::cancelFileAndRelease() {
    if (mFile) {
        CDeviceFile::cancel(mFile);
        mFile = 0;
    }
    mFlags &= 0xFFFCFF8D;
    if (mSecondaryData) {
        if (mSecondaryData) {
            mtl::MemManager::deallocate(mSecondaryData);
            mSecondaryData = 0;
        }
    }
}

// ---------------------------------------------------------------------------
// clearFlagAndResetName: clear flag bit 2 of the +0x20 word, then re-seed the reset-
// time name string: store strlen(lbl_eu_80523D90) into +0x74 and copy the
// string into +0x34 (retail hoists the string address into r31 up front).
// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
// clearFlagAndResetName: clear flag bit 2 of the +0x20 word, then re-seed the reset-
// time name string: store strlen(lbl_eu_80523D90) into +0x74 and copy the
// string into +0x34 (retail hoists the string address into r31 up front).
// ---------------------------------------------------------------------------
void LOD::LODMemMan::clearFlagAndResetName() {
    const char* src = (const char*)&lbl_eu_80523D90;
    const char* name = src;
    mFlags &= ~4u;
    mName = name;
}

// ---------------------------------------------------------------------------
// allocSecondaryBuffers: (re)allocate the object's secondary buffer to hold `count20`
// 0x20-byte elements, `count48` 0x48-byte descriptors and a count4*4-byte
// table (0x20-aligned), followed by `count18` 0x18-byte records.  The old
// buffer is released first; the output pointers receive the base and the
// sub-region offsets.
// ---------------------------------------------------------------------------
void LOD::LODMemMan::allocSecondaryBuffers(u32 count20, u32 count18, u32 count48,
                                           u32 count4, u8** outBase, u8** out18,
                                           u8** out48, u8** out4) {
    u32 size20 = count20 * 0x20;
    u32 size48 = count48 * 0x48;
    u8* old = mSecondaryData;
    u32 base;
    u32 offset18;
    u32 ofs;
    base = size20 + size48 + count4 * 4;
    base += 0x20 - (base & 0x1F);
    offset18 = base;
    base += count18 * 0x18;
    base += 0x20 - (base & 0x1F);
    if (old != 0) {
        if (old != 0) {
            mtl::MemManager::deallocate(old);
            mSecondaryData = 0;
        }
    }
    mSecondaryData = (u8*)mtl::MemManager::allocate_head(
        mtl::MemManager::getHandleMEM1(), base, 0x20);
    memset(mSecondaryData, 0, base);
    *outBase = mSecondaryData;
    ofs = size20;
    if (count48 != 0) {
        *out48 = mSecondaryData + size20;
        ofs += size48;
    }
    if (count4 != 0) *out4 = mSecondaryData + ofs;
    *out18 = mSecondaryData + offset18;
}

// ---------------------------------------------------------------------------
// adjustBufferOffsets: when the +0x4 buffer is present, adjust the +0xC and +0x18
// offsets by `delta` and tail-call initElementList with the new base.
// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
// adjustBufferOffsets: when the +0x4 buffer is present, adjust the +0xC and +0x18
// offsets by `delta` (retail: r4 = this->field_0x1C reload, r6 = delta; r5 is
// an unused caller-leftover) and tail-call initElementList with the new base
// and the remaining size.
// ---------------------------------------------------------------------------
void LOD::LODMemMan::adjustBufferOffsets(int unk, int unused, int delta) {
    if (mData != 0) {
        int rem = (int)mView_1C - delta;
        mElementList = mData + delta;
        mCount_18 = rem;
        LOD::LODMemMan::initElementList((LODElemList*)(mData + delta), (u32)rem);
    }
}

// ---------------------------------------------------------------------------
// getOrCreatePoolData: find the pool block tagged with `id`.  A ready block
// (flag bit 1) returns its data area; an allocated-but-unready block returns
// null.  When no block exists yet, a new one is carved from the pool with the
// size recorded in the field_0x4 size table and the bookkeeping stored in
// field_0x24..0x2C.
// ---------------------------------------------------------------------------
u8* LOD::LODMemMan::getOrCreatePoolData(int id) {
    LODPoolBlock* block = LOD::LODMemMan::findPoolBlockById((LODPoolBlock*)mElementList, id);
    if (block != 0) {
        // Ready bit set: hand back the data area behind the block header.
        if (!(block->mFlags & 2)) return 0;
        return (u8*)&block[1];
    }
    if (!(mFlags & 0x70)) {
        int id2 = id * 2;
        LODBuf74* buf = (LODBuf74*)mData;
        u32* arr = buf->mPairs;
        // Retail re-reads arr[id2+1] for the mBlockSize store rather than
        // reusing the allocator size argument.
        u8* data = LOD::LODMemMan::allocatePoolBlock((LODPoolBlock*)mElementList, arr[id2 + 1], id);
        if (data != 0) {
            mBlock = data;
            mBlockOffset = arr[id2];
            mBlockSize = arr[id2 + 1];
            mFlags |= 0x40;
        }
    }
    return 0;
}

// retail: lwz r3,0xC(r3); b mergeElementList -- delegates to the element-list
// header stored at +0xC of the LODMemMan.
void LOD::LODMemMan::delegateMergeToSub(LOD::LODMemMan* manager, u32 target) {
    LOD::LODMemMan::mergeElementList((LODElem20*)manager->mElementList, target);
}

void LOD::LODMemMan::setArchiveReadyFlag() {
    mFlags |= 0x40000000;
}

// CDeviceFile archive header read through LODMemMan.field_0x4 (driveArchiveLoadState).
struct LODArchiveHdr {
    u32 mMagic;      // 0x00 "LODI"
    u32 mVersion;    // 0x04
    u8  mPad_08[0x14 - 0x08];
    u32 mSize;       // 0x14
    u8  mPad_18[0xC00 - 0x18];
    u8  mPayload[1]; // +0xC00 archive payload
};

// ---------------------------------------------------------------------------
// driveArchiveLoadState: drive the archive load state machine via the field_0x20 flag
// bits.  Each of the three phases (data/file/entry) is gated by a bit pair;
// when the archive-file bit is clear the object issues a read job through
// CDeviceFile and marks the bit, and when both bits are set it advances the
// phase mask instead.
// ---------------------------------------------------------------------------
void LOD::LODMemMan::driveArchiveLoadState() {
    u32 flags = mFlags;
    if (flags & 0x80000000u) return;
    if (flags & 0x40000000u) return;
    if (!(flags & 0x70)) return;
    if (flags & 0x10) {
        if (flags & 0x10000) {
            if (flags & 0x20000) {
                mFlags = (flags & ~0x30010u) | 0x20;
            }
        } else {
            mFlags = flags | 0x10000;
            mFile = CDeviceFile::readCommonArchiveFile(
                (mtl::ALLOC_HANDLE)mData, mName.c_str(), (IWorkEvent*)this, 0, 0xC00);
        }
    }
    flags = mFlags;
    if (flags & 0x20) {
        if (flags & 0x10000) {
            if (flags & 0x20000) {
                mFlags = (flags & ~0x30020u) | 0x6;
            }
        } else {
            mFlags = flags | 0x10000;
            LODArchiveHdr* hdr = (LODArchiveHdr*)mData;
            if (hdr->mMagic == 0x4C4F4449u && hdr->mVersion >= 0x3ED) {
                mFile = CDeviceFile::readCommonArchiveFile(
                    (mtl::ALLOC_HANDLE)hdr->mPayload, mName.c_str(), (IWorkEvent*)this,
                    0xC00, hdr->mSize - 0xC00);
            } else {
                if (mFile) {
                    CDeviceFile::cancel(mFile);
                    mFile = 0;
                }
                mFlags &= ~0x30072u;
                if (mSecondaryData) {
                    if (mSecondaryData) {
                        mtl::MemManager::deallocate(mSecondaryData);
                        mSecondaryData = 0;
                    }
                }
            }
        }
    }
    flags = mFlags;
    if (flags & 0x40) {
        if (flags & 0x10000) {
            if (flags & 0x20000) {
                mFlags = flags & ~0x30040u;
                LOD::LODMemMan::markPoolBlockReady((LODPoolBlock*)mElementList, (u32)mBlock);
            }
        } else {
            mFlags = flags | 0x10000;
            mFile = CDeviceFile::readCommonArchiveFile(
                (u32)mBlock, mName.c_str(), (IWorkEvent*)this, mBlockOffset, mBlockSize);
        }
    }
}

bool LOD::LODMemMan::OnFileEvent(CEventFile* evt) {
    // File-event hook: when the event carries the currently adopted file
    // handle, clear the handle and set the in-use flag on the existing word.
    CFileHandle* current = mFile;
    if (current == evt->mFileHandle) {
        u32 flags = mFlags;
        mFile = 0;
        mFlags = flags | 0x20000;
    }
    return true;
}
