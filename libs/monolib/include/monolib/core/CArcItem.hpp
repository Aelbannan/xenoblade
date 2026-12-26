#pragma once

#include <types.h>
#include "monolib/monolib_types.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/util/FixStr.hpp"
#include <revolution/ARC.h>

class CArcItem : IWorkEvent {
public:
    // name-guess
    enum LoadState {
        LOAD_STATE_LOADING = 0,
        LOAD_STATE_LOADED = 2 // or failed, see mFileReadFailed
    };

    CArcItem(const char* pFilename);
    virtual ~CArcItem();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    void updateLoadState();
    bool findFileEntry(const char* pPath, void** pOutStartAddr, u32* pOutLength);

    ml::FixStr<32> mBaseName;
    CFileHandle* mFileHandle;
    int mLoadState; // LoadState
    bool mFileReadFailed;
    const char* mFilePath;
    u8* mFileBuffer; //loaded file buffer
    ARCHandle mArcHandle; //0x3C
};
