#pragma once

#include <types.h>
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/CCharEffect.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "monolib/core/CSchedule.hpp"
#include "monolib/math/CVec3.hpp"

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
// - IObjectInfo's slot 1 (overridden by Move's clearLinkIfMatch thunk at
//   +0xD0) is not declared in IObjectInfo yet; Move declares its primary-table
//   stand-in so the later slots keep their retail offsets.

namespace cf {

class CfObject;
struct CfObjectSub54;

// name-guess: slot names follow the retail symbols of the bodies that fill
// them in the CfObjectImplMove vtable (+0x2C..+0xB0).
class CfObjectImpl : public IActParamEvent {
public:
    CfObjectImpl() : mObject(0), mFlags(0) {}
    virtual ~CfObjectImpl() {}

    virtual void bindDriver();                  // +0x2C
    virtual void toggleObjectMask8(u32 mask, bool enable); // +0x30
    virtual void clearObjectMask8(u32 mask);    // +0x34
    virtual void clearObjectFlagsAll();         // +0x38
    virtual u32 getObjectFlags();               // +0x3C
    virtual bool hasAnyFlags();                 // +0x40
    virtual void dispatchObjectFunc19(const ml::CVec3* vec); // +0x44
    virtual void dispatchObjectFunc23();        // +0x48
    virtual void dispatchObjectFuncC4(float value); // +0x4C
    virtual void dispatchObjectFunc31();        // +0x50
    virtual CfObjectSub54* getObjectSub54Ptr(); // +0x54
    virtual void dispatchObjectFunc58();        // +0x58
    virtual void dispatchObjectFunc56();        // +0x5C
    virtual void dispatchObjectFunc46(void* arg); // +0x60
    virtual void dispatchObjectFunc48();        // +0x64
    virtual void* dispatchObjectFunc52b(const char* name); // +0x68
    virtual void dispatchObjectFunc53(u32 arg); // +0x6C
    virtual void rebindHandler(void* handler);  // +0x70
    virtual void startDispatch();               // +0x74
    virtual void sweepReposition();             // +0x78
    virtual void resetStateDriver();            // +0x7C
    virtual void resolveActorRef();             // +0x80
    virtual void syncBattleRoster();            // +0x84
    virtual void dispatchStart();               // +0x88
    virtual void dispatchEvent();               // +0x8C
    virtual void dispatch204();                 // +0x90
    virtual void gateEventCmd();                // +0x94
    virtual void gatePresent(u32 arg);          // +0x98
    virtual void dispatchObjectFunc52();        // +0x9C
    virtual void initFields();                  // +0xA0
    virtual void updateState();                 // +0xA4
    virtual void noopA8();                      // +0xA8
    virtual void resetFull();                   // +0xAC
    virtual void pushEventId();                 // +0xB0

    CfObject* mObject; // 0x04
    u32 mFlags;        // 0x08
};

// name-guess (private base: no RTTI name recorded). Slot 1 is overridden by
// CfObjectImplMove::runEffectVirtuals (retail thunk ObjImplEffectThunkC).
class __declspec(novtable) CfObjectImplEffectIntf {
public:
    virtual ~CfObjectImplEffectIntf() {}
    virtual void runEffectVirtuals() = 0;
};

class CfObjectImplMove : public CfObjectImpl,
                         private CfObjectImplEffectIntf,
                         public IObjectInfo {
public:
    CfObjectImplMove() : mField14(0), mField18(0), mField1C(0) {}
    virtual ~CfObjectImplMove() {}

    // Stand-in for the IObjectInfo slot-1 entry at +0xD0 (see header note).
    virtual void objectInfoSlot1();                 // +0xD0
    virtual void onBattleChange();                  // +0xD4
    virtual void sweepMoveEffects();                // +0xD8
    virtual void noopDC();                          // +0xDC
    virtual void repositionEffect();                // +0xE0
    virtual CCharEffect* getCharEffect() = 0;       // +0xE4
    virtual void runEffectVirtuals();               // +0xE8
    virtual void clearLinkIfMatch(void* link);      // +0xEC

    u32 mField14;      // 0x14
    u32 mField18;      // 0x18
    u32 mField1C;      // 0x1C
    u32 mField20;      // 0x20
    u32 mField24;      // 0x24
    CCharVoice mVoice; // 0x28
};

class CfObjectImplPc : public CfObjectImplMove {
public:
    CfObjectImplPc() : mField36C(0), mField370(0), mField374(0) {
        mField368 = 0;
        mField378 = 0;
        mField37C = 0;
    }
    virtual ~CfObjectImplPc() {}

    virtual CCharEffect* getCharEffect();
    virtual void nopF0();                   // +0xF0
    virtual void nopF4();                   // +0xF4
    virtual void setField380(u32 value);    // +0xF8
    virtual u32 getField380();              // +0xFC

    CCharEffectPc mEffect; // 0x68
    u32 mField368;         // 0x368
    u32 mField36C;         // 0x36C
    u32 mField370;         // 0x370
    u32 mField374;         // 0x374
    u32 mField378;         // 0x378
    u32 mField37C;         // 0x37C
    u32 mField380;         // 0x380
};

class CfObjectImplWalker : public CfObjectImplPc {
public:
    CfObjectImplWalker() {}
    virtual ~CfObjectImplWalker();

    virtual void tryStartBattle();          // +0x100
    virtual void bindBattleObj();           // +0x104

    u8 mWalkerData[0x20]; // 0x384..0x3A4
};

class CfObjectImplNpc : public CfObjectImplMove {
public:
    CfObjectImplNpc() {}
    virtual ~CfObjectImplNpc();

    virtual CCharEffect* getCharEffect();

    CCharEffectNpc mEffect; // 0x68
    u32 mField368;          // 0x368
};

class CfObjectImplObj : public CfObjectImplMove {
public:
    CfObjectImplObj() {}
    virtual ~CfObjectImplObj();

    virtual CCharEffect* getCharEffect();

    CCharEffectObj mEffect;     // 0x68
    CPartsChange mPartsChange;  // 0x368
};

class CfObjectImplEne : public CfObjectImplMove, private CScheduleChild {
public:
    CfObjectImplEne() : mField36C(0) {}
    virtual ~CfObjectImplEne();

    virtual CCharEffect* getCharEffect();
    // CScheduleChild override; its primary entry is +0x100 (retail body
    // MoveImplEne_ScanTimelineCount, thunk at +0xFC).
    virtual void OnScheduleDelete(CSchedule* pSchedule);
    virtual void matchTokenRelease();       // +0x104

    CCharEffectEne mEffect; // 0x6C
    u32 mField36C;          // 0x36C
};

class CfObjectImplTbox : public CfObjectImplMove {
public:
    CfObjectImplTbox() : mField6C(0) { mField70 = 0; }
    virtual ~CfObjectImplTbox();

    virtual CCharEffect* getCharEffect();

    u32 mField68; // 0x68
    u32 mField6C; // 0x6C
    u32 mField70; // 0x70
    u32 mField74; // 0x74
    u32 mField78; // 0x78
};

} // namespace cf
