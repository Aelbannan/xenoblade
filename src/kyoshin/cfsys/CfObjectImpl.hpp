#pragma once

class CActInput;

#include <types.h>
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/CCharEffect.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "monolib/core/CSchedule.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfChainPick.hpp"

namespace ml { struct CMat34; }
namespace cf { class CfObjectActor; }

// The cf::CfObjectImpl family: the "impl" object a CfObject delegates its
// action-parameter events to (CfObject::attachEffect). Hierarchy and layout
// come from the retail vtables and RTTI records:
//
//   CfObjectImpl : IActParamEvent                       (RTTI in CfGameManager)
//   CfObjectImplMove : CfObjectImpl, private CfObjectImplEffectIntf (+0xC),
//                      public IObjectInfo (+0x10)       (vtable 0xF0)
//     CfObjectImplPc   : Move   (CCharEffectPc @0x68)   (vtable 0x100)
//       CfObjectImplWalker : Pc                         (vtable 0x108)
//     CfObjectImplNpc  : Move   (CCharEffectNpc @0x68)
//     CfObjectImplObj  : Move   (CCharEffectObj @0x68, CPartsChange @0x368)
//     CfObjectImplEne  : Move, private CScheduleChild (+0x68)
//                               (CCharEffectEne @0x6C)  (vtable 0x108)
//     CfObjectImplTbox : Move
//
// Move's RTTI base list names IObjectInfo, IActParamEvent and CfObjectImpl
// only, so the +0xC base is private (its name is not recorded; the slot-1
// thunk forwards to runEffectVirtuals, hence the name-guess).
//
// The constructors are inline (retail emits their out-of-line copies in the
// creating TUs: CfGameManager and code_800B06A4), and so are the destructors
// of everything up to CfObjectImplPc (their weak copies follow the ctors in
// CfGameManager). Walker/Npc/Obj/Ene/Tbox destructors live in their own TUs.
//
// CfGameManager and code_800B06A4 still build these objects through the
// retail-named constructor shims, because retail's creating functions inline
// operator new while calling everything else out of line, and no compiler
// setting found so far reproduces that (followups, "CfObjectImpl creation
// sites parked").
//
// Stage-1 deviations (docs/orchestrator_followups.md, CfObjectImpl family):
// - Retail CfObjectImpl's own virtuals are inline/pure, so it has no key
//   function and its RTTI is emitted in CfGameManager, with the inline bodies
//   emitted at that TU's tail. While the creation sites are parked nothing
//   instantiates the vtable there, so the bodies are out-of-line members
//   defined at the same place in CfGameManager.cpp.

// Views of the objects the move impl drives (kyoshin/cfsys/CfObjectImplMove.hpp).
namespace cf { class CfObjectActor; class CfObjectMove; }
struct CfMoveContact;

namespace cf {

class CfObject;
struct CBattleStateEntry;
struct CfObjectSub54;
class IPcEffect;

// name-guess: slot names follow the retail symbols of the bodies that fill
// them in the CfObjectImplMove vtable (+0x2C..+0xB0).
class CfObjectImpl : public IActParamEvent {
public:
    CfObjectImpl() : mObject(0), mFlags(0) {}
    virtual ~CfObjectImpl() {}

    virtual void bindDriver(CfObject* obj);     // +0x2C
    virtual void toggleObjectMask8(u32 mask, bool enable); // +0x30
    virtual void clearObjectMask8(u32 mask);    // +0x34
    virtual void clearObjectFlagsAll();         // +0x38
    virtual u32 getObjectFlags();               // +0x3C
    // Defined in pluginUi.cpp in retail (its copy sits mid-TU there).
    virtual bool hasAnyFlags(u32 mask);         // +0x40
    virtual void dispatchObjectFunc19(const ml::CVec3* vec); // +0x44
    virtual ml::CVec3* dispatchObjectFunc23();  // +0x48
    virtual void dispatchObjectFuncC4(float value); // +0x4C
    virtual void dispatchObjectFunc31();        // +0x50
    virtual CfObjectSub54* getObjectSub54Ptr(); // +0x54
    virtual void dispatchObjectFunc58();        // +0x58
    virtual void dispatchObjectFunc56();        // +0x5C
    virtual void dispatchObjectFunc46(CActInput* arg); // +0x60
    virtual void dispatchObjectFunc48();        // +0x64
    virtual void* dispatchObjectFunc52b(const char* name); // +0x68
    virtual void dispatchObjectFunc53(u32 arg); // +0x6C
    virtual void rebindHandler(u32 id);  // +0x70
    virtual void startDispatch();               // +0x74
    virtual void sweepReposition();             // +0x78
    virtual void resetStateDriver();            // +0x7C
    virtual void resolveActorRef();             // +0x80
    virtual void syncBattleRoster(u32 id); // +0x84
    virtual void dispatchStart(const CBattleStateEntry* param); // +0x88
    virtual void dispatchEvent(const CBattleStateEntry* param); // +0x8C
    virtual void dispatch204(u32 id);           // +0x90
    virtual void gateEventCmd(u32 id);          // +0x94
    virtual void gatePresent(u32 id);           // +0x98
    virtual void dispatchObjectFunc52();        // +0x9C
    virtual void initFields();                  // +0xA0
    virtual void updateState();                 // +0xA4
    // Inline: its weak copy survives in CfObjectImplWalker (first in link
    // order), after that TU's destructor.
    virtual void noopA8(const ml::CVec3* vec) {} // +0xA8
    virtual void resetFull();                   // +0xAC
    virtual void pushEventId();                 // +0xB0

