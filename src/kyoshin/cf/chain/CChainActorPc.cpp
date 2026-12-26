
#include "kyoshin/cf/chain/CChainActorPc.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/CPartyGauge.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"

#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"

namespace cf { class CBattleManager; class CfObjectMove; class CfGameManager; class CChain; }

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/ObjListAccess.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"


// Fills the party gauge to 300, enough for a chain.
void fillChainStock() {
    cf::CBattleManager::getInstance()->mPartyGauge.setClamped(0x12c);
}

namespace cf {

void CChainActorPc::attach(CfObjectActor* obj) {
    CChainActor::attach(obj);
    mEffect.clearLink();
}

// Per-frame update of a party member in the chain.
void CChainActorPc::update() {
    CChainActor::update();
    if (mFlags & CHAIN_ACTOR_IN_CHAIN) {
        if (isPrimary() && getTargetId() == 0) {
            setTargetId(findNearestEnemyId());
        }
        if (getCharaId() == cf::CHARA_SHARLA) {
            if (mObj->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE)) {
                if (mObj->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE)) {
                    mObj->clearStatusId(cf::BATTLE_STATUS_REGENERATION_STANCE);
                }
            }
            if (mObj->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS)) {
                if (mObj->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS)) {
                    mObj->clearStatusId(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS);
                }
            }
            if (mObj->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS)) {
                if (mObj->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS)) {
                    mObj->mObjectState->clearObjState(cf::ACTOR_STATE_TALENT_ARTS);
                }
            }
            CfObjectActor* obj = mObj;
            f32 gauge = obj->getTp();
            if (obj->getMaxTp() <= gauge) {
                obj = mObj;
                obj->setTp(obj->getMaxTp() - 1.0f);
            }
        }
        if (getCharaId() == cf::CHARA_RIKI) {
            if (mObj->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD)) {
                if (mObj->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD)) {
                    mObj->clearStatusId(cf::BATTLE_STATUS_PLAY_DEAD);
                }
            }
        }
        if (mObj->hasActorStatus(cf::ACTOR_STATE_BATTLE)) {
            mObj->mColi.mLevel = 0xec;
        } else {
            mObj->mColi.mLevel = 0x64;
        }
    }
    if ((mFlags & CHAIN_ACTOR_IN_CHAIN) || (mFlags & CHAIN_ACTOR_HELD)) {
        if (0.0f < mObj->getActSpeed()) {
            mObj->mColi.setEnabled(1);
        } else {
            mObj->mColi.setEnabled(0);
        }
    }
}
void CChainActorPc::detach() {
    mEffect.teardownLink();
    CChainActor::detach();
}

}

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/ObjListAccess.hpp"

namespace cf {

// Going in fills the talent gauge of Dunban when row 1 of his skill tree is chosen; going out heals the party by
// the share of status rate 0x44.
void CChainActorPc::setChainMode(u32 enable) {
    u32 bit = mFlags & CHAIN_ACTOR_IN_CHAIN;
    if (enable != bit) {
        if (enable != 0) {
            if (mObj->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE)) {
                mObj->clearStatusId(cf::BATTLE_STATUS_GUARD_STANCE);
            }
            if (getCharaId() != cf::CHARA_DUNBAN ? false : (CtrlObjectParamWork::getCharEntry(cf::CHARA_DUNBAN)->getWeaponType() == 1)) {
                mObj->fillTp();
            }
        } else {
            mObj->mColi.mLevel = 100;
            mObj->mColi.setEnabled(1);
            float healRate = getActorStatusRate(mObj, 0x44);
            if (0.0f < healRate) {
                if (!mObj->isDead()) {
                    reslist<CfObject*>* list = getPcObjList();
                    for (reslist<CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                        CfObjectActor* actor = static_cast<CfObjectActor*>(*it);
                        if (!actor->isDead()) {
                            float damage = cf::CBattleManager::getInstance()->getHealRate(nullptr, actor, nullptr);
                            float dmg = healRate * actor->getMaxHp();
                            actor->addHp(dmg * damage);
                        }
                    }
                }
            }
        }
    }
    CChainActor::setChainMode(enable);
}
void CChainActorPc::setMoveLock(u32 enable) {
    u32 bit = (mFlags >> 1) & 1;
    if (enable != bit && enable == 0) {
        mObj->mColi.setEnabled(1);
    }
    CChainActor::setMoveLock(enable);
}
int CChainActorPc::checkReady(int target) {
    if (isLocked()) {
        return 0;
    }
    if (mObj->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD)) return 0;
    return CChainActor::checkReady(target);
}

