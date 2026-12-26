// Voice thread for the lines at the start of a battle.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_BEGIN.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "kyoshin/cf/voice/cvsys/BmVoiceTable.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/math/Random.hpp"
#include <cstring>
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

// Which of the special answers a speaker (column) may give about an enemy (row, its family 1 to 10): 0 none, 1 or 2
// see speak(). name-guess
int sBattleBeginRelations[10][12] = {
    {0, 2, 2, 0, 0, 2, 0, 2, 2, 0, 1, 0},
    {0, 0, 2, 0, 0, 2, 0, 0, 2, 0, 1, 0},
    {0, 0, 0, 2, 2, 2, 2, 2, 2, 0, 0, 0},
    {0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 2, 1},
    {0, 0, 0, 1, 0, 0, 0, 0, 0, 2, 0, 0},
    {0, 0, 0, 2, 0, 0, 2, 2, 2, 0, 2, 1},
    {1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 0, 2},
    {0, 0, 0, 2, 1, 1, 0, 0, 0, 1, 2, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId

namespace cf {

// Only for the player, against an enemy without a voice of its own.
CVS_THREAD_BATTLE_BEGIN* CVS_THREAD_BATTLE_BEGIN::create(cf::CfObjectActor* player, cf::CfObjectActor* enemy) {
    if (player != cf::CfGameManager::getPlayer(0)) {
        return nullptr;
    }
    if (hasEnemyVoices(enemy)) {
        return nullptr;
    }

    int enemyStrength;
    if ((int)enemy->getLevel() <= (int)player->getLevel() - 6)
        enemyStrength = 0;
    else
        enemyStrength = ((int)enemy->getLevel() < (int)player->getLevel() + 6 ? 1 : 2);

    if (CCharVoiceMan::claimChannel(0x1e, 1) == 0) {
        return nullptr;
    }
    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_BATTLE_BEGIN));
    if (mem == nullptr) {
        return nullptr;
    }

    CVS_THREAD_BATTLE_BEGIN* thread = new (mem) CVS_THREAD_BATTLE_BEGIN(enemy, enemyStrength);
    thread->mState = static_cast<State>(&CVS_THREAD_BATTLE_BEGIN::begin);
    return thread;
}

// All living members speak.
void CVS_THREAD_BATTLE_BEGIN::begin() {
    mState = static_cast<State>(&CVS_THREAD_BATTLE_BEGIN::speak);

    int cnt = collectLivingMembers(&mSpeakers[0], 3, nullptr);
    s16 speakerCount = (s16)cnt;
    mSpeakerCount = speakerCount;
    if (speakerCount > 0) return;
    EndThread();
}

// 0 when one of the indices is outside the table.
static inline int getRelation(u32 row, u32 col) {
    if ((int)col < 0 || (int)col >= 12) return 0;
    if ((int)row < 0 || (int)row >= 10) return 0;
    return sBattleBeginRelations[row][col];
}

// The row of an enemy, or -1.
static inline int getRelationRow(cf::CfObjectActor* actor) {
    u32 row = actor->getFamily() - 1;
    if ((int)row >= 0 && (int)row < 10) return row;
    return -1;
}

inline bool CVS_THREAD_BATTLE_BEGIN::checkRelation(cf::CfObjectActor* handle, int relation) {
    if (mEnemy == nullptr || mEnemy->isDead()) {
        return false;
    }
    int row = getRelationRow(mEnemy);
    return getRelation(row, getRelationColumn(handle)) == relation;
}

// The first line: a member who fights alone speaks to himself, others judge the strength of the enemy.
inline int CVS_THREAD_BATTLE_BEGIN::selectFirstVoiceId(cf::CfObjectActor* speaker) {
    int voiceId;
    if (mSpeakerCount == 1 && getVoiceMemberId(speaker) == cf::CHARA_SHULK) {
        voiceId = (ml::math::mtRand(100) < 50) ? 0xdbb : 0x25b;
    } else if (mSpeakerCount == 1 && getVoiceMemberId(speaker) == cf::CHARA_FIORA) {
        voiceId = (ml::math::mtRand(100) < 50) ? 0x259 : 0x25e;
    } else if (mSpeakerCount == 1 && getVoiceMemberId(speaker) == cf::CHARA_MELIA) {
        voiceId = (ml::math::mtRand(100) < 50) ? 0x25b : 0x25c;
    } else {
        switch (mEnemyStrength) {
        default:
            voiceId = 0x25d;
            break;
        case 1:
            voiceId = ml::math::mtRand(3) + 0x259;
            break;
        case 2:
            voiceId = 0x25c;
            break;
        }
    }
    return voiceId;
}

// The first speaker begins, the others answer.
void CVS_THREAD_BATTLE_BEGIN::speak() {
    mState = static_cast<State>(&CVS_THREAD_BATTLE_BEGIN::next);

    cf::CfObjectActor* handle = mSpeakers[mCurrent];
    if (handle == nullptr) return;
    if (handle->isDead()) return;

    int voiceId;
    if (mCurrent == 0) {
        voiceId = selectFirstVoiceId(mSpeakers[mCurrent]);
        cf::CfObjectActor* speaker = mSpeakers[mCurrent];
        if (tryRequestVoice(speaker, voiceId) == 0) {
            EndThread();
        }
    } else {
        if (ml::math::mtRand(100) < 50 && mEnemyStrength >= 2) {
            voiceId = 0x8a0;
        } else if (ml::math::mtRand(100) < 20 && checkRelation(mSpeakers[mCurrent], 1)) {
            voiceId = 0x89e;
        } else if (ml::math::mtRand(100) < 25 && checkRelation(mSpeakers[mCurrent], 2)) {
            voiceId = 0x89f;
        } else {
            switch (mEnemyStrength) {
            default:
                voiceId = 0x261;
                break;
            case 1:
                voiceId = ml::math::mtRand(2) + 0x25e;
                break;
            case 2:
                voiceId = 0x260;
                break;
            }
        }
        cf::CfObjectActor* speaker = mSpeakers[mCurrent];
        if (tryRequestVoice(speaker, voiceId) == 0) {
            EndThread();
        }
    }
}

// The next member, until the first one is reached again.
void CVS_THREAD_BATTLE_BEGIN::next() {
    if (isThreadVoiceActive()) return;

    mState = static_cast<State>(&CVS_THREAD_BATTLE_BEGIN::speak);

    if (mReverseDirection == 0) {
        mCurrent++;
        if (mSpeakerCount <= mCurrent) mCurrent = 0;
    } else {
        if (--mCurrent < 0) mCurrent = (s16)(mSpeakerCount - 1);
    }

    if (mCurrent != 0) return;
    EndThread();
}

// Removes a voice that goes away from the slots.
void CVS_THREAD_BATTLE_BEGIN::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);
    for (int i = 0; i < mSpeakerCount; i++) {
        if (mSpeakers[i] == voicePtr) {
            mSpeakers[i] = nullptr;
        }
    }
    if (mEnemy == voicePtr) {
        mEnemy = nullptr;
    }
}

