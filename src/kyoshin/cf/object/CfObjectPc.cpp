#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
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

// Loads what belongs to the character: resources, arts, attacks and actions. Dunban takes his TP values from row 4,
// or from row 12 with a weapon of type 1. All callers pass 0 or the second argument of setupPcFrame.
void cf::CfObjectPc::setupFrame(u32 keepPartIds) {
    static_cast<cf::CfResPcImpl*>(this->mRes)->loadPcState(keepPartIds);
    this->learnLevelArts();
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
        int row = cf::CHARA_DUNBAN;
        // Compared as int, the unsigned comparison changes the code.
        if ((int)data->getWeaponType() == 1) {
            row = 12;
        }
        this->mTpAtk = getBdatStringColumnValue(file, "tp_atk", row).b;
        this->mTpArts = getBdatStringColumnValue(file, "tp_arts", row).b;
        this->mTpAtkDmg = getBdatStringColumnValue(file, "tp_atkdmg", row).b;
        this->mTpArtsDmg = getBdatStringColumnValue(file, "tp_artsdmg", row).b;
        data->updateParam(1);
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
    mShadowJointMode = 1;
    setActorStatus(cf::ACTOR_STATE_FIGHTS);
    mDamageTimer = 0.0f;
}

void cf::CfObjectPc::loadRow() {
    cf::CtrlObjectParamEntry* data = CtrlObjectParamWork::getCharEntry(
        mDataIndex);
    // The entry is looked up twice.
    cf::CtrlObjectParamEntry* statusEntry = CtrlObjectParamWork::getCharEntry(
        mDataIndex);
    mSkillTable = &statusEntry->mSkillTable;
    data->refreshCharEntry(0);
    this->refreshActionTable();
    this->setRunSpeed(gCharacterGravity);
    this->setMoveSpeedRate(5.0f / gCharacterGravity);
    this->setWalkSpeed(0.5f * gCharacterGravity);
}


void cf::CfObjectPc::scanArtsEntries() {
    cf::CtrlObjectParamEntry* data = CtrlObjectParamWork::getCharEntry(
        mDataIndex);
    for (int i = 0; i <= cf::CtrlObjectParamEquipStats::SLOT_WEAPON; i++) {
        if (data->equip.getStats(i)->armType != 0) break;
    }
}

// Copies the parameters of the character fromId to toId, which has to be the character of this object.
void cf::CfObjectPc::copyParamFrom(u32 fromId, s32 toId) {
    if ((u32)toId == (u32)mDataIndex) {
        CtrlObjectParamWork::copyCharRow(fromId, toId);
        cf::CtrlObjectParamEntry* data =
            CtrlObjectParamWork::getCharEntry(toId & 0xFFFF);
        this->setCurrentStats(
            data->mParam.getTableStats());
        *this->getActorParam() = data->mParam;
    }
}

void cf::CfObjectPc::loadArtsSet() {
    CtrlObjectParamWork::getCharEntry(mDataIndex)->rebuildArtsSet();
}

void cf::CfObjectPc::loadAttackSet() {
    (CtrlObjectParamWork::getCharEntry(mDataIndex))->initAttackSet();
}

int cf::CfObjectPc::learnLevelArts() {
    return (CtrlObjectParamWork::getCharEntry(mDataIndex))->learnLevelArts();
}

void cf::CfObjectPc::learnArts(int artsId) {
    if (artsId == 0) return;
    (CtrlObjectParamWork::getCharEntry(mDataIndex))->learnArts(artsId);
}

void cf::CfObjectPc::refreshActionTable() {
    if (this == cf::CfGameManager::getPlayer(0)) {
        this->resetActionTable();
    } else {
        this->setupActionTable();
    }
}

