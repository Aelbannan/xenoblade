// Play awards of the battles. The checks of AwardLevel.cpp are another file: there the two counter helpers are called,
// here they are inlined.

#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include <types.h>

#include "kyoshin/CSysWinScenarioLog.hpp"
#include "kyoshin/cf/CfNandManager.hpp"
#include "kyoshin/Award.hpp"
#include "kyoshin/cf/chain/CChainActorPool.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/device/CDeviceVI.hpp"

#include <revolution/gx/GXPixel.h>
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_arcResourceAccessor.h>
#include "kyoshin/MenuUtil.hpp"

u8 sAwardInBattle;    // name-guess
u8 sAwardLeaderActed; // name-guess: the leader used an art or hit in this battle
u8 sAwardStruckFirst; // name-guess: the battle began with a strike from behind (MOVE_FIRST_STRIKE)
u32 sAwardHitCount;   // name-guess: hits of the party in this battle
u8 sAwardWasDead[8];  // name-guess: the enemy was dead before the damage; only the first byte is used

// Adds to the counter of the award `id`, up to 0xFFFF, but not while a loaded save is applied. Returns the counter.
u32 addAwardProgress(u32 id, u32 amount) {
    u32 n = cf::CfGameManager::getAwardCount(id);
    if (gNandIsApplying != 0) {
        return n;
    }
    n = n + amount;
    if (n >= 0xFFFF) {
        n = 0xFFFF;
    }
    cf::CfGameManager::setAwardCount(id, n);
    return n;
}

// Earns the award `id`. Not at the very start of the story, and not while a loaded save is applied.
void raiseAward(u32 id) {
    bool prologue = cf::CfGameManager::getStoryProgress() <= 3;
    if (!prologue && gNandIsApplying == 0) {
        cf::CfGameManager::queueAward(id);
    }
}

// The battle is over: the awards for one that the leader took no part in, and for one that he survived with less
// than 15% of his HP.
void awardBattleEnd() {
    if (sAwardInBattle != 0) {
        s32 count = cf::CBattleManager::getInstance()->mEnemyActors.size();
        if (count <= 0) {
            if (sAwardLeaderActed == 0) {
                raiseAward(AWARD_LEADER_IDLE);
            }
            bool nearlyDead;
            cf::CfObjectActor* actor = getObjectActor(cf::CfGameManager::getPlayer(0));
            if (actor != nullptr) {
                nearlyDead = false;
                if (0.0f < actor->getHpRatio() &&
                    actor->getHpRatio() < 0.15f) {
                    nearlyDead = true;
                }
            } else {
                nearlyDead = false;
            }
            if (nearlyDead) {
                raiseAward(AWARD_NEARLY_DEAD);
            }
        }
    }
    sAwardInBattle = 0;
    sAwardStruckFirst = 0;
}

void resetAwardState() {
    sAwardInBattle = 0;
    sAwardLeaderActed = 0;
    sAwardStruckFirst = 0;
    sAwardHitCount = 0;
}

// The battle has begun: the award for a first strike.
void awardBattleStart() {
    s32 partyCount = cf::CBattleManager::getInstance()->getPartyActorCount();
    if (partyCount > 0) {
        if (sAwardStruckFirst != 0) {
            raiseAward(AWARD_BATTLE_BY_FIRST_STRIKE);
        }
        sAwardInBattle = 1;
    }
}

// Whether the whole party has fallen and nobody is being revived. name-guess
static inline bool isPartyDefeated() {
    reslist<cf::CfObject*>* list = getPcObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        if (!static_cast<cf::CfObjectActor*>(*it)->isDead()) {
            return false;
        }
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        if (actor->hasActorStatus(cf::ACTOR_STATE_REVIVE)) {
            return false;
        }
    }
    return true;
}

// Counts the defeats of the party.
void countPartyDefeat() {
    if (isPartyDefeated()) {
        u32 n = addAwardProgress(AWARD_DEFEATS_1, 1);
        if (n >= 1) {
            raiseAward(AWARD_DEFEATS_1);
        }
        if (n >= 50) {
            raiseAward(AWARD_DEFEATS_50);
        }
    }
}

