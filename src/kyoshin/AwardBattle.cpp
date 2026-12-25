// Counters for the awards of battles, chains and hits. The checks of AwardLevel.cpp are another file: there the
// two counter helpers are called, here they are inlined.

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
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

u8 sSysWinLogBattleActive;       // name-guess
u8 sSysWinLogSequenceShown;      // name-guess
u8 sSysWinLogSequenceGate;       // name-guess
u32 sSysWinLogProgressCounter;   // name-guess
u8 sSysWinLogDeviceLatches[8];   // name-guess

// Adds to the counter `id`, up to 0xFFFF, unless a window has stopped the scene. Returns the counter.
u32 addAwardProgress(u32 id, u32 amount) {
    u32 n = cf::CfGameManager::getAwardCount(id);
    if (gNandTeardownFlag != 0) {
        return n;
    }
    n = n + amount;
    if (n >= 0xFFFF) {
        n = 0xFFFF;
    }
    cf::CfGameManager::setAwardCount(id, n);
    return n;
}

// Queues the scenario event id while no file event is loading and the scene
// is not frozen.
void raiseAward(u32 id) {
    bool booting = cf::CfGameManager::getStoryProgress() <= 3;
    if (!booting && gNandTeardownFlag == 0) {
        cf::CfGameManager::queueAward(id);
    }
}

// ---------------------------------------------------------------------------
void pollAwardBattleEnd() {
    if (sSysWinLogBattleActive != 0) {
        s32 count = cf::CBattleManager::getInstance()->mActorList3.size();
        if (count <= 0) {
            if (sSysWinLogSequenceShown == 0) {
                raiseAward(0xC);
            }
            // Player hit-rate window check: both sides call the same virtual.
            bool inRange;
            cf::CfObjectActor* actor = getObjectActor(cf::CfGameManager::getPlayer(0));
            if (actor != nullptr) {
                inRange = false;
                if (0.0f < actor->getHpRatio() &&
                    actor->getHpRatio() < 0.15f) {
                    inRange = true;
                }
            } else {
                inRange = false;
            }
            if (inRange) {
                raiseAward(0x3B);
            }
        }
    }
    sSysWinLogBattleActive = 0;
    sSysWinLogSequenceGate = 0;
}

// Clears the "scenario log open / state" globals to their closed values.
// ---------------------------------------------------------------------------
void resetAwardState() {
    sSysWinLogBattleActive = 0;
    sSysWinLogSequenceShown = 0;
    sSysWinLogSequenceGate = 0;
    sSysWinLogProgressCounter = 0;
}

void pollAwardBattleStart() {
    s32 partyCount = cf::CBattleManager::getInstance()->getPartyActorCount();
    if (partyCount > 0) {
        if (sSysWinLogSequenceGate != 0) {
            raiseAward(0x3A);
        }
        sSysWinLogBattleActive = 1;
    }
}

// Whether all actors of the list can act: none is locked in battle or has arts
// state 0x1d. name-guess
static inline bool areAllActorsFree() {
    reslist<cf::CfObject*>* list = getPcObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        if (static_cast<cf::CfObjectActor*>(*it)->isDead() == 0) {
            return false;
        }
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        if (actor->hasActorStatus(cf::ACTOR_STATE_REVIVE) != 0) {
            return false;
        }
    }
    return true;
}

// Counts events 0x3c and 0x57 while all actors pass.
void checkAwardOpenGate() {
    if (areAllActorsFree()) {
        u32 n = addAwardProgress(0x3c, 1);
        if (n >= 1) {
            raiseAward(0x3c);
        }
        if (n >= 0x32) {
            raiseAward(0x57);
        }
    }
}

