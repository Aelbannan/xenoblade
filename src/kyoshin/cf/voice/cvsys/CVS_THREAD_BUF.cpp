// Voice thread that plays a short queue of lines.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BUF.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId

inline bool CVSPlayQueue::push(cf::CfObjectActor* handle, int voiceId) {
    if (handle == nullptr) {
        return false;
    }
    if (count >= 3) {
        return false;
    }
    handleArr[count] = handle;
    idArr[count] = voiceId;
    count++;
    return true;
}

static bool hasNoState2Actor(cf::CActorMove* move) {
    if (move == nullptr) {
        return false;
    }
    for (int i = -1; i < 16; i++) {
        u32 id = (i < 0) ? move->mTargetId : move->mTargetIds[i];
        if (id != 0) {
            cf::CfObjectActor* actor =
                getObjectActor(findObjectById((int)id));
            if (actor != nullptr && (actor->mKindFlags & cf::CfObject::KIND_PC) != 0 &&
                getVoiceMemberId(actor) == 2) {
                return false;
            }
        }
    }
    return true;
}

namespace cf {

// Factory for CVS_THREAD_BUF: build the voice queue for the two owners; a
// single entry is played directly, otherwise the priority slot is reserved,
// the thread is placement-constructed in the voice arena with the queued
// handles/ids and the first voice-event handler is installed.
CVS_THREAD_BUF* CVS_THREAD_BUF::create(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2, cf::CActorMove* move) {
    cf::CfObjectActor* handles[3];
    int ids[3];
    CVSPlayQueue init;
    init.handleArr = handles;
    init.idArr = ids;
    init.count = 0;
    CVSPlayQueue queue = init;

    int count = queue.fillSchedDesc(owner1, owner2, move);
    if (count <= 0) {
        return nullptr;
    }
    if (CCharVoiceMan::dispatchById(0x104, 1) == 0) {
        return nullptr;
    }
    if (count == 1) {
        cf::CfObjectActor* h = handles[0];
        RequestVoicePlayback(h, ids[0], 0x104);
        return nullptr;
    }

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_BUF));
    if (mem == nullptr) {
        return nullptr;
    }

    CVS_THREAD_BUF* thread = new (mem) CVS_THREAD_BUF(handles, ids, count);
    thread->mState = static_cast<State>(&CVS_THREAD_BUF::advanceSlot);
    return thread;
}

// Plays the line of the current slot. Goes on without it when the slot is empty,
// its actor cannot speak, or the request is refused.
void CVS_THREAD_BUF::advanceSlot() {
    mState = static_cast<State>(&CVS_THREAD_BUF::advanceIndex);

    cf::CfObjectActor* handle = this->slotHandles[this->currentSlotIndex];
    if (handle != nullptr && handle->isDead() == 0) {
        cf::CfObjectMove* vp = this->slotHandles[this->currentSlotIndex];
        if (tryRequestVoice(vp, this->slotIds[this->currentSlotIndex]) != 0) {
            return;
        }
    }
    this->EndThread();
}

// Advance the slot index; when it passes the slot limit, restart the thread,
// otherwise go back to advanceSlot.
void CVS_THREAD_BUF::advanceIndex() {
    if (isThreadVoiceActive() != 0) {
        return;
    }

    if (++this->currentSlotIndex < this->voiceCount) {
        mState = static_cast<State>(&CVS_THREAD_BUF::advanceSlot);
    } else {
        this->EndThread();
    }
}

void CVS_THREAD_BUF::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    for (int i = 0; i < 3; i++) {
        cf::CfObjectMove* actor = slotHandles[i];
        if (actor == voice) {
            slotHandles[i] = nullptr;
        }
    }
}

} // namespace cf

// Fills the queue with up to three lines of the two actors for a battle move. Fails
// when one of them cannot speak.
int CVSPlayQueue::fillSchedDesc(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2,
                       cf::CActorMove* move) {
    if ((owner1->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return 0;
    }
    if (owner2 == nullptr || (owner2->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return 0;
    }
    if (owner1->isDead() != 0) {
        return 0;
    }
    if (owner1 == owner2) {
        return 0;
    }

    int member2 = getVoiceMemberId(owner2);
    int member1 = getVoiceMemberId(owner1);

    if (member2 == cf::CHARA_SHARLA && member1 == cf::CHARA_REYN) {
        if (ml::math::mtRand(100) < 25) {
            if (push(owner1, 0x8ff)) {
                if (ml::math::mtRand(100) < 50) {
                    push(owner2, 0x8fd);
                }
            }
        }
    }

    if (member2 == cf::CHARA_SHULK && member1 == cf::CHARA_REYN) {
        if (ml::math::mtRand(100) < 25) {
            push(owner1, 0x900);
        }
    }

    if (member2 == cf::CHARA_DUNBAN && member1 == cf::CHARA_REYN) {
        if (ml::math::mtRand(100) < 25) {
            if (push(owner1, 0x902)) {
                if (ml::math::mtRand(100) < 50) {
                    push(owner2, 0x8fd);
                }
            }
        }
    }

    if (member2 == cf::CHARA_SHULK && member1 == cf::CHARA_FIORA) {
        if (ml::math::mtRand(100) < 25) {
            push(owner1, 0x900);
        }
    }

    if (member2 == cf::CHARA_DUNBAN && member1 == cf::CHARA_FIORA) {
        if (ml::math::mtRand(100) < 25) {
            push(owner1, 0x902);
        }
    }

    if (count < 1) {
        push(owner1, ml::math::mtRand(2) + 0x579);
    }

    if (member2 != cf::CHARA_SHULK && member1 == cf::CHARA_FIORA) {
        if (ml::math::mtRand(100) < 25) {
            cf::CfObjectActor* h = findLivingMember(1);
            push(h, 0x903);
        }
    }

    if (member2 == cf::CHARA_SHULK && member1 == cf::CHARA_FIORA) {
        if (ml::math::mtRand(100) < 25) {
            cf::CfObjectActor* h = findLivingMember(3);
            push(h, 0x8fd);
        }
    }

    if (member2 == cf::CHARA_SHARLA && member1 == cf::CHARA_REYN) {
        if (ml::math::mtRand(100) < 25) {
            cf::CfObjectActor* h = findLivingMember(3);
            push(h, 0x8fe);
        }
    }

    if (member2 == cf::CHARA_SHULK && member1 == cf::CHARA_FIORA) {
        if (ml::math::mtRand(100) < 25) {
            cf::CfObjectActor* h = findLivingMember(2);
            push(h, 0x8fd);
        }
    }

    if (member2 == cf::CHARA_SHARLA && member1 != cf::CHARA_REYN) {
        if (ml::math::mtRand(100) < 25) {
            if (hasNoState2Actor(move)) {
                cf::CfObjectActor* h = findLivingMember(2);
                if (push(h, 0x8fe)) {
                    if (ml::math::mtRand(100) < 50) {
                        push(owner2, 0x8fe);
                    }
                }
            }
        }
    }

    return count;
}

namespace cf {

int CVS_THREAD_BUF::GetPriority() {
    return 0x104;
}

} // namespace cf
