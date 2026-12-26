// Script commands "help": tutorials and notices.
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/plugin/pluginHelp.hpp"
#include "monolib/vm/yvm2.h"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/CUIWindowManager.hpp"


/// Script command: show the game-start tutorial (menu 1) once; FLAG_TUTORIAL_GAME_START
/// records that it was shown. Waits while a tutorial is open.
int gameStart(VMThread* pThread) {
    if (getGameFlag(FLAG_TUTORIAL_GAME_START) == 0) {
        CUICfManager::createTutorialMenu(1, nullptr, 0);
        setGameFlag(FLAG_TUTORIAL_GAME_START, 1);
    }

    if (CMenuTutorial::isCreated()) {
        vmWaitModeSet(pThread);
    }

    return 0;
}

/// Script command: show the item-vision tutorial (menu 0x3E) once; FLAG_TUTORIAL_ITEM_VISION
/// records that it was shown. Waits while a tutorial is open.
int itemVision(VMThread* pThread) {
    if (getGameFlag(FLAG_TUTORIAL_ITEM_VISION) == 0) {
        CUICfManager::createTutorialMenu(0x3E, nullptr, 0);
        setGameFlag(FLAG_TUTORIAL_ITEM_VISION, 1);
    }

    if (CMenuTutorial::isCreated()) {
        vmWaitModeSet(pThread);
    }

    return 0;
}

/// Script command: tell that the party can be changed now, after any open tutorial closes.
int ptChange(VMThread* pThread) {
    if (CMenuTutorial::isCreated()) {
        vmWaitModeSet(pThread);
        return 0;
    }

    cf::CfGameManager::enablePadFlags(-1, true);
    CUIWindowManager::createPTChangeNotice(0);
    return 0;
}

// name-guess
static PluginFuncData sHelpPluginFuncs[] = {
    { "gameStart", gameStart },
    { "itemVision", itemVision },
    { "ptChange", ptChange },
    { nullptr, nullptr },
};

void pluginHelpRegist() {
    vmPluginRegist("help", sHelpPluginFuncs);
}
