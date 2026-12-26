// Voice thread for the lines when a member heals or strengthens another one.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BUF.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId

inline bool CVSPlayQueue::push(cf::CfObjectActor* speaker, int voiceId) {
    if (speaker == nullptr) {
        return false;
    }
    if (count >= 3) {
        return false;
    }
    speakers[count] = speaker;
    voiceIds[count] = voiceId;
    count++;
    return true;
}

// Whether Reyn is not among the targets of the move. name-guess
static bool isReynNoTarget(cf::CActorMove* move) {
    if (move == nullptr) {
        return false;
    }
    for (int i = -1; i < 16; i++) {
        u32 id = (i < 0) ? move->mTargetId : move->mTargetIds[i];
        if (id != 0) {
            cf::CfObjectActor* actor =
                getObjectActor(findObjectById((int)id));
            if (actor != nullptr && (actor->mKindFlags & cf::CfObject::KIND_PC) != 0 &&
                getVoiceMemberId(actor) == cf::CHARA_REYN) {
                return false;
            }
        }
    }
    return true;
}

namespace cf {

// `giver` heals or strengthens `target` with `move`. A single line needs no thread.
CVS_THREAD_BUF* CVS_THREAD_BUF::create(cf::CfObjectActor* target, cf::CfObjectActor* giver, cf::CActorMove* move) {
    cf::CfObjectActor* speakers[3];
    int voiceIds[3];
    CVSPlayQueue init;
    init.speakers = speakers;
    init.voiceIds = voiceIds;
    init.count = 0;
    CVSPlayQueue queue = init;

    int count = queue.fillLines(target, giver, move);
    if (count <= 0) {
        return nullptr;
    }
    if (CCharVoiceMan::claimChannel(0x104, 1) == 0) {
        return nullptr;
    }
    if (count == 1) {
        cf::CfObjectActor* speaker = speakers[0];
        RequestVoicePlayback(speaker, voiceIds[0], 0x104);
        return nullptr;
    }

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_BUF));
    if (mem == nullptr) {
        return nullptr;
    }

    CVS_THREAD_BUF* thread = new (mem) CVS_THREAD_BUF(speakers, voiceIds, count);
    thread->mState = static_cast<State>(&CVS_THREAD_BUF::speak);
    return thread;
}

// Plays the current line; ends the thread when its speaker cannot speak.
void CVS_THREAD_BUF::speak() {
    mState = static_cast<State>(&CVS_THREAD_BUF::next);

    cf::CfObjectActor* actor = this->mSpeakers[this->mCurrent];
    if (actor != nullptr && !actor->isDead()) {
        cf::CfObjectMove* speaker = this->mSpeakers[this->mCurrent];
        if (tryRequestVoice(speaker, this->mVoiceIds[this->mCurrent]) != 0) {
            return;
        }
    }
    this->EndThread();
}

// The next line.
void CVS_THREAD_BUF::next() {
    if (isThreadVoiceActive()) {
        return;
    }

    if (++this->mCurrent < this->mLineCount) {
        mState = static_cast<State>(&CVS_THREAD_BUF::speak);
    } else {
        this->EndThread();
    }
}

void CVS_THREAD_BUF::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    for (int i = 0; i < 3; i++) {
        cf::CfObjectMove* actor = mSpeakers[i];
        if (actor == voice) {
            mSpeakers[i] = nullptr;
        }
    }
}

} // namespace cf

// Chooses up to three lines and returns their number, 0 when one of the two is no party member. The one who was helped
// thanks, the giver may answer, and Shulk, Reyn or Fiora may remark on it.
int CVSPlayQueue::fillLines(cf::CfObjectActor* target, cf::CfObjectActor* giver,
                       cf::CActorMove* move) {
    if ((target->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return 0;
    }
    if (giver == nullptr || (giver->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return 0;
    }
    if (target->isDead()) {
        return 0;
    }
    if (target == giver) {
        return 0;
    }

    int giverId = getVoiceMemberId(giver);
    int targetId = getVoiceMemberId(target);

    if (giverId == cf::CHARA_SHARLA && targetId == cf::CHARA_REYN) {
        if (ml::math::mtRand(100) < 25) {
            if (push(target, 0x8ff)) {
                if (ml::math::mtRand(100) < 50) {
                    push(giver, 0x8fd);
                }
            }
        }
    }

    if (giverId == cf::CHARA_SHULK && targetId == cf::CHARA_REYN) {
        if (ml::math::mtRand(100) < 25) {
            push(target, 0x900);
        }
    }

    if (giverId == cf::CHARA_DUNBAN && targetId == cf::CHARA_REYN) {
        if (ml::math::mtRand(100) < 25) {
            if (push(target, 0x902)) {
                if (ml::math::mtRand(100) < 50) {
                    push(giver, 0x8fd);
                }
            }
        }
    }

    if (giverId == cf::CHARA_SHULK && targetId == cf::CHARA_FIORA) {
        if (ml::math::mtRand(100) < 25) {
            push(target, 0x900);
        }
    }

    if (giverId == cf::CHARA_DUNBAN && targetId == cf::CHARA_FIORA) {
        if (ml::math::mtRand(100) < 25) {
            push(target, 0x902);
        }
    }

    if (count < 1) {
        push(target, ml::math::mtRand(2) + 0x579);
    }

    if (giverId != cf::CHARA_SHULK && targetId == cf::CHARA_FIORA) {
        if (ml::math::mtRand(100) < 25) {
            cf::CfObjectActor* speaker = findLivingMember(cf::CHARA_SHULK);
            push(speaker, 0x903);
        }
    }

    if (giverId == cf::CHARA_SHULK && targetId == cf::CHARA_FIORA) {
        if (ml::math::mtRand(100) < 25) {
            cf::CfObjectActor* speaker = findLivingMember(cf::CHARA_FIORA);
            push(speaker, 0x8fd);
        }
    }

    if (giverId == cf::CHARA_SHARLA && targetId == cf::CHARA_REYN) {
        if (ml::math::mtRand(100) < 25) {
            cf::CfObjectActor* speaker = findLivingMember(cf::CHARA_FIORA);
            push(speaker, 0x8fe);
        }
    }

    if (giverId == cf::CHARA_SHULK && targetId == cf::CHARA_FIORA) {
        if (ml::math::mtRand(100) < 25) {
            cf::CfObjectActor* speaker = findLivingMember(cf::CHARA_REYN);
            push(speaker, 0x8fd);
        }
    }

    if (giverId == cf::CHARA_SHARLA && targetId != cf::CHARA_REYN) {
        if (ml::math::mtRand(100) < 25) {
            if (isReynNoTarget(move)) {
                cf::CfObjectActor* speaker = findLivingMember(cf::CHARA_REYN);
                if (push(speaker, 0x8fe)) {
                    if (ml::math::mtRand(100) < 50) {
                        push(giver, 0x8fe);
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
