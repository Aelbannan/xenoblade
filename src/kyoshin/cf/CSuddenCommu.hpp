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
        // name-guess: values of mState, rows of sStateFuncs. WAIT_: until the voice is over, WAIT_INPUT: until the button was pressed or missed.
        enum State {
            STATE_IDLE = 0,
            STATE_CALL = 1,
            STATE_WAIT_START = 2,
            STATE_SHOW_CUE = 3,
            STATE_WAIT_INPUT = 4,
            STATE_PARTNER1_VOICE = 5,
            STATE_WAIT_PARTNER1 = 6,
            STATE_PARTNER2_VOICE = 7,
            STATE_WAIT_PARTNER2 = 8,
            STATE_CLOSING_VOICE = 9,
            STATE_WAIT_CLOSING = 10,
            STATE_FAILURE_VOICE = 11,
            STATE_WAIT_FAILURE = 12,
            STATE_RESET = 13
        };

        // name-guess: values of mType, what the encouragement is for: an attack that missed or that the
        // armour took, a critical hit, an evaded attack, a defeated enemy, all others are DEFEATED.
        enum Type {
            TYPE_MISS = 0,
            TYPE_CRITICAL = 1,
            TYPE_EVADE = 2,
            TYPE_DEFEAT = 3,
            TYPE_OTHERS_DOWN = 4
        };

        // name-guess: second argument of playCue.
        enum Cue {
            CUE_CALL = 0,
            CUE_PARTNER1 = 1,
            CUE_FAILURE = 2,
            CUE_PARTNER2 = 3,
            CUE_ANSWER = 4,
            CUE_CLOSING = 5
        };

        // name-guess: bits of mFlags.
        enum CommuFlag {
            COMMU_READY = 0x1, // in battle, nobody is busy and two members are free
            COMMU_PARTY_STOPPED = 0x2, // the others stand still (stopActors)
            COMMU_FOLLOW_UP = 0x4, // success with the follow-up move
            COMMU_INPUT = 0x8, // the button is asked for
            COMMU_CUE = 0x10, // the cue is shown before that
            COMMU_BEST = 0x20, // result of the button
            COMMU_GOOD = 0x40,
            COMMU_MISSED = 0x80
        };

        CSuddenCommu();
        virtual void releaseEffect(CfObjectEff* eff);

        /* 0x04 */ s16 mInitiator;    // party slot of the member that begins
        /* 0x06 */ union { struct { s16 mPartner1; s16 mPartner2; }; s16 mPartners[2]; }; // party slots of those that answer
        /* 0x0A */ s16 mPartnerCount;
        /* 0x0C */ s16 mType;         // Type
        /* 0x0E */ s16 mVoiceType;    // table of the first voice
        /* 0x10 */ u32 mVoiceId;      // running voice
        /* 0x14 */ u32 mState;        // index into sStateFuncs
        /* 0x18 */ float mTimer;      // frames until the next one may start
        /* 0x1C */ float mCueTimer;   // frames since the cue appeared
        /* 0x20 */ union {
            u32 mCueRaw;
            // Effect that announces the button.
            CfObjectEff* mCue;
        };
        /* 0x24 */ volatile u32 mFlags; // volatile: retail reads the flags again after every test
        /* 0x28 */ u32 unk28; // nothing reads these two
        /* 0x2C */ float unk2C;

        // Battle-manager entry points.
        void reset();
        void update();
        bool isActive();
        void onAttack(CfObjectActor* attacker, CfObjectActor* target,
                              CActorMove* move);
        void onEvade(CfObjectActor* attacker, CfObjectActor* target);

        // Start gate / scans.
        bool canStart();
        void succeed();
        void fail();
        void updateTimer();
        void tryStart(int playerIdx, int type, CfObjectActor* player, int bonus);
        int updateActive();
        void stopActors();
        void releaseActors();
        inline void resumeActors();
        void playCue(int playerIdx, int num);

        // State handlers, dispatched through sStateFuncs[mState].
        typedef void (CSuddenCommu::*StateFunc)();
        static StateFunc sStateFuncs[14];
        void idleNop();
        // name-guess: named after the states.
        void callPartners();
        void waitStart();
        void waitCue();
        void waitInput();
        void playPartner1Voice();
        void waitPartner1();
        void playPartner2Voice();
        void waitPartner2();
        void playClosingVoice();
        void waitClosing();
        void playFailureVoice();
        void waitFailure();
        void finish();

        // Clears two members that nothing reads. name-guess
        void resetPairTimer(){
            unk28 = 0;
            unk2C = 0.0f;
        }
    };
}

// Both are empty; CBattleManager calls them. name-guess
void suddenCommuStubUpdate(u32* state);
void suddenCommuStubHit(u32* state, cf::CfObjectActor* actor);
