// Scripts of the cf system.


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
const char* CfScriptManager::spDirPointer = "/script/jp/";

// Per-frame handler of the loaded script, indexed by mStep.
CfScriptPMF CfScriptManager::sWaitHandlers[2] = { &CfScript::waitLoad, &CfScript::update };

// Path of the current script (set by initPath).
ml::FixStr<64> CfScriptManager::sPathBuffer(CfScriptManager::spDirPointer);

#pragma dont_inline on  // noinline-ok: retail calls the slot members and the name assignment out of line up to makeName, and inlines them after it
void CfScriptManager::initPath(int) {
    sPathBuffer = spDirPointer;
}

void CfScriptManager::initInstance() {
    CfScriptManager* mgr = getInstance();
    mgr->init();
}

void CfScriptManager::updateInstance() {
    CfScriptManager* mgr = getInstance();
    mgr->updateScript();
}

void CfScriptManager::resetInstance() {
    CfScriptManager* mgr = getInstance();
    mgr->resetScripts();
}

bool CfScriptManager::loadMapScript(const char* name) {
    CfScriptManager* mgr = getInstance();
    return mgr->loadSlot0(name);
}

bool CfScriptManager::loadAreaScript(const char* name) {
    CfScriptManager* mgr = getInstance();
    return mgr->loadSlot1(name);
}

bool CfScriptManager::loadEventScript(const char* name) {
    CfScriptManager* mgr = getInstance();
    return mgr->loadSlot2(name);
}

void CfScriptManager::startMapScript() {
    CfScriptManager* mgr = getInstance();
    mgr->setFlag0();
}

void CfScriptManager::startAreaScript() {
    CfScriptManager* mgr = getInstance();
    mgr->setFlag1();
}

void CfScriptManager::startEventScript() {
    CfScriptManager* mgr = getInstance();
    mgr->setFlag2();
}

void CfScriptManager::sleepEventScript() {
    CfScriptManager* mgr = getInstance();
    mgr->sleepSlot2();
}

void CfScriptManager::clearMapScript() {
    CfScriptManager* mgr = getInstance();
    mgr->clearSlot0();
}

void CfScriptManager::clearAreaScript() {
    CfScriptManager* mgr = getInstance();
    mgr->clearSlot1();
}

void CfScriptManager::clearEventScript() {
    CfScriptManager* mgr = getInstance();
    mgr->clearSlot2();
}

u32 CfScriptManager::testEventFlags(int mask) {
    return getInstance()->testFlags(2, mask);
}

void CfScriptManager::makeName(ml::FixStr<64>* dest, int mapId, int areaId, const char* name) {
    if (name != nullptr) {
        *dest = name;
    } else {
        dest->format("%02d%02df", mapId, areaId);
    }
}

#pragma dont_inline reset  // noinline-ok: closes the block above

// Main script loading function
bool CfScript::load(const char* name) {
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

    // The same directory: check that the file exists. The result is kept as an int, a direct test changes the code.
    int sameDir = strcmp(cf::CfScriptManager::sPathBuffer.c_str(), cf::CfScriptManager::spDirPointer) == 0;
    if (sameDir) {
        if (CDeviceFile::getFileSize(path.mString, 1) < 0) {
            if (strstr(path.mString, "am.sb") == nullptr) {
                strstr(path.mString, "pm.sb");
            }
            return false;
        }
    }

    // Nothing to do when the slot is already reading this script.
    if (extBuffer.mLength != 0) {
        int sameScript = strcmp(extBuffer.mString, this->mName) == 0;
        if (sameScript) {
            u32 flags = this->mFlags;
            if (!(flags & FLAG_READ) && (flags & FLAG_REQUESTED)) {
                return true;
            }
        }
    }

    // Cancel any pending load and unlink a running VM for this slot.
    if (this->mFileHandle != nullptr) {
        CDeviceFile::cancel(this->mFileHandle);
        this->mFileHandle = nullptr;
    }
    if (this->mFlags & FLAG_RUNNING) {
        if (this->mVmContext != nullptr) {
            vmUnlink(this->mVmContext);
        }
    }

    this->mStep = 0;
    this->mName[0] = '\0';
    this->mNameLen = 0;
    this->mFlags = this->mFlags & ~(FLAG_REQUESTED | FLAG_READ | FLAG_RUNNING | FLAG_READ_FAILED | FLAG_UPDATED);
    this->mFlags = this->mFlags & ~(FLAG_REQUESTED | FLAG_RUNNING);

    CFileHandle* handle = readCommonArchive(this->mVmContext, path.mString, this);
    this->mFileHandle = handle;
    // A bool in front of the calls, a test after them changes the code.
    bool loaded = handle != nullptr;
    if (loaded) {
        this->mNameLen = strlen(extBuffer.mString);
        strcpy(this->mName, extBuffer.mString);
        this->mFlags |= FLAG_REQUESTED;
    }

    return loaded;
}

void CfScript::waitLoad() {
    if ((mFlags & FLAG_READ) && (mFlags & FLAG_MAY_START)) {
        // If the VM thread is not yet running, link + start it.
        if (!(mFlags & FLAG_RUNNING)) {
            if (vmLink(mVmContext) != 0) {
                vmStart(mVmContext);
                mFlags |= FLAG_RUNNING;
            }
        }
        mStep++;
    }
}

void CfScript::update() {
    mFlags |= FLAG_UPDATED;
}

// The file has been read.
bool CfScript::OnFileEvent(::CEventFile* event) {
    bool ret = false;

    if (mFileHandle == event->mFileHandle) {
        if (event->mResult == CBM_DONE && event->mLength != 0) {
            // Loaded: remember the extension-less name.
            mFlags |= FLAG_READ;
            ml::FixStr<64> scriptName = ml::CPathUtil::getNoPathExtName(event->mName);
            mNameLen = strlen(scriptName.mString);
            strcpy(mName, scriptName.mString);
        } else {
            // The file could not be read. The search for the two endings has no use any more.
            const char* path = event->mName;
            if (strstr(path, cf::CfScriptManager::spDirPointer) != nullptr &&
                strstr(path, "am.sb") == nullptr) {
                strstr(path, "pm.sb");
            }
            mFlags |= FLAG_READ_FAILED;
        }
        mFileHandle = nullptr;
        ret = true;
    }

    return ret;
}


// The instance is created on the first use, and its destructor is never registered.
#pragma no_static_dtors on
CfScriptManager* CfScriptManager::getInstance() {
    static CfScriptManager instance;
    return &instance;
}
#pragma no_static_dtors reset

void CfScriptManager::init() {
    vmInit();
    pluginRegist();

    for (u32 i = 0; i < 3; i++) {
        CfScript& script = mScripts[i];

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
        script.mStep = 0;
        script.mName[0] = '\0';
        script.mNameLen = 0;
        script.mFlags = 0;
        script.mIndex = (u16)i;
    }
}

// Runs the state function of the slots until they are loaded, then the scripts, unless a menu or the state of the game
// stops them.
void CfScriptManager::updateScript() {
    for (u32 i = 0; i < 3; i++) {
        CfScript& script = mScripts[i];

        if (script.mStep >= 0 && (u32)script.mStep < 2) {
            (script.*cf::CfScriptManager::sWaitHandlers[script.mStep])();
        }
    }

    if (!cf::CfGameManager::isSceneStopped()) {
        vmExec();
    }
}

// Clears the scripts of the map and the area and starts the script machine afresh.
void CfScriptManager::resetScripts() {
    clearSlot0();
    clearSlot1();

    vmInit();
}

} // namespace cf
