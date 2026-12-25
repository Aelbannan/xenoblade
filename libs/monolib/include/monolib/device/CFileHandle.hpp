#pragma once

#include <types.h>
#include "monolib/util.hpp"
#include "monolib/monolib_types.hpp"

class IWorkEvent;
class CRsrc;

// size: 0x1A8. Created on the work heap by CDeviceFile's read functions.
class CFileHandle {
public:
    enum Type {
        TYPE_ALLOC = 0,  // allocates a buffer from mAllocHandle or a fallback
        TYPE_BUFFER = 1, // reads into the caller's buffer
        TYPE_RSRC = 2,   // like TYPE_ALLOC, the buffer goes into the resource cache
        TYPE_4 = 4       // allocates from mAllocHandle only
    };
    enum Flag {
        FLAG_RANGE = 1,        // reads a part of the file
        FLAG_TAIL = 2,         // allocate from the tail of the region
        FLAG_OPTIMAL = 4,      // allocate from the best fitting block
        FLAG_ALLOC_FAILED = 8
    };

    int mType;              //0x00
    u8* mData;              //0x04 (loaded file buffer)
    u8* mDest;              //0x08 (loaded file; stays when mData is taken)
    u32 mAllocSize;         //0x0C
    int mReadSize;          //0x10 (bytes read so far)
    u32 mAllocHandle;       //0x14 (a CRsrc work id for TYPE_RSRC)
    u32 mFallbackHandles[4]; //0x18
    IWorkEvent* mEvent;     //0x28 (event receiver)
    u32 unk2C;              //0x2C
    s32* mOutData;          //0x30
    s32* mOutLength;        //0x34
    u32 mReadOffset;        //0x38
    u32 mLength;            //0x3C
    u32 unk40[2];           //0x40
    u32 mPriority;          //0x48 (current request id / priority)
    u32 unk4C[3];           //0x4C
    u32 mFlags;             //0x58
    ml::FixStr<256> mName;  //0x5C (full request path)
    ml::FixStr<32> mRsrcPath; //0x160 (passed to CRsrc::entry)
    ml::FixStr<32> mPackPath; //0x184 (pack-base path)

    // Reads into a buffer allocated from allocHandle.
    CFileHandle(const char* pPath, mtl::ALLOC_HANDLE allocHandle, IWorkEvent* pEvent);
    // Reads into the given buffer.
    CFileHandle(const char* pPath, void* pBuffer, IWorkEvent* pEvent);
    ~CFileHandle();
    void init(int type);
    void addFallbackHandle(unsigned long handle);
    bool call(CBM cbm);
    bool checkExistRsrc(CBM cbm);
    CRsrc* getRsrc() const;

    // Hands out the file buffer; from here on it belongs to the caller.
    inline u8* getData(){
        u8* data = mData;
        mData = nullptr;
        return data;
    }

    // Names the pack archive that holds the file, if there is one.
    inline void setPackPath(const char* pPath){
        if (pPath != nullptr) {
            mPackPath = pPath;
        }
    }

    // The file to open: the pack archive that holds the request, else the request itself.
    inline const char* getReadPath() const {
        return mPackPath.empty() ? mName.c_str() : mPackPath.c_str();
    }

    // Selects the part of the file to read; 0, 0 is the whole file.
    inline void setRange(u32 offset, u32 length){
        mReadOffset = offset;
        mLength = length;
        if (mReadOffset != 0 || mLength != 0) {
            mFlags |= FLAG_RANGE;
        }
    }

    inline bool isReadDone() const {
        return mReadSize != 0 && mReadSize == mLength;
    }

    inline u32 getRemaining() const {
        return mLength - mReadSize;
    }

    inline u32 getLength() const {
        return mLength;
    }

    int advanceReadProgress(int size);
    void releaseBuffer();
    void setBuffer(void* data, u32 size, u32 allocSize);
    void allocBuffer(const mtl::ALLOC_HANDLE& handle, u32 size, u32 align, int unit);
    void prepareBuffer(u32 size = 0, u32 param_5 = 0, int param_6 = 0);

};
