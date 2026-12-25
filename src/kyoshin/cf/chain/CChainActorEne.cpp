#include "kyoshin/cf/CBattleManagerApi.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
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

// The target has to be in one of the states of 0x803.
int cf::CChainActorEne::checkReady(int arg) {
    if (arg == 0) return 0;
    cf::CfObjectActor* actor = MapFx_ResolveOwner(findObjectById(arg));
    if (actor == 0) return 0;
    if (actor->hasActorStatus(0x803) != 0) {
        return CChainActor::checkReady(arg);
    }
    return 0;
}

void cf::CChainActorEne::bindEffect(int link, CChainActor* next, int arg) {
    mEffect.bindLink(link, 0xb9, this, next, arg != 0 ? 0x5f : 0);
}

void cf::CChainActorEne::makeEffect() {
    chainResolveMemberFromSrc(0xba, this);
}

// Whether this is the enemy that its group is listed under. Enemy 0x96B always is.
int cf::CChainActorEne::isPrimary() const {
    cf::CfObjectEne* obj = getEffOwner__(mObj);
    if (obj != 0) {
        if (obj == CPartsChange_GetManager()->findPartyLeader(obj)) return 1;
        if (obj->mDataIndex == 0x96b) return 1;
    }
    return 0;
}

// Enemies of the same group chain, and so do enemies 0x96B and 0x96C.
int cf::CChainActorEne::isChainableWith(CfObjectActor* arg2) {
    if (arg2->mKindFlags & cf::CfObject::KIND_ENE) {
        cf::CfObject* a1 = mObj;
        cf::CfObjectEne* e1 = getEffOwner__(a1);
        cf::CfObjectEne* e2 = getEffOwner__(arg2);
        if (e1->mPopSerial == e2->mPopSerial) return 1;
        int s1 = (e1->mDataIndex == 0x96b) || (e1->mDataIndex == 0x96c);
        if (s1) {
            int s2 = (e2->mDataIndex == 0x96b) || (e2->mDataIndex == 0x96c);
            if (s2) return 1;
        }
    }
    return 0;
}

// Enemies 0x96B and 0x96C share the stock of 0x96B.
inline bool cf::CChainActorEne::isChainEneSpecial(cf::CfObjectEne* obj) {
    if (obj != 0) {
        return obj->mDataIndex == 0x96b || obj->mDataIndex == 0x96c;
    }
    return false;
}

// Enemy 0x96B, 0 when there is none.
inline cf::CfObjectEne* cf::CChainActorEne::findChainEneTimeline() {
    reslist<cf::CfObject*>* list = getEneObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectEne* o = getEffOwner__(*it);
        if (o != 0 && (int)o->mDataIndex == 0x96b) {
            return o;
        }
    }
    return 0;
}

inline cf::CfPartyInfo* cf::CChainActorEne::findChainEneActor(cf::CfObjectEne* obj) {
    if (obj != 0) {
        return CPartsChange_GetManager()->findParty(obj->mPopSerial);
    }
    return 0;
}

int cf::CChainActorEne::hasStock() const {
    cf::CfObject* a0 = mObj;
    if (cf::CChainActorEne::isChainEneSpecial(getEffOwner__(a0))) {
        cf::CfPartyInfo* act = cf::CChainActorEne::findChainEneActor(cf::CChainActorEne::findChainEneTimeline());
        if (act != 0) return (act->mFlags >> 1) & 1;
    }
    cf::CfObject* a2 = mObj;
    cf::CfObjectEne* o2 = getEffOwner__(a2);
    if (o2 != 0) {
        cf::CfPartyInfo* act = CPartsChange_GetManager()->findParty(o2->mPopSerial);
        if (act != 0) return (act->mFlags >> 1) & 1;
    }
    return 0;
}

void cf::CChainActorEne::clearStock() const {
    cf::CfObject* a1 = mObj;
    if (cf::CChainActorEne::isChainEneSpecial(getEffOwner__(a1))) {
        cf::CfPartyInfo* act = cf::CChainActorEne::findChainEneActor(cf::CChainActorEne::findChainEneTimeline());
        if (act != 0) act->mFlags &= ~cf::CfPartyInfo::FLAG_STOCK;
    }
    cf::CfObject* a2 = mObj;
    cf::CfObjectEne* obj2 = getEffOwner__(a2);
    if (obj2 != 0) {
        cf::CfPartyInfo* act2 = CPartsChange_GetManager()->findParty(obj2->mPopSerial);
        if (act2 != 0) act2->mFlags &= ~cf::CfPartyInfo::FLAG_STOCK;
    }
}

// Order in the chain, lowest first: 0x96B, 0x96C, the head of the group, the others.
int cf::CChainActorEne::getSlotType() {
    cf::CfObject* addr = mObj;
    cf::CfObjectEne* obj = getEffOwner__(addr);
    if (obj != 0) {
        if (obj->mDataIndex == 0x96b) return 0;
        if (obj->mDataIndex == 0x96c) return 1;
        int v = isPrimary();
        // 3 when hook false, 2 when true - a small-constant ternary if-converts
        // to MWCC's branchless neg/or/srawi/addi (sign mask of v plus 3).
        return (v != 0) ? 2 : 3;
    }
    return 4;
}
