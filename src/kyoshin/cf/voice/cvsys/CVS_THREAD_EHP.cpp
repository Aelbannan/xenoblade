// Voice thread for the lines about the HP of an enemy.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_EHP.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/math/Random.hpp"
#include <string.h>
#include "kyoshin/cf/CfObjectManager.hpp"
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

// Only when the hit defeated the enemy or took it below 30 percent of its HP.
CVS_THREAD_EHP* CVS_THREAD_EHP::create(cf::CfObjectActor* enemy, cf::CfObjectActor* attacker, s32 hpChange) {
    if (hpChange >= 0) {
        return nullptr;
    }
    if ((enemy->mKindFlags & cf::CfObject::KIND_ENE) == 0) {
        return nullptr;
    }

    if (!isHpBelow(enemy, hpChange, 0.0f) && !isHpBelow(enemy, hpChange, 0.3f)) {
        return nullptr;
    }

    if (CCharVoiceMan::claimChannel(0xB4, 1) == 0) {
        return nullptr;
    }
    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_EHP));
    if (mem == nullptr) {
        return nullptr;
    }

    CVS_THREAD_EHP* thread = new (mem) CVS_THREAD_EHP(enemy, attacker, hpChange);
    thread->mState = static_cast<State>(&CVS_THREAD_EHP::begin);
    return thread;
}

// When the enemy is defeated, the others praise the attacker one after the other, starting with a random one.
// Below 30 percent the attacker itself speaks.
void CVS_THREAD_EHP::begin() {
    if (this->mEnemy != nullptr && this->mAttacker != nullptr &&
        !this->mAttacker->isDead()) {
        if (isHpBelow(mEnemy, mHpChange, 0.0f)) {
            mState = static_cast<State>(&CVS_THREAD_EHP::speak);
            int count = collectLivingMembers(mSpeakers, 3, mAttacker);
            this->mSpeakerCount = count;
            if (count > 0) {
                int idx = ml::math::mtRand(count);
                this->mFirst = idx;
                this->mCurrent = idx;
                return;
            }
        } else if (isHpBelow(mEnemy, mHpChange, 0.3f)) {
            mState = static_cast<State>(&CVS_THREAD_EHP::answer);
            cf::CfObjectMove* attacker = mAttacker;
            int rand = ml::math::mtRand(2);
            if (tryRequestVoice(attacker, rand + 0x517) != 0) {
                return;
            }
        }
    }

    this->EndThread();
}

// A member praises the attacker by name.
void CVS_THREAD_EHP::speak() {
    mState = static_cast<State>(&CVS_THREAD_EHP::next);
    cf::CfObjectActor* attacker = this->mAttacker;

    int voiceId = -1;

    if (attacker != nullptr && !attacker->isDead()) {
        cf::CfObjectActor* speaker = this->mSpeakers[this->mCurrent];
        if (speaker != nullptr && !speaker->isDead()) {
            switch (getVoiceMemberId(this->mAttacker)) {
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
                    (!isEarlyReynAndRiki(this->mSpeakers[this->mCurrent], this->mAttacker)) ? 0xAF6 : 0x450;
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
                cf::CfObjectActor* handle = this->mSpeakers[this->mCurrent];
                if (tryRequestVoice(handle, voiceId) != 0) {
                    return;
                }
            }
        }
    }

    this->EndThread();
}

// The next member, until the first one is reached again. The test at the end of the list lets mCurrent become
// mSpeakerCount, whose empty place ends the thread too early; CVS_THREAD_BATTLE_BEGIN::next has it right.
void CVS_THREAD_EHP::next() {
    if (isThreadVoiceActive()) {
        return;
    }

    if (this->mReverseDirection == 0) {
        this->mCurrent++;
        if (this->mSpeakerCount < this->mCurrent) {
            this->mCurrent = 0;
        }
    } else {
        if (--this->mCurrent < 0) {
            this->mCurrent = this->mSpeakerCount - 1;
        }
    }

    if (this->mCurrent != this->mFirst) {
        mState = static_cast<State>(&CVS_THREAD_EHP::speak);
    } else {
        this->EndThread();
    }
}

// Another member answers the attacker.
void CVS_THREAD_EHP::answer() {
    if (isThreadVoiceActive()) {
        return;
    }

    mState = static_cast<State>(&CVS_THREAD_EHP::waitEnd);
    cf::CfObjectActor* handle = this->mAttacker;

    handle = pickLivingMember(handle);
    if (handle != nullptr) {
        if (!handle->isDead()) {
            cf::CfObjectMove* voicePtr = handle;
            int voiceId = ml::math::mtRand(2);
            if (tryRequestVoice(voicePtr, voiceId + 0x51D) != 0) {
                return;
            }
        }
    }

    this->EndThread();
}

// Ends the thread when the last line is over.
void CVS_THREAD_EHP::waitEnd() {
    if (!isThreadVoiceActive()) {
        EndThread();
    }
}

// Removes a voice that goes away from the slots.
void CVS_THREAD_EHP::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);

    if (mEnemy == voicePtr) {
        this->mEnemy = nullptr;
    }

    if (mAttacker == voicePtr) {
        this->mAttacker = nullptr;
    }

    for (int i = 0; i < mSpeakerCount; i++) {
        if (mSpeakers[i] == voicePtr) {
            mSpeakers[i] = nullptr;
        }
    }
}

int CVS_THREAD_EHP::GetPriority() {
    return 0xB4;
}

} // namespace cf

// The number of enemies in the battle changed: more of them came, or only one is left. `oldCount` then holds the
// line. Always returns nullptr.
cf::CVS_THREAD* playEnemyCountVoice(int count, int oldCount) {
    if (count == oldCount) {
        return nullptr;
    }

    cf::CfObjectActor* handle = pickLivingMember(nullptr);
    if (handle == nullptr || handle->isDead()) {
        return nullptr;
    }

    if (!handle->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
        return nullptr;
    }

    if (oldCount < count && count >= 2) {
        oldCount = ml::math::mtRand(2) + 0x6A5;
    } else if (count < oldCount && count == 1) {
        oldCount = 0x6A7;
    } else {
        return nullptr;
    }

    if (cf::CCharVoiceMan::claimChannel(0xAA, 1) == 0) {
        return nullptr;
    }

    RequestVoicePlayback(handle, oldCount, 0xAA);
    return nullptr;
}

// The party runs away from the enemies. Always returns nullptr.
cf::CVS_THREAD* playEscapeVoice(cf::CfObjectActor* actor) {
    reslist<cf::CfObject*>::iterator it;
    int isInBattle = 0;

    if ((actor->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION) == 0) {
        return nullptr;
    }
    if (actor->isDead()) {
        return nullptr;
    }

    reslist<cf::CfObject*>* list = getEneObjList();
    for (it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(*it);
        if (!handle->isDead()) {
            if (handle->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
                isInBattle = 1;
                break;
            }
        }
    }

    if (isInBattle == 0) {
        return nullptr;
    }
    if (cf::CCharVoiceMan::claimChannel(0x28, 1) == 0) {
        return nullptr;
    }
    if (isAloneShulkFioraOrMelia(actor) != 0) {
        return nullptr;
    }
    RequestVoicePlayback(actor, 0xA8D, 0x28);
    return nullptr;
}
