#pragma once

#include <types.h>
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/util/FixStr.hpp"
#include "kyoshin/code_800AA008.hpp"  // Tok_FormatStr
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfTime.hpp"  // play clock, used through this header by several units
#include "kyoshin/cf/code_800C17DC.hpp"  // CmTextTable, CmText_ParseWithStaticProc

namespace cf {

// The retail RTTI (__RTTI__Q22cf7CfTFile) and deleting destructor
// (__dt__Q22cf7CfTFileFv) put the class itself in namespace cf.
class CfTFile : public IWorkEvent {
public:
    CfTFile();
    virtual ~CfTFile();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    bool isFlag82C() { return (mField82C >> 2) & 1; }
    // Nonzero while the stream has no active file handle (+0x828 == 0).
    u32 isFileIdle();
    CmTextTable* getTable() { return &mData; }  // name-guess
    void cancelResetNibble();
    void cancelResetFull();
    void copyPayload(CfTFile* src);
    int loadEventArchive(u32 token);
    TextEntry* firstEntry3();
    TextEntry* findEntryByKey(int key);

    // 0x000: vtable (retail lbl_eu_80526F98, stored by __ct__cf_CfTFile)
    u8 mPad004[0x824 - 0x004];  // 0x004
    char* mDataAligned;         // 0x824 (32-byte aligned sub-buffer)
    CFileHandle* mFile;         // 0x828 (active file handle, CDeviceFile::cancel target)
    u32 mField82C;              // 0x82C
    u32 mField830;              // 0x830
    CmTextTable mData;          // 0x834 (parsed file-event tables)
};

} // namespace cf

// Global alias keeps legacy unqualified references resolving to cf::CfTFile.
using cf::CfTFile;

// name-guess: table lookup behind CfTFile::findEntryByKey (body in CfTFile.cpp).
TextEntry* CmText_FindEntryBySeq(CmTextTable* data, int key);
