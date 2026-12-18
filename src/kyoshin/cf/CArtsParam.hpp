#pragma once

// CArtsParam/CAttackParam are defined in CArtsSet.hpp (included by the cpp).

#include <types.h>
#include "kyoshin/cf/object/CfObjectActor.hpp"

namespace cf { class CAttackParam; }

// Arts-table lookups indexed by the clamped CAttackParam::unk5A rate class.
extern "C" f32 getArtsFacing(const cf::CAttackParam* artsParam);       // table[clamp(idx,0,4)]
extern "C" f32 getArtsClampedRate(const cf::CAttackParam* artsParam);  // table[clamp(idx,0,5)]
f32 getArtsScaledSpeed(const cf::CAttackParam* artsParam);             // per-frame-scaled table
extern "C" f32 getArtsGaugeRate(const cf::CAttackParam* artsParam);    // table[clamp(idx,0,5)]

