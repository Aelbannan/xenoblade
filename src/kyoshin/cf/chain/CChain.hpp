#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/chain/CChainMember.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/chain/CChainTime.hpp"
#include "kyoshin/cf/chain/CChainChance.hpp"
#include "kyoshin/cf/chain/CChainCombo.hpp"
#include "kyoshin/menu/CBattleChainMenuState.hpp"
#include "kyoshin/CErrMesEntry.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)


namespace cf {

    enum CChainHeadState {
        CHAIN_STATE_IDLE = 0,
        CHAIN_STATE_LINK_SCAN = 1,
        CHAIN_STATE_LINK_CHECK = 2,
        CHAIN_STATE_ADVANCE_LINK = 3,
        CHAIN_STATE_TRY_EXTEND = 4,
        CHAIN_STATE_EXTEND = 5,
        CHAIN_STATE_LINK_ACCEPT = 6,
        CHAIN_STATE_LINK_TIMER_A = 7,
        CHAIN_STATE_LINK_TIMER_B = 8,
        CHAIN_STATE_SET_TIMERS = 9,
        CHAIN_STATE_DRIVE_EXTEND = 10,
        CHAIN_STATE_WAIT_VOICE = 11,
        CHAIN_STATE_MEMBER_ADVANCE = 12,
        CHAIN_STATE_MEMBER_RELINK = 13,
        CHAIN_STATE_MEMBER_SWITCH = 14,
        CHAIN_STATE_CHANCE_ROLL = 15,
        CHAIN_STATE_ACTION_SELECT = 16,
        CHAIN_STATE_TIMER_11 = 17,
        CHAIN_STATE_TARGET_STATUS = 18,
        CHAIN_STATE_ACTION_CHECK = 19,
        CHAIN_STATE_ARTS_CHECK = 20,
        CHAIN_STATE_COUNTER_DRAIN = 21,
        CHAIN_STATE_CANCEL = 22,
        CHAIN_STATE_RELINK_17 = 23,
        CHAIN_STATE_RELINK_18 = 24,
        CHAIN_STATE_TEARDOWN = 25,
        CHAIN_STATE_END = 26
    };

    //size: 0x1F0C?
    class CChain {
    public:
        // The head sub-object is part of CChain's real layout: the chain
        // state machine and CBattleManager read these fields through mHead.
        CChain();
        void AccumGaugeDelta(cf::CChainFlag* flag, float f1);
        void StartArtsCombo(cf::CfObjectActor* target);
        void TickChain();
        void AdvanceChainLink();
        void TryExtend();
        void DriveChainExtend();
        int TryActivateChain(cf::CfObjectActor* param);
        int CheckActivateReady(cf::CfObjectActor* param);
        bool isValidChain(CfObjectActor* actor, int a3);
        int ScanGimmickArts();
        int ProbeActorReady(CfObjectActor* target);

        // Battle chain types: 1..0x18.
        int isBattleType() {
            int ok = 0;
            if (cf::CHAIN_STATE_LINK_SCAN <= mHead.field_2 &&
                mHead.field_2 <= cf::CHAIN_STATE_RELINK_18) {
                ok = 1;
            }
            return ok;
        }

        // Head fields of CChain used by CChain_TickChain's state machine: the
        // 0x18-byte head region with typed fields (s8 index bytes, u8 state/flag
        // bytes, the u32 arts-index word at +0xC and the f32 gauge at +0x14).
        struct CChainHeadFields {
            s8 field_0;      //0x0 current member index
            s8 field_1;      //0x1 last member index
            u8 field_2;      //0x2 chain state
            u8 field_3;      //0x3
            u8 field_4;      //0x4
            u8 field_5;      //0x5 chain-direction flag
            u8 field_6;      //0x6
            u8 field_7;      //0x7
            u8 field_8;      //0x8
            u8 field_9;      //0x9
            u8 field_A;      //0xA
            u8 field_B;      //0xB
            u32 field_C;     //0xC arts index
            u8 field_10;     //0x10
            u8 field_11[3];  //0x11
            f32 field_14;    //0x14 chain gauge
        };
        ~CChain(){}
        void CChain_ResetChainState();
        void chkActorList(CfObjectActor* actor);
        void RegisterCombo(CfObjectActor* target);
        void NotifyStateChange(u32 param);
        int ValidateTarget(CfObjectActor* target);
        bool HasMemberEntry(CfObjectActor* target);

        union {
            u8 unk0[0x18];           // legacy byte view still used by menu callers
            CChainHeadFields mHead;  // typed head member used by the chain state machine
        };
        CChainActorList mChainActorList; //0x18
        CChainMember mChainMember; //0x1DC8
        CChainTimer mChainTimer1; //0x1EB4
        CChainTimer mChainTimer2; //0x1EBC
        CChainTime mChainTime; //0x1EC4
        CChainChance mChainChance; //0x1EDC
        CChainCombo mChainCombo; //0x1EF4
        CBattleChainMenuState mChainMenu; //0x1F0C
        CErrMesEntry mErrMes; //0x1F14
        void UpdatePerFrame();
    };

    // The battle objects reached through cf::CChainActor::unk0 are
    // cf::CfObjectActor; call sites use its real bases (CActorParam,
    // CBattleState, CAIAction, CfObjectMove) directly.


    // Timing-result object returned by the embedded voice sub-object's
    // vtable slot 0x110 (CChainActor::checkVoice compares its +0x14 float against
    // lbl_eu_80668A60).
    class CChainVoiceRes {
    public:
        u8 _pad0[0x14];
        f32 field_14;           // 0x14
    };

    // Holder for CChainActor::checkVoice:
    // loads the battle object through this holder before probing slot
    // 0x110 / the move sub-object / +0x3F60).
    class CChainVoiceHolder {
    public:
        CfObjectActor* field_0; // 0x0
    };

    // 32-byte table entry probed by CChain_DriveChainExtend at +0xD (signed: retail
    // compares the byte with cmpwi).
    class CChainArt214Entry {
    public:
        u8 field_0[0xD];
        s8 field_0xD;              // 0xD
    };

    // Layout mirror of CChain used by CChain::NotifyStateChange:
    // as a CChainList member so member-array accesses fold the 0x1DC8 offset
    // into the load (a C-style cast of &self->mChainMember would materialize
    // the base into a register first).
    struct CChainMemberListMirror {
        u8 unk0[0x18];
        CChainActorList mChainActorList; //0x18
        CChainList mChainMember;         //0x1DC8
        u8 unk1EB4[0x1F0C - 0x1EB4];
    };

}

#include "kyoshin/cf/chain/CChainApi.hpp"
