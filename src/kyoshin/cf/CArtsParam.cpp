#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"  // CtrlObjectParamArtsState (CArtsParam::mLearnState)
#include "kyoshin/cf/CfMapItemManager.hpp"
#include <monolib/device/CDeviceVI.hpp>

#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include <nw4r/math/math_triangular.h>
#include <nw4r/math/math_arithmetic.h>
#include <nw4r/db/db_assert.h>

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/CEquipChange.hpp"

static const f32 sArtsFacingRates[6] = { 6.5f, 8.0f, 10.0f, 12.5f, 15.0f, 0.0f };
static const f32 sArtsClampedRates[6] = { 3.0f, 4.0f, 5.5f, 7.0f, 8.5f, 10.0f };
static const f32 sArtsScaledSpeeds[6] = { 1.0f, 1.2f, 1.5f, 1.8f, 2.1f, 2.4f };
static const f32 sArtsGaugeRates[6] = { 0.0f, 0.0f, 3.0f, 5.0f, 10.0f, 15.0f };

// CArtsSet and CAttackSet belong to this file, too: their vtables stand beside those of CArtsParam and CAttackParam.

namespace cf {

    _sArtsSet::_sArtsSet() {
        reset();
    }

    void _sArtsSet::reset() {
        mActiveRow = 0;
        std::memset(mArtsSlots, 0, 0x30);
    }

    void CArtsSet::setArtsSlotRC(unsigned short value, unsigned short row, unsigned short index) {
        mArtsSlots[row][index] = value;
    }

    int CArtsSet::getArtsSlotRC(short index, short subindex) {
        return mArtsSlots[index][subindex];
    }

    // Decompose the flat index into row/col and store into the slot entry.
    void CArtsSet::setArtsSlotByIdx(unsigned short value, int index) {
        mArtsSlots[index / 8][index % 8] = value;
    }
}

int cf::CArtsSet::getSlotByFlatIdx(int index) const {
    return mArtsSlots[index / 8][index % 8];
}

namespace cf {
    // Row 0 to 2 as set in mActiveRow; the index is not checked.
    int CArtsSet::getArtsSlotAtCnt(unsigned int index) {
        return mArtsSlots[mActiveRow][index];
    }

    void CArtsSet::reset() {
        // As _sArtsSet::reset.
        mActiveRow = 0;
        std::memset(mArtsSlots, 0, 0x30);

        for (int row = 0; row < 3; row++) {
            for (int col = 0; col < 8; col++) {
                mArtsParams[row][col].clearArtsRecord();
            }
        }
    }

    CArtsParam* CArtsSet::getArtsParamRC(int row, int col) {
        return &mArtsParams[row][col];
    }
}

// The art with the index in the row set in mActiveRow.
cf::CArtsParam* cf::CArtsSet::getParamAt(unsigned int index) {
    return &mArtsParams[mActiveRow][index];
}

// name-guess: what CArtsSet::findParamById returns when no art has the id.
cf::CArtsParam sArtsParamDefaultRec;

cf::CArtsParam* cf::CArtsSet::findParamById(int id) {
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 8; col++) {
            if (id == mArtsParams[row][col].mIdx &&
                mArtsParams[row][col].mName.size() != 0) {
                return &mArtsParams[row][col];
            }
        }
    }
    return &sArtsParamDefaultRec;
}

namespace cf {
    CArtsParam* CArtsSet::getArtsParamRC2(int index1, int index2) {
        return &mArtsParams[index1][index2];
    }

    // Decompose the flat index into row/col and return the CArtsParam entry.
    CArtsParam* CArtsSet::getArtsParamByIdx(int index) {
        return &mArtsParams[index / 8][index % 8];
    }
}

void cf::CAttackSet::resetAttackSetArts() {
    std::memset(mArtsIds, 0, sizeof(mArtsIds));
    for (int i = 0; i < 6; i++) {
        mAttackParams[i].clearArtsRecord();
    }
}

// Attack-param record for slot `index` (base + index*0x88 + 0x10).
cf::CAttackParam* cf::CAttackSet::getAtkParam(int index) {
    return &mAttackParams[index];
}

