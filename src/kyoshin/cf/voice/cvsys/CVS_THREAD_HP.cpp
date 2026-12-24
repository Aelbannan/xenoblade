// Voice thread for the lines about a change of HP, and the helpers that choose
// speakers and lines for all voice threads.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_HP.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/math/Random.hpp"

#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/ObjListAccess.hpp"

namespace cf {

// name-guess. Chooses the line for a change of HP; -1 when there is none.
static int selectHpVoice(cf::CfObjectActor* handle, int arg) {
    if (handle->CActorParam_isBattleLocked() == 0) {
        f32 den = handle->CActorParam_getDamageScale();
        f32 rem = (handle->CActorParam_getHp() - arg) / den;
        den = handle->CActorParam_getDamageScale();
        f32 ratio = handle->CActorParam_getHp() / den;
        if (ratio <= 0.1f && 0.1f < rem) {
            return 0x516;
        }
        if (ratio <= 0.5f && 0.5f < rem) {
            return 0x515;
        }
    }
    return -1;
}

// Creates the thread when a loss of HP (`arg` < 0) crosses 50 or 10 percent.
CVS_THREAD_HP* CVS_THREAD_HP::create(cf::CfObjectActor* handle, int arg) {
    if (arg >= 0) {
        return NULL;
    }
    if ((handle->unk64 & 2) == 0) {
        return NULL;
    }

    int voiceId = selectHpVoice(handle, arg);

    if (voiceId <= 0) {
        return NULL;
    }

    // Allocate the handle buffer (0xD2 bytes, discarded) and the object.
    if (CCharVoiceMan_DispatchById(0xD2, 1) == NULL) {
        return NULL;
    }
    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_HP));
    if (mem == NULL) {
        return NULL;
    }

    CVS_THREAD_HP* self = new (mem) CVS_THREAD_HP(handle, voiceId);
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_HP::advancePlay);
    return self;
}

// Advance/play handler: install the playChange handler as a real member-function
// pointer, then if the voice handle slot is present and idle, play the HP-change
// voice ID; on failure fire the playback-start virtual (PlayThreadVoice).
void CVS_THREAD_HP::advancePlay() {
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_HP::playChange);

    cf::CfObjectActor* handle = this->mVoiceHandle;
    if (handle != NULL && handle->CActorParam_isBattleLocked() == 0) {
        // Bias a non-null handle to its embedded CCharVoice (+0x3E9C).
        cf::CfObjectMove* biased = this->mVoiceHandle;
        if (TryRequestVoice(this, biased, this->mVoiceId) == 0) {
            this->PlayThreadVoice();
        }
    }
}

// Advance/play: install the notifyComplete handler, then pick
// a random idle voice handle (excluding this thread's own slot) and play the
// HP-change voice; on failure fire the playback-start virtual (blank1).
void CVS_THREAD_HP::playChange() {
    if (IsThreadVoiceActive(this) != 0) {
        return;
    }
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_HP::notifyComplete);

    // Pick a random idle handle, excluding this thread's own voice slot.
    cf::CfObjectActor* handle = HpVoice_PickIdleVoice(this->mVoiceHandle);
    if (handle == NULL) {
        this->PlayThreadVoice();
        return;
    }
    // Bias the handle to its embedded CCharVoice (voice lives at +0x3E9C).
    cf::CfObjectMove* biased = handle;
    if (TryRequestVoice(this, biased, ml::math::mtRand(2) + 0x51F) == 0) {
        this->PlayThreadVoice();
    }
}

// Completion handler: if no active voice, invoke the playback-start virtual
// (CVS_THREAD::PlayThreadVoice, vtable slot 1).
void CVS_THREAD_HP::notifyComplete() {
    if (IsThreadVoiceActive(this) == 0) {
        this->PlayThreadVoice();
    }
}

// Detach a voice: run the base detach, then clear the slot if its owner's
// embedded CCharVoice (+0x3E9C, or NULL for an empty slot) is that voice.
void CVS_THREAD_HP::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    cf::CfObjectActor* handle = mVoiceHandle;
    cf::CfObjectMove* embedded = handle;
    if (embedded == voice) {
        mVoiceHandle = NULL;
    }
}

