// CfScript.cpp - Script management for cf subsystem
// Based on retail assembly analysis


#include "kyoshin/cf/CfScript.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/plugin/pluginMain.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/util/CPathUtil.hpp"
#include "monolib/vm/yvm2.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

namespace cf {

// Directory of the event scripts.
char* CfScriptManager::spDirPointer = "/script/jp/";

// Per-frame handler of the loaded script, indexed by mWaitCount.
CfScriptPMF CfScriptManager::sWaitHandlers[2] = { &CfScript::waitLoad, &CfScript::update };

// Path of the current script (set by InitPath).
ml::FixStr<64> CfScriptManager::sPathBuffer(CfScriptManager::spDirPointer);

#pragma dont_inline on  // noinline-ok: retail calls the slot members and the name assignment out of line up to CfScript_MakeName, and inlines them after it
// CfScript_InitPath - initializer for path string
void CfScript_InitPath(int) {
    CfScriptManager::sPathBuffer = CfScriptManager::spDirPointer;
}

// CfScript_InitMgr - get singleton and init
void CfScript_InitMgr() {
    CfScriptManager* mgr = CfScriptManager::getInstance();
    mgr->init();
}

// CfScript_UpdateMgr - get singleton and call func_800694B0
void CfScript_UpdateMgr() {
    CfScriptManager* mgr = CfScriptManager::getInstance();
    mgr->updateScript();
}

// CfScript_ResetMgr - get singleton and call func_8006953C
void CfScript_ResetMgr() {
    CfScriptManager* mgr = CfScriptManager::getInstance();
    mgr->resetScripts();
}

// CfScript_LoadSlot0 - get singleton and load slot 0
bool CfScript_LoadSlot0(const char* name) {
    CfScriptManager* mgr = CfScriptManager::getInstance();
    return mgr->loadSlotZero(name);
}

// CfScript_LoadSlot1 - get singleton and call CfScript_PutSlot1 (free function: loads
// slot 1 by offsetting the singleton base, mirroring the retail split where
// slot 1 has no member thunk).
bool CfScript_LoadSlot1(const char* name) {
    CfScriptManager* mgr = CfScriptManager::getInstance();
    return mgr->CfScript_PutSlot1(name);
}

// CfScript_LoadSlot2 - get singleton and call CfScript_PutSlot2
bool CfScript_LoadSlot2(const char* name) {
    CfScriptManager* mgr = CfScriptManager::getInstance();
    return mgr->CfScript_PutSlot2(name);
}

// CfScript_FlagSlot0 - get singleton and call CfScript_SetFlag0
void CfScript_FlagSlot0() {
    CfScriptManager* mgr = CfScriptManager::getInstance();
    mgr->CfScript_SetFlag0();
}

// CfScript_FlagSlot1 - get singleton and call CfScript_SetFlag1
void CfScript_FlagSlot1() {
    CfScriptManager* mgr = CfScriptManager::getInstance();
    mgr->CfScript_SetFlag1();
}

// CfScript_FlagSlot2 - get singleton and call CfScript_SetFlag2
void CfScript_FlagSlot2() {
    CfScriptManager* mgr = CfScriptManager::getInstance();
    mgr->CfScript_SetFlag2();
}

// CfScript_SleepReq2 - get singleton and call CfScript_SleepSlot2
void CfScript_SleepReq2() {
    CfScriptManager* mgr = CfScriptManager::getInstance();
    mgr->CfScript_SleepSlot2();
}

// CfScript_ClearReq0 - get singleton and call CfScript_ClearSlot0
void CfScript_ClearReq0() {
    CfScriptManager* mgr = CfScriptManager::getInstance();
    mgr->CfScript_ClearSlot0();
}

// CfScript_ClearReq1 - get singleton and call CfScript_ClearSlot1
void CfScript_ClearReq1() {
    CfScriptManager* mgr = CfScriptManager::getInstance();
    mgr->CfScript_ClearSlot1();
}

// CfScript_ClearReq2 - get singleton and call CfScript_ClearSlot2
void CfScript_ClearReq2() {
    CfScriptManager* mgr = CfScriptManager::getInstance();
    mgr->CfScript_ClearSlot2();
}

// CfScript_TestMask - get singleton and call CfScriptManager::TestFlags
u32 CfScript_TestMask(int mask) {
    return CfScriptManager::getInstance()->TestFlags(2, mask);
}

// CfScript_MakeName - format or copy string based on condition
void CfScript_MakeName(ml::FixStr<64>* dest, int first, int second, const char* name) {
    if (name != nullptr) {
        *dest = name;
    } else {
        dest->format("%02d%02df", first, second);
    }
}

#pragma dont_inline reset  // noinline-ok: closes the block above

// CfScript::LoadScript - main script loading function
bool CfScript::LoadScript(const char* name) {
    ml::FixStr<128> path(false);

    path.clear();

    // Ignore the two reserved "no-op" script names.
    if (name != nullptr) {
        if (strcmp(name, "eventView") == 0 ||
            strcmp(name, "abcd_00") == 0) {
            return false;
        }
    }

    // operator=(const char*): strlen + strcpy.
    path = name;

    // Strip the extension so only the bare filename remains.
    ml::CPathUtil::removeExt(path);

    // Build "dir + bare-name" into path (format varargs).
    ml::FixStr<64> extBuffer = ml::CPathUtil::getNoPathExtName(path.c_str());
    path.format("%s%s", cf::CfScriptManager::sPathBuffer.c_str(), extBuffer.c_str());

    path.append_back(".sb");

    // If the current directory already matches, sanity-check the file exists.
    // Retail materializes the strcmp == 0 test into a named int temp
    // (MWCC cntlzw/srwi boolean idiom, CR reused by the branch).
    int sameDir = strcmp(cf::CfScriptManager::sPathBuffer.c_str(), cf::CfScriptManager::spDirPointer) == 0;
    if (sameDir) {
        if (CDeviceFile::getFileSize(path.mString, 1) < 0) {
            if (strstr(path.mString, "am.sb") == nullptr) {
                strstr(path.mString, "pm.sb");
            }
            return false;
        }
    }

    // If the slot holds a different loaded script, leave it alone.
    // Same named-temp boolean idiom as above; retail enters the
    // keep-check when the names are EQUAL.
    if (extBuffer.mLength != 0) {
        int sameScript = strcmp(extBuffer.mString, this->mName) == 0;
        if (sameScript) {
            u32 flags = this->mFlags;
            if (!(flags & 0x2) && (flags & 0x1)) {
                return true;
            }
        }
    }

    // Cancel any pending load and unlink a running VM for this slot.
    if (this->mFileHandle != nullptr) {
        CDeviceFile::cancel(this->mFileHandle);
        this->mFileHandle = nullptr;
    }
    if (this->mFlags & 0x8) {
        if (this->mVmContext != nullptr) {
            vmUnlink(this->mVmContext);
        }
    }

    this->mWaitCount = 0;
    this->mName[0] = '\0';
    this->mNameLen = 0;
    this->mFlags = this->mFlags & ~0x3B;
    this->mFlags = this->mFlags & ~0x09;

    CFileHandle* handle = CfRes_readCommonArchive((mtl::ALLOC_HANDLE)this->mVmContext, path.mString, this);
    this->mFileHandle = handle;
    // Bool survives the name-store calls in a saved register (retail:
    // neg/or/srwi. r27, then `beq` on the same bits).
    bool loaded = handle != nullptr;
    if (loaded) {
        this->mNameLen = strlen(extBuffer.mString);
        strcpy(this->mName, extBuffer.mString);
        this->mFlags |= 0x1;
    }

    return loaded;
}

// CfScript::waitLoad
void CfScript::waitLoad() {
    if ((mFlags & 0x2) && (mFlags & 0x4)) {
        // If the VM thread is not yet running, link + start it.
        if (!(mFlags & 0x8)) {
            if (vmLink(mVmContext) != 0) {
                vmStart(mVmContext);
                mFlags |= 0x8;
            }
        }
        mWaitCount++;
    }
}

// CfScript::update
void CfScript::update() {
    mFlags |= 0x20;
}

// CfScript::OnFileEvent - completion of an async file read.  This is the
// IWorkEvent virtual override; MWCC emits the vtable slot and the RTTI for
// the class from the real member declaration in CfScript.hpp.
bool CfScript::OnFileEvent(::CEventFile* event) {
    bool ret = false;

    if (mFileHandle == event->mFileHandle) {
        if (event->unk0 == 1 && event->field_14 != 0) {
            // Loaded: remember the extension-less name.
            mFlags |= 0x2;
            ml::FixStr<64> tmp = ml::CPathUtil::getNoPathExtName(event->mName);
            mNameLen = strlen(tmp.mString);
            strcpy(mName, tmp.mString);
        } else {
            // Failed/other event: look for fallback names, mark "ready".
            const char* path = event->mName;
            if (strstr(path, cf::CfScriptManager::spDirPointer) != nullptr &&
                strstr(path, "am.sb") == nullptr) {
                strstr(path, "pm.sb");
            }
            mFlags |= 0x10;
        }
        mFileHandle = nullptr;
        ret = true;
    }

    return ret;
}


// Retail constructs the instance on first use and never registers its destructor.
#pragma no_static_dtors on
CfScriptManager* CfScriptManager::getInstance() {
    static CfScriptManager instance;
    return &instance;
}
#pragma no_static_dtors reset

// CfScriptManager::init
void CfScriptManager::init() {
    vmInit();
    pluginRegist();

    for (u32 i = 0; i < 3; i++) {
        CfScript& script = mScripts[i];

        // Per-slot VM constructor (retail: if/else-if chain, cmpwi/cmplwi).
        u8* vmCtx = nullptr;
        if (i == 0) {
            vmCtx = static_cast<u8*>(KyoshinHeap::getScriptWork0());
        } else if (i == 1) {
            vmCtx = static_cast<u8*>(KyoshinHeap::getScriptWork1());
        } else if (i == 2) {
            vmCtx = static_cast<u8*>(KyoshinHeap::getScriptWork2());
        }

        script.mVmContext = vmCtx;
        script.mFileHandle = nullptr;
        script.mWaitCount = 0;
        script.mName[0] = '\0';
        script.mNameLen = 0;
        script.mFlags = 0;
        script.mIndex = (u16)i;
    }
}

// CfScriptManager::func_800694B0 - main update loop: while a slot is not yet
// loaded (waitCount 0/1), dispatch its state handler through the retail ptmf
// table cf::CfScriptManager::sWaitHandlers ({waitLoad, update}); then run the VM unless the game
// manager says we are in a menu/frozen state.
void CfScriptManager::updateScript() {
    for (u32 i = 0; i < 3; i++) {
        CfScript& script = mScripts[i];

        if (script.mWaitCount >= 0 && (u32)script.mWaitCount < 2) {
            (script.*cf::CfScriptManager::sWaitHandlers[script.mWaitCount])();
        }
    }

    if (cf::CfGameManager::isSceneLoading() == 0) {
        vmExec();
    }
}

// CfScriptManager::func_8006953C - cleanup: reset slots 0 and 1, then re-init VM.
void CfScriptManager::resetScripts() {
    CfScript_ClearSlot0();
    CfScript_ClearSlot1();

    vmInit();
}

} // namespace cf
