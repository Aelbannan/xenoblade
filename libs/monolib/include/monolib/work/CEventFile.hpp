#pragma once

#include <types.h>
#include "monolib/monolib_types.hpp"

// Async file event CDeviceFile hands to IWorkEvent::OnFileEvent. Layout from
// the owner ctor (CDeviceFile.cpp, CEventFile::CEventFile(CBM, CFileHandle*)),
// which copies these fields out of the file handle.
class CEventFile {
public:
    CEventFile(CBM cbm, CFileHandle* handle);

    BOOL unk0;                 //0x0 call mode (CBM); 1 = load finished
    CFileHandle* mFileHandle;  //0x4
    u32 field_08;              //0x8
    const char* mName;         //0xC handle->mName (file path)
    void* field_10;            //0x10 handle+0x8 (loaded data buffer)
    u32 field_14;              //0x14 handle->field_0x3C (data length)
    u32 field_18;              //0x18
    void* mRsrc;               //0x1C handle->getRsrc()

    u8* getFileDataPtr();
};
