#pragma once

#include <types.h>

class CfCamEventManager;
struct CfCamEventCopySrc;

// Canonical C++ declarations for the helpers owned by CfCamEvent_1.cpp.
void* CamEvtFetchSlotPtr(void* self, unsigned long idx);
int CamEvtBusyChk();
int CamEvtIsIntro();
int CamEvtForwardShakeFlag(int arg0, int arg1);
void CamEvtLookupStateVal(int val);
void CamEvtSearchStateVal(int val);
bool CamEvtGetFl46();
