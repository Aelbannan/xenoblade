#pragma once

// CArtsParam/CAttackParam are defined in CArtsSet.hpp (included by the cpp).

#include <types.h>

namespace cf {
class CAttackParam;
class CArtsParam;
class CArtsSet;
class CfObjectActor;
}

// Arts-table lookups indexed by the clamped knock-back level (CAttackParam::mKbLevel).
float getArtsFacing(const cf::CAttackParam* artsParam);       // table[clamp(idx,0,4)]
float getArtsClampedRate(const cf::CAttackParam* artsParam);  // table[clamp(idx,0,5)]
f32 getArtsScaledSpeed(const cf::CAttackParam* artsParam);    // per-frame-scaled table
float getArtsGaugeRate(const cf::CAttackParam* artsParam);    // table[clamp(idx,0,5)]

// Arts-set / attack-set record lookups.
int getArtsSlotByFlatIdx(const cf::CArtsSet* set, int index);
// Flat index of an arts slot, the inverse of getArtsSlotByFlatIdx (name-guess).
static inline s32 artsFlatIndex(s16 row, s16 col) { return col + row * 8; }
cf::CArtsParam* getArtsParamAtCnt(cf::CArtsSet* set, unsigned int index);
cf::CArtsParam* lookupArtsParamById(cf::CArtsSet* artsSet, int id);

// Arts usability: checkArtsFull returns the raw gate-flag word, canAIUseArts
// accepts the arts only when every set flag was allowed by the caller.
int checkArtsFull(cf::CAttackParam* param, cf::CfObjectActor* actor, int flags);
// True for arts whose target type (mTargetType) is 11.
int isArtsSpecialKind(const cf::CAttackParam* artsParam);
bool hasArtsGauge(const cf::CAttackParam* artsParam);
int canAIUseArts(cf::CAttackParam* param, cf::CfObjectActor* actor, int flags);
// Inverted gate: 1 only when no flag outside the allowed mask is set.
int ArtsGateClear(cf::CAttackParam* param, cf::CfObjectActor* actor, int flags);
