#pragma once

#include <types.h>
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/util/FixStr.hpp"
#include "kyoshin/code_800AA008.hpp"  // Tok_FormatStr
#include "kyoshin/cf/code_800C17DC.hpp"  // CmTextTable, CmText_ParseWithStaticProc

namespace cf {

// The retail RTTI (__RTTI__Q22cf7CfTFile) and deleting destructor
// (__dt__Q22cf7CfTFileFv) put the class itself in namespace cf.
class CfTFile : public IWorkEvent {
public:
    CfTFile();
    virtual ~CfTFile();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    bool isFlag82C();
    // Nonzero while the stream has no active file handle (+0x828 == 0).
    u32 isFileIdle();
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

// C-ABI helper imports referenced by this TU. CfT_SelectDisplayMode is defined in
// CfTFile.cpp; CmText_ParseWithStaticProc is defined in the code_800C17DC TU (its C++
// definition there is emitted under the retail C name via the symbol map).
// The remaining entries are cross-TU imports: retail-unmangled C names, plus
// the cf::CfGameManager statics whose identifiers already carry the C++
// mangling and are therefore emitted verbatim. Declared at global scope
// (outside namespace cf) so the TU's global-scope helpers can call them.
#include "kyoshin/plugin/ocBdat.hpp"  // getBdatStringColumnValue (owner)
// Play-clock helpers (bodies in CfTFile.cpp).
int CfT_SelectDisplayMode(u16 a, u16 b);
int CfT_GetClockTimeByMode(int mode);
void CfT_SetPlayClock(u32 hour, u32 minute, u32 second);
void CfT_SetPlayClockMinute(u32 minute);
void CfT_SetPlayClockHour(u32 hour);
float CfT_PlayTimeGet();
void CfT_PlayClockUpdate();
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
float CfT_PlayRateGet();
void func_80069EA8(int param);
bool CfT_IsTvPal();
u16 CfT_GetPlayClock(u16* hour, u16* minute);
bool CfT_FrameInWindow();
int CfT_FrameCountA();
int CfT_FrameCountB();
int CfT_FrameCountC();
u32 CfT_FrameCounterLoad();
int CfT_DispatchFrameCounts();
void CfT_AdvanceFrameTimer();
u32 CfT_FrameTimerGet();
void CfT_FrameTimerSet(u32* value);
void CfT_ResetEventState();
extern "C" void CfT_FrameCounterStore(int val);
