#pragma once

#include <types.h>
#include "monolib/util.hpp"
#include "monolib/monolib_types.hpp"

struct CFileHandle {
    int unk0;
    u8* mData; //0x4 (loaded file buffer)
    u8* mDest; //0x8 (read destination buffer; CEventFile::field_10)
    u8 unkC[0x10 - 0xC];
    int unk10;
    u32 unk14;
    u8 unk18[0x3C - 0x18];
    u32 mLength; //0x3C
    u8 unk40[0x5C - 0x40];
    ml::FixStr<32> mName; //0x5C
    u8 unk80[0x160 - 0x80];
    u32 unk160;

    void call(CBM cbm);
    bool checkExistRsrc(CBM cbm);
    void* getRsrc() const;

    inline void* getData(){
        void* r31 = mData;
        mData = nullptr;
        return r31;
    }

    inline bool unkInline2() const {
        return unk10 != 0 && unk10 == mLength;
    }

    inline u32 getLength() const {
        return mLength;
    }

    int advanceReadProgress(int param);
    void destroy(u32 size = 0, u32 param_5 = 0, int param_6 = 0);

};
