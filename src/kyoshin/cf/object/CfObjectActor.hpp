#pragma once
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

// C-linkage imports (retail symbols are unmangled).
class CActParamData;
// getParamSelS16 is now CActParamData::getParamSelS16 (kyoshin/action/CActParamData.hpp).

// CfObjectActor::addHate tail-calls the base member
// CActorParam::addHate(void*, f32, f32, f32) (CActorParam.hpp,
// defined in CActorParam.cpp).
//


// C-ABI imports (retail symbols unmangled).
namespace cf { class CfObjectActor; struct CBattleStateEntry; }
extern "C" void releaseVisionSlot(cf::CfObjectActor* actor, const cf::CBattleStateEntry* entry);   // vision slot release


#include "kyoshin/menu/CMenuBattleDamageSymbols.hpp"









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
        virtual void clearStatusPair();  //0x5A8
        virtual void flushStatusPair();  //0x5AC
        virtual void takeDamageValue(float value, int arg);  //0x5B0
        virtual float CfObject_getMoveHeadAngle();      //0x5B4 (CfObject slot 0xCC)
        virtual float getAdjustedFacing();  //0x5B8
        virtual float readActionScale();  //0x5BC
        virtual int sharesMoveFlags(CfObjectActor* other);  //0x5C0
        virtual void CfObject_pushRefreshValue(float value); //0x5C4 (CfObject slot 0x88)
        virtual void CfObjectMove_setTargetC4Arg(u32 id); //0x5C8 (Move slot 0x1DC)
        virtual u32 getActionSrcId() { return mActionSrcId; } //0x5CC
        virtual void clearActionSrcId() { mActionSrcId = -1; } //0x5D0

        // Query one actor status: the state word is copied out of the
        // CActorState sub-object and passed by address to testActorStatus.
        long hasActorStatus(u32 mask) {
            u32 state = *mObjectState->getStateData();
            return testActorStatus(this, &state, mask);
        }

        // name-guess: number of the running action (1-based, 0 for none). Retail reads it through
        // this accessor: dispatchPadAction has its registers only with the call.
        s32 getActionNo() { return getMove()->mActionNo; }

        // Character-voice play gate (defined in CCharVoiceMan.cpp).
        int CharVoiceMan_TryPlayCharVoice();

        // Overrides that reuse an existing offset-0 slot (CActorParam tail).
        virtual const char* CObjectParam_getObjectName();       //0x98 (also CBattleState 0x10, CObjectParam 0x40)
        virtual CfObjectActor* getOwner() { return this; } //0x9C
        virtual const CfObjectActor* getOwner() const { return this; } //0xA0
        virtual void revive(int val);   //0xAC (resetActorState)
        virtual void setScale(float val);   //0xE8
        virtual float getScale();           //0xF0
        virtual void setHp(float val);      //0x118
        virtual void addHp(float value);    //0x11C
        virtual void applyDamage(float value, DamageType type, int dir, int flags);  //0x120
        virtual void addDownGauge(int delta);   //0x16C
        virtual void addFaintGauge(int delta);  //0x184
        virtual void addHate(CfObjectActor* target, float x, float y, float z); //0x2C4
        virtual void notifyEntryUpdated(CBattleStateEntry* entry); //0x360
        virtual void notifyEntryRemoved(CBattleStateEntry* entry); //0x364

        //0x0000-0x3380: CActorParam
        //0x3380-0x3E9C: CAIAction
        //0x3E9C-0x45B8: CfObjectMove
        u32 mActionSrcHandle; // 0x45B8 (handle id resolved by findObjectById)
        u32 mActionSrcId;     // 0x45BC (ctor seeds -1)
    };
}
