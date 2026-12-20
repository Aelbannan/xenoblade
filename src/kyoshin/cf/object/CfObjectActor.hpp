#pragma once
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

// Retail float constants still referenced by CfObjectActor functions (SDA2 access).

extern const float lbl_eu_8066773C;   // CfObject_UnkVirtualFunc179 CfObjectMove vf70 arg

extern u32 gmPauseFlags;     // mode bitfield (.sbss; bit 0x800 gates the 33 path)

extern const float lbl_eu_80667764;         // CActorParam_applyDamage 0xFC/0x100 gauge scale
extern const float lbl_eu_8066776C;         // CfObjectActor_readActionScale null-pointer fallback




// ptmf constant (3 words: this-offset / fn / this) compared against
// CBattleManager+0x28354 by CActorParam_applyDamage.
extern const u32 sVisionPairEngagePtmf[3];



// C-linkage imports (retail symbols are unmangled).
class CActParamData;
// getParamSelS16 is now CActParamData::getParamSelS16 (kyoshin/action/CActParamData.hpp).

// CfObjectActor::CActorParam_addHate tail-calls the base member
// CActorParam::CActorParam_addHate(void*, f32, f32, f32) (CActorParam.hpp,
// defined in CActorParam.cpp).
//


// C-ABI imports (retail symbols unmangled).
namespace cf { class CfObjectActor; struct CBattleStateEntry; }
extern "C" void releaseVisionSlot(cf::CfObjectActor* actor, cf::CBattleStateEntry* entry);   // vision slot release


#include "kyoshin/menu/CMenuBattleDamageSymbols.hpp"





// Cumulative status/chain/arts damage multiplier (CBattleManager.cpp,
// retail-unmangled). obj = attacker, target = defender, source = move record.
namespace cf { class CfObjectActor; struct CActorParam_UnkStruct1; }
extern "C" float calcBattleDamage(cf::CfObjectActor* obj, cf::CfObjectActor* target,
                                  cf::CActorParam_UnkStruct1* source);




extern "C" int __ptmf_cmpr(void* a, void* b);

namespace cf {
    // size: 0x45C0
    //
    // Hierarchy (retail __vt__Q22cf13CfObjectActor, four RTTI groups):
    //   +0x0000 CActorParam  : CActorState (+0x0, 1 slot), CBattleState (+0x8,
    //                          32 slots, then CActorParam's own 181-slot tail)
    //   +0x3380 CAIAction    (2 slots, offset-to-top -0x3380)
    //   +0x3E9C CfObjectMove : CfObjectModel : CfObject : CObjectParam :
    //                          CObjectState (offset-to-top -0x3E9C)
    // MWCC appends the virtuals a class declares to the vtable group of its
    // LAST base (here CfObjectMove's), so the CfObjectActor tail (0x5A0..)
    // follows the CfObjectMove slots. Overrides of slots that already have an
    // offset-0 entry (the CActorParam tail) get no new slot; overrides of
    // CfObjectMove-chain slots get a direct tail slot plus an @16028@ thunk,
    // and overrides of CBattleState slots get @8@ thunks.
    class CfObjectActor : public CActorParam, public CAIAction, public CfObjectMove {
    public:
        CfObjectActor();
        // Tail of the CfObjectMove group, in declaration order (0x5A0..0x5D0).
        virtual ~CfObjectActor() {}                     //0x5A0
        virtual int CfObjectMove_hasActorScale() { return 1; } //0x5A4 (Move slot 0x200)
        virtual void CfObjectActor_clearStatusPair();  //0x5A8
        virtual void CfObjectActor_flushStatusPair();  //0x5AC
        virtual void CfObjectActor_takeDamageValue(float value, int arg);  //0x5B0
        virtual float CfObject_getMoveHeadAngle();      //0x5B4 (CfObject slot 0xCC)
        virtual float CfObjectActor_getAdjustedFacing();  //0x5B8
        virtual float CfObjectActor_readActionScale();  //0x5BC
        virtual int CfObjectActor_sharesMoveFlags(CfObjectActor* other);  //0x5C0
        virtual void CfObject_pushRefreshValue(float value); //0x5C4 (CfObject slot 0x88)
        virtual void CfObjectMove_setTargetC4Arg(u32 id); //0x5C8 (Move slot 0x1DC)
        virtual u32 CfObjectActor_getActionSrcId() { return mActionSrcId; } //0x5CC
        virtual void CfObjectActor_clearActionSrcId() { mActionSrcId = -1; } //0x5D0

