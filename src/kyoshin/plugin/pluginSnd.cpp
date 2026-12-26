#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CMapSounds.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/menu/MenuSnd.hpp"
#include "kyoshin/plugin/pluginArgs.hpp"


// name-guess: file of a voice, in the folder named after the first 10 characters of its name.
static inline void formatVoicePath(ml::FixStr<128>& path, const char* name) {
    if (name != nullptr) {
        char folder[128];
        strncpy(folder, name, 10);
        folder[10] = 0;
        path.format("snd/ahx/ev/%s/%s.ahx", folder, name);
    } else {
        path.clear();
    }
}

// Plays a BGM file: its name, a fade time in fixed point and optionally whether the old one fades out (default no).
int playBgm(VMThread* pThread) {
    const char* name = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    int fixed = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    int fadeOld;
    if (vmArgOmitChk(pThread, 3) != 0) {
        fadeOld = 0;
    } else {
        fadeOld = vmArgBoolGet(4, vmArgPtrGet(pThread, 3));
    }
    float fadeTime = (float)fixed / 4096.0f;
    MenuSndManager::playBgm(name, fadeTime, 1.0f, fadeOld != 0);
    return 0;
}

// Script command: stop the currently playing BGM.  Arg 1 is an optional
// fixed-point fade time (default 0.0f).
int stopBgm(VMThread* pThread) {
    int idx = 1;
    int fade = (int)getOptFixed(pThread, idx, 0.0f);
    MenuSndManager::stopBgm(1, (float)fade / 4096.0f);
    return 0;
}

// Script command: set the field BGM.  Args 1-2 are the numbers of the day and the night theme
// (default 0, none), arg 3 a fixed-point fade time (default 0.0f), arg 4 whether the old theme
// fades out (default no).
int setFieldBgm(VMThread* pThread) {
    int idx = 1;
    int dayBgm = getOptInt(pThread, idx, 0);
    int nightBgm = getOptInt(pThread, idx, 0);
    int fade = (int)getOptFixed(pThread, idx, 0.0f);
    int fadeOld = vmArgOmitChk(pThread, idx) ? 0 : vmArgBoolGet(idx, vmArgPtrGet(pThread, idx++));
    float fadeTime = (float)fade / 4096.0f;
    cf::CfGameManager::setFieldBgm(dayBgm, nightBgm, fadeOld != 0, fadeTime);
    return 0;
}

// Script command: set the town BGM.  Same argument layout as setFieldBgm,
// routed to the town BGM state entry instead.
int setTownBgm(VMThread* pThread) {
    int idx = 1;
    int dayBgm = getOptInt(pThread, idx, 0);
    int nightBgm = getOptInt(pThread, idx, 0);
    int fade = (int)getOptFixed(pThread, idx, 0.0f);
    int fadeOld = vmArgOmitChk(pThread, idx) ? 0 : vmArgBoolGet(idx, vmArgPtrGet(pThread, idx++));
    cf::CfGameManager::setTownBgm(dayBgm, nightBgm, (float)fade / 4096.0f, fadeOld != 0);
    return 0;
}

// Script command: stop the field BGM (clears the field BGM state entry and
// stops the menu BGM slot).  Same optional fade argument as stopBgm.
int stopFieldBgm(VMThread* pThread) {
    int idx = 1;
    float fadeTime = (float)(int)getOptFixed(pThread, idx, 0.0f) / 4096.0f;
    cf::CfGameManager::setFieldBgm(0, 0, 1, fadeTime);
    MenuSndManager::stopBgm(1, fadeTime);
    return 0;
}

// Script command: stop the town BGM (clears the town BGM state entry and
// stops the menu BGM slot).  Same optional fade argument as stopBgm.
int stopTownBgm(VMThread* pThread) {
    int idx = 1;
    float fadeTime = (float)(int)getOptFixed(pThread, idx, 0.0f) / 4096.0f;
    cf::CfGameManager::setTownBgm(0, 0, fadeTime, 1);
    MenuSndManager::stopBgm(1, fadeTime);
    return 0;
}

// Script command: end the battle BGM and start the field BGM again.
int forceFieldBgm(VMThread* pThread) {
    cf::CfGameManager::resetBgmState(0);
    return 0;
}

// Script command: set the BGM volume.  Arg 1 is a fixed-point volume
// (scaled by 4096.0f), arg 2 an optional fixed-point fade time that
// defaults to 0.0f when omitted.
int setVolBgm(VMThread* pThread) {
    int vol = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
    int idx = 2;
    int fade = (int)getOptFixed(pThread, idx, 0.0f);
    MenuSndManager::setBgmVolume(0, (float)vol / 4096.0f, (float)fade / 4096.0f);
    return 0;
}

// Plays the voice file of this name, see formatVoicePath.
int playVoice(VMThread* pThread) {
    const char* name = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    ml::FixStr<128> path;
    formatVoicePath(path, name);
    MenuSndManager::playSe(path.mString, 1, 0.0f);
    return 0;
}

// Stops a voice, without a name any that is playing.
int stopVoice(VMThread* pThread) {
    const char* name;
    if (vmArgOmitChk(pThread, 1) != 0) {
        name = nullptr;
    } else {
        name = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    }
    if (name != nullptr) {
        ml::FixStr<128> path;
        formatVoicePath(path, name);
        MenuSndManager::stopSe(path.mString, 0.0f);
    } else {
        MenuSndManager::stopSe(nullptr, 0.0f);
    }
    return 0;
}

// Script command: wait until the currently playing voice has stopped.
int waitVoice(VMThread* pThread) {
    if (!MenuSndManager::isSeStopped(nullptr)) {
        vmWaitModeSet(pThread);
    }
    return 0;
}

