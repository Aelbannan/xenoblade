#pragma once

#include <types.h>
#include "monolib/util.hpp"
#include "monolib/monolib_types.hpp"

class IWorkEvent;

// size: 0x1A8. Created on the work heap by CDeviceFile's read functions.
class CFileHandle {
public:
    int unk0;               //0x00 (device state)
    u8* mData;              //0x04 (loaded file buffer)
    u8* mDest;              //0x08 (read destination buffer; CEventFile::field_10)
    u32 unkC;               //0x0C (result size)
    int unk10;              //0x10 (read progress)
    u32 unk14;              //0x14 (alloc handle)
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
    u32 mFlags;             //0x58 (bit0 = ranged read pending)
    ml::FixStr<256> mName;  //0x5C (full request path)
    ml::FixStr<32> unk160;  //0x160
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
    void* getRsrc() const;

    inline void* getData(){
        void* r31 = mData;
        mData = nullptr;
        return r31;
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
            mFlags |= 1;
        }
    }

    inline bool unkInline2() const {
        return unk10 != 0 && unk10 == mLength;
    }

    inline u32 getRemaining() const {
        return mLength - unk10;
    }

    inline u32 getLength() const {
        return mLength;
    }

    int advanceReadProgress(int param);
    void releaseBuffer();
    void setBuffer(void* data, u32 size, u32 allocSize);
    void allocBuffer(const mtl::ALLOC_HANDLE& handle, u32 size, u32 align, int unit);
    void destroy(u32 size = 0, u32 param_5 = 0, int param_6 = 0);

};
