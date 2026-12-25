#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfResPcImpl.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::testGameFlags (static member)
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/menu/CMenuBattlePlayerState.hpp"
#include "kyoshin/menu/CMenuLvUp.hpp"

// Gravity (32.2 ft/s^2). CfResPcImpl reads it by name, the uses below as a number.
const float gCharacterGravity = 32.2f;

cf::CfObjectPc::CfObjectPc() {
    mRes = new (CfRes::getAllocHandle()) cf::CfResPcImpl(this);
    resetState();
}

cf::CfObjectPc::~CfObjectPc() {
    release();
}

// Loads what belongs to the character: resources, arts, attacks and actions. Character 4 takes its TP values from row 4
// or 12 of the table, as set by getWeaponType. All callers pass 0 or the second argument of setupPcFrame.
void cf::CfObjectPc::setupFrame(u32 keepPartIds) {
    static_cast<cf::CfResPcImpl*>(this->mRes)->loadPcState(keepPartIds);
    this->learnArtsSlots();
    this->loadAttackSet();
    this->refreshActionTable();
    if (this == cf::CfGameManager::getPlayer(0)) {
        CUIBattleManager::releaseAll();
    }
    if (this->mDataIndex == cf::CHARA_DUNBAN) {
        // Declared in front: at their first use they change the code.
        BdatHeader* file;
        cf::CtrlObjectParamEntry* data = CtrlObjectParamWork::getCharEntry(this->mDataIndex);
        file = static_cast<BdatHeader*>(::cf::CfBdat::spBtlPcListFileData);
        int col = 4;
        // Compared as int, the unsigned comparison changes the code.
        if ((int)data->getWeaponType() == 1) {
            col = 0xC;
        }
        this->mTpAtk = getBdatStringColumnValue(file, "tp_atk", col).b;
        this->mTpArts = getBdatStringColumnValue(file, "tp_arts", col).b;
        this->mTpAtkDmg = getBdatStringColumnValue(file, "tp_atkdmg", col).b;
        this->mTpArtsDmg = getBdatStringColumnValue(file, "tp_artsdmg", col).b;
        data->syncParamFromActorEx(1);
    }
}

int cf::CfObjectPc::initialize(CfObjectImpl* impl) {
    this->cf::CfObjectModel::initialize(impl);
    if (!(mKindFlags & cf::CfObject::KIND_HUMAN_NPC)) {
        mLoadFlags |= LOAD_REQUEST;
    }
    this->setVisible(1);
    (*(&static_cast<cf::CfObjectMove&>(*this))).setShadowVisible(1);
    this->setWeaponVisible(1);
    setActorStatus(cf::ACTOR_STATE_NOT_ATTACKED_YET);
    setActorStatus(cf::ACTOR_STATE_NOT_HIT_YET);
    setColiEnabled(1);
    CColiNode* coli = &mColi;
    coli->setBodyColumn(0, 0.6f, 1.8f);
    coli->mLevel = 100;
    return 1;
}


void cf::CfObjectPc::release() {
    clearRecasts();
    clearTimedStatuses();
    initTension();
    cf::CtrlObjectParamEntry* artsData = CtrlObjectParamWork::getCharEntry(
        mDataIndex);
    artsData->mParam = *getActorParam();
}

void cf::CfObjectPc::resetState() {
    mShadowMono = 1;
    setActorStatus(cf::ACTOR_STATE_FIGHTS);
    mDamageTimer = 0.0f;
}

void cf::CfObjectPc::loadRow() {
    cf::CtrlObjectParamEntry* data = CtrlObjectParamWork::getCharEntry(
        mDataIndex);
    // The entry is looked up twice.
    cf::CtrlObjectParamEntry* statusEntry = CtrlObjectParamWork::getCharEntry(
        mDataIndex);
    mStatusTable = &statusEntry->mStatusTable;
    data->refreshCharEntry(0);
    this->refreshActionTable();
    this->setRunSpeed(gCharacterGravity);
    this->setMoveSpeedRate(5.0f / gCharacterGravity);
    this->setWalkSpeed(0.5f * gCharacterGravity);
}


void cf::CfObjectPc::scanArtsEntries() {
    cf::CtrlObjectParamEntry* data = CtrlObjectParamWork::getCharEntry(
        mDataIndex);
    for (int i = 0; i <= 5; i++) {
        if (data->equip.getStats(i)->armType != 0) break;
    }
}

