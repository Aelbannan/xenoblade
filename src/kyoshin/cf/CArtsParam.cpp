#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"  // CtrlObjectParamArtsState (CArtsParam::unk88)
#include "kyoshin/cf/CfMapItemManager.hpp"
#include <monolib/device/CDeviceVI.hpp>

#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/code_8025FB10.hpp"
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

// Retail .rodata tables owned by this TU. Declared in retail address order so
// MWCC emits the same bytes at 0x80501978..0x80501A38.
static const f32 sArtsFacingRates[6] = { 6.5f, 8.0f, 10.0f, 12.5f, 15.0f, 0.0f };
static const f32 sArtsClampedRates[6] = { 3.0f, 4.0f, 5.5f, 7.0f, 8.5f, 10.0f };
static const f32 sArtsScaledSpeeds[6] = { 1.0f, 1.2f, 1.5f, 1.8f, 2.1f, 2.4f };
static const f32 sArtsGaugeRates[6] = { 0.0f, 0.0f, 3.0f, 5.0f, 10.0f, 15.0f };

// Retail TU layout: this file also holds the CArtsSet/CAttackSet code (its
// text comes first). The retail sinit is __sinit_\CArtsParam_cpp, the
// float tables above precede every typestr in .rodata, and the vtables run
// CAttackSet, CArtsSet, _sArtsSet, CArtsParam, CAttackParam (reverse
// declaration order of one TU).

namespace cf {

    _sArtsSet::_sArtsSet() {
        reset();
    }

    void _sArtsSet::reset() {
        unk0 = 0;
        std::memset(mArtsSlots, 0, 0x30);
    }

    // Retrieve a 16-bit arts-slot entry at row*0x10 + col*0x2 bytes in.
    // `this`(r3) accumulates both strides, matching the retail rlwinm/mr pair.
    // Accumulate the row*0x10 and col*0x2 strides into a running byte pointer
    // (mirrors getArtsSlotByFlatIdx), so MWCC keeps `this`(r3) as the accumulator and
    // reuses each source register for its own shift.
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

int getArtsSlotByFlatIdx(const cf::CArtsSet* set, int index) {
    return set->mArtsSlots[index / 8][index % 8];
}

namespace cf {
    // Slot lookup keyed by the current slot count stored in the first word
    // (unk0): the requested slot sits at byte +4 (2 u16 entries
    // past the count word) on the row*0x10 + index*2 grid - the same strides
    // as getArtsSlotRC. Out-of-range index reads past the declared grid,
    // which is intentional (retail performs the same raw memory access).
    int CArtsSet::getArtsSlotAtCnt(unsigned int index) {
        return mArtsSlots[unk0][index];
    }

    void CArtsSet::reset() {
        // Public _sArtsSet base: same typed clears as _sArtsSet_UnkVirtualFunc1.
        unk0 = 0;
        std::memset(mArtsSlots, 0, 0x30);

        // Function-scope rowBase/p/row declaration order drives the Chaitin
        // homes to r31/r30/r29, matching the retail init loop.
        CArtsParam* rowBase;
        CArtsParam* p;
        int row;

        rowBase = mArtsParams[0];
        for (row = 0; row < 3; row++) {
            p = rowBase;
            for (int col = 0; col < 8; col++) {
                p->clearArtsRecord();
                p++;
            }
            rowBase += 8;  // 8 * 0x8c = 0x460 bytes per row
        }
    }

