#include "kyoshin/plugin/pluginGame.hpp"

// name-guess
static PluginFuncData sGameFuncData[2] = {
    { "cmd", game_cmd },
    { nullptr, nullptr },
};

// Stubbed. This might've handled debug commands? (the ones listed in the bdat)
int game_cmd(_sVMThread* pThread) {
    return 0;
}

void pluginGameRegist() {
    vmPluginRegist("game", sGameFuncData);
}
