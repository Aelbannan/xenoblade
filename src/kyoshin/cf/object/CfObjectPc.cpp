#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfResPcImpl.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"   // cf::CfSoundMan::playActorSound (single decl on owner header)
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::isGlobalCamFlagSet (static member)
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/util/MemManager.hpp"  // canonical mtl::MemManager::allocate
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/menu/CMenuBattlePlayerState.hpp"
#include "kyoshin/menu/CMenuLvUp.hpp"

// Gravity (32.2 ft/s^2). CfResPcImpl reads it by name, the uses below as a literal.
const float gCharacterGravity = 32.2f;

cf::CfObjectPc::CfObjectPc() {
    mRes = new (CfRes::getAllocHandle()) cf::CfResPcImpl(this);
    resetState();
}

// Releases the move targets through the Pc override; the base destructors
// follow inline.
cf::CfObjectPc::~CfObjectPc() {
    release();
}

// Loads what belongs to the character: resources, arts, attacks and actions. Character 4 takes its TP values from row 4
// or 12 of the table, as set by getCurrentRowKey. All callers pass 0 or the second argument of setupPcFrame.
void cf::CfObjectPc::setupFrame(u32 arg) {
    static_cast<cf::CfResPcImpl*>(this->mRes)->loadPcState(arg);
    this->resetArtsState();
    this->loadAttackSet();
    this->dispatchPlayerBranch();
    if (this == cf::CfGameManager::getPlayer(0)) {
        CUIBattleManager::releaseAll();
    }
    if (this->mDataIndex == 4) {
        // Declared in front: at their first use they change the code.
        BdatHeader* file;
        cf::CtrlObjectParamEntry* data;
        int col;
        data = CtrlObjectParamWork::getCharEntry(this->mDataIndex);
        file = static_cast<BdatHeader*>(::cf::CfBdat::spBtlPcListFileData);
        col = 4;
        // Compared as int, the unsigned comparison changes the code.
        if ((int)data->getCurrentRowKey() == 1) {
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
    if (!(mKindFlags & 0x80000000)) {
        mLoadFlags |= LOAD_REQUEST;
    }
    this->setVisible(1);
    (*(&static_cast<cf::CfObjectMove&>(*this))).setShadowVisible(1);
    this->setWeaponVisible(1);
    dispatchItemLoad(0x8000000);
    dispatchItemLoad(0x10000000);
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
    // Look up the arts data object for this PC's index, then write the
    // per-entry value at +0x17C from the CActorParam virtual 0x28C result.
    cf::CtrlObjectParamEntry* artsData = CtrlObjectParamWork::getCharEntry(
        mDataIndex);
    artsData->mParam = *getActorParam();
}

void cf::CfObjectPc::resetState() {
    mShadowMono = 1;
    dispatchItemLoad(0x00100000);
    mDamageTimer = 0.0f;
}

// vf0x5E4: refresh the arts data for this PC's row and reset the sub-object
// pointer word at +0x15E0.
void cf::CfObjectPc::loadRow() {
    cf::CtrlObjectParamEntry* data = CtrlObjectParamWork::getCharEntry(
        mDataIndex);
    // The entry is looked up twice.
    cf::CtrlObjectParamEntry* data2 = CtrlObjectParamWork::getCharEntry(
        mDataIndex);
    mStatusTable = &data2->mStatusTable;
    data->refreshCharEntry(0);
    this->dispatchPlayerBranch();
    this->setRunSpeed(gCharacterGravity);
    this->setMoveSpeedRate(5.0f / gCharacterGravity);
    this->setWalkSpeed(0.5f * gCharacterGravity);
}


// Scans the first six arts-data entries (indices 0..5) for one whose u16
// flag at +0x1A is non-zero ("occupied"); stops at the first hit.
void cf::CfObjectPc::scanArtsEntries() {
    cf::CtrlObjectParamEntry* data = CtrlObjectParamWork::getCharEntry(
        mDataIndex);
    for (int i = 0; i <= 5; i++) {
        if (data->equip.getStats(i)->armType != 0) break;
    }
}

// Applies arts entry itemId when it matches the row index at +0x3F28:
// constructs the payload (dest), fills the entry object embedded at
// artsData+0x17C through its vtable slot 0x20C, feeds the result to this
// object's slot 0x21C, then runs slot 0x28C and stores via CActorParam's operator=.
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

// Looks up the data object for the index at +0x3F28, then runs its ctor.
void cf::CfObjectPc::loadArtsSet() {
    CtrlObjectParamWork::getCharEntry(mDataIndex)->rebuildArtsSet();
}

void cf::CfObjectPc::loadAttackSet() {
    (CtrlObjectParamWork::getCharEntry(mDataIndex))->initArtsSlotSet();
}

int cf::CfObjectPc::resetArtsState() {
    return (CtrlObjectParamWork::getCharEntry(mDataIndex))->learnArtsSlots();
}

void cf::CfObjectPc::applyArtsParam(int param) {
    if (param == 0) return;
    (CtrlObjectParamWork::getCharEntry(mDataIndex))->claimArtsSlotRow(param);
}

void cf::CfObjectPc::dispatchPlayerBranch() {
    if (this == cf::CfGameManager::getPlayer(0)) {
        this->resetActionTable();
    } else {
        this->setupActionTable();
    }
}

// vf0x5F8: reinstall the default action table on the +0x3380 CAIAction
// subobject: clear it, then install entries 0 and 1 (both 6-frame, kinds
// 7 and 0xE, gauge 100).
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
    if (mDataIndex == 4) {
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

void cf::CfObjectPc::triggerActionRefreshA() { this->dispatchPlayerBranch(); }

void cf::CfObjectPc::triggerActionRefreshB() { this->dispatchPlayerBranch(); }

// Main per-frame update. Gate checks via the +0x4/+0x8 sub-objects decide
// between the cancel path (slot 0x20 of the +0x8 sub-object) and the full
// update: battle-manager list probe, action-table probes 0x65..0x6D/0x35,
// gauge scale refresh (+0x8C slot x global scale), flag OR-ing, and the
// player-only event branches; finally CfObjectMove::update
// (Class_-qualified CfObjectMove::UnkVirtualFunc4 for a direct bl).


void cf::CfObjectPc::update() {
    // Status 0x35 is on while the player is idle outside of battle.
    bool busy = hasActorStatus(0x803) | hasActorStatus(0xE);
    busy |= applyDamageFloor(busy);
    if (!busy) {
        if (cf::CBattleManager::getInstance()->mActorList3.size() == 0 &&
            !this->isStatusActive(0x65) &&
            !this->isStatusActive(0x66) &&
            !this->isStatusActive(0x67) &&
            !this->isStatusActive(0x67) &&
            !this->isStatusActive(0x69) &&
            !this->isStatusActive(0x6a) &&
            !this->isStatusActive(0x6b) &&
            !this->isStatusActive(0x6c) &&
            !this->isStatusActive(0x6d)) {
            if (!this->isStatusActive(0x35)) {
                this->enterStatusId(0x35);
            }
        } else {
            if (this->isStatusActive(0x35)) {
                this->clearStatusId(0x35);
            }
        }
    } else {
        if (this->isStatusActive(0x35)) {
            this->clearStatusId(0x35);
        }
    }

    updateTick(1, getFrameStep());

    int active = hasActorStatus(1);
    if (active != 0 && mTarget[0] != NULL) {
        mTarget[0]->mMoveFlags |= 0x1000;
    }

    if (this == cf::CfGameManager::getPlayer(0)) {
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000)) {
            if (active == 0 && this->checkObjFlags(1) == 0) {
                if (mModel != NULL) {
                    mModel->mFlags.set(SCN_MODEL_STOP_ONE_FRAME);
                }
                this->updateResource();
                this->updateFade();
                return;
            }
        } else {
            if (active != 0 && CUIWindowManager::isBlocking(1) == 0) {
                dispatchItemLoad(3);
                this->setTargetId(0);
                this->lookAtNode(0, "JUhead");
            }
        }
    }
    this->cf::CfObjectMove::update();
}

// Gauge-scale refresh: runs the CActorParam base handler, then reads a text
// literal through slot 0x308 and scales/divides +0x1824 by an indexed s16
// from it, normalized by the three float constants.
void cf::CfObjectPc::updateStats(cf::CtrlObjectParamEntry* arts) {
    // Direct (non-virtual) call to the CActorParam base implementation.
    this->cf::CActorParam::updateStats(arts);
    s16 scale[5] = {20, 10, 0, 10, 20};
    int n = this->getTensionLevel();
    if (n <= 1) {
        int idx = this->getTensionLevel();
        float v = (float)scale[idx];
        mCurrentStats.delay =
            mCurrentStats.delay * (1.0f + v / 100.0f);
    } else {
        int n2 = this->getTensionLevel();
        if (n2 >= 3) {
            int idx = this->getTensionLevel();
            float v = (float)scale[idx];
            mCurrentStats.delay =
                mCurrentStats.delay / (1.0f + v / 100.0f);
        }
    }
}

void cf::CfObjectPc::UnkVirtualFunc173() {}

// The battle manager is fetched and not used.
void cf::CfObjectPc::updateRecasts(float value) {
    cf::CBattleManager::getInstance();
    cf::CActorParam::updateRecasts(value);
}

int cf::CfObjectPc::getExpToNextLevel() {
    // Arts count from the param object (vtable 0xFC); the arts table index is
    // count+1, capped at 99 entries. Returns 1 when over the cap.
    BdatHeader* bdat = static_cast<BdatHeader*>(::cf::CfBdat::spBtlGrowListFileData);
    u32 idx = this->getBaseLevel() + 1;
    if (idx > 0x63) return 1;
    u32 sval = getBdatStringColumnValue(bdat,
        "level_exp", idx).w;
    return sval - this->getExp();
}

// Experience and arts points, each up to 99999999, and skill points.
void cf::CfObjectPc::gainExpApSp(u32 arg1, u32 arg2, u32 arg3) {
    cf::CtrlObjectParamEntry* arts =
        CtrlObjectParamWork::getCharEntry(mDataIndex);
    u32 v1604 = mExp + arg1;
    mExp = v1604;
    if (v1604 > 99999999) {
        mExp = 99999999;
    }
    u32 v1608 = mAp + arg2;
    mAp = v1608;
    if (v1608 > 99999999) {
        mAp = 99999999;
    }
    cf::CActorParamStatusTable* table = this->getStatusTable();
    table->AddRowSp(table->mActiveSlot, arg3);
    int acted = 0;
    // Drain the action queue through slot 0x35C.
    while (this->levelUp() != 0) {
        acted = 1;
        arts->addLinkPoints(1);
    }
    CMenuBattlePlayerState::queueDamage(mObjectId, arg1, arg2, arg3);
    if (arg3 != 0 && arts->reapplyArtsSet() != 0) {
        CMenuLvUp::showSkillLearned(mObjectId);
    }
    if (acted != 0) {
        CMenuLvUp::showLevelUp(mObjectId, this->resetArtsState());
        if (!cf::CBattleManager::getInstance()->isChainActive() &&
            cf::CBattleManager::getInstance()->mChainState.mState == 0) {
            if (hasActorStatus(6) ||
                hasActorStatus(9)) {
                startAct(0x1B, 0, 6, 1);
            }
        }
    }
    arts->syncParamFromActorEx(0);
    releaseVisionSlot(this, 0);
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
    if ((gmGameFlags & 0xAFA40000u) != 0) {
        return 0;
    }
    if (this->mTarget[0] != NULL) {
        if (this->mTarget[0]->mMoveFlags & 0x100000) {
            // slot 0x210 false -> primary slot 0x608 cancel call
            if (!this->hasEffect(0x25)) {
                this->startEffect(0x25, 0, -1, 0, 0);
            }
        } else {
            if (this->hasEffect(0x25)) {
                this->stopEffect(0x25);
            }
        }
        if ((this->mTarget[0]->mMoveFlags & 0x100) != 0 &&
            this->isDead() == 0) {
            if (cf::CBattleManager::getInstance()->mChain.isBattleType()) {
                return 0;
            }
            if (cf::CBattleManager::getInstance()->mSuddenCommu.isStateActive()) {
                return 0;
            }
            if (cf::CBattleManager::getInstance()->mChainState.mState != 0) {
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
                    float hp = this->getHp();
                    if (hp <= dv) {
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
void cf::CfObjectPc::startEffect(int a, u32 b, int c, u16 d, u8 e) {
    if (a < 0x2c) {
        CfObjectMove::startEffect(a, b, c, d, e);
    } else {
        cf::CfObjectImplPc* impl = static_cast<cf::CfObjectImplPc*>(mImpl);
        if (impl != NULL) {
            impl->forwardVf0C(a, b, c, d, e);
        }
    }
}
