#include "kyoshin/plugin/pluginPad.hpp"
#include "monolib/core.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

// name-guess
static PluginFuncData sPadFuncData[3] = {
    { "get", pad_get },
    { "enable", pad_enable },
    { nullptr, nullptr },
};

int pad_get(VMThread* pThread) {
    ButtonFlagsType type;
    VMArg arg;

    if (vmArgOmitChk(pThread, 1)) {
        type = BUTTON_FLAGS_PRESSED;
    } else {
        type = (ButtonFlagsType)vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    }

    switch (type) {
    case BUTTON_FLAGS_HELD:
        arg.type = VM_TYPE_INT;
        arg.value.uintVal = CPadManager::getMainPad()->mHeldButtonFlags;
        break;
    case BUTTON_FLAGS_PRESSED:
        arg.type = VM_TYPE_INT;
        arg.value.uintVal = CPadManager::getMainPad()->mPressedButtonFlags;
        break;
    case BUTTON_FLAGS_TURBO:
        arg.type = VM_TYPE_INT;
        arg.value.uintVal = CPadManager::getMainPad()->mTurboPressButtonFlags;
        break;
    default:
        vmPluginExceptionThrow(pThread);
        return 0;
    }

    vmRetValSet(pThread, &arg);
    return 1;
}

int pad_enable(VMThread* pThread) {
    u32 enableFlags = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    BOOL enable = vmArgBoolGet(3, vmArgPtrGet(pThread, 2));
    
    if (!(gmPauseFlags & PAUSE_FLAG_PAUSE_MODE)) {
        bool dontEnable = enable == false;
        cf::CfGameManager::enablePadFlags(enableFlags, !dontEnable);

        u32 newFlags = gmPauseFlags & ~PAUSE_FLAG_PAD_DISABLED;
        if (dontEnable) {
            newFlags = gmPauseFlags | PAUSE_FLAG_PAD_DISABLED;
        }
        gmPauseFlags = newFlags;
    }
    return 0;
}

void pluginPadRegist() {
    vmPluginRegist("pad", sPadFuncData);
}
