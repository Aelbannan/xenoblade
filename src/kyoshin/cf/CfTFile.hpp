#pragma once

#include <types.h>
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/util/FixStr.hpp"

namespace cf {

// 8-byte entry in the file-event lookup tables (sections at mData+0x000 /
// +0x100 / +0x200 / +0x400 / +0x600). CfTFile_FindEntryByKey matches entries by mKey;
// CfTFile_FirstEntry3 returns the first entry whose mField00 is non-zero.
struct CfTFileEntry {
    u32 mField00;  // 0x00
    u16 mField04;  // 0x04
    u16 mKey;      // 0x06
};  // size 0x08

// 0x628-byte payload at CfTFile+0x834 (cleared/copied as one block).
struct CfTFileData {
    CfTFileEntry mEntries0[0x20];  // 0x000
    CfTFileEntry mEntries1[0x20];  // 0x100
    CfTFileEntry mEntries2[0x40];  // 0x200
    CfTFileEntry mEntries3[0x40];  // 0x400
    CfTFileEntry mEntries4[0x02];  // 0x600
    CfTFileEntry mEntries5[0x01];  // 0x610 (walked by CfResBuffer::cleanupMgrSlots)
    u16 mCount0;                   // 0x618
    u16 mCount1;                   // 0x61A
    u16 mCount2;                   // 0x61C
    u16 mCount3;                   // 0x61E
    u16 mCount4;                   // 0x620
    u16 mCount5;                   // 0x622
    u8 mPad[0x628 - 0x624];        // 0x624
};  // size 0x628

// The retail RTTI (__RTTI__Q22cf7CfTFile) and deleting destructor
// (__dt__Q22cf7CfTFileFv) put the class itself in namespace cf.
class CfTFile : public IWorkEvent {
public:
    CfTFile();
    virtual ~CfTFile();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    bool isFlag82C();

    // 0x000: vtable (retail lbl_eu_80526F98, stored by __ct__cf_CfTFile)
    u8 mPad004[0x824 - 0x004];  // 0x004
    u8* mDataAligned;           // 0x824 (32-byte aligned sub-buffer)
    CFileHandle* mFile;         // 0x828 (active file handle, CDeviceFile::cancel target)
    u32 mField82C;              // 0x82C
    u32 mField830;              // 0x830
    cf::CfTFileData mData;      // 0x834
};

} // namespace cf

// Global alias keeps legacy unqualified references resolving to cf::CfTFile.
using cf::CfTFile;

// C-ABI helper imports referenced by this TU. CfT_SelectDisplayMode is defined in
// CfTFile.cpp; CmText_ParseWithStaticProc is defined in the code_800C17DC TU (its C++
// definition there is emitted under the retail C name via the symbol map).
// The remaining entries are cross-TU imports: retail-unmangled C names, plus
// the cf::CfGameManager statics whose identifiers already carry the C++
// mangling and are therefore emitted verbatim. Declared at global scope
// (outside namespace cf) so the TU's global-scope helpers can call them.
#include "kyoshin/plugin/ocBdat.hpp"  // getBdatStringColumnValue (owner)
extern "C" {
int CfT_SelectDisplayMode(u16 a, u16 b);
int CfT_GetClockTimeByMode(int mode);
void CfT_SetPlayClock(u32 hour, u32 minute, u32 second);
void CfT_SetPlayClockMinute(u32 minute);
// Retail emits these five helpers with plain C-linkage names (cf. nm of the
// retail object: no __Fv/__FP7CfTFile suffixes). Declaring them here gives
// the CfTFile.cpp definitions C language linkage so reloc-name
// canonicalization can pair them (mangled vs plain silently disables it).
cf::CfTFileEntry* CfTFile_FirstEntry3(CfTFile* self);
cf::CfTFileEntry* CfTFile_FindEntryByKey(CfTFile* self, int key);
float CfT_PlayTimeGet();
void CfT_PlayClockUpdate();

void CfT_SetPlayClockHour(u32 hour);
int Tok_FormatStr(ml::FixStr<64>& buf, u32 packed, int prefixFlag, int suffixFlag);
extern "C" void CmText_ParseWithStaticProc(u32 arg0, u32 arg1);
void* Bdat_GetTable_AA34();

u32 getGlobalWord64184Dup__Q22cf13CfGameManagerFv();
u32 getGlobalPtr640A8__Q22cf13CfGameManagerFv();
}
class CScn;
CScn* CfRes_getScene();
void CfT_PlayClockReset(float v);



// File event frame timer (sbss, packed layout):
//   bits 0-5:   60 Hz sub-second counter (0-59)
//   bits 6-11:  second counter (0-59)
//   bits 12-31: minute counter (0-9999)
extern u32 gCfTFrameTimerRaw[2];

// Bitfield view of the packed frame timer (big-endian: first field = MSBs).
union CfFrameTimer {
    u32 raw;
    struct {
        u32 min : 20;    // bits 12-31
        u32 sec : 6;     // bits 6-11
        u32 subsec : 6;  // bits 0-5
    };
};

// Shared play-time state used by the CfTFile helpers (sbss).
extern u32 gCfTEventFrameCounter;
extern float gCfTPlayClockSeconds;
extern float gCfTPlayClockPrevSeconds;
extern float gCfTPlayClockRemainder;
extern u8 visionSharedStateFlags;
extern u32 gCfTClockDisplayFrame;

// File-event flags / counters (sdata).
extern float gCfTPlayRate;
extern u16 gCfTCalendarDay;
extern u16 gCfTCalendarYear;
extern u16 gCfTFrameCounter[4];

// Clock-display string table (bdat column names) and the static fallback
// time tables indexed by display mode.
extern char lbl_eu_804FB40C[];
extern u16 gCfTFallbackHourTable[6];
extern u16 gCfTFallbackMinuteTable[6];

// Seconds-per-frame scale (retail .sdata2 global defined in CfTFile.cpp).
// name-guess: gCfTFrameRate
extern const float gCfTFrameRate;

// File-event / play-clock helpers defined in CfTFile.cpp. Retail mangles these
// as C++ free functions; callers include this header instead of repeating a
// per-TU C-linkage prototype.
int CfTFile_LoadEventArchive(CfTFile* self, u32 param);
void CfTFile_CancelResetNibble(CfTFile* self);
// Nonzero while the stream has no active file handle (+0x828 == 0).
u32 CfTFile_TestField828(u8* fileBytes);
void CfTFile_CancelResetFull(CfTFile* self);
void CfTFile_CopyPayload(CfTFile* dst, CfTFile* src);
float CfT_PlayRateGet();
void func_80069EA8(int param);
bool CfT_IsTvPal();
u16 CfT_GetPlayClock(u16* hour, u16* minute);
bool CfT_FrameInWindow();
int CfT_FrameCountA();
int CfT_FrameCountB();
int CfT_FrameCountC();
u16 CfT_FrameCounterLoad();
u32 CfT_DispatchFrameCounts();
void CfT_AdvanceFrameTimer();
u32 CfT_FrameTimerGet();
void CfT_FrameTimerSet(u32* self);
void CfT_ResetEventState();
