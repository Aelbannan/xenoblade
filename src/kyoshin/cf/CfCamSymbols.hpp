#pragma once
#include <types.h>
namespace ml {
struct CVec3;
}

namespace cf {
class CfObject;
class CfCamFollow;
}
// isGlobalCamFlagSet: static member cf::CfGameManager::isGlobalCamFlagSet(int) (CfGameManager.hpp).
// Canonical C++ declarations for the free helpers defined in CfCam.cpp.
float cfCam_pitchFromVec(const ml::CVec3* v);
// cfCam_xformAimPairInv -> cf::CfObject::xformAimPairInv