// Counts the arts of the party for the awards, and those that the player ordered by character. Action 7 of
// Shulk and the actions 7 to 14 of Sharla do not count.
void countArtsUse(cf::CfObjectActor* actor) {
    if ((actor->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return;
    }
    {
        u16 charaId = actor->mDataIndex;
        int baseId = (charaId == cf::CHARA_FIORA_MECHON) ? cf::CHARA_FIORA : charaId;
        int isExcluded;
        if (baseId != cf::CHARA_SHULK) {
            isExcluded = 0;
        } else {
            cf::CActParamAnimGame* anim = actor->mTarget[0];
            if (anim == nullptr) {
                isExcluded = 0;
            } else {
                isExcluded = (anim->mInput->mActionNo == 7);
            }
        }
        if (isExcluded != 0) {
            return;
        }
    }
    {
        u16 charaId = actor->mDataIndex;
        int baseId = (charaId == cf::CHARA_FIORA_MECHON) ? cf::CHARA_FIORA : charaId;
        int isExcluded;
        if (baseId != cf::CHARA_SHARLA) {
            isExcluded = 0;
        } else {
            cf::CActParamAnimGame* anim = actor->mTarget[0];
            if (anim == nullptr) {
                isExcluded = 0;
            } else {
                s32 actionNo = anim->mInput->mActionNo;
                switch (actionNo) {
                default:
                    isExcluded = 0;
                    break;
                case 7:
                case 8:
                case 9:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                    isExcluded = 1;
                    break;
                }
            }
        }
        if (isExcluded != 0) {
            return;
        }
    }
    u32 count = addAwardProgress(AWARD_ARTS_1000, 1);
    if (count >= 1000) {
        raiseAward(AWARD_ARTS_1000);
    }
    if (count >= 10000) {
        raiseAward(AWARD_ARTS_10000);
    }
    if (actor == cf::CfGameManager::getPlayer(0) ||
        (actor->mCurrentAction.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_VISION_TELL)) {
        u16 pcId = actor->mDataIndex;
        int basePcId = (pcId == cf::CHARA_FIORA_MECHON) ? cf::CHARA_FIORA : pcId;
        if (basePcId == cf::CHARA_SHULK) {
            if (addAwardProgress(AWARD_ARTS_SHULK, 1) >= 100) {
                raiseAward(AWARD_ARTS_SHULK);
            }
        }
        if (basePcId == cf::CHARA_REYN) {
            if (addAwardProgress(AWARD_ARTS_REYN, 1) >= 100) {
                raiseAward(AWARD_ARTS_REYN);
            }
        }
        if (basePcId == cf::CHARA_FIORA) {
            if (addAwardProgress(AWARD_ARTS_FIORA, 1) >= 100) {
                raiseAward(AWARD_ARTS_FIORA);
            }
        }
        if (basePcId == cf::CHARA_DUNBAN) {
            if (addAwardProgress(AWARD_ARTS_DUNBAN, 1) >= 100) {
                raiseAward(AWARD_ARTS_DUNBAN);
            }
        }
        if (basePcId == cf::CHARA_SHARLA) {
            if (addAwardProgress(AWARD_ARTS_SHARLA, 1) >= 100) {
                raiseAward(AWARD_ARTS_SHARLA);
            }
        }
        if (basePcId == cf::CHARA_RIKI) {
            if (addAwardProgress(AWARD_ARTS_RIKI, 1) >= 100) {
                raiseAward(AWARD_ARTS_RIKI);
            }
        }
        if (basePcId == cf::CHARA_MELIA) {
            if (addAwardProgress(AWARD_ARTS_MELIA, 1) >= 100) {
                raiseAward(AWARD_ARTS_MELIA);
            }
        }
        sAwardLeaderActed = 1;
    }
}

// Awards for the damage of a hit, and counts the criticals and the first strikes.
void awardHit(cf::CfObjectActor* attacker, s32 damage, cf::CActorMove* move) {
    if (attacker->mKindFlags & cf::CfObject::KIND_PC) {
        if (damage >= 3000) {
            raiseAward(AWARD_HIT_3000);
        }
        if (damage >= 25000) {
            raiseAward(AWARD_HIT_25000);
        }
        if (damage >= 50000) {
            raiseAward(AWARD_HIT_50000);
        }
        if (damage == 666) {
            raiseAward(AWARD_HIT_666);
        }
        if (damage == 777) {
            raiseAward(AWARD_HIT_777);
        }
        if (move->mFlags[0].flags & cf::CActorMove::RESULT_CRITICAL) {
            u32 count = addAwardProgress(AWARD_CRITICALS_50, 1);
            if (count >= 50) {
                raiseAward(AWARD_CRITICALS_50);
            }
            if (count >= 1500) {
                raiseAward(AWARD_CRITICALS_1500);
            }
            if (count >= 5000) {
                raiseAward(AWARD_CRITICALS_5000);
            }
        }

        if (attacker == cf::CfGameManager::getPlayer(0) ||
            (attacker->mCurrentAction.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_VISION_TELL)) {
            if (move->mFlags[1].flags & cf::CActorMove::MOVE_FIRST_STRIKE) {
                u32 count = addAwardProgress(AWARD_FIRST_STRIKES_1, 1);
                if (count >= 1) {
                    raiseAward(AWARD_FIRST_STRIKES_1);
                }
                if (count >= 50) {
                    raiseAward(AWARD_FIRST_STRIKES_50);
                }
                if ((s32)sAwardHitCount <= 0) {
                    sAwardStruckFirst = 1;
                }
            }
        }

        if (attacker == cf::CfGameManager::getPlayer(0)) {
            if (damage > 0) {
                sAwardLeaderActed = 1;
            }
        }
        sAwardHitCount += 1;
    }
}

void countBeatenEnemy(cf::CActorParam* enemy, cf::CActorParam* attacker);

// Counts an enemy beaten by a party member.
void awardEnemyBeaten(cf::CfObjectActor* enemy, cf::CfObjectActor* attacker) {
    if ((enemy->mKindFlags & cf::CfObject::KIND_ENE) != 0 && (attacker->mKindFlags & cf::CfObject::KIND_PC) != 0) {
        cf::CActorParam* attackerParam = attacker->getActorParam();
        countBeatenEnemy(enemy->getActorParam(), attackerParam);
    }
}

// Counts a beaten enemy, and once more by its family; those are not counted on map 0x16. With an
// attacker (or null) also the awards for the leader beating an enemy 5 or 10 levels above him.
void countBeatenEnemy(cf::CActorParam* enemy, cf::CActorParam* attacker) {
    u32 family = enemy->getFamily();
    u32 isFamily1Or2 = 0;

    u32 beaten = addAwardProgress(AWARD_BEATEN_50, 1);
    if (beaten >= 50) {
        raiseAward(AWARD_BEATEN_50);
    }
    if (beaten >= 200) {
        raiseAward(AWARD_BEATEN_200);
    }
    if (beaten >= 1000) {
        raiseAward(AWARD_BEATEN_1000);
    }
    if (beaten >= 5000) {
        raiseAward(AWARD_BEATEN_5000);
    }

    if (gmMapId != 0x16) {
        if ((family - 1) <= 1) {
            u32 count = addAwardProgress(AWARD_FAMILY_1_2_30, 1);
            if (count >= 30) {
                raiseAward(AWARD_FAMILY_1_2_30);
            }
            if (count >= 100) {
                raiseAward(AWARD_FAMILY_1_2_100);
            }
            if (count >= 250) {
                raiseAward(AWARD_FAMILY_1_2_250);
            }
            isFamily1Or2 = 1;
        }
        if (isFamily1Or2 == 0) {
            u32 flags = enemy->mActorFlags;
            bool walks = (flags & cf::CActorParam::ACTOR_FLAG_FLIES) == 0 && (flags & cf::CActorParam::ACTOR_FLAG_SWIMS) == 0;
            if (walks) {
                u32 count = addAwardProgress(AWARD_WALKERS_30, 1);
                if (count >= 30) {
                    raiseAward(AWARD_WALKERS_30);
                }
                if (count >= 100) {
                    raiseAward(AWARD_WALKERS_100);
                }
                if (count >= 250) {
                    raiseAward(AWARD_WALKERS_250);
                }
            }
        }
        if (isFamily1Or2 == 0) {
            if (enemy->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES) {
                u32 count = addAwardProgress(AWARD_FLIERS_30, 1);
                if (count >= 30) {
                    raiseAward(AWARD_FLIERS_30);
                }
                if (count >= 100) {
                    raiseAward(AWARD_FLIERS_100);
                }
                if (count >= 250) {
                    raiseAward(AWARD_FLIERS_250);
                }
            }
        }
        if ((s32)family == 6) {
            u32 count = addAwardProgress(AWARD_FAMILY_6_30, 1);
            if (count >= 30) {
                raiseAward(AWARD_FAMILY_6_30);
            }
            if (count >= 100) {
                raiseAward(AWARD_FAMILY_6_100);
            }
        }
        if ((s32)family == 7) {
            u32 count = addAwardProgress(AWARD_FAMILY_7_30, 1);
            if (count >= 30) {
                raiseAward(AWARD_FAMILY_7_30);
            }
            if (count >= 100) {
                raiseAward(AWARD_FAMILY_7_100);
            }
        }
        if ((s32)family == 9) {
            u32 count = addAwardProgress(AWARD_FAMILY_9_30, 1);
            if (count >= 30) {
                raiseAward(AWARD_FAMILY_9_30);
            }
            if (count >= 100) {
                raiseAward(AWARD_FAMILY_9_100);
            }
        }
        if (isFamily1Or2 == 0) {
            if (enemy->mActorFlags & cf::CActorParam::ACTOR_FLAG_SWIMS) {
                if (addAwardProgress(AWARD_SWIMMERS_30, 1) >= 30) {
                    raiseAward(AWARD_SWIMMERS_30);
                }
            }
        }
    }

    if (attacker != nullptr) {
        cf::CfObjectActor* owner = attacker->getOwner();
        if (owner == cf::CfGameManager::getPlayer(0)) {
            u32 enemyLevel = enemy->getCurrentStats()->level;
            u32 level = attacker->getCurrentStats()->level;
            if (level + 5 <= enemyLevel) {
                raiseAward(AWARD_ABOVE_LEVEL_5);
            }
            enemyLevel = enemy->getCurrentStats()->level;
            level = attacker->getCurrentStats()->level;
            if (level + 10 <= enemyLevel) {
                raiseAward(AWARD_ABOVE_LEVEL_10);
            }
        }
    }
}

// Remembers whether the enemy was dead before the hit.
void noteEnemyDeadBefore(cf::CActorParam* enemy) {
    int isEnemy = 0;
    if (enemy->getOwner() != nullptr &&
        (static_cast<cf::CfObjectActor*>(enemy->getOwner())->mKindFlags & cf::CfObject::KIND_ENE)) {
        isEnemy = 1;
    }
    if (isEnemy != 0) {
        sAwardWasDead[0] = (u8)enemy->isDead();
    }
}

// Counts the enemy when it has died since noteEnemyDeadBefore, from the damage of a status. Nobody is the attacker.
void countEnemyDeath(cf::CActorParam* enemy) {
    bool isEnemy = false;
    if (enemy->getOwner() != nullptr &&
        (static_cast<cf::CfObjectActor*>(enemy->getOwner())->mKindFlags & cf::CfObject::KIND_ENE)) {
        isEnemy = true;
    }
    if (!isEnemy || sAwardWasDead[0] != 0 ||
        !enemy->isDead()) {
        return;
    }
    countBeatenEnemy(enemy, nullptr);
    sAwardWasDead[0] = 1;
}

// The first party member that pierces armour: Shulk under one of those Monado arts, or Dunban with a weapon of type 1.
// Null when there is none. name-guess
static inline cf::CfObjectActor* findArmourPiercer() {
    reslist<cf::CfObject*>* list = getPcObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectActor* member = static_cast<cf::CfObjectActor*>(*it);
        u16 charaId = member->mDataIndex;
        int pierces;
        if (charaId == cf::CHARA_SHULK) {
            pierces = (member->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR) != 0 ||
                (member->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) != 0;
        } else if (charaId == cf::CHARA_DUNBAN) {
            pierces = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_DUNBAN)->getWeaponType() == 1;
        } else {
            pierces = 0;
        }
        if (pierces) {
            return member;
        }
    }
    return nullptr;
}

