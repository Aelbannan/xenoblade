#include <types.h>
#include "kyoshin/cf/object/CfObjectEff.hpp"

#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene scene view
#include <monolib/scn/CScn.hpp>       // CScn::getFrameDelta frame-delta query
#include "kyoshin/realtimeevt/CREvtEffect.hpp"

namespace cf {}
using namespace cf;

// Effect of the character for each element: electric, fire, ice, wind, earth, water.
static const u16 sElementEffectIds[] = {0x64, 0x65, 0x66, 0x6C, 0x6D, 0x6E};
// Point of the model where the element of each slot floats.
static u32 sSlotPointIds[3] = {0xC8, 0xC9, 0xCA};
namespace cf {
CPcEffect07::CPcEffect07(CfObjectActor* actor) : mField08(0), mActor(actor) {
    mLastElement = cf::ELEMENT_NONE;
    mSpawnCooldown = 0.0f;
    mStartCooldown = 0.0f;
    gpPcEffectData = this;
}

// Ends all effects and is no longer the global manager.
CPcEffect07::~CPcEffect07() {
    freeAll(this);
    if (gpPcEffectData == this) {
        gpPcEffectData = nullptr;
    }
}
} // namespace cf

// Calls an element: creates its effect and puts it into a slot, on the character's effect matrix for that slot. A negative
// slot takes the first one of the three that is free; any other is not checked. Returns the slot.
s32 cf::CPcEffect07::spawn(u32 element, s32 slot) {
    if (gpPcEffectData == nullptr)
        return -1;
    if (gpPcEffectData->mSpawnCooldown > 0.0f)
        return -1;

    u32 id = 0;
    switch (element) {
    case cf::ELEMENT_ELECTRIC: id = 0x700; break;
    case cf::ELEMENT_FIRE: id = 0x701; break;
    case cf::ELEMENT_ICE: id = 0x702; break;
    case cf::ELEMENT_WIND: id = 0x703; break;
    case cf::ELEMENT_EARTH: id = 0x704; break;
    case cf::ELEMENT_WATER: id = 0x705; break;
    }

    if (slot < 0) {
        if (gpPcEffectData->mEntries[0].mState != PcEffectEntry::STATE_WAITING)
            slot = 0;
        else if (gpPcEffectData->mEntries[1].mState != PcEffectEntry::STATE_WAITING)
            slot = 1;
        else if (gpPcEffectData->mEntries[2].mState != PcEffectEntry::STATE_WAITING)
            slot = 2;
    }
    if (slot < 0)
        return slot;

    if (gpPcEffectData->mEntries[slot].mState == PcEffectEntry::STATE_WAITING)
        return -1;

    CfObjectEff* obj = gpPcEffectData->createEffect(id, -1, 0, 0);
    obj->mListener = gpPcEffectData;
    obj->setCaster(gpPcEffectData->mActor, nullptr);

    gpPcEffectData->mEntries[slot].mObj = obj;
    gpPcEffectData->mEntries[slot].mMat =
        gpPcEffectData->mActor->getEffectPointMatrix(sSlotPointIds[slot]);
    gpPcEffectData->mEntries[slot].mState = PcEffectEntry::STATE_WAITING;

    ml::CVec3 rot;
    ml::CMat34* mat = gpPcEffectData->mEntries[slot].mMat;
    ml::CVec3 pos = mat->getTranslation();
    obj->setPos(&pos);
    gpPcEffectData->mEntries[slot].mMat->getRotXYZ(rot);
    obj->setRot(&rot);

    gpPcEffectData->mEntries[slot].mElement = element;
    gpPcEffectData->mLastElement = element;
    gpPcEffectData->mSpawnCooldown = 52.0f;
    return slot;
}

// Calls the last element once more. Returns it, -1 when that fails.
int cf::CPcEffect07::spawnLast() {
    if (gpPcEffectData == nullptr)
        return -1;
    if (spawn(gpPcEffectData->mLastElement, -1) < 0)
        return -1;
    return gpPcEffectData->mLastElement;
}

// The element that was called last, ELEMENT_NONE without a manager.
int cf::CPcEffect07::getLastElement() {
    if (gpPcEffectData == nullptr)
        return cf::ELEMENT_NONE;
    return gpPcEffectData->mLastElement;
}

