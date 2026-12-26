#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "monolib/math/Random.hpp"
#include <cstring>

namespace cf {

// Two empty bases of CVS_THREAD_BATTLE_BEGIN, known from its RTTI.
class CVS_THREAD_LIB {
};

class EVS_THREAD_LIB : public CVS_THREAD_LIB {
};

// Lines at the start of a battle. Size 0x3C. CVS_THREAD_LIB and EVS_THREAD_LIB are private bases without members; the
// RTTI lists them, too.
class CVS_THREAD_BATTLE_BEGIN : public CVS_THREAD, private CVS_THREAD_LIB, private EVS_THREAD_LIB {
public:
    CVS_THREAD_BATTLE_BEGIN(cf::CfObjectActor* enemy, int enemyStrength)
        : mEnemy(enemy), mEnemyStrength(enemyStrength) {
        memset(mSpeakers, 0, sizeof(mSpeakers));
        mCurrent = 0;
        mSpeakerCount = 0;
        mReverseDirection = (ml::math::mtRand(2) != 0);
    }

    static CVS_THREAD_BATTLE_BEGIN* create(cf::CfObjectActor* player, cf::CfObjectActor* enemy);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // The steps, values of mState. name-guess
    void begin();
    void speak();
    void next();

    int getRelationColumn(cf::CfObjectActor* handle);
    inline int selectFirstVoiceId(cf::CfObjectActor* speaker);
    // Whether the table has `relation` for the enemy and a speaker.
    inline bool checkRelation(cf::CfObjectActor* handle, int relation);

    cf::CfObjectActor*  mEnemy;  // 0x24
    cf::CfObjectActor*  mSpeakers[3];  // 0x28
    s16            mEnemyStrength;  // 0x34 0 weak, 1 as strong as the player, 2 strong
    s16            mCurrent;  // 0x36 index of the one who speaks
    s16            mSpeakerCount;  // 0x38
    u8             mReverseDirection;  // 0x3a they speak in reverse order
};

} // namespace cf

// Plays a line without a thread, always returns nullptr. name-guess
cf::CVS_THREAD* playEnemyBattleBeginVoice(cf::CfObjectActor* handle);
bool hasEnemyBattleBeginVoice(cf::CfObjectActor* handle);