// The only entries of the character the player controls: the auto attack.
void cf::CfObjectPc::resetActionTable() {
    resetEntries();
    storeEntry(0, 1, cf::CAIActionEntry::AI_ACTION_FILTER_NONE, cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT,
               cf::CAIActionEntry::AI_ACTION_FILTER_NONE, cf::CAIActionEntry::AI_ACTION_TARGET_NONE,
               cf::CAIActionEntry::AI_ACTION_COND_NOT_ATTACKED_YET, 0, 0, 0,
               cf::CAIActionEntry::AI_ACTION_ATTACK, 100, 0);
    storeEntry(1, 1, cf::CAIActionEntry::AI_ACTION_FILTER_NONE, cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT,
               cf::CAIActionEntry::AI_ACTION_FILTER_NONE, cf::CAIActionEntry::AI_ACTION_TARGET_NONE,
               cf::CAIActionEntry::AI_ACTION_COND_ATTACK_DELAY, 0, 0, 0,
               cf::CAIActionEntry::AI_ACTION_ATTACK, 100, 0);
}

void cf::CfObjectPc::setupActionTable() {
    resetEntries();
    if (mDataIndex == cf::CHARA_DUNBAN) {
        // With a weapon of type 1 Dunban takes the actions of character 13.
        cf::CtrlObjectParamEntry* chara = CtrlObjectParamWork::getCharEntry(
            mDataIndex);
        if (getBdatStringColumnValue(::cf::CfBdat::spItmWpnListFileData,
            "wpn_type", chara->mItemIds[cf::CtrlObjectParamEquipStats::SLOT_WEAPON]).sb == 1) {
            installTable('p', 13);
            return;
        }
    }
    installTable(0, 0);
}

void cf::CfObjectPc::onBecomeLeader() { this->refreshActionTable(); }

void cf::CfObjectPc::onLeaveLeader() { this->refreshActionTable(); }


void cf::CfObjectPc::update() {
    // Outside of a battle the character recovers by itself, as long as nothing hurts it.
    bool busy = hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) | hasActorStatus(cf::ACTOR_STATE_HURT_OUT_OF_BATTLE);
    busy |= applyDamageFloor(busy);
    if (!busy) {
        if (cf::CBattleManager::getInstance()->mEnemyActors.size() == 0 &&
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

    bool active = hasActorStatus(cf::ACTOR_STATE_TALK);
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
            if (active != 0 && !CUIWindowManager::isBlocking(1)) {
                setActorStatus(cf::ACTOR_STATE_IDLE);
                this->setTargetId(0);
                this->lookAtNode(nullptr, "JUhead");
            }
        }
    }
    this->cf::CfObjectMove::update();
}

void cf::CfObjectPc::updateStats(cf::CtrlObjectParamEntry* chara) {
    this->cf::CActorParam::updateStats(chara);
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
    cf::CtrlObjectParamEntry* entry =
        CtrlObjectParamWork::getCharEntry(mDataIndex);
    mExp += exp;
    if (mExp > 99999999) {
        mExp = 99999999;
    }
    mAp += ap;
    if (mAp > 99999999) {
        mAp = 99999999;
    }
    cf::CActorParamSkillTable* skills = this->getSkillTable();
    skills->AddRowSp(skills->mActiveSlot, sp);
    int levelled = 0;
    // One level at a time, for as long as the experience is enough.
    while (this->levelUp() != 0) {
        levelled = 1;
        entry->addLinkPoints(1);
    }
    CMenuBattlePlayerState::queueReward(mObjectId, exp, ap, sp);
    if (sp != 0 && entry->learnSkills() != 0) {
        CMenuLvUp::showSkillLearned(mObjectId);
    }
    if (levelled != 0) {
        CMenuLvUp::showLevelUp(mObjectId, this->learnLevelArts());
        if (!cf::CBattleManager::getInstance()->isChainActive() &&
            cf::CBattleManager::getInstance()->mVisionTell.mState == cf::CVisionTell::STATE_IDLE) {
            if (hasActorStatus(cf::ACTOR_STATE_BATTLE) ||
                hasActorStatus(cf::ACTOR_STATE_ATTACK)) {
                startAct(cf::ACTION_COMMAND, 0, cf::COMMAND_BRANCH_CHEER, 1);
            }
        }
    }
    entry->updateParam(0);
    updateVision(this, nullptr);
}

