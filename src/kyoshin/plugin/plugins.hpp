#pragma once

#include "kyoshin/plugin/pluginGame.hpp"
#include "kyoshin/plugin/pluginDeb.hpp"
#include "kyoshin/plugin/pluginWait.hpp"
#include "kyoshin/plugin/pluginMath.hpp"
#include "kyoshin/plugin/pluginPad.hpp"
#include "kyoshin/plugin/pluginVoice.hpp"
#include "kyoshin/plugin/pluginUi.hpp"

extern "C"{


void pluginCfsRegist();
void pluginTimeRegist();
void pluginSndRegist();



void ocThreadRegist();
void ocMsgRegist();

void ocCfpRegist();
}
void pluginHelpRegist();
void pluginEveRegist();
void pluginBtlRegist();
void ocUnitRegist();
void ocBuiltinRegist();
void ocBdatRegist();

// Defined with C++ linkage in their owning TUs.
void pluginUnitRegist();
void pluginCamRegist();
