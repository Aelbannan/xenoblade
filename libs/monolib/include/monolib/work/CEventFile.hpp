#pragma once

#include <types.h>
#include "monolib/monolib_types.hpp"
#include "monolib/util/MemManager.hpp"

class CRsrc;

// File event that CFileHandle::call hands to IWorkEvent::OnFileEvent.
class CEventFile {
public:
    CEventFile(CBM cbm, CFileHandle* handle);

    BOOL mResult;              //0x0 CBM
    CFileHandle* mFileHandle;  //0x4
    mtl::ALLOC_HANDLE mAllocHandle; //0x8
    const char* mName;         //0xC file path
    void* mData;               //0x10 contents
    u32 mLength;               //0x14
    u32 field_18;              //0x18 CFileHandle::unk2C, always 0
    CRsrc* mRsrc;              //0x1C

    u8* getFileDataPtr();
};
