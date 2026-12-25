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
// Retail ctor: the compiler installs both vtable pointers (primary +0,
// cf::IPcEffect at +4) and value-initializes the three effect entries
// (PcEffectEntry ctor), then the bank byte and both timers are zeroed and the
// singleton is published.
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

// Spawn/attach an effect object into a slot.
// - selector picks the effect id via the 0x700+n table (switch below).
// - negative selectors scan slots 2..0 for the first non-active entry;
//   non-negative selectors address the slot directly (no bounds check).
// The created object is linked to the actor's schedule sub-object, the
// transform holder from the sub-object is stored as the entry's mMat and
// pushed into the object through SetPos/SetRot, then the bank byte is
// recorded in the entry and the global mLastType byte.
// r3 = effect type (selects the 0x700+n id via the switch AND is recorded as
// the entry/global id byte); r4 = slot selector (negative = auto-pick).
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

// Current effect-bank byte: -1 when the global bank is absent or the lookup
// fails, else the bank byte at +0x58 (retail reloads it for the return).
int cf::CPcEffect07::spawnBankByte(void) {
    if (gpPcEffectData == 0)
        return -1;
    if (spawn(gpPcEffectData->mLastType, -1) < 0)
        return -1;
    return gpPcEffectData->mLastType;
}

// Effect-bank byte, zero default: 0 when the global
// bank is absent, else the bank byte at +0x58. Simpler sibling of
// CPcEffect07::spawnBankByte (which returns -1 on lookup failure); CArtsParam treats 0
// as "no bank".
int cf::CPcEffect07::getBankByte() {
    if (gpPcEffectData == 0)
        return CPcEffect07::PC_EFFECT_TYPE_NONE;
    return gpPcEffectData->mLastType;
}

// Slot id lookup: negative index scans slots 2..0 for the first active entry;
// a non-negative index addresses the slot directly. Returns the entry's slot
// ID byte, or -1 when no bank/no active entry.
s32 cf::CPcEffect07::getSlotEffectId(int index) {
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

int cf::CPcEffect07::findActiveEntryId(int index)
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

// Counts how many slots match the given id (or, for index 0, how many slots
// are active - retail walks the pointer backwards with a countdown that never
// terminates by the counter; reproduced verbatim).
u32 cf::CPcEffect07::countSlots(u32 index) {
    CPcEffect07* data = gpPcEffectData;
    if (data == 0) return 0;

    int count = 0;
    if (index != 0) {
        if (data->mEntries[0].mActive == 1 && index == data->mEntries[0].mId) count = 1;
        if (data->mEntries[1].mActive == 1 && index == data->mEntries[1].mId) count++;
        if (data->mEntries[2].mActive == 1 && index == data->mEntries[2].mId) count++;
    } else {
        // Retail's loop steps the index down (i--), so it never ends by the
        // counter; kept as compiled.
        for (int i = 0; i < 3; i--) {
            if (data->mEntries[i].mActive == 1) count++;
        }
    }
    return count;
}

// Spawn an effect into a slot: index < 0 scans slots 2..0 for the first one
// whose active flag is exactly 1; otherwise index addresses the slot directly
// (no bounds check, matching retail). The entry must be active; its object is
// attached to the handle, the active flag becomes 2, and the per-args state
// is stored. When amount <= 0 the object also gets a setSignal poke with
// the sign-folded flag (retail's neg/or/srwi idiom always yields 1).
s32 cf::CPcEffect07::start(u32 handle, s32 index, s32 bankByte, s32 amount) {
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
    e->mSignal = bankByte;
    gpPcEffectData->mStartCooldown = lim;
    if (amount <= 0) {
        // Retail folds the byte into a constant via (-v | v) >> 31 + 1.
        e->mObj->setSignal((s8)((((u32)(-bankByte | bankByte)) >> 31) + 1));
    }
    return e->mId;
}

s32 cf::CPcEffect07::getFirstFreeSlot() {
    CPcEffect07* data = gpPcEffectData;
    if (!data) return -1;
    for (s32 i = 0; i < 3; i++) {
        if (data->mEntries[i].mActive == 0) return i;
    }
    return -1;
}

// Slot-active query: 1 when the global bank exists
// and slot `index`'s active flag (s16 at entry+0x04, read via the +0x14
// scan-record view) equals 1, else 0. CAIAction polls slots 0/1/2 with it.
int cf::CPcEffect07::isSlotActive(int index) {
    CPcEffect07* data = gpPcEffectData;
    if (data == 0)
        return 0;
    return data->mEntries[index].mActive == 1;
}

int cf::CPcEffect07::hasActiveSlot() {
    CPcEffect07* data = gpPcEffectData;
    if (!data) return 0;
    for (int i = 0; i < 3; i++) {
        if (data->mEntries[i].mActive != 0) return 1;
    }
    return 0;
}

int cf::CPcEffect07::countActiveSlots() {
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

// Clear the caller's +0xB0 slot, then scan the 3-entry table at the global
// bank's +0x10 (24-byte stride) for the entry pointing at r4 and wipe it.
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

// Per-frame tick: while the game manager allows updates, every running slot
// (active flag == 2) counts up its aux timer and decrements its duration;
// when the duration hits zero the object gets a setSignal poke with a
// sign-folded constant. Afterwards the two timers at +0x5C/+0x60 are stepped
// down by an sdata2 epsilon and clamped to it.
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
                    // (-v | v) >> 31 + 1 folds any nonzero byte to 1.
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

// Release every active slot: clear the effect object's aux field, set its
// 0x40 flag, then drop the slot (pointer, active flag, aux flag).
// Retail order matters: the global bank is null-checked FIRST (before the
// argument defaulting), then the argument defaults to it.
void cf::CPcEffect07::freeAll(CPcEffect07* data) {
    if (gpPcEffectData == 0)
        return;
    if (data == 0)
        data = gpPcEffectData;
    if (data == 0)
        return;

    // Retail fully unrolls this 3-slot loop.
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

// Release every active slot (same as CPcEffect07::freeAll but only for slots whose
// active flag is exactly 1).
// Retail order matters: the global bank is loaded and null-checked FIRST,
// then the argument defaults to it.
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


// name-guess: CPcEffect07 bank pointer; sole retail .sbss object at 0x80664398,
// assigned by the constructor and cleared by the destructor.
CPcEffect07* gpPcEffectData;