// The column of a speaker. Shulk and Dunban have further ones for the time while they can pierce armour, Fiora has one
// for each of her forms.
int CVS_THREAD_BATTLE_BEGIN::getRelationColumn(cf::CfObjectActor* handle) {
    int r;
    switch (getVoiceMemberId(handle)) {
    case cf::CHARA_SHULK: {
        int flags = (int)handle->mActorFlags;
        if ((flags & cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR) != 0) {
            r = 1;
        } else {
            r = (flags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) ? 2 : 0;
        }
        break;
    }
    case cf::CHARA_REYN:
        r = 3;
        break;
    case cf::CHARA_FIORA:
        r = handle->mDataIndex == cf::CHARA_FIORA_MECHON ? 5 : 4;
        break;
    case cf::CHARA_DUNBAN: {
        int x = (int)handle->mActorFlags;
        if ((x & cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR) != 0) {
            r = 7;
        } else {
            r = 6;
            if ((x & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) != 0) {
                r = 8;
            }
        }
        break;
    }
    case cf::CHARA_SHARLA:
        r = 9;
        break;
    case cf::CHARA_RIKI:
        r = 10;
        break;
    case cf::CHARA_MELIA:
        r = 11;
        break;
    default:
        r = -1;
        break;
    }
    return r;
}

int CVS_THREAD_BATTLE_BEGIN::GetPriority() {
    return 0x1E;
}

} // namespace cf

// The enemy begins the battle. Always returns nullptr.
cf::CVS_THREAD* playEnemyBattleBeginVoice(cf::CfObjectActor* handle) {
    if (!(handle->mKindFlags & cf::CfObject::KIND_ENE)) return nullptr;
    RequestVoicePlayback(handle, findEnemyBattleBeginVoice(handle), 0x1e);
    return nullptr;
}

bool hasEnemyBattleBeginVoice(cf::CfObjectActor* handle) {
    return findEnemyBattleBeginVoice(handle) > 0;
}
