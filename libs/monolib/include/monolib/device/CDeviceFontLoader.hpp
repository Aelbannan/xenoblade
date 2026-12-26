#pragma once

#include <types.h>
#include "monolib/work/CWorkThread.hpp"

class CFileHandle;
class CEventFile;

// Work thread that reads a font file and hands it to CDeviceFont.
// size: 0x210
class CDeviceFontLoader : public CWorkThread {
public:
    CDeviceFontLoader(const char* pName, CWorkThread* pParent);
    virtual ~CDeviceFontLoader();

    DECL_WORKTHREAD_CREATE(CDeviceFontLoader);

    virtual bool OnFileEvent(CEventFile* pEventFile);
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();

    //0x0: vtable
    //0x0-1c4: CWorkThread
    u32 mFontId;               // 0x1C4 id the font will have (name-guess)
    char mFileName[64];        // 0x1C8
    u32 mFileNameLen;          // 0x208
    CFileHandle* mFileHandle;  // 0x20C
    void setFontPath(u32 fontId, const char* pPath);
};
