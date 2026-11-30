// CVS_THREAD_VISION_BREAK: Voice thread for vision-break status effect.
// Five matched functions: completion callback, voice removal, voice selector,
// factory constructor, and the playback/iteration dispatcher.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_VISION_BREAK.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/util/reslist.hpp"

// TU-local helper declarations (moved from CVS_THREAD_VISION_BREAK.hpp).
// Phantom vtable view over CVoiceHandle so virtual dispatch is emitted as a
// true r12-chained indirect call (`lwz r12,0(rS); lwz r12,0x2BC(r12); ...`),
// matching retail. Never instantiated (only cast + slot call), so no vtable
// is emitted and no method needs a definition. MWCC places declared slot P at
// vtable offset (P+2)*4 (2 implicit leading slots), so declared slot 173
// lands at 0x2BC (is-active check).
#define CVT_PAD4(n)  virtual void v##n##0(); virtual void v##n##1(); virtual void v##n##2(); virtual void v##n##3();
#define CVT_PAD8(n)  CVT_PAD4(n##0) CVT_PAD4(n##1)
#define CVT_PAD16(n) CVT_PAD8(n##0) CVT_PAD8(n##1)
#define CVT_PAD32(n) CVT_PAD16(n##0) CVT_PAD16(n##1)
#define CVT_PAD64(n) CVT_PAD32(n##0) CVT_PAD32(n##1)

struct CVoiceHandleVTable {
    CVT_PAD64(0)   // slots 0-63
    CVT_PAD64(1)   // slots 64-127
    CVT_PAD32(2)   // slots 128-159
    CVT_PAD8(3)    // slots 160-167
    CVT_PAD4(4)    // slots 168-171
    virtual void v172();              // slot 172
    virtual int isVoiceActive();      // slot 173 -> vtable offset 0x2BC
};

#undef CVT_PAD4
#undef CVT_PAD8
#undef CVT_PAD16
#undef CVT_PAD32
#undef CVT_PAD64

// Global object-manager list accessor (C++ linkage; retail mangled name
// getListB28__Fv). Returns a reslist of CfObject pointers.
reslist<cf::CfObject*>* getListB28();

// Voice-ID tables indexed by mtRand(3) (halfword entries).
extern s16 visionBreakLateVoiceIds[4]; // Voice IDs for field_0x24 >= 3 phase
extern s16 visionBreakEarlyVoiceIds[4]; // Voice IDs for field_0x24 < 3 phase

// C-linkage imports from sibling voice TUs (retail-unmangled names).
extern "C" {
    int           RequestVoicePlayback(cf::CCharVoice* voicePtr, int voiceId, int arg);
    void*         MapFx_ResolveOwner(void* r3);
    void          CfObjectMove_releaseVoiceHandle(void* voice);
}
CVoiceHandle* HpVoice_FindBySubState(int arg);

// Standalone vision-break voice request (called by CCharVoiceMan).
int VisBreak_AllocVoiceHandle();

namespace cf {

// us-802aba10
// Factory for CVS_THREAD_VISION_BREAK. The phase must be positive, the
// owner's factory-active flag (bit 1 of 0x3F00) set and its voice idle; the
// priority slot is reserved first, then the object is placement-constructed
// in the voice arena and the first voice-event handler is installed.
CVS_THREAD_VISION_BREAK* CVS_THREAD_VISION_BREAK::create(CVoiceHandle* handle, int param) {
    if (param <= 0) return NULL;
    if ((handle->field_0x3F00 & 2) == 0) return NULL;

    // Is-active check: CVoiceHandle vtable slot at 0x2BC.
    if (((CVoiceHandleVTable*)handle)->isVoiceActive() != 0) return NULL;

    if (CCharVoiceMan_DispatchById(0xF, 1) == NULL) return NULL;

    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_VISION_BREAK));
    if (mem == NULL) return NULL;

    CVS_THREAD_VISION_BREAK* obj = new (mem) CVS_THREAD_VISION_BREAK(handle, param);
    obj->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_VISION_BREAK::dispatchPlayback);
    return obj;
}

