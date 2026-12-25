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

// Resource id per effect type, indexed by (effect id - 0x700).
static const u16 sEffectResIds[] = {0x64, 0x65, 0x66, 0x6C, 0x6D, 0x6E};
// Position-sample id of each entry's transform, indexed by slot.
static u32 sSlotSampleIds[3] = {0xC8, 0xC9, 0xCA};
namespace cf {
CPcEffect07::CPcEffect07(CfObjectActor* actor) : mField08(0), mActor(actor) {
    mLastType = CPcEffect07::PC_EFFECT_TYPE_NONE;
    mSpawnCooldown = 0.0f;
    mStartCooldown = 0.0f;
    gpPcEffectData = this;
}

// Release every slot, then clear the singleton when it points at this.
CPcEffect07::~CPcEffect07() {
    freeAll(this);
    if (gpPcEffectData == this) {
        gpPcEffectData = 0;
    }
}
} // namespace cf

// Creates the effect of the type and puts it into a slot, on the character's effect matrix for that slot. A negative
// slot takes the first one of the three that is free; any other is not checked. Returns the slot.
s32 cf::CPcEffect07::spawn(u32 type, s32 slot) {
    CPcEffect07* data = gpPcEffectData;
    if (data == 0)
        return -1;
    if (data->mSpawnCooldown > 0.0f)
        return -1;

    // Effect id lookup: type -> 0x700 + n.
    u32 id = 0;
    switch (type) {
    case CPcEffect07::PC_EFFECT_TYPE_6: id = 0x700; break;
    case CPcEffect07::PC_EFFECT_TYPE_4: id = 0x701; break;
    case CPcEffect07::PC_EFFECT_TYPE_7: id = 0x702; break;
    case CPcEffect07::PC_EFFECT_TYPE_8: id = 0x703; break;
    case CPcEffect07::PC_EFFECT_TYPE_9: id = 0x704; break;
    case CPcEffect07::PC_EFFECT_TYPE_5: id = 0x705; break;
    }

    // Slot selection: negative selector scans for the first non-active slot.
    if (slot < 0) {
        if (data->mEntries[0].mActive != 1)
            slot = 0;
        else if (data->mEntries[1].mActive != 1)
            slot = 1;
        else if (data->mEntries[2].mActive != 1)
            slot = 2;
    }
    if (slot < 0)
        return slot;

    // Target entry must be free.
    if (data->mEntries[slot].mActive == 1)
        return -1;

    // Create the effect object through the bank's own factory virtual.
    CfObjectEff* obj = data->createEffect(id, -1, 0, 0);
    // Stash the bank as the effect's owner; the C-style cast performs the
    // (zero) conversion to the private IObjectInfo base.
    obj->mListener = (IObjectInfo*)gpPcEffectData;
    obj->setCaster(gpPcEffectData->mActor, NULL);

    // Store the object into the entry, then point the entry's transform at
    // the actor's sample matrix for this slot.
    gpPcEffectData->mEntries[slot].mObj = obj;
    gpPcEffectData->mEntries[slot].mMat =
        gpPcEffectData->mActor->getEffectPointMatrix(sSlotSampleIds[slot]);
    gpPcEffectData->mEntries[slot].mActive = 1;

    // Push the transform's translation and rotation into the object.
    ml::CVec3 rot;
    ml::CMat34* mat = gpPcEffectData->mEntries[slot].mMat;
    f32 z = mat->m[2][3];
    f32 y = mat->m[1][3];
    f32 x = mat->m[0][3];
    ml::CVec3 pos(x, y, z);
    obj->setPos(&pos);
    gpPcEffectData->mEntries[slot].mMat->getRotXYZ(rot);
    obj->setRot(&rot);

    // Record the type byte in the entry and globally, reset the cooldown.
    gpPcEffectData->mEntries[slot].mId = type;
    gpPcEffectData->mLastType = type;
    gpPcEffectData->mSpawnCooldown = 52.0f;
    return slot;
}

// Fills a free slot with the current type once more. Returns the type, -1 when that fails.
int cf::CPcEffect07::spawnLast() {
    if (gpPcEffectData == 0)
        return -1;
    if (spawn(gpPcEffectData->mLastType, -1) < 0)
        return -1;
    return gpPcEffectData->mLastType;
}

// The current type, PC_EFFECT_TYPE_NONE without a manager.
int cf::CPcEffect07::getLastType() {
    if (gpPcEffectData == 0)
        return CPcEffect07::PC_EFFECT_TYPE_NONE;
    return gpPcEffectData->mLastType;
}

