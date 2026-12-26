#pragma once

#include <types.h>

namespace cf {
    // name-guess: what an object does, the values of CObjectState::mState: a number in the low six bits, the order of the
    // AI in the next five, flags above. CActorState::setActorStatus sets them, testActorStatus tests them and the groups.
    // Not named, as their meaning is not known: 2 (counts as talking, nothing sets it), 0x11 (counts as casting, move
    // state 1) and 0x1B (nothing sets it).
    enum ActorState {
        ACTOR_STATE_TALK = 0x1,
        ACTOR_STATE_IDLE = 0x3, // out of battle
        ACTOR_STATE_JUMP = 0x4, // out of battle
        ACTOR_STATE_LOST_TARGET = 0x5, // battle: nobody left to attack, ends it after a moment
        ACTOR_STATE_BATTLE = 0x6, // ready for the next action
        ACTOR_STATE_BATTLE_START = 0x7, // draws the weapon
        ACTOR_STATE_BATTLE_END = 0x8, // puts it away
        ACTOR_STATE_ATTACK = 0x9,
        ACTOR_STATE_ARTS = 0xA,
        ACTOR_STATE_TALENT_ARTS = 0xB,
        ACTOR_STATE_HURT = 0xD, // took damage without any other reaction, in battle
        ACTOR_STATE_HURT_OUT_OF_BATTLE = 0xE,
        ACTOR_STATE_HURT_DOWN = 0xF, // while it was down
        ACTOR_STATE_CAST = 0x10, // charges an arts
        ACTOR_STATE_DODGE = 0x12, // an attack missed it or was blocked
        ACTOR_STATE_GUARD = 0x13, // guarded a blow
        ACTOR_STATE_REPELLED = 0x14, // its blow was guarded or did nothing
        ACTOR_STATE_FAINT = 0x15,
        ACTOR_STATE_FALL_DOWN = 0x16,
        ACTOR_STATE_DOWN = 0x17, // lies on the ground
        ACTOR_STATE_GET_UP = 0x18,
        ACTOR_STATE_KNOCK_BACK = 0x19,
        ACTOR_STATE_BLOWN_AWAY = 0x1A,
        ACTOR_STATE_DEFEATED = 0x1C, // plays the action of its defeat
        ACTOR_STATE_REVIVE = 0x1D, // gets up again
        ACTOR_STATE_GONE = 0x1E, // the defeat is over
        ACTOR_STATE_COMMAND = 0x1F, // ACTION_COMMAND: help for others, chain attack

        // orders, given by the actions AI_ACTION_CIRCLE to AI_ACTION_FOLLOW_LEADER
        ACTOR_STATE_ORDER_NONE = 0x40,
        ACTOR_STATE_ORDER_CIRCLE = 0x80,
        ACTOR_STATE_ORDER_BACK_OFF = 0xC0,
        ACTOR_STATE_ORDER_APPROACH_0 = 0x100,
        ACTOR_STATE_ORDER_APPROACH_5 = 0x140,
        ACTOR_STATE_ORDER_APPROACH_10 = 0x180,
        ACTOR_STATE_ORDER_PURSUE = 0x1C0,
        ACTOR_STATE_ORDER_GO_BESIDE = 0x200,
        ACTOR_STATE_ORDER_GO_BEHIND = 0x240,
        ACTOR_STATE_ORDER_WARP_BEHIND = 0x280,
        ACTOR_STATE_ORDER_STOP = 0x2C0,
        ACTOR_STATE_ORDER_FOLLOW_LEADER = 0x300,

        // groups, only for tests
        ACTOR_STATE_ANY_HURT = 0x800,
        ACTOR_STATE_ANY_ACTION = 0x801, // ATTACK, ARTS, TALENT_ARTS
        ACTOR_STATE_OUT_OF_BATTLE = 0x802, // IDLE, JUMP, BATTLE_END, LOST_TARGET, HURT_OUT_OF_BATTLE
        ACTOR_STATE_IN_BATTLE = 0x803,
        ACTOR_STATE_ANY_TALK = 0x804, // TALK, 2
        ACTOR_STATE_ANY_DOWN = 0x805, // FALL_DOWN, DOWN, HURT_DOWN
        ACTOR_STATE_ANY_CAST = 0x806, // CAST, 0x11
        ACTOR_STATE_ANY_ORDER = 0x807, // all but ORDER_NONE

        // flags
        ACTOR_STATE_TURNS = 0x1000, // turns to the one it will talk to (ACTION_TURN)
        ACTOR_STATE_MUTTERS = 0x2000, // an npc says its own line
        ACTOR_STATE_HELD = 0x4000, // stands still in a vision or chain attack
        ACTOR_STATE_FIGHTS = 0x100000, // enemies and party members
        ACTOR_STATE_TARGET_DEFEATED = 0x400000, // by its own move
        ACTOR_STATE_NO_TARGET = 0x800000, // the target is gone
        ACTOR_STATE_DEFEAT_HANDLED = 0x2000000,
        ACTOR_STATE_HP_GONE = 0x4000000, // the action of the defeat was started
        ACTOR_STATE_NOT_ATTACKED_YET = 0x8000000,
        ACTOR_STATE_NOT_HIT_YET = 0x10000000,
        ACTOR_STATE_ITEM_GIVEN = 0x20000000, // what it drops was handed out
        ACTOR_STATE_DEFEAT_COUNTED = 0x40000000,
        ACTOR_STATE_START_EFFECTS_DONE = 0x80000000 // the effects for the start of a battle
    };