// Takes the stats and the parameters of the character itemId over, when that is the character of this object.
void cf::CfObjectPc::applyArtsEntry(u32 destRow, s32 itemId) {
    if ((u32)itemId == (u32)mDataIndex) {
        CtrlObjectParamWork::copyCharRow(destRow, itemId);
        cf::CtrlObjectParamEntry* data =
            CtrlObjectParamWork::getCharEntry(itemId & 0xFFFF);
        this->setCurrentStats(
            data->mParam.getTableStats());
        // Copies the arts entry INTO this object's CActorParam (opposite
        // direction of syncArtsEntry).
        *this->getActorParam() = data->mParam;
    }
}

void cf::CfObjectPc::loadArtsSet() {
    CtrlObjectParamWork::getCharEntry(mDataIndex)->rebuildArtsSet();
}

void cf::CfObjectPc::loadAttackSet() {
    (CtrlObjectParamWork::getCharEntry(mDataIndex))->initArtsSlotSet();
}

int cf::CfObjectPc::learnArtsSlots() {
    return (CtrlObjectParamWork::getCharEntry(mDataIndex))->learnArtsSlots();
}

void cf::CfObjectPc::applyArtsParam(int artsId) {
    if (artsId == 0) return;
    (CtrlObjectParamWork::getCharEntry(mDataIndex))->claimArtsSlotRow(artsId);
}

void cf::CfObjectPc::refreshActionTable() {
    if (this == cf::CfGameManager::getPlayer(0)) {
        this->resetActionTable();
    } else {
        this->setupActionTable();
    }
}

// The entries that every character has: 0x7 and 0xE.
void cf::CfObjectPc::resetActionTable() {
    resetEntries();
    storeEntry(0, 1, cf::CAIActionEntry::AI_ACTION_QUERY_0, cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT,
               cf::CAIActionEntry::AI_ACTION_FILTER_0, cf::CAIActionEntry::AI_ACTION_CANDIDATE_0,
               7, 0, 0, 0, cf::CAIActionEntry::AI_ACTION_TYPE_2, 100, 0);
    storeEntry(1, 1, cf::CAIActionEntry::AI_ACTION_QUERY_0, cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT,
               cf::CAIActionEntry::AI_ACTION_FILTER_0, cf::CAIActionEntry::AI_ACTION_CANDIDATE_0,
               0xE, 0, 0, 0, cf::CAIActionEntry::AI_ACTION_TYPE_2, 100, 0);
}

void cf::CfObjectPc::setupActionTable() {
    resetEntries();
    if (mDataIndex == cf::CHARA_DUNBAN) {
        // Arts-count bdat row: enable the art column when the string value's
        // first byte is '1' (the value is returned packed; read its low byte).
        cf::CtrlObjectParamEntry* artsData = CtrlObjectParamWork::getCharEntry(
            mDataIndex);
        if (getBdatStringColumnValue(::cf::CfBdat::spItmWpnListFileData,
            "wpn_type", artsData->mItemIds[5]).sb == 1) {
        installArts(0x70, 0xd);
            return;
        }
    }
    installArts(0, 0);
}

void cf::CfObjectPc::onBecomeLeader() { this->refreshActionTable(); }

void cf::CfObjectPc::onLeaveLeader() { this->refreshActionTable(); }


