// Auto-scaffolded catalog TU for kyoshin/plugin/pluginSnd
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/code_801A929C.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/menu/MenuSndApi.hpp"

// ---------------------------------------------------------------------------
// C-ABI sound-system imports (retail symbols are unmangled; no proper C++
// header declares these yet -- kept as extern "C" like the sibling plugin
// TUs, e.g. pluginHelp.cpp).
// ---------------------------------------------------------------------------

extern u8 gSoundSystemInitFlag;   // camera-position registered flag (.sbss)

// Script command: play a BGM track.  Arg 1 is the file name, arg 2 a fixed-
// point fade time (scaled by 4096.0f), arg 3 an optional loop/clear
// flag that defaults to false when omitted.
// MWCC emits the int->float magic from the ordinary casts in this TU's
// literal pool.
int playBgm(VMThread* pThread) {
    const char* name = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    int fixed = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    int enable;
    if (vmArgOmitChk(pThread, 3) != 0) {
        enable = 0;
    } else {
        enable = vmArgBoolGet(4, vmArgPtrGet(pThread, 3));
    }
    float fadeTime = (float)fixed / 4096.0f;
    MenuSnd_RestartBGM_88D34(name, fadeTime, 1.0f, enable != 0);
    return 0;
}

// Script command: stop the currently playing BGM.  Arg 1 is an optional
// fixed-point fade time (default 0.0f).
int stopBgm(VMThread* pThread) {
    float fade;
    if (vmArgOmitChk(pThread, 1) != 0) {
        fade = 0.0f;
    } else {
        float converted = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
        fade = converted;
    }
    MenuSnd_StopSlot0Clear_9318(1, (float)(int)fade / 4096.0f);
    return 0;
}

// Script command: set the field BGM.  Args 1-2 are int state selectors
// (default 0), arg 3 a fixed-point fade time (default 0.0f),
// arg 4 an enable flag (default 0).
int setFieldBgm(VMThread* pThread) {
    int first;
    int second;
    float fadeFixed;
    int idx = 1;

    if (vmArgOmitChk(pThread, 1)) {
        first = 0;
        idx = 2;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        first = vmArgIntGet(idx, arg);
    }
    if (vmArgOmitChk(pThread, idx)) {
        second = 0;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        second = vmArgIntGet(idx, arg);
    }
    if (vmArgOmitChk(pThread, idx)) {
        fadeFixed = 0.0f;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        fadeFixed = (float)vmArgFixedGet(idx, arg);
    }
    int fadeInt = (int)fadeFixed;
    int enable = vmArgOmitChk(pThread, idx) ? 0 : vmArgBoolGet(idx, vmArgPtrGet(pThread, idx++));
    float fadeTime = (float)fadeInt / 4096.0f;
    cf::CfGameManager::queueBdatTextA(first, second, enable != 0, fadeTime);
    return 0;
}

// Script command: set the town BGM.  Same argument layout as setFieldBgm,
// routed to the town BGM state entry instead.
int setTownBgm(VMThread* pThread) {
    int first;
    int second;
    float fadeFixed;
    int idx = 1;

    if (vmArgOmitChk(pThread, 1)) {
        first = 0;
        idx = 2;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        first = vmArgIntGet(idx, arg);
    }
    if (vmArgOmitChk(pThread, idx)) {
        second = 0;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        second = vmArgIntGet(idx, arg);
    }
    if (vmArgOmitChk(pThread, idx)) {
        fadeFixed = 0.0f;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        fadeFixed = (float)vmArgFixedGet(idx, arg);
    }
    int fadeInt = (int)fadeFixed;
    int enable = vmArgOmitChk(pThread, idx) ? 0 : vmArgBoolGet(idx, vmArgPtrGet(pThread, idx++));
    cf::CfGameManager::func_8007C374(first, second,
                                          (float)fadeInt / 4096.0f,
                                          enable != 0);
    return 0;
}

// Script command: stop the field BGM (clears the field BGM state entry and
// stops the menu BGM slot).  Same optional fade argument as stopBgm.
int stopFieldBgm(VMThread* pThread) {
    float fadeFixed;
    if (vmArgOmitChk(pThread, 1) != 0) {
        fadeFixed = 0.0f;
    } else {
        float converted = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
        fadeFixed = converted;
    }
    float fadeTime = (float)(int)fadeFixed / 4096.0f;
    cf::CfGameManager::queueBdatTextA(0, 0, 1, fadeTime);
    MenuSnd_StopSlot0Clear_9318(1, fadeTime);
    return 0;
}

