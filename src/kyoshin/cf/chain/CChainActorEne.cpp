#include "kyoshin/cf/CBattleManagerApi.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/cf/CPartyGauge.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/chain/CChainActorEne.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/chain/CChainActorPc.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/ObjListAccess.hpp"

void cf::CChainActorEne::attach(cf::CfObjectActor* obj) {
    CChainActor::attach(obj);
    mEffect.clearLink();
}

// An enemy that leaves loses its chain stock.
void cf::CChainActorEne::detach() {
    clearStock();
    mEffect.teardownLink();
    CChainActor::detach();
}

// The target has to be in the battle.
int cf::CChainActorEne::checkReady(int targetId) {
    if (targetId == 0) return 0;
    cf::CfObjectActor* actor = getObjectActor(findObjectById(targetId));
    if (actor == nullptr) return 0;
    if (actor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) != 0) {
        return CChainActor::checkReady(targetId);
    }
    return 0;
}

void cf::CChainActorEne::bindEffect(int link, CChainActor* next, int withSound) {
    mEffect.bindLink(link, 0xb9, this, next, withSound != 0 ? 0x5f : 0);
}

void cf::CChainActorEne::makeEffect() {
    chainStartActorEffect(0xba, this);
}

// Whether this is the enemy that its group is listed under. Enemy 0x96B always is.
bool cf::CChainActorEne::isPrimary() const {
    cf::CfObjectEne* obj = getObjectEne(mObj);
    if (obj != nullptr) {
        if (obj == CfPopManager::getInstance()->findPartyLeader(obj)) return true;
        if (obj->mDataIndex == 0x96b) return true;
    }
    return false;
}

// Enemies of the same group chain, and so do enemies 0x96B and 0x96C.
bool cf::CChainActorEne::isChainableWith(CfObjectActor* actor) {
    if (actor->mKindFlags & cf::CfObject::KIND_ENE) {
        cf::CfObjectEne* enemy = getObjectEne(mObj);
        cf::CfObjectEne* other = getObjectEne(actor);
        if (enemy->mPopSerial == other->mPopSerial) return true;
        int isSpecial = (enemy->mDataIndex == 0x96b) || (enemy->mDataIndex == 0x96c);
        if (isSpecial) {
            int isOtherSpecial = (other->mDataIndex == 0x96b) || (other->mDataIndex == 0x96c);
            if (isOtherSpecial) return true;
        }
    }
    return false;
}

// Enemies 0x96B and 0x96C share the stock of 0x96B.
inline bool cf::CChainActorEne::isChainEneSpecial(cf::CfObjectEne* obj) {
    if (obj != nullptr) {
        return obj->mDataIndex == 0x96b || obj->mDataIndex == 0x96c;
    }
    return false;
}

// Enemy 0x96B, 0 when there is none.
inline cf::CfObjectEne* cf::CChainActorEne::findChainEneTimeline() {
    reslist<cf::CfObject*>* list = getEneObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectEne* o = getObjectEne(*it);
        if (o != nullptr && (int)o->mDataIndex == 0x96b) {
            return o;
        }
    }
    return nullptr;
}

inline cf::CfPartyInfo* cf::CChainActorEne::findChainEneActor(cf::CfObjectEne* obj) {
    if (obj != nullptr) {
        return CfPopManager::getInstance()->findParty(obj->mPopSerial);
    }
    return nullptr;
}

bool cf::CChainActorEne::hasStock() const {
    if (cf::CChainActorEne::isChainEneSpecial(getObjectEne(mObj))) {
        cf::CfPartyInfo* act = cf::CChainActorEne::findChainEneActor(cf::CChainActorEne::findChainEneTimeline());
        if (act != nullptr) return (act->mFlags & cf::CfPartyInfo::FLAG_STOCK) != 0;
    }
    cf::CfObjectEne* enemy = getObjectEne(mObj);
    if (enemy != nullptr) {
        cf::CfPartyInfo* act = CfPopManager::getInstance()->findParty(enemy->mPopSerial);
        if (act != nullptr) return (act->mFlags & cf::CfPartyInfo::FLAG_STOCK) != 0;
    }
    return false;
}

void cf::CChainActorEne::clearStock() const {
    if (cf::CChainActorEne::isChainEneSpecial(getObjectEne(mObj))) {
        cf::CfPartyInfo* act = cf::CChainActorEne::findChainEneActor(cf::CChainActorEne::findChainEneTimeline());
        if (act != nullptr) act->mFlags &= ~cf::CfPartyInfo::FLAG_STOCK;
    }
    cf::CfObjectEne* obj2 = getObjectEne(mObj);
    if (obj2 != nullptr) {
        cf::CfPartyInfo* act2 = CfPopManager::getInstance()->findParty(obj2->mPopSerial);
        if (act2 != nullptr) act2->mFlags &= ~cf::CfPartyInfo::FLAG_STOCK;
    }
}

// Order in the chain, lowest first: 0x96B, 0x96C, the head of the group, the others.
int cf::CChainActorEne::getSlotType() {
    cf::CfObjectEne* obj = getObjectEne(mObj);
    if (obj != nullptr) {
        if (obj->mDataIndex == 0x96b) return 0;
        if (obj->mDataIndex == 0x96c) return 1;
        bool v = isPrimary();
        return (v) ? 2 : 3;
    }
    return 4;
}
