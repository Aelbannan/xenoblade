// The voices of the enemies who have some of their own: the table and the functions that draw from it. The name of the
// file is a guess. Taken for a file of its own: CVS_THREAD_BATTLE_MAIN.cpp calls even its small functions, and only this
// part uses the table.
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "kyoshin/cf/voice/cvsys/BmVoiceTable.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "monolib/math/Random.hpp"

// The voices of one enemy. Each pool ends with its size or before a number below 1.
// name-guess
struct EnemyVoices {
    s32 enemyId;             // 0x00 character id, 0 ends the table
    s16 battleBegin[1];       // 0x04
    s16 hit[2];      // 0x06
    s16 heavyHit[1];     // 0x0A
    s16 death[1];       // 0x0C
    s16 arts[8][2];   // 0x0E by the number of the art
    s16 hp[4];       // 0x2E below 90, 80, 50 and 20 percent
    s16 monadoHit[1];       // 0x36
    s16 visionBreak[1];       // 0x38
    s16 pad_3A;         // 0x3A
};

// 22 enemies, then the end of the table and a further empty entry. name-guess
EnemyVoices sEnemyVoices[24] = {
    { 268, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 205, 206 }, { 205, 206 }, { 205, 206 }, { 205, 206 }, { 205, 206 }, { 205, 206 }, { -1, -1 }, { -1, -1 } },
      { -1, -1, -1, -1 }, { -1 }, { -1 }, 0 },
    { 416, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 206, -1 }, { 207, -1 }, { 205, -1 }, { 208, -1 }, { 209, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 } },
      { 212, 213, -1, -1 }, { 214 }, { -1 }, 0 },
    { 417, { 211 }, { 201, 202 }, { 203 }, { 203 },
      { { 205, -1 }, { 206, -1 }, { 205, -1 }, { 208, -1 }, { 207, -1 }, { 207, -1 }, { 213, -1 }, { -1, -1 } },
      { -1, -1, 212, 204 }, { -1 }, { -1 }, 0 },
    { 905, { 211 }, { 201, 202 }, { 203 }, { 204 },
      { { 206, 208 }, { 206, 208 }, { 207, -1 }, { 205, -1 }, { 209, -1 }, { 210, -1 }, { -1, -1 }, { -1, -1 } },
      { -1, -1, 212, 213 }, { -1 }, { -1 }, 0 },
    { 1205, { 211 }, { 201, 202 }, { 203 }, { 204 },
      { { 206, 208 }, { 205, -1 }, { 208, -1 }, { 207, -1 }, { 206, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 } },
      { -1, 213, 214, 215 }, { 212 }, { -1 }, 0 },
    { 1436, { 211 }, { 201, 202 }, { 203 }, { 204 },
      { { 206, 207 }, { 208, -1 }, { 205, 208 }, { 206, -1 }, { 208, 205 }, { 209, -1 }, { 205, -1 }, { -1, -1 } },
      { -1, -1, 212, 213 }, { -1 }, { -1 }, 0 },
    { 1535, { 211 }, { 201, 202 }, { 203 }, { 204 },
      { { 209, 207 }, { 205, 208 }, { 206, -1 }, { 209, 211 }, { 212, -1 }, { 209, -1 }, { -1, -1 }, { -1, -1 } },
      { -1, -1, 214, 215 }, { -1 }, { -1 }, 0 },
    { 1622, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 207, -1 }, { 205, -1 }, { 205, -1 }, { 206, -1 }, { 205, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 } },
      { -1, -1, -1, -1 }, { -1 }, { -1 }, 0 },
    { 1914, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 205, -1 }, { 206, -1 }, { 205, -1 }, { 206, -1 }, { 205, 206 }, { 205, -1 }, { -1, -1 }, { -1, -1 } },
      { -1, -1, -1, -1 }, { -1 }, { -1 }, 0 },
    { 2115, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 209, 207 }, { 208, 205 }, { 205, 208 }, { 206, -1 }, { 205, -1 }, { 209, 207 }, { -1, -1 }, { -1, -1 } },
      { -1, -1, -1, -1 }, { -1 }, { -1 }, 0 },
    { 2116, { 212 }, { 201, 202 }, { 203 }, { 204 },
      { { 209, 207 }, { 208, 205 }, { 205, 208 }, { 206, -1 }, { 205, -1 }, { 209, 207 }, { -1, -1 }, { -1, -1 } },
      { -1, -1, 213, -1 }, { -1 }, { -1 }, 0 },
    { 2117, { 211 }, { 201, 202 }, { 203 }, { 204 },
      { { 208, -1 }, { 209, -1 }, { 205, 206 }, { 207, -1 }, { 208, -1 }, { 208, -1 }, { -1, -1 }, { -1, -1 } },
      { -1, -1, 212, 213 }, { -1 }, { -1 }, 0 },
    { 2123, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 209, -1 }, { 207, 208 }, { 206, -1 }, { 207, 205 }, { 205, 209 }, { 205, -1 }, { -1, -1 }, { -1, -1 } },
      { 212, -1, -1, -1 }, { -1 }, { -1 }, 0 },
    { 2501, { 207 }, { 201, 202 }, { 203 }, { 204 },
      { { 208, 205 }, { 208, 205 }, { 208, 205 }, { 205, 206 }, { 205, -1 }, { 207, -1 }, { 207, -1 }, { -1, -1 } },
      { -1, -1, 213, 212 }, { -1 }, { 204 }, 0 },
    { 2505, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 208, -1 }, { 208, -1 }, { 206, -1 }, { 205, 207 }, { 205, 207 }, { 206, -1 }, { 206, -1 }, { -1, -1 } },
      { 212, -1, -1, -1 }, { -1 }, { -1 }, 0 },
    { 2309, { 211 }, { 201, 202 }, { 203 }, { 204 },
      { { 207, -1 }, { 205, -1 }, { 207, -1 }, { 209, 206 }, { 210, -1 }, { 208, -1 }, { -1, -1 }, { -1, -1 } },
      { -1, 213, 214, 215 }, { -1 }, { -1 }, 0 },
    { 1316, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 205, 206 }, { 205, 206 }, { 205, 206 }, { 205, 206 }, { 205, 206 }, { 208, -1 }, { 207, -1 }, { 209, -1 } },
      { -1, 213, -1, -1 }, { -1 }, { -1 }, 0 },
    { 1317, { 212 }, { 201, 202 }, { 203 }, { 204 },
      { { 209, -1 }, { 206, 205 }, { 208, 207 }, { 207, 206 }, { 210, -1 }, { 207, -1 }, { 208, -1 }, { 209, -1 } },
      { -1, 213, 214, 215 }, { -1 }, { -1 }, 0 },
    { 2411, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 207, -1 }, { -1, -1 }, { -1, -1 }, { 206, -1 }, { -1, -1 }, { -1, -1 }, { 205, -1 }, { -1, -1 } },
      { -1, -1, -1, 213 }, { -1 }, { 212 }, 0 },
    { 2407, { 214 }, { 201, 202 }, { 203 }, { -1 },
      { { 205, 206 }, { 205, 208 }, { 209, -1 }, { 206, -1 }, { 205, 208 }, { 209, -1 }, { 208, 206 }, { 210, 207 } },
      { -1, -1, -1, -1 }, { -1 }, { -1 }, 0 },
    { 2408, { 211 }, { 201, 202 }, { 203 }, { 204 },
      { { 205, 206 }, { 205, 208 }, { 209, -1 }, { 206, -1 }, { 205, 208 }, { 209, -1 }, { 208, 206 }, { 210, 207 } },
      { -1, 212, 213, 214 }, { -1 }, { -1 }, 0 },
    { 1619, { -1 }, { 201, 202 }, { 203 }, { -1 },
      { { 211, 213 }, { 211, 213 }, { 204, -1 }, { 216, 213 }, { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 } },
      { 216, 215, -1, -1 }, { -1 }, { 216 }, 0 },
    { 0, { 0 }, { 0, 0 }, { 0 }, { 0 },
      { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
      { 0, 0, 0, 0 }, { 0 }, { 0 }, 0 },
    { 0, { 0 }, { 0, 0 }, { 0 }, { 0 },
      { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
      { 0, 0, 0, 0 }, { 0 }, { 0 }, 0 },
};

// The entry of an enemy, or null.
static __inline EnemyVoices* bmFindEntry(cf::CfObjectActor* owner) {
    int cur;
    EnemyVoices* p = sEnemyVoices;
    while ((cur = p->enemyId) != 0) {
        if (cur == (s32)owner->mDataIndex)
            return p;
        p++;
    }
    return nullptr;
}

// Draws one of the leading voices of a pool. name-guess
static inline int bmDrawVoice(const s16* pool, int size) {
    int i;
    for (i = 0; i < size && pool[i] > 0; i++) {
    }
    int n = i < 1 ? 1 : i;
    return pool[ml::math::mtRand(n)];
}

// The functions return -1 when there is no voice.
int findEnemyBattleBeginVoice(cf::CfObjectActor* owner) {
    EnemyVoices* e = bmFindEntry(owner);
    if (e == nullptr)
        return -1;
    return bmDrawVoice(e->battleBegin, 1);
}

int findEnemyHitVoice(cf::CfObjectActor* owner,
                             cf::CfObjectActor* attacker, int heavy) {
    EnemyVoices* e = bmFindEntry(owner);
    if (e == nullptr)
        return -1;

    // Shulk with one of the arts of the Monado (action 0x10 to 0x17).
    int isMonadoHit;
    if (!(attacker->mKindFlags & cf::CfObject::KIND_PC)) {
        isMonadoHit = 0;
    } else if (getVoiceMemberId(attacker) != cf::CHARA_SHULK) {
        isMonadoHit = 0;
    } else {
        int actionNo = attacker->mTarget[0]->mInput->mActionNo;
        if (actionNo < 0x10 || 0x17 < actionNo)
            isMonadoHit = 0;
        else
            isMonadoHit = 1;
    }

    if (isMonadoHit != 0) {
        s16 pick = bmDrawVoice(e->monadoHit, 1);
        if (pick > 0)
            return pick;
    }

    if (heavy != 0) {
        return bmDrawVoice(e->heavyHit, 1);
    }

    return bmDrawVoice(e->hit, 2);
}

int findEnemyDeathVoice(cf::CfObjectActor* owner) {
    EnemyVoices* e = bmFindEntry(owner);
    if (e == nullptr)
        return -1;
    return bmDrawVoice(e->death, 1);
}

// The voice of the art that the enemy uses (action 0x10 to 0x18).
int findEnemyArtsVoice(cf::CfObjectActor* owner) {
    EnemyVoices* p = bmFindEntry(owner);
    if (p == nullptr)
        return -1;

    cf::CActParamAnimGame* target = owner->mTarget[0];
    if (target == nullptr)
        return -1;
    CActInput* input = target->mInput;
    int actionNo = input->mActionNo;
    if (!(0x10 <= actionNo && actionNo <= 0x18))
        return -1;

    cf::CAttackParam* art = owner->getSelectedMove()->mArts;
    if (art == nullptr)
        return -1;

    return bmDrawVoice(p->arts[art->mIdx], 2);
}

// The voice for the share of HP that the change leaves: one for each threshold that is crossed.
int findEnemyHpVoice(cf::CfObjectActor* owner, int change) {
    EnemyVoices* p = bmFindEntry(owner);
    if (p == nullptr)
        return -1;

    float maxHp = owner->getMaxHp();
    float oldHp = owner->getHp();
    float ratio = ((float)change + oldHp) / maxHp;
    // Only thresholds between the two shares count.
    float oldRatio = owner->getHpRatio();

    int idx;
    if (ratio < 0.2f && 0.2f <= oldRatio)
        idx = 3;
    else if (ratio < 0.5f && 0.5f <= oldRatio)
        idx = 2;
    else if (ratio < 0.8f && 0.8f <= oldRatio)
        idx = 1;
    else if (ratio < 0.9f && 0.9f <= oldRatio)
        idx = 0;
    else
        idx = -1;

    if (idx < 0)
        return -1;
    if (4 <= idx)
        return -1;
    return p->hp[idx];
}

int findEnemyVisionBreakVoice(cf::CfObjectActor* owner) {
    EnemyVoices* e = bmFindEntry(owner);
    if (e == nullptr)
        return -1;
    return bmDrawVoice(e->visionBreak, 1);
}

// Whether the actor is an enemy with voices of its own.
bool hasEnemyVoices(cf::CfObjectActor* owner) {
    if (!(owner->mKindFlags & cf::CfObject::KIND_ENE))
        return false;
    return bmFindEntry(owner) != nullptr;
}