        // Query one actor status: the state word is copied out of the
        // CActorState sub-object and passed by address to testActorStatus.
        long hasActorStatus(u32 mask) {
            u32 state = *CActorState::unk4->getStateData();
            return testActorStatus(this, &state, mask);
        }

        // Character-voice play gate (defined in CCharVoiceMan.cpp).
        int CharVoiceMan_TryPlayCharVoice();
        int queryVoxArts(int flags);

        // Overrides that reuse an existing offset-0 slot (CActorParam tail).
        virtual void* CObjectParam_getParamPtr();       //0x98 (also CBattleState 0x10, CObjectParam 0x40)
        virtual CfObjectActor* CBattleState_getOwner() { return this; } //0x9C
        virtual void* CBattleState_callOwnerObject() { return this; }  //0xA0
        virtual void CActorParam_UnkVirtualFunc6(int val);   //0xAC (resetActorState)
        virtual void CActorParam_setScale(float val);   //0xE8
        virtual float CActorParam_getScale();           //0xF0
        virtual void CActorParam_setHp(float val);      //0x118
        virtual void CActorParam_addHp(float value);    //0x11C
        virtual void CActorParam_applyDamage(float value, int a, int b, int c);  //0x120
        virtual void CActorParam_addGauge(int delta);   //0x16C
        virtual void CActorParam_addSecondGauge(int delta);  //0x184
        virtual void CActorParam_addHate(void* arg, float x, float y, float z); //0x2C4
        virtual void CBattleState_notifyEntryUpdated(CBattleStateEntry* entry); //0x360
        virtual void CBattleState_getLinkedActorId(CBattleStateEntry* entry); //0x364

        // Caller spellings for the CActorParam scale slots.
        void CActorParam_propagateScale(float val) { CActorParam_setScale(val); }
        float CActorParam_getSubScale() { return CActorParam_getScale(); }

        //0x0000-0x3380: CActorParam
        //0x3380-0x3E9C: CAIAction
        //0x3E9C-0x45B8: CfObjectMove
        u32 mActionSrcHandle; // 0x45B8 (handle id resolved by findObjectById)
        u32 mActionSrcId;     // 0x45BC (ctor seeds -1)
    };

    // Status-entry view for the findBattleStatusEntry results used by
    // CActorParam_applyDamage: u32 marker at +0x8, s32 value at +0x10,
    // s16 gauge at +0x14.
    struct CfStatusEntry {
        u8 _pad[0x8];
        u32 field_0x8;   // 0x8
        u8 _pad0C[0x4];  // 0xC
        s32 field_0x10;  // 0x10
        s16 field_0x14;  // 0x14
        u8 _pad16[2];    // 0x16-0x17
        s16 field_0x1A;  // 0x1A (E08E8 s1A)
    };

    // 12-byte ptmf copy built by CActorParam_applyDamage from
    // sVisionPairEngagePtmf and compared against CBattleManager+0x28354.
    struct CfPtmf3 {
        u32 field_0;  // 0x0
        u32 field_4;  // 0x4
        u32 field_8;  // 0x8
    };


    // View of CfObjectActor's pointer at absolute offset 0x04 (the
    // CActorState sub-object pointer): its vtable slot +0x30 returns a u32*
    // whose first word is the actor id queried by testActorStatus.
    struct CfActorField04 {
        u8 _pad[0x4];
        u8* field_0x04;  // 0x04
    };

    // u16/u32/s16 -> float conversion helper (CfMapEffectManager.hpp
    // convention): the retail builds the 0x43300000-prefixed bit pattern in
    // memory and subtracts the shared sdata2 magic double, so the pool reloc
    // matches the retail constant instead of an MWCC-synthesised @N entry.
    union CfActorF64Conv {
        u32 w[2];
        double d;
    };
}