// The element of a slot, waiting or released, -1 when it is empty. A negative slot takes the last filled one.
s32 cf::CPcEffect07::getElement(int slot) {
    if (gpPcEffectData == nullptr)
        return -1;

    if (slot < 0) {
        for (int i = 2; i >= 0; i--) {
            if (gpPcEffectData->mEntries[i].mState != PcEffectEntry::STATE_EMPTY)
                return gpPcEffectData->mEntries[i].mElement;
        }
        return -1;
    }

    if (gpPcEffectData->mEntries[slot].mState != PcEffectEntry::STATE_EMPTY)
        return gpPcEffectData->mEntries[slot].mElement;
    return -1;
}

// The same for a slot whose element is still waiting.
int cf::CPcEffect07::getWaitingElement(int slot)
{
    if (gpPcEffectData == nullptr)
        return -1;

    if (slot < 0)
    {
        for (int i = 2; i >= 0; i--) {
            if (gpPcEffectData->mEntries[i].mState == PcEffectEntry::STATE_WAITING) return gpPcEffectData->mEntries[i].mElement;
        }
        return -1;
    }

    if (gpPcEffectData->mEntries[slot].mState == PcEffectEntry::STATE_WAITING) return gpPcEffectData->mEntries[slot].mElement;
    return -1;
}

// How many of the element are waiting, for ELEMENT_NONE how many are waiting at all.
u32 cf::CPcEffect07::countElement(u32 element) {
    if (gpPcEffectData == nullptr) return 0;

    int count = 0;
    if (element != cf::ELEMENT_NONE) {
        if (gpPcEffectData->mEntries[0].mState == PcEffectEntry::STATE_WAITING && element == gpPcEffectData->mEntries[0].mElement) count = 1;
        if (gpPcEffectData->mEntries[1].mState == PcEffectEntry::STATE_WAITING && element == gpPcEffectData->mEntries[1].mElement) count++;
        if (gpPcEffectData->mEntries[2].mState == PcEffectEntry::STATE_WAITING && element == gpPcEffectData->mEntries[2].mElement) count++;
    } else {
        // A bug of retail: the index runs down, so the loop reads memory before the array and does not end.
        for (int i = 0; i < 3; i--) {
            if (gpPcEffectData->mEntries[i].mState == PcEffectEntry::STATE_WAITING) count++;
        }
    }
    return count;
}

// Lets a waiting element go at the target. A negative slot takes the last one that waits; any other is not checked.
// Returns the element.
s32 cf::CPcEffect07::start(CfObjectModel* target, s32 slot, s32 boosted, s32 delay) {
    CPcEffect07* data = gpPcEffectData;
    if (data == nullptr)
        return 0;
    if (data->mStartCooldown > 0.0f)
        return -1;

    PcEffectEntry* e = nullptr;
    if (slot < 0) {
        for (s32 i = 2; i >= 0; i--) {
            if (data->mEntries[i].mState == PcEffectEntry::STATE_WAITING) {
                e = &data->mEntries[i];
                break;
            }
        }
        if (e == nullptr)
            return 0;
    } else {
        e = &data->mEntries[slot];
    }

    if (e->mState != PcEffectEntry::STATE_WAITING)
        return 0;

    e->mObj->setTargetObject(target);
    e->mState = PcEffectEntry::STATE_RELEASED;
    f32 cooldown = 2.0f;
    e->mDelay = delay;
    e->mIsBoosted = boosted;
    gpPcEffectData->mStartCooldown = cooldown;
    if (delay <= 0) {
        e->mObj->setSignal(boosted != 0 ? 2 : 1);
    }
    return e->mElement;
}

s32 cf::CPcEffect07::findFreeSlot() {
    if (!gpPcEffectData) return -1;
    for (s32 i = 0; i < 3; i++) {
        if (gpPcEffectData->mEntries[i].mState == PcEffectEntry::STATE_EMPTY) return i;
    }
    return -1;
}

bool cf::CPcEffect07::isWaiting(int slot) {
    if (gpPcEffectData == nullptr)
        return false;
    return gpPcEffectData->mEntries[slot].mState == PcEffectEntry::STATE_WAITING;
}

bool cf::CPcEffect07::hasEffect() {
    if (!gpPcEffectData) return false;
    for (int i = 0; i < 3; i++) {
        if (gpPcEffectData->mEntries[i].mState != PcEffectEntry::STATE_EMPTY) return true;
    }
    return false;
}

int cf::CPcEffect07::countWaiting() {
    int result = 0;
    if (gpPcEffectData != nullptr) {
        if (gpPcEffectData->mEntries[0].mState == PcEffectEntry::STATE_WAITING) result = 1;
        if (gpPcEffectData->mEntries[1].mState == PcEffectEntry::STATE_WAITING) result++;
        if (gpPcEffectData->mEntries[2].mState == PcEffectEntry::STATE_WAITING) result++;
    }
    return result;
}