namespace cf {
    CAttackParam::CAttackParam(){
        mFlags = 0;
        clearArtsRecord();
    }

void CAttackParam::clearArtsRecord(){
        mName.clear();
        mHelp = nullptr;
        mArtsId = 0;
        mLevel = 1;
        unk2B = 0;
        mCast = 0;
        mRecast = 0;
        mTp = 0;
        mDex = 0;
        mAtkType = cf::CAttackParam::ARTS_ATK_TYPE_NONE;
        mChainType = 0;
        mElem = 0;
        mArtsType = 0;
        mDmgType = 0;
        mDmgTime = 0;
        mHate = 0;
        mStType = 0;
        mStVal = 0;
        mStVal2 = 0;
        mStTime = 0;
        mStInterval = 0;
        mKbType = 0;
        mKbLevel = 0;
        mTargetType = 0;
        mRangeType = cf::CAttackParam::ARTS_RANGE_TYPE_NORMAL;
        mRange = 0;
        mRangeVal = 0;
        mSpCond = cf::CAttackParam::ARTS_COND_NONE;
        mSpProc = cf::CAttackParam::ARTS_PROC_NONE;
        mSpVal1 = 0;
        mSpVal2 = 0;
        mIcon = 0;
        mIconBase = 0;
        mIdx = 0;
        mCastLeft = 0;
        mRecastLeft = 0;

        std::memset(mRate, 0, sizeof(mRate));
        std::memset(mGrow, 0, sizeof(mGrow));
    }
}

int getArtsTier(int x) {
    // The empty cases 0 to 3 are needed, without them the code has no branch.
    switch (x) {
    case 0:
    case 1:
    case 2:
    case 3:
        return 1;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
        return 2;
    default:
        return 1;
    }
}
float cf::CAttackParam::getFacing() const {
    int value = mKbLevel;
    if (value < 0) value = 0;
    else if (value > 4) value = 4;
    return sArtsFacingRates[value];
}

float cf::CAttackParam::getClampedRate() const {
    int value = mKbLevel;
    if (value < 0) {
        value = 0;
    } else if (value > 5) {
        value = 5;
    }
    return sArtsClampedRates[value];
}

// Speed of the knockback for its level, per frame.
float cf::CAttackParam::getScaledSpeed() const {
    int idx = mKbLevel;
    float scale = 9.8f * (CDeviceVI::getSecPerFrame() * 32.0f / 2.0f);
    if (idx < 0) {
        idx = 0;
    } else if (idx > 5) {
        idx = 5;
    }
    return sArtsScaledSpeeds[idx] * scale;
}

float cf::CAttackParam::getGaugeRate() const {
    int index = mKbLevel;
    if (index < 0)
        index = 0;
    else if (index > 5)
        index = 5;
    return sArtsGaugeRates[index];
}
bool cf::CAttackParam::isSpecialKind() const {
    const unsigned short value = mTargetType;
    return value == ARTS_TARGET_ALLY || value == ARTS_TARGET_FALLEN_ALLY || value == ARTS_TARGET_OTHER_ALLIES;
}
bool cf::CAttackParam::hasGauge() const {
    return mTargetType == ARTS_TARGET_OTHER_ALLIES;
}

// ---------------------------------------------------------------------------
// CAttackParam::canAIUse - arts usability gate.
// Runs the full arts check (CAttackParam::checkUse) and rejects the arts unless the
// caller explicitly allowed every modifier flag the check may have set.
// ---------------------------------------------------------------------------
bool cf::CAttackParam::canAIUse(cf::CfObjectActor* actor, int flags) {
    int result = checkUse(actor, flags);
    if (result & USE_NO_ARTS) return false;
    if (!(flags & USE_SPECIAL_RULES) && (result & USE_CANNOT_ACT)) return false;
    if (!(flags & USE_NO_TARGET) && (result & USE_NO_TARGET)) return false;
    if (!(flags & USE_RECAST) && (result & USE_RECAST)) return false;
    if (!(flags & USE_CASTING) && (result & USE_CASTING)) return false;
    if (!(flags & 0x8) && (result & 0x8)) return false;
    if (!(flags & USE_NO_TP) && (result & USE_NO_TP)) return false;
    return true;
}

#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

