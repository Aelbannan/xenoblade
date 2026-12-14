#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainTime.hpp"
#include "kyoshin/cf/chain/CChainTemp.hpp"
#include "kyoshin/cf/chain/CChainBattleObj.hpp"
#include "kyoshin/cf/util/Flusher.hpp"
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


    // Battle-chain state: CBattleManager::unk20C8 (CBattleManager+0x20C8).
    // Size 0xA4.
    class CChainState {
    public:
        CChainState();
        ~CChainState();

        void Tmr_Reset();
        void Tmr_Update();
        void Tmr_CheckArts(CfObjectActor* obj);
        void Tmr_Advance();
        void Tmr_SetActive(int val);
        int Tmr_Start(CfObjectActor* p1, CfObjectActor* p2, u32 actorId);
        int Tmr_GateArts(CfObjectActor* obj, int flag, int cnt);
        int Tmr_StartUsable(CfObjectActor* obj);
        int Tmr_IsUsable(CfObjectActor* obj);
        int Tmr_ScanUsable(CfObjectActor* obj, int flag);

        s16 field_0;                // 0x0 state id
        u8 unk2[2];                 // 0x2
        CfObjectActor* field_4;     // 0x4 battle object 1
        CfObjectActor* field_8;     // 0x8 battle object 2
        u32 field_C;                // 0xC actor id
        Flusher<CfObjectActor> mWave; // 0x10 wave target object + phase counter
        CChainTemp mChainTemp;      // 0x1C (arts music slot table; address taken)
        CChainTime field_84;        // 0x84
        CChainTimer field_9C;       // 0x9C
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
void CfModel_GetSpeedRate(void* obj, f32* vec);
cf::CArtsParam* getArtsParamAtCnt(cf::CArtsSet* set, unsigned int index);
int checkArtsFull(void* param, void* actor, int flags);
void resetBattleGauge__Q22cf13CfGameManagerFv();
void processFieldEffects__Q22cf13CfGameManagerFv();

// Canonical (definition-matched) declaration from CChainActorList.cpp. The slot
// table is the leading 0x61 bytes of cf::CChainTemp, so the CChainTimer/CChain
// call sites cast their CChainTemp* to cf::CChainMusic*.
namespace cf { class CChainMusic; }


extern "C" int isArtsUsable(u32 id, u32 flag);
// (IdTable_SumValues: single winning decl lives on chain/CChainActorList.hpp.)
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
}
void CMenuArtsSelect_ResetSlotAnims();
void ChainMusic_SaveSlots(cf::CChainMusic* self, cf::CfObjectActor* owner);
void ChainMusic_RestoreSlots(cf::CChainMusic* self, cf::CfObjectActor* owner);
int lookupWorkAtAddr(void* addr);
// C++-mangled retail helper findObjectById__Fi (actor id -> action source).
extern void* findObjectById(int id);

// Data imports (plain globals - MWCC does not mangle global data names).
extern f32 lbl_eu_80656C40[3];
extern f32 lbl_eu_80656C64[3];
