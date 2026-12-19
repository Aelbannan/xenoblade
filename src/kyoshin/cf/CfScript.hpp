#pragma once

#include <types.h>
#include "kyoshin/KyoshinHeap.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/IWorkEvent.hpp"

struct CFileHandle;

// Retail data labels (.data/.sdata) used by the cf script manager.  Declared
// at global scope so MWCC keeps the retail names unmangled (no extern "C"
// needed - global-scope data names are not mangled).
extern char sExtensionSeparator[8];  // .sdata:0x80661AD0 extension separator "." (+ section-tail fill to 0x18)
extern char sCfScriptManagerStorage[];   // .bss  manager instance storage
extern s8 sCfScriptManagerInitFlag;       // .sdata singleton-init flag


extern "C" {



    CFileHandle* CfRes_readCommonArchive(u8* vmContext, const char* path, void* callback);
    // CDeviceFile::cancel is a real static member in
    // monolib/device/CDeviceFile.hpp; callers bind through the class.
}

namespace cf {

// Forward declarations
class CfScriptManager;

// FixStr<64>-compatible extension buffer WITHOUT a constructor.  Retail does
// not zero it before getNoPathExtName fills it (a FixStr ctor would emit extra
// stb/stw init stores in the prologue).
struct CfScriptNameBuffer {
    char mString[0x40];   // 0x00
    u32 mLength;          // 0x40
};

// CfScript - per-script state, 0x58 bytes each.  The retail class is a real
// IWorkEvent subclass (the .data 0x80526E70 descriptor names IWorkEvent as
// its base), so MWCC emits __vt__Q22cf8CfScript, cf_CfScript_hierarchy and
// __RTTI__Q22cf8CfScript from this declaration.
class CfScript : public IWorkEvent {
    friend class CfScriptManager;
public:
    // 0x00: IWorkEvent vtable pointer, installed by the real constructor.
    CfScript();
    virtual ~CfScript();

    // Async file-read completion (retail OnFileEvent__8CfScriptFP10CEventFile).
    virtual bool OnFileEvent(CEventFile* event);

    // 0x04: u8 name buffer (inline, up to 0x40 bytes)
    char mName[0x40];      // 0x04 - 0x43

    // 0x44: name length
    u32 mNameLen;          // 0x44

    // 0x48: file handle for pending load
    CFileHandle* mFileHandle; // 0x48

    // 0x4C: flags
    u32 mFlags;            // 0x4C

    // 0x50: VM context/thread
    u8* mVmContext;        // 0x50 VM context/thread buffer

    // 0x54: wait counter (s16)
    s16 mWaitCount;        // 0x54

    // 0x56: script index (u16)
    u16 mIndex;            // 0x56

    // Dispatched through the retail ptmf table lbl_eu_80526DD0 while the
    // slot is loading (mWaitCount 0/1).
    void waitLoad();
    void update();
    // Memberized from the former free CfScript_LoadScript.
    // name-guess: LoadScript
    bool LoadScript(const char* name);
};

typedef void (cf::CfScript::*CfScriptPMF)();

// CfScriptManager - manages an array of up to 3 CfScript objects.
// The array is embedded at offset 0. Singleton accessed via getInstance().
class CfScriptManager {
public:
    static CfScriptManager* getInstance();
    void init();

    CfScript mScripts[3]; // 0x00, 0x58, 0xB0 (total 0x108)

    // Script loading thunks for each slot.
    // Retail `bl`-thunks forward this+name to CfScript::LoadScript; `-inline noauto`
    // keeps them out of line without an explicit per-function directive.
    void loadSlotZero(const char* name);  // load slot 0 (this == &mScripts[0])
    void CfScript_PutSlot1(const char* name);  // load slot 1 (offset 0x58)
    void CfScript_PutSlot2(const char* name);  // load slot 2 (offset 0xB0)

    // Set "ready" flag on each slot
    void CfScript_SetFlag0();  // set flag on slot 0
    void CfScript_SetFlag1();  // set flag on slot 1
    void CfScript_SetFlag2();  // set flag on slot 2

    // Sleep VM thread for slot 2 if flag set
    void CfScript_SleepSlot2();

    // Reset/cleanup functions for each slot
    void CfScript_ClearSlot0();  // reset slot 0
    void CfScript_ClearSlot1();  // reset slot 1
    void CfScript_ClearSlot2();  // reset slot 2

    // Main update and exec
    void updateScript();
    void resetScripts();
    // Memberized from the former free CfScript_TestFlags.
    // name-guess: TestFlags
    u32 TestFlags(int index, int mask);

    // File-owned state defined in CfScript.cpp.
    static ml::FixStr<64> sPathBuffer;
    static char* spDirPointer;
    static CfScriptPMF sWaitHandlers[2];
};

// C-linkage entry points defined in CfScript.cpp (retail plain names);
// declared here once instead of being spelled extern "C" at each definition.
extern "C" {
    char* CfScript_CopyName(char* dest, const char* src);
    void CfScript_InitPath();
    void CfScript_InitMgr();
    void CfScript_UpdateMgr();
    void CfScript_ResetMgr();
    void CfScript_LoadSlot0(const char* name);
    void CfScript_LoadSlot1(const char* name);
    void CfScript_LoadSlot2(const char* name);
    void CfScript_FlagSlot0();
    void CfScript_FlagSlot1();
    void CfScript_FlagSlot2();
    void CfScript_SleepReq2();
    void CfScript_ClearReq0();
    void CfScript_ClearReq1();
    void CfScript_ClearReq2();
    void CfScript_TestMask(int mask);
    void CfScript_MakeName(char* dest, const char* src1, const char* src2, const char* src3);
}

} // namespace cf


