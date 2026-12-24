#pragma once

#include <types.h>
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "monolib/math/CVec3.hpp"

class CActInput;

// Root of the cf::CfObjectImpl family (see CfObjectImpl.hpp). Its own header:
// retail's CfGameManager emits this class's RTTI after IObjectInfo's, and MWCC
// emits them in reverse declaration order, so IObjectInfo is declared later.
namespace cf {

struct CBattleStateEntry;
struct CfObjectSub54;

// name-guess: slot names follow the retail symbols of the bodies that fill
// them in the CfObjectImplMove vtable (+0x2C..+0xB0).
class CfObjectImpl : public IActParamEvent {
public:
    CfObjectImpl() : mObject(0), mFlags(0) {}
    virtual ~CfObjectImpl() {}

    virtual void bindDriver(CfObject* obj) = 0; // +0x2C
    virtual void toggleObjectMask8(u32 mask, bool enable) {
        if (enable) mFlags |= mask;
        else mFlags &= ~mask;
    } // +0x30
    virtual void clearObjectFlags(u32 mask) { mFlags &= ~mask; } // +0x34
    virtual void clearObjectFlags() { mFlags = 0; } // +0x38
    virtual u32 getObjectFlags() { return mFlags; } // +0x3C
    // The weak copy that survives sits after its first caller, in pluginUi.
    virtual bool hasAnyFlags(u32 mask) { return (mFlags & mask) != 0; } // +0x40
    virtual void dispatchObjectFunc19(const ml::CVec3* vec) { mObject->CfObject_setMoveTargetVec(vec); } // +0x44
    virtual ml::CVec3* dispatchObjectFunc23() { return mObject->CfObject_getPosVector(); } // +0x48
    virtual void dispatchObjectFuncC4(float value) { mObject->CfObject_setMoveHeadAngle(value); } // +0x4C
    virtual void dispatchObjectFunc31() { mObject->CfObject_getMoveHeadAngle(); } // +0x50
    virtual CfObjectSub54* getObjectSub54Ptr() { return &mObject->mSubObj54; } // +0x54
    virtual void dispatchObjectFunc58() { mObject->CfObject_getMoveRateScale(); } // +0x58
    virtual void dispatchObjectFunc56() { mObject->CfObject_getHeightDiff(); } // +0x5C
    virtual void dispatchObjectFunc46(CActInput* arg) { mObject->CfObject_setMoveTargetPtr(arg); } // +0x60
    virtual void dispatchObjectFunc48() { mObject->CfObject_getCurrentTarget(); } // +0x64
    // Two overload sets, this one and clearObjectFlags: retail emits their members in declaration
    // order, and all other virtuals of the class in reverse. name-guess
    virtual ml::CMat34* getNodeMatrix(const char* name) { return mObject->CfObject_findNodeMatrix(name); } // +0x68
    virtual ml::CMat34* getNodeMatrix(u32 idx) { return mObject->CfObject_getIndexedNodeMatrix(idx); } // +0x6C
    virtual void rebindHandler(u32 id) = 0; // +0x70
    virtual void startDispatch() = 0; // +0x74
    virtual void sweepReposition() = 0; // +0x78
    virtual void resetStateDriver() = 0; // +0x7C
    virtual void resolveActorRef() = 0; // +0x80
    virtual void syncBattleRoster(u32 id) = 0; // +0x84
    virtual void dispatchStart(const CBattleStateEntry* param) = 0; // +0x88
    virtual void dispatchEvent(const CBattleStateEntry* param) = 0; // +0x8C
    virtual void dispatch204(u32 id) = 0; // +0x90
    virtual void gateEventCmd(u32 id) = 0; // +0x94
    virtual void gatePresent(u32 id) = 0; // +0x98
    virtual void dispatchObjectFunc52() {} // +0x9C
    virtual void initFields() = 0; // +0xA0
    virtual void updateState() = 0; // +0xA4
    virtual void noopA8(const ml::CVec3* vec) = 0; // +0xA8
    virtual void resetFull() = 0; // +0xAC
    virtual void pushEventId() = 0; // +0xB0

    CfObject* mObject; // 0x04
    u32 mFlags;        // 0x08
};

} // namespace cf