// Script command: stop the town BGM (clears the town BGM state entry and
// stops the menu BGM slot).  Same optional fade argument as stopBgm.
int stopTownBgm(VMThread* pThread) {
    float fadeFixed;
    if (vmArgOmitChk(pThread, 1) != 0) {
        fadeFixed = 0.0f;
    } else {
        float converted = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
        fadeFixed = converted;
    }
    float fadeTime = (float)(int)fadeFixed / 4096.0f;
    cf::CfGameManager::func_8007C374(0, 0, fadeTime, 1);
    MenuSnd_StopSlot0Clear_9318(1, fadeTime);
    return 0;
}

// Script command: force the field BGM (CfGameManager::resetGameFlags mode 0).
int forceFieldBgm(VMThread* pThread) {
    cf::CfGameManager::resetGameFlags(0);
    return 0;
}

// Script command: set the BGM volume.  Arg 1 is a fixed-point volume
// (scaled by 4096.0f), arg 2 an optional fixed-point fade time that
// defaults to 0.0f when omitted.
int setVolBgm(VMThread* pThread) {
    float fade;
    int vol = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
    if (vmArgOmitChk(pThread, 2) != 0) {
        fade = 0.0f;
    } else {
        float converted = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
        fade = converted;
    }
    int fadeInt = fade;
    MenuSnd_SetBalancePush_96A8(0, (float)vol / 4096.0f,
                  (float)fadeInt / 4096.0f);
    return 0;
}

// Script command: play a character voice.  Arg 1 is the voice name; when
// present it is truncated to 10 chars and recombined via the retail format
// string before playback.
int playVoice(VMThread* pThread) {
    const char* str = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    ml::FixStr<128> buf;
    if (str != nullptr) {
        char name[128];
        strncpy(name, str, 10);
        name[10] = 0;
        buf.format("snd/ahx/ev/%s/%s.ahx", name, str);
    } else {
        buf.clear();
    }
    MenuSnd_TryPlayGated_97A0(buf.mString, 1, 0.0f);
    return 0;
}

// Script command: stop a character voice.  Arg 1 is the voice name; when
// present it is truncated to 10 chars and recombined via the retail format
// string, otherwise a null name stops any active voice.
int stopVoice(VMThread* pThread) {
    const char* name;
    if (vmArgOmitChk(pThread, 1) != 0) {
        name = nullptr;
    } else {
        name = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    }
    if (name != nullptr) {
        ml::FixStr<128> buf;
        if (name != nullptr) {
            char shortName[128];
            strncpy(shortName, name, 10);
            shortName[10] = 0;
            buf.format("snd/ahx/ev/%s/%s.ahx", shortName, name);
        } else {
            buf.clear();
        }
        MenuSnd_SilenceByName_8986C(buf.mString, 0.0f);
    } else {
        MenuSnd_SilenceByName_8986C(nullptr, 0.0f);
    }
    return 0;
}

// Script command: wait until the currently playing voice has stopped.
int waitVoice(VMThread* pThread) {
    if (MenuSnd_QuerySlotLive_89A04(nullptr) == 0) {
        vmWaitModeSet(pThread);
    }
    return 0;
}

// Script command: play a common SE.  Arg 1 is the sound id, arg 2 an
// optional fixed-point volume (default 1.0f), arg 3 an
// optional fixed-point fade length in frames (default 0.0f).  Skipped while the
// presentation/event bit 0x100 in gmGameFlags is set.
int playSeCommon(VMThread* pThread) {
    int argPos = 2;
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    float vol;
    if (vmArgOmitChk(pThread, argPos) != 0) {
        argPos++;
        vol = 1.0f;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, argPos++);
        vol = (float)vmArgFixedGet(argPos, arg);
    }
    int volInt = (int)vol;
    float fade;
    if (vmArgOmitChk(pThread, argPos) != 0) {
        fade = 0.0f;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, argPos++);
        fade = (float)vmArgFixedGet(argPos, arg);
    }
    int fadeInt = (int)fade;
    if ((gmGameFlags & 0x100) == 0) {
        float volume = (float)volInt / 4096.0f;
        int fadeFrames = (int)((float)fadeInt / 4096.0f);
        u16 handle = cf::CfSoundMan::playActorSound(0, id, fadeFrames, 1, volume);
        cf::CfSoundSlot* entry = CfSoundMan_TouchSlotById(handle);
        if (entry != nullptr) {
            entry->field_0x2A |= 0x20;
        }
    }
    return 0;
}