// Counts for the awards from 0x3D on. Action 7 of character 1 and the actions 7 to 14 of character 5 do not count.
void advanceAwardOwnerLadder(cf::CfObjectActor* owner) {
    if ((owner->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return;
    }
    {
        u16 h = owner->mDataIndex;
        int base = (h == 0x8) ? 3 : h;
        int result;
        if (base != 1) {
            result = 0;
        } else {
            cf::CActParamAnimGame* p = owner->mTarget[0];
            if (p == nullptr) {
                result = 0;
            } else {
                result = (p->mInput->mActionNo == 7);
            }
        }
        if (result != 0) {
            return;
        }
    }
    // Guard 2: base==5 with the sub-state value in [7,14] forces an early
    // return.
    {
        u16 h = owner->mDataIndex;
        int base = (h == 0x8) ? 3 : h;
        int result;
        if (base != 5) {
            result = 0;
        } else {
            cf::CActParamAnimGame* p = owner->mTarget[0];
            if (p == nullptr) {
                result = 0;
            } else {
                s32 val = p->mInput->mActionNo;
                switch (val) {
                default:
                    result = 0;
                    break;
                case 7:
                case 8:
                case 9:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                    result = 1;
                    break;
                }
            }
        }
        if (result != 0) {
            return;
        }
    }
    // Bump 0x3d then close the 0x3d / 0x3e gates past their thresholds.
    u32 v = addAwardProgress(0x3d, 1);
    if (v >= 0x3E8) {
        raiseAward(0x3d);
    }
    if (v >= 0x2710) {
        raiseAward(0x3e);
    }
    if (owner == cf::CfGameManager::getPlayer(0) ||
        (owner->trailer.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_BY_CHAIN)) {
        u16 pcId = owner->mDataIndex;
        int basePcId = (pcId == cf::CHARA_FIORA_MECHON) ? cf::CHARA_FIORA : pcId;
        if (basePcId == cf::CHARA_SHULK) {
            if (addAwardProgress(0x3F, 1) >= 0x64) {
                raiseAward(0x3F);
            }
        }
        if (basePcId == cf::CHARA_REYN) {
            if (addAwardProgress(0x40, 1) >= 0x64) {
                raiseAward(0x40);
            }
        }
        if (basePcId == cf::CHARA_FIORA) {
            if (addAwardProgress(0x41, 1) >= 0x64) {
                raiseAward(0x41);
            }
        }
        if (basePcId == cf::CHARA_DUNBAN) {
            if (addAwardProgress(0x42, 1) >= 0x64) {
                raiseAward(0x42);
            }
        }
        if (basePcId == cf::CHARA_SHARLA) {
            if (addAwardProgress(0x43, 1) >= 0x64) {
                raiseAward(0x43);
            }
        }
        if (basePcId == cf::CHARA_RIKI) {
            if (addAwardProgress(0x44, 1) >= 0x64) {
                raiseAward(0x44);
            }
        }
        if (basePcId == cf::CHARA_MELIA) {
            if (addAwardProgress(0x45, 1) >= 0x64) {
                raiseAward(0x45);
            }
        }
        sSysWinLogSequenceShown = 1;
    }
}

// Awards for the damage of a hit, and counts for the awards from 0x26 and 0x38 on.
void pollAwardSequence(cf::CfObjectActor* owner, s32 value, cf::CActorMove* move) {
    if (owner->mKindFlags & cf::CfObject::KIND_PC) {
        if (value >= 0xBB8) {
            raiseAward(0x1);
        }
        if (value >= 0x61A8) {
            raiseAward(0x2);
        }
        if (value >= 0x10000 - 0x3CB0) {
            raiseAward(0x3);
        }
        if (value == 0x29A) {
            raiseAward(0x5F);
        }
        if (value == 0x309) {
            raiseAward(0x60);
        }
        if (move->mFlags[0].flags & cf::CActorMove::RESULT_CRITICAL) {
            u32 count = addAwardProgress(0x26, 1);
            if (count >= 0x32) {
                raiseAward(0x26);
            }
            if (count >= 0x5DC) {
                raiseAward(0x27);
            }
            if (count >= 0x1388) {
                raiseAward(0x28);
            }
        }

        if (owner == cf::CfGameManager::getPlayer(0) ||
            (owner->trailer.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_BY_CHAIN)) {
            if (move->mFlags[1].flags & cf::CActorMove::MOVE_FIRST_STRIKE) {
                u32 count = addAwardProgress(0x38, 1);
                if (count >= 1) {
                    raiseAward(0x38);
                }
                if (count >= 0x32) {
                    raiseAward(0x39);
                }
                if ((s32)sSysWinLogProgressCounter <= 0) {
                    sSysWinLogSequenceGate = 1;
                }
            }
        }

        if (owner == cf::CfGameManager::getPlayer(0)) {
            if (value > 0) {
                sSysWinLogSequenceShown = 1;
            }
        }
        sSysWinLogProgressCounter += 1;
    }
}

// Counts an enemy beaten by a party member.
void driveAwardCounters(cf::CActorParam* device, cf::CActorParam* other);

void driveAwardPair(cf::CfObjectActor* first, cf::CfObjectActor* second) {
    if ((first->mKindFlags & cf::CfObject::KIND_ENE) != 0 && (second->mKindFlags & cf::CfObject::KIND_PC) != 0) {
        cf::CActorParam* devOther = second->getActorParam();
        driveAwardCounters(first->getActorParam(), devOther);
    }
}

// Counts a beaten enemy for the awards from 0x04 on, by its family.
void driveAwardCounters(cf::CActorParam* device, cf::CActorParam* other) {
    u32 dev = device->getFamily();
    u32 guard = 0;

    u32 progress = addAwardProgress(0x4, 1);
    if (progress >= 0x32) {
        raiseAward(0x4);
    }
    if (progress >= 0xC8) {
        raiseAward(0x5);
    }
    if (progress >= 0x3E8) {
        raiseAward(0x6);
    }
    if (progress >= 0x1388) {
        raiseAward(0x7);
    }

    if (gmMapId != 0x16) {
        if ((dev - 1) <= 1) {
            u32 vd = addAwardProgress(0xD, 1);
            if (vd >= 0x1E) {
                raiseAward(0xD);
            }
            if (vd >= 0x64) {
                raiseAward(0xE);
            }
            if (vd >= 0xFA) {
                raiseAward(0xF);
            }
            guard = 1;
        }
        if (guard == 0) {
            u32 flags = device->mActorFlags;
            bool ok = (flags & cf::CActorParam::ACTOR_FLAG_FLIES) == 0 && (flags & cf::CActorParam::ACTOR_FLAG_SWIMS) == 0;
            if (ok) {
                u32 count = addAwardProgress(0x10, 1);
                if (count >= 0x1E) {
                    raiseAward(0x10);
                }
                if (count >= 0x64) {
                    raiseAward(0x11);
                }
                if (count >= 0xFA) {
                    raiseAward(0x12);
                }
            }
        }
        if (guard == 0) {
            if (device->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES) {
                u32 count = addAwardProgress(0x13, 1);
                if (count >= 0x1E) {
                    raiseAward(0x13);
                }
                if (count >= 0x64) {
                    raiseAward(0x14);
                }
                if (count >= 0xFA) {
                    raiseAward(0x15);
                }
            }
        }
        if ((s32)dev == 6) {
            u32 count = addAwardProgress(0x16, 1);
            if (count >= 0x1E) {
                raiseAward(0x16);
            }
            if (count >= 0x64) {
                raiseAward(0x17);
            }
        }
        if ((s32)dev == 7) {
            u32 count = addAwardProgress(0x18, 1);
            if (count >= 0x1E) {
                raiseAward(0x18);
            }
            if (count >= 0x64) {
                raiseAward(0x19);
            }
        }
        if ((s32)dev == 9) {
            u32 count = addAwardProgress(0x1A, 1);
            if (count >= 0x1E) {
                raiseAward(0x1A);
            }
            if (count >= 0x64) {
                raiseAward(0x1B);
            }
        }
        if (guard == 0) {
            if (device->mActorFlags & cf::CActorParam::ACTOR_FLAG_SWIMS) {
                if (addAwardProgress(0x1C, 1) >= 0x1E) {
                    raiseAward(0x1C);
                }
            }
        }
    }

    if (other != nullptr) {
        cf::CfObjectActor* p = other->getOwner();
        if (p == cf::CfGameManager::getPlayer(0)) {
            u32 level = device->getCurrentStats()->level;
            u32 otherLevel = other->getCurrentStats()->level;
            if (otherLevel + 5 <= level) {
                raiseAward(0x5D);
            }
            level = device->getCurrentStats()->level;
            otherLevel = other->getCurrentStats()->level;
            if (otherLevel + 10 <= level) {
                raiseAward(0x5E);
            }
        }
    }
}

// Remembers whether the enemy was dead before the hit.
void latchAwardOneShot(cf::CActorParam* device) {
    int flag = 0;
    if (device->getOwner() != nullptr &&
        (static_cast<cf::CfObjectActor*>(device->getOwner())->mKindFlags & cf::CfObject::KIND_ENE)) {
        flag = 1;
    }
    if (flag != 0) {
        sSysWinLogDeviceLatches[0] = (u8)device->isDead();
    }
}

// Counts the enemy when it has died since latchAwardOneShot.
void gateAwardDevice(cf::CActorParam* device) {
    bool flag = false;
    if (device->getOwner() != nullptr &&
        (static_cast<cf::CfObjectActor*>(device->getOwner())->mKindFlags & cf::CfObject::KIND_ENE)) {
        flag = true;
    }
    if (!flag || sSysWinLogDeviceLatches[0] != 0 ||
        device->isDead() == 0) {
        return;
    }
    driveAwardCounters(device, nullptr);
    sSysWinLogDeviceLatches[0] = 1;
}

// Like gateAwardDevice, and looks for the party member it counts for.

// The first actor of the list that is character 1 with bit 0x4000 or 0x8000 set or
// character 4 on row 1. Null when there is none. name-guess
static inline cf::CfObjectActor* findDeviceOwner() {
    reslist<cf::CfObject*>* list = getPcObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectActor* owner = static_cast<cf::CfObjectActor*>(*it);
        u16 id = owner->mDataIndex;
        int result;
        if (id == 1) {
            result = (owner->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR) != 0 ||
                (owner->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) != 0;
        } else if (id == 4) {
            result = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_DUNBAN)->getWeaponType() == 1;
        } else {
            result = 0;
        }
        if (result) {
            return owner;
        }
    }
    return nullptr;
}

