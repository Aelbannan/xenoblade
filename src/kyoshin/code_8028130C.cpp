// Counters for the awards of battles, chains and hits. The checks of code_80283188.cpp are another file: there the
// two counter helpers are called, here they are inlined.

#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include <types.h>

#include "kyoshin/CSysWinScenarioLog.hpp"
#include "kyoshin/code_8028130C.hpp"
#include "kyoshin/cf/chain/CChainActorPool.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActParamAnimForeign.hpp"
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
            if (actor != 0) {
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
        if (actor->hasActorStatus(0x1d) != 0) {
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
            if (p == 0) {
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
            if (p == 0) {
                result = 0;
            } else {
                s32 val = (s32)p->mInput->mActionNo;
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
        (owner->trailer.entry.flags & 0x1000)) {
        u16 h3 = owner->mDataIndex;
        int base3 = (h3 == 0x8) ? 3 : h3;
        if (base3 == 1) {
            if (addAwardProgress(0x3F, 1) >= 0x64) {
                raiseAward(0x3F);
            }
        }
        if (base3 == 2) {
            if (addAwardProgress(0x40, 1) >= 0x64) {
                raiseAward(0x40);
            }
        }
        if (base3 == 3) {
            if (addAwardProgress(0x41, 1) >= 0x64) {
                raiseAward(0x41);
            }
        }
        if (base3 == 4) {
            if (addAwardProgress(0x42, 1) >= 0x64) {
                raiseAward(0x42);
            }
        }
        if (base3 == 5) {
            if (addAwardProgress(0x43, 1) >= 0x64) {
                raiseAward(0x43);
            }
        }
        if (base3 == 6) {
            if (addAwardProgress(0x44, 1) >= 0x64) {
                raiseAward(0x44);
            }
        }
        if (base3 == 7) {
            if (addAwardProgress(0x45, 1) >= 0x64) {
                raiseAward(0x45);
            }
        }
        sSysWinLogSequenceShown = 1;
    }
}

// Awards for the damage of a hit, and counts for the awards from 0x26 and 0x38 on.
void pollAwardSequence(cf::CfObjectActor* owner, s32 value, cf::CActorMove* arg) {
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
        if (arg->mFlags[0].flags & 0x100) {
            u32 v26 = addAwardProgress(0x26, 1);
            if (v26 >= 0x32) {
                raiseAward(0x26);
            }
            if (v26 >= 0x5DC) {
                raiseAward(0x27);
            }
            if (v26 >= 0x1388) {
                raiseAward(0x28);
            }
        }

        if (owner == cf::CfGameManager::getPlayer(0) ||
            (owner->trailer.entry.flags & 0x1000)) {
            if (arg->mFlags[1].flags & 0x2) {
                u32 v38 = addAwardProgress(0x38, 1);
                if (v38 >= 1) {
                    raiseAward(0x38);
                }
                if (v38 >= 0x32) {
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

    u32 v4 = addAwardProgress(0x4, 1);
    if (v4 >= 0x32) {
        raiseAward(0x4);
    }
    if (v4 >= 0xC8) {
        raiseAward(0x5);
    }
    if (v4 >= 0x3E8) {
        raiseAward(0x6);
    }
    if (v4 >= 0x1388) {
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
            int ok = 0;
            if ((flags & 0x100) == 0) {
                if ((flags & 0x10000) == 0) {
                    ok = 1;
                }
            }
            if (ok != 0) {
                u32 v10 = addAwardProgress(0x10, 1);
                if (v10 >= 0x1E) {
                    raiseAward(0x10);
                }
                if (v10 >= 0x64) {
                    raiseAward(0x11);
                }
                if (v10 >= 0xFA) {
                    raiseAward(0x12);
                }
            }
        }
        if (guard == 0) {
            if (device->mActorFlags & 0x100) {
                u32 v13 = addAwardProgress(0x13, 1);
                if (v13 >= 0x1E) {
                    raiseAward(0x13);
                }
                if (v13 >= 0x64) {
                    raiseAward(0x14);
                }
                if (v13 >= 0xFA) {
                    raiseAward(0x15);
                }
            }
        }
        if ((s32)dev == 6) {
            u32 v16 = addAwardProgress(0x16, 1);
            if (v16 >= 0x1E) {
                raiseAward(0x16);
            }
            if (v16 >= 0x64) {
                raiseAward(0x17);
            }
        }
        if ((s32)dev == 7) {
            u32 v18 = addAwardProgress(0x18, 1);
            if (v18 >= 0x1E) {
                raiseAward(0x18);
            }
            if (v18 >= 0x64) {
                raiseAward(0x19);
            }
        }
        if ((s32)dev == 9) {
            u32 v1a = addAwardProgress(0x1A, 1);
            if (v1a >= 0x1E) {
                raiseAward(0x1A);
            }
            if (v1a >= 0x64) {
                raiseAward(0x1B);
            }
        }
        if (guard == 0) {
            if (device->mActorFlags & 0x10000) {
                u32 v1c = addAwardProgress(0x1C, 1);
                if (v1c >= 0x1E) {
                    raiseAward(0x1C);
                }
            }
        }
    }

    if (other != 0) {
        cf::CfObjectActor* p = other->getOwner();
        if (p == cf::CfGameManager::getPlayer(0)) {
            u32 a0 = device->getCurrentStats()->level;
            u32 b0 = other->getCurrentStats()->level;
            if (b0 + 5 <= a0) {
                raiseAward(0x5D);
            }
            a0 = device->getCurrentStats()->level;
            b0 = other->getCurrentStats()->level;
            if (b0 + 10 <= a0) {
                raiseAward(0x5E);
            }
        }
    }
}

// Remembers whether the enemy was dead before the hit.
void latchAwardOneShot(cf::CActorParam* device) {
    int flag = 0;
    if (device->getOwner() != 0 &&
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
    if (device->getOwner() != 0 &&
        (static_cast<cf::CfObjectActor*>(device->getOwner())->mKindFlags & cf::CfObject::KIND_ENE)) {
        flag = true;
    }
    if (flag == false || sSysWinLogDeviceLatches[0] != 0 ||
        device->isDead() == 0) {
        return;
    }
    driveAwardCounters(device, 0);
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
            result = (owner->mActorFlags & 0x4000) != 0 || (owner->mActorFlags & 0x8000) != 0;
        } else if (id == 4) {
            result = cf::CtrlObjectParamWork::getCharEntry(4)->getCurrentRowKey() == 1;
        } else {
            result = 0;
        }
        if (result) {
            return owner;
        }
    }
    return 0;
}

void scanAwardDeviceOwners(cf::CActorParam* device) {
    int flag = 0;
    if (device->getOwner() != 0 &&
        (static_cast<cf::CfObjectActor*>(device->getOwner())->mKindFlags & cf::CfObject::KIND_ENE)) {
        flag = 1;
    }
    if (flag == 0 || sSysWinLogDeviceLatches[0] != 0 ||
        device->isDead() == 0) {
        return;
    }
    driveAwardCounters(device, findDeviceOwner());
    sSysWinLogDeviceLatches[0] = 1;
}

// Counts an enemy of the battle.
void gateAwardOwner(cf::CfObjectActor* owner) {
    if ((owner->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
        if (cf::CBattleManager::getInstance()->listHasValue(owner) != 0) {
            driveAwardCounters(owner->getActorParam(), 0);
        }
    }
}

// Bump sequence counter 0xB once (while not paused), then close it once the
// counter passes 100.
void tickAwardCounter0B(cf::CfObjectActor* actor) {
    if ((actor->mKindFlags & cf::CfObject::KIND_PC) != 0) {
        u32 n = addAwardProgress(0xB, 1);
        if (n >= 0x64) {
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