    CfObject* mObject; // 0x04
    u32 mFlags;        // 0x08
};

// name-guess (private base: no RTTI name recorded). Slot 1 is overridden by
// CfObjectImplMove::runEffectVirtuals. It takes one argument: Pc's override
// keeps r4 alive across its own call and hands it to the Move body (the arg's
// type is a guess; Move and Ene ignore it).
class __declspec(novtable) CfObjectImplEffectIntf {
public:
    virtual ~CfObjectImplEffectIntf() {}
    virtual void runEffectVirtuals(u32 arg) = 0;
};

class CfObjectImplMove : public CfObjectImpl,
                         private CfObjectImplEffectIntf,
                         public IObjectInfo {
public:
    CfObjectImplMove() : mDriver(0), mActor(0), mLinkEff(0) {}
    virtual ~CfObjectImplMove() {}

    // IActParamEvent overrides (+0x10..+0x28).
    virtual void onBattleEntry(CActParamAnim* src);
    virtual void driveRequest(CActParamAnim* src, const CfMoveParam* param);
    virtual void dispatchRequest(CActParamAnim* src, const CfMoveReqParam* param);
    virtual void driveMoveSounds(CActParamAnim* src, const CfMoveSndParam* param);
    virtual void triggerCamShake(CActParamAnim* src, CfMoveCd460Arg* param);
    virtual void matchIdSetRegion(CActParamAnim* src, u32 region);
    virtual void driveTransition(CActParamAnim* src, u32 kind, u32 arg2, u32 chainId, u32 extra);
    // CfObjectImpl overrides.
    virtual void bindDriver(CfObject* obj);
    virtual void rebindHandler(u32 id);
    virtual void startDispatch();
    virtual void sweepReposition();
    virtual void resetStateDriver();
    virtual void resolveActorRef();
    virtual void syncBattleRoster(u32 id);
    virtual void dispatchStart(const CBattleStateEntry* param);
    virtual void dispatchEvent(const CBattleStateEntry* param);
    virtual void dispatch204(u32 id);
    virtual void gateEventCmd(u32 id);
    virtual void gatePresent(u32 id);
    virtual void initFields();
    virtual void updateState();
    virtual void resetFull();
    virtual void pushEventId();

    virtual void onBattleChange();                  // +0xD4
    virtual void sweepMoveEffects();                // +0xD8
    virtual void noopDC();                          // +0xDC
    virtual void repositionEffect();                // +0xE0
    virtual CCharEffect* getCharEffect() = 0;       // +0xE4
    virtual void runEffectVirtuals(u32 arg);        // +0xE8
    virtual void releaseEffect(CfObjectEff* eff);   // +0xEC (IObjectInfo slot 1)

    // name-guess: non-virtual helpers.
    void syncEffectState(bool enable);
    void presentEffect();
    // name-guess: the driver's attached part model (0 or 1), NULL when absent.
    ::CScnItemModel* getAttachModel(int i) const; // inline, CfObjectImplMove.cpp
    // name-guess: getJointMtx. Inline joint lookup through the actor's model
    // (+0x3f34), caching the joint index in mField20.
    inline ml::CMat34* getJointMtx(const char* name);
    void groundProbeA(const CfMoveContact* contact);
    void groundProbeB(const CfMoveContact* contact);

    cf::CfObjectMove* mDriver;       // 0x14 (bound object's move part, func_800BBC0C)
    cf::CfObjectActor* mActor;              // 0x18 (owning actor, when the driver has one)
    CfObjectEff* mLinkEff;           // 0x1C (attached effect; releaseEffect drops it)
    u32 mField20;                    // 0x20
    f32 mField24;                    // 0x24
    CCharVoice mVoice;               // 0x28
};

class CfObjectImplPc : public CfObjectImplMove {
public:
    enum BattleState {
        PC_BATTLE_STATE_NONE = 0,
        PC_BATTLE_STATE_1 = 1,
        PC_BATTLE_STATE_2 = 2,
        PC_BATTLE_STATE_3 = 3,
        PC_BATTLE_STATE_4 = 4,
        PC_BATTLE_STATE_7 = 7,
        PC_BATTLE_STATE_8 = 8
    };

