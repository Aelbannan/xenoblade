#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainTime.hpp"
#include "kyoshin/cf/chain/CChainTemp.hpp"
#include "kyoshin/cf/chain/CChainBattleObj.hpp"
#include <nw4r/math/math_types.h>

namespace cf {
    //size: 0x8
    class CChainTimer {
    public:
        s16 unk0;      // 0x0 - read/written signed by chain code (retail lha/sth)
        u8 unk2[2];
        //0x4: vtable
        CChainTimer() {
            unk0 = 0;
        }
        virtual ~CChainTimer(){}
    };


    // Chain-state object operated on by func_8027Dxxx / func_8027Exxx.
    // Mirrors cf::UnkClass_800D8DBC with signed/typed fields so the retail
    // lha/sth accesses and offsets reproduce exactly. Size 0xA4.
    class CChainState {
    public:
        s16 field_0;                // 0x0 state id
        u8 unk2[2];                 // 0x2
        CChainBattleObj* field_4;   // 0x4 battle object 1
        CChainBattleObj* field_8;   // 0x8 battle object 2
        u32 field_C;                // 0xC actor id
        CChainBattleObj* field_10;  // 0x10 wave target object
        s16 field_14;               // 0x14 wave phase counter
        u8 unk16[0x1C - 0x16];      // 0x16-0x1B
        CChainTemp mChainTemp;      // 0x1C (arts music slot table; address taken)
        CChainTime field_84;        // 0x84
        CChainTimer field_9C;       // 0x9C
    void Tmr_SetActive(int val);
    void Tmr_Advance();
    int Tmr_IsUsable(cf::CChainBattleObj* obj);
    int Tmr_ScanUsable(cf::CChainBattleObj* obj, int flag);
    };

    // Result of CMenuArtsSelect_getSelectState: s8 state bytes at +0x0/+0x1.
    struct CArtsSelectStateView {
        s8 field_0; // 0x0
        s8 field_1; // 0x1
    };
}

#include "kyoshin/code_8025FB10.hpp"

// TU-private imports for kyoshin/cf/chain/CChainTimer.cpp (moved out of the public
// CChainTimer.hpp, which keeps the classes).

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------
extern "C" {

int isBattleStatusActive(void*, int);
void* MapFx_ResolveOwner(void* source);
void CfModel_GetSpeedRate(void* obj, f32* vec);
void* getArtsParamAtCnt(void* self, unsigned int index);
void* getArtsParamRC(const void* arts, int index, int subindex);
int checkArtsFull(void* param, void* actor, int flags);
void resetBattleGauge__Q22cf13CfGameManagerFv();
extern "C" void syncBattleState__Q22cf13CfGameManagerFv(void* object);
void processFieldEffects__Q22cf13CfGameManagerFv();

// Canonical (definition-matched) declaration from CChainActorList.cpp. The slot
// table is the leading 0x61 bytes of cf::CChainTemp, so the CChainTimer/CChain
// call sites cast their CChainTemp* to cf::CChainMusic*.
namespace cf { class CChainMusic; }


int isArtsUsable(int val, int flag);
// (IdTable_SumValues: single winning decl lives on chain/CChainActorList.hpp.)
int* CtrlObjectParam_GetSlotTableBase();
}
void CMenuArtsSelect_ResetSlotAnims();
void ChainMusic_SaveSlots(cf::CChainMusic* self, cf::CChainBattleObj* owner);
void ChainMusic_RestoreSlots(cf::CChainMusic* self, cf::CChainBattleObj* owner);
int lookupWorkAtAddr(void* addr);
// C++-mangled retail helper findObjectById__Fi (actor id -> action source).
extern void* findObjectById(int id);

// Data imports (plain globals - MWCC does not mangle global data names).
extern f32 lbl_eu_80656C40[3];
extern f32 lbl_eu_80656C64[3];
