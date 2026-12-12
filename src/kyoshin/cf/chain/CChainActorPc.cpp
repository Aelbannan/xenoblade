
#include "kyoshin/cf/chain/CChainActorPc.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "kyoshin/code_8025FB10.hpp"

#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CBattleManagerApi.hpp"

namespace cf { class CBattleManager; class CfObjectMove; class CfGameManager; class CChain; }

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/CfObjectEnumListApi.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"

// Enumeration-list helpers defined in CfObjectEnumList.cpp (flat retail names).
void* findObjectById(int id);
extern void* getEffOwner__(void* obj);

// Shared external declarations
extern "C" void ColiSetMoveEnableFlag(void*, int);
int findChainBattleActor(cf::CChainActorPc*);

// View of the party-gauge word inside cf::CBattleManager (+0x194, the
// UnkClass_8018C5FC sub-object head): getInstance returns void*, so the
// meter is reached through this TU-local view instead of raw u8 arithmetic.
struct BattleMeterView {
    u8 _pad00[0x194];
    int meter;
};

// Fills the party gauge to its 300 cap (the stock hasStock tests and
// clearStock empties).
void fillChainStock() {
    cf::PartyGaugeSetClamped(reinterpret_cast<cf::UnkClass_8018C5FC*>(&reinterpret_cast<BattleMeterView*>(getInstance__Q22cf14CBattleManagerFv())->meter), 0x12c);
}

// testActorStatus against the actor's current state word (the CfObjectMove
// sub-object behind CActorState +0x4, slot 0x30 getStateData).
static inline int isChainActorStatus(cf::CfObjectActor* actor, u32 flag) {
    int v = *(int*)static_cast<cf::CObjectState*>(actor->cf::CActorState::unk4)->getStateData();
    return testActorStatus(actor, &v, flag);
}

namespace cf {

// Resets the actor (base attach) and clears the chain effect link.
void CChainActorPc::attach(CfObjectActor* obj) {
    CChainActor::attach(obj);
    chainClearTwoWords(&mEffect);
}

// Main per-frame update for chain actor PC.
// Uses multi-exit guard pattern to match retail control flow.
void CChainActorPc::update() {
    CChainActor::update();
    if (!(unk6C & 1)) goto tail_check;
    if (isPrimary() == 0) goto state5_check;
    if (getRunKey() != 0) goto state5_check;
    setRunKey(findChainBattleActor(this));
state5_check:
    if (getCharaId() != 5) goto state6_check;
    if (unk0->CBattleState_isStatusActive(0xf0)) {
        if (unk0->CBattleState_isStatusActive(0xf0)) {
            unk0->CBattleState_clearStatusId(0xf0);
        }
    }
    if (unk0->CBattleState_isStatusActive(0xf1)) {
        if (unk0->CBattleState_isStatusActive(0xf1)) {
            unk0->CBattleState_clearStatusId(0xf1);
        }
    }
    if (isChainActorStatus(unk0, 0xb)) {
        if (isChainActorStatus(unk0, 0xb)) {
            static_cast<CObjectState*>(unk0->CActorState::unk4)->clearStateFlags8(0xb);
        }
    }
    {
        CfObjectActor* obj = unk0;
        f32 gauge = obj->CActorParam_getArtsGauge();
        if (obj->CActorParam_UnkVirtualFunc50() <= gauge) {
            obj = unk0;
            obj->CActorParam_setTensionPoints(obj->CActorParam_UnkVirtualFunc50() - 1.0f);
        }
    }
state6_check:
    if (getCharaId() != 6) goto store_6be;
    if (unk0->CBattleState_isStatusActive(0xf8)) {
        if (unk0->CBattleState_isStatusActive(0xf8)) {
            unk0->CBattleState_clearStatusId(0xf8);
        }
    }
store_6be:
    if (isChainActorStatus(unk0, 6)) {
        unk0->mField6BE = 0xec;
    } else {
        unk0->mField6BE = 0x64;
    }
tail_check:
    if ((unk6C & 1) || (unk6C & 2)) {
        if (0.0f < unk0->CfObject_getMoveSpeedRate()) {
            ColiSetMoveEnableFlag(unk0->_60C_region, 1);
        } else {
            ColiSetMoveEnableFlag(unk0->_60C_region, 0);
        }
    }
}
// Resets the chain effect, then the base detach.
void CChainActorPc::detach() {
    chainTeardownLinkClear(&mEffect);
    CChainActor::detach();
}

}

