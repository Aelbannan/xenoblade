#pragma once

#include <types.h>
#include "monolib/monolib_types.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/util/FixStr.hpp"
#include <revolution/ARC.h>

class CArcItem : IWorkEvent {
public:
    CArcItem(const char* pFilename);
    virtual ~CArcItem();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    void updateLoadState();
    bool findFileEntry(const char* pPath, void** pOutStartAddr, u32* pOutLength);

    ml::FixStr<32> mBaseName;
    CFileHandle* mFileHandle;
    int mLoadState; // 0 loading, 2 loaded or failed
    u8 mFileReadFailed;
    const char* mFilePath;
    void* mFileBuffer; //loaded file buffer (written from CFileHandle::getData() void*)
    ARCHandle mArcHandle; //0x3C
};
