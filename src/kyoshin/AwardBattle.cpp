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
                raiseAward(0xC);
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
                raiseAward(0x3B);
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
            raiseAward(0x3A);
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
        u32 n = addAwardProgress(0x3c, 1);
        if (n >= 1) {
            raiseAward(0x3c);
        }
        if (n >= 50) {
            raiseAward(0x57);
        }
    }
}

// Counts the arts of the party for the awards from 0x3D on, and those that the player ordered by character. Action 7 of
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
    u32 count = addAwardProgress(0x3d, 1);
    if (count >= 1000) {
        raiseAward(0x3d);
    }
    if (count >= 10000) {
        raiseAward(0x3e);
    }
    if (actor == cf::CfGameManager::getPlayer(0) ||
        (actor->mCurrentAction.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_VISION_TELL)) {
        u16 pcId = actor->mDataIndex;
        int basePcId = (pcId == cf::CHARA_FIORA_MECHON) ? cf::CHARA_FIORA : pcId;
        if (basePcId == cf::CHARA_SHULK) {
            if (addAwardProgress(0x3F, 1) >= 100) {
                raiseAward(0x3F);
            }
        }
        if (basePcId == cf::CHARA_REYN) {
            if (addAwardProgress(0x40, 1) >= 100) {
                raiseAward(0x40);
            }
        }
        if (basePcId == cf::CHARA_FIORA) {
            if (addAwardProgress(0x41, 1) >= 100) {
                raiseAward(0x41);
            }
        }
        if (basePcId == cf::CHARA_DUNBAN) {
            if (addAwardProgress(0x42, 1) >= 100) {
                raiseAward(0x42);
            }
        }
        if (basePcId == cf::CHARA_SHARLA) {
            if (addAwardProgress(0x43, 1) >= 100) {
                raiseAward(0x43);
            }
        }
        if (basePcId == cf::CHARA_RIKI) {
            if (addAwardProgress(0x44, 1) >= 100) {
                raiseAward(0x44);
            }
        }
        if (basePcId == cf::CHARA_MELIA) {
            if (addAwardProgress(0x45, 1) >= 100) {
                raiseAward(0x45);
            }
        }
        sAwardLeaderActed = 1;
    }
}

