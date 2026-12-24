// Decompiled functions for kyoshin/plugin/pluginHelp.
// Help system plugin registrations - checks resource availability,
// creates help entries, and manages pad input gating.
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/plugin/pluginHelp.hpp"
#include "monolib/vm/yvm2.h"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/CUIWindowManager.hpp"

extern "C" {

    extern void CtrlRemote_SetSharedBit(u32 destination, u32 value);


}


/// Script command: show the game-start tutorial (menu 1) once; bit 0x3340
/// records that it was shown. Waits while a tutorial is open.
int gameStart(VMThread* pThread) {
    if (CtrlRemote_TouchBitByArg(0x3340) == 0) {
        CUICfManager::queueTutorialMenu(1, 0, 0);
        CtrlRemote_SetSharedBit(0x3340, 1);
    }

    if (CMenuTutorial::isCreated() != 0) {
        vmWaitModeSet(pThread);
    }

    return 0;
}

/// Script command: show the item-vision tutorial (menu 0x3E) once; bit 0x337D
/// records that it was shown. Waits while a tutorial is open.
int itemVision(VMThread* pThread) {
    if (CtrlRemote_TouchBitByArg(0x337D) == 0) {
        CUICfManager::queueTutorialMenu(0x3E, 0, 0);
        CtrlRemote_SetSharedBit(0x337D, 1);
    }

    if (CMenuTutorial::isCreated() != 0) {
        vmWaitModeSet(pThread);
    }

    return 0;
}

/// Script command: open the party-change menu, after any open tutorial closes.
int ptChange(VMThread* pThread) {
    if (CMenuTutorial::isCreated() != 0) {
        vmWaitModeSet(pThread);
        return 0;
    }

    cf::CfGameManager::enablePadFlags(-1, true);
    CUIWindowManager::createPTChangeNotice(0);
    return 0;
}

// name-guess: three-entry VM command table registered by pluginHelpRegist
// (retail .data object at 0x8053A498).
static PluginFuncData sHelpPluginFuncs[] = {
    { "gameStart", gameStart },
    { "itemVision", itemVision },
    { "ptChange", ptChange },
    { nullptr, nullptr },
};

void pluginHelpRegist() {
    vmPluginRegist("help", sHelpPluginFuncs);
}
