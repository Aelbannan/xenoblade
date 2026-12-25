#pragma once

#include <types.h>
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "monolib/math/CVec3.hpp"

class CActInput;

// Root of the drivers of an object (see CfObjectImpl.hpp). A header of its own, as IObjectInfo has to be declared
// behind it: that gives the order of the RTTI in CfGameManager.cpp.
namespace cf {

struct CBattleStateEntry;

// name-guess: the functions are named after those that override them in CfObjectImplMove.
class CfObjectImpl : public IActParamEvent {
public:
    CfObjectImpl() : mObject(0), mFlags(0) {}
    virtual ~CfObjectImpl() {}

    virtual void bindDriver(CfObject* obj) = 0; // +0x2C
    virtual void setObjectFlags(u32 mask, bool enable) {
        if (enable) mFlags |= mask;
        else mFlags &= ~mask;
    } // +0x30
    virtual void clearObjectFlags(u32 mask) { mFlags &= ~mask; } // +0x34
    virtual void clearObjectFlags() { mFlags = 0; } // +0x38
    virtual u32 getObjectFlags() { return mFlags; } // +0x3C
    // The weak copy that survives sits after its first caller, in pluginUi.
    virtual bool hasAnyFlags(u32 mask) { return (mFlags & mask) != 0; } // +0x40
    virtual void setPos(const ml::CVec3* vec) { mObject->setPos(vec); } // +0x44
    virtual ml::CVec3* getPosVector() { return mObject->getPosVector(); } // +0x48
    virtual void setRotY(float value) { mObject->setRotY(value); } // +0x4C
    virtual void getRotY() { mObject->getRotY(); } // +0x50
    virtual ml::CVec3* getMoveDelta() { return &mObject->mMoveDelta; } // +0x54
    virtual void getRunSpeed() { mObject->getRunSpeed(); } // +0x58
    virtual void getHeight() { mObject->getHeight(); } // +0x5C
    virtual void setController(CActInput* controller) { mObject->setController(controller); } // +0x60
    virtual void getController() { mObject->getController(); } // +0x64
    // name-guess: two sets of overloads, this one and clearObjectFlags. Their members are emitted in the order of
    // declaration, all other virtuals of the class in reverse.
    virtual ml::CMat34* getNodeMatrix(const char* name) { return mObject->findNodeMatrix(name); } // +0x68
    virtual ml::CMat34* getNodeMatrix(u32 idx) { return mObject->getNodeMatrix(idx); } // +0x6C
    virtual void changeTarget(u32 id) = 0; // +0x70
    virtual void startDispatch() = 0; // +0x74
    virtual void sweepReposition() = 0; // +0x78
    virtual void resetStateDriver() = 0; // +0x7C
    virtual void findTarget() = 0; // +0x80
    virtual void syncBattleRoster(u32 id) = 0; // +0x84
    virtual void dispatchStart(const CBattleStateEntry* entry) = 0; // +0x88
    virtual void dispatchEvent(const CBattleStateEntry* entry) = 0; // +0x8C
    virtual void startStatusEffect(u32 id) = 0; // +0x90
    virtual void stopStatusEffect(u32 id) = 0; // +0x94
    virtual void stopEndedStatusEffect(u32 id) = 0; // +0x98
    virtual void onTalkRequested() {} // +0x9C
    virtual void initFields() = 0; // +0xA0
    virtual void updateState() = 0; // +0xA4
    virtual void noopA8(const ml::CVec3* vec) = 0; // +0xA8
    virtual void resetFull() = 0; // +0xAC
    virtual void addModelCallback() = 0; // +0xB0

    CfObject* mObject; // 0x04
    u32 mFlags;        // 0x08
};

} // namespace cf
