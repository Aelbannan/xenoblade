#pragma once

// Remaining C-linkage spellings of C++ functions used by kyoshin/cf/CVision.cpp.
// updateBattleEffectState is still defined with C linkage in
// CfGameManagerUnityHelpers.hpp. The sub-object constructors are called
// directly by the slot constructor (retail __ct__801A33AC): placement new
// would add a null guard the retail does not have.
extern "C" void updateBattleEffectState__Q22cf13CfGameManagerFv(u32 a, u32 b);
extern "C" void __ct__Q22cf12CBattleStateFv(void* self);
extern "C" void __ct__Q22cf9_sArtsSetFv(void* self);
extern "C" void __ct__Q22cf10CArtsParamFv(void* self);
extern "C" void __ct__Q22cf12CAttackParamFv(void* self);