void scanAwardDeviceOwners(cf::CActorParam* device) {
    bool isEnemy = device->getOwner() != nullptr &&
        (static_cast<cf::CfObjectActor*>(device->getOwner())->mKindFlags & cf::CfObject::KIND_ENE);
    if (!isEnemy || sSysWinLogDeviceLatches[0] != 0 || device->isDead() == 0) {
        return;
    }
    driveAwardCounters(device, findDeviceOwner());
    sSysWinLogDeviceLatches[0] = 1;
}

// Counts an enemy of the battle.
void gateAwardOwner(cf::CfObjectActor* owner) {
    if ((owner->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
        if (cf::CBattleManager::getInstance()->isBattleMember(owner) != 0) {
            driveAwardCounters(owner->getActorParam(), nullptr);
        }
    }
}

// Bump sequence counter 0xB once (while not paused), then close it once the
// counter passes 100.
void tickAwardCounter0B(cf::CfObjectActor* actor) {
    if ((actor->mKindFlags & cf::CfObject::KIND_PC) != 0) {
        if (addAwardProgress(0xB, 1) >= 0x64) {
            raiseAward(0xB);
        }
    }
}

void tickAwardCounter2C(s32 value) {
    if (value < 4) {
        return;
    }
    u32 seq = addAwardProgress(0x2C, 1);
    if (seq >= 0x1) {
        raiseAward(0x2C);
    }
    if (seq >= 0x32) {
        raiseAward(0x2D);
    }
    if (seq >= 0xC8) {
        raiseAward(0x2E);
    }
}

void tickAwardCounter23() {
    u32 n = addAwardProgress(0x23, 1);
    if (n >= 0xA) {
        raiseAward(0x23);
    }
    if (n >= 0x64) {
        raiseAward(0x24);
    }
    if (n >= 0x1F4) {
        raiseAward(0x25);
    }
}

void tickAwardCounter29() {
    u32 n = addAwardProgress(0x29, 1);
    if (n >= 0x1) {
        raiseAward(0x29);
    }
    if (n >= 0x64) {
        raiseAward(0x2A);
    }
    if (n >= 0x3E8) {
        raiseAward(0x2B);
    }
}

void tickAwardCounter5A() {
    u32 n = addAwardProgress(0x5A, 1);
    if (n >= 0x1) {
        raiseAward(0x5A);
    }
    if (n >= 0x12C) {
        raiseAward(0x5B);
    }
    if (n >= 0x7D0) {
        raiseAward(0x5C);
    }
}
