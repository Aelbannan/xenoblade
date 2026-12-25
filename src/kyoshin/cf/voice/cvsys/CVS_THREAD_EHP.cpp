// Voice thread for the lines about the HP of an enemy.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_EHP.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/math/Random.hpp"
#include <string.h>
#include "kyoshin/ObjListAccess.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId

namespace cf {

// Whether the change `hp` of its HP took the enemy to or below the share `limit`. name-guess
static inline bool isHpBelow(cf::CActorParam* enemy, float hp, float limit) {
    float max = enemy->getMaxHp();
    float before = (enemy->getHp() - hp) / max;
    max = enemy->getMaxHp();
    float now = enemy->getHp() / max;
    return now <= limit && limit < before;
}

// Creates the thread when the HP of the target has just dropped below a threshold (all
// of it, or 30 percent).
CVS_THREAD_EHP* CVS_THREAD_EHP::create(cf::CfObjectActor* handle, cf::CfObjectActor* owner2, s32 hp) {
    if (hp >= 0) {
        return nullptr;
    }
    if ((handle->mKindFlags & cf::CfObject::KIND_ENE) == 0) {
        return nullptr;
    }

    if (!isHpBelow(handle, hp, 0.0f) && !isHpBelow(handle, hp, 0.3f)) {
        return nullptr;
    }

    // Reserve the priority slot, then placement-construct the object in
    // the voice arena and install the first voice-event handler.
    if (CCharVoiceMan::dispatchById(0xB4, 1) == 0) {
        return nullptr;
    }
    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_EHP));
    if (mem == nullptr) {
        return nullptr;
    }

    CVS_THREAD_EHP* thread = new (mem) CVS_THREAD_EHP(handle, owner2, hp);
    thread->mState = static_cast<State>(&CVS_THREAD_EHP::selectEhpVoiceByHp);
    return thread;
}

// Picks a voice when the HP of the enemy reach 0 (one of the free characters) or fall below 30 percent (the owner).
void CVS_THREAD_EHP::selectEhpVoiceByHp() {
    if (this->mGaugeActor != nullptr && this->mOwnerActor != nullptr &&
        this->mOwnerActor->isDead() == 0) {
        if (isHpBelow(mGaugeActor, mHp, 0.0f)) {
            mState = static_cast<State>(&CVS_THREAD_EHP::startEhpVoice);
            int count = collectLivingMembers(mRotatingVoiceHandles, 3, mOwnerActor);
            this->mSlotCount = count;
            if (count > 0) {
                int idx = ml::math::mtRand(count);
                this->mStopSlotIndex = idx;
                this->mCurrentRotatingIndex = idx;
                return;
            }
        } else if (isHpBelow(mGaugeActor, mHp, 0.3f)) {
            mState = static_cast<State>(&CVS_THREAD_EHP::playEhpSlot2);
            cf::CfObjectMove* handle = mOwnerActor;
            int rand = ml::math::mtRand(2);
            if (tryRequestVoice(handle, rand + 0x517) != 0) {
                return;
            }
        }
    }

    this->EndThread();
}

// The chosen character speaks when it and the owner can.
void CVS_THREAD_EHP::startEhpVoice() {
    mState = static_cast<State>(&CVS_THREAD_EHP::advanceEhpSlotIndex);
    cf::CfObjectActor* owner = this->mOwnerActor;

    int voiceId = -1;

    if (owner != nullptr && owner->isDead() == 0) {
        cf::CfObjectActor* rot = this->mRotatingVoiceHandles[this->mCurrentRotatingIndex];
        if (rot != nullptr && rot->isDead() == 0) {
            switch (getVoiceMemberId(this->mOwnerActor)) {
            case cf::CHARA_SHULK:
                voiceId = 0xAF1;
                break;
            case cf::CHARA_REYN:
                voiceId = 0xAF2;
                break;
            case cf::CHARA_FIORA:
                voiceId = 0xAF3;
                break;
            case cf::CHARA_DUNBAN:
                voiceId = 0xAF4;
                break;
            case cf::CHARA_SHARLA:
                voiceId = 0xAF5;
                break;
            case cf::CHARA_RIKI:
                voiceId =
                    (isVoicePair26(this->mRotatingVoiceHandles[this->mCurrentRotatingIndex], this->mOwnerActor) == 0) ? 0xAF6 : 0x450;
                break;
            case cf::CHARA_MELIA:
                voiceId = 0xAF7;
                break;
            case 8:
                voiceId = 0xAF8;
                break;
            case 9:
                voiceId = 0xAF9;
                break;
            case 10:
                voiceId = 0xAFA;
                break;
            default:
                voiceId = -1;
                break;
            }

            if (voiceId > 0) {
                cf::CfObjectActor* handle = this->mRotatingVoiceHandles[this->mCurrentRotatingIndex];
                if (tryRequestVoice(handle, voiceId) != 0) {
                    return;
                }
            }
        }
    }

    // Fallback: end the thread.
    this->EndThread();
}

