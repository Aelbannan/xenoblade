#pragma once

#include <types.h>

namespace cf {
class CfObjectEff;
class CfObjectModel;
}
class IEffectAct;

// Canonical C++ declarations for the free helpers defined in CfObjectEff.cpp.
void bindPartnerO_(cf::CfObjectEff* self, cf::CfObjectModel* object, IEffectAct* partner);
void setTargetObj_(cf::CfObjectEff* obj, cf::CfObjectModel* target);
void setChild5CFl_(char* obj, int flag);
void notifyDetach_(cf::CfObjectModel* target);