// Awards for the damage of a hit, and counts the criticals (from 0x26 on) and the first strikes (0x38).
void awardHit(cf::CfObjectActor* attacker, s32 damage, cf::CActorMove* move) {
    if (attacker->mKindFlags & cf::CfObject::KIND_PC) {
        if (damage >= 3000) {
            raiseAward(0x1);
        }
        if (damage >= 25000) {
            raiseAward(0x2);
        }
        if (damage >= 50000) {
            raiseAward(0x3);
        }
        if (damage == 666) {
            raiseAward(0x5F);
        }
        if (damage == 777) {
            raiseAward(0x60);
        }
        if (move->mFlags[0].flags & cf::CActorMove::RESULT_CRITICAL) {
            u32 count = addAwardProgress(0x26, 1);
            if (count >= 50) {
                raiseAward(0x26);
            }
            if (count >= 1500) {
                raiseAward(0x27);
            }
            if (count >= 5000) {
                raiseAward(0x28);
            }
        }

        if (attacker == cf::CfGameManager::getPlayer(0) ||
            (attacker->mCurrentAction.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_VISION_TELL)) {
            if (move->mFlags[1].flags & cf::CActorMove::MOVE_FIRST_STRIKE) {
                u32 count = addAwardProgress(0x38, 1);
                if (count >= 1) {
                    raiseAward(0x38);
                }
                if (count >= 50) {
                    raiseAward(0x39);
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

// Counts a beaten enemy for the awards from 0x04 on, and by its family; those are not counted on map 0x16. With an
// attacker (or null) also the awards for the leader beating an enemy 5 or 10 levels above him.
void countBeatenEnemy(cf::CActorParam* enemy, cf::CActorParam* attacker) {
    u32 family = enemy->getFamily();
    u32 isFamily1Or2 = 0;

    u32 beaten = addAwardProgress(0x4, 1);
    if (beaten >= 50) {
        raiseAward(0x4);
    }
    if (beaten >= 200) {
        raiseAward(0x5);
    }
    if (beaten >= 1000) {
        raiseAward(0x6);
    }
    if (beaten >= 5000) {
        raiseAward(0x7);
    }

    if (gmMapId != 0x16) {
        if ((family - 1) <= 1) {
            u32 count = addAwardProgress(0xD, 1);
            if (count >= 30) {
                raiseAward(0xD);
            }
            if (count >= 100) {
                raiseAward(0xE);
            }
            if (count >= 250) {
                raiseAward(0xF);
            }
            isFamily1Or2 = 1;
        }
        if (isFamily1Or2 == 0) {
            u32 flags = enemy->mActorFlags;
            bool walks = (flags & cf::CActorParam::ACTOR_FLAG_FLIES) == 0 && (flags & cf::CActorParam::ACTOR_FLAG_SWIMS) == 0;
            if (walks) {
                u32 count = addAwardProgress(0x10, 1);
                if (count >= 30) {
                    raiseAward(0x10);
                }
                if (count >= 100) {
                    raiseAward(0x11);
                }
                if (count >= 250) {
                    raiseAward(0x12);
                }
            }
        }
        if (isFamily1Or2 == 0) {
            if (enemy->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES) {
                u32 count = addAwardProgress(0x13, 1);
                if (count >= 30) {
                    raiseAward(0x13);
                }
                if (count >= 100) {
                    raiseAward(0x14);
                }
                if (count >= 250) {
                    raiseAward(0x15);
                }
            }
        }
        if ((s32)family == 6) {
            u32 count = addAwardProgress(0x16, 1);
            if (count >= 30) {
                raiseAward(0x16);
            }
            if (count >= 100) {
                raiseAward(0x17);
            }
        }
        if ((s32)family == 7) {
            u32 count = addAwardProgress(0x18, 1);
            if (count >= 30) {
                raiseAward(0x18);
            }
            if (count >= 100) {
                raiseAward(0x19);
            }
        }
        if ((s32)family == 9) {
            u32 count = addAwardProgress(0x1A, 1);
            if (count >= 30) {
                raiseAward(0x1A);
            }
            if (count >= 100) {
                raiseAward(0x1B);
            }
        }
        if (isFamily1Or2 == 0) {
            if (enemy->mActorFlags & cf::CActorParam::ACTOR_FLAG_SWIMS) {
                if (addAwardProgress(0x1C, 1) >= 30) {
                    raiseAward(0x1C);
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
                raiseAward(0x5D);
            }
            enemyLevel = enemy->getCurrentStats()->level;
            level = attacker->getCurrentStats()->level;
            if (level + 10 <= enemyLevel) {
                raiseAward(0x5E);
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
        if (addAwardProgress(0xB, 1) >= 100) {
            raiseAward(0xB);
        }
    }
}

// Counts the changes of the tension that set level 4 or go over four levels, upwards or downwards.
void countBigTensionChange(s32 levels) {
    if (levels < 4) {
        return;
    }
    u32 count = addAwardProgress(0x2C, 1);
    if (count >= 1) {
        raiseAward(0x2C);
    }
    if (count >= 50) {
        raiseAward(0x2D);
    }
    if (count >= 200) {
        raiseAward(0x2E);
    }
}

// Counts the party members that were helped up again.
void countRevival() {
    u32 count = addAwardProgress(0x23, 1);
    if (count >= 10) {
        raiseAward(0x23);
    }
    if (count >= 100) {
        raiseAward(0x24);
    }
    if (count >= 500) {
        raiseAward(0x25);
    }
}

// Counts the prompts at the start of a battle (CMenuZeal) that were hit in time.
void countBattleStartAffinity() {
    u32 count = addAwardProgress(0x29, 1);
    if (count >= 1) {
        raiseAward(0x29);
    }
    if (count >= 100) {
        raiseAward(0x2A);
    }
    if (count >= 1000) {
        raiseAward(0x2B);
    }
}

// Counts the prompts in the middle of a battle (CSuddenCommu) that were hit in time.
void countSuddenCommu() {
    u32 count = addAwardProgress(0x5A, 1);
    if (count >= 1) {
        raiseAward(0x5A);
    }
    if (count >= 300) {
        raiseAward(0x5B);
    }
    if (count >= 2000) {
        raiseAward(0x5C);
    }
}