// Checks whether an art can be used. The result holds the reasons against it (UseFlag); the tests whose
// bits are set in `flags` are left out.
int cf::CAttackParam::checkUse(cf::CfObjectActor* actor, int flags) {
    int result = 0;
    cf::CfObjectActor* owner = (cf::CfObjectActor*)static_cast<const cf::CfObjectActor*>(actor)->getOwner();
    if (mName.empty()) return 1;
    if (actor == nullptr) return 0xfff;

    // USE_SEALED: status effects that seal arts.
    if (!(flags & USE_SEALED) && (mFlags & ARTS_FLAG_IS_ARTS)) {
        if (!(mFlags & (ARTS_FLAG_MONADO | ARTS_FLAG_TALENT)) && actor->isStatusActive(cf::BATTLE_STATUS_ARTS_SEAL)) {
            result |= USE_SEALED;
        } else if (actor->isStatusActive(cf::BATTLE_STATUS_SLEEP) || actor->isStatusActive(cf::BATTLE_STATUS_SWAY)) {
            result |= USE_SEALED;
        }
    }

    // USE_CANNOT_ACT: status effects and locks that stop the actor from acting.
    if (!(flags & USE_CANNOT_ACT) && (mFlags & ARTS_FLAG_IS_ARTS)) {
        if (actor->isStatusActive(cf::BATTLE_STATUS_NO_ARTS) || actor->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD) ||
            actor->isStatusActive(cf::BATTLE_STATUS_FAINT) || actor->isStatusActive(cf::BATTLE_STATUS_DOWN) ||
            actor->hasActorStatus(cf::ACTOR_STATE_GET_UP) || actor->isDead()) {
            result |= USE_CANNOT_ACT;
        }
    }

    // USE_NO_TARGET: is there a valid target in range?
    if (!(flags & USE_NO_TARGET)) {
        bool isParty = owner->mKindFlags & cf::CfObject::KIND_PC;
        if (isParty && owner->mDataIndex == cf::CHARA_MELIA && (mFlags & ARTS_FLAG_TALENT) && (int)mIdx == 0x10) {
            if (!CPcEffect07::hasEffect()) {
                result |= USE_CANNOT_ACT;
            } else {
                int artsId = CPcEffect07::getWaitingType(-1);
                if (artsId == -1) {
                    result |= USE_NO_TARGET;
                } else {
                    for (int i = 1; i < 8; i++) {
                        cf::CArtsParam* row = owner->getArtsSet2()->mArtsParams[2];
                        cf::CArtsParam* arts = &row[i];
                        if (artsId == arts->mElem) {
                            result |= arts->checkUse(owner, ~USE_NO_TARGET);
                            break;
                        }
                    }
                }
            }
        } else {
            if (!cf::CBattleManager::isChainRunning()) {
                // Object kinds to enumerate, by mTargetType and caster side.
                u32 targetKinds[12][2] = {
                    {0, 0}, {cf::CfObjEnumList::ENUM_ENE, cf::CfObjEnumList::ENUM_PC},
                    {0, 0}, {cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_ENE},
                    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
                    {0, 0}, {cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_ENE},
                };
                if ((int)mTargetType != ARTS_TARGET_SELF) {
                    CfEnumListHolder holder;
                    bool isPartyOwner = owner->mKindFlags & cf::CfObject::KIND_PC;
                    int side = isPartyOwner ? 0 : 1;
                    int type = mTargetType;
                    u32 kinds = targetKinds[type][side];
                    f32 radius = getRadius();
                    int rangeType = mRangeType;
                    f32 coneAngle = ml::math::degToRad(mRangeVal);

                    if (owner->getStatusTable2() != nullptr) {
                        s32 bonus;
                        if (owner->getStatusTable2()->GetSum(0x77, &bonus) &&
                            (mFlags & ARTS_FLAG_IS_ARTS) && radius >= 15.0f) {
                            radius += bonus;
                            if (radius > 25.0f) radius = 25.0f;
                        }
                    }
                    if (!(mFlags & ARTS_FLAG_IS_ARTS)) {
                        cf::CBattleStateEntry* entry = owner->lookupStatusEntry(0x95);
                        if (entry != nullptr) {
                            rangeType = cf::CAttackParam::ARTS_RANGE_TYPE_CONE;
                            coneAngle = entry->mValue * ml::deg2rad;
                        }
                    }
                    if (owner->hasActorStatus(cf::ACTOR_STATE_ANY_CAST)) {
                        radius *= 2.0f;
                    }
                    if (!(mFlags & ARTS_FLAG_IS_ARTS)) {
                        radius = *owner->getHitRangeNear();
                    }

                    ml::CMat34* pose = owner->getEffectPointMatrix(100);
                    ml::CVec3 pos = pose ? pose->getTranslation() : *owner->getPosVector();
                    pos.y -= (pos.y - owner->getPosVector()->y) / 2.0f;
                    f32 height = pos.y - owner->getPosVector()->y;
                    if (height) {
                        radius = nw4r::math::FSqrt(height * height + radius * radius);
                    }
                    if (cf::CBattleManager::getInstance()->isChainActive()) {
                        pos = *owner->getPosVector();
                    }

                    u32 options = 8;
                    bool isPartyActor = owner->mKindFlags & cf::CfObject::KIND_PC;
                    if (isPartyActor) options = 0;
                    bool isEnemy = owner->mKindFlags & cf::CfObject::KIND_ENE;
                    if (isEnemy) {
                        if (owner->mDataIndex == 0x8b3 || owner->mDataIndex == 0x8b4 || owner->mDataIndex == 0x8a0 ||
                            owner->mDataIndex == 0x6c5 || owner->mDataIndex == 0x5f2 || owner->mDataIndex == 0x607 ||
                            owner->mDataIndex == 0x60b || owner->mDataIndex == 0x11c || owner->mDataIndex == 0x9c5) {
                            options = 0;
                        }
                    }

                    if (rangeType == cf::CAttackParam::ARTS_RANGE_TYPE_CONE) {
                        holder.get()->startEnumObjects(kinds, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
                        holder.get()->rebuildByDistanceCone(&pos, options, radius, coneAngle, owner->getAdjustedFacing());
                        holder.get()->filterInRange(&pos, 0, radius);
                    } else if (rangeType == cf::CAttackParam::ARTS_RANGE_TYPE_CONE_REVERSE) {
                        holder.get()->startEnumObjects(kinds, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
                        holder.get()->filterInRange(&pos, 0, radius);
                        holder.get()->rebuildByDistanceCone(&pos, options, radius, coneAngle, ml::pi + owner->getAdjustedFacing());
                    } else if (rangeType == cf::CAttackParam::ARTS_RANGE_TYPE_DUAL_CONE) {
                        holder.get()->startEnumObjects(kinds, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
                        holder.get()->rebuildByDualCone(&pos, options, radius, coneAngle, owner->getAdjustedFacing() + ml::pi / 2.0f,
                                                        coneAngle, owner->getAdjustedFacing() - ml::pi / 2.0f);
                        holder.get()->filterInRange(&pos, 0, radius);
                    } else if (rangeType == cf::CAttackParam::ARTS_RANGE_TYPE_RANGE) {
                        holder.get()->startEnumObjects(kinds, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
                        holder.get()->filterInRange(&pos, options, radius);
                    } else if (rangeType == cf::CAttackParam::ARTS_RANGE_TYPE_SWEEP) {
                        holder.get()->startEnumObjects(kinds, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
                        f32 width = mRangeVal / 100.0f;
                        holder.get()->filterInSweep(&pos, radius, width, owner->getAdjustedFacing(), options);
                        holder.get()->filterInRange(&pos, 0, radius);
                    } else if (rangeType == cf::CAttackParam::ARTS_RANGE_TYPE_TARGET_RANGE) {
                        if ((int)mTargetType == ARTS_TARGET_ALLY || (int)mTargetType == ARTS_TARGET_OTHER_ALLIES) {
                            holder.get()->startEnumObjects(kinds, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
                        } else {
                            int id = owner->getTargetId();
                            holder.get()->appendObjectById(id);
                        }
                        holder.get()->filterInRange(&pos, options, radius);
                    } else if (rangeType == cf::CAttackParam::ARTS_RANGE_TYPE_ENUM_ONLY) {
                        holder.get()->startEnumObjects(kinds, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
                    } else {
                        if ((int)mTargetType == ARTS_TARGET_ALLY || (int)mTargetType == ARTS_TARGET_OTHER_ALLIES) {
                            holder.get()->startEnumObjects(kinds, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
                        } else {
                            int id = owner->getTargetId();
                            holder.get()->appendObjectById(id);
                        }
                        holder.get()->filterInRange(&pos, options, radius);
                    }

                    if (mFlags & ARTS_FLAG_NEEDS_SIGHT) {
                        holder.get()->filterLineOfSight(&(*owner->getPosVector() + ml::CVec3(0.0f, 1.0f, 0.0f)), 0);
                    }

                    int targetCount = 0;
                    int hasOwnTarget = 0;
                    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                        cf::CfObjectActor* target = getObjectActor(holder.get()->getObjectAt(i));
                        if (target == nullptr) continue;
                        if (!(mFlags & ARTS_FLAG_IS_ARTS)) {
                            ml::CVec3 diff = *target->getPosVector() - *owner->getPosVector();
                            f32 angle = nw4r::math::Atan2Rad(diff.x, diff.z);
                            angle -= owner->getRotY();
                            while (ml::pi <= angle) angle -= ml::tau;
                            while (angle < -ml::pi) angle += ml::tau;
                            if (!target->mColi.isPointInside(*owner->getPosVector(), 0, 1)) {
                                if (-(*owner->getAttackAngle() / 2.0f) > angle) continue;
                                if (angle >= *owner->getAttackAngle() / 2.0f) continue;
                            }
                        }
                        owner->getTargetId();
                        if ((int)mTargetType == ARTS_TARGET_OTHER_ALLIES) {
                            if (owner != target && !target->isDead()) targetCount++;
                        } else if ((int)mTargetType == ARTS_TARGET_ALLY) {
                            if (!target->isDead()) {
                                hasOwnTarget = 1;
                                targetCount++;
                            }
                        } else {
                            if (target->getObjectId() == owner->getTargetId()) hasOwnTarget = 1;
                            targetCount++;
                        }
                    }
                    if ((owner->mKindFlags & cf::CfObject::KIND_ENE) && hasOwnTarget == 0 &&
                        (int)mTargetType != ARTS_TARGET_OTHER_ALLIES) result |= USE_NO_TARGET;
                    if (targetCount == 0) result |= USE_NO_TARGET;
                }
            }
        }
    }

    // USE_RECAST, USE_CASTING: recast timers still running.
    if (!(flags & USE_RECAST) && mRecastLeft > 0.0f) result |= USE_RECAST;
    if (!(flags & USE_CASTING) && mCastLeft > 0.0f) result |= USE_CANNOT_ACT;

    // 0x8: value 08 below zero, unless status 0x30 is active.
    if (!(flags & 0x8)) {
        if (!actor->isStatusActive(0x30) && 0.0f > actor->getValue08()) {
            result |= 0x8;
        }
    }

    // USE_NO_TP: tp cost.
    if (!(flags & USE_NO_TP) && !actor->isStatusActive(cf::BATTLE_STATUS_NO_TP_COST)) {
        int cost = mTp;
        if (cost > 0 && cost > actor->getTp()) result |= USE_NO_TP;
        if ((mFlags & ARTS_FLAG_NEEDS_TP) && actor->getTp() < 10.0f) result |= USE_NO_TP;
    }

    // USE_RUNS: the arts' own animation is already playing.
    if (owner->mTarget[0] != nullptr && owner->mTarget[0]->getLatchedActionNo() != 0) {
        int anim = owner->mTarget[0]->getLatchedActionNo();
        if ((mFlags & ARTS_FLAG_IS_ARTS) && 0x10 <= anim && anim <= 0x1f) {
            if (anim - 0x10 == mActIdx) result |= USE_RUNS;
        } else if ((mFlags & ARTS_FLAG_TALENT) && 7 <= anim && anim <= 0xe) {
            if (anim - 7 == mActIdx) result |= USE_RUNS;
        }
    }

    // USE_SPECIAL_RULES: rules of single arts, by party character (mDataIndex).
    if (!(flags & USE_SPECIAL_RULES) && (owner->mKindFlags & cf::CfObject::KIND_PC)) {
        if (owner->mDataIndex == cf::CHARA_SHULK) {
            if (mFlags & ARTS_FLAG_TALENT) {
                if ((int)mStType == 0xea) {
                    if (owner->getTp() < 100.0f) result |= USE_CANNOT_ACT;
                    int scenario = getGameFlag(FLAG_SCENARIO);
                    if (0x108 < scenario && scenario < 0x116 && ((1 << (gmMapId - 1)) & 0xFE000)) {
                        result |= USE_CANNOT_ACT;
                    }
                }
            } else if (mFlags & ARTS_FLAG_IS_ARTS) {
                if (mFlags & ARTS_FLAG_MONADO) {
                    int scenario = getGameFlag(FLAG_SCENARIO);
                    if (0x108 < scenario && scenario < 0x116 && ((1 << (gmMapId - 1)) & 0xFE000)) {
                        result |= USE_CANNOT_ACT;
                    }
                } else if ((int)mStType == cf::BATTLE_STATUS_HP_TO_TP && owner->getHp() < 2.0f) {
                    result |= USE_CANNOT_ACT;
                }
            }
        }
        if (owner->mDataIndex == cf::CHARA_REYN && (mFlags & ARTS_FLAG_IS_ARTS)) {
            if ((int)mStType == 0xff && owner->mHeldStatusId == 0) result |= USE_CANNOT_ACT;
            if (owner->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE) &&
                (int)mStType != cf::BATTLE_STATUS_GUARD_STANCE) result |= USE_CANNOT_ACT;
        }
        if (owner->mDataIndex == cf::CHARA_SHARLA) {
            if (mFlags & ARTS_FLAG_IS_ARTS) {
                if ((owner->mTarget[0] ? owner->mTarget[0]->mMoveState : 0) == 0xe) result |= USE_CANNOT_ACT;
                if ((owner->mTarget[0] ? owner->mTarget[0]->mMoveState : 0) == 0xd) result |= USE_CANNOT_ACT;
            }
            if (owner->getTp() >= 100.0f) result |= USE_CANNOT_ACT;
        }
        if (owner->mDataIndex == cf::CHARA_RIKI && (mFlags & ARTS_FLAG_IS_ARTS)) {
            if ((int)mStType == cf::BATTLE_STATUS_PLAY_DEAD) {
                CfEnumListHolder summons;
                summons.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);
                if (summons.get()->mObjList.mCount <= 1) result |= USE_CANNOT_ACT;
            }
            if ((int)mStType == cf::BATTLE_STATUS_ADD_PARTY_GAUGE &&
                owner->getTensionLevel() < TENSION_HIGH) result |= USE_CANNOT_ACT;
        }
        if (owner->mDataIndex == cf::CHARA_MELIA) {
            if (mFlags & ARTS_FLAG_TALENT) {
                if (owner->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS)) result |= USE_CANNOT_ACT;
                if (!CPcEffect07::hasEffect()) result |= USE_CANNOT_ACT;
            } else if (mFlags & ARTS_FLAG_IS_ARTS) {
                if ((int)mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_4) {
                    if (CPcEffect07::findFreeSlot() == -1) result |= USE_CANNOT_ACT;
                } else if ((int)mIdx == 0xb) {
                    if (owner->getHpRatio() <= 0.2f) result |= USE_CANNOT_ACT;
                } else if ((int)mIdx == 0xe || (int)mIdx == 0xf) {
                    if (!owner->isStatusActive(cf::BATTLE_STATUS_FULL_TP)) result |= USE_CANNOT_ACT;
                } else if ((int)mIdx == 6) {
                    if (CPcEffect07::getLastType() == 0 || CPcEffect07::findFreeSlot() == -1) {
                        result |= USE_CANNOT_ACT;
                    } else {
                        int type = CPcEffect07::getLastType();
                        int found = 0;
                        for (int row = 0; row <= 1; row++) {
                            for (int col = 0; col < 8; col++) {
                                cf::CArtsParam* arts = owner->getArtsSet2()->getArtsParamRC(row, col);
                                if ((int)arts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_4 && type == arts->mElem) found = 1;
                            }
                        }
                        if (found == 0) result |= USE_CANNOT_ACT;
                    }
                }
            }
        }
        if (owner->mDataIndex == cf::CHARA_FIORA_MECHON && (mFlags & ARTS_FLAG_IS_ARTS)) {
            if ((int)mIdx == 0xf && owner->getTensionLevel() != TENSION_HIGHEST) result |= USE_CANNOT_ACT;
        }
    }

    return result;
}

const cf::CfObjectActor* cf::CActorParam::getOwner() const { return nullptr; }

// Inverted-flags arts gate: mask to 0xFFF bits, invert, run
// the full arts check, and is true only when the check returned 0.
bool cf::CAttackParam::isUsable(cf::CfObjectActor* actor, int flags) {
    int result = checkUse(actor, ~(flags & 0xFFF));
    return result == 0;
}

namespace cf {
    CArtsParam::CArtsParam(){
        clearArtsRecord();
    }

    void CArtsParam::clearArtsRecord(){
        CAttackParam::clearArtsRecord();
        mLearnState = nullptr;
    }

    void CArtsParam::setArtsLevel(int val) {
        CtrlObjectParamArtsState* o = this->mLearnState;
        if (o) o->mLevel = val;
    }

    int CArtsParam::getArtsLevel(){
        // The installed slot's learn level, else mLevel.
        if (mLearnState != nullptr) {
            return mLearnState->mLevel;
        }
        return mLevel;
    }
}