    CArtsParam* CArtsSet::getArtsParamRC(int index460, int index8c) {
        // Explicit strides: `&mArtsParams[index460 * 8 + index8c]` folds the
        // x8 into the 0x8c mulli (rlwinm + mulli); the explicit 0x460/0x8c
        // strides emit the retail pair of mullis.
        return &mArtsParams[index460][index8c];
    }
}

// C-ABI accessor (retail symbol is unmangled): returns the arts-param record
// at the row stamped in the first word (count*0x460) plus the given index
// stride (index*0x8c), 0x38 bytes past the CArtsSet base.
cf::CArtsParam* getArtsParamAtCnt(cf::CArtsSet* set, unsigned int index) {
    return &set->mArtsParams[set->unk0][index];
}

// name-guess: retail sArtsParamDefaultRec (.bss, constructed by this TU's
// __sinit): the record lookupArtsParamById returns when no id matches.
cf::CArtsParam sArtsParamDefaultRec;

cf::CArtsParam* lookupArtsParamById(cf::CArtsSet* artsSet, int id) {
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 8; col++) {
            if (id == artsSet->mArtsParams[row][col].unk77 &&
                artsSet->mArtsParams[row][col].mName.size() != 0) {
                return &artsSet->mArtsParams[row][col];
            }
        }
    }
    return &sArtsParamDefaultRec;
}

namespace cf {
    // Return the CArtsParam at row*0x460 + col*0x8c bytes into mArtsParams
    // (0x38 from the CArtsSet base); array indexing keeps the two mulli
    // strides separate and reuses the source registers like the retail build.
    // Accumulate the index1*0x460 and index2*0x8c strides into this(r3), so the
    // two mullis land in the source registers (r4/r0) like the retail build.
    CArtsParam* CArtsSet::getArtsParamRC2(int index1, int index2) {
        return &mArtsParams[index1][index2];
    }

    // Decompose the flat index into row/col and return the CArtsParam entry.
    CArtsParam* CArtsSet::getArtsParamByIdx(int index) {
        return &mArtsParams[index / 8][index % 8];
    }
}

void cf::CAttackSet::resetAttackSetArts() {
    std::memset(this, 0, 0xc);
    cf::CAttackParam* arr = mAttackParams;
    for (int i = 0; i < 6; i++) {
        arr[i].clearArtsRecord();
    }
}

// Attack-param record for slot `index` (base + index*0x88 + 0x10).
cf::CAttackParam* cf::CAttackSet::getAtkParam(int index) {
    return &mAttackParams[index];
}


namespace cf {
    CAttackParam::CAttackParam(){
        unk78 = 0;
        clearArtsRecord();
    }

    // Out-of-line (retail keeps this a standalone 0xE8 function that callers
    // reach with a direct bl; the in-class inline body made MWCC auto-inline
    // it into CArtsParam::clearArtsRecord instead).
    #pragma auto_inline off
void CAttackParam::clearArtsRecord(){
        mName.clear();
        mpNameStr = 0;
        unk28 = 0;
        unk2A = 1;
        unk2B = 0;
        unk2C = 0;
        unk30 = 0;
        unk34 = 0;
        unk36 = 0;
        unk3C = cf::CAttackParam::ARTS_ATK_TYPE_NONE;
        unk3E = 0;
        unk40 = 0;
        unk42 = 0;
        unk43 = 0;
        unk44 = 0;
        unk46 = 0;
        unk48 = 0;
        unk4A = 0;
        unk4C = 0;
        unk50 = 0;
        unk54 = 0;
        unk58 = 0;
        unk5A = 0;
        unk5C = 0;
        unk5E = cf::CAttackParam::ARTS_RANGE_TYPE_NORMAL;
        unk60 = 0;
        unk64 = 0;
        unk66 = cf::CAttackParam::ARTS_COND_NONE;
        unk67 = cf::CAttackParam::ARTS_PROC_NONE;
        unk68 = 0;
        unk6A = 0;
        unk72 = 0;
        unk74 = 0;
        unk77 = 0;
        unk7C = 0;
        unk80 = 0;

        std::memset(unk38, 0, sizeof(unk38));
        std::memset(unk6C, 0, sizeof(unk6C));
    }
    #pragma auto_inline on
}


