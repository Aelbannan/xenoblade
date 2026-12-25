#pragma once

#include <cstring>
#include "kyoshin/CUIWindowManager.hpp"

#include "monolib/vm/yvm2.h"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

#include "kyoshin/cf/object/CfObjectColl.hpp"

#include "kyoshin/code_801862C0.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

extern "C" VMArg* vmArrayGet(VMThread* pThread, VMArg* pArray, int index);

void ocUnitRegist();

bool isValid();
int walkR(VMThread* pThread, int handle);
int onEvent(VMThread* pThread, int handle);
