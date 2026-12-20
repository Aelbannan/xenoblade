#pragma once

#include <types.h>

class CfCamEventManager;
struct FxParams;
struct CfCamEventCopySrc;

// Canonical C++ declarations for the helpers owned by CfCamEvent_1.cpp.
int CamEvtBusyChk();
int CamEvtIsIntro();
int CamEvtForwardShakeFlag(FxParams* params, bool flag);
void CamEvtLookupStateVal(int val);
void CamEvtSearchStateVal(int val);
bool CamEvtGetFl46();
