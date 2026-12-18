#pragma once

#include <types.h>

class CProcess;
class CScn;
class CMenuBattleDamage;
class CPcSelectCursor01;

// Canonical C++ declarations for the free helpers defined in CMenuBattleDamage.cpp.
CMenuBattleDamage* BtlDmg_Create(CProcess* parent, CScn* scene);
void BtlDmg_SetByte777(u8 val);
void BtlDmg_SetByte778(u8 val);
void BtlDmg_SetField779(u8 val);
void BtlDmg_SetDamageType(u8 val);
void BtlDmg_SetDamageDir(u8 val);
extern "C" void BtlDmg_NotifyDamage(int actorId, int value);
extern "C" void BtlDmg_FilterNotifyDamage(int actorId, int value, u32 flags);