    CfObjectImplPc() {
        mChainPick.reset();
        mField378 = 0;
        mField37C = 0;
    }
    virtual ~CfObjectImplPc() {}

    // Overrides, in retail definition order (CfObjectImplPc.cpp). The
    // destructor is inline, so initFields is the key function and the vtable
    // is emitted with it.
    virtual void initFields();                       // +0xA0
    virtual void resetFull();                        // +0xAC
    virtual void onBattleChange();                   // +0xD4
    virtual void sweepMoveEffects();                 // +0xD8
    virtual void runEffectVirtuals(u32 arg);         // +0xE8
    virtual void actParamNop0(CActParamAnim* parent, int kind, int index); // +0x0C
    virtual void driveRequest(CActParamAnim* src, const CfMoveParam* param);       // +0x14
    virtual void dispatchRequest(CActParamAnim* src, const CfMoveReqParam* param); // +0x18
    virtual void driveTransition(CActParamAnim* src, u32 kind, u32 arg2, u32 chainId, u32 extra); // +0x28
    virtual void sweepReposition();                  // +0x78
    virtual void resetStateDriver();                 // +0x7C
    virtual void dispatchStart(const CBattleStateEntry* param); // +0x88
    virtual void dispatchEvent(const CBattleStateEntry* param); // +0x8C
    virtual void gatePresent(u32 id);                // +0x98
    virtual void gateEventCmd(u32 id);               // +0x94
    virtual void syncBattleRoster(u32 id);    // +0x84
    virtual void startDispatch();                    // +0x74
    // Defined in CfObjectImplWalker.cpp in retail (its copy sits between
    // Walker's updateState and onBattleChange there).
    virtual CCharEffect* getCharEffect();            // +0xE4

    // New slots (name-guess). In retail nopF4 and nopF0 are defined in
    // CtrlRemote.cpp and setField380 in CtrlPc.cpp (their copies sit mid-TU
    // there); getField380 is inline, its weak copy survives in Walker.
    virtual void nopF0(u32 arg);                     // +0xF0
    virtual void nopF4();                            // +0xF4
    virtual void setField380(u32 value);             // +0xF8
    virtual u32 getField380() { return mField380; }  // +0xFC

    // name-guess: non-virtual helpers.
    void battleStartEffects();
    int battleActorRecount();
    void forwardVf0C(int a, u32 b, int c, u16 d, u8 e);
    // onBattleChange's per-mode arts replay + setup-effect table (inlined there).
    inline void updateModeArts();

    CCharEffectPc mEffect;         // 0x68
    CfChainPickResult mChainPick;  // 0x368 CfCmd_PickChain record (mode / vision pick / target actor)
    IPcEffect* mField378;          // 0x378 (CPcEffect07's +4 interface, set for entry 7)
    u32 mField37C;                 // 0x37C (battle-actor count)
    u32 mField380;                 // 0x380
};

class CfObjectImplWalker : public CfObjectImplPc {
public:
    CfObjectImplWalker() {}

    // Overrides, in retail definition order (CfObjectImplWalker.cpp).
    virtual void initFields();                       // +0xA0
    virtual void updateState();                      // +0xA4
    virtual void onBattleChange();                   // +0xD4
    virtual void sweepMoveEffects();                 // +0xD8
    virtual void noopDC();                           // +0xDC
    virtual void onBattleEntry(CActParamAnim* src);           // +0x10
    virtual void driveTransition(CActParamAnim* src, u32 kind, u32 arg2, u32 chainId, u32 extra); // +0x28
    virtual void sweepReposition();                  // +0x78
    virtual void resetStateDriver();                 // +0x7C
    virtual void dispatchObjectFunc52();             // +0x9C
    // New slots (name-guess), in declaration order.
    virtual void tryStartBattle();                   // +0x100
    virtual void rebindHandler(u32 id);       // +0x70
    virtual void bindBattleObj();                    // +0x104
    virtual void nopF0(u32 arg);                     // +0xF0
    virtual void nopF4();                            // +0xF4
    virtual ~CfObjectImplWalker();

    // name-guess: non-virtual helpers.
    void dispatchBattleSub();
    void toggleTargetSel();
    int stepBattleArts(int battleId, int slot);
    int advanceBattleStep(int a, int b);
    void finishLeave();