int cf::CfObjectPc::levelUp() {
    int missing = this->getExpToNextLevel();
    if (missing <= 0) {
        cf::CtrlObjectParamEntry* data =
            CtrlObjectParamWork::getCharEntry(mDataIndex);
        data->raiseLevelBy(1);
        this->setTableStats(
            data->mParam.getTableStats());
        u32 gained = this->getExp() + missing;
        mUsedExp += gained;
        if (mUsedExp > 99999999) {
            mUsedExp = 99999999;
        }
        mExp = -missing;
        return 1;
    }
    return 0;
}

// Starts the effect of a deep fall and stops it again, then the damage floor: while the character stands on such ground
// it loses a share of its HP at intervals (table spFldDmObjListFileData, by map and ground material). Only the leader
// can die of it. Returns whether there was a row for the ground.
int cf::CfObjectPc::applyDamageFloor(int flag) {
    if ((gmGameFlags & GAME_MASK_BUSY) != 0) {
        return 0;
    }
    if (this->mTarget[0] != nullptr) {
        if (this->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_FALLING_DEEP) {
            if (!this->hasEffect(cf::CCharEffect::SLOT_FALL)) {
                this->startEffect(cf::CCharEffect::SLOT_FALL, nullptr, -1, 0, 0);
            }
        } else {
            if (this->hasEffect(cf::CCharEffect::SLOT_FALL)) {
                this->stopEffect(cf::CCharEffect::SLOT_FALL);
            }
        }
        if ((this->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR) != 0 &&
            !this->isDead()) {
            if (cf::CBattleManager::getInstance()->mChain.isRunning()) {
                return 0;
            }
            if (cf::CBattleManager::getInstance()->mSuddenCommu.isActive()) {
                return 0;
            }
            if (cf::CBattleManager::getInstance()->mVisionTell.mState != cf::CVisionTell::STATE_IDLE) {
                return 0;
            }
            s32 floorAttr = this->mTarget[0]->mDamageFloorAttr;
            BdatHeader* bdat;
            int mapNo = gmMapId * 100 + gmAreaId;
            CBdat::getInstance();
            bdat = ::cf::CfBdat::spFldDmObjListFileData;
            int first = CBdat::getRowBase(bdat);
            int endRow = first + CBdat::getMaxRow(bdat);
            for (int row = first; row < endRow; row++) {
                u8 material = getBdatStringColumnValue(bdat, "mat_no", row).b;
                if (material != floorAttr) continue;
                if (mapNo != getBdatStringColumnValue(bdat, "map", row).h) continue;
                u8 interval = getBdatStringColumnValue(bdat, "interval", row).b;
                this->mDamageTimer += cf::CfGameManager::getScene()->getFrameDelta() * this->getActSpeed();
                if (this->mDamageTimer >= interval * 30) {
                f32 baseDamage = getBdatStringColumnValue(bdat, "dmg", row).b;
                f32 dmg = 0.01f * (baseDamage * this->getMaxHp());
                if (this->isStatusActive(cf::BATTLE_STATUS_FLOOR_DAMAGE_CUT)) {
                    cf::CBattleStateEntry* e =
                        static_cast<cf::CBattleStateEntry*>(this->findStatusEntry(cf::BATTLE_STATUS_FLOOR_DAMAGE_CUT));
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
                    cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, 0x1AE, 0, 0, 1.0f);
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
void cf::CfObjectPc::startEffect(int slot, CfObjectModel* target, int effectId, u16 interval, u8 flags) {
    if (slot < 0x2c) {
        CfObjectMove::startEffect(slot, target, effectId, interval, flags);
    } else {
        cf::CfObjectImplPc* impl = static_cast<cf::CfObjectImplPc*>(mImpl);
        if (impl != nullptr) {
            impl->createPcEffect(slot, target, effectId, interval, flags);
        }
    }
}