// External declarations used by setChainMode
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/CUIErrMesWin.hpp" // CErrMesList / getListB28 (battle-actor list)
extern "C" float calcBattleDamage(void* obj, void* target, void* source);

namespace cf {

// Processes chain actor damage/healing based on arg.
// Multi-exit guard pattern:
//   arg == bit  -> skip to end (base setChainMode)
//   arg == 0    -> healing/damage loop over all battle actors
//   arg != 0    -> check battle-manager flag 0xeb; may trigger chain-end vfunc
void CChainActorPc::setChainMode(u32 arg) {
    u32 bit = unk6C & 1;
    if (arg == bit) goto done;
    if (arg == 0) goto arg0;
    // arg != 0, arg != bit: check flag and vtable state
    {
    if (unk0->CBattleState_isStatusActive(0xeb) != 0) {
        unk0->CBattleState_clearStatusId(0xeb);
    }
    int state = getCharaId();
    int cond;
    if (state == 4) goto state4;
    cond = 0;
    goto check_cond;
state4:
    cond = (CtrlObjectParam_GetCurrentRowKey(CtrlObjectParam_GetCharEntry(4)) == 1);
check_cond:
    if (cond) {
        unk0->CActorParam_applyStoredArtsGauge();
    }
    }
    goto done;
arg0:
    // arg == 0: healing/damage loop over all battle actors
    unk0->mField6BE = 100;
    ColiSetMoveEnableFlag(unk0->_60C_region, 1);
    float f30;
    {
    CfObjectActor* obj = unk0;
    if (obj->CActorParam_getStatusTable() != 0) {
        f30 = 0.01f * (float)(s16)IdTable_SumValues((CUnkObj8025FB10*)obj->CActorParam_getStatusTable(), 0x44);
    } else {
        f30 = 0.0f;
    }
    }
    if (0.0f < f30) {
        if (unk0->CActorParam_isBattleLocked() == 0) {
            CErrMesList* list = getListB28();
            for (CErrMesListNode* node = list->sentinel->next; node != list->sentinel; node = node->next) {
                CfObjectActor* actor = static_cast<CfObjectActor*>((CfObjectMove*)node->object);
                if (actor->CActorParam_isBattleLocked() == 0) {
                    getInstance__Q22cf14CBattleManagerFv();
                    float f31 = calcBattleDamage(0, actor, 0);
                    float dmg = f30 * actor->CActorParam_getDamageScale();
                    actor->CActorParam_addHp(dmg * f31);
                }
            }
        }
    }
done:
    CChainActor::setChainMode(arg);
}
// Sets a chain actor flag and optionally resets chain field via ColiSetMoveEnableFlag
// when arg is 0 and the current bit state differs.
void CChainActorPc::setMoveLock(u32 arg) {
    u32 bit = (unk6C >> 1) & 1;
    if (arg != bit && arg == 0) {
        ColiSetMoveEnableFlag(unk0->_60C_region, 1);
    }
    CChainActor::setMoveLock(arg);
}
// Returns 0 while the actor is locked or the battle object carries status
// 0xF8; otherwise defers to the base check.
int CChainActorPc::checkReady(int target) {
    if (isLocked() != 0) {
        return 0;
    }
    if (unk0->CBattleState_isStatusActive(0xf8) != 0) return 0;
    return CChainActor::checkReady(target);
}

void CChainActorPc::bindEffect(int link, CChainActor* next, int arg) {
    chainBindEffectLink(&mEffect, link, 0xAA, (int)this, (int)next, (arg != 0) ? 0x5F : 0);
}

void CChainActorPc::makeEffect() {
    chainResolveMemberFromSrc(0xb3, (u32*)this);
}

// True when this actor's battle object is the current player
// (getPlayer(0) compared against the embedded sub-object at +0x3E9C).
int CChainActorPc::isPrimary() const {
    return static_cast<CfObjectMove*>(unk0) == CfGameManager::getPlayer(0);
}

// True once the party gauge (CBattleManager+0x194) reaches 300.
int CChainActorPc::hasStock() const {
    return reinterpret_cast<BattleMeterView*>(getInstance__Q22cf14CBattleManagerFv())->meter >= 0x12c;
}

void CChainActorPc::clearStock() const {
    PartyGaugeSetClamped(reinterpret_cast<UnkClass_8018C5FC*>(&reinterpret_cast<BattleMeterView*>(getInstance__Q22cf14CBattleManagerFv())->meter), 0);
}

// Compares the halfword at this->unk0 + 0x3f28 against the result of
// CtrlObjectParam_GetSlotTableBase() (a global config struct). Returns 0, 1, or 2 if the
// value matches fields at offsets 4, 8, or 12 respectively; returns 3
// otherwise.
int CChainActorPc::getSlotType() {
    int* config = CtrlObjectParam_GetSlotTableBase();
    u16 value = unk0->unk8C_3;
    if (value == config[1]) return 0;
    if (value == config[2]) return 1;
    if (value == config[3]) return 2;
    return 3;
}
int CChainActorPc::getCharaId() {
    int value = unk0->unk8C_3;
    if (value == 8) return 3;
    if (value == 9) return 8;
    if (value == 10) return 9;
    if (value == 11) return 10;
    if (value == 12) return 11;
    if (value == 13) return 12;
    return value;
}

// Shulk (chara 5) is locked while status 0xF0/0xF1/0xB is up or while his
// gauge (slot 0x15C) has not dropped below the cap (slot 0x158).
int CChainActorPc::isLocked() {
    if (getCharaId() == 5) {
        if (unk0->CBattleState_isStatusActive(0xf0)) {
            return 1;
        }
        if (unk0->CBattleState_isStatusActive(0xf1)) {
            return 1;
        }
        CfObjectActor* obj = unk0;
        int id = *(int*)static_cast<CObjectState*>(obj->CActorState::unk4)->getStateData();
        if (testActorStatus(obj, &id, 0xb)) {
            return 1;
        }
        obj = unk0;
        f32 gauge = obj->CActorParam_getArtsGauge();
        if (obj->CActorParam_UnkVirtualFunc50() <= gauge) {
            return 1;
        }
    }
    return 0;
}

// Stores the run key on the battle object; the primary actor also forwards
// it to the selector.
void CChainActorPc::setRunKey(int key) {
    unk0->CObjectParam_signalActionEnd(key);
    if (isPrimary() && key != 0) {
        Selector_IssueRequest(Selector_GetInstance(), 0x80000003, 0, key);
    }
}

}

// Nearest enemy (enum type 0x80000002) to the actor's battle object that
// still has an effect owner; 0 when there is none.
int findChainBattleActor(cf::CChainActorPc* actor) {
    CfEnumListHolder holder;
    startEnumObjects(holder.get(), 0x80000002, 0);
    ml::CVec3* pos = actor->unk0->CfObject_getPosVector();
    sortEntriesByDistance(holder.get(), pos);
    if (holder.get()->mPtrCount == 0) {
        return 0;
    }
    int id = (int)findFirstCleanObjectId(holder.get());
    if (getEffOwner__(findObjectById(id)) == 0) {
        return 0;
    }
    return id;
}