// Priority of an HP thread (also the size reserved by create()).
int CVS_THREAD_HP::GetPriority() {
    return 0xD2;
}

} // namespace cf

// Player-voice init: only when the handle's voice is the first player's and
// the handle is idle, allocate a voice buffer and play a random HP-change
// voice (base 0xED9). Always returns 0.
int HpVoice_InitPlayerVoice(cf::CfObjectActor* handle) {
    if (handle == NULL) {
        return 0;
    }
    // Bias the handle to its embedded CCharVoice (voice lives at +0x3E9C).
    cf::CfObjectMove* biased = handle;
    if (biased != (cf::CfObjectMove*)cf::CfGameManager::getPlayer(0)) {
        return 0;
    }
    if (handle->CActorParam_isBattleLocked() != 0) {
        return 0;
    }
    if (CCharVoiceMan_DispatchById(0x136, 1) == NULL) {
        return 0;
    }
    cf::CfObjectMove* handleBiased = handle;
    RequestVoicePlayback(handleBiased, ml::math::mtRand(2) + 0xED9, 0x136);
    return 0;
}

// Voice-ID init helper. If the handle has its manager flag set, is not
// actively playing, and a handle buffer can be allocated, play a random
// HP-change voice (base 0xC81) through the sound system. Always returns 0.
int HpVoice_InitVoiceId(cf::CfObjectActor* handle) {
    if ((handle->unk64 & 2) == 0) {
        return 0;
    }
    if (handle->CActorParam_isBattleLocked() != 0) {
        return 0;
    }
    if (CCharVoiceMan_DispatchById(0x41, 1) == NULL) {
        return 0;
    }

    // Bias the handle to its embedded CCharVoice (voice lives at +0x3E9C).
    cf::CfObjectMove* biased = handle;
    RequestVoicePlayback(biased, ml::math::mtRand(3) + 0xC81, 0x41);
    return 0;
}

// The party member (1..7) that a character id stands for: 8 is another form of
// member 3; the ids after it move down by one.
int HpVoice_MapSubState(cf::CfObjectActor* handle) {
    int id = handle->unk8C_3;
    if (id == 8) {
        return 3;
    }
    if (id == 9) {
        return 8;
    }
    if (id == 0xA) {
        return 9;
    }
    if (id == 0xB) {
        return 0xA;
    }
    if (id == 0xC) {
        return 0xB;
    }
    if (id == 0xD) {
        return 0xC;
    }
    return id;
}

// Validates the voice iterator: nonzero only for the state range [1, 7].
int HpVoice_ValidIter(int iter) {
    int result = 0;
    if (1 <= iter && iter <= 7) {
        result = 1;
    }
    return result;
}

// Collects the members that can speak, except `exclude`, and returns their number.
// `capacity` is not used.
int HpVoice_CollectIdle(cf::CfObjectActor** out, int capacity, cf::CfObjectActor* exclude) {
    reslist<cf::CfObject*>* list = getListB28();
    int count = 0;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        if (actor->CActorParam_isBattleLocked() == 0 && actor != exclude) {
            out[count++] = actor;
        }
    }
    return count;
}

// The number of members that can speak, except `exclude`.
int HpVoice_CountActiveVoices(cf::CfObjectActor* exclude) {
    int count;
    cf::CfObjectActor* handle;
    _reslist_node<cf::CfObject*>* node;
    reslist<cf::CfObject*>* mgr = getListB28();
    for (count = 0, node = mgr->mStartNodePtr->mNext; node != mgr->mStartNodePtr;
         node = node->mNext) {
        handle = reinterpret_cast<cf::CfObjectActor*>(node->mItem);
        if (handle != NULL) {
            handle = (cf::CfObjectActor*)((u8*)handle - 0x3E9C);
        }
        if (handle->CActorParam_isBattleLocked() == 0 && handle != exclude) {
            count++;
        }
    }
    return count;
}