// Creates the effect of a slot; the slots of the elements start at 0x700. Without an effect id it is that of the element,
// with one retail creates effect 0. The interval is that of the steps of its schedule.
CfObjectEff* CPcEffect07::createEffect(s32 slot, s32 effectId, s32 interval, s32) {
    CfObjectEff* result;
    if (effectId >= 0) {
        result = mActor->createEffect(0);
    } else {
        s32 index = slot - 0x700;
        result = mActor->createEffect(sElementEffectIds[index]);
    }
    if (interval > 0 && result != nullptr && result->mSchedule != nullptr) {
        result->mSchedule->setSkip((f32)interval, 1.0f);
    }
    return result;
}

// Forgets an effect that is being deleted.
void CPcEffect07::releaseEffect(CfObjectEff* pEffect) {
    if (gpPcEffectData == nullptr)
        return;
    pEffect->mListener = nullptr;
    CPcEffect07* g = gpPcEffectData;
    for (int i = 0; i < 3; i++) {
        PcEffectEntry* e = &g->mEntries[i];
        if (e->mObj == pEffect) {
            e->mObj = nullptr;
            e->mState = PcEffectEntry::STATE_EMPTY;
            e->mFrames = 0;
            e->mElement = cf::ELEMENT_NONE;
            return;
        }
    }
}

// Gives the released effects their signal when their delay is over, then runs down the two times of the manager.
void CPcEffect07::tick() {
    if (gpPcEffectData == nullptr)
        return;
    if (cf::CfGameManager::isSceneStopped())
        return;

    for (int i = 0; i < 3; i++) {
        PcEffectEntry* e = &mEntries[i];
        if (e->mState == PcEffectEntry::STATE_RELEASED) {
            gpPcEffectData->mEntries[i].mFrames++;
            if ((s32)e->mDelay > 0) {
                --e->mDelay;
                if (e->mDelay == 0) {
                    u8 boosted = e->mIsBoosted;
                    e->mObj->setSignal(boosted != 0 ? 2 : 1);
                }
            }
        }
    }

    f32 left;
    if (mSpawnCooldown > 0.0f) {
        left = mSpawnCooldown - gmScene->getFrameDelta();
        mSpawnCooldown = left;
        if (left < 0.0f)
            mSpawnCooldown = 0.0f;
    }
    if (mStartCooldown > 0.0f) {
        left = mStartCooldown - gmScene->getFrameDelta();
        mStartCooldown = left;
        if (left < 0.0f)
            mStartCooldown = 0.0f;
    }
}

// Moves the waiting elements along with the character.
void CPcEffect07::update() {
    for (int i = 0; i < 3; i++) {
        PcEffectEntry* e = &mEntries[i];
        if (e->mState == PcEffectEntry::STATE_WAITING) {
            ml::CVec3 rot;
            ml::CMat34* mat = mEntries[i].mMat;
            ml::CVec3 pos = mat->getTranslation();
            e->mObj->setPos(&pos);
            mEntries[i].mMat->getRotXYZ(rot);
            e->mObj->setRot(&rot);
        }
    }
}

// Ends the effects of all slots. Without an argument it takes the global manager; that is tested for null first in any
// case.
void cf::CPcEffect07::freeAll(CPcEffect07* data) {
    if (gpPcEffectData == nullptr)
        return;
    if (data == nullptr)
        data = gpPcEffectData;
    if (data == nullptr)
        return;

    for (int i = 0; i < 3; i++) {
        if (data->mEntries[i].mState != PcEffectEntry::STATE_EMPTY) {
            data->mEntries[i].mObj->mListener = nullptr;
            data->mEntries[i].mObj->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
            data->mEntries[i].mObj = nullptr;
            data->mEntries[i].mState = PcEffectEntry::STATE_EMPTY;
            data->mEntries[i].mFrames = 0;
        }
    }
}

// As freeAll, only for the elements that still wait.
void cf::CPcEffect07::dropPending(CPcEffect07* data) {
    if (gpPcEffectData == nullptr)
        return;
    if (data == nullptr)
        data = gpPcEffectData;
    if (data == nullptr)
        return;
    for (s16 i = 0; i < 3; i++) {
        if (data->mEntries[i].mState == PcEffectEntry::STATE_WAITING) {
            data->mEntries[i].mObj->mListener = nullptr;
            data->mEntries[i].mObj->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
            data->mEntries[i].mObj = nullptr;
            data->mEntries[i].mState = PcEffectEntry::STATE_EMPTY;
            data->mEntries[i].mFrames = 0;
        }
    }
}


// name-guess
CPcEffect07* gpPcEffectData;
