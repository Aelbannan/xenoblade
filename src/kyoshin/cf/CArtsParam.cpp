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

    CArtsParam* CArtsSet::getArtsParamRC(int index460, int index8c) {
        return &mArtsParams[index460][index8c];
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
        mHelp = 0;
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
int cf::CAttackParam::isSpecialKind() const { const unsigned short value = mTargetType; return value == 3 || value == 4 || value == 11; }
bool cf::CAttackParam::hasGauge() const {
    return mTargetType == 11;
}

// ---------------------------------------------------------------------------
// CAttackParam::canAIUse - arts usability gate.
// Runs the full arts check (CAttackParam::checkUse) and rejects the arts unless the
// caller explicitly allowed every modifier flag the check may have set.
// ---------------------------------------------------------------------------
int cf::CAttackParam::canAIUse(cf::CfObjectActor* actor, int flags) {
    int result = checkUse(actor, flags);
    if (result & 1) return 0;
    if (!(flags & 0x200) && (result & 0x80)) return 0;
    if (!(flags & 0x20) && (result & 0x20)) return 0;
    if (!(flags & 0x2) && (result & 0x2)) return 0;
    if (!(flags & 0x4) && (result & 0x4)) return 0;
    if (!(flags & 0x8) && (result & 0x8)) return 0;
    if (!(flags & 0x10) && (result & 0x10)) return 0;
    return 1;
}

#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

// Checks whether an art can be used. The result is a word of reasons against it: 1 out of range, 0x20 no valid target,
// 0x80 the user can not act; the others are not known. canAIUse and isUsable ask for it.
int cf::CAttackParam::checkUse(cf::CfObjectActor* actor, int flags) {
    int result = 0;
    cf::CfObjectActor* owner = (cf::CfObjectActor*)static_cast<const cf::CfObjectActor*>(actor)->getOwner();
    if (mName.empty()) return 1;
    if (actor == 0) return 0xfff;

    // Gate 0x40: status effects that seal arts.
    if (!(flags & 0x40) && (mFlags & 0x40000000)) {
        if (!(mFlags & 0x80004000) && actor->isStatusActive(cf::BATTLE_STATUS_ARTS_SEAL)) {
            result |= 0x40;
        } else if (actor->isStatusActive(cf::BATTLE_STATUS_SLEEP) || actor->isStatusActive(cf::BATTLE_STATUS_SWAY)) {
            result |= 0x40;
        }
    }

    // 0x80: status effects and locks that stop the actor from acting.
    if (!(flags & 0x80) && (mFlags & 0x40000000)) {
        if (actor->isStatusActive(cf::BATTLE_STATUS_NO_ARTS) || actor->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD) ||
            actor->isStatusActive(cf::BATTLE_STATUS_FAINT) || actor->isStatusActive(cf::BATTLE_STATUS_DOWN) ||
            actor->hasActorStatus(0x18) || actor->isDead()) {
            result |= 0x80;
        }
    }

    // Gate 0x20: is there a valid target in range?
    if (!(flags & 0x20)) {
        bool isParty = owner->mKindFlags & cf::CfObject::KIND_PC;
        if (isParty && owner->mDataIndex == cf::CHARA_MELIA && (mFlags & 0x80000000) && (int)mIdx == 0x10) {
            if (!CPcEffect07::hasEffect()) {
                result |= 0x80;
            } else {
                int artsId = CPcEffect07::getWaitingType(-1);
                if (artsId == -1) {
                    result |= 0x20;
                } else {
                    for (int i = 1; i < 8; i++) {
                        cf::CArtsParam* row = owner->getArtsSet2()->mArtsParams[2];
                        cf::CArtsParam* arts = &row[i];
                        if (artsId == arts->mElem) {
                            result |= arts->checkUse(owner, ~0x20);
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
                if ((int)mTargetType != 2) {
                    CfEnumListHolder holder;
                    bool isPartyOwner = owner->mKindFlags & cf::CfObject::KIND_PC;
                    int side = isPartyOwner ? 0 : 1;
                    int type = mTargetType;
                    u32 kinds = targetKinds[type][side];
                    f32 radius = getRadius();
                    int rangeType = mRangeType;
                    f32 coneAngle = ml::math::degToRad(mRangeVal);

                    if (owner->getStatusTable2() != 0) {
                        s32 bonus;
                        if (owner->getStatusTable2()->GetSum(0x77, &bonus) &&
                            (mFlags & 0x40000000) && radius >= 15.0f) {
                            radius += bonus;
                            if (radius > 25.0f) radius = 25.0f;
                        }
                    }
                    if (!(mFlags & 0x40000000)) {
                        cf::CBattleStateEntry* entry = owner->lookupStatusEntry(0x95);
                        if (entry != 0) {
                            rangeType = cf::CAttackParam::ARTS_RANGE_TYPE_CONE;
                            coneAngle = entry->mValue * ml::deg2rad;
                        }
                    }
                    if (owner->hasActorStatus(0x806)) {
                        radius *= 2.0f;
                    }
                    if (!(mFlags & 0x40000000)) {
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
                        if ((int)mTargetType == 3 || (int)mTargetType == 11) {
                            holder.get()->startEnumObjects(kinds, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
                        } else {
                            int id = owner->getTargetId();
                            holder.get()->appendObjectById(id);
                        }
                        holder.get()->filterInRange(&pos, options, radius);
                    } else if (rangeType == cf::CAttackParam::ARTS_RANGE_TYPE_ENUM_ONLY) {
                        holder.get()->startEnumObjects(kinds, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
                    } else {
                        if ((int)mTargetType == 3 || (int)mTargetType == 11) {
                            holder.get()->startEnumObjects(kinds, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
                        } else {
                            int id = owner->getTargetId();
                            holder.get()->appendObjectById(id);
                        }
                        holder.get()->filterInRange(&pos, options, radius);
                    }

                    if (mFlags & 0x10000) {
                        holder.get()->filterLineOfSight(&(*owner->getPosVector() + ml::CVec3(0.0f, 1.0f, 0.0f)), 0);
                    }

                    int targetCount = 0;
                    int hasOwnTarget = 0;
                    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                        cf::CfObjectActor* target = getObjectActor(holder.get()->getObjectAt(i));
                        if (target == 0) continue;
                        if (!(mFlags & 0x40000000)) {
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
                        if ((int)mTargetType == 11) {
                            if (owner != target && !target->isDead()) targetCount++;
                        } else if ((int)mTargetType == 3) {
                            if (!target->isDead()) {
                                hasOwnTarget = 1;
                                targetCount++;
                            }
                        } else {
                            if (target->getObjectId() == owner->getTargetId()) hasOwnTarget = 1;
                            targetCount++;
                        }
                    }
                    if ((owner->mKindFlags & cf::CfObject::KIND_ENE) && hasOwnTarget == 0 && (int)mTargetType != 11) result |= 0x20;
                    if (targetCount == 0) result |= 0x20;
                }
            }
        }
    }

    // Gates 0x2 / 0x4: recast timers still running.
    if (!(flags & 0x2) && mRecastLeft > 0.0f) result |= 0x2;
    if (!(flags & 0x4) && mCastLeft > 0.0f) result |= 0x80;

    // Gate 0x8: value 08 below zero, unless status 0x30 is active.
    if (!(flags & 0x8)) {
        if (!actor->isStatusActive(0x30) && 0.0f > actor->getValue08()) {
            result |= 0x8;
        }
    }

    // Gate 0x10: tp cost.
    if (!(flags & 0x10) && !actor->isStatusActive(cf::BATTLE_STATUS_NO_TP_COST)) {
        int cost = mTp;
        if (cost > 0 && cost > actor->getTp()) result |= 0x10;
        if ((mFlags & 0x40) && actor->getTp() < 10.0f) result |= 0x10;
    }

    // 0x100: the arts' own animation is already playing.
    if (owner->mTarget[0] != 0 && owner->mTarget[0]->getLatchedActionNo() != 0) {
        int anim = owner->mTarget[0]->getLatchedActionNo();
        if ((mFlags & 0x40000000) && 0x10 <= anim && anim <= 0x1f) {
            if (anim - 0x10 == mActIdx) result |= 0x100;
        } else if ((mFlags & 0x80000000) && 7 <= anim && anim <= 0xe) {
            if (anim - 7 == mActIdx) result |= 0x100;
        }
    }

    // Gate 0x200: rules of single arts, by party character (mDataIndex).
    if (!(flags & 0x200) && (owner->mKindFlags & cf::CfObject::KIND_PC)) {
        if (owner->mDataIndex == cf::CHARA_SHULK) {
            if (mFlags & 0x80000000) {
                if ((int)mStType == 0xea) {
                    if (owner->getTp() < 100.0f) result |= 0x80;
                    int scenario = getGameFlag(FLAG_SCENARIO);
                    if (0x108 < scenario && scenario < 0x116 && ((1 << (gmMapId - 1)) & 0xFE000)) {
                        result |= 0x80;
                    }
                }
            } else if (mFlags & 0x40000000) {
                if (mFlags & 0x4000) {
                    int scenario = getGameFlag(FLAG_SCENARIO);
                    if (0x108 < scenario && scenario < 0x116 && ((1 << (gmMapId - 1)) & 0xFE000)) {
                        result |= 0x80;
                    }
                } else if ((int)mStType == cf::BATTLE_STATUS_HP_TO_TP && owner->getHp() < 2.0f) {
                    result |= 0x80;
                }
            }
        }
        if (owner->mDataIndex == cf::CHARA_REYN && (mFlags & 0x40000000)) {
            if ((int)mStType == 0xff && owner->mHeldStatusId == 0) result |= 0x80;
            if (owner->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE) && (int)mStType != cf::BATTLE_STATUS_GUARD_STANCE) result |= 0x80;
        }
        if (owner->mDataIndex == cf::CHARA_SHARLA) {
            if (mFlags & 0x40000000) {
                if ((owner->mTarget[0] ? owner->mTarget[0]->mMoveState : 0) == 0xe) result |= 0x80;
                if ((owner->mTarget[0] ? owner->mTarget[0]->mMoveState : 0) == 0xd) result |= 0x80;
            }
            if (owner->getTp() >= 100.0f) result |= 0x80;
        }
        if (owner->mDataIndex == cf::CHARA_RIKI && (mFlags & 0x40000000)) {
            if ((int)mStType == cf::BATTLE_STATUS_PLAY_DEAD) {
                CfEnumListHolder summons;
                summons.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);
                if (summons.get()->mObjList.mCount <= 1) result |= 0x80;
            }
            if ((int)mStType == cf::BATTLE_STATUS_ADD_PARTY_GAUGE && owner->getTensionLevel() < 3) result |= 0x80;
        }
        if (owner->mDataIndex == cf::CHARA_MELIA) {
            if (mFlags & 0x80000000) {
                if (owner->hasActorStatus(0xb)) result |= 0x80;
                if (!CPcEffect07::hasEffect()) result |= 0x80;
            } else if (mFlags & 0x40000000) {
                if ((int)mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_4) {
                    if (CPcEffect07::findFreeSlot() == -1) result |= 0x80;
                } else if ((int)mIdx == 0xb) {
                    if (owner->getHpRatio() <= 0.2f) result |= 0x80;
                } else if ((int)mIdx == 0xe || (int)mIdx == 0xf) {
                    if (!owner->isStatusActive(cf::BATTLE_STATUS_FULL_TP)) result |= 0x80;
                } else if ((int)mIdx == 6) {
                    if (CPcEffect07::getLastType() == 0 || CPcEffect07::findFreeSlot() == -1) {
                        result |= 0x80;
                    } else {
                        int type = CPcEffect07::getLastType();
                        int found = 0;
                        for (int row = 0; row <= 1; row++) {
                            for (int col = 0; col < 8; col++) {
                                cf::CArtsParam* arts = owner->getArtsSet2()->getArtsParamRC(row, col);
                                if ((int)arts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_4 && type == arts->mElem) found = 1;
                            }
                        }
                        if (found == 0) result |= 0x80;
                    }
                }
            }
        }
        if (owner->mDataIndex == cf::CHARA_FIORA_MECHON && (mFlags & 0x40000000)) {
            if ((int)mIdx == 0xf && owner->getTensionLevel() != 4) result |= 0x80;
        }
    }

    return result;
}

const cf::CfObjectActor* cf::CActorParam::getOwner() const { return 0; }

// Inverted-flags arts gate: mask to 0xFFF bits, invert, run
// the full arts check, and return 1 only when the check returned 0.
int cf::CAttackParam::isUsable(cf::CfObjectActor* actor, int flags) {
    int result = checkUse(actor, ~(flags & 0xFFF));
    return result == 0;
}

namespace cf {
    CArtsParam::CArtsParam(){
        clearArtsRecord();
    }

    void CArtsParam::clearArtsRecord(){
        CAttackParam::clearArtsRecord();
        mLearnState = 0;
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