// Script command: play a map SE.  Arg 1 is the sound id, arg 2 an optional
// fixed-point volume (default 1.0f), arg 3 an optional
// fixed-point fade length in frames (default 0.0f).  Skipped while the
// presentation/event bit 0x100 in gmGameFlags is set.  Same layout as
// playSeCommon but routed to the map-SE channel (first call arg 1).
int playSeMap(VMThread* pThread) {
    int argPos = 2;
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    float vol;
    if (vmArgOmitChk(pThread, argPos) != 0) {
        argPos++;
        vol = 1.0f;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, argPos++);
        vol = (float)vmArgFixedGet(argPos, arg);
    }
    int volInt = (int)vol;
    float fade;
    if (vmArgOmitChk(pThread, argPos) != 0) {
        fade = 0.0f;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, argPos++);
        fade = (float)vmArgFixedGet(argPos, arg);
    }
    int fadeInt = (int)fade;
    if ((gmGameFlags & 0x100) == 0) {
        // volume must be computed before fadeFrames: MWCC allocates the
        // int->float conversion slots in this order (vol -> 0x8/0xc,
        // fade -> 0x10/0x14), matching the retail schedule.
        float volume = (float)volInt / 4096.0f;
        int fadeFrames = (int)((float)fadeInt / 4096.0f);
        u16 handle = cf::CfSoundMan::playActorSound(1, id, fadeFrames, 1, volume);
        cf::CfSoundSlot* entry = CfSoundMan_TouchSlotById(handle);
        if (entry != nullptr) {
            entry->field_0x2A |= 0x20;
        }
    }
    return 0;
}

// Script command: set a map SE slot's volume.  Arg 1 is the slot id, arg 2
// an optional fixed-point volume (default 1.0f), arg 3 the
// fade length in frames (default 0).
int volSeMap(VMThread* pThread) {
    int argPos = 2;
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    float vol;
    if (vmArgOmitChk(pThread, argPos) != 0) {
        argPos++;
        vol = 1.0f;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, argPos++);
        vol = (float)vmArgFixedGet(argPos, arg);
    }
    int volInt = (int)vol;
    int fadeFrames = vmArgOmitChk(pThread, argPos) ? 0 : vmArgIntGet(argPos, vmArgPtrGet(pThread, argPos++));
    CtrlWork::applyVolumeStore(id, fadeFrames, (float)volInt / 4096.0f);
    return 0;
}

// Script command: stop a common SE slot.
// is scaled by 4096.0f.  The int->float conversion comes from the plain
// (float)(s32) cast, with the conversion magic emitted in this TU's own
// literal pool.
int stopSeCommon(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int fadeFixed = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    float fade = (float)(s32)fadeFixed;
    CfSoundMan_StopSlotByMode(0, id, (int)(fade / 4096.0f));
    return 0;
}

// Script command: stop a map SE slot (same as stopSeCommon but channel 1).
int stopSeMap(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int fadeFixed = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    float fade = (float)(s32)fadeFixed;
    CfSoundMan_StopSlotByMode(1, id, (int)(fade / 4096.0f));
    return 0;
}

// Script command: register the map camera position.  Args 1-3 are the
// fixed-point position components (scaled by 4096.0f); args 4-6 are
// optional fixed-point values that are only validated (read and discarded).
// Both output vectors are built from args 1-3 and the registered flag is set.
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
    CtrlWork::setPair(pos, target);
    gSoundSystemInitFlag = 1;
    return 0;
}

int clearCamPos(VMThread* pThread) {
    extern unsigned char gSoundSystemInitFlag;
    CtrlWork::clearPair();
    gSoundSystemInitFlag = 0;
    return 0;
}

// name-guess: retail .data:0x805333F8 is an anonymous PluginFuncData table of
// command names and entry points; no name exists for it in any region's
// symbols.txt.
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
    { 0, 0 },
};

void pluginSndRegist() {
    vmPluginRegist("snd", sSndPluginFuncs);
}
