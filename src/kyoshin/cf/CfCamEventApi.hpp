#pragma once

#include <types.h>

class CfCamEventManager;
struct FxParams;
struct CfCamDataTable;
namespace cf {
class CfCam;
class CfObject;
} // namespace cf

// Canonical C++ declarations for the helpers owned by CfCamEvent_1.cpp.
int CamEvtIsBattleType();
int CamEvtIsFollowType();
int CamEvtForwardShakeFlag(FxParams* params, bool flag);
void CamEvtLookupStateVal(int val);
void CamEvtSearchStateVal(int val);
bool CamEvtIsResetPending();
// Seat the cam slot for event class `first` on `target`.
cf::CfCam* CamEvtCreateSlotObj(u32 first, cf::CfObject* target, int third, int fourth, u32 fifth,
                               CfCamDataTable* sixth, int seventh);
