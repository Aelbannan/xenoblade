#pragma once

#include "monolib/vm/yvm2.h"

int select(VMThread* pThread);
int restore(VMThread* pThread);
int setPos(VMThread* pThread);
int setLookat(VMThread* pThread);
int setDir(VMThread* pThread);
int setRotX(VMThread* pThread);
int setRotY(VMThread* pThread);
int setFov(VMThread* pThread);
int setTarget(VMThread* pThread);
int setPosOfs(VMThread* pThread);
int setLookatOfs(VMThread* pThread);
int getPos(VMThread* pThread);
int getRot(VMThread* pThread);
int keyBegin(VMThread* pThread);
int keyEnd(VMThread* pThread);
int keyAdd(VMThread* pThread);
int isKeyMove(VMThread* pThread);
int waitKeyMove(VMThread* pThread);
int shake(VMThread* pThread);
int stopShake(VMThread* pThread);

void pluginCamRegist();