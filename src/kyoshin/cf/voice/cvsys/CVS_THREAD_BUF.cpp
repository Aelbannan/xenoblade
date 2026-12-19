// cf::CVS_THREAD_BUF: voice thread that plays a short scheduled queue.
// Retail .text order: create, advanceSlot, advanceIndex, DetachThreadVoice,
// BufVxFillSchedDesc, GetPriority. The vtable, RTTI and state PMF constants
// are emitted by the compiler.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BUF.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "monolib/math/Random.hpp"

// TU-local helper declarations (moved from CVS_THREAD_BUF.hpp).
// C-linkage imports (genuine retail C-ABI symbols from sibling voice modules).
extern "C" {
    int    RequestVoicePlayback(cf::CfObjectMove* voicePtr, int voiceId, int arg);

    void*  findObjectById__Fi(int id);
}
cf::CfObjectActor* HpVoice_FindBySubState(int a);

static bool pushQueueEntry(CVSPlayQueue* queue, cf::CfObjectActor* handle, int voiceId) {
    if (handle == NULL) {
        return false;
    }
    if (queue->count >= 3) {
        return false;
    }
    queue->handleArr[queue->count] = handle;
    queue->idArr[queue->count] = voiceId;
    queue->count++;
    return true;
}

static bool hasNoState2Actor(cf::CActorParam_UnkStruct1* move) {
    if (move == NULL) {
        return false;
    }
    for (int i = -1; i < 16; i++) {
        u32 id = (i < 0) ? move->unk4 : move->unk8[i];
        if (id != 0) {
            cf::CfObjectActor* actor =
                MapFx_ResolveOwner(findObjectById__Fi((int)id));
            if (actor != NULL && (actor->unk64 & 2) != 0 &&
                HpVoice_MapSubState(actor) == 2) {
                return false;
            }
        }
    }
    return true;
}

namespace cf {

// us-802a757c
// Factory for CVS_THREAD_BUF: build the voice queue for the two owners; a
// single entry is played directly, otherwise the priority slot is reserved,
// the thread is placement-constructed in the voice arena with the queued
// handles/ids and the first voice-event handler is installed.
CVS_THREAD_BUF* CVS_THREAD_BUF::create(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2, void* arg) {
    cf::CfObjectActor* handles[3];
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
        cf::CfObjectActor* h = handles[0];
        cf::CfObjectMove* vp = h;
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

    cf::CfObjectActor* handle = self->slotHandles[self->currentSlotIndex];
    if (handle == NULL) {
        goto restart;
    }
    // If the voice is still strongly active, do not push another line.
    if (handle->CActorParam_isBattleLocked() != 0) {
        goto restart;
    }

    // Voice not active -- try to play the slot's recorded voice ID.
    handle = self->slotHandles[self->currentSlotIndex];
    cf::CfObjectMove* vp = handle;
    if (TryRequestVoice(self, vp, self->slotIds[self->currentSlotIndex]) == 0) {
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

    int idx = self->currentSlotIndex + 1;
    self->currentSlotIndex = idx;
    if (idx < self->voiceCount) {
        mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BUF::advanceSlot);
    } else {
        self->PlayThreadVoice();
    }
}

// us-802a7814 (BufVxRemoveVoice)
// Detach a voice: run the base detach, then clear each slot whose owner's
// embedded CCharVoice (+0x3E9C, or NULL for an empty slot) is that voice.
void CVS_THREAD_BUF::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    cf::CfObjectActor* h;
    cf::CfObjectMove* vp;
    CVS_THREAD_BUF* p = this;
    int i;
    for (i = 0; i < 3; i++) {
        h = p->slotHandles[0];
        vp = h;
        if (vp == voice) {
            p->slotHandles[0] = NULL;
        }
        // Walk one word per iteration (reproduces retail's cursor register).
        p = (CVS_THREAD_BUF*)((u8*)p + 4);
    }
}

} // namespace cf

// us-802a78a8
// Build the short scheduled voice queue from the two owner actors and the
// battle-move record: gate on both owners being active, map their sub-states
// to voice-iterator values, and append up to three (handle, voice-id) pairs.
int BufVxFillSchedDesc(CVSPlayQueue* queue, cf::CfObjectActor* owner1, cf::CfObjectActor* owner2,
                       UNKTYPE* arg) {
    if ((owner1->unk64 & 2) == 0) {
        return 0;
    }
    if (owner2 == NULL || (owner2->unk64 & 2) == 0) {
        return 0;
    }
    if (owner1->CActorParam_isBattleLocked() != 0) {
        return 0;
    }
    if (owner1 == owner2) {
        return 0;
    }

    int s2 = HpVoice_MapSubState(owner2);
    int s1 = HpVoice_MapSubState(owner1);

    if (s2 == 5 && s1 == 2) {
        if (ml::math::mtRand(100) < 25) {
            if (pushQueueEntry(queue, owner1, 0x8ff)) {
                if (ml::math::mtRand(100) < 50) {
                    pushQueueEntry(queue, owner2, 0x8fd);
                }
            }
        }
    }

    if (s2 == 1 && s1 == 2) {
        if (ml::math::mtRand(100) < 25) {
            pushQueueEntry(queue, owner1, 0x900);
        }
    }

    if (s2 == 4 && s1 == 2) {
        if (ml::math::mtRand(100) < 25) {
            if (pushQueueEntry(queue, owner1, 0x902)) {
                if (ml::math::mtRand(100) < 50) {
                    pushQueueEntry(queue, owner2, 0x8fd);
                }
            }
        }
    }

    if (s2 == 1 && s1 == 3) {
        if (ml::math::mtRand(100) < 25) {
            pushQueueEntry(queue, owner1, 0x900);
        }
    }

    if (s2 == 4 && s1 == 3) {
        if (ml::math::mtRand(100) < 25) {
            pushQueueEntry(queue, owner1, 0x902);
        }
    }

    if (queue->count < 1) {
        pushQueueEntry(queue, owner1, ml::math::mtRand(2) + 0x579);
    }

    if (s2 != 1 && s1 == 3) {
        if (ml::math::mtRand(100) < 25) {
            cf::CfObjectActor* h = HpVoice_FindBySubState(1);
            pushQueueEntry(queue, h, 0x903);
        }
    }

    if (s2 == 1 && s1 == 3) {
        if (ml::math::mtRand(100) < 25) {
            cf::CfObjectActor* h = HpVoice_FindBySubState(3);
            pushQueueEntry(queue, h, 0x8fd);
        }
    }

    if (s2 == 5 && s1 == 2) {
        if (ml::math::mtRand(100) < 25) {
            cf::CfObjectActor* h = HpVoice_FindBySubState(3);
            pushQueueEntry(queue, h, 0x8fe);
        }
    }

    if (s2 == 1 && s1 == 3) {
        if (ml::math::mtRand(100) < 25) {
            cf::CfObjectActor* h = HpVoice_FindBySubState(2);
            pushQueueEntry(queue, h, 0x8fd);
        }
    }

    if (s2 == 5 && s1 != 2) {
        if (ml::math::mtRand(100) < 25) {
            cf::CActorParam_UnkStruct1* move =
                static_cast<cf::CActorParam_UnkStruct1*>(arg);
            if (hasNoState2Actor(move)) {
                cf::CfObjectActor* h = HpVoice_FindBySubState(2);
                if (pushQueueEntry(queue, h, 0x8fe)) {
                    if (ml::math::mtRand(100) < 50) {
                        pushQueueEntry(queue, owner2, 0x8fe);
                    }
                }
            }
        }
    }

    return queue->count;
}

namespace cf {

// us-802a7f5c (BufVxAllocSize)
int CVS_THREAD_BUF::GetPriority() {
    return 0x104;
}

} // namespace cf