// Like countEnemyDeath for the damage that a hit adds (BATTLE_STATUS_ADDED_DAMAGE). It counts for the member that
// pierces armour.
void countEnemyDeathByAddedDamage(cf::CActorParam* enemy) {
    bool isEnemy = enemy->getOwner() != nullptr &&
        (static_cast<cf::CfObjectActor*>(enemy->getOwner())->mKindFlags & cf::CfObject::KIND_ENE);
    if (!isEnemy || sAwardWasDead[0] != 0 || !enemy->isDead()) {
        return;
    }
    countBeatenEnemy(enemy, findArmourPiercer());
    sAwardWasDead[0] = 1;
}

// Counts an enemy of the battle that a harmful ground has killed.
void countEnemyFallDeath(cf::CfObjectActor* enemy) {
    if ((enemy->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
        if (cf::CBattleManager::getInstance()->isBattleMember(enemy)) {
            countBeatenEnemy(enemy->getActorParam(), nullptr);
        }
    }
}

// Counts the attacks of the party that miss.
void countMissedAttack(cf::CfObjectActor* attacker) {
    if ((attacker->mKindFlags & cf::CfObject::KIND_PC) != 0) {
        if (addAwardProgress(AWARD_MISSES_100, 1) >= 100) {
            raiseAward(AWARD_MISSES_100);
        }
    }
}

// Counts the changes of the tension that set level 4 or go over four levels, upwards or downwards.
void countBigTensionChange(s32 levels) {
    if (levels < 4) {
        return;
    }
    u32 count = addAwardProgress(AWARD_BIG_TENSION_1, 1);
    if (count >= 1) {
        raiseAward(AWARD_BIG_TENSION_1);
    }
    if (count >= 50) {
        raiseAward(AWARD_BIG_TENSION_50);
    }
    if (count >= 200) {
        raiseAward(AWARD_BIG_TENSION_200);
    }
}

// Counts the party members that were helped up again.
void countRevival() {
    u32 count = addAwardProgress(AWARD_REVIVALS_10, 1);
    if (count >= 10) {
        raiseAward(AWARD_REVIVALS_10);
    }
    if (count >= 100) {
        raiseAward(AWARD_REVIVALS_100);
    }
    if (count >= 500) {
        raiseAward(AWARD_REVIVALS_500);
    }
}

// Counts the prompts at the start of a battle (CMenuZeal) that were hit in time.
void countBattleStartAffinity() {
    u32 count = addAwardProgress(AWARD_BATTLE_STARTS_1, 1);
    if (count >= 1) {
        raiseAward(AWARD_BATTLE_STARTS_1);
    }
    if (count >= 100) {
        raiseAward(AWARD_BATTLE_STARTS_100);
    }
    if (count >= 1000) {
        raiseAward(AWARD_BATTLE_STARTS_1000);
    }
}

// Counts the prompts in the middle of a battle (CSuddenCommu) that were hit in time.
void countSuddenCommu() {
    u32 count = addAwardProgress(AWARD_SUDDEN_COMMUS_1, 1);
    if (count >= 1) {
        raiseAward(AWARD_SUDDEN_COMMUS_1);
    }
    if (count >= 300) {
        raiseAward(AWARD_SUDDEN_COMMUS_300);
    }
    if (count >= 2000) {
        raiseAward(AWARD_SUDDEN_COMMUS_2000);
    }
}