int getArtsTier(int x) {
    // Returns 2 for 4..9, 1 otherwise. The explicit 0..3 case group keeps
    // its fall-through block so MWCC emits the retail subi/cmpli/ble with
    // two separate li/blr return blocks instead of a branchless select.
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
float getArtsFacing(const cf::CAttackParam* artsParam) { unsigned short raw = artsParam->unk5A; int value = raw; if (value < 0) value = 0; else if (value > 4) value = 4; return sArtsFacingRates[value]; }

// getArtsClampedRate: clamp the u16 at +0x5a to [0,5] (retail keeps the dead
// signed <0 test: lhz + cmpi/bge), then index the arts table.
float getArtsClampedRate(const cf::CAttackParam* artsParam) {
    int value = artsParam->unk5A;
    if (value < 0) {
        value = 0;
    } else if (value > 5) {
        value = 5;
    }
    return sArtsClampedRates[value];
}

// getArtsScaledSpeed: per-frame-scaled entry of the arts-speed table @0x805019A8.
float getArtsScaledSpeed(const cf::CAttackParam* artsParam) {
    int idx = artsParam->unk5A;
    float scale = 9.8f * (CDeviceVI::getSecPerFrame() * 32.0f / 2.0f);
    if (idx < 0) {
        idx = 0;
    } else if (idx > 5) {
        idx = 5;
    }
    return sArtsScaledSpeeds[idx] * scale;
}

float getArtsGaugeRate(const cf::CAttackParam* artsParam) {
    int index = artsParam->unk5A;
    if (index < 0)
        index = 0;
    else if (index > 5)
        index = 5;
    return sArtsGaugeRates[index];
}
int isArtsSpecialKind(const cf::CAttackParam* artsParam) { const unsigned short value = artsParam->unk5C; return value == 3 || value == 4 || value == 11; }
bool hasArtsGauge(const cf::CAttackParam* artsParam) {
    return artsParam->unk5C == 11;
}


// ---------------------------------------------------------------------------
// canAIUseArts - arts usability gate.
// Runs the full arts check (checkArtsFull) and rejects the arts unless the
// caller explicitly allowed every modifier flag the check may have set.
// ---------------------------------------------------------------------------
int canAIUseArts(cf::CAttackParam* param, cf::CfObjectActor* actor, int flags) {
    int result = checkArtsFull(param, actor, flags);
    if (result & 1) return 0;
    if (!(flags & 0x200) && (result & 0x80)) return 0;
    if (!(flags & 0x20) && (result & 0x20)) return 0;
    if (!(flags & 0x2) && (result & 0x2)) return 0;
    if (!(flags & 0x4) && (result & 0x4)) return 0;
    if (!(flags & 0x8) && (result & 0x8)) return 0;
    if (!(flags & 0x10) && (result & 0x10)) return 0;
    return 1;
}

// C-linkage-less imports (retail symbols are unmangled but no header declares
// them with C linkage; declared here with C++ linkage for compilation - reloc
// names at these call sites drift until the headers are updated).
extern int getEffectBankByte();
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

// ---------------------------------------------------------------------------
// checkArtsFull - arts usability check. Accumulates a flag word describing
// which gates the arts fails (bit 1 = out of range, 2 = ?, 8 = ?, 0x10 = ?,
// 0x20 = no valid target, 0x40 = ?, 0x80 = ?, 0x100 = ?). Returns the raw
// flag word; callers (canAIUseArts / ArtsGateClear) interpret it.
// ---------------------------------------------------------------------------
int checkArtsFull(cf::CAttackParam* param, cf::CfObjectActor* actor, int flags) {
    int result = 0;
    cf::CfObjectActor* owner = (cf::CfObjectActor*)actor->CBattleState_callOwnerObject();
    if (param->mName.empty()) return 1;
    if (actor == 0) return 0xfff;

    // Gate 0x40: status effects that seal arts.
    if (!(flags & 0x40) && (param->unk78 & 0x40000000)) {
        if (!(param->unk78 & 0x80004000) && actor->CBattleState_isStatusActive(0xc)) {
            result |= 0x40;
        } else if (actor->CBattleState_isStatusActive(9) || actor->CBattleState_isStatusActive(0xb)) {
            result |= 0x40;
        }
    }

    // Gate 0x80: status effects and locks that stop the actor from acting.
    if (!(flags & 0x80) && (param->unk78 & 0x40000000)) {
        if (actor->CBattleState_isStatusActive(0xcb) || actor->CBattleState_isStatusActive(0xf8) ||
            actor->CBattleState_isStatusActive(0xf) || actor->CBattleState_isStatusActive(0x10) ||
            actor->hasActorStatus(0x18) || actor->CActorParam_isBattleLocked()) {
            result |= 0x80;
        }
    }

    // Gate 0x20: is there a valid target in range?
    if (!(flags & 0x20)) {
        bool isParty = owner->unk64 & 2;
        if (isParty && owner->unk8C_3 == 7 && (param->unk78 & 0x80000000) && (int)param->unk77 == 0x10) {
            if (!hasAnyActiveSlot()) {
                result |= 0x80;
            } else {
                int artsId = findActiveEntryID(-1);
                if (artsId == -1) {
                    result |= 0x20;
                } else {
                    for (int i = 1; i < 8; i++) {
                        cf::CArtsParam* row = owner->CActorParam_getArtsSetBlock()->mArtsParams[2];
                        cf::CArtsParam* arts = &row[i];
                        if (artsId == arts->unk40) {
                            result |= checkArtsFull(arts, owner, ~0x20);
                            break;
                        }
                    }
                }
            }
        } else {
            bool chainIdle = cf::CBattleManager::getInstance()->unk20C8.field_0 == 0;
            bool chainRunning = !chainIdle;
            if (!chainRunning) {
                // Object kinds to enumerate, by target kind (unk5C) and caster side.
                u32 targetKinds[12][2] = {
                    {0, 0}, {0x100, 0x20}, {0, 0}, {0x20, 0x100}, {0, 0}, {0, 0},
                    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0x20, 0x100},
                };
                if ((int)param->unk5C != 2) {
                    CfEnumListHolder holder;
                    bool isPartyOwner = owner->unk64 & 2;
                    u32 kinds = targetKinds[(int)param->unk5C][!isPartyOwner];
                    f32 radius = param->unk60;
                    int rangeType = param->unk5E;
                    f32 coneAngle = param->unk64 * ml::deg2rad;

                    if (owner->CActorParam_UnkVirtualFunc128() != 0) {
                        s32 bonus;
                        if (owner->CActorParam_UnkVirtualFunc128()->GetSum(0x77, &bonus) &&
                            (param->unk78 & 0x40000000) && radius >= 15.0f) {
                            radius += bonus;
                            if (radius > 25.0f) radius = 25.0f;
                        }
                    }
                    if (!(param->unk78 & 0x40000000)) {
                        cf::CBattleStateEntry* entry = owner->CBattleState_lookupStatusEntry(0x95);
                        if (entry != 0) {
                            rangeType = cf::CAttackParam::ARTS_RANGE_TYPE_CONE;
                            coneAngle = entry->unk10 * ml::deg2rad;
                        }
                    }
                    if (owner->hasActorStatus(0x806)) {
                        radius *= 2.0f;
                    }
                    if (!(param->unk78 & 0x40000000)) {
                        radius = *owner->CActorParam_UnkVirtualFunc75();
                    }

                    nw4r::math::MTX34* pose = owner->CfObject_getPosSample(100);
                    ml::CVec3 pos = pose ? ((ml::CMat34*)pose)->getTranslation() : *owner->CfObject_getPosVector();
                    pos.y -= (pos.y - owner->CfObject_getPosVector()->y) / 2.0f;
                    f32 height = pos.y - owner->CfObject_getPosVector()->y;
                    if (height) {
                        radius = nw4r::math::FSqrt(height * height + radius * radius);
                    }
                    if (cf::CBattleManager::getInstance()->isChainActive()) {
                        pos = *owner->CfObject_getPosVector();
                    }

                    u32 options = 8;
                    bool isPartyActor = owner->unk64 & 2;
                    if (isPartyActor) options = 0;
                    bool isEnemy = owner->unk64 & 4;
                    if (isEnemy) {
                        if (owner->unk8C_3 == 0x8b3 || owner->unk8C_3 == 0x8b4 || owner->unk8C_3 == 0x8a0 ||
                            owner->unk8C_3 == 0x6c5 || owner->unk8C_3 == 0x5f2 || owner->unk8C_3 == 0x607 ||
                            owner->unk8C_3 == 0x60b || owner->unk8C_3 == 0x11c || owner->unk8C_3 == 0x9c5) {
                            options = 0;
                        }
                    }

                    if (rangeType == cf::CAttackParam::ARTS_RANGE_TYPE_CONE) {
                        holder.get()->startEnumObjects(kinds, 0x1000);
                        holder.get()->rebuildByDistanceCone(&pos, options, radius, coneAngle, owner->CfObjectActor_getAdjustedFacing());
                        holder.get()->filterInRange(&pos, 0, radius);
                    } else if (rangeType == cf::CAttackParam::ARTS_RANGE_TYPE_CONE_REVERSE) {
                        holder.get()->startEnumObjects(kinds, 0x1000);
                        holder.get()->filterInRange(&pos, 0, radius);
                        holder.get()->rebuildByDistanceCone(&pos, options, radius, coneAngle, ml::pi + owner->CfObjectActor_getAdjustedFacing());
                    } else if (rangeType == cf::CAttackParam::ARTS_RANGE_TYPE_DUAL_CONE) {
                        holder.get()->startEnumObjects(kinds, 0x1000);
                        holder.get()->rebuildByDualCone(&pos, options, radius, coneAngle, owner->CfObjectActor_getAdjustedFacing() + ml::pi / 2.0f,
                                                        coneAngle, owner->CfObjectActor_getAdjustedFacing() - ml::pi / 2.0f);
                        holder.get()->filterInRange(&pos, 0, radius);
                    } else if (rangeType == cf::CAttackParam::ARTS_RANGE_TYPE_RANGE) {
                        holder.get()->startEnumObjects(kinds, 0x1000);
                        holder.get()->filterInRange(&pos, options, radius);
                    } else if (rangeType == cf::CAttackParam::ARTS_RANGE_TYPE_SWEEP) {
                        holder.get()->startEnumObjects(kinds, 0x1000);
                        f32 width = param->unk64 / 100.0f;
                        holder.get()->filterInSweep(&pos, radius, width, owner->CfObjectActor_getAdjustedFacing(), options);
                        holder.get()->filterInRange(&pos, 0, radius);
                    } else if (rangeType == cf::CAttackParam::ARTS_RANGE_TYPE_TARGET_RANGE) {
                        if ((int)param->unk5C == 3 || (int)param->unk5C == 11) {
                            holder.get()->startEnumObjects(kinds, 0x1000);
                        } else {
                            int id = owner->CObjectParam_getSelfObjectId();
                            holder.get()->appendObjectById(id);
                        }
                        holder.get()->filterInRange(&pos, options, radius);
                    } else if (rangeType == cf::CAttackParam::ARTS_RANGE_TYPE_ENUM_ONLY) {
                        holder.get()->startEnumObjects(kinds, 0x1000);
                    } else {
                        if ((int)param->unk5C == 3 || (int)param->unk5C == 11) {
                            holder.get()->startEnumObjects(kinds, 0x1000);
                        } else {
                            int id = owner->CObjectParam_getSelfObjectId();
                            holder.get()->appendObjectById(id);
                        }
                        holder.get()->filterInRange(&pos, options, radius);
                    }

                    if (param->unk78 & 0x10000) {
                        holder.get()->filterLineOfSight(&(*owner->CfObject_getPosVector() + ml::CVec3(0.0f, 1.0f, 0.0f)), 0);
                    }

                    int targetCount = 0;
                    int hasSelfTarget = 0;
                    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                        cf::CfObjectActor* target = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                        if (target == 0) continue;
                        if (!(param->unk78 & 0x40000000)) {
                            ml::CVec3 diff = *target->CfObject_getPosVector() - *owner->CfObject_getPosVector();
                            f32 angle = nw4r::math::Atan2Rad(diff.x, diff.z);
                            angle -= owner->CfObject_getMoveHeadAngle();
                            while (ml::pi <= angle) angle -= ml::tau;
                            while (angle < -ml::pi) angle += ml::tau;
                            if (!target->mColi.QuerySpecDispatch(*owner->CfObject_getPosVector(), 0, 1)) {
                                if (-(*owner->CActorParam_getMoveRate() / 2.0f) > angle) continue;
                                if (angle >= *owner->CActorParam_getMoveRate() / 2.0f) continue;
                            }
                        }
                        owner->CObjectParam_getSelfObjectId();
                        if ((int)param->unk5C == 11) {
                            if (owner != target && !target->CActorParam_isBattleLocked()) targetCount++;
                        } else if ((int)param->unk5C == 3) {
                            if (!target->CActorParam_isBattleLocked()) {
                                hasSelfTarget = 1;
                                targetCount++;
                            }
                        } else {
                            if (target->getTargetId() == owner->CObjectParam_getSelfObjectId()) hasSelfTarget = 1;
                            targetCount++;
                        }
                    }
                    if ((owner->unk64 & 4) && hasSelfTarget == 0 && (int)param->unk5C != 11) result |= 0x20;
                    if (targetCount == 0) result |= 0x20;
                }
            }
        }
    }

    // Gates 0x2 / 0x4: recast timers still running.
    if (!(flags & 0x2) && param->unk80 > 0.0f) result |= 0x2;
    if (!(flags & 0x4) && param->unk7C > 0.0f) result |= 0x80;

    // Gate 0x8: hit charge.
    if (!(flags & 0x8)) {
        if (!actor->CBattleState_isStatusActive(0x30) && 0.0f > actor->CActorParam_UnkVirtualFunc43()) {
            result |= 0x8;
        }
    }

    // Gate 0x10: arts gauge cost.
    if (!(flags & 0x10) && !actor->CBattleState_isStatusActive(0x31)) {
        int cost = param->unk34;
        if (cost > 0 && cost > actor->CActorParam_getArtsGauge()) result |= 0x10;
        if ((param->unk78 & 0x40) && actor->CActorParam_getArtsGauge() < 10.0f) result |= 0x10;
    }

    // 0x100: the arts' own animation is already playing.
    if (owner->mTarget[0] != 0 && owner->mTarget[0]->getAnimEff() != 0) {
        int anim = owner->mTarget[0]->getAnimEff();
        if ((param->unk78 & 0x40000000) && 0x10 <= anim && anim <= 0x1f) {
            if (anim - 0x10 == param->unk76) result |= 0x100;
        } else if ((param->unk78 & 0x80000000) && 7 <= anim && anim <= 0xe) {
            if (anim - 7 == param->unk76) result |= 0x100;
        }
    }

    // Gate 0x200: rules of single arts, by party character (unk8C_3).
    if (!(flags & 0x200) && (owner->unk64 & 2)) {
        if (owner->unk8C_3 == 1) {
            if (param->unk78 & 0x80000000) {
                if ((int)param->unk48 == 0xea) {
                    if (owner->CActorParam_getArtsGauge() < 100.0f) result |= 0x80;
                    int scenario = CtrlRemote_TouchBitByArg(0x20);
                    if (0x108 < scenario && scenario < 0x116 && ((1 << (gmGlobalFlag42 - 1)) & 0xFE000)) {
                        result |= 0x80;
                    }
                }
            } else if (param->unk78 & 0x40000000) {
                if (param->unk78 & 0x4000) {
                    int scenario = CtrlRemote_TouchBitByArg(0x20);
                    if (0x108 < scenario && scenario < 0x116 && ((1 << (gmGlobalFlag42 - 1)) & 0xFE000)) {
                        result |= 0x80;
                    }
                } else if ((int)param->unk48 == 0x10d && owner->CActorParam_getHp() < 2.0f) {
                    result |= 0x80;
                }
            }
        }
        if (owner->unk8C_3 == 2 && (param->unk78 & 0x40000000)) {
            if ((int)param->unk48 == 0xff && owner->unk1528 == 0) result |= 0x80;
            if (owner->CBattleState_isStatusActive(0xeb) && (int)param->unk48 != 0xeb) result |= 0x80;
        }
        if (owner->unk8C_3 == 5) {
            if (param->unk78 & 0x40000000) {
                if ((owner->mTarget[0] ? owner->mTarget[0]->field374 : 0) == 0xe) result |= 0x80;
                if ((owner->mTarget[0] ? owner->mTarget[0]->field374 : 0) == 0xd) result |= 0x80;
            }
            if (owner->CActorParam_getArtsGauge() >= 100.0f) result |= 0x80;
        }
        if (owner->unk8C_3 == 6 && (param->unk78 & 0x40000000)) {
            if ((int)param->unk48 == 0xf8) {
                CfEnumListHolder summons;
                summons.get()->startEnumObjects(0x20, 0x800);
                if (summons.get()->mObjList.mCount <= 1) result |= 0x80;
            }
            if ((int)param->unk48 == 0x119 && owner->CActorParam_getStatusCount() < 3) result |= 0x80;
        }
        if (owner->unk8C_3 == 7) {
            if (param->unk78 & 0x80000000) {
                if (owner->hasActorStatus(0xb)) result |= 0x80;
                if (!hasAnyActiveSlot()) result |= 0x80;
            } else if (param->unk78 & 0x40000000) {
                if ((int)param->unk3C == cf::CAttackParam::ARTS_ATK_TYPE_4) {
                    if (getFirstFreeSlot() == -1) result |= 0x80;
                } else if ((int)param->unk77 == 0xb) {
                    if (owner->CActorParam_UnkVirtualFunc39() <= 0.2f) result |= 0x80;
                } else if ((int)param->unk77 == 0xe || (int)param->unk77 == 0xf) {
                    if (!owner->CBattleState_isStatusActive(0x10a)) result |= 0x80;
                } else if ((int)param->unk77 == 6) {
                    if (getEffectBankByte() == 0 || getFirstFreeSlot() == -1) {
                        result |= 0x80;
                    } else {
                        int bank = getEffectBankByte();
                        int found = 0;
                        for (int row = 0; row <= 1; row++) {
                            for (int col = 0; col < 8; col++) {
                                cf::CArtsParam* arts = owner->CActorParam_getArtsSetBlock()->getArtsParamRC(row, col);
                                if ((int)arts->unk3C == cf::CAttackParam::ARTS_ATK_TYPE_4 && bank == arts->unk40) found = 1;
                            }
                        }
                        if (found == 0) result |= 0x80;
                    }
                }
            }
        }
        if (owner->unk8C_3 == 8 && (param->unk78 & 0x40000000)) {
            if ((int)param->unk77 == 0xf && owner->CActorParam_getStatusCount() != 4) result |= 0x80;
        }
    }

    return result;
}

// cf::CActorParam base virtual (retail: li r3,0; blr)
void* cf::CActorParam::CBattleState_callOwnerObject() { return 0; }

// ArtsGateClear - inverted-flags arts gate: mask to 0xFFF bits, invert, run
// the full arts check, and return 1 only when the check returned 0.
int ArtsGateClear(cf::CAttackParam* param, cf::CfObjectActor* actor, int flags) {
    int result = checkArtsFull(param, actor, ~(flags & 0xFFF));
    return result == 0;
}


namespace cf {
    CArtsParam::CArtsParam(){
        clearArtsRecord();
    }

    void CArtsParam::clearArtsRecord(){
        CAttackParam::clearArtsRecord();
        unk88 = 0;
    }

    void CArtsParam::setArtsFlagByte(u8 val) {
        CtrlObjectParamArtsState* o = this->unk88;
        if (o) o->mLevel = val;
    }

    int CArtsParam::getArtsFlagByte(){
        // The installed slot's learn level, else unk2A.
        if (unk88 != nullptr) {
            return unk88->mLevel;
        }
        return unk2A;
    }
}
