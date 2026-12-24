#pragma once

#include <types.h>
#include <cstring>
#include "kyoshin/cf/IFactoryEvent.hpp"
#include "kyoshin/cf/IBattleEvent.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/chain/CChain.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "monolib/util/reslist.hpp"

// Lean public header: the class plus the types it holds by value. The
// CBattleManager.cpp-only views and C-linkage imports live in
// kyoshin/cf/CBattleManagerImports.hpp.


namespace cf {
    class CfObject;
    struct CBattleStateEntry;
    struct CActorParam_UnkStruct1;
    class CActorParam;
    class CfObjectActor;
    class CfObjectEff;
}

namespace cf{
    class UnkClass_80192BF4 {
    public:
        UnkClass_80192BF4();
        void reset();
        void refreshAccum(CActorParam* obj);
        void updateTimer();

        /* 0x00 */ u32 field_0x00; // counter/state
        /* 0x04 */ f32 field_0x04; // timer/accumulator
        /* 0x08 */ f32 field_0x08; // value
    };

    // 8 bytes: 4-byte key + 1-byte count + 3 padding
    struct CBattleManager_Struct1 {
        s32 key;    // +0x00
        u8 count;   // +0x04
        u8 pad[3];  // +0x05..0x07
    };

    struct CBattleManager_Struct2 {
        CBattleManager_Struct2(){
            // POD walk: declare end first (Rule A → r31) but assign start
            // first so the addi order matches the implicit array ctor.
            CBattleManager_Struct1* end;
            CBattleManager_Struct1* start = unk0;
            end = unk0 + 32;
            do {
                std::memset(start, 0, sizeof(*start));
                start++;
            } while (start < end);
            clear();
        }

        void clear(){
            std::memset(unk0, 0, sizeof(unk0));
        }

        CBattleManager_Struct1 unk0[32];
    };

    //size: 0x283D8
    class CBattleManager : public IFactoryEvent {
    public:
        CBattleManager();
        virtual ~CBattleManager(); //0x8
        virtual void FactoryEvent2(CfObject* obj); //0x10
        virtual void setPartyMaskFlag(u32 mask, u32 enable); //0x1C
        virtual void CBattleMan_ClearStateMask(u32 mask); //0x20
        virtual void CBattleMan_ZeroStateMask(); //0x24
        virtual s32 CheckUnk84Flag(u32 mask); //0x28
        virtual int CBattleMan_TickVision(CfObjectActor* obj, CActorParam_UnkStruct1* move); //0x2C
        virtual int CBattleMan_QueryVision(CfObjectActor* obj, CfObjectActor* obj2); //0x30
        virtual void CBattleMan_SetTimers(float a, float b, unsigned long c); //0x34
        virtual void CBattleMan_ResetTimer(); //0x38
        virtual void CBattleMan_EmitVisionEvent(CfObjectEff* effect); //0x3C

        CVisionSub* CBattleMan_FetchVisionObj();

        static CBattleManager* getInstance();
        CChain* getChain() { return &mChain; }
        CVision* getVision() { return &mVision; }
        // name-guess: isVisionState. Static helper; retail copies the ptmf
        // argument before calling getInstance and folds mVision.mState into
        // one offset (applyDamage).
        static bool isVisionState(CVision::StateFunc state) { return getInstance()->mVision.mState == state; }
        static CBattleManager* spInstance;
        // TUs that cannot include this class reach the same retail symbol