    int mField384;  // 0x384 talk id being played (0 = none)
    int mField388;  // 0x388 talk step (BattleArtsStep)
    int mField38C;  // 0x38C bdat row of the running talk
    int mField390;  // 0x390 the reply is the "high" one
    u32 mField394;  // 0x394 object id of the talk partner
    int mField398;  // 0x398 the partner is preset
    u8 mField39C;   // 0x39C
    f32 mField3A0;  // 0x3A0

    enum BattleArtsStep {
        BATTLE_ARTS_STEP_0 = 0,
        BATTLE_ARTS_STEP_1 = 1,
        BATTLE_ARTS_STEP_2 = 2,
        BATTLE_ARTS_STEP_3 = 3,
        BATTLE_ARTS_STEP_4 = 4,
        BATTLE_ARTS_STEP_5 = 5
    };
};

class CfObjectImplNpc : public CfObjectImplMove {
public:
    CfObjectImplNpc() {}
    virtual ~CfObjectImplNpc();

    virtual void startDispatch();           // +0x74
    virtual void initFields();              // +0xA0
    virtual void updateState();             // +0xA4
    virtual void noopA8(const ml::CVec3* vec); // +0xA8
    virtual void resetFull();               // +0xAC
    virtual void pushEventId();             // +0xB0
    virtual void noopDC();                  // +0xDC
    virtual CCharEffect* getCharEffect();   // +0xE4

    CCharEffectNpc mEffect; // 0x68
    s16 mTalkIndex;         // 0x368 (NpcResNames index, -1 when none)
};

class CfObjectImplObj : public CfObjectImplMove {
public:
    CfObjectImplObj() {}
    virtual ~CfObjectImplObj();

    virtual void dispatchRequest(CActParamAnim* src, const CfMoveReqParam* param); // +0x18
    virtual void initFields();                                      // +0xA0
    virtual void pushEventId();                                     // +0xB0
    virtual void onBattleChange();                                  // +0xD4
    virtual CCharEffect* getCharEffect();                           // +0xE4

    void syncSlotState(u32 idx);

    CCharEffectObj mEffect;     // 0x68
    CPartsChange mPartsChange;  // 0x368
};

class CfObjectImplEne : public CfObjectImplMove, private CScheduleChild {
public:
    CfObjectImplEne() : mArrowEffect(0) {}
    virtual ~CfObjectImplEne();

    virtual void driveTransition(CActParamAnim* src, u32 kind, u32 arg2, u32 chainId, u32 extra); // +0x28
    virtual void sweepReposition();                 // +0x78
    virtual void syncBattleRoster(u32 id);   // +0x84
    virtual void initFields();                      // +0xA0
    virtual void updateState();                     // +0xA4
    virtual void resetFull();                       // +0xAC
    virtual void onBattleChange();                  // +0xD4
    virtual CCharEffect* getCharEffect();           // +0xE4
    virtual void runEffectVirtuals(u32 arg);        // +0xE8
    // New primary slots, in declaration order: scanTimelineCount (name-guess)
    // at +0x100, then the direct entry of the CScheduleChild override at
    // +0x104 (its thunk sits in the +0x68 table at +0xFC).
    virtual int scanTimelineCount();                // +0x100
    virtual void OnScheduleDelete(CSchedule* pSchedule); // +0x104

    // name-guess: non-virtual helper shared by updateState and runEffectVirtuals.
    int syncTargetArrow(int flag);

    CCharEffectEne mEffect;   // 0x6C
    CSchedule* mArrowEffect;  // 0x36C (direction-arrow effect, name-guess)
};

// Treasure-box impl (CfObjectImplTbox.cpp). Adds no slots; the destructor is the key
// function, so the vtable is emitted in CfObjectImplTbox.cpp. Member names past
// the base overrides are name-guesses.
class CfObjectImplTbox : public CfObjectImplMove {
public:
    typedef void (CfObjectImplTbox::*StateFn)();

    CfObjectImplTbox() : mState(0) { mField70 = 0; }
    virtual ~CfObjectImplTbox();

    // Overrides in retail definition order.
    virtual void initFields();
    virtual void resetFull();
    virtual void updateState();
    virtual void releaseEffect(CfObjectEff* eff);
    // No effect set: retail's weak copy returns null.
    virtual CCharEffect* getCharEffect() { return 0; }

    void syncChildState(s16 state);
    void tickState0();
    void tickState1();

    // Per-state tick handlers, indexed by mState.
    static StateFn sStateFuncs[2];

    u32 mField68;          // 0x68
    u32 mState;            // 0x6C
    u32 mField70;          // 0x70
    CfObjectEff* mChild;   // 0x74 (attached child effect)
    s16 mChildState;       // 0x78 (last state sent to mChild)
};

} // namespace cf