// A random member that can speak, other than `exclude`; NULL when there is none.
cf::CfObjectActor* HpVoice_PickIdleVoice(cf::CfObjectActor* exclude) {
    reslist<cf::CfObject*>* mgr = getListB28();
    int count = 0;
    cf::CfObjectActor* handle;
    cf::CfObjectActor* out[3];  // one slot per active party member
    _reslist_node<cf::CfObject*>* node = mgr->mStartNodePtr->mNext;
    while (node != mgr->mStartNodePtr) {
        handle = reinterpret_cast<cf::CfObjectActor*>(node->mItem);
        if (handle != NULL) {
            handle = (cf::CfObjectActor*)((u8*)handle - 0x3E9C);
        }
        if (handle->CActorParam_isBattleLocked() == 0 && handle != exclude) {
            out[count++] = handle;
        }
        node = node->mNext;
    }
    if (count != 0) {
        int idx = ml::math::mtRand(count);
        return out[idx];
    }
    return NULL;
}

// Party member `match` if it can speak, else NULL.
cf::CfObjectActor* HpVoice_FindBySubState(int match) {
    cf::CfObjectActor* members[3];
    int count = HpVoice_CollectIdle(members, 3, NULL);
    for (int i = 0; i < count; i++) {
        if (HpVoice_MapSubState(members[i]) == match) {
            return members[i];
        }
    }
    return NULL;
}

// Whether the actors are members 2 and 6, before point 0x91 of the story.
int HpVoice_CheckPair26(cf::CfObjectActor* a, cf::CfObjectActor* b) {
    if (a == NULL) {
        return 0;
    }
    if (b == NULL) {
        return 0;
    }
    int memberA = HpVoice_MapSubState(a);
    int memberB = HpVoice_MapSubState(b);
    return memberA == 2 && memberB == 6 && cf::CfGameManager::getQueuedFileEventCount() < 0x91u;
}

// Whether the actors are members 1 and 3, before point 0x24 of the story.
int HpVoice_CheckPair13(cf::CfObjectActor* a, cf::CfObjectActor* b) {
    if (a == NULL) {
        return 0;
    }
    if (b == NULL) {
        return 0;
    }
    int memberA = HpVoice_MapSubState(a);
    int memberB = HpVoice_MapSubState(b);
    return memberA == 1 && memberB == 3 && cf::CfGameManager::getQueuedFileEventCount() < 0x24u;
}

// Whether the actor is member 3, before point 0x24 of the story.
int HpVoice_CheckHpBase(cf::CfObjectActor* handle) {
    if (handle == NULL) {
        return 0;
    }
    int member = HpVoice_MapSubState(handle);
    return member == 3 && cf::CfGameManager::getQueuedFileEventCount() < 0x24u;
}

// Whether the actors are members 7 and 1, before point 0x85 of the story.
int HpVoice_CheckPairGate(cf::CfObjectActor* a, cf::CfObjectActor* b) {
    if (a == NULL) {
        return 0;
    }
    if (b == NULL) {
        return 0;
    }
    int memberA = HpVoice_MapSubState(a);
    int memberB = HpVoice_MapSubState(b);
    return memberA == 7 && memberB == 1 && cf::CfGameManager::getQueuedFileEventCount() < 0x85u;
}

// Whether the actor is member 1, 3 or 7 and at most one member can speak.
int HpVoice_CheckIdleGate(cf::CfObjectActor* handle) {
    if (handle == NULL) {
        return 0;
    }
    int member = HpVoice_MapSubState(handle);
    int result = (member == 1);
    if (!result) {
        result = (member == 3);
    }
    if (!result) {
        result = (member == 7);
    }
    if (result) {
        reslist<cf::CfObject*>* mgr = getListB28();
        int count = 0;
        cf::CfObjectActor* h;
        _reslist_node<cf::CfObject*>* node = mgr->mStartNodePtr->mNext;
        while (node != mgr->mStartNodePtr) {
            // mItem points at the embedded CfObjectMove; bias it back to the owning
            // handle in place (retail keeps one register for both).
            h = reinterpret_cast<cf::CfObjectActor*>(node->mItem);
            if (h != NULL) {
                h = (cf::CfObjectActor*)((u8*)h - 0x3E9C);
            }
            if (h->CActorParam_isBattleLocked() == 0 && h != NULL) {
                count++;
            }
            node = node->mNext;
        }
        result = count <= 1;
    }
    return result;
}

// Whether the story is before point 0x94.
int HpVoice_SeqBelow94() {
    return cf::CfGameManager::getQueuedFileEventCount() < 0x94;
}