    // name-guess: the actions of an object, first argument of CfObjectMove::startAct and CActParamAnim::startAnimSlot,
    // most named by the ActorState that CfObjectImplMove::onTransition sets for them. Not named: 0x21 to 0x2A of an npc
    // are motions of its own, which a talk leaves alone (0x21 also opens a treasure box, 0x24 is the action that a
    // script starts on a gimmick), and 0x34 to 0x65 are the gestures of a talk (CTagProcessor).
    enum ActionKind {
        ACTION_IDLE = 0x1, // or what fits the move state: stands in battle, lies on the ground
        ACTION_ATTACK = 0x2, // auto attack, arts and talent arts, by CActorMove::mActionNo
        ACTION_TURN = 0x3, // turns to the one it will talk to
        ACTION_HURT = 0x4, // took damage without any other reaction
        ACTION_DEFEATED = 0x5,
        ACTION_JUMP = 0x6,
        ACTION_BATTLE_END = 0x7,
        ACTION_FALL_DOWN = 0xB,
        ACTION_FAINT = 0xC,
        ACTION_CAST = 0x11,
        ACTION_BATTLE_START = 0x12,
        ACTION_COMMAND = 0x1B,
        ACTION_APPEAR = 0x1C, // an enemy that comes up at its place
        ACTION_KNOCK_BACK = 0x1D,
        ACTION_BLOWN_AWAY = 0x1E,
        ACTION_SPEAK = 0x1F, // says the text of a talk window
        ACTION_DODGE = 0x2C, // started by CBattleManager for RESULT_EVADED and RESULT_BLOCKED
        ACTION_REPELLED = 0x2D,
        ACTION_GUARD = 0x2E,
        ACTION_REVIVE = 0x2F,
        ACTION_GET_UP = 0x30,
        ACTION_BREAK_OFF = 0x31, // as IDLE, but the action before it was not finished
        ACTION_ON_ROUTE = 0x66 // an enemy at a point of its route or at the call point
    };

    // name-guess: the branch of ACTION_COMMAND, third argument of startAct.
    enum CommandBranch {
        COMMAND_BRANCH_HELP_UP = 0,
        COMMAND_BRANCH_WAKE = 1,
        COMMAND_BRANCH_ENCOURAGE = 2,
        COMMAND_BRANCH_CHAIN_START = 3,
        COMMAND_BRANCH_REVIVE = 4,
        COMMAND_BRANCH_CHAIN_END = 5,
        COMMAND_BRANCH_CHEER = 6, // after a level or when it was encouraged
        COMMAND_BRANCH_LURE = 0x63 // lures one enemy (CArtsSelectState::COMMAND_LURE)
    };

    // name-guess: the bits of CObjectState::mFlags. Most ask the controller of the object for something, which clears the
    // bit when it starts it.
    enum ActorRequest {
        ACTOR_WANTS_TALK = 0x1, // turns to the other one, then ACTOR_STATE_TALK
        ACTOR_WANTS_TURN = 0x4, // to its new target
        ACTOR_WANTS_MUTTER = 0x8, // ACTOR_STATE_MUTTERS
        ACTOR_KEEPS_TALK = 0x10, // script command holdTalk
        ACTOR_WANTS_BATTLE_START = 0x100,
        ACTOR_WANTS_BATTLE_END = 0x200,
        ACTOR_DEFEAT_SHOWN = 0x400, // the action of its defeat has reached the end
        ACTOR_WANTS_COMMAND = 0x800 // the player picked a command
    };

    //min size: 0x10
    class CObjectState {
    public:
        CObjectState() : mFlags(0), mState(0), mPrevState(0) {}

        virtual void setObjFlags(u32 bits) { mFlags |= bits; }  //0x8
        virtual int checkObjFlags(int mask) { return (mFlags & (u32)mask) != 0 ? 1 : 0; }  //0xC
        virtual void clearObjFlags(u32 mask) { mFlags &= ~mask; }  //0x10
        virtual void resetObjFlags() { mFlags = 0; }  //0x14
        virtual void setObjState(int state) {
            if ((u32)state < 0x3f)
                clearObjState(0x3f);
            mState |= (u32)state;
        }  //0x18
        virtual void resetObjState() { mState = 0; }  //0x1C
        virtual void clearObjState(int mask) { mState &= ~mask; }  //0x20
        virtual int checkObjState(int mask) {
            if ((u32)mask < 0x3F) {
                u32 f = mState & 0x3F;
                return (u32)mask == f;
            }
            return (mState & (u32)mask) != 0;
        }  //0x24
        virtual int checkPrevObjState(int mask) {
            if ((u32)mask < 0x3F) {
                u32 f = mPrevState & 0x3F;
                return (u32)mask == f;
            }
            return (mPrevState & (u32)mask) != 0;
        }  //0x28
        // The callers disagree on the second parameter: pluginEve, CtrlNpc, ocUnit and CArtsInfo set it, those that go
        // through a scene item interface do not.
        virtual bool isObjStateChanged(int mask, int flag) {
            // flag != 0: mask is new in mState; 0: mask has gone from it.
            int realArg = mask;
            bool result;
            if (flag != 0) {
                result = false;
                if (checkPrevObjState(realArg) == 0 && checkObjState(realArg) != 0) {
                    result = true;
                }
            } else {
                result = false;
                if (checkPrevObjState(realArg) != 0 && checkObjState(realArg) == 0) {
                    result = true;
                }
            }
            return result;
        } //0x2C
        virtual u32* getObjState() { return &mState; } //0x30
        virtual u32* getPrevObjState() { return &mPrevState; } //0x34
        virtual void savePrevObjState() { mPrevState = mState; } //0x38

        u32 mFlags; // 0x04 ActorRequest
        u32 mState; // 0x08 ActorState
        u32 mPrevState; // 0x0C mState at the last savePrevObjState
    };
}
