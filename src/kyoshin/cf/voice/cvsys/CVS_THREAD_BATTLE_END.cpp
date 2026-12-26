// Voice thread for the lines after a battle: the party members speak one after the
// other.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_END.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "monolib/math/Random.hpp"
#include <cstring>

#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

namespace cf {

// Creates the thread unless a voice with a higher priority is playing.
CVS_THREAD_BATTLE_END* CVS_THREAD_BATTLE_END::create(int wasLong) {
    if (CCharVoiceMan::claimChannel(0x46, 1) == 0) {
        return nullptr;
    }

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_BATTLE_END));
    if (mem == nullptr) {
        return nullptr;
    }

    CVS_THREAD_BATTLE_END* thread = new (mem) CVS_THREAD_BATTLE_END(wasLong);
    thread->mState = static_cast<State>(
        &CVS_THREAD_BATTLE_END::begin);
    return thread;
}

// name-guess
static inline bool isAnyMemberDead() {
    reslist<cf::CfObject*>* list = getPcObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        if (static_cast<cf::CfObjectActor*>(*it)->isDead()) {
            return true;
        }
    }
    return false;
}

// All living members speak, starting with a random one. The battle was hard when it was long or somebody fell.
void CVS_THREAD_BATTLE_END::begin() {
    mState = static_cast<State>(&CVS_THREAD_BATTLE_END::speak);

    int cnt = collectLivingMembers(this->mSpeakers, 3, nullptr);
    this->mSpeakerCount = cnt;
    if (cnt <= 0) {
        this->EndThread();
        return;
    }

    int rnd = ml::math::mtRand(cnt);
    this->mCurrent = rnd;
    this->mFirst = rnd;

    u8 wasHard = this->mWasLong;
    if (wasHard == 0) {
        wasHard = isAnyMemberDead();
    }
    this->mWasHard = wasHard;
}

// The first speaker begins; a member who fought alone speaks only sometimes. The others answer.
void CVS_THREAD_BATTLE_END::speak() {
    mState = static_cast<State>(&CVS_THREAD_BATTLE_END::next);

    int idx = this->mCurrent;
    cf::CfObjectActor* handle = this->mSpeakers[idx];
    if (handle == nullptr) return;
    if (handle->isDead()) return;

    int voiceId;
    if (this->mCurrent == this->mFirst) {
        cf::CfObjectActor* speaker = this->mSpeakers[this->mCurrent];
        if (this->mSpeakerCount == 1 && getVoiceMemberId(speaker) == cf::CHARA_SHULK) {
            if (ml::math::mtRand(100) < 30) {
                voiceId = (ml::math::mtRand(100) < 50) ? 0xb55 : 0xb63;
            } else {
                voiceId = -1;
            }
        } else if (this->mSpeakerCount == 1 && getVoiceMemberId(speaker) == cf::CHARA_FIORA) {
            if (ml::math::mtRand(100) < 30) {
                voiceId = (ml::math::mtRand(100) < 50) ? 0xb57 : 0xb61;
            } else {
                voiceId = -1;
            }
        } else if (this->mSpeakerCount == 1 && getVoiceMemberId(speaker) == cf::CHARA_MELIA) {
            if (ml::math::mtRand(100) < 30) {
                voiceId = (ml::math::mtRand(100) < 50) ? 0x5dd : 0x5de;
            } else {
                voiceId = -1;
            }
        } else {
            if (this->mWasHard != 0) voiceId = sHardBattleEndVoiceIds[ml::math::mtRand(2)];
            else voiceId = sBattleEndVoiceIds[ml::math::mtRand(7)];
        }
        cf::CfObjectActor* actor = this->mSpeakers[this->mCurrent];
        if (tryRequestVoice(actor, voiceId) == 0) {
            this->EndThread();
        }
    } else {
        if (this->mWasHard != 0) voiceId = sHardBattleEndAnswerVoiceIds[ml::math::mtRand(2)];
        else voiceId = sBattleEndAnswerVoiceIds[ml::math::mtRand(4)];
        cf::CfObjectActor* actor = this->mSpeakers[this->mCurrent];
        if (tryRequestVoice(actor, voiceId) == 0) {
            this->EndThread();
        }
    }
}

// The next member, until the first one is reached again.
void CVS_THREAD_BATTLE_END::next() {
    if (isThreadVoiceActive()) return;

    if (this->mReverseDirection == 0) {
        int old = this->mCurrent;
        int count = this->mSpeakerCount;
        int next = old + 1;
        this->mCurrent = next;
        if (count <= next) this->mCurrent = 0;
    } else {
        if (--this->mCurrent < 0) this->mCurrent = this->mSpeakerCount - 1;
    }

    if (this->mCurrent != this->mFirst) {
        mState = static_cast<State>(&CVS_THREAD_BATTLE_END::speak);
    } else {
        this->EndThread();
    }
}

void CVS_THREAD_BATTLE_END::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);
    for (int i = 0; i < mSpeakerCount; i++) {
        cf::CfObjectMove* actor = mSpeakers[i];
        if (actor == voice) {
            mSpeakers[i] = nullptr;
        }
    }
}

int CVS_THREAD_BATTLE_END::GetPriority() {
    return 0x46;
}

} // namespace cf

// The first line after a battle; the last entry is not used. name-guess
u32 sBattleEndVoiceIds[8] = {
    0xB55,
    0xB56,
    0xB61,
    0xB62,
    0xB63,
    0xB59,
    0xB5A,
    0,
};

// The answers. name-guess
u32 sBattleEndAnswerVoiceIds[4] = {
    0xB5B,
    0xB5C,
    0xB5F,
    0xB60,
};

// The first line after a hard battle. name-guess
u32 sHardBattleEndVoiceIds[2] = {
    0xB57,
    0xB58,
};

// The answers after a hard battle. name-guess
u32 sHardBattleEndAnswerVoiceIds[2] = {
    0xB5D,
    0xB5E,
};
