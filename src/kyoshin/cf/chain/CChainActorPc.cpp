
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

// Enumeration-list helpers defined in CfObjectEnumList.cpp (flat retail names).
extern "C" void* findFirstCleanObjectId(cf::CfObjEnumList* self);
extern "C" void sortEntriesByDistance(cf::CfObjEnumList* self, ml::CVec3* spot);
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

namespace cf {

// Resets the actor (base attach) and clears the chain effect link.
void CChainActorPc::attach(CChainBattleObj* obj) {
    CChainActor::attach(obj);
    chainClearTwoWords(&mEffect);
}

// Main per-frame update for chain actor PC.
// Uses multi-exit guard pattern to match retail control flow.
void CChainActorPc::update() {
    CChainBattleObj* big = unk0;
    CChainActor::update();
    if (!(unk6C & 1)) goto tail_check;
    if (isPrimary() == 0) goto state5_check;
    if (getRunKey() != 0) goto state5_check;
    setRunKey(findChainBattleActor(this));
state5_check:
    if (getCharaId() != 5) goto state6_check;
    if (((cf::CBattleState*)((u8*)big + 8))->CBattleState_isStatusActive(0xf0)) {
        if (((cf::CBattleState*)((u8*)big + 8))->CBattleState_isStatusActive(0xf0)) {
            ((void(*)(u8*, int))(*(u8***)((u8*)big + 8))[8])((u8*)big + 8, 0xf0);
        }
    }
    if (((cf::CBattleState*)((u8*)big + 8))->CBattleState_isStatusActive(0xf1)) {
        if (((cf::CBattleState*)((u8*)big + 8))->CBattleState_isStatusActive(0xf1)) {
            ((void(*)(u8*, int))(*(u8***)((u8*)big + 8))[8])((u8*)big + 8, 0xf1);
        }
    }
    {
        u8* obj = (u8*)big;
        u8* sub = *(u8**)(obj + 4);
        int v = *(int*)((int(*)(u8*))(*(u8***)sub)[12])(sub);
        if (testActorStatus(obj, &v, 0xb)) {
            v = *(int*)((int(*)(u8*))(*(u8***)sub)[12])(sub);
            if (testActorStatus(obj, &v, 0xb)) {
                ((void(*)(u8*, int))(*(u8***)sub)[8])(sub, 0xb);
            }
        }
    }
    {
        u8* obj = (u8*)big;
        float f86 = ((float(*)(u8*))(*(u8***)obj)[86])(obj);
        float f87 = ((float(*)(u8*))(*(u8***)obj)[87])(obj);
        if (f87 <= f86) {
            f87 = ((float(*)(u8*))(*(u8***)obj)[87])(obj);
            ((void(*)(u8*, float))(*(u8***)obj)[84])(obj, f87 - 1.0f);
        }
    }
state6_check:
    if (getCharaId() != 6) goto store_455a;
    if (((cf::CBattleState*)((u8*)big + 8))->CBattleState_isStatusActive(0xf8)) {
        if (((cf::CBattleState*)((u8*)big + 8))->CBattleState_isStatusActive(0xf8)) {
            ((void(*)(u8*, int))(*(u8***)((u8*)big + 8))[8])((u8*)big + 8, 0xf8);
        }
    }
store_455a:
    {
        u8* obj = (u8*)big;
        u8* sub = *(u8**)(obj + 4);
        int v = *(int*)((int(*)(u8*))(*(u8***)sub)[12])(sub);
        if (testActorStatus(obj, &v, 6)) {
            big->mField455A = 0xec;
        } else {
            big->mField455A = 0x64;
        }
    }
tail_check:
    if ((unk6C & 1) || (unk6C & 2)) {
        CChainVoiceSub* move = &big->mSub;
        float f1 = move->v35();
        if (f1 > 0.0f) {
            ColiSetMoveEnableFlag(big->mCollision44A8, 1);
        } else {
            ColiSetMoveEnableFlag(big->mCollision44A8, 0);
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
extern u8* getListB28();
extern "C" float calcBattleDamage(void* obj, void* target, void* source);

namespace cf {

// Processes chain actor damage/healing based on arg.
// Multi-exit guard pattern:
//   arg == bit  -> skip to end (base setChainMode)
//   arg == 0    -> healing/damage loop over all battle actors
//   arg != 0    -> check battle-manager flag 0xeb; may trigger chain-end vfunc
void CChainActorPc::setChainMode(u32 arg) {
    CChainBattleObj* big = unk0;
    u32 bit = unk6C & 1;
    if (arg == bit) goto done;
    if (arg == 0) goto arg0;
    // arg != 0, arg != bit: check flag and vtable state
    {
    if (((cf::CBattleState*)((u8*)big + 8))->CBattleState_isStatusActive(0xeb) != 0) {
        u8* obj = (u8*)big + 8;
        u8** vt = *(u8***)((u8*)big + 8);
        ((void(*)(u8*, int))vt[8])(obj, 0xeb);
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
        u8** vt = *(u8***)big;
        ((void(*)(u8*))vt[89])((u8*)big);
    }
    }
    goto done;
arg0:
    // arg == 0: healing/damage loop over all battle actors
    big->mField455A = 100;
    ColiSetMoveEnableFlag(big->mCollision44A8, 1);
    u8* unk0obj = (u8*)big;
    float f30;
    if (((int(*)(u8*))(*(u8***)unk0obj)[164])(unk0obj) != 0) {
        u8* param = (u8*)((int(*)(u8*))(*(u8***)unk0obj)[164])(unk0obj);
        f30 = 0.01f * (float)(s16)IdTable_SumValues((CUnkObj8025FB10*)param, 0x44);
    } else {
        f30 = 0.0f;
    }
    if (0.0f < f30) {
        if (((int(*)(u8*))(*(u8***)unk0obj)[175])(unk0obj) == 0) {
            u8* list = getListB28();
            u8* sentinel = *(u8**)(list + 4);
            u8* node = *(u8**)sentinel;
            while (node != sentinel) {
                u8* actor = *(u8**)(node + 8);
                if (actor != 0) {
                    actor = actor - 0x3e9c;
                }
                if (((int(*)(u8*))(*(u8***)actor)[175])(actor) == 0) {
                    getInstance__Q22cf14CBattleManagerFv();
                    float f31 = calcBattleDamage(0, actor, 0);
                    float dmg = f30 * ((float(*)(u8*))(*(u8***)actor)[75])(actor);
                    ((void(*)(u8*, float))(*(u8***)actor)[71])(actor, dmg * f31);
                }
                node = *(u8**)node;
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
        ColiSetMoveEnableFlag(unk0->mCollision44A8, 1);
    }
    CChainActor::setMoveLock(arg);
}
// Returns 0 while the actor is locked or the battle object carries status
// 0xF8; otherwise defers to the base check.
int CChainActorPc::checkReady(int target) {
    if (isLocked() != 0) {
        return 0;
    }
    if (((cf::CBattleState*)(&unk0->mSub8))->CBattleState_isStatusActive(0xf8) != 0) return 0;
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
    CChainBattleObj* obj = unk0;
    void* addr = obj;
    if (addr != 0) addr = &obj->mSub;
    return addr == CfGameManager::getPlayer(0);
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
    u16 value = unk0->field_3F28;
    if (value == config[1]) return 0;
    if (value == config[2]) return 1;
    if (value == config[3]) return 2;
    return 3;
}
int CChainActorPc::getCharaId() {
    int value = unk0->field_3F28;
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
        if (((cf::CBattleState*)(&unk0->mSub8))->CBattleState_isStatusActive(0xf0)) {
            return 1;
        }
        if (((cf::CBattleState*)(&unk0->mSub8))->CBattleState_isStatusActive(0xf1)) {
            return 1;
        }
        CChainBattleObj* obj = unk0;
        int id = *(int*)obj->field_04->f30();
        if (testActorStatus(obj, &id, 0xb)) {
            return 1;
        }
        obj = unk0;
        f32 cap = obj->v084();
        if (obj->v085() <= cap) {
            return 1;
        }
    }
    return 0;
}

// Stores the run key on the battle object; the primary actor also forwards
// it to the selector.
void CChainActorPc::setRunKey(int key) {
    unk0->mSub.v18(key);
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
    nw4r::math::VEC3* pos = actor->unk0->mSub.v41();
    sortEntriesByDistance(holder.get(), reinterpret_cast<ml::CVec3*>(pos));
    if (holder.get()->mPtrCount == 0) {
        return 0;
    }
    int id = (int)findFirstCleanObjectId(holder.get());
    if (getEffOwner__(findObjectById(id)) == 0) {
        return 0;
    }
    return id;
}