void cf::CfObjectPc::update() {
    // Status 0x35 is on while the player is idle outside of battle.
    bool busy = hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) | hasActorStatus(0xE);
    busy |= applyDamageFloor(busy);
    if (!busy) {
        if (cf::CBattleManager::getInstance()->mActorList3.size() == 0 &&
            !this->isStatusActive(cf::BATTLE_STATUS_DOT) &&
            !this->isStatusActive(cf::BATTLE_STATUS_DOT_A) &&
            !this->isStatusActive(cf::BATTLE_STATUS_DOT_B) &&
            !this->isStatusActive(cf::BATTLE_STATUS_DOT_B) &&
            !this->isStatusActive(cf::BATTLE_STATUS_DOT_D) &&
            !this->isStatusActive(cf::BATTLE_STATUS_AURA_DAMAGE_A) &&
            !this->isStatusActive(cf::BATTLE_STATUS_AURA_DAMAGE_B) &&
            !this->isStatusActive(cf::BATTLE_STATUS_AURA_DAMAGE_C) &&
            !this->isStatusActive(cf::BATTLE_STATUS_AURA_DAMAGE_D)) {
            if (!this->isStatusActive(cf::BATTLE_STATUS_NATURAL_RECOVERY)) {
                this->enterStatusId(cf::BATTLE_STATUS_NATURAL_RECOVERY);
            }
        } else {
            if (this->isStatusActive(cf::BATTLE_STATUS_NATURAL_RECOVERY)) {
                this->clearStatusId(cf::BATTLE_STATUS_NATURAL_RECOVERY);
            }
        }
    } else {
        if (this->isStatusActive(cf::BATTLE_STATUS_NATURAL_RECOVERY)) {
            this->clearStatusId(cf::BATTLE_STATUS_NATURAL_RECOVERY);
        }
    }

    updateTick(1, getFrameStep());

    int active = hasActorStatus(cf::ACTOR_STATE_TALK);
    if (active != 0 && mTarget[0] != nullptr) {
        mTarget[0]->mMoveFlags |= cf::CActParamAnimGame::MOVE_SET_DOWN;
    }

    if (this == cf::CfGameManager::getPlayer(0)) {
        if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_TALK_EVENT)) {
            if (active == 0 && this->checkObjFlags(cf::ACTOR_WANTS_TALK) == 0) {
                if (mModel != nullptr) {
                    mModel->mFlags.set(SCN_MODEL_STOP_ONE_FRAME);
                }
                this->updateResource();
                this->updateFade();
                return;
            }
        } else {
            if (active != 0 && CUIWindowManager::isBlocking(1) == 0) {
                setActorStatus(cf::ACTOR_STATE_IDLE);
                this->setTargetId(0);
                this->lookAtNode(nullptr, "JUhead");
            }
        }
    }
    this->cf::CfObjectMove::update();
}

void cf::CfObjectPc::updateStats(cf::CtrlObjectParamEntry* arts) {
    // Direct (non-virtual) call to the CActorParam base implementation.
    this->cf::CActorParam::updateStats(arts);
    s16 scale[5] = {20, 10, 0, 10, 20};
    if (this->getTensionLevel() <= TENSION_LOW) {
        int idx = this->getTensionLevel();
        float v = (float)scale[idx];
        mCurrentStats.delay =
            mCurrentStats.delay * (1.0f + v / 100.0f);
    } else {
        if (this->getTensionLevel() >= TENSION_HIGH) {
            int idx = this->getTensionLevel();
            float v = (float)scale[idx];
            mCurrentStats.delay =
                mCurrentStats.delay / (1.0f + v / 100.0f);
        }
    }
}

void cf::CfObjectPc::onStatsUpdate() {}

// The battle manager is fetched and not used.
void cf::CfObjectPc::updateRecasts(float value) {
    cf::CBattleManager::getInstance();
    cf::CActorParam::updateRecasts(value);
}

int cf::CfObjectPc::getExpToNextLevel() {
    // The next level, up to 99.
    BdatHeader* bdat = static_cast<BdatHeader*>(::cf::CfBdat::spBtlGrowListFileData);
    u32 idx = this->getBaseLevel() + 1;
    if (idx > 0x63) return 1;
    u32 sval = getBdatStringColumnValue(bdat,
        "level_exp", idx).w;
    return sval - this->getExp();
}

// Experience and arts points, each up to 99999999, and skill points.
void cf::CfObjectPc::gainExpApSp(u32 exp, u32 ap, u32 sp) {
    cf::CtrlObjectParamEntry* arts =
        CtrlObjectParamWork::getCharEntry(mDataIndex);
    mExp += exp;
    if (mExp > 99999999) {
        mExp = 99999999;
    }
    mAp += ap;
    if (mAp > 99999999) {
        mAp = 99999999;
    }
    cf::CActorParamStatusTable* table = this->getStatusTable();
    table->AddRowSp(table->mActiveSlot, sp);
    int acted = 0;
    // One level at a time, for as long as the experience is enough.
    while (this->levelUp() != 0) {
        acted = 1;
        arts->addLinkPoints(1);
    }
    CMenuBattlePlayerState::queueReward(mObjectId, exp, ap, sp);
    if (sp != 0 && arts->reapplyArtsSet() != 0) {
        CMenuLvUp::showSkillLearned(mObjectId);
    }
    if (acted != 0) {
        CMenuLvUp::showLevelUp(mObjectId, this->learnArtsSlots());
        if (!cf::CBattleManager::getInstance()->isChainActive() &&
            cf::CBattleManager::getInstance()->mChainState.mState == cf::CChainState::STATE_IDLE) {
            if (hasActorStatus(cf::ACTOR_STATE_BATTLE) ||
                hasActorStatus(cf::ACTOR_STATE_ATTACK)) {
                startAct(cf::ACTION_COMMAND, 0, 6, 1);
            }
        }
    }
    arts->syncParamFromActorEx(0);
    releaseVisionSlot(this, nullptr);
}

