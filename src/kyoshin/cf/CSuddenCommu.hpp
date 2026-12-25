#pragma once

#include <types.h>
#include "kyoshin/cf/object/IObjectInfo.hpp"

namespace cf{
    class CfObjectActor;
    class CfObjectEff;
    struct CActorMove;

    // Encouragement between party members in battle: the player has to press the button in time.
    // name-guess: members named by use.
    class CSuddenCommu : public IObjectInfo {
    public:
        CSuddenCommu();
        virtual void releaseEffect(CfObjectEff* eff);

        /* 0x04 */ s16 mInitiator;    // party slot of the member that begins
        /* 0x06 */ union { struct { s16 mPartner1; s16 mPartner2; }; s16 mPartners[2]; }; // party slots of those that answer
        /* 0x0A */ s16 mPartnerCount;
        /* 0x0C */ s16 mType;         // 0 and 1 hit with move flag 0x40 or 0x100, 2 member hit, 3 enemy defeated, 4 others down
        /* 0x0E */ s16 mVoiceType;    // table of the first voice
        /* 0x10 */ u32 mVoiceId;      // running voice
        /* 0x14 */ u32 mState;        // index into sStateFuncs
        /* 0x18 */ float mTimer;      // frames until the next one may start
        /* 0x1C */ float mCueTimer;   // frames since the cue appeared
        /* 0x20 */ union {
            u32 mCueRaw;
            // Effect that announces the button. The typed access gives retail's order of the stores.
            CfObjectEff* mCue;
        };
        /* 0x24 */ volatile u32 mFlags; // volatile: retail reloads the flag word after every test (open, see followups)
        /* 0x28 */ u32 unk28;
        /* 0x2C */ float unk2C;

        // Battle-manager entry points.
        void resetPairingState();
        void driveFrame();
        unsigned long isStateActive();
        void dispatchAttacker(CfObjectActor* attacker, CfObjectActor* target,
                              CActorMove* move);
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

        // State handlers, dispatched through sStateFuncs[mState].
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
