#pragma once

#include <types.h>
#include "kyoshin/cf/object/IObjectInfo.hpp"

namespace cf{
    class CfObjectActor;
    class CfObjectEff;
    struct CActorParam_UnkStruct1;

    //size: 0x30?
    // Real polymorphic class: MWCC emits __vt__ + RTTI in this TU (key function
    // is the out-of-line virtual releaseEffect).
    class CSuddenCommu : public IObjectInfo {
    public:
        CSuddenCommu();
        virtual ~CSuddenCommu(){}
        virtual void releaseEffect(CfObjectEff* eff);

        //0x0: vtable
        //0x0-4: IObjectInfo?
        /* 0x04 */ s16 field_4;
        /* 0x06 */ union { struct { s16 field_6; s16 field_8; }; s16 pair_6[2]; };
        /* 0x0A */ s16 field_A;
        /* 0x0C */ s16 field_C;
        /* 0x0E */ s16 field_E;
        /* 0x10 */ u32 field_10; // voice id probed via CCharVoiceMan_IsNodeActive
        /* 0x14 */ u32 field_14;
        /* 0x18 */ float field_18;
        /* 0x1C */ float field_1C;
        /* 0x20 */ union {
            u32 field_20;
            // Voice-cue effect (bindIndexedEffect 0xC0). Accessing it through
            // the typed pointer lets MWCC's alias analysis prove the mFieldB0
            // store cannot touch the sdata2 float pool (retail issue order).
            CfObjectEff* field_20p;
        };
        /* 0x24 */ volatile u32 field_24; // volatile: retail reloads the flag word after every test (open, see followups)
        /* 0x28 */ u32 unk28;
        /* 0x2C */ float unk2C;

        // Battle-manager entry points.
        void resetPairingState();
        void driveFrame();
        unsigned long isStateActive();
        void dispatchAttacker(CfObjectActor* attacker, CfObjectActor* target,
                              CActorParam_UnkStruct1* move);
        void dispatchPartner(CfObjectActor* attacker, CfObjectActor* target);

        // Start gate / scans.
        int canStart();
        void tallyParty();
        void resolvePhaseState();
        void rearmTimer();
        void tryStart(int playerIdx, int type, CfObjectActor* player, int arg5);
        int tickActive();
        void markCommuVoices();
        void clearCommuVoices();
        void playCue(int playerIdx, int num);

        // State handlers, dispatched through sStateFuncs[field_14].
        typedef void (CSuddenCommu::*StateFunc)();
        static StateFunc sStateFuncs[14];
        void idleNop();
        void enterBattle();
        void gatePhaseTo3();
        void gatePhaseTo4();
        void dispatchFlags();
        void playPartnerCue6();
        void branchGate7or9();
        void playPartnerCue8();
        void gatePhase9Plain();
        void playInitiatorCue10();
        void voiceEndGateA();
        void playInitiatorCue12();
        void voiceEndGateB();
        void initResetState();

        // Clears the pairing timer (shared by CBattleManager reset paths).
        void resetPairTimer(){
            unk28 = 0;
            unk2C = 0.0f;
        }
    };
}