// Slot id lookup: negative index scans slots 2..0 for the first active entry;
// a non-negative index addresses the slot directly. Returns the entry's slot
// ID byte, or -1 when no bank/no active entry.
s32 cf::CPcEffect07::getType(int index) {
    CPcEffect07* data = gpPcEffectData;
    if (data == 0)
        return -1;

    if (index < 0) {
        int slot;
        for (slot = 2; slot >= 0; slot--) {
            if (data->mEntries[slot].mActive != 0)
                return data->mEntries[slot].mId;
        }
        return -1;
    }

    if (data->mEntries[index].mActive != 0)
        return data->mEntries[index].mId;
    return -1;
}

int cf::CPcEffect07::getWaitingType(int index)
{
    CPcEffect07* data = gpPcEffectData;
    if (data == 0)
        return -1;

    if (index < 0)
    {
        int slot;
        for (slot = 2; slot >= 0; slot--) {
            if (data->mEntries[slot].mActive == 1) return data->mEntries[slot].mId;
        }
        return -1;
    }

    if (data->mEntries[index].mActive == 1) return data->mEntries[index].mId;
    return -1;
}

// Number of filled slots with the type, for 0 the number of all filled slots.
u32 cf::CPcEffect07::countWaitingOf(u32 type) {
    CPcEffect07* data = gpPcEffectData;
    if (data == 0) return 0;

    int count = 0;
    if (type != 0) {
        if (data->mEntries[0].mActive == 1 && type == data->mEntries[0].mId) count = 1;
        if (data->mEntries[1].mActive == 1 && type == data->mEntries[1].mId) count++;
        if (data->mEntries[2].mActive == 1 && type == data->mEntries[2].mId) count++;
    } else {
        // A bug of retail: the index runs down, so the loop reads memory before the array and does not end.
        for (int i = 0; i < 3; i--) {
            if (data->mEntries[i].mActive == 1) count++;
        }
    }
    return count;
}

// Starts the effect of a slot that CPcEffect07::spawn filled, on the object `handle`. A negative index takes the last such
// slot; any other is not checked. Returns its type.
s32 cf::CPcEffect07::start(u32 handle, s32 index, s32 signal, s32 amount) {
    CPcEffect07* data = gpPcEffectData;
    if (data == 0)
        return 0;
    if (data->mStartCooldown > 0.0f)
        return -1;

    PcEffectEntry* e = NULL;
    if (index < 0) {
        // Backward scan over slots 2..0 for the first active entry.
        s32 slot;
        for (slot = 2; slot >= 0; slot--) {
            if (data->mEntries[slot].mActive == 1) {
                e = &data->mEntries[slot];
                break;
            }
        }
        if (e == NULL)
            return 0;
    } else {
        e = &data->mEntries[index];
    }

    if (e->mActive != 1)
        return 0;

    e->mObj->setTargetObject((cf::CfObjectModel*)handle);
    e->mActive = 2;
    f32 lim = 2.0f;
    e->mFramesLeft = amount;
    e->mSignal = signal;
    gpPcEffectData->mStartCooldown = lim;
    if (amount <= 0) {
        // Signal 2 for any value but 0, else 1.
        e->mObj->setSignal((s8)((((u32)(-signal | signal)) >> 31) + 1));
    }
    return e->mId;
}

s32 cf::CPcEffect07::findFreeSlot() {
    CPcEffect07* data = gpPcEffectData;
    if (!data) return -1;
    for (s32 i = 0; i < 3; i++) {
        if (data->mEntries[i].mActive == 0) return i;
    }
    return -1;
}

// Whether the slot is filled and not started yet.
int cf::CPcEffect07::isWaiting(int index) {
    CPcEffect07* data = gpPcEffectData;
    if (data == 0)
        return 0;
    return data->mEntries[index].mActive == 1;
}

int cf::CPcEffect07::hasEffect() {
    CPcEffect07* data = gpPcEffectData;
    if (!data) return 0;
    for (int i = 0; i < 3; i++) {
        if (data->mEntries[i].mActive != 0) return 1;
    }
    return 0;
}

int cf::CPcEffect07::countWaiting() {
    CPcEffect07* data = gpPcEffectData;
    int result = 0;
    if (data != 0) {
        if (data->mEntries[0].mActive == 1) result = 1;
        if (data->mEntries[1].mActive == 1) result++;
        if (data->mEntries[2].mActive == 1) result++;
    }
    return result;
}