        static void getBattleStateA();
        static void getBattleStateB();
        void resetBattleState();
        void setPartyFlagReset(u32 value);
        void bumpUnk94Key(s32 key);
        s32 findActorByKind(s32 kind);
        void raiseBattleFlag10();
        void dropBattleFlag10();
        void sendActorEvent(cf::CfObjectActor* arg1);
        void refreshChainEnum();
        void onActorsEmpty();
        bool listHasValue(cf::CfObjectActor* actor);
        void clearEventNotify(cf::CfObjectActor* actor, u16 subId);
        int getUnk94Count(int key);
        void refreshBattleActors(f32 value, int flags);
        void processBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* arg5, cf::CActorParam_UnkStruct1* move);
        s32 func_800EC918(cf::CfObjectActor* pc, cf::CfObjectActor* acc, cf::CBattleStateEntry* evt, cf::CActorParam_UnkStruct1* tgt);
        s32 applyHitStop9(cf::CfObjectActor* accessor, cf::CBattleStateEntry* evt, cf::CActorParam_UnkStruct1* target);
        s32 applyHitStop10(cf::CfObjectActor* accessor, cf::CBattleStateEntry* evt, cf::CActorParam_UnkStruct1* target);
        void runBattleEvent(cf::CfObjectActor* accessor, cf::CBattleStateEntry* event, cf::CActorParam_UnkStruct1* target);
        void preCalcTotalDamage(cf::CfObjectActor* actor, f32* outDamage, u32* outCount);
        void previewBattleDamage(CVisionSub* actor, cf::CActorParam* obj, f32* outDamage, s32* outFlag);
        void spreadChainArtsHits(cf::CfObjectActor* target, cf::CfObjectActor* attacker, cf::CActorParam_UnkStruct1* move);
        CfObjectActor* getFirstActor();
        CfObjectActor* getNextActor(CfObject* obj);
        void markList3ActorsFlag40();
        s32 emitBattleMoveEvents(cf::CfObjectActor* actorA, cf::CfObjectActor* actorB, cf::CBattleStateEntry* evt, cf::CActorParam_UnkStruct1* stat);
        void updateBattleManager();
        void registerBattleActor(cf::CfObjectActor* actor);
        void unregisterBattleActor(cf::CfObjectActor* target);
        void initBattleActorState(cf::CfObjectActor* actor, u32 param);
        void broadcastBattleDamage(cf::CfObjectActor* target, s32 arg2, s32 arg3, s32 arg4, s32 checkId, u32 id);
        void fireActorEvent918(cf::CfObjectActor* actor, cf::CBattleStateEntry* event, u32 id, u32 arg = 0);
        void clearActorStatus(cf::CfObjectActor* actor, u32 id);
        void func_800F3970(cf::CfObjectActor* obj1, cf::CfObjectActor* obj2, s32 idx, s32 addVal);
        void dispatchBattleAI(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorParam_UnkStruct1* move);
        void setupBattleMove(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorParam_UnkStruct1* move);
        void handleBattleMoveEvent(cf::CfObjectActor* attacker, cf::CfObjectActor* enemy, cf::CActorParam_UnkStruct1* move);
        void handleMoveType45(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorParam_UnkStruct1* move);
        void prepareBattleMove(cf::CfObjectActor* arg1, cf::CfObjectActor* arg2, cf::CActorParam_UnkStruct1* move);
        void func_800DCB54(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorParam_UnkStruct1* move);
        void emitBattleEvents(cf::CfObjectActor* attacker_, cf::CfObjectActor* target_, cf::CActorParam_UnkStruct1* move_);
        void dispatchBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorParam_UnkStruct1* move);
        void updateBattleAction(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorParam_UnkStruct1* move);
        void followUpBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorParam_UnkStruct1* move);
        void evalBattleTarget(cf::CfObjectActor* actor);

        // mActorList2 holds the party-side actors (CfObject::unk64 & 2).
        u32 getPartyActorCount() const {
            return mActorList2.size();
        }

        // True when the actor is registered in mActorList1.
        bool isBattleActor(CfObjectActor* actor) {
            return mActorList1.find(actor) != mActorList1.end();
        }

        // True while a chain attack is running (chain phase 1..0x18).
        bool isChainActive() const {
            u8 phase = mChain.mHead.field_2;
            bool active = (cf::CHAIN_STATE_START <= phase && phase <= cf::CHAIN_STATE_END_VOICES);
            return active;
        }

        // Cumulative status/chain/arts damage multiplier (obj = attacker, target = defender,
        // source = move record). Static: retail callers outside the class fetch the instance
        // and drop it before the call, which passes no this.
        static float calcBattleDamage(CfObjectActor* obj, CfObjectActor* target, CActorParam_UnkStruct1* source);

        // name-guess: whether the actor can't take part in the running chain.
        static bool isOutOfChain(CfObjectActor* actor) {
            return getInstance()->mChain.ValidateTarget(actor) == 0;
        }

        // name-guess: whether a chain is running. Retail tests the negated idle state.
        static bool isChainRunning() {
            bool idle = getInstance()->unk20C8.field_0 == 0;
            return !idle;
        }

        //0x0: vtable

        reslist<CfObjectActor*> mActorList1; //0x4
        reslist<CfObjectActor*> mActorList2; //0x24
        reslist<CfObjectActor*> mActorList3; //0x44
        reslist<IBattleEvent*> mBattleEventList; //0x64
        u32 unk84; //0x84
        float unk88;
        u32 unk8C;
        float unk90;
        CBattleManager_Struct2 unk94;
        UnkClass_8018C5FC unk194; //0x194
        UnkClass_80192BF4 unk19C; //0x19C
        CChain mChain; //0x1A8
        CChainState unk20C8; //0x20C8
        CSuddenCommu mSuddenCommu; //0x216C
        CVision mVision; //0x219C

        // sound-id table (10 known entries; retail .rodata symbol)
        // static u32 lbl_804F8228[]; -> moved to global sAttackSoundIdTable

    protected:
        // (spInstance is the real static member declared above)
    };
}

// Single owner API for cf::CBattleManager. These declarations used to live in
// kyoshin/cf/CBattleManager.hpp; callers now include this header.
//
// The singleton has two spellings for the same retail symbol: the real static
// member above and this C-linkage import for TUs that keep the pointer opaque.
// (removed unused premangled getInstance__Q22cf14CBattleManagerFv)

// The old CBattleManagerSlot28 view is gone: vtable slot 0x28 is the real
// cf::CBattleManager::CheckUnk84Flag(u32) declared above.
// Inline virtual: retail emits it in the first calling TU (CtrlEnemy).
// Inline virtual: retail emits it in the first calling TU (CfGameManager).
inline void cf::CBattleManager::setPartyMaskFlag(u32 mask, u32 enable) {
    if (enable) unk84 |= mask;
    else unk84 &= ~mask;
}
inline s32 cf::CBattleManager::CheckUnk84Flag(u32 mask) { return (unk84 & mask) != 0; }

// Per-frame battle-manager update (retail-unmangled updateBattleManager).

// Battle event dispatch (retail-unmangled func_800F3970).


// CBattleMan_SetPartyFlagReset / BumpUnk94Key / FindActorByKind /
// RaiseBattleFlag10 / DropBattleFlag10 / RefreshChainEnum are now
// real cf::CBattleManager members above.

// (line-neutral)
// (line-neutral)