// Advance the rotating index (mCurrentRotatingIndex) forward or backward depending on the
// direction flag (mReverseDirection), wrapping at the bounds (0..mSlotCount). When the
// index lands on the stop index (mStopSlotIndex), the thread is
// ended; otherwise startEhpVoice is re-installed as the next handler.
void CVS_THREAD_EHP::advanceEhpSlotIndex() {
    if (isThreadVoiceActive() != 0) {
        return;
    }

    if (this->mReverseDirection == 0) {
        // Forward: increment, wrap to 0 once past the bound.
        this->mCurrentRotatingIndex++;
        if (this->mSlotCount < this->mCurrentRotatingIndex) {
            this->mCurrentRotatingIndex = 0;
        }
    } else {
        // Backward: decrement, wrap to bound-1 on underflow.
        if (--this->mCurrentRotatingIndex < 0) {
            this->mCurrentRotatingIndex = this->mSlotCount - 1;
        }
    }

    // Re-install startEhpVoice unless the index landed on the stop index.
    if (this->mCurrentRotatingIndex != this->mStopSlotIndex) {
        mState = static_cast<State>(&CVS_THREAD_EHP::startEhpVoice);
    } else {
        this->EndThread();
    }
}

// Play function for slot 2. Installs EhpVxOnComplete as the next handler,
// finds a free voice handle (excluding slot 2's own handle), and if that handle
// is inactive plays a random voice ID (mtRand(2) + 0x51D). On any failure the
// thread is ended as a fallback.
void CVS_THREAD_EHP::playEhpSlot2() {
    if (isThreadVoiceActive() != 0) {
        return;
    }

    mState = static_cast<State>(&CVS_THREAD_EHP::EhpVxOnComplete);
    cf::CfObjectActor* handle = this->mOwnerActor;

    handle = pickLivingMember(handle);
    if (handle != nullptr) {
        if (handle->isDead() == 0) {
            cf::CfObjectMove* voicePtr = handle;
            int voiceId = ml::math::mtRand(2);
            if (tryRequestVoice(voicePtr, voiceId + 0x51D) != 0) {
                return;
            }
        }
    }

    // Fallback: end the thread.
    this->EndThread();
}

void CVS_THREAD_EHP::EhpVxOnComplete() {
    if (isThreadVoiceActive() == 0) {
        EndThread();
    }
}

// Removes a voice that goes away from the slots.
void CVS_THREAD_EHP::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);

    if (mGaugeActor == voicePtr) {
        this->mGaugeActor = nullptr;
    }

    if (mOwnerActor == voicePtr) {
        this->mOwnerActor = nullptr;
    }

    // Rotating slots 0x2C..0x34 (count in mSlotCount)
    for (int i = 0; i < mSlotCount; i++) {
        if (mRotatingVoiceHandles[i] == voicePtr) {
            mRotatingVoiceHandles[i] = nullptr;
        }
    }
}

int CVS_THREAD_EHP::GetPriority() {
    return 0xB4;
}

} // namespace cf

// Standalone EHP voice selector. Given two party-slot indices (a, b), it picks
// a voice ID based on their relationship, allocates a 0xAA-byte buffer, and
// plays the voice on the currently free handle. Returns NULL in all paths
// (it plays directly; no thread node is created).
cf::CVS_THREAD* selectEhpVoicePair(int a, int b) {
    if (a == b) {
        return nullptr;
    }

    cf::CfObjectActor* handle = pickLivingMember(nullptr);
    if (handle == nullptr || handle->isDead() != 0) {
        // Handle unusable (free-list miss or voice still active).
        return nullptr;
    }

    if (handle->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) == 0) {
        return nullptr;
    }

    // Choose the voice ID from the relationship between a and b.
    if (b < a && a >= 2) {
        b = ml::math::mtRand(2) + 0x6A5;
    } else if (a < b && a == 1) {
        b = 0x6A7;
    } else {
        return nullptr;
    }

    // Allocate the 0xAA-byte playback buffer.
    if (cf::CCharVoiceMan::dispatchById(0xAA, 1) == 0) {
        return nullptr;
    }

    // Play the selected voice on the (biased) handle.
    RequestVoicePlayback(handle, b, 0xAA);
    return nullptr;
}

// Voice 0xA8D while a living enemy is in a battle. Always returns null.
cf::CVS_THREAD* playEhpStartVoice(cf::CfObjectActor* voiceHandle) {
    reslist<cf::CfObject*>::iterator it;
    int played = 0;

    if ((voiceHandle->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION) == 0) {
        return nullptr;
    }
    if (voiceHandle->isDead() != 0) {
        return nullptr;
    }

    // Walk the enemy list; items are the actors' CfObjectMove bases.
    reslist<cf::CfObject*>* list = getEneObjList();
    for (it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(*it);
        if (handle->isDead() == 0) {
            if (handle->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) != 0) {
                played = 1;
                break;
            }
        }
    }

    if (played == 0) {
        return nullptr;
    }
    // Allocate the 0x28-byte playback buffer.
    if (cf::CCharVoiceMan::dispatchById(0x28, 1) == 0) {
        return nullptr;
    }
    if (checkVoiceIdleGate(voiceHandle) != 0) {
        return nullptr;
    }
    // Bias voiceHandle to its embedded CCharVoice and play.
    RequestVoicePlayback(voiceHandle, 0xA8D, 0x28);
    return nullptr;
}