void CChainActorPc::bindEffect(int link, CChainActor* next, int withSound) {
    mEffect.bindLink(link, 0xAA, this, next, (withSound != 0) ? 0x5F : 0);
}

void CChainActorPc::makeEffect() {
    chainStartActorEffect(0xb3, this);
}

// Whether this is the leader.
bool CChainActorPc::isPrimary() const {
    return static_cast<CfObjectMove*>(mObj) == CfGameManager::getPlayer(0);
}

// Whether the party gauge is full.
bool CChainActorPc::hasStock() const {
    return cf::CBattleManager::getInstance()->mPartyGauge.gaugeValue >= 0x12c;
}

void CChainActorPc::clearStock() const {
    cf::CBattleManager::getInstance()->mPartyGauge.setClamped(0);
}

// Slot in the battle party, 3 when not in it.
int CChainActorPc::getSlotType() {
    enum SlotType {
        SLOT_TYPE_PARTY_0 = 0,
        SLOT_TYPE_PARTY_1 = 1,
        SLOT_TYPE_PARTY_2 = 2,
        SLOT_TYPE_NOT_MEMBER = 3
    };
    cf::CtrlObjectParamSlots* config = CtrlObjectParamWork::getSlots();
    u16 value = mObj->mDataIndex;
    if (value == config->ids.arr1[0]) return SLOT_TYPE_PARTY_0;
    if (value == config->ids.arr1[1]) return SLOT_TYPE_PARTY_1;
    if (value == config->ids.arr1[2]) return SLOT_TYPE_PARTY_2;
    return SLOT_TYPE_NOT_MEMBER;
}
int CChainActorPc::getCharaId() {
    int value = mObj->mDataIndex;
    if (value == 8) return 3;
    if (value == 9) return 8;
    if (value == 10) return 9;
    if (value == 11) return 10;
    if (value == 12) return 11;
    if (value == 13) return 12;
    return value;
}

// Sharla cannot chain while her rifle cools down or is overheated (full talent gauge).
bool CChainActorPc::isLocked() {
    if (getCharaId() == cf::CHARA_SHARLA) {
        if (mObj->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE)) {
            return true;
        }
        if (mObj->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS)) {
            return true;
        }
        CfObjectActor* obj = mObj;
        if (obj->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS)) {
            return true;
        }
        obj = mObj;
        f32 gauge = obj->getTp();
        if (obj->getMaxTp() <= gauge) {
            return true;
        }
    }
    return false;
}

// The leader also moves the target cursor.
void CChainActorPc::setTargetId(int key) {
    mObj->setTargetId(key);
    if (isPrimary() && key != 0) {
        CfObjectSelectorData::getInstance()->issueRequest(cf::CfObjEnumList::ENUM_TARGET_ENE, 0, key);
    }
}

}

// Object id of the nearest enemy, 0 when there is none.
int cf::CChainActorPc::findNearestEnemyId() {
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE_2, 0);
    ml::CVec3* pos = mObj->getPosVector();
    holder.get()->sortEntriesByDistance(pos);
    if (holder.get()->mObjList.mCount == 0) {
        return 0;
    }
    int id = holder.get()->findFirstUnmarkedId();
    if (getObjectEne(findObjectById(id)) == nullptr) {
        return 0;
    }
    return id;
}
