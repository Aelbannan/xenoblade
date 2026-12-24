#pragma once

#include <types.h>
#include "kyoshin/KyoshinHeap.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/vm/yvm2.h"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/IWorkEvent.hpp"

class CFileHandle;

namespace cf {

// Forward declarations
class CfScriptManager;

// CfScript - per-script state, 0x58 bytes each.  The retail class is a real
// IWorkEvent subclass (the .data 0x80526E70 descriptor names IWorkEvent as
// its base), so MWCC emits __vt__Q22cf8CfScript, cf_CfScript_hierarchy and
// __RTTI__Q22cf8CfScript from this declaration.
class CfScript : public IWorkEvent {
    friend class CfScriptManager;
public:
    // 0x00: IWorkEvent vtable pointer, installed by the real constructor.
    CfScript() {
        mName[0] = '\0';
        mNameLen = 0;
        mFileHandle = nullptr;
        mFlags = 0;
        mVmContext = nullptr;
        mWaitCount = 0;
    }
    virtual ~CfScript() {
        if (this != nullptr) {
            // Cleanup if needed
        }
    }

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
    CfScriptManager() { init(); }
    static CfScriptManager* getInstance();
    void init();

    CfScript mScripts[3]; // 0x00, 0x58, 0xB0 (total 0x108)

    // Script loading thunks for each slot.
    bool loadSlotZero(const char* name) {
        return mScripts[0].LoadScript(name);
    }
    bool CfScript_PutSlot1(const char* name) {
        CfScript* script = &mScripts[1];
        return script->LoadScript(name);
    }
    bool CfScript_PutSlot2(const char* name) {
        CfScript* script = &mScripts[2];
        return script->LoadScript(name);
    }

    // Set "ready" flag on each slot
    void CfScript_SetFlag0() {
        mScripts[0].mFlags |= 0x4;
    }
    void CfScript_SetFlag1() {
        mScripts[1].mFlags |= 0x4;
    }
    void CfScript_SetFlag2() {
        mScripts[2].mFlags |= 0x4;
    }

    // Sleep VM thread for slot 2 if flag set
    void CfScript_SleepSlot2() {
        CfScript& script = mScripts[2];
        if (script.mFlags & 0x20) {
            if (script.mVmContext != nullptr) {
                vmThreadSleepAll(script.mVmContext);
            }
        }
    }

    // Reset/cleanup functions for each slot
    void CfScript_ClearSlot0() {
        CfScript& script = mScripts[0];

        if (script.mFileHandle != nullptr) {
            CDeviceFile::cancel(script.mFileHandle);
            script.mFileHandle = nullptr;
        }

        if (script.mFlags & 0x8) {
            if (script.mVmContext != nullptr) {
                vmUnlink(script.mVmContext);
            }
        }

        script.mWaitCount = 0;
        script.mFlags = 0;
        script.mName[0] = '\0';
        script.mNameLen = 0;
    }
    void CfScript_ClearSlot1() {
        CfScript& script = mScripts[1];

        if (script.mFileHandle != nullptr) {
            CDeviceFile::cancel(script.mFileHandle);
            script.mFileHandle = nullptr;
        }

        if (script.mFlags & 0x8) {
            if (script.mVmContext != nullptr) {
                vmUnlink(script.mVmContext);
            }
        }

        script.mWaitCount = 0;
        script.mFlags = 0;
        script.mName[0] = '\0';
        script.mNameLen = 0;
    }
    void CfScript_ClearSlot2() {
        CfScript& script = mScripts[2];

        if (script.mFileHandle != nullptr) {
            CDeviceFile::cancel(script.mFileHandle);
            script.mFileHandle = nullptr;
        }

        if (script.mFlags & 0x8) {
            if (script.mVmContext != nullptr) {
                vmUnlink(script.mVmContext);
            }
        }

        script.mWaitCount = 0;
        script.mFlags = 0;
        script.mName[0] = '\0';
        script.mNameLen = 0;
    }

    // Main update and exec
    void updateScript();
    void resetScripts();
    // Memberized from the former free CfScript_TestFlags.
    // name-guess: TestFlags
    u32 TestFlags(int index, int mask) {
        CfScript& script = mScripts[index];
        u32 result = script.mFlags & mask;
        return result != 0;
    }

    // File-owned state defined in CfScript.cpp.
    static ml::FixStr<64> sPathBuffer;
    static char* spDirPointer;
    static CfScriptPMF sWaitHandlers[2];
};

// Free entry points defined in CfScript.cpp (they wrap the singleton).
void CfScript_InitPath(int);
void CfScript_InitMgr();
void CfScript_UpdateMgr();
void CfScript_ResetMgr();
bool CfScript_LoadSlot0(const char* name);
bool CfScript_LoadSlot1(const char* name);
bool CfScript_LoadSlot2(const char* name);
void CfScript_FlagSlot0();
void CfScript_FlagSlot1();
void CfScript_FlagSlot2();
void CfScript_SleepReq2();
void CfScript_ClearReq0();
void CfScript_ClearReq1();
void CfScript_ClearReq2();
u32 CfScript_TestMask(int mask);
void CfScript_MakeName(ml::FixStr<64>* dest, int first, int second, const char* name);

} // namespace cf