int cf::CfObjectPc::levelUp() {
    int spent = this->getExpToNextLevel();
    if (spent <= 0) {
        cf::CtrlObjectParamEntry* data =
            CtrlObjectParamWork::getCharEntry(mDataIndex);
        data->raiseLevelBy(1);
        this->setTableStats(
            data->mParam.getTableStats());
        u32 gained = this->getExp() + spent;
        mUsedExp += gained;
        if (mUsedExp > 99999999) {
            mUsedExp = 99999999;
        }
        mExp = -spent;
        return 1;
    }
    return 0;
}

// Damage floor: while the character stands on such ground it starts effect 0x25 and loses a share of its HP at
// intervals (table spFldDmObjListFileData, by map and ground material). Only the leader can die of it. Returns whether
// there was a row for the ground.
int cf::CfObjectPc::applyDamageFloor(int flag) {
    if ((gmGameFlags & GAME_MASK_BUSY) != 0) {
        return 0;
    }
    if (this->mTarget[0] != nullptr) {
        if (this->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_FALLING_DEEP) {
            if (!this->hasEffect(0x25)) {
                this->startEffect(0x25, nullptr, -1, 0, 0);
            }
        } else {
            if (this->hasEffect(0x25)) {
                this->stopEffect(0x25);
            }
        }
        if ((this->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR) != 0 &&
            this->isDead() == 0) {
            if (cf::CBattleManager::getInstance()->mChain.isActive()) {
                return 0;
            }
            if (cf::CBattleManager::getInstance()->mSuddenCommu.isStateActive()) {
                return 0;
            }
            if (cf::CBattleManager::getInstance()->mChainState.mState != cf::CChainState::STATE_IDLE) {
                return 0;
            }
            s32 key = this->mTarget[0]->mDamageFloorAttr;
            BdatHeader* bdat;
            int channel = gmMapId * 100 + gmAreaId;
            CBdat::getInstance();
            bdat = ::cf::CfBdat::spFldDmObjListFileData;
            int first = CBdat::getRowBase(bdat);
            int endRow = first + CBdat::getMaxRow(bdat);
            for (int row = first; row < endRow; row++) {
                u8 material = getBdatStringColumnValue(bdat, "mat_no", row).b;
                if (material != key) continue;
                if (channel != getBdatStringColumnValue(bdat, "map", row).h) continue;
                u8 interval = getBdatStringColumnValue(bdat, "interval", row).b;
                this->mDamageTimer += cf::CfGameManager::getScene()->getFrameDelta() * this->getActSpeed();
                if (this->mDamageTimer >= interval * 30) {
                f32 baseDamage = getBdatStringColumnValue(bdat, "dmg", row).b;
                f32 dmg = 0.01f * (baseDamage * this->getMaxHp());
                if (this->isStatusActive(0xE9)) {
                    cf::CBattleStateEntry* e = static_cast<cf::CBattleStateEntry*>(this->findStatusEntry(0xE9));
                    dmg = dmg * (1.0f - (float)(int)e->mValue / 100.0f);
                }
                float dv = (float)(int)dmg;
                if (dv == 0.0f) dv = 1.0f;
                if (this != cf::CfGameManager::getPlayer(0)) {
                    if (this->getHp() <= dv) {
                        dv = this->getHp() -
                            1.0f;
                    }
                }
                if (dv) {
                    this->addHp(-dv);
                    cf::CfSoundMan::playActorSound(0, 0x1AE, 0, 0, 1.0f);
                }
                this->mDamageTimer = 0.0f;
                }
                return 1;
            }
        }
    }
    this->mDamageTimer = 0.0f;
    return 0;
}

// Effects from 0x2C on belong to CfObjectImplPc.
void cf::CfObjectPc::startEffect(int a, CfObjectModel* b, int c, u16 d, u8 e) {
    if (a < 0x2c) {
        CfObjectMove::startEffect(a, b, c, d, e);
    } else {
        cf::CfObjectImplPc* impl = static_cast<cf::CfObjectImplPc*>(mImpl);
        if (impl != nullptr) {
            impl->createPcEffect(a, b, c, d, e);
        }
    }
}
