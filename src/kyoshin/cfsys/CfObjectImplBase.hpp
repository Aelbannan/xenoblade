#pragma once

#include <types.h>
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "monolib/math/CVec3.hpp"

class CActInput;

// Root of the CfObjectImpl classes (see CfObjectImpl.hpp). A header of its own, as IObjectInfo has to be declared
// behind it: that gives the order of the RTTI in CfGameManager.cpp.
namespace cf {

struct CBattleStateEntry;

// name-guess: the functions are named after what the overriders do.
class CfObjectImpl : public IActParamEvent {
public:
    // name-guess: the bits of mFlags.
    enum Flag {
        FLAG_HIDE_WHEN_CULLED = 0x100,
        FLAG_ALWAYS_HIDE_WHEN_CULLED = 0x200, // is tested, but nothing sets it
        FLAG_PAD_TURNS_CAMERA = 0x400, // player: the camera button is held
        FLAG_OWN_MOUTH_SCALE = 0x400, // enemies and npcs
        FLAG_NO_CONTROL = 0x800, // the pad does not steer the player
        FLAG_FACE_TARGET = 0x1000, // moves around its target
        FLAG_AIM_SUSPENDED = 0x2000, // the held button took CAM_AIM away
        FLAG_TARGET_CANCELLED = 0x4000, // by a button that is still held
        FLAG_PARTY_TALK = 0x8000, // see CfObjectImplWalker::stepPartyTalk
        FLAG_QUEST_REPORTED = 0x10000, // after a talk
        FLAG_AUTO_TARGET = 0x20000, // something is close in front of the player
        FLAG_CAN_INTERACT = 0x40000, // it is an npc, a treasure box or a point
        FLAG_EXCHANGE_TALK = 0x80000 // see CfObjectImplWalker::stepExchangeTalk
    };

    CfObjectImpl() : mObject(nullptr), mFlags(0) {}
    virtual ~CfObjectImpl() {}

    virtual void setObject(CfObject* obj) = 0; // +0x2C
    virtual void setFlags(u32 mask, bool enable) {
        if (enable) mFlags |= mask;
        else mFlags &= ~mask;
    } // +0x30
    virtual void clearFlags(u32 mask) { mFlags &= ~mask; } // +0x34
    virtual void clearFlags() { mFlags = 0; } // +0x38
    virtual u32 getFlags() { return mFlags; } // +0x3C
    // The weak copy that survives sits after its first caller, in pluginUi.
    virtual bool hasAnyFlags(u32 mask) { return (mFlags & mask) != 0; } // +0x40
    virtual void setPos(const ml::CVec3* vec) { mObject->setPos(vec); } // +0x44
    virtual ml::CVec3* getPosVector() { return mObject->getPosVector(); } // +0x48
    virtual void setRotY(float value) { mObject->setRotY(value); } // +0x4C
    virtual float getRotY() { return mObject->getRotY(); } // +0x50
    virtual ml::CVec3* getMoveDelta() { return &mObject->mMoveDelta; } // +0x54
    virtual f32* getRunSpeed() { return mObject->getRunSpeed(); } // +0x58
    virtual float getHeight() { return mObject->getHeight(); } // +0x5C
    virtual void setController(CActInput* controller) { mObject->setController(controller); } // +0x60
    virtual CActInput* getController() { return mObject->getController(); } // +0x64
    // name-guess: two sets of overloads, this one and clearFlags. Their members are emitted in the order of
    // declaration, all other virtuals of the class in reverse.
    virtual ml::CMat34* getNodeMatrix(const char* name) { return mObject->findNodeMatrix(name); } // +0x68
    virtual ml::CMat34* getNodeMatrix(u32 idx) { return mObject->getNodeMatrix(idx); } // +0x6C
    virtual void changeTarget(u32 id) = 0; // +0x70
    virtual void onModelReady() = 0; // +0x74 the model of the object is set up
    virtual void onJoinBattle() = 0; // +0x78 CBattleManager::registerBattleActor
    virtual void onLeaveBattle() = 0; // +0x7C CBattleManager::unregisterBattleActor
    virtual void findTarget() = 0; // +0x80
    virtual void onTargetChanged(u32 id) = 0; // +0x84
    virtual void onStatusStart(const CBattleStateEntry* entry) = 0; // +0x88
    virtual void onStatusEnd(const CBattleStateEntry* entry) = 0; // +0x8C
    virtual void startStatusEffect(u32 id) = 0; // +0x90
    virtual void stopStatusEffect(u32 id) = 0; // +0x94
    virtual void stopEndedStatusEffect(u32 id) = 0; // +0x98
    virtual void onTalkRequested() {} // +0x9C
    virtual void init() = 0; // +0xA0
    virtual void update() = 0; // +0xA4
    virtual void vfuncA8(const ml::CVec3* vec) = 0; // +0xA8
    virtual void release() = 0; // +0xAC
    virtual void addModelCallback() = 0; // +0xB0

    CfObject* mObject; // 0x04
    u32 mFlags;        // 0x08 Flag
};

} // namespace cf
