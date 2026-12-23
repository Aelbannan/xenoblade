#include "monolib/device/CFileHandle.hpp"
#include "monolib/core/CRsrc.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/IWorkEvent.hpp"

CFileHandle::CFileHandle(const char* pPath, mtl::ALLOC_HANDLE allocHandle, IWorkEvent* pEvent)
    : mFlags(0) {
    init(0);
    unk14 = allocHandle;
    mName = pPath;
    mEvent = pEvent;
}

CFileHandle::CFileHandle(const char* pPath, void* pBuffer, IWorkEvent* pEvent) : mFlags(0) {
    init(1);
    mData = static_cast<u8*>(pBuffer);
    mDest = static_cast<u8*>(pBuffer);
    mName = pPath;
    mEvent = pEvent;
}

// Frees the file buffer unless it went to the caller through mOutData.
inline void CFileHandle::releaseBuffer() {
    if (mData != nullptr && mOutData == nullptr) {
        if (unk0 == 2) {
            // The resource cache may own the buffer.
            if (!CRsrc::releaseCache(mData) && mData != nullptr) {
                delete mData;
                mData = nullptr;
            }
        } else if (mData != nullptr) {
            delete mData;
            mData = nullptr;
        }
    }
}

CFileHandle::~CFileHandle() {
    if (unk0 == 2 || unk0 == 0) {
        releaseBuffer();
    }
}

void CFileHandle::init(int type) {
    unk0 = type;
    mLength = 0;
    mData = nullptr;
    mDest = nullptr;
    unk10 = 0;
    unk14 = mtl::INVALID_HANDLE;
    mFallbackHandles[0] = mtl::INVALID_HANDLE;
    mFallbackHandles[1] = mtl::INVALID_HANDLE;
    mFallbackHandles[2] = mtl::INVALID_HANDLE;
    mFallbackHandles[3] = mtl::INVALID_HANDLE;
    mEvent = nullptr;
    unkC = 0;
    unk2C = 0;
    mOutData = nullptr;
    mOutLength = nullptr;
    mReadOffset = 0;
    unk40[0] = 0;
    unk40[1] = 0;
    unk4C[0] = 0;
    unk4C[1] = 0;
    mPriority = 4;
    unk4C[2] = 0;
    mFlags = 0;
}

void CFileHandle::addFallbackHandle(unsigned long handle) {
    for (int i = 0; i < 4; i++) {
        if (mFallbackHandles[i] == mtl::INVALID_HANDLE) {
            mFallbackHandles[i] = handle;
            return;
        }
    }
}

// Rounds size up to a multiple of unit.
static inline u32 roundUp(u32 size, u32 unit) {
    u32 rem = size % unit;
    if (rem != 0) {
        size = size + unit - rem;
    }
    return size;
}

inline void CFileHandle::setBuffer(void* data, u32 size, u32 allocSize) {
    mLength = size;
    mData = (u8*)data;
    mDest = (u8*)data;
    unkC = allocSize;
}

// Flags: 2 = allocate from the tail, 4 = optimal fit, 8 = allocation failed.
inline void CFileHandle::allocBuffer(const mtl::ALLOC_HANDLE& handle, u32 size, u32 align, int unit) {
    mtl::MemManager::setOptimalAlloc((mFlags & 4) != 0);
    if (mFlags & 2) {
        setBuffer(mtl::MemManager::allocate_tail(handle, roundUp(size, unit), align), size,
                  roundUp(size, unit));
    } else {
        setBuffer(mtl::MemManager::allocate_head(handle, roundUp(size, unit), align), size,
                  roundUp(size, unit));
    }
    if (mData == nullptr) {
        mFlags |= 8;
    } else {
        mFlags &= ~8;
    }
    mtl::MemManager::setOptimalAlloc(false);
}

// Replaces the file buffer by one that holds size bytes.
void CFileHandle::destroy(u32 size, u32 align, int unit) {
    switch (unk0) {
    case 0:
    case 2: {
        releaseBuffer();

        // Use the first heap with room for the file, else MEM2.
        mtl::ALLOC_HANDLE handle = unk14;
        if (mtl::MemManager::getMaxAllocSize(handle) <= size + 0x100) {
            for (int i = 0; i < 4; i++) {
                handle = mFallbackHandles[i];
                if (handle != mtl::INVALID_HANDLE &&
                    mtl::MemManager::getMaxAllocSize(handle) > size + 0x100) {
                    break;
                }
            }
            if (handle == mtl::INVALID_HANDLE) {
                handle = mtl::MemManager::getHandleMEM2();
            }
        }
        allocBuffer(handle, size, align, unit);
        return;
    }
    case 1:
        break;
    case 4:
        allocBuffer(unk14, size, align, unit);
    default:
        return;
    }
    mLength = size;
    unkC = unit;
}

int CFileHandle::advanceReadProgress(int size) {
    unk10 += size;
    return 1;
}

bool CFileHandle::call(CBM cbm) {
    if (cbm == CBM_3 || cbm == CBM_5) {
        if (mOutData != nullptr) *mOutData = 0;
        if (mOutLength != nullptr) *mOutLength = -1;
    } else if (cbm == CBM_1 || cbm == CBM_4) {
        if (mOutData != nullptr) *mOutData = (s32)mDest;
        if (mOutLength != nullptr) *mOutLength = mLength;
    }
    if (mEvent != nullptr) {
        CEventFile event(cbm, this);
        return mEvent->OnFileEvent(&event);
    }
    return false;
}

bool CFileHandle::checkExistRsrc(CBM cbm) {
    if (unk0 == 2 && CRsrc::getRsrc(unk14) != nullptr) {
        void* data;
        unsigned int length;
        if (CRsrc::getRsrc(unk14)->isExistFile(mName.c_str(), &data, &length)) {
            u32 fileLength = length;
            mDest = (u8*)data;
            unkC = mLength = fileLength;
            mData = nullptr;
            call(cbm);
            return true;
        }
    }
    return false;
}

void* CFileHandle::getRsrc() const { return CRsrc::getRsrc(unk14); }