// Fetch the schedule holder for a slot: id 0 for the non-negative selector,
// or the id looked up in the wstring table for negative selectors. When a
// positive amount is given and a schedule is attached, drive its fixed
// timestep via setSkip.
CfObjectEff* CPcEffect07::createEffect(s32 id, s32 sel, s32 amount, s32) {
    CfObjectEff* result;
    if (sel >= 0) {
        result = mActor->createEffect(0);
    } else {
        // Negative selectors index the wstring table of slot ids (id - 0x700).
        s32 tblIdx = id - 0x700;
        result = mActor->createEffect(sEffectResIds[tblIdx]);
    }
    if (amount > 0 && result != NULL && result->mSchedule != NULL) {
        result->mSchedule->setSkip((f32)amount, 1.0f);
    }
    return result;
}

// Forgets an effect that is being deleted.
void CPcEffect07::releaseEffect(CfObjectEff* pEffect) {
    if (gpPcEffectData == 0)
        return;
    pEffect->mListener = 0;
    CPcEffect07* g = gpPcEffectData;
    for (int i = 0; i < 3; i++) {
        PcEffectEntry* e = &g->mEntries[i];
        if (e->mObj == pEffect) {
            e->mObj = NULL;
            e->mActive = 0;
            e->mFrames = 0;
            e->mId = CPcEffect07::PC_EFFECT_TYPE_NONE;
            return;
        }
    }
}

// Runs the times of the started effects down and ends those that are over, then the two timers of the manager.
void CPcEffect07::tick() {
    if (gpPcEffectData == NULL)
        return;
    if (cf::CfGameManager::isSceneLoading())
        return;

    for (int i = 0; i < 3; i++) {
        PcEffectEntry* e = &mEntries[i];
        if (e->mActive == 2) {
            // Aux timer lives in the same-strided record of the global bank
            // (aliases this entry's mFrames).
            gpPcEffectData->mEntries[i].mFrames++;
            if ((s32)e->mFramesLeft > 0) {
                --e->mFramesLeft;
                if (e->mFramesLeft == 0) {
                    u8 flag = e->mSignal;
                    // Signal 2 for any value but 0, else 1.
                    e->mObj->setSignal((s8)(((((u32)(-(s32)(int)flag) | (u32)flag) >> 31) + 1)));
                }
            }
        }
    }

    // Step each timer down by the scene's frame delta and clamp to epsilon.
    f32 nv;
    if (mSpawnCooldown > 0.0f) {
        nv = mSpawnCooldown - gmScene->getFrameDelta();
        mSpawnCooldown = nv;
        if (nv < 0.0f)
            mSpawnCooldown = 0.0f;
    }
    if (mStartCooldown > 0.0f) {
        nv = mStartCooldown - gmScene->getFrameDelta();
        mStartCooldown = nv;
        if (nv < 0.0f)
            mStartCooldown = 0.0f;
    }
}

// Per-frame update: for each active slot, push the transform's translation and
// rotation into the effect object through its SetPos/SetRot virtuals.
void CPcEffect07::update() {
    for (int i = 0; i < 3; i++) {
        PcEffectEntry* e = &mEntries[i];
        if (e->mActive == 1) {
            ml::CVec3 rot;
            ml::CMat34* mat = mEntries[i].mMat;
            f32 z = mat->m[2][3];
            f32 y = mat->m[1][3];
            f32 x = mat->m[0][3];
            ml::CVec3 pos(x, y, z);
            e->mObj->setPos(&pos);
            mEntries[i].mMat->getRotXYZ(rot);
            e->mObj->setRot(&rot);
        }
    }
}

// Ends the effects of all slots. Without an argument it takes the global manager; that is tested for null first in any
// case.
void cf::CPcEffect07::freeAll(CPcEffect07* data) {
    if (gpPcEffectData == 0)
        return;
    if (data == 0)
        data = gpPcEffectData;
    if (data == 0)
        return;

    for (int i = 0; i < 3; i++) {
        if (data->mEntries[i].mActive != 0) {
            data->mEntries[i].mObj->mListener = 0;
            data->mEntries[i].mObj->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
            data->mEntries[i].mObj = NULL;
            data->mEntries[i].mActive = 0;
            data->mEntries[i].mFrames = 0;
        }
    }
}

// As CPcEffect07::freeAll, only for slots that are not started yet.
void cf::CPcEffect07::dropPending(CPcEffect07* data) {
    CPcEffect07* bank = gpPcEffectData;
    if (bank == 0)
        return;
    if (data == 0)
        data = bank;
    if (data == 0)
        return;
    for (s16 i = 0; i < 3; i++) {
        if (data->mEntries[i].mActive == 1) {
            data->mEntries[i].mObj->mListener = 0;
            data->mEntries[i].mObj->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
            data->mEntries[i].mObj = NULL;
            data->mEntries[i].mActive = 0;
            data->mEntries[i].mFrames = 0;
        }
    }
}


// name-guess
CPcEffect07* gpPcEffectData;
