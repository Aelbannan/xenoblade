#pragma once

#include <types.h>
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/util/FixStr.hpp"
#include "kyoshin/ResToken.hpp"  // formatToken
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfTime.hpp"  // play clock, used through this header by several units
#include "kyoshin/cf/CmTextProc.hpp"  // CmTextTable, parseTextTable

namespace cf {

class CfTFile : public IWorkEvent {
public:
    CfTFile();
    virtual ~CfTFile();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    // mFlags
    enum {
        FLAG_LOADED = 0x2,
        FLAG_LOAD_FAILED = 0x4
    };

    bool isLoadFailed() { return (mFlags & FLAG_LOAD_FAILED) != 0; }
    bool isFileIdle();
    CmTextTable* getTable() { return &mData; }  // name-guess
    void cancel();
    void reset();
    void copyPayload(CfTFile* src);
    int loadEventArchive(u32 token);
    TextEntry* firstEntry3();
    TextEntry* findEntryByKey(int key);

    u8 mBuffer[0x820];    // 0x004: room for the text of the file, aligned to 32 bytes
    char* mText;          // 0x824: the text, inside mBuffer
    CFileHandle* mFile;   // 0x828: while the file is being read
    u32 mFlags;           // 0x82C
    u32 mToken;           // 0x830: name of the file, 0 = none
    CmTextTable mData;    // 0x834: what the file says
};

} // namespace cf

// Global alias keeps legacy unqualified references resolving to cf::CfTFile.
using cf::CfTFile;

// name-guess: table lookup behind CfTFile::findEntryByKey (body in CfTFile.cpp).
TextEntry* findTextEntryBySeq(CmTextTable* data, int key);
