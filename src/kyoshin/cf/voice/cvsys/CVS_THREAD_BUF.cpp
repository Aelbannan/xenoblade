// cf::CVS_THREAD_BUF: voice thread that plays a short scheduled queue.
// Retail .text order: create, advanceSlot, advanceIndex, DetachThreadVoice,
// BufVxFillSchedDesc, GetPriority. The vtable, RTTI and state PMF constants
// are emitted by the compiler.
// BufVxFillSchedDesc is not decompiled yet.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BUF.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

// TU-local helper declarations (moved from CVS_THREAD_BUF.hpp).
// C-linkage imports (genuine retail C-ABI symbols from sibling voice modules).
extern "C" {
    int    RequestVoicePlayback(cf::CCharVoice* voicePtr, int voiceId, int arg);

    void*  findObjectById__Fi(int id);
}
CVoiceHandle* HpVoice_FindBySubState(int a);

namespace cf {

// us-802a757c
// Factory for CVS_THREAD_BUF: build the voice queue for the two owners; a
// single entry is played directly, otherwise the priority slot is reserved,
// the thread is placement-constructed in the voice arena with the queued
// handles/ids and the first voice-event handler is installed.
CVS_THREAD_BUF* CVS_THREAD_BUF::create(CVoiceHandle* owner1, CVoiceHandle* owner2, void* arg) {
    CVoiceHandle* handles[3];
    int ids[3];
    CVSPlayQueue init;
    init.handleArr = handles;
    init.idArr = ids;
    init.count = 0;
    CVSPlayQueue queue = init;

    int count = BufVxFillSchedDesc(&queue, owner1, owner2, arg);
    if (count <= 0) {
        return NULL;
    }
    if (CCharVoiceMan_DispatchById(0x104, 1) == NULL) {
        return NULL;
    }
    if (count == 1) {
        CVoiceHandle* h = handles[0];
        CCharVoice* vp = (CCharVoice*)h;
        if (h != NULL) {
            vp = &h->voice;
        }
        RequestVoicePlayback(vp, ids[0], 0x104);
        return NULL;
    }

    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_BUF));
    if (mem == NULL) {
        return NULL;
    }

    CVS_THREAD_BUF* self = new (mem) CVS_THREAD_BUF(handles, ids, count);
    self->mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BUF::advanceSlot);
    return self;
}

// us-802a76d8
// Advance the current voice slot: install advanceIndex, then if the current
// slot's voice is idle try to play the slot's recorded voice ID; otherwise
// (no handle / still active / play rejected) restart via the playback virtual.
void CVS_THREAD_BUF::advanceSlot() {
    CVS_THREAD_BUF* self = this;
    mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BUF::advanceIndex);

    CVoiceHandle* handle = self->slotHandles[self->field_0x3c];
    if (handle == NULL) {
        goto restart;
    }
    // If the voice is still strongly active, do not push another line.
    if (((cf::CActorParam*)handle)->CActorParam_isBattleLocked() != 0) {
        goto restart;
    }

    // Voice not active -- try to play the slot's recorded voice ID.
    handle = self->slotHandles[self->field_0x3c];
    CCharVoice* vp = (CCharVoice*)handle;
    if (handle != NULL) {
        vp = &handle->voice;
    }
    if (TryRequestVoice(self, vp, self->slotIds[self->field_0x3c]) == 0) {
        goto restart;
    }
    return;

restart:
    self->PlayThreadVoice();
}

// us-802a7794
// Advance the slot index; when it passes the slot limit, restart the thread,
// otherwise go back to advanceSlot.
void CVS_THREAD_BUF::advanceIndex() {
    CVS_THREAD_BUF* self = this;
    if (IsThreadVoiceActive(self) != 0) {
        return;
    }

    int idx = self->field_0x3c + 1;
    self->field_0x3c = idx;
    if (idx < self->field_0x38) {
        mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BUF::advanceSlot);
    } else {
        self->PlayThreadVoice();
    }
}

// us-802a7814 (BufVxRemoveVoice)
// Detach a voice: run the base detach, then clear each slot whose owner's
// embedded CCharVoice (+0x3E9C, or NULL for an empty slot) is that voice.
void CVS_THREAD_BUF::DetachThreadVoice(CCharVoice* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    CVoiceHandle* h;
    CCharVoice* vp;
    CVS_THREAD_BUF* p = this;
    int i;
    for (i = 0; i < 3; i++) {
        h = p->slotHandles[0];
        vp = (CCharVoice*)h;
        if (h != NULL) {
            vp = &h->voice;
        }
        if (vp == voice) {
            p->slotHandles[0] = NULL;
        }
        // Walk one word per iteration (reproduces retail's cursor register).
        p = (CVS_THREAD_BUF*)((u8*)p + 4);
    }
}

// us-802a78a8: BufVxFillSchedDesc (0x6B4) is not decompiled yet. It is
// left undefined rather than stubbed: a trivial stub would be auto-inlined
// into create() and fold it away.

// us-802a7f5c (BufVxAllocSize)
int CVS_THREAD_BUF::GetPriority() {
    return 0x104;
}

} // namespace cf