// Script command: play a common SE.  Arg 1 is the sound id, arg 2 an
// optional fixed-point volume (default 1.0f), arg 3 an
// optional fixed-point fade length in frames (default 0.0f).  Skipped while the
// GAME_FLAG_EVENT_QUIT is set.
int playSeCommon(VMThread* pThread) {
    int argPos = 2;
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int volInt = (int)getOptFixed(pThread, argPos, 1.0f);
    int fadeInt = (int)getOptFixed(pThread, argPos, 0.0f);
    if ((gmGameFlags & GAME_FLAG_EVENT_QUIT) == 0) {
        float volume = (float)volInt / 4096.0f;
        int fadeFrames = (int)((float)fadeInt / 4096.0f);
        u16 handle = cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, id, fadeFrames, 1, volume);
        cf::CfSoundSlot* entry = cf::CfSoundMan::getSlotById(handle);
        if (entry != nullptr) {
            entry->mFlags |= cf::CfSoundSlot::SLOT_FROM_SCRIPT;
        }
    }
    return 0;
}

// Script command: play a map SE.  Arg 1 is the sound id, arg 2 an optional
// fixed-point volume (default 1.0f), arg 3 an optional
// fixed-point fade length in frames (default 0.0f).  Skipped while the
// GAME_FLAG_EVENT_QUIT is set.  Same layout as
// playSeCommon, but with the sounds of the map.
int playSeMap(VMThread* pThread) {
    int argPos = 2;
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int volInt = (int)getOptFixed(pThread, argPos, 1.0f);
    int fadeInt = (int)getOptFixed(pThread, argPos, 0.0f);
    if ((gmGameFlags & GAME_FLAG_EVENT_QUIT) == 0) {
        float volume = (float)volInt / 4096.0f;
        int fadeFrames = (int)((float)fadeInt / 4096.0f);
        u16 handle = cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_MAP, id, fadeFrames, 1, volume);
        cf::CfSoundSlot* entry = cf::CfSoundMan::getSlotById(handle);
        if (entry != nullptr) {
            entry->mFlags |= cf::CfSoundSlot::SLOT_FROM_SCRIPT;
        }
    }
    return 0;
}

// Script command: volume of a sound of the map until the event is over. Argument 1 is its row in the table of the map,
// 0 for all, 2 the volume in 1/4096 (without one 1), 3 the frames of the fade (0).
int volSeMap(VMThread* pThread) {
    int argPos = 2;
    int row = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int volInt = (int)getOptFixed(pThread, argPos, 1.0f);
    int fadeFrames = vmArgOmitChk(pThread, argPos) ? 0 : vmArgIntGet(argPos, vmArgPtrGet(pThread, argPos++));
    CMapSounds::setEventVolume(row, fadeFrames, (float)volInt / 4096.0f);
    return 0;
}

// Script command: stop a common SE, wherever it plays. Argument 1 is its id, 2 the frames of the fade in 1/4096.
int stopSeCommon(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int fadeFixed = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    float fade = (float)(s32)fadeFixed;
    cf::CfSoundMan::stopSound(cf::CfSoundMan::RECORD_COMMON, id, (int)(fade / 4096.0f));
    return 0;
}

// Script command: stop a map SE (as stopSeCommon).
int stopSeMap(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int fadeFixed = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    float fade = (float)(s32)fadeFixed;
    cf::CfSoundMan::stopSound(cf::CfSoundMan::RECORD_MAP, id, (int)(fade / 4096.0f));
    return 0;
}

// Script command: where the sounds of the map are heard from. The arguments 1 to 3 are the position in 1/4096; 4 to 6
// are read and not used. The other sounds with a place fall silent.
int setCamPos(VMThread* pThread) {
    int x = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
    int y = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    int z = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    int argPos = 4;
    if (vmArgOmitChk(pThread, argPos) != 0) {
        argPos++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, argPos++);
        vmArgFixedGet(argPos, arg);
    }
    if (vmArgOmitChk(pThread, argPos) != 0) {
        argPos++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, argPos++);
        vmArgFixedGet(argPos, arg);
    }
    if (vmArgOmitChk(pThread, argPos) == 0) {
        VMArg* arg = vmArgPtrGet(pThread, argPos++);
        vmArgFixedGet(argPos, arg);
    }
    ml::CVec3 pos((float)x / 4096.0f, (float)y / 4096.0f, (float)z / 4096.0f);
    ml::CVec3 target((float)x / 4096.0f, (float)y / 4096.0f, (float)z / 4096.0f);
    CMapSounds::setListener(pos, target);
    gSoundIsPositionalOff = 1;
    return 0;
}

// Script command: the sounds are heard from the camera again.
int clearCamPos(VMThread* pThread) {
    CMapSounds::clearListener();
    gSoundIsPositionalOff = 0;
    return 0;
}

// name-guess
static PluginFuncData sSndPluginFuncs[] = {
    { "playBgm", playBgm },
    { "stopBgm", stopBgm },
    { "setFieldBgm", setFieldBgm },
    { "setTownBgm", setTownBgm },
    { "stopFieldBgm", stopFieldBgm },
    { "stopTownBgm", stopTownBgm },
    { "forceFieldBgm", forceFieldBgm },
    { "setVolBgm", setVolBgm },
    { "playVoice", playVoice },
    { "stopVoice", stopVoice },
    { "waitVoice", waitVoice },
    { "playSeCommon", playSeCommon },
    { "playSeMap", playSeMap },
    { "volSeMap", volSeMap },
    { "stopSeCommon", stopSeCommon },
    { "stopSeMap", stopSeMap },
    { "setCamPos", setCamPos },
    { "clearCamPos", clearCamPos },
    { nullptr, nullptr },
};

void pluginSndRegist() {
    vmPluginRegist("snd", sSndPluginFuncs);
}