// us-802abb34 (VisBreak_DispatchPlayback)
// Playback/iteration dispatcher. Resets the state triple, checks if the
// handle is inactive, iterates the global object list to process active
// voice handles, then selects a voice ID from one of two tables (based on
// field_0x24 threshold) and plays it. Falls back to vtable[2] if play fails.
void CVS_THREAD_VISION_BREAK::dispatchPlayback() {
    CVS_THREAD_VISION_BREAK* self = this;
    // Declared first so MWCC colours the object-list walk into r31/r30,
    // leaving r29 for `self` (retail's allocation).
    reslist<cf::CfObject*>* list;
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_VISION_BREAK::tryRunSlotAction);
    CVoiceHandle* handle = self->field_0x20;

    if (handle == NULL) {
        return;
    }

    // Check if the handle is already active. Phantom-vtable view so the
    // dispatch emits the retail lwz r12 chain (slot 173 = offset 0x2BC).
    if (((CVoiceHandleVTable*)handle)->isVoiceActive() != 0) {
        return;
    }

    // Iterate through the global object list, processing voice handles.
    list = getListB28();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObject* obj = *it;
        // MapFx_ResolveOwner returns a CVoiceHandle*, and the CCharVoice is embedded at +0x3E9C.
        CVoiceHandle* resultHandle = (CVoiceHandle*)MapFx_ResolveOwner(obj);
        if (resultHandle != NULL) {
            CfObjectMove_releaseVoiceHandle(&resultHandle->voice);
        }
    }

    // Select a voice ID from the appropriate phase table based on field_0x24.
    // h declared once ahead of the branch so its web claims a fresh saved
    // register (retail r31) rather than reusing the dead iterator register.
    CVoiceHandle* h;
    CCharVoice* voicePtr;
    int voiceId;
    if (self->field_0x24 >= 3) {
        // Late phase: handle + voice IDs from visionBreakLateVoiceIds.
        h = self->field_0x20;
        voicePtr = (CCharVoice*)h;
        if (self->field_0x20 != NULL) {
            voicePtr = &h->voice;
        }
        voiceId = visionBreakLateVoiceIds[ml::math::mtRand(3)];
        if (TryRequestVoice(self, voicePtr, voiceId) == 0) {
            // Play failed -- fire the advance/process virtual (vtable offset
            // 8 = PlayThreadVoice), not the size-getter blank1 (offset 0x10).
            self->PlayThreadVoice();
        }
    } else {
        // Early phase: handle + voice IDs from visionBreakEarlyVoiceIds.
        h = self->field_0x20;
        voicePtr = (CCharVoice*)h;
        if (self->field_0x20 != NULL) {
            voicePtr = &h->voice;
        }
        voiceId = visionBreakEarlyVoiceIds[ml::math::mtRand(3)];
        if (TryRequestVoice(self, voicePtr, voiceId) == 0) {
            // Play failed -- fire the advance/process virtual (vtable offset
            // 8 = PlayThreadVoice), not the size-getter blank1 (offset 0x10).
            self->PlayThreadVoice();
        }
    }
}


// us-802abc94 (VisBreak_TryRunSlotAction)
// Completion callback: if no active voice is playing, invoke the playback
// virtual (CVS_THREAD::PlayThreadVoice, vtable slot 1).
void CVS_THREAD_VISION_BREAK::tryRunSlotAction() {
    if (IsThreadVoiceActive(this) == 0) {
        PlayThreadVoice();
    }
}



// us-802abcdc (VisBreak_RemoveVoiceSlot)
// Remove a voice from the field_0x20 slot by matching its embedded CCharVoice.
// A CVoiceHandle stores the CCharVoice at offset 0x3E9C, so a non-null handle
// is biased by 0x3E9C before comparing against the incoming voice pointer.
void CVS_THREAD_VISION_BREAK::DetachThreadVoice(CCharVoice* voicePtr) {
    CVS_THREAD_VISION_BREAK* self = this;
    CVS_THREAD::DetachThreadVoice(voicePtr);

    CVoiceHandle* handle = self->field_0x20;
    CCharVoice* biased = (CCharVoice*)handle;
    if (handle != NULL) {
        biased = &handle->voice;
    }
    if (biased == voicePtr) {
        self->field_0x20 = NULL;
    }
}


// us-802abd34
int CVS_THREAD_VISION_BREAK::GetPriority() {
    return 0xF;
}

} // namespace cf

// us-802abd3c (VisBreak_AllocVoiceHandle)
// Standalone voice selector for vision-break. Finds a free voice handle via
// HpVoice_FindBySubState(1), allocates a 0x32-byte buffer, and plays a voice ID chosen
// based on the current game-manager frame count. Always returns 0.
int VisBreak_AllocVoiceHandle() {
    CVoiceHandle* handle = HpVoice_FindBySubState(1);
    if (handle == NULL) {
        return 0;
    }

    // Allocate a 0x32-byte playback buffer.
    if (CCharVoiceMan_DispatchById(0x32, 1) == NULL) {
        return 0;
    }

    // Select a voice ID based on the game-manager frame counter.
    // Retail calls getQueuedFileEventCount() for EACH branch condition (not once).
    // Cast to u32 ensures unsigned compare (cmpli) matches retail.
    int voiceId;
    if ((u32)cf::CfGameManager::getQueuedFileEventCount() < 0x38u) {
        // Early phase: voice IDs 0x65-0x66.
        voiceId = ml::math::mtRand(2) + 0x65;
    } else if ((u32)cf::CfGameManager::getQueuedFileEventCount() < 0x62u) {
        // Mid phase: voice IDs 0x67-0x68.
        voiceId = ml::math::mtRand(2) + 0x67;
    } else {
        // Late phase: voice IDs 0x69-0x6A.
        voiceId = ml::math::mtRand(2) + 0x69;
    }

    // Bias the handle to its embedded CCharVoice.
    cf::CCharVoice* voicePtr = (cf::CCharVoice*)handle;
    if (handle != NULL) {
        voicePtr = &handle->voice;
    }

    RequestVoicePlayback(voicePtr, voiceId, 0x32);
    return 0;
}

// name-guess: late-phase vision-break voice IDs from usage in dispatchPlayback.
s16 visionBreakLateVoiceIds[4] = {
    0x192,
    0x195,
    0x196,
    0,
};

// name-guess: early-phase vision-break voice IDs from usage in dispatchPlayback.
s16 visionBreakEarlyVoiceIds[4] = {
    0x191,
    0x193,
    0x194,
    0,
};
