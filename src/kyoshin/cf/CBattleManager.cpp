#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/menu/CMenuBattleDamage.hpp"
#include "kyoshin/cf/CPartyGauge.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/chain/CChain.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/Award.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/Random.hpp"
#include <nw4r/math/math_triangular.h>
#include <nw4r/math/math_arithmetic.h>
#include <nw4r/db/db_assert.h>
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CHelpManager.hpp"
#include "monolib/work.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/action/CActInput.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

// The state of the vision in which startMove does nothing.
cf::CVision::StateFunc sVisionRestoreBattle = &cf::CVision::restoreBattle;

// What an event does to the tension.
struct TensionEventEntry {
    u32 mWho;             // 0 the actor, 1 the other one, 2 both, 3 the party
    s16 mAmount;          // 999: the highest level
    s8 mAffinityBonus;    // more for each 1000 points of affinity between the two
    u8 mUnread1;          // nothing reads these two
    u32 mUnread2;
};

// Rows: CBattleManager::TensionEvent.
static const TensionEventEntry sTensionEvents[28] = {
    {3, 100, 0, 0, 50},
    {3, 50, 0, 0, 50},
    {3, 50, 0, 1, 0},
    {0, 5, 0, 0, 0},
    {0, 10, 0, 0, 0},
    {0, 10, 0, 0, 0},
    {1, 0, 5, 1, 0},
    {1, 25, 5, 1, 0},
    {1, 25, 5, 1, 0},
    {1, 25, 5, 1, 0},
    {0, 50, 0, 0, 0},
    {0, 5, 0, 0, 0},
    {0, -25, 0, 0, 0},
    {0, -25, 0, 0, 0},
    {0, -10, 0, 0, 0},
    {0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0},
    {0, -100, 0, 0, 0},
    {0, -200, 0, 0, 0},
    {0, -100, 0, 0, 0},
    {0, -100, 0, 0, 0},
    {0, -25, 0, 0, 0},
    {0, -40, 0, 0, 0},
    {3, 999, 0, 0, 0},
    {3, 100, 0, 0, 0},
    {3, 50, 0, 0, 0},
    {3, 25, 0, 0, 0},
    {3, 20, 0, 0, 0},
};

// name-guess: added to the damage rate in a chain attack, by tension level.
static inline f32 getTensionRate(cf::CfObjectActor* actor) {
    f32 rates[5] = {0.0f, 0.0f, 0.0f, 0.1f, 0.2f};
    return rates[actor->getTensionLevel()];
}

// Hit effect ids per element: normal and the two stronger kinds.
static const u32 sElementEffectTable[10][3] = {
    {61, 61, 61},
    {61, 62, 77},
    {63, 64, 78},
    {64, 64, 79},
    {66, 66, 66},
    {76, 76, 76},
    {68, 68, 68},
    {70, 70, 70},
    {74, 74, 74},
    {72, 72, 72}
};

// Attack sound ids per element type.
static const u32 sAttackSoundIdTable[10] = {
    0x000, 0x1AD, 0x1AA, 0x1B0, 0x1B6, 0x1BA, 0x1B5, 0x1B7, 0x1B8, 0x1B9
};

// Added to the critical rate, by tension level.
static const s16 sCritRateByTension[6] = {-20, -10, 0, 15, 30, 0};

// Chance that an art heals a quarter more, by tension level.
static const s16 sHealBonusChances[6] = {0, 0, 10, 15, 30, 0};

namespace cf {
CBattleManager* cf::CBattleManager::spInstance = nullptr;
}

#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/CSysWinBuff.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/CQuestData.hpp"

namespace cf {
void playHitSound(CfObjectActor* attacker, CfObjectActor* target);
}

s32 isFirstTargetMove(cf::CActorMove* move);

// At the end of a battle: every member of the party loses its recasts and its statuses with a time limit, and the
// tension goes back to its start.
static inline void resetPartyAfterBattle() {
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);

    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CActorParam* actor = getObjectActor(holder.get()->getObjectAt(i));
        actor->clearRecasts();
        actor->clearTimedStatuses();
        actor->initTension();
    }
}

// name-guess: turns the target towards the attacker, unless its pose is locked.
static inline void faceAttacker(cf::CfObjectActor* target, cf::CfObjectActor* attacker) {
    if (!(target->mTarget[0]->mClimbFlags & cf::CActParamAnimGame::CLIMB_ACTIVE)) {
        target->setRotY(ml::pi + attacker->getRotY());
    }
}

// name-guess: the damage values back to nothing.
static inline void clearDamage(cf::CActorMove* move) {
    move->mBaseDamage = 0.0f;
    move->mDamageRate = 0.0f;
    move->mDamage = 0.0f;
    move->mAddedDamage = 0.0f;
    move->mFullDamage = 0.0f;
}

// Category and type of an art.
static inline int artsCategory(const cf::CAttackParam* arts) { return arts->mAtkType; }
static inline int artsElem(const cf::CAttackParam* arts) { return arts->mElem; }

// World position of an actor.
static inline ml::CVec3* actorPos(cf::CfObjectActor* actor) {
    return static_cast<cf::CfObjectMove&>(*actor).getPosVector();
}

// Half-width of an actor's frontal hit cone.
static inline f32 halfHitRange(cf::CActorParam* actor) {
    f32 range = actor->getFrontAngle();
    f32 scale = 0.5f;
    return range * scale;
}

// Bounds of an actor's side hit window: the half cone widened by the window's center.
static inline f32 sideConeMin(cf::CActorParam* actor) {
    f32 center = actor->getFrontAngleRest();
    f32 range = actor->getFrontAngle();
    f32 scale = 0.5f;
    return -(range * scale + center);
}

static inline f32 sideConeMax(cf::CActorParam* actor) {
    f32 center = actor->getFrontAngleRest();
    f32 range = actor->getFrontAngle();
    f32 scale = 0.5f;
    return range * scale + center;
}

// Bearing of (x, z) in radians, relative to the given facing.
static inline f32 relativeBearing(f32 x, f32 z, f32 facing) {
    f32 bearing = nw4r::math::Atan2Rad(x, z);
    return bearing - facing;
}

// Number (from 1) of the last hit of an art. name-guess
static inline int lastHitNumber(const cf::CAttackParam* arts) { return arts->mDmgTime; }

// Damage a finished move deals, rounded.
static inline s32 roundedMoveDamage(cf::CActorMove* slot) {
    f32 sum = slot->mDamage + slot->mAddedDamage;
    if (sum < 0.0f) return 0;
    if (slot->mFlags[0].flags & cf::CActorMove::RESULT_REFLECTED) return 0;
    return (s32)(sum + (sum > 0.0f ? 0.5 : -0.5));
}

static inline void accumulateMoveDamage(f32& total, cf::CActorMove* slot) {
    total += (f32)roundedMoveDamage(slot);
}

static inline u32 getStatusId(cf::CfObjectActor* o) {
    return *o->mObjectState->getObjState();
}

static inline bool hasStatus(cf::CfObjectActor* o, int id) {
    u32 sid = getStatusId(o);
    return testActorStatus(o, &sid, id);
}

static inline void installSlot(cf::CfObjectActor* obj, cf::CfObjectActor* src, u8 typeByte) {
    cf::CAIActionSlot slot;
    slot.setActionOn(src->mObjectId, typeByte, -1, 0, 0.0f);
    obj->pushActionFront(&slot);
}

// Bit of an element in one of the sorts of tolerance (TOLERANCE_).
static inline u8 resistMask(const cf::CActorStats* bs, int idx, u8 element) {
    return bs->elemTol.mEntries[idx].mBits & element;
}

static inline bool resistBit(const cf::CActorStats* bs, int idx, int cat) {
    switch (cat) {
    case 1: case 2: case 3: return resistMask(bs, idx, cf::CElemTolerance::TOLERATES_PHYSICAL) != 0;
    case cf::ELEMENT_FIRE: return resistMask(bs, idx, cf::CElemTolerance::TOLERATES_FIRE) != 0;
    case cf::ELEMENT_WATER: return resistMask(bs, idx, cf::CElemTolerance::TOLERATES_WATER) != 0;
    case cf::ELEMENT_ELECTRIC: return resistMask(bs, idx, cf::CElemTolerance::TOLERATES_ELECTRIC) != 0;
    case cf::ELEMENT_ICE: return resistMask(bs, idx, cf::CElemTolerance::TOLERATES_ICE) != 0;
    case cf::ELEMENT_WIND: return resistMask(bs, idx, cf::CElemTolerance::TOLERATES_WIND) != 0;
    case cf::ELEMENT_EARTH: return resistMask(bs, idx, cf::CElemTolerance::TOLERATES_EARTH) != 0;
    default: return false;
    }
}

// Status categories 4..9 also resist once their resistance value reaches the threshold.
static inline int resistCheck(const cf::CActorStats* bs, int idx, int cat, int threshold) {
    switch (cat) {
    case 1: case 2: case 3:
        return resistBit(bs, idx, cat);
    case cf::ELEMENT_NONE:
        return 0;
    default:
        if (getElementResist(bs, cat) >= threshold) return 1;
        return resistBit(bs, idx, cat);
    }
}

// Weakness check: categories 1 to 3 use the absorb bit, 4 to 9 are weak when their
// resistance value is negative or their weakness bit is set.
static inline int weakCheck(const cf::CActorStats* bs, int cat) {
    switch (cat) {
    case 1: case 2: case 3:
        return resistBit(bs, cf::TOLERANCE_ABSORBS, cat);
    case cf::ELEMENT_NONE:
        return 0;
    default:
        if (getElementResist(bs, cat) < 0) return 1;
        return resistBit(bs, 3, cat);
    }
}

// Sound of a status category.
static inline u32 statusSound(int cat) {
    switch (cat) {
        case 1: return 0x1AD;
        case 2: return 0x1AA;
        case 3: return 0x1B0;
        case cf::ELEMENT_FIRE: return 0x1B6;
        case cf::ELEMENT_WATER: return 0x1BA;
        case cf::ELEMENT_ELECTRIC: return 0x1B5;
        case cf::ELEMENT_ICE: return 0x1B7;
        case cf::ELEMENT_WIND: return 0x1B8;
        case cf::ELEMENT_EARTH: return 0x1B9;
        default: return 0;
    }
}

// The move's hit flags without those the damage display does not know.
static inline int damageFlags(const cf::CActorMove* m) {
    int flags = m->mFlags[0].flags & ~(cf::CActorMove::RESULT_GUARDED | cf::CActorMove::RESULT_SET);
    flags &= ~0x8000041A;
    return flags;
}

// Whether a pointer lies in main memory.
static inline bool IsValidPtr(const void* p) {
    u32 address = (u32)p;
    return (address & 3) == 0 && address >= 0x80000000u && address < 0x93800000u;
}

namespace cf {
    // Plays the sound of the move that has hit.
    void playHitSound(CfObjectActor* attacker, CfObjectActor* target){
        CActorMove* move = attacker->getMove();

        if(move->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED){
            CfSoundMan::playSound(CfSoundMan::RECORD_COMMON, 0x192, 0, 0, 0.6f);
            CfSoundMan::playSound(CfSoundMan::RECORD_COMMON, 0x191, 0, 0, 0.6f);
        }else if(move->mFlags[0].flags & cf::CActorMove::RESULT_ARTS_GUARDED){
            CfSoundMan::playSound(CfSoundMan::RECORD_COMMON, 0x1C5, 0, 0, 0.6f);
        }else{
            cf::CAttackParam* sub = move->mArts;

            if(sub != nullptr){
                if(sub->mFlags & CAttackParam::ARTS_FLAG_HIT_SOUND_A){
                    if((s32)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED ||
                    (s32)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED){
                        if(!(sub->mFlags & CAttackParam::ARTS_FLAG_HIT_EFFECT_3)){
                            CfSoundMan::playSound(CfSoundMan::RECORD_COMMON, 0x1B4, 0, 0, 0.6f);
                            return;
                        }
                    }else if(!(sub->mFlags & CAttackParam::ARTS_FLAG_HIT_EFFECT_3)){
                        CfSoundMan::playSound(CfSoundMan::RECORD_COMMON, 0x1B5, 0, 0, 0.6f);
                        return;
                    }
                }else if((sub->mFlags & CAttackParam::ARTS_FLAG_HIT_SOUND_B)
                && !(sub->mFlags & CAttackParam::ARTS_FLAG_HIT_EFFECT_3)){
                    CfSoundMan::playSound(CfSoundMan::RECORD_COMMON, 0x1B5, 0, 0, 0.6f);
                    return;
                }
                
                u16 type = sub->mElem;
                if((s32)type == 1){
                    if(sub->mFlags & CAttackParam::ARTS_FLAG_HIT_EFFECT_2){
                        CfSoundMan::playSound(CfSoundMan::RECORD_COMMON, 0x1AF, 0, 0, 0.6f);
                    }else{
                        if(target != nullptr && (target->mKindFlags & cf::CfObject::KIND_PC)){
                            cf::CtrlObjectParamEntry* arts = CtrlObjectParamWork::getCharEntry(target->mDataIndex);
                            arts->equip.getStats(cf::CtrlObjectParamEquipStats::SLOT_BODY);
                        }

                        if((s32)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED ||
                        (s32)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED){
                            CfSoundMan::playSound(CfSoundMan::RECORD_COMMON, 0x1AE, 0, 0, 0.6f);
                        }else{
                            CfSoundMan::playSound(CfSoundMan::RECORD_COMMON, 0x1AD, 0, 0, 0.6f);
                        }
                    }
                }else if((s32)type == 2){
                    if(sub->mFlags & CAttackParam::ARTS_FLAG_HIT_EFFECT_2){
                        CfSoundMan::playSound(CfSoundMan::RECORD_COMMON, 0x1AC, 0, 0, 0.6f);
                    }else{
                        if(target != nullptr && (target->mKindFlags & cf::CfObject::KIND_PC)){
                            cf::CtrlObjectParamEntry* arts = CtrlObjectParamWork::getCharEntry(target->mDataIndex);
                            arts->equip.getStats(cf::CtrlObjectParamEquipStats::SLOT_BODY);
                        }

                        if((s32)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED ||
                        (s32)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED){
                            CfSoundMan::playSound(CfSoundMan::RECORD_COMMON, 0x1AB, 0, 0, 0.6f);
                        }else{
                            CfSoundMan::playSound(CfSoundMan::RECORD_COMMON, 0x1AA, 0, 0, 0.6f);
                        }
                    }
                }else{
                    u32 soundId = sAttackSoundIdTable[type];
                    CfSoundMan::playSound(CfSoundMan::RECORD_COMMON, soundId, 0, 0, 0.6f);
                }
            }
        }
    }
}

// Whether the move is the one that stands for all targets of the art, for what happens once only: the original, or the
// copy for the first target that is left when the original has none.
s32 isFirstTargetMove(cf::CActorMove* move) {
    s32 result = 0;
    if ((move->mFlags[1].flags & cf::CActorMove::MOVE_SPREAD) == 0) {
        result = 1;
    } else {
        cf::CActorMove* parent = move->mParent;
        if (parent != nullptr) {
            if (!parent->isMainTargetListed() || findObjectById(parent->mTargetId) == nullptr) {
                for (s32 j = 0; j < 16; j++) {
                    if (move->mTargetIds[j] != 0) {
                        u32 id = move->mTargetIds[j];
                        if (id == move->mTargetId) {
                            result = 1;
                        }
                        break;
                    }
                }
            }
        }
    }
    return result;
}

// Factor on the hate the actor draws with a move, from its statuses and skills. Never below 0.
f32 getHateRate(cf::CfObjectActor* actor, cf::CActorMove* move) {
    if (actor == nullptr || move == nullptr) return 1.0f;

    f32 result = 1.0f;
    u32 flags = move->mFlags[1].flags;
    s32 percent;

    if (flags & cf::CActorMove::MOVE_ATTACK) {
        if (actor->isStatusActive(cf::BATTLE_STATUS_ATTACK_HATE_DOWN)) {
            cf::CBattleStateEntry* entry = actor->findStatusEntry(cf::BATTLE_STATUS_ATTACK_HATE_DOWN);
            result -= 0.01f * (f32)entry->mValue;
        }
    } else if (flags & (cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_TALENT_ARTS)) {
        if (actor->isStatusActive(cf::BATTLE_STATUS_ARTS_HATE_DOWN)) {
            cf::CBattleStateEntry* entry = actor->findStatusEntry(cf::BATTLE_STATUS_ARTS_HATE_DOWN);
            result -= 0.01f * (f32)entry->mValue;
        }
    }

    if (actor->isStatusActive(cf::BATTLE_STATUS_HATE_UP)) {
        cf::CBattleStateEntry* entry = actor->findStatusEntry(cf::BATTLE_STATUS_HATE_UP);
        result += 0.01f * (f32)entry->mValue;
    }

    if (actor->isStatusActive(cf::BATTLE_STATUS_HATE_DOWN)) {
        cf::CBattleStateEntry* entry = actor->findStatusEntry(cf::BATTLE_STATUS_HATE_DOWN);
        result -= 0.01f * (f32)entry->mValue;
    }

    if (actor->getSkillTable() != nullptr) {
        if (move->mFlags[1].flags & (cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_TALENT_ARTS)) {
            if (actor->getSkillTable()->GetSum(cf::SKILL_ARTS_HATE_DOWN, &percent)) {
                result -= 0.01f * (f32)percent;
            }
        }

        if (move->mDamage > 0.0f) {
            if (actor->getSkillTable()->GetSum(cf::SKILL_DAMAGE_HATE_UP, &percent)) {
                result += 0.01f * (f32)percent;
            }
        }

        if (actor->getSkillTable()->GetSum(cf::SKILL_HELD_STATUS_HATE_DOWN, &percent)) {
            if (actor->mHeldStatusId != 0) {
                result -= 0.01f * (f32)percent;
            }
        }

        if (actor->getSkillTable()->GetSum(cf::SKILL_UNARMOURED_HATE_UP, &percent)) {
            if (actor->mActorFlags & cf::CActorParam::ACTOR_FLAG_UNARMOURED) {
                result += 0.01f * (f32)percent;
            }
        }
    }

    if (result < 0.0f) result = 0.0f;
    return result;
}

// Factor on what the target gets back when the giver heals it with a move; the giver and the move may be missing.
float cf::CBattleManager::getHealRate(cf::CfObjectActor* giver, cf::CfObjectActor* target,
                                           cf::CActorMove* move) {
    float result = 1.0f;
    s32 percent;
    cf::CAttackParam* arts;

    if (move != nullptr) {
        arts = move->mArts;
    } else {
        arts = nullptr;
    }

    if (target != nullptr) {
        if (target->isStatusActive(cf::BATTLE_STATUS_NATURAL_RECOVERY_UP)) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_NATURAL_RECOVERY_UP);
            result += 0.01f * (f32)entry->mValue;
        } else if (target->isStatusActive(cf::BATTLE_STATUS_NATURAL_RECOVERY_DOWN)) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_NATURAL_RECOVERY_DOWN);
            result += 0.01f * (f32)entry->mValue;
        }

        if (target->getSkillTable() != nullptr && arts != nullptr &&
            (arts->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS) && artsCategory(arts) == cf::CAttackParam::ARTS_ATK_TYPE_EFFECT) {
            if (target->getSkillTable()->GetSum(cf::SKILL_HEAL_TAKEN_UP, &percent)) {
                result += 0.01f * (f32)percent;
            }
        }
    }

    if (giver != nullptr) {
        // The chain helps healing arts, too.
        if (arts == nullptr || artsCategory(arts) == cf::CAttackParam::ARTS_ATK_TYPE_EFFECT) {
            if (cf::CBattleManager::spInstance->mChain.isMember(giver)) {
                result += cf::CBattleManager::spInstance->mChain.mChainCombo.mGauge.mVal1;
            }
        }

        if (giver->getSkillTable() != nullptr) {
            if (arts != nullptr && (arts->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS) && artsCategory(arts) == cf::CAttackParam::ARTS_ATK_TYPE_EFFECT) {
                if (giver->getSkillTable()->GetSum(cf::SKILL_HEAL_UP, &percent)) {
                    result += 0.01f * (f32)percent;
                }
            }

            if (arts != nullptr && (arts->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS) && artsElem(arts) == cf::ELEMENT_WATER) {
                if (giver->getSkillTable()->GetSum(cf::SKILL_WATER_HEAL_UP, &percent)) {
                    result += 0.01f * (f32)percent;
                }
            }

            // More for one of its own side with less than half of its HP.
            if (arts != nullptr && (arts->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS)) {
                if (giver->getSkillTable()->GetSum(cf::SKILL_HEAL_UP_FOR_LOW_HP, &percent) &&
                    target != nullptr &&
                    giver->isSameSide(target) &&
                    target->getHpRatio() < 0.5f) {
                    result += 0.01f * (f32)percent;
                }
            }
        }
    }

    return result;
}

namespace cf {
    CBattleManager::CBattleManager() : mFlags(0) {
        mtl::ALLOC_HANDLE heapIndex = CWorkThreadSystem::getWorkMem();
        mActors.reserve(heapIndex, 64);
        mPartyActors.reserve(heapIndex, 8);
        mEnemyActors.reserve(heapIndex, 56);
        mBattleEventList.reserve(heapIndex, 4);
        ::getInstance()->registerFactoryEvent(this);
        mVision.mCleanUpTimer = 0.0f;
    }

    CBattleManager::~CBattleManager(){
        ::getInstance()->unlinkFactory(this);
    }

    CBattleManager* CBattleManager::getInstance() {
        return cf::CBattleManager::spInstance;
    }

    void CBattleManager::create(){
        cf::CBattleManager::spInstance = new (mtl::MemManager::getHandleMEM1()) CBattleManager();
    }

    void CBattleManager::destroy(){
        if(cf::CBattleManager::spInstance != nullptr){
            delete cf::CBattleManager::spInstance;
            cf::CBattleManager::spInstance = nullptr;
        }
    }

    void CBattleManager::resetBattleState(){
        mActors.clear();
        mPartyActors.clear();
        mEnemyActors.clear();
        mVision.reset();
        mArtsCombo.reset();
        mChain.reset();
        mVisionTell.reset();
        mSuddenCommu.reset();
        mSuddenCommu.resetPairTimer();
        mTimeScaleLeft = 0.0f;
        mTimeScaleTargets = 0;
        mTimeScale = 0.0f;
        mVision.mNextMoveSerial = 0;
        mDefeats.clear();
        setFlag(BATTLE_FLAG_COUNTS_DEFEATS, 0);
    }
}

// Per-frame update: counts the art timer down, updates the parts and once a second
// removes the actors that have left the field or died.
void cf::CBattleManager::update() {
    // The frame time in seconds.
    f32 delta = gmScene->getFrameDelta() * (1.0f / 30.0f);

    if (checkFlag(BATTLE_FLAG_VOICE_EVENT)) {
        clearFlags(BATTLE_FLAG_VOICE_EVENT);
        gmGameFlags |= GAME_FLAG_VOICE_EVENT;
    }

    mVision.update();
    mPartyGauge.tickDecay();
    mArtsCombo.updateTimer();
    mChain.UpdatePerFrame();
    mVisionTell.update();
    mSuddenCommu.update();
    suddenCommuStubUpdate(&mSuddenCommu.unk28);
    awardBattleEnd();

    if (mTimeScaleLeft > 0.0f) {
        mTimeScaleLeft -= delta;
        if (mTimeScaleLeft < 0.0f) {
            resetTimeScale();
        } else {
            applyTimeScale(mTimeScale, mTimeScaleTargets);
        }
    }

    if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        // Once per second, drops actors that left the field and unregisters a dead one.
        // One per pass: unregistering changes the list.
        mVision.mCleanUpTimer += delta;
        if (mVision.mCleanUpTimer >= 1.0f) {
            for (reslist<cf::CfObjectActor*>::iterator it = mActors.begin(); it != mActors.end(); ++it) {
                cf::CfObjectActor* obj = *it;
                if (!cf::CfGameManager::isObjectAlive(obj)) {
                    mActors.remove(obj);
                    for (reslist<cf::CfObjectActor*>::iterator it = mPartyActors.begin(); it != mPartyActors.end(); ++it) {
                        cf::CfObjectActor* item = *it;
                        if (obj == item) {
                            mPartyActors.remove(item);
                            break;
                        }
                    }
                    for (reslist<cf::CfObjectActor*>::iterator it = mEnemyActors.begin(); it != mEnemyActors.end(); ++it) {
                        cf::CfObjectActor* item = *it;
                        if (obj == item) {
                            mEnemyActors.remove(item);
                            break;
                        }
                    }
                    break;
                }
                if (obj != nullptr) {
                    u32 state = *obj->mObjectState->getObjState();
                    if (testActorStatus(obj, &state, cf::ACTOR_STATE_OUT_OF_BATTLE)) {
                        unregisterBattleActor(obj);
                        break;
                    }
                }
            }
            mVision.mCleanUpTimer = 0.0f;
        }
    }
}

// Takes a party member out of battle at the end of the last fight.
static inline void endBattleStance(cf::CfObjectActor* actor) { // name-guess
    actor->mObjectState->clearObjState(cf::ACTOR_STATE_TARGET_DEFEATED);
    actor->mObjectState->clearObjState(cf::ACTOR_STATE_NO_TARGET);
    actor->mObjectState->clearObjState(cf::ACTOR_STATE_START_EFFECTS_DONE);
    actor->setActorStatus(cf::ACTOR_STATE_NOT_ATTACKED_YET);
    actor->setActorStatus(cf::ACTOR_STATE_NOT_HIT_YET);
}

namespace cf {
    void CBattleManager::FactoryEvent2(CfObject* obj){
        // An object has been removed.
        if(obj->mKindFlags & cf::CfObject::KIND_EFFECT){
            this->detachVisionEffect(dynamic_cast<cf::CfObjectEff*>(obj));
            return;
        }

        // Only party members and enemies take part in battles.
        if(!(obj->mKindFlags & cf::CfObject::KIND_PC) && !(obj->mKindFlags & cf::CfObject::KIND_ENE)) return;

        cf::CfObjectActor* target = getObjectActor(obj);

        // Unregisters the target everywhere when it takes part in the battle.
        if(mActors.find(target) != mActors.end()){
            mActors.remove(target);
            mChain.removeObject(target);

            if(target->mKindFlags & cf::CfObject::KIND_PC){
                mPartyActors.remove(target);
            }else{
                mEnemyActors.remove(target);
            }

            if(cf::CBattleManager::spInstance->mEnemyActors.size() != 0) return;
            onEnemiesGone();
            if(cf::CBattleManager::spInstance->mActors.size() != 0) return;

            for(int i = 0; i < 3; i++){
                cf::CfObjectActor* action = getObjectActor(cf::CfGameManager::getPlayer(i));
                if(action != nullptr){
                    endBattleStance(action);
                }
            }

            setFlag(BATTLE_FLAG_NO_ATTACK_YET, 1);
            gmPauseFlags &= ~PAUSE_FLAG_VISION_BGM;
            mChain.discardVoice();

            resetPartyAfterBattle();
        }
    }
}

void cf::CBattleManager::registerBattleActor(cf::CfObjectActor* actor) {
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) return;

    if (actor->mActorFlags & cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE) return;
    if (actor->mActorFlags & cf::CActorParam::ACTOR_FLAG_NOT_LISTED) return;

    if (mActors.find(actor) == mActors.end() && !actor->isDead()) {
        mActors.push_back(actor);
        mChain.addActor(actor);
        if (actor->mKindFlags & cf::CfObject::KIND_PC) {
            mPartyActors.push_back(actor);
        } else {
            mEnemyActors.push_back(actor);
        }

        actor->mImpl->onJoinBattle();
        broadcastHate(actor, 0, 0, 0, 0, 0);

        // Tells every battle event.
        for (reslist<cf::IBattleEvent*>::iterator it = mBattleEventList.begin(); it != mBattleEventList.end(); ++it) {
            (*it)->onActorRegister(actor);
        }

        // The first member of the party starts the battle for the voices, the awards and the encouragement.
        int count = getPartyActorCount();
        if (count <= 1 && (actor->mKindFlags & cf::CfObject::KIND_PC)) {
            CCharVoiceMan::startBattle();
            resetAwardState();
            mSuddenCommu.resetPairTimer();
        }

        if (actor->mKindFlags & cf::CfObject::KIND_ENE) {
            static_cast<cf::CfObjectImplEne*>(actor->mImpl)->callGroupToBattle();
            CCharVoiceMan::noteBattleBeginEnemy(actor);
        }
    } else {
        actor->isDead();
    }
}

void cf::CBattleManager::unregisterBattleActor(cf::CfObjectActor* target) {
    if(cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) return;

    // Only actors that take part in the battle can be removed.
    if(mActors.find(target) != mActors.end()){
        mActors.remove(target);
        mChain.removeObject(target);

        if(target->mKindFlags & cf::CfObject::KIND_PC){
            mPartyActors.remove(target);
        }else{
            mEnemyActors.remove(target);
        }
    }else{
        return;
    }

    target->mImpl->onLeaveBattle();

    target->initHateTable();

    if(target->mKindFlags & cf::CfObject::KIND_ENE){
        target->clearRecasts();
        target->clearTimedStatuses();
        target->setTargetId(0);
    }

    // Tells every battle event.
    for (reslist<cf::IBattleEvent*>::iterator it = mBattleEventList.begin(); it != mBattleEventList.end(); ++it) {
        cf::IBattleEvent* event = *it;
        event->onActorUnregister(target);
    }

    // Retail walks the list here too and does nothing with it.
    for (reslist<cf::CfObjectActor*>::iterator it = mActors.begin(); it != mActors.end(); ++it) {}

    if(cf::CBattleManager::spInstance->mEnemyActors.size() != 0) return;
    onEnemiesGone();
    if(!(target->mKindFlags & cf::CfObject::KIND_ENE)){
        if(cf::CBattleManager::spInstance->mActors.size() != 0) return;
    }

    for(int i = 0; i < 3; i++){
        cf::CfObjectActor* action = getObjectActor(cf::CfGameManager::getPlayer(i));
        if(action != nullptr){
            endBattleStance(action);
        }
    }

    setFlag(BATTLE_FLAG_NO_ATTACK_YET, 1);

    gmPauseFlags &= ~PAUSE_FLAG_VISION_BGM;
    mChain.discardVoice();

    resetPartyAfterBattle();
}

// Whether the actor takes part in the battle.
bool cf::CBattleManager::isBattleMember(cf::CfObjectActor* actor) {
    return mActors.find(actor) != mActors.end();
}

void cf::CBattleManager::startMove(cf::CfObjectActor* actor, u32 param) {
    // Not while the battle is put back after a vision.
    if (mVision.isState(sVisionRestoreBattle)) {
        return;
    }

    if (mActors.find(actor) == mActors.end()) {
        registerBattleActor(actor);
    }

    // The selected move and its art.
    cf::CActorMove* sub = actor->getSelectedMove();
    cf::CAttackParam* subObj = sub->mArts;
    if (subObj == nullptr) return;
    if (sub->mActionNo == 0) return;

    // Who the art is aimed at.
    u32 targetId;
    if (actor->mKindFlags & cf::CfObject::KIND_PC) {
        cf::CfObjectPc* pc = getCfObjectPc(actor);
        targetId = sub->mTargetId == 0 ? pc->getTargetId() : sub->mTargetId;
        if (targetId == 0) return;
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        if (static_cast<cf::CfObjectMove*>(pc) == player) {
            checkFlag(BATTLE_FLAG_NO_ATTACK_YET);
        }
    } else {
        targetId = actor->getTargetId();
    }

    // The target must be a party member or an enemy.
    cf::CfObject* targetObj = findObjectById(targetId);
    if (targetObj == nullptr) return;
    if (!(targetObj->mKindFlags & cf::CfObject::KIND_ENE) && !(targetObj->mKindFlags & cf::CfObject::KIND_PC)) return;
    cf::CfObjectActor* res = getObjectActor(targetObj);

    // A move that is not kept starts afresh.
    if (!(sub->mFlags[1].flags & cf::CActorMove::MOVE_PRECALCULATED)) {
        sub->mFlags[0].flags = 0;
        sub->mFlags[1].flags &= 0xFFFF0F00;
        std::memset(sub->mTargetIds, 0, sizeof(sub->mTargetIds));
        sub->mTargetHp = res->getHp();
    }

    CCharVoiceMan::noteMonadoArts(actor);
    mChain.onArtsStart(actor);
    workOutMove(actor, res, sub);

    // What to look for by ArtsTarget: column 0 for party members, column 1 for enemies.
    u32 enumMask[12][2] = {
        {0, 0}, {cf::CfObjEnumList::ENUM_ENE, cf::CfObjEnumList::ENUM_PC},
        {cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_ENE},
        {cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_ENE},
        {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
        {0, 0}, {cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_ENE}
    };

    {
        CfEnumListHolder holder;

        f32 power = subObj->getRadius();
        f32 range = ml::math::degToRad(subObj->mRangeVal);
        u32 mask = enumMask[subObj->mTargetType][!(actor->mKindFlags & cf::CfObject::KIND_PC)];
        s32 shape = subObj->mRangeType;

        // A skill raises the range of the art.
        s32 bonus;
        if (actor->getSkillTable() != nullptr &&
            actor->getSkillTable()->GetSum(cf::SKILL_ARTS_RANGE_UP, &bonus) &&
            (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS) && 20.0f >= power && power >= 15.0f) {
            power += (f32)bonus;
            if (power > 25.0f) {
                power = 25.0f;
            }
        }

        // Doubled range for arts of enemies that have to be cast.
        if ((subObj->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS) && (actor->mKindFlags & cf::CfObject::KIND_ENE) &&
            subObj->mCast) {
            power *= 2.0f;
        }

        // Origin: the effect point 100, or else the actor's position, with the height
        // eased halfway back to the actor. The remaining drop extends the reach.
        ml::CMat34* sample = actor->getEffectPointMatrix(0x64);
        ml::CVec3 origin;
        origin.set(sample != nullptr
            ? sample->getTranslation()
            : *actor->getPosVector());
        origin.y -= (origin.y - actor->getPosVector()->y) / 2.0f;
        f32 dy = origin.y - actor->getPosVector()->y;
        if (dy) {
            power = nw4r::math::FSqrt(dy * dy + power * power);
        }

        f32 facing = actor->getAdjustedFacing();
        if (cf::CBattleManager::spInstance->mChain.isRunning()) {
            origin = *actor->getPosVector();
        }

        // The auto attack can be spread to a cone.
        if (!(subObj->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS)) {
            cf::CBattleStateEntry* entry = actor->findStatusEntry(cf::BATTLE_STATUS_ATTACK_CONE);
            if (entry != nullptr) {
                range = (f32)entry->mValue * ml::deg2rad;
                shape = cf::CAttackParam::ARTS_RANGE_TYPE_CONE;
            }
        }

        u32 filter = cf::CfObjEnumList::FILTER_LINE_FREE;
        if (actor->mKindFlags & cf::CfObject::KIND_PC) {
            filter = 0;
        }
        if (actor->mKindFlags & cf::CfObject::KIND_ENE) {
            u16 id = actor->mDataIndex;
            if (id == 0x8B3 || id == 0x8B4 || id == 0x8A0 || id == 0x6C5 || id == 0x5F2 ||
                id == 0x607 || id == 0x60B || id == 0x11C || id == 0x9C5) {
                filter = 0;
            }
        }

        if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_CONE) {
            holder.get()->startEnumObjects(mask, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
            holder.get()->filterInCone(&origin, filter, power, range, facing);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_CONE_REVERSE) {
            holder.get()->startEnumObjects(mask, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
            holder.get()->filterInCone(&origin, filter, power, range, facing + ml::pi);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_DUAL_CONE) {
            holder.get()->startEnumObjects(mask, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
            holder.get()->filterInTwoCones(&origin, filter, power, range, facing + ml::pi / 2.0f,
                                            range, facing - ml::pi / 2.0f);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_RANGE) {
            holder.get()->startEnumObjects(mask, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
            holder.get()->filterInRange(&origin, filter, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_SWEEP) {
            holder.get()->startEnumObjects(mask, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
            range = (f32)subObj->mRangeVal / 100.0f;
            holder.get()->filterNearLine(&origin, power, range, facing, filter);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_TARGET_RANGE) {
            holder.get()->startEnumObjects(mask, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
            range = (f32)subObj->mRangeVal / 100.0f;
            ml::CVec3* pos = res->getPosVector();
            holder.get()->filterInRange(pos, filter, range);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_ENUM_ONLY) {
            holder.get()->startEnumObjects(mask, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
        } else {
            holder.get()->clear();
            if ((int)subObj->mTargetType == cf::CAttackParam::ARTS_TARGET_SELF) {
                holder.get()->appendObjectById(actor->mObjectId);
            } else {
                holder.get()->appendObjectById(res->mObjectId);
                holder.get()->filterInRange(&origin, 0, power);
            }
        }

        // Self-targeting arts always include the user.
        if ((int)subObj->mTargetType == cf::CAttackParam::ARTS_TARGET_SELF) {
            bool found = false;
            u32 selfId;
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                selfId = actor->mObjectId;
                u32 objId = holder.get()->getObjectIdAt(i);
                if (objId == selfId) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                holder.get()->appendObjectById(actor->mObjectId);
            }
        }

        // Records those that are alive, without the user when the art is for the other allies.
        holder.get();
        std::memset(sub->mTargetIds, 0, sizeof(sub->mTargetIds));
        u32 i = 0;
        int n = 0;
        for (; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjectActor* o = getObjectActor(holder.get()->getObjectAt(i));
            if (!o->isDead() &&
                ((int)subObj->mTargetType != cf::CAttackParam::ARTS_TARGET_OTHER_ALLIES || o != actor)) {
                sub->mTargetIds[n++] = o->mObjectId;
            }
        }
    }

    // Copies the current move into the selected one and publishes it.
    if (!(sub->mFlags[1].flags & cf::CActorMove::MOVE_PRECALCULATED)) {
        actor->clearMoves();
    }
    cf::CActorMove* snapshot = actor->getMove();
    *snapshot = *sub;
    *actor->getMoveSnapshot() = *snapshot;

    if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        if (!actor->isStatusActive(cf::BATTLE_STATUS_NO_RECAST)) {
            subObj->mRecastLeft = subObj->getRecast();
        }
        if (!actor->isStatusActive(0x30)) {
            actor->addValue08(0.0f);
        }
        if (!actor->isStatusActive(cf::BATTLE_STATUS_NO_TP_COST)) {
            f32 penalty = (f32)subObj->mTp;
            if (penalty < 0.0f) {
                if (actor->isStatusActive(cf::BATTLE_STATUS_ARTS_TP_GAIN_DOWN)) {
                    cf::CBattleStateEntry* entry = actor->findStatusEntry(cf::BATTLE_STATUS_ARTS_TP_GAIN_DOWN);
                    if (entry != nullptr) {
                        penalty *= 1.0f -
                                   (f32)entry->mValue / 100.0f;
                    }
                }
            }
            actor->addTp(-penalty);
        }
    }

    if (actor->mDataIndex == cf::CHARA_SHULK && (actor->mKindFlags & cf::CfObject::KIND_PC) &&
        (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_MONADO)) {
        cf::CArtsSet* artsSet = actor->getArtsSet();
        artsSet->mActiveRow = 0;
        actor->clearStatusId(cf::BATTLE_STATUS_MONADO_ARTS);
    }

    if (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS) {
        if (actor->mKindFlags & cf::CfObject::KIND_PC) {
            if (subObj->mArtsId != 1) {
                CTaskGameEff::createCasterEffect(0x7A, static_cast<cf::CfObjectMove*>(actor));
                s32 tension = 0;
                if (actor->getSkillTable() != nullptr) {
                    cf::CActorParamSkillTable* skills = actor->getSkillTable();
                    skills->GetSum(cf::SKILL_ARTS_TENSION, &tension);
                }
                cf::CBattleManager::spInstance->applyTensionEvent(actor, nullptr, cf::CBattleManager::TENSION_EVENT_ARTS_USED, tension);
            }
        } else {
            if (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_TALENT) {
                CTaskGameEff::createCasterEffect(0x7D, static_cast<cf::CfObjectMove*>(actor));
            } else {
                CTaskGameEff::createCasterEffect(0x7C, static_cast<cf::CfObjectMove*>(actor));
            }
        }
        countArtsUse(actor);
        CCharVoiceMan::enqueueArtsVoice(actor);
    } else {
        CCharVoiceMan::enqueueAttackVoice(actor);
        if (sub->mFlags[1].flags & cf::CActorMove::MOVE_COUNTER) {
            CMenuBattleDamage::showLabel(actor->mObjectId, CMenuBattleDamage::LABEL_MESSAGE_COUNTER,
                                         CMenuBattleDamage::LABEL_MESSAGE);
        } else if (sub->mFlags[1].flags & cf::CActorMove::MOVE_DOUBLE_ATTACK) {
            CMenuBattleDamage::showLabel(actor->mObjectId, CMenuBattleDamage::LABEL_MESSAGE_DOUBLE_ATTACK,
                                         CMenuBattleDamage::LABEL_MESSAGE);
        }
    }

    if (actor->getSkillTable() != nullptr) {
        if (isFirstTargetMove(sub) != 0) {
            cf::CActorParamSkillTable* skill3 = actor->getSkillTable();
            if (skill3->TestBit(cf::SKILL_TALENT_ARTS_TENSION) != 0) {
                if (sub->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) {
                    if (subObj->mArtsId != 1) {
                        actor->setTensionLevel(actor->getTensionLevel() + 1);
                    }
                } else if (sub->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) {
                    if (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_MONADO) {
                        actor->setTensionLevel(actor->getTensionLevel() + 1);
                    }
                }
            }
        }
    }
}

// Works out one move against one target: rolls the dice, works out from which side the blow
// comes and passes the move on by its art type.
void cf::CBattleManager::workOutMove(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    if(target == nullptr) return;

    if(move->mFlags[1].flags & cf::CActorMove::MOVE_WORKED_OUT) return;

    // The dice of the move. Two flags fix those of the healing and of the damage.
    for(int i = 0; i < cf::CActorMove::ROLL_COUNT; i++){
        if(move->mFlags[1].flags & cf::CActorMove::MOVE_ROLLED) continue;
        move->mRolls[i] = ml::math::mtRand(100);
        if(checkFlag(BATTLE_FLAG_ROLLS_99) != 0){
            if(i == cf::CActorMove::ROLL_DAMAGE || i == cf::CActorMove::ROLL_HEAL) move->mRolls[i] = 0x63;
        }else if(checkFlag(BATTLE_FLAG_ROLLS_0) != 0){
            if(i == cf::CActorMove::ROLL_DAMAGE || i == cf::CActorMove::ROLL_HEAL) move->mRolls[i] = 0;
        }
    }

    move->mFlags[1].flags |= cf::CActorMove::MOVE_ROLLED | cf::CActorMove::MOVE_SET;
    cf::CAttackParam* sub = move->mArts;
    if(sub == nullptr) return;

    // Bearing from the attacker to the target.
    ml::CVec3* objPos = actorPos(attacker);
    ml::CVec3 diff = *actorPos(target) - *objPos;

    // Relative angle, wrapped into [-pi, pi).
    f32 angle;
    if(target->mKindFlags & cf::CfObject::KIND_PC){
        f32 bearing = nw4r::math::Atan2Rad(diff.x, diff.z);
        angle = bearing - target->getRotY();
        while(ml::pi <= angle) angle -= ml::tau;
        while(angle < -ml::pi) angle += ml::tau;
    }else{
        CActInput* input = target->getController();
        angle = relativeBearing(diff.x, diff.z, input->mMoveAngle);
        while(ml::pi <= angle) angle -= ml::tau;
        while(angle < -ml::pi) angle += ml::tau;
    }

    // From which side the blow comes.
    if(-halfHitRange(target) <= angle &&
       angle <= halfHitRange(target)){
        move->mFlags[0].flags |= cf::CActorMove::RESULT_BACK | cf::CActorMove::RESULT_SET;
    }else{
        if(sideConeMin(target) <= angle &&
           angle <= sideConeMax(target)){
            move->mFlags[0].flags |= cf::CActorMove::RESULT_SIDE | cf::CActorMove::RESULT_SET;
        }else{
            move->mFlags[0].flags |= cf::CActorMove::RESULT_FRONT | cf::CActorMove::RESULT_SET;
        }
    }

    switch(sub->mAtkType){
    case cf::CAttackParam::ARTS_ATK_TYPE_PHYSICAL:
    case cf::CAttackParam::ARTS_ATK_TYPE_ETHER:
        workOutBlow(attacker, target, move);
        break;
    case cf::CAttackParam::ARTS_ATK_TYPE_EFFECT:
        workOutEffect(attacker, target, move);
        break;
    case cf::CAttackParam::ARTS_ATK_TYPE_AURA:
    case cf::CAttackParam::ARTS_ATK_TYPE_AURA_PHYSICAL:
    case cf::CAttackParam::ARTS_ATK_TYPE_AURA_ETHER:
        workOutAura(attacker, target, move);
        break;
    }

    move->mFlags[1].flags |= cf::CActorMove::MOVE_WORKED_OUT | cf::CActorMove::MOVE_SET;
    move->mSerial = mVision.mNextMoveSerial;
    mVision.mNextMoveSerial++;
}

// Knocks the target back, unless it is down or guards it.
static inline void knockBack(cf::CfObjectActor* enemy, cf::CActorMove* move) { // name-guess
    if (!enemy->isStatusActive(cf::BATTLE_STATUS_FAINT) &&
        !enemy->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
        if (enemy->isStatusActive(cf::BATTLE_STATUS_KNOCK_BACK_GUARD)) {
            cf::CBattleStateEntry* e = enemy->findStatusEntry(cf::BATTLE_STATUS_KNOCK_BACK_GUARD);
            if ((s32)move->mRolls[cf::CActorMove::ROLL_STATUS_GUARD] >= e->mValue) {
                move->mFlags[0].flags |= cf::CActorMove::RESULT_KNOCK_BACK | cf::CActorMove::RESULT_SET;
            }
        } else {
            move->mFlags[0].flags |= cf::CActorMove::RESULT_KNOCK_BACK | cf::CActorMove::RESULT_SET;
        }
    }
}

// Works out a blow: whether it hits, whether it moves the target, then the damage.
void cf::CBattleManager::workOutBlow(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (target == nullptr) return;

    move->mDamageRate = 1.0f;
    cf::CAttackParam* arts = move->mArts;
    move->mBaseDamage = 1.0f;
    move->mDamage = 0.0f;
    move->mAddedDamage = 0.0f;
    move->mFullDamage = 0.0f;

    if (attacker->mKindFlags & cf::CfObject::KIND_PC) {
        if (move->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) {
            mArtsCombo.countArts(attacker);
        }
    }

    if (arts->mFlags & cf::CAttackParam::ARTS_FLAG_ALWAYS_HITS) {
        move->mFlags[0].flags |= cf::CActorMove::RESULT_HIT | cf::CActorMove::RESULT_SET;
    } else {
        rollHit(attacker, target, move);
    }

    if (mChain.isMember(attacker)) {
        move->mFlags[0].flags |= cf::CActorMove::RESULT_IN_CHAIN | cf::CActorMove::RESULT_SET;
    }

    if (move->mFlags[1].flags & cf::CActorMove::MOVE_GUARD_DONE) return;

    if ((move->mFlags[0].flags & cf::CActorMove::RESULT_HIT) && !(move->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) &&
        !(target->mActorFlags & cf::CActorParam::ACTOR_FLAG_IMMOBILE) &&
        target->getMoveSpeedRate() &&
        !target->isStatusActive(cf::BATTLE_STATUS_NO_REACTION)) {
        s32 flag = 0;

        if (target->isStatusActive(cf::BATTLE_STATUS_ARTS_GUARD) && (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) {
            cf::CBattleStateEntry* entry = target->findTopStatusEntry(cf::BATTLE_STATUS_ARTS_GUARD);
            s32 val = arts->getArtsLevel();
            if (entry->mValue >= val) flag = 1;
        }

        if (flag == 0 &&
            (!(arts->mFlags & cf::CAttackParam::ARTS_FLAG_LAST_HIT_ONLY) ||
             lastHitNumber(arts) == attacker->getMoveIndex() + 1)) {
            int type = arts->mKbType;
            if (type == 1) {
                knockBack(target, move);
            } else if (type == 2) {
                int canApply = 1;
                if (target->getSkillTable()) {
                    if (target->getSkillTable()->TestBit(cf::SKILL_BLOW_GUARD)) canApply = 0;
                }
                if (target->isStatusActive(cf::BATTLE_STATUS_BLOW_GUARD)) {
                    cf::CBattleStateEntry* e = target->findStatusEntry(cf::BATTLE_STATUS_BLOW_GUARD);
                    if ((s32)move->mRolls[cf::CActorMove::ROLL_STATUS_GUARD] < e->mValue) canApply = 0;
                }
                if (canApply) move->mFlags[0].flags |= cf::CActorMove::RESULT_BLOW | cf::CActorMove::RESULT_SET;
            }
        }
    }

    calcMoveDamage(attacker, target, move);
}

// Works out an art without a blow: whether it moves the target, then its events.
void cf::CBattleManager::workOutEffect(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (target == nullptr) return;

    cf::CAttackParam* arts = move->mArts;

    move->mFlags[1].flags |= cf::CActorMove::MOVE_EVENT | cf::CActorMove::MOVE_SET;

    if (!(move->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) &&
        !(target->mActorFlags & cf::CActorParam::ACTOR_FLAG_IMMOBILE) &&
        target->getMoveSpeedRate() &&
        !target->isStatusActive(cf::BATTLE_STATUS_NO_REACTION)) {
        s32 flag = 0;

        if (target->isStatusActive(cf::BATTLE_STATUS_ARTS_GUARD) && (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) {
            cf::CBattleStateEntry* entry = target->findTopStatusEntry(cf::BATTLE_STATUS_ARTS_GUARD);
            s32 val = arts->getArtsLevel();
            if (entry->mValue >= val) flag = 1;
        }

        if (flag == 0) {
            int type = arts->mKbType;
            if (type == 1) {
                knockBack(target, move);
            } else if (type == 2) {
                int canApply = 1;
                if (target->getSkillTable()) {
                    if (target->getSkillTable()->TestBit(cf::SKILL_BLOW_GUARD)) canApply = 0;
                }
                if (target->isStatusActive(cf::BATTLE_STATUS_BLOW_GUARD)) {
                    cf::CBattleStateEntry* e = target->findStatusEntry(cf::BATTLE_STATUS_BLOW_GUARD);
                    if ((s32)move->mRolls[cf::CActorMove::ROLL_STATUS_GUARD] < e->mValue) canApply = 0;
                }
                if (canApply) move->mFlags[0].flags |= cf::CActorMove::RESULT_BLOW | cf::CActorMove::RESULT_SET;
            }
        }
    }

    workOutEvents(attacker, target, move);
}

void cf::CBattleManager::workOutAura(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    cf::CAttackParam* subObj = move->mArts;
    if (subObj == nullptr) return;
    
    if (attacker->mKindFlags & cf::CfObject::KIND_PC) {
        if (attacker->mDataIndex == cf::CHARA_MELIA) {
            if (move->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) {
                int result = CPcEffect07::findFreeSlot();
                if (result != -1) {
                    CPcEffect07::spawn(subObj->mElem, -1);
                }
            }
        }
    }
    
    switch (subObj->mAtkType) {
    case cf::CAttackParam::ARTS_ATK_TYPE_AURA_PHYSICAL:
    case cf::CAttackParam::ARTS_ATK_TYPE_AURA_ETHER:
        workOutBlow(attacker, target, move);
        break;
    }
}

// Decides whether a move hits, is evaded, blocked or critical, from the status effects of
// both actors, the levels and the attack values.
void cf::CBattleManager::rollHit(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (target == nullptr) return;

    cf::CActorStats* attackerStats = attacker->getCurrentStats();
    cf::CActorStats* targetStats = target->getCurrentStats();
    cf::CAttackParam* sub = move->mArts;

    s32 avoidChance = 0;
    s32 res = 0;
    if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_ALWAYS_HITS) res = 2;
    if ((attacker->mKindFlags & cf::CfObject::KIND_ENE) && (sub->mFlags & cf::CAttackParam::ARTS_FLAG_TALENT)) res = 2;
    if (move->mFlags[1].flags & cf::CActorMove::MOVE_DEFEATED) res = 2;

    if (res == 0) {
        // The target must be able to react at all.
        if (!hasStatus(target, cf::ACTOR_STATE_ANY_DOWN) && !target->isStatusActive(cf::BATTLE_STATUS_SLEEP) &&
            !target->isStatusActive(cf::BATTLE_STATUS_SWAY) && !target->isStatusActive(cf::BATTLE_STATUS_FAINT) &&
            !hasStatus(target, cf::ACTOR_STATE_JUMP) && !hasStatus(target, cf::ACTOR_STATE_KNOCK_BACK) &&
            !hasStatus(target, cf::ACTOR_STATE_BLOWN_AWAY) &&
            !hasStatus(target, 0x1b) && !target->isStatusActive(cf::BATTLE_STATUS_NO_REACTION) &&
            !target->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD) && !target->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE) &&
            !target->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE) && !target->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS) &&
            !target->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD) && !target->isStatusActive(cf::BATTLE_STATUS_REFLECT) &&
            !target->isStatusActive(cf::BATTLE_STATUS_COUNTER_DAMAGE) && target->mTarget[0] != nullptr &&
            target->mTarget[0]->getCurrentActionId() != cf::ACTION_BREAK_OFF) {
            f32 chance = 0.0f;
            if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_PHYSICAL ||
                (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_AURA_PHYSICAL) {
                // Evade chance.
                f32 lo = 0.0f;
                f32 hi = 95.0f;
                f32 mod = 1.0f;
                chance = lo;
                if (attacker->getSkillTable() != nullptr) {
                    s32 q;
                    if (attacker->getSkillTable()->GetSum(cf::SKILL_LOW_TENSION_HIT_UP, &q)) {
                        mod -= (f32)q / 100.0f;
                    }
                    if (attacker->getSkillTable()->GetSum(cf::SKILL_BACK_HIT_UP, &q) &&
                        (move->mFlags[0].flags & cf::CActorMove::RESULT_BACK)) {
                        chance = lo - (f32)q;
                    }
                }
                if ((attacker->mKindFlags & cf::CfObject::KIND_PC) && attacker->getTensionLevel() == TENSION_LOWEST) res = 1;
                if ((attacker->mKindFlags & cf::CfObject::KIND_PC) && attacker->getTensionLevel() == TENSION_LOW) chance += 50.0f * mod;
                if (target->isStatusActive(cf::BATTLE_STATUS_EVADES_ALL)) res = 1;
                s32 lv = target->getLevel() - attacker->getLevel();
                if (lv < -10) {
                    lv = -10;
                } else if (lv > 10) {
                    lv = 10;
                }
                if (lv < -5 || lv > 5) {
                    chance += (f32)(lv * 20);
                } else if (lv < -2 || lv > 2) {
                    chance += (f32)(lv * 8);
                }
                chance -= (f32)targetStats->evasion;
                if (attacker->mKindFlags & cf::CfObject::KIND_PC) chance += 0.25f * (f32)attackerStats->evasion;
                if ((int)cf::CfGameManager::getTimeOfDay() == TIME_OF_DAY_NIGHT) {
                    if ((attacker->mKindFlags & cf::CfObject::KIND_PC) && attacker->isStatusActive(cf::BATTLE_STATUS_NIGHT_ACCURACY)) {
                        chance -= (f32)attacker->findStatusEntry(cf::BATTLE_STATUS_NIGHT_ACCURACY)->mValue;
                    } else if ((target->mKindFlags & cf::CfObject::KIND_PC) && target->isStatusActive(cf::BATTLE_STATUS_NIGHT_ACCURACY)) {
                        chance += (f32)(target->findStatusEntry(cf::BATTLE_STATUS_NIGHT_ACCURACY)->mValue / 2);
                    }
                }
                if (target->isStatusActive(cf::BATTLE_STATUS_EVADE)) chance += 200.0f;
                if (target->isStatusActive(cf::BATTLE_STATUS_HIT_AND_EVADE_UP)) {
                    chance += 50.0f;
                    if (target->getHpRatio() < 0.15f) chance += 25.0f;
                } else if (attacker->isStatusActive(cf::BATTLE_STATUS_HIT_AND_EVADE_UP)) {
                    chance -= 50.0f;
                    if (target->getHpRatio() < 0.15f) chance -= 25.0f;
                }
                if (target->isStatusActive(cf::BATTLE_STATUS_ENEMY_EVASION)) chance += 200.0f;
                chance -= (f32)(sub->mDex * sub->getArtsLevel());
                f32 rate = chance + (f32)(targetStats->agi - attackerStats->agi);
                if (rate < lo) {
                    rate = lo;
                } else if (rate > hi) {
                    rate = hi;
                }
                if (res == 0 && (s32)move->mRolls[cf::CActorMove::ROLL_EVADE] % 100 < (int)rate) res = 1;
                avoidChance = (s32)rate;
            } else {
                // Block chance.
                f32 lo = chance;
                f32 hi = 90.0f;
                if ((int)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED || (int)target->getFamily() == 0xa) {
                    if ((attacker->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR) &&
                        !(attacker->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR)) res = 3;
                }
                if ((attacker->mKindFlags & cf::CfObject::KIND_PC) && attacker->getTensionLevel() == TENSION_LOWEST) res = 3;
                if (target->isStatusActive(cf::BATTLE_STATUS_EVADES_ALL)) res = 3;
                if ((attacker->mKindFlags & cf::CfObject::KIND_PC) && attacker->getTensionLevel() == TENSION_LOW) chance += 25.0f;
                if (attacker->getSkillTable() != nullptr) {
                    if (attacker->getSkillTable()->TestBit(cf::SKILL_ETHER_HIT_UP)) {
                        chance -= (f32)(sub->mDex * sub->getArtsLevel());
                    }
                    s32 q;
                    if (attacker->getSkillTable()->GetSum(cf::SKILL_BACK_HIT_UP, &q) &&
                        (move->mFlags[0].flags & cf::CActorMove::RESULT_BACK)) {
                        chance -= (f32)q;
                    }
                }
                s32 lv = target->getLevel() - attacker->getLevel();
                if (lv < -10) {
                    lv = -10;
                } else if (lv > 10) {
                    lv = 10;
                }
                if (lv < -5 || lv > 5) {
                    chance += (f32)(lv * 11);
                } else if (lv < -2 || lv > 2) {
                    chance += (f32)(lv * 6);
                }
                if (attacker->mKindFlags & cf::CfObject::KIND_PC) chance -= (f32)(sub->mDex * sub->getArtsLevel());
                if (chance < lo) {
                    chance = lo;
                } else if (chance > hi) {
                    chance = hi;
                }
                if (res == 0 && (s32)move->mRolls[cf::CActorMove::ROLL_EVADE] % 100 < (int)chance) res = 3;
                avoidChance = (s32)chance;
            }
        }
        if (res == 0) res = 2;
    }

    // 1 = evaded, 2 = hit, 3 = blocked.
    if (res == 1) move->mFlags[0].flags |= cf::CActorMove::RESULT_EVADED | cf::CActorMove::RESULT_SET;
    if (res == 2) move->mFlags[0].flags |= cf::CActorMove::RESULT_HIT | cf::CActorMove::RESULT_SET;
    if (res == 3) move->mFlags[0].flags |= cf::CActorMove::RESULT_BLOCKED | cf::CActorMove::RESULT_SET;

    if (move->mFlags[1].flags & cf::CActorMove::MOVE_DEFEATED) return;

    if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_PHYSICAL ||
        (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_AURA_PHYSICAL) {
        // A physical hit on a target that can still guard may be guarded completely,
        // depending on the target's family.
        if (!(sub->mFlags & cf::CAttackParam::ARTS_FLAG_ALWAYS_HITS) &&
            (move->mFlags[0].flags & cf::CActorMove::RESULT_HIT)) {
            s32 threshold = 100;
            if ((int)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED) {
                if (target->isStatusActive(cf::BATTLE_STATUS_SLEEP) || target->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
                    target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                    threshold = 0;
                }
                if (!attacker->isStatusActive(cf::BATTLE_STATUS_MONADO_ARTS) && !attacker->isStatusActive(cf::BATTLE_STATUS_PIERCE_ARMOUR) &&
                    !attacker->isStatusActive(cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR) &&
                        !(attacker->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR) &&
                    (s32)move->mRolls[cf::CActorMove::ROLL_EVADE] < threshold) {
                    move->mBaseDamage = 1.0f;
                    move->mFlags[0].flags |= cf::CActorMove::RESULT_HIT | cf::CActorMove::RESULT_ARMOUR | cf::CActorMove::RESULT_SET;
                    goto guarded;
                }
            } else if ((int)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED) {
                if (target->isStatusActive(cf::BATTLE_STATUS_SLEEP) || target->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
                    target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                    threshold = 0;
                }
                if (!(attacker->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) &&
                    !attacker->isStatusActive(cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR) &&
                    (s32)move->mRolls[cf::CActorMove::ROLL_EVADE] < threshold) {
                    move->mBaseDamage = 1.0f;
                    move->mFlags[0].flags |= cf::CActorMove::RESULT_HIT | cf::CActorMove::RESULT_ARMOUR | cf::CActorMove::RESULT_SET;
                    goto guarded;
                }
            } else if ((int)target->getFamily() == 0xa) {
                if ((attacker->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR) &&
                    !(attacker->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) &&
                    (s32)move->mRolls[cf::CActorMove::ROLL_EVADE] < 100) {
                    move->mBaseDamage = 1.0f;
                    move->mFlags[0].flags |= cf::CActorMove::RESULT_HIT | cf::CActorMove::RESULT_ARMOUR | cf::CActorMove::RESULT_SET;
                    goto guarded;
                }
            }
        }
    } else if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_ETHER ||
               (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_AURA_ETHER) {
        if (target->isStatusActive(cf::BATTLE_STATUS_REFLECT) && !target->isSameSide(attacker) &&
            (move->mFlags[0].flags & cf::CActorMove::RESULT_HIT)) {
            target->findStatusEntry(cf::BATTLE_STATUS_REFLECT);
            u32 moveFlags = move->mFlags[1].flags;
            if ((moveFlags & cf::CActorMove::MOVE_ATTACK) || ((moveFlags & cf::CActorMove::MOVE_ARTS) &&
                !(moveFlags & cf::CActorMove::MOVE_TALENT_ARTS))) {
                move->mFlags[0].flags |= cf::CActorMove::RESULT_REFLECTED | cf::CActorMove::RESULT_SET;
            }
        }
    }

    if (!(move->mFlags[0].flags & cf::CActorMove::RESULT_HIT)) return;

    // Whether the target guards: 0 when that is left to the roll, 1 when it cannot, 2 when it does.
    {
        s32 guards = 0;
        if (hasStatus(target, cf::ACTOR_STATE_ANY_DOWN) || hasStatus(target, cf::ACTOR_STATE_JUMP) ||
            hasStatus(target, cf::ACTOR_STATE_KNOCK_BACK) ||
            hasStatus(target, cf::ACTOR_STATE_BLOWN_AWAY) || hasStatus(target, 0x1b) ||
            target->isStatusActive(cf::BATTLE_STATUS_SLEEP) ||
            target->isStatusActive(cf::BATTLE_STATUS_SWAY) || target->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
            target->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE) || target->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS) ||
            target->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD)) {
            guards = 1;
        }
        if (guards == 0 && (int)sub->mAtkType != cf::CAttackParam::ARTS_ATK_TYPE_PHYSICAL) guards = 1;
        if (guards == 0 && target->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE) &&
            !(move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) guards = 2;
        if (guards == 0 && target->isStatusActive(0x10c) && !(move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) guards = 2;
        if (guards == 0 && (attacker->mKindFlags & cf::CfObject::KIND_ENE) &&
            (sub->mFlags & cf::CAttackParam::ARTS_FLAG_TALENT)) guards = 1;
        if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_ALWAYS_HITS) guards = 1;
        if (guards == 0) {
            s32 chance;
            if (target->mKindFlags & cf::CfObject::KIND_PC) {
                chance = targetStats->guardRate;
                s32 d = target->getLevel() - attacker->getLevel();
                if (d < -2 || d > 2) chance += d * 5;
            } else {
                chance = avoidChance + targetStats->guardRate;
            }
            if (chance < 0) {
                chance = 0;
            } else if (chance > 95) {
                chance = 95;
            }
            if ((s32)move->mRolls[cf::CActorMove::ROLL_GUARD] % 100 < chance) guards = 2;
        }
        if (guards == 2) move->mFlags[0].flags |= cf::CActorMove::RESULT_GUARDED | cf::CActorMove::RESULT_SET;
    }
    return;

guarded:
    // Guarded completely. The three families share this block; a helper or a flag for it changes the code, so the gotos
    // stay.
    move->mDamage = move->mBaseDamage * move->mDamageRate;
    if (target->isStatusActive(cf::BATTLE_STATUS_NO_DAMAGE)) move->mDamage = 0.0f;
    move->mFlags[1].flags |= cf::CActorMove::MOVE_GUARD_DONE | cf::CActorMove::MOVE_SET;
    move->mSerial = mVision.mNextMoveSerial;
    mVision.mNextMoveSerial++;
}

// Adds the damage of the weapon, rolled between its two values.
static inline void addWeaponDamage(s32& atkValue, const cf::CActorStats* atkParam, const cf::CActorMove* move) { // name-guess
    atkValue += atkParam->dmgLow;
    atkValue += (s32)move->mRolls[cf::CActorMove::ROLL_DAMAGE] % (s32)(atkParam->dmgHi - atkParam->dmgLow + 1.0f);
}

void cf::CBattleManager::calcMoveDamage(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    s32 roll;

    if (target == nullptr) return;

    {
        u32 result = move->mFlags[0].flags;
        move->mDamageRate = 1.0f;
        move->mBaseDamage = 1.0f;
        move->mDamage = 0.0f;
        move->mAddedDamage = 0.0f;
        move->mFullDamage = 0.0f;
        if (!(result & cf::CActorMove::RESULT_HIT)) return;
    }

    cf::CAttackParam* arts = move->mArts;
    cf::CActorStats* attackerStats =
        attacker->getCurrentStats();
    cf::CActorStats* targetStats =
        target->getCurrentStats();
    {
        cf::CActorStats* tableStats = target->getTableStats();

        if ((s32)arts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_PHYSICAL ||
            (s32)arts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_AURA_PHYSICAL) {
        // Physical attack against physical defence.
            f32 closedResist = (f32)tableStats->elemPhx / 100.0f;
            f32 resist = (f32)targetStats->elemPhx / 100.0f;
            resist -= closedResist;
            s32 atkValue = attackerStats->atkPhy;
            s32 tgtValue = targetStats->armPhy;
            {
                u32 result = move->mFlags[0].flags;
                if (result & cf::CActorMove::RESULT_BACK) {
                    u16 closed = *target->getElemTolDir();
                    if (!(closed & cf::CActorParam::TOL_DIR_BACK)) closedResist = 0.0f;
                } else if (result & cf::CActorMove::RESULT_SIDE) {
                    u16 closed = *target->getElemTolDir();
                    if (!(closed & cf::CActorParam::TOL_DIR_SIDE)) closedResist = 0.0f;
                } else if (result & cf::CActorMove::RESULT_FRONT) {
                    u16 closed = *target->getElemTolDir();
                    if (!(closed & cf::CActorParam::TOL_DIR_FRONT)) closedResist = 0.0f;
                }
            }
            resist += closedResist;

            // The art uses the average of strength and agility.
            if (arts->mFlags & cf::CAttackParam::ARTS_FLAG_USES_AGILITY) {
                atkValue = (atkValue + attackerStats->agi) / 2;
            }

            if (resist < -1.0f) resist = -1.0f;
            else if (resist > 0.9f) resist = 0.9f;

            if (target->isStatusActive(cf::BATTLE_STATUS_NO_DEFENCE)) {
                tgtValue = 0;
                resist = (f32)tgtValue;
            }
            if (attacker->isKind(cf::CfObject::KIND_ENE) &&
                (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) {
                tgtValue = 0;
                resist = (f32)tgtValue;
            }

            // Marks a partly resisted hit, the second flag from half upwards.
            if (0.0f < resist && resist < 0.5f) {
                move->mFlags[0].flags |= cf::CActorMove::RESULT_PHYS_RESIST_LOW | cf::CActorMove::RESULT_SET;
            } else if (0.5f <= resist && resist < 1.0f) {
                move->mFlags[0].flags |= cf::CActorMove::RESULT_PHYS_RESIST_HIGH | cf::CActorMove::RESULT_SET;
            }

            if (move->mFlags[1].flags & cf::CActorMove::MOVE_ATTACK) {
                s32 artsRate = arts->getRate(0);
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    addWeaponDamage(atkValue, attackerStats, move);
                } else {
                    f32 rate = (s32)move->mRolls[cf::CActorMove::ROLL_DAMAGE] % 21 + 90;
                    artsRate *= rate / 100.0f;
                }
                s32 diff = atkValue - tgtValue;
                move->mBaseDamage = (f32)diff * (f32)artsRate / 100.0f;

                if (attacker->isStatusActive(cf::BATTLE_STATUS_TP_ATTACK)) {
                    attacker->findStatusEntry(cf::BATTLE_STATUS_TP_ATTACK);
                    move->mBaseDamage *= 0.5f;
                }
                if (move->mBaseDamage < 1.0f)
                    move->mBaseDamage = 1.0f;
                move->mBaseDamage = move->mBaseDamage - move->mBaseDamage * resist;
            } else if (move->mFlags[1].flags & (cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_TALENT_ARTS)) {
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    addWeaponDamage(atkValue, attackerStats, move);
                }
                s32 lo = arts->getRate(0);
                s32 hi = arts->getRate(1);
                roll = move->mRolls[cf::CActorMove::ROLL_DAMAGE];
                s32 base = arts->getRate(0);
                s32 picked = base + roll % (hi - lo + 1);
                s32 diff = atkValue - tgtValue;
                move->mBaseDamage = (f32)diff * (f32)picked / 100.0f;

                if (move->mBaseDamage < 1.0f)
                    move->mBaseDamage = 1.0f;
                move->mBaseDamage = move->mBaseDamage - move->mBaseDamage * resist;

                if (attacker->isStatusActive(cf::BATTLE_STATUS_PHYS_ARTS_UP)) {
                    move->mDamageRate += 0.5f;
                }
                if (attacker->isStatusActive(cf::BATTLE_STATUS_NEXT_ARTS_UP)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(cf::BATTLE_STATUS_NEXT_ARTS_UP);
                    move->mDamageRate +=
                        (f32)entry->mValue / 10.0f - 1.0f;
                }
            }

            {
                cf::CActorMove* p = target->getSelectedMove();
                if (p->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) {
                    if ((target->hasActorStatus(cf::ACTOR_STATE_ANY_CAST) ||
                        (target->mCurrentAction.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_CASTING)) &&
                        target->getSelectedMove()->mArts != nullptr &&
                        (s32)target->getSelectedMove()->mArts->mAtkType != cf::CAttackParam::ARTS_ATK_TYPE_PHYSICAL &&
                        target->getSelectedMove()->mArts->getArtsType() != 1) {
                        move->mDamageRate += 0.5f;
                    }
                }
            }

            // Bonus or penalty for the level difference.
            {
                s32 targetLevel = target->getLevel();
                s32 attackerLevel = attacker->getLevel();
                s32 diff = targetLevel - attackerLevel;
                if (diff >= -2) {
                    if (diff >= 6) move->mBaseDamage *= 0.5f;
                    else if (diff >= 3) move->mBaseDamage *= 0.75f;
                } else {
                    if (diff < -9) move->mBaseDamage *= 2.0f;
                    else if (diff < -5) move->mBaseDamage *= 1.5f;
                    else move->mBaseDamage *= 1.25f;
                }
            }

            // In a chain attack the tension counts.
            if (move->mFlags[0].flags & cf::CActorMove::RESULT_IN_CHAIN) {
                move->mDamageRate += getTensionRate(attacker);
            }

            if (!target->isStatusActive(cf::BATTLE_STATUS_NO_DEFENCE)) {
                if (resistCheck(targetStats, 2, arts->mElem, 200)) {
                    move->mFlags[0].flags |= cf::CActorMove::RESULT_ABSORBED | cf::CActorMove::RESULT_SET;
                    move->mBaseDamage *= -1.0f;
                } else if (resistCheck(targetStats, 0, arts->mElem, 100)) {
                    move->mBaseDamage *= 0.5f;
                } else if (weakCheck(targetStats, arts->mElem)) {
                    move->mDamageRate += 0.25f;
                }
            }
            // Bonus on certain targets when the two stand at different heights.
            if (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_HEIGHT_BONUS) {
                f32 ty = target->getPosVector()->y;
                f32 d = __fabs(attacker->getPosVector()->y - ty);
                if (d >= 10.0f) move->mDamageRate += 2.0f;
            }

            // Reaction to ARTS_GUARD.
            if (target->isStatusActive(cf::BATTLE_STATUS_ARTS_GUARD)) {
                if (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) {
                    cf::CBattleStateEntry* entry = target->findTopStatusEntry(cf::BATTLE_STATUS_ARTS_GUARD);
                    if (entry->mValue >= arts->getArtsLevel()) {
                        move->mBaseDamage = 1.0f;
                        move->mFlags[0].flags |= cf::CActorMove::RESULT_ARTS_GUARDED | cf::CActorMove::RESULT_SET;
                    }
                }
            }

            if (move->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) {
                f32 rate = 0.5f;
                rate -= targetStats->guardCut;
                move->mBaseDamage *= rate;
            } else {
                // Critical hits.
                s32 critRate = attackerStats->critRate;
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    critRate += sCritRateByTension[attacker->getTensionLevel()];
                }
                bool onFlying = false;
                if ((arts->mFlags & cf::CAttackParam::ARTS_FLAG_CRITICAL_ON_FLYING) &&
                    (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES)) {
                    onFlying = true;
                    critRate += 25;
                }
                if (arts->testFlag(cf::CAttackParam::ARTS_FLAG_CRITICAL_BY_TP)) {
                    critRate += attacker->getTp() / 2;
                }
                if (arts->mFlags & cf::CAttackParam::ARTS_FLAG_ALWAYS_CRITICAL) {
                    critRate = 100;
                }
                {
                    cf::CActorParamSkillTable* skills = attacker->getSkillTable();
                    if (skills != nullptr) {
                        skills = attacker->getSkillTable();
                        if (skills->TestBit(cf::SKILL_COUNTER_CRITICAL) && (move->mFlags[1].flags & cf::CActorMove::MOVE_COUNTER)) {
                            critRate = 100;
                        }
                        skills = attacker->getSkillTable();
                        if (skills->TestBit(cf::SKILL_DOUBLE_ATTACK_CRITICAL) && (move->mFlags[1].flags & cf::CActorMove::MOVE_DOUBLE_ATTACK)) {
                            critRate = 100;
                        }
                    }
                }
                if (target->isStatusActive(cf::BATTLE_STATUS_CRIT_GUARD)) {
                    cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_CRIT_GUARD);
                    critRate -= entry->mValue;
                }
                if ((s32)move->mRolls[cf::CActorMove::ROLL_CRITICAL] % 100 < critRate) {
                    f32 critBonus = 0.25f;
                    if (target->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
                        target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                        critBonus += 0.25f;
                    }
                    if (onFlying) critBonus += 0.25f;
                    if (attacker->getSkillTable() != nullptr) {
                        s32 percent;
                        if (attacker->getSkillTable()->GetSum(cf::SKILL_CRITICAL_DAMAGE_UP, &percent)) {
                            critBonus += (f32)percent / 100.0f;
                        }
                    }
                    move->mDamageRate += critBonus;
                    move->mFlags[0].flags |= cf::CActorMove::RESULT_CRITICAL | cf::CActorMove::RESULT_SET;
                }
            }
        } else {
            // Ether attack against ether defence, with the same steps.
            f32 closedResist;
            f32 resist;
            closedResist = (f32)tableStats->elemEth / 100.0f;
            resist = (f32)targetStats->elemEth / 100.0f;
            resist -= closedResist;
            s32 atkValue = attackerStats->atkEth;
            s32 tgtValue = targetStats->armEth;

            {
                u32 result = move->mFlags[0].flags;
                if (result & cf::CActorMove::RESULT_BACK) {
                    u16 closed = *target->getElemTolDir();
                    if (!(closed & cf::CActorParam::TOL_DIR_BACK)) closedResist = 0.0f;
                } else if (result & cf::CActorMove::RESULT_SIDE) {
                    u16 closed = *target->getElemTolDir();
                    if (!(closed & cf::CActorParam::TOL_DIR_SIDE)) closedResist = 0.0f;
                } else if (result & cf::CActorMove::RESULT_FRONT) {
                    u16 closed = *target->getElemTolDir();
                    if (!(closed & cf::CActorParam::TOL_DIR_FRONT)) closedResist = 0.0f;
                }
            }
            resist += closedResist;

            if (resist < -1.0f) resist = -1.0f;
            else if (resist > 0.9f) resist = 0.9f;

            if (target->isStatusActive(cf::BATTLE_STATUS_NO_DEFENCE)) {
                tgtValue = 0;
                resist = (f32)tgtValue;
            }
            if (attacker->isKind(cf::CfObject::KIND_ENE) &&
                (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) {
                tgtValue = 0;
                resist = (f32)tgtValue;
            }

            // Marks a partly resisted hit, the second flag from half upwards.
            if (0.0f < resist && resist < 0.5f) {
                move->mFlags[0].flags |= cf::CActorMove::RESULT_ETHER_RESIST_LOW | cf::CActorMove::RESULT_SET;
            } else if (0.5f <= resist && resist < 1.0f) {
                move->mFlags[0].flags |= cf::CActorMove::RESULT_ETHER_RESIST_HIGH | cf::CActorMove::RESULT_SET;
            }

            if (move->mFlags[1].flags & cf::CActorMove::MOVE_ATTACK) {
                s32 artsRate = arts->getRate(0);
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    addWeaponDamage(atkValue, attackerStats, move);
                } else {
                    // The roll varies the damage by 10 percent.
                    f32 rate = (s32)move->mRolls[cf::CActorMove::ROLL_DAMAGE] % 21 + 90;
                    artsRate *= rate / 100.0f;
                }
                s32 diff = atkValue - tgtValue;
                move->mBaseDamage = (f32)diff * (f32)artsRate / 100.0f;

                if (attacker->isStatusActive(cf::BATTLE_STATUS_TP_ATTACK)) {
                    attacker->findStatusEntry(cf::BATTLE_STATUS_TP_ATTACK);
                    move->mBaseDamage *= 0.5f;
                }
                if (move->mBaseDamage < 1.0f) move->mBaseDamage = 1.0f;
                move->mBaseDamage = move->mBaseDamage - move->mBaseDamage * resist;
            } else if (move->mFlags[1].flags & (cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_TALENT_ARTS)) {
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    addWeaponDamage(atkValue, attackerStats, move);
                }
                s32 lo = arts->getRate(0);
                s32 hi = arts->getRate(1);
                roll = move->mRolls[cf::CActorMove::ROLL_DAMAGE];
                s32 base = arts->getRate(0);
                s32 picked = base + roll % (hi - lo + 1);
                s32 diff = atkValue - tgtValue;
                move->mBaseDamage = (f32)diff * (f32)picked / 100.0f;

                // Party members hit the two armoured families at half strength unless
                // they have the matching enchantment.
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    f32 familyRate = 1.0f;
                    s32 family = target->getFamily();
                    if (family == cf::CActorParam::FAMILY_ARMOURED) {
                        if (attacker->mDataIndex != cf::CHARA_SHULK && attacker->mDataIndex != cf::CHARA_FIORA_MECHON &&
                            !attacker->isStatusActive(cf::BATTLE_STATUS_PIERCE_ARMOUR) &&
                            !attacker->isStatusActive(cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR) &&
                            !(attacker->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR)) {
                            familyRate = 0.5f;
                        }
                    } else {
                        s32 family2 = target->getFamily();
                        if (family2 == cf::CActorParam::FAMILY_FULLY_ARMOURED) {
                            if (attacker->mDataIndex != cf::CHARA_FIORA_MECHON &&
                                !attacker->isStatusActive(cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR) &&
                                !(attacker->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR)) {
                                familyRate = 0.5f;
                            }
                        }
                    }
                    move->mBaseDamage *= familyRate;
                }

                if ((move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) &&
                    attacker->isStatusActive(cf::BATTLE_STATUS_FULL_TP)) {
                    move->mDamageRate += 1.0f;
                }

                if (move->mBaseDamage < 1.0f) move->mBaseDamage = 1.0f;
                move->mBaseDamage = move->mBaseDamage - move->mBaseDamage * resist;

                if (attacker->isStatusActive(cf::BATTLE_STATUS_NEXT_ARTS_UP)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(cf::BATTLE_STATUS_NEXT_ARTS_UP);
                    move->mDamageRate +=
                        (f32)entry->mValue / 10.0f - 1.0f;
                }
                // Skills of the attacker that raise ether damage.
                {
                    cf::CActorParamSkillTable* skills = attacker->getSkillTable();
                    if (skills != nullptr) {
                        s32 percent;
                        skills = attacker->getSkillTable();
                        if (skills->GetSum(cf::SKILL_ETHER_UP, &percent)) {
                            move->mDamageRate += (f32)percent / 100.0f;
                        }
                        if ((int)arts->mElem == cf::ELEMENT_ELECTRIC) {
                            skills = attacker->getSkillTable();
                            if (skills->GetSum(cf::SKILL_ELECTRIC_UP, &percent)) {
                                move->mDamageRate += (f32)percent / 100.0f;
                            }
                        }
                        if ((int)arts->mElem == cf::ELEMENT_WIND) {
                            skills = attacker->getSkillTable();
                            if (skills->GetSum(cf::SKILL_WIND_UP, &percent)) {
                                move->mDamageRate += (f32)percent / 100.0f;
                            }
                        }
                    }
                }
            }
            {
                cf::CActorMove* p = target->getSelectedMove();
                if (p->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) {
                    if ((target->hasActorStatus(cf::ACTOR_STATE_ANY_CAST) ||
                        (target->mCurrentAction.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_CASTING)) &&
                        target->getSelectedMove()->mArts != nullptr &&
                        (s32)target->getSelectedMove()->mArts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_PHYSICAL &&
                        target->getSelectedMove()->mArts->getArtsType() != 1) {
                        move->mDamageRate += 0.5f;
                    }
                }
            }

            // Bonus or penalty for the level difference.
            {
                s32 targetLevel = target->getLevel();
                s32 attackerLevel = attacker->getLevel();
                s32 diff = targetLevel - attackerLevel;
                if (diff >= 7) move->mBaseDamage *= 0.5f;
                else if (diff >= 4) move->mBaseDamage *= 0.75f;
                else if (diff <= -7) move->mBaseDamage *= 1.5f;
                else if (diff <= -4) move->mBaseDamage *= 1.25f;
            }

            // In a chain attack the tension counts.
            if (move->mFlags[0].flags & cf::CActorMove::RESULT_IN_CHAIN) {
                move->mDamageRate += getTensionRate(attacker);
            }

            if (!target->isStatusActive(cf::BATTLE_STATUS_NO_DEFENCE)) {
                if (resistCheck(targetStats, 2, arts->mElem, 200)) {
                    move->mFlags[0].flags |= cf::CActorMove::RESULT_ABSORBED | cf::CActorMove::RESULT_SET;
                    move->mBaseDamage *= -1.0f;
                } else if (resistCheck(targetStats, 0, arts->mElem, 100)) {
                    move->mBaseDamage *= 0.5f;
                } else if (weakCheck(targetStats, arts->mElem)) {
                    move->mDamageRate += 0.25f;
                }
            }
            if ((int)arts->mElem == cf::ELEMENT_ELECTRIC) {
                if (attacker->isStatusActive(cf::BATTLE_STATUS_ELECTRIC_UP)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(cf::BATTLE_STATUS_ELECTRIC_UP);
                    move->mDamageRate += 0.01f * (f32)entry->mValue;
                }
            }
            // Bonus on certain targets when the two stand at different heights.
            if (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_HEIGHT_BONUS) {
                f32 ty = target->getPosVector()->y;
                f32 d = __fabs(attacker->getPosVector()->y - ty);
                if (d >= 10.0f) move->mDamageRate += 2.0f;
            }

            if (target->isStatusActive(cf::BATTLE_STATUS_ARTS_GUARD)) {
                if (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) {
                    cf::CBattleStateEntry* entry = target->findTopStatusEntry(cf::BATTLE_STATUS_ARTS_GUARD);
                    if (entry->mValue >= arts->getArtsLevel()) {
                        move->mBaseDamage = 1.0f;
                        move->mFlags[0].flags |= cf::CActorMove::RESULT_ARTS_GUARDED | cf::CActorMove::RESULT_SET;
                    }
                }
            }

            // A blocked hit cannot be critical.
            if (!move->testFlag(cf::CActorMove::RESULT_BLOCKED)) {
                // Critical hits.
                s32 critRate = attackerStats->critRateEth;
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    critRate += sCritRateByTension[attacker->getTensionLevel()];
                }
                bool onFlying = false;
                if ((arts->mFlags & cf::CAttackParam::ARTS_FLAG_CRITICAL_ON_FLYING) &&
                    (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES)) {
                    onFlying = true;
                    critRate += 25;
                }
                if (arts->testFlag(cf::CAttackParam::ARTS_FLAG_CRITICAL_BY_TP)) {
                    critRate += attacker->getTp() / 2;
                }
                if (arts->mFlags & cf::CAttackParam::ARTS_FLAG_ALWAYS_CRITICAL) {
                    critRate = 100;
                }
                if (target->isStatusActive(cf::BATTLE_STATUS_CRIT_GUARD)) {
                    cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_CRIT_GUARD);
                    critRate -= entry->mValue;
                }
                // Against a target that is down it is always critical.
                s32 critRoll = (s32)move->mRolls[cf::CActorMove::ROLL_CRITICAL] % 100;
                if (critRoll < critRate || target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                    f32 critBonus = 0.25f;
                    if (target->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
                        target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                        critBonus += 0.25f;
                    }
                    if (onFlying) critBonus += 0.25f;
                    if (attacker->getSkillTable() != nullptr) {
                        s32 percent;
                        if (attacker->getSkillTable()->GetSum(cf::SKILL_CRITICAL_DAMAGE_UP, &percent)) {
                            critBonus += (f32)percent / 100.0f;
                        }
                    }
                    move->mDamageRate += critBonus;
                    move->mFlags[0].flags |= cf::CActorMove::RESULT_CRITICAL | cf::CActorMove::RESULT_SET;
                }
            }

        }
    }

    // Statuses that raise the damage on a target that is faint or down.
    if (target->isStatusActive(cf::BATTLE_STATUS_FAINT)) {
        if (attacker->isStatusActive(cf::BATTLE_STATUS_FAINT_DAMAGE_UP)) {
            cf::CBattleStateEntry* entry = attacker->findStatusEntry(cf::BATTLE_STATUS_FAINT_DAMAGE_UP);
            move->mDamageRate +=
                (f32)entry->mValue / 100.0f;
        }
    }
    if (target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
        if (attacker->isStatusActive(cf::BATTLE_STATUS_DOWN_DAMAGE_UP)) {
            cf::CBattleStateEntry* entry = attacker->findStatusEntry(cf::BATTLE_STATUS_DOWN_DAMAGE_UP);
            move->mDamageRate +=
                (f32)entry->mValue / 100.0f;
        }
    }

    // Hits from behind, above all the first strike on a target that is not in battle yet.
    if (move->mFlags[0].flags & cf::CActorMove::RESULT_BACK) {
        if (attacker->hasActorStatus(cf::ACTOR_STATE_NOT_ATTACKED_YET)) {
            if (!isBattleActor(target)) {
                move->mDamageRate += 1.0;
                move->mFlags[1].flags |= cf::CActorMove::MOVE_FIRST_STRIKE | cf::CActorMove::MOVE_SET;
            }
        }
        if (attacker->isStatusActive(cf::BATTLE_STATUS_BACK_DAMAGE_UP)) {
            cf::CBattleStateEntry* entry = attacker->findStatusEntry(cf::BATTLE_STATUS_BACK_DAMAGE_UP);
            move->mDamageRate +=
                (f32)entry->mValue / 100.0f;
        }
    }

    // The attacker's skill values.
    if (attacker->hasActorStatus(cf::ACTOR_STATE_NOT_ATTACKED_YET)) {
        if (attacker->isStatusActive(cf::BATTLE_STATUS_FIRST_ATTACK_UP)) {
            cf::CBattleStateEntry* entry = attacker->findStatusEntry(cf::BATTLE_STATUS_FIRST_ATTACK_UP);
            move->mDamageRate +=
                (f32)entry->mValue / 100.0f;
        }
        {
            cf::CActorParamSkillTable* skills = attacker->getSkillTable();
            if (skills != nullptr) {
                s32 percent;
                skills = attacker->getSkillTable();
                if (skills->GetSum(cf::SKILL_FIRST_ATTACK_UP, &percent)) {
                    move->mDamageRate += (f32)percent / 100.0f;
                }
            }
        }
    }
    {
        cf::CActorParamSkillTable* skills = attacker->getSkillTable();
        if (skills != nullptr) {
            s32 percent;
            skills = attacker->getSkillTable();
            if (skills->GetSum(cf::SKILL_HELD_STATUS_DAMAGE_UP, &percent) &&
                attacker->mHeldStatusId != 0 &&
                (s32)target->getFamily() == 9) {
                move->mDamageRate += (f32)percent / 100.0f;
            }
        }
    }
    if (attacker->isKind(cf::CfObject::KIND_PC) &&
        (attacker->mDataIndex) == cf::CHARA_SHARLA &&
        (move->mFlags[1].flags & cf::CActorMove::MOVE_ARTS)) {
        f32 artsGauge = attacker->getTp();
        move->mDamageRate += artsGauge / 150.0f;
    }
    if (target->isStatusActive(cf::BATTLE_STATUS_SLEEP)) {
        move->mDamageRate += 0.5f;
        if (attacker->getSkillTable() != nullptr) {
            s32 percent;
            if (attacker->getSkillTable()->GetSum(cf::SKILL_SLEEP_DAMAGE_UP, &percent)) {
                move->mDamageRate += (f32)percent / 100.0f;
            }
        }
        move->mFlags[0].flags |= cf::CActorMove::RESULT_CRITICAL | cf::CActorMove::RESULT_SET;
    }

    // This art gains with every debuff of the target.
    if ((s32)arts->mStType == cf::BATTLE_STATUS_DAMAGE_BY_DEBUFFS) {
        s32 count = 0;
        for (f32 i = 0.0f; i < 32.0f; i += 1.0f) {
            if (target->getDebuffEntry((s32)i)->mId != 0) count++;
        }
        move->mDamageRate += (f32)count;
    }

    if (attacker->isStatusActive(0x10C) ||
        attacker->isStatusActive(cf::BATTLE_STATUS_SPIKE_STANCE)) {
        move->mDamageRate -= 0.25f;
    }

    // The target's skills that change the damage it takes; the first two raise it.
    {
        cf::CActorParamSkillTable* skills = target->getSkillTable();
        if (skills != nullptr) {
            s32 percent;
            if (move->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) {
                skills = target->getSkillTable();
                if (skills->GetSum(cf::SKILL_ETHER_UP, &percent) && (int)arts->mElem == cf::ELEMENT_ELECTRIC) {
                    move->mDamageRate += (f32)percent / 100.0f;
                }
                skills = target->getSkillTable();
                if (skills->GetSum(cf::SKILL_ETHER_UP, &percent) && (int)arts->mElem == cf::ELEMENT_WIND) {
                    move->mDamageRate += (f32)percent / 100.0f;
                }
            }
            if ((int)arts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_PHYSICAL ||
                (int)arts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_AURA_PHYSICAL) {
                skills = target->getSkillTable();
                if (skills->GetSum(cf::SKILL_PHYS_DAMAGE_CUT, &percent)) {
                    move->mDamageRate *= 1.0f - (f32)percent / 100.0f;
                }
            } else {
                skills = target->getSkillTable();
                if (skills->GetSum(cf::SKILL_ETHER_DAMAGE_CUT, &percent)) {
                    move->mDamageRate *= 1.0f - (f32)percent / 100.0f;
                }
                skills = target->getSkillTable();
                if (skills->GetSum(cf::SKILL_AREA_DAMAGE_CUT, &percent) && arts->mRangeType != cf::CAttackParam::ARTS_RANGE_TYPE_NORMAL) {
                    move->mDamageRate *= 1.0f - (f32)percent / 100.0f;
                }
            }
        }
    }

    // Chain bonus.
    if (mChain.isMember(attacker)) {
        f32 gauge = mChain.mChainCombo.mGauge.mVal0;
        move->mDamageRate += gauge;
    }
    workOutEvents(attacker, target, move);

    // At least 1, and nothing against NO_DAMAGE.
    if (target->isStatusActive(cf::BATTLE_STATUS_NO_DAMAGE)) {
        move->mDamage = 0.0f;
    } else if (!(move->mFlags[0].flags & cf::CActorMove::RESULT_BARRIER) && move->mDamage < 1.0f) {
        move->mDamage = 1.0f;
    }

    // The hit points the target will have left.
    if (!(move->mFlags[0].flags & cf::CActorMove::RESULT_REFLECTED)) {
        if (!(move->mFlags[0].flags & cf::CActorMove::RESULT_BARRIER) || roundedMoveDamage(move) > 0) {
            move->mTargetHp -= (f32)roundedMoveDamage(move);
        }
    }

    // Statuses that keep a defeated target alive.
    if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_DEFEATED) &&
        !target->isDead() &&
        move->mDamage > 0.0f) {
        // A chance to survive with 1 hit point.
        if (target->isStatusActive(cf::BATTLE_STATUS_SURVIVE_CHANCE)) {
            s32 extra = 0;
            if (target->isStatusActive(cf::BATTLE_STATUS_GEM_CHANCE_UP)) {
                cf::CBattleStateEntry* e = target->findStatusEntry(cf::BATTLE_STATUS_GEM_CHANCE_UP);
                extra = e->mValue;
            }
            cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_SURVIVE_CHANCE);
            if (entry != nullptr && move->mTargetHp <= 0.0f) {
                s32 procRate = entry->mValue;
                if (entry->mSource == cf::CBattleStateEntry::SOURCE_GEM) procRate += extra;
                if ((s32)move->mRolls[cf::CActorMove::ROLL_HIT_EFFECT] % 100 < procRate) {
                    move->mFlags[0].flags |= cf::CActorMove::RESULT_SURVIVED | cf::CActorMove::RESULT_SET;
                    move->mTargetHp = 1.0f;
                }
            }
        }
        if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_SURVIVE_USED) &&
            target->isStatusActive(cf::BATTLE_STATUS_SURVIVE)) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_SURVIVE);
            if (entry != nullptr && move->mTargetHp <= 0.0f) {
                move->mFlags[1].flags |= cf::CActorMove::MOVE_SURVIVE_USED | cf::CActorMove::MOVE_SET;
                f32 dmgScale = target->getMaxHp();
                move->mTargetHp = 0.01f * ((f32)entry->mValue * dmgScale);
            }
        }
        if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_SURVIVE_USED) &&
            target->isStatusActive(cf::BATTLE_STATUS_SURVIVE_2)) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_SURVIVE_2);
            if (entry != nullptr && move->mTargetHp <= 0.0f) {
                move->mFlags[1].flags |= cf::CActorMove::MOVE_SURVIVE_USED | cf::CActorMove::MOVE_SET;
                f32 dmgScale = target->getMaxHp();
                move->mTargetHp = 0.01f * ((f32)entry->mValue * dmgScale);
            }
        }
    }

    // Statuses that give the target hit points back when it is hit.
    if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_DEFEATED) &&
        !target->isDead()) {
        if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_HEAL_USED) &&
            target->isStatusActive(cf::BATTLE_STATUS_HEAL_ON_HIT)) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_HEAL_ON_HIT);
            if (entry != nullptr && move->mTargetHp > 0.0f) {
                s32 v = entry->mValue;
                v *= getHealRate(nullptr, target, nullptr);
                move->mTargetHp += (f32)v;
                if (entry->mValue2 > 0) {
                    if (move->mHitsLeft == 0) {
                        move->mHitsLeft = entry->mValue2;
                    }
                    move->mHitsLeft -= 1;
                    if (move->mHitsLeft <= 0) {
                        move->mHitsLeft = 0;
                        move->mFlags[1].flags |= cf::CActorMove::MOVE_HEAL_USED | cf::CActorMove::MOVE_SET;
                    }
                }
            }
        }
        if (target->isStatusActive(cf::BATTLE_STATUS_HEAL_ON_HIT_CHANCE)) {
            s32 extra = 0;
            if (target->isStatusActive(cf::BATTLE_STATUS_GEM_CHANCE_UP)) {
                cf::CBattleStateEntry* e = target->findStatusEntry(cf::BATTLE_STATUS_GEM_CHANCE_UP);
                extra = e->mValue;
            }
            cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_HEAL_ON_HIT_CHANCE);
            if (entry != nullptr && move->mTargetHp > 0.0f) {
                s32 procRate = entry->mRate;
                if (entry->mSource == cf::CBattleStateEntry::SOURCE_GEM) procRate += extra;
                if ((s32)move->mRolls[cf::CActorMove::ROLL_HIT_EFFECT] % 100 < procRate) {
                    s32 v = entry->mValue;
                    v *= getHealRate(nullptr, target, nullptr);
                    move->mTargetHp += (f32)v;
                }
            }
        }
        if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_HEAL_USED) &&
            target->isStatusActive(cf::BATTLE_STATUS_HEAL_ON_HIT_RATE)) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_HEAL_ON_HIT_RATE);
            if (entry != nullptr && move->mTargetHp > 0.0f) {
                f32 dmgScale = target->getMaxHp();
                s32 v = (s32)((f32)entry->mValue2 * dmgScale / 100.0f);
                v *= getHealRate(nullptr, target, nullptr);
                move->mTargetHp += (f32)v;
                if (entry->mValue > 0) {
                    if (move->mHitsLeft == 0) {
                        move->mHitsLeft = entry->mValue;
                    }
                    move->mHitsLeft -= 1;
                    if (move->mHitsLeft <= 0) {
                        move->mHitsLeft = 0;
                        move->mFlags[1].flags |= cf::CActorMove::MOVE_HEAL_USED | cf::CActorMove::MOVE_SET;
                    }
                }
            }
        }
    }

    // The target is defeated.
    if (move->mTargetHp <= 0.0f) {
        move->mFlags[1].flags |= cf::CActorMove::MOVE_DEFEATED | cf::CActorMove::MOVE_SET;
    }

    // COUNTER_DAMAGE: the attacker loses a multiple of the damage it deals.
    if (target->isStatusActive(cf::BATTLE_STATUS_COUNTER_DAMAGE)) {
        target->findStatusEntry(cf::BATTLE_STATUS_COUNTER_DAMAGE);
        if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) {
            if (move->mArts == nullptr) return;

            s32 roll = (s32)move->mRolls[cf::CActorMove::ROLL_STATUS] % 100;
            f32 mult = 1.0f;
            s32 th[3] = { move->mArts->getArtsLevel() / 2 + 3, move->mArts->getArtsLevel() + 10, 100 };
            f32 rates[3] = { 8.0f, 4.0f, 2.0f };
            for (int i = 0; i < 3; i++) {
                if ((roll -= th[i]) < 0) {
                    mult = rates[i];
                    break;
                }
            }
            if (target->getSkillTable() != nullptr) {
                s32 percent;
                if (target->getSkillTable()->GetSum(cf::SKILL_SPIKE_UP, &percent)) {
                    mult *= 1.0f + (f32)percent / 100.0f;
                }
            }
            f32 dmg = (f32)roundedMoveDamage(move);
            s32 rounded = (s32)(dmg + (dmg > 0.0f ? 0.5 : -0.5));
            move->mAttackerHp -= (f32)(s32)(rounded * mult + (rounded * mult > 0.0f ? 0.5 : -0.5));
        }
    }

    if (target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
        if (!(target->mActorFlags & cf::CActorParam::ACTOR_FLAG_SPIKES)) return;
        if (!target->hasActorStatus(cf::ACTOR_STATE_DOWN)) return;
    }
    if (target->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)) return;
    if (move->mFlags[0].flags & cf::CActorMove::RESULT_REFLECTED) return;

    // Spikes: statuses 0x40 to 0x67 of the target hurt an attacker who is near enough.
    for (int id = 0x40; id < 0x68; id++) {
        cf::CBattleStateEntry* entry = target->getEntryByIndex(id);
        int element = 0;
        switch (entry->mId) {
        case cf::BATTLE_STATUS_SPIKE_A: case cf::BATTLE_STATUS_SPIKE_AURA_A:
            element = getBuffElement(cf::BATTLE_STATUS_SPIKE_A);
            break;
        case cf::BATTLE_STATUS_SPIKE_B: case cf::BATTLE_STATUS_SPIKE_AURA_B:
            element = getBuffElement(cf::BATTLE_STATUS_SPIKE_B);
            break;
        case cf::BATTLE_STATUS_SPIKE_C: case cf::BATTLE_STATUS_SPIKE_AURA_C:
            element = getBuffElement(cf::BATTLE_STATUS_SPIKE_C);
            break;
        case cf::BATTLE_STATUS_SPIKE_D: case cf::BATTLE_STATUS_SPIKE_AURA_D:
            element = getBuffElement(cf::BATTLE_STATUS_SPIKE_D);
            break;
        }

        if (element != 0 && entry->mValue2 != 0 &&
            PSVECMag(ml::CVec3::difference(*attacker->getPosVector(), *target->getPosVector())) > (f32)entry->mValue2) {
            element = 0;
        }
        if (element == 0) continue;

        cf::CActorStats* atkP =
            attacker->getCurrentStats();
        s32 val = entry->mValue;
        // Not used below.
        f32 baseVal = val;
        f32 rateMul = 1.0f;
        s32 percent;
        if (target->getSkillTable() != nullptr) {
            if (target->findStatusEntry(cf::BATTLE_STATUS_SPIKE_B) != nullptr ||
                target->findStatusEntry(cf::BATTLE_STATUS_SPIKE_AURA_B) != nullptr) {
                if (target->getSkillTable()->GetSum(cf::SKILL_SPIKE_UP, &percent)) {
                    val = (s32)((f32)val *
                                (1.0f + (f32)percent / 100.0f));
                }
            }
        }
        // Reductions of the spike damage.
        if (attacker->isStatusActive(cf::BATTLE_STATUS_SPIKE_CUT)) {
            cf::CBattleStateEntry* e = attacker->findStatusEntry(cf::BATTLE_STATUS_SPIKE_CUT);
            rateMul -= 0.01f * (f32)e->mValue;
        }
        if (attacker->getSkillTable() != nullptr) {
            if (attacker->getSkillTable()->GetSum(cf::SKILL_SPIKE_DAMAGE_CUT, &percent)) {
                rateMul -= 0.01f * (f32)percent;
            }
        }
        val *= rateMul;
        if (val < 1) val = 0;
        if (attacker->isStatusActive(cf::BATTLE_STATUS_NO_DAMAGE)) val = 0;

        if (resistsElement(atkP, TOLERANCE_ABSORBS, element, 200)) {
            val -= val * 2;
        } else if (resistsElement(atkP, TOLERANCE_HALVES, element, 100)) {
            val *= 0.5f;
        }

        if (val != 0) {
            move->mAttackerHp -= (f32)val;
        }
    }
}

// Works out the events of a move. A target with the status REFLECT sends the
// move back at the attacker. First comes the art's own event, if its condition holds,
// then its second event, the barrier and the statuses that react to damage.
void cf::CBattleManager::workOutEvents(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (target == nullptr) return;

    if (!move->testFlag(cf::CActorMove::RESULT_BLOCKED) && target->isStatusActive(cf::BATTLE_STATUS_REFLECT) &&
        !target->isSameSide(attacker)) {
        target->findStatusEntry(cf::BATTLE_STATUS_REFLECT);
        if ((move->mFlags[1].flags & cf::CActorMove::MOVE_ATTACK) ||
            ((move->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) && !(move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS))) {
            target = attacker;
            move->mFlags[0].flags |= cf::CActorMove::RESULT_REFLECTED | cf::CActorMove::RESULT_SET;
        }
    }

    move->mAddedDamage = 0.0f;
    cf::CAttackParam* subObj = move->mArts;
    move->mFullDamage = 0.0f;
    attacker->getCurrentStats();
    target->getCurrentStats();

    if (!move->testFlag(cf::CActorMove::RESULT_BLOCKED) ||
        (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF)) {
        s32 hit = 0;
        if (!(subObj->mFlags & cf::CAttackParam::ARTS_FLAG_LAST_HIT_ONLY) ||
            lastHitNumber(subObj) == attacker->getMoveIndex() + 1) {
            u8 kind = subObj->mSpCond;
            switch (kind) {
            case cf::CAttackParam::ARTS_COND_TARGET_ARMOURED:
                if (attacker->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) {
                    if ((int)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED || (int)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED) hit = 1;
                } else {
                    if ((int)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED) hit = 1;
                }
                break;
            case cf::CAttackParam::ARTS_COND_TARGET_FAMILY_3:
                if ((int)target->getFamily() == 3) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_FRONT:
                if (move->mFlags[0].flags & cf::CActorMove::RESULT_FRONT) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_SIDE:
                if (move->mFlags[0].flags & cf::CActorMove::RESULT_SIDE) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_BACK:
                if (move->mFlags[0].flags & cf::CActorMove::RESULT_BACK) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_COMBO:
                if (attacker->isStatusActive(cf::BATTLE_STATUS_COMBO)) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_TARGET_DOWN:
                if (target->isStatusActive(cf::BATTLE_STATUS_DOWN)) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_TARGET_FAINT:
                if (target->isStatusActive(cf::BATTLE_STATUS_FAINT)) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_TARGET_AIMS_AT_USER:
            {
                u32 selfId = attacker->mObjectId;
                u32 id = target->getTargetId();
                if (id == selfId) hit = 1;
                break;
            }
            case cf::CAttackParam::ARTS_COND_KILLS:
                if (move->mDamage >= target->getHp()) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_NONE:
                if (subObj->mSpProc != cf::CAttackParam::ARTS_PROC_NONE) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_WEATHER_1: case cf::CAttackParam::ARTS_COND_WEATHER_2:
            case cf::CAttackParam::ARTS_COND_WEATHER_3: case cf::CAttackParam::ARTS_COND_WEATHER_4:
            case cf::CAttackParam::ARTS_COND_WEATHER_5: case cf::CAttackParam::ARTS_COND_WEATHER_6:
            case cf::CAttackParam::ARTS_COND_WEATHER_7: case cf::CAttackParam::ARTS_COND_WEATHER_8:
            case cf::CAttackParam::ARTS_COND_WEATHER_9: case cf::CAttackParam::ARTS_COND_WEATHER_10:
            case cf::CAttackParam::ARTS_COND_WEATHER_11: case cf::CAttackParam::ARTS_COND_WEATHER_12:
            case cf::CAttackParam::ARTS_COND_WEATHER_13:
            {
                u16 weather = getWeather();
                if (weather == kind - (cf::CAttackParam::ARTS_COND_WEATHER_1 - 1)) hit = 1;
                break;
            }
            case cf::CAttackParam::ARTS_COND_SIDE_ARMOURED:
                if (move->mFlags[0].flags & cf::CActorMove::RESULT_SIDE) {
                    if ((int)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED || (int)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED) hit = 1;
                }
                break;
            case cf::CAttackParam::ARTS_COND_TARGET_LOW_HP:
                if (target->getHpRatio() < 0.15f) hit = 1;
                break;
            }

            if ((subObj->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF) && isFirstTargetMove(move) == 0) hit = 0;
            if (!(move->mFlags[0].flags & cf::CActorMove::RESULT_INSTANT_DEATH)) {
                move->mDamage = move->mBaseDamage * move->mDamageRate;
            }

            if (hit) {
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                switch (subObj->mSpProc) {
                case cf::CAttackParam::ARTS_PROC_POWER:
                    if (move->mFlags[1].flags & cf::CActorMove::MOVE_WORKED_OUT) break;
                    move->mDamageRate += (f32)(subObj->mSpVal1 - 1);
                    move->mDamage = move->mBaseDamage * move->mDamageRate;
                    if (attacker->getSkillTable() != nullptr &&
                        attacker->getSkillTable()->TestBit(cf::SKILL_BACK_ARTS_UP) &&
                        (int)subObj->mSpCond == cf::CAttackParam::ARTS_COND_BACK) {
                        move->mDamageRate += 1.0f;
                    }
                    break;
                case cf::CAttackParam::ARTS_PROC_DOWN:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceArts = subObj;
                    ev.mId = cf::BATTLE_STATUS_DOWN;
                    ev.mValue = 0;
                    ev.mTimeLeft = (f32)subObj->mSpVal1;
                    ev.mInterval = 0.0f;
                    if (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF) {
                        workOutEvent(attacker, attacker, &ev, move);
                    } else {
                        workOutEvent(attacker, target, &ev, move);
                    }
                    break;
                case cf::CAttackParam::ARTS_PROC_DOWN_OTHERS: {
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceArts = subObj;
                    ev.mId = cf::BATTLE_STATUS_DOWN;
                    ev.mValue = CBattleStateEntry::DOWN_IGNORES_GUARD | CBattleStateEntry::DOWN_NEEDS_NO_BREAK;
                    ev.mTimeLeft = 3.0f;
                    ev.mInterval = 0.0f;
                    CfEnumListHolder holder;
                    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE, 0);
                    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                        cf::CfObjectActor* o = getObjectActor(holder.get()->getObjectAt(i));
                        if (o != target) {
                            workOutEvent(attacker, o, &ev, move);
                        }
                    }
                    break;
                }
                case cf::CAttackParam::ARTS_PROC_DOWN_3_SECONDS:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceArts = subObj;
                    ev.mId = cf::BATTLE_STATUS_DOWN;
                    ev.mValue = CBattleStateEntry::DOWN_IGNORES_GUARD | CBattleStateEntry::DOWN_NEEDS_NO_BREAK;
                    ev.mTimeLeft = 3.0f;
                    ev.mInterval = 0.0f;
                    workOutEvent(attacker, target, &ev, move);
                    break;
                case cf::CAttackParam::ARTS_PROC_FAINT:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceArts = subObj;
                    ev.mId = cf::BATTLE_STATUS_FAINT;
                    ev.mValue = 0;
                    ev.mTimeLeft = (f32)subObj->mSpVal1;
                    ev.mInterval = 0.0f;
                    if (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF) {
                        workOutEvent(attacker, attacker, &ev, move);
                    } else {
                        workOutEvent(attacker, target, &ev, move);
                    }
                    break;
                case cf::CAttackParam::ARTS_PROC_INSTANT_DEATH:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceArts = subObj;
                    ev.mId = cf::BATTLE_STATUS_INSTANT_DEATH;
                    ev.mValue = subObj->mSpVal1;
                    if (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF) {
                        workOutEvent(attacker, attacker, &ev, move);
                    } else {
                        workOutEvent(attacker, target, &ev, move);
                    }
                    break;
                case cf::CAttackParam::ARTS_PROC_STATUS:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceArts = subObj;
                    ev.mId = (s32)subObj->mSpVal1;
                    ev.mValue = subObj->mSpVal2;
                    ev.mTimeLeft = subObj->getStatusTime();
                    ev.mInterval = subObj->mStInterval;
                    if (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF) {
                        workOutEvent(attacker, attacker, &ev, move);
                    } else {
                        workOutEvent(attacker, target, &ev, move);
                    }
                    break;
                }
            }
        }
    }

    if (!(move->mFlags[0].flags & cf::CActorMove::RESULT_INSTANT_DEATH)) {
        move->mDamage = move->mBaseDamage * move->mDamageRate;
    }

    // The art's second event.
    if (!move->testFlag(cf::CActorMove::RESULT_BLOCKED) ||
        (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_STATUS_ON_SELF)) {
        if (!(subObj->mFlags & cf::CAttackParam::ARTS_FLAG_LAST_HIT_ONLY) ||
            lastHitNumber(subObj) == attacker->getMoveIndex() + 1) {
            if (subObj->mStType != 0) {
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                ev.mGiverId = attacker->mObjectId;
                ev.mSourceArts = subObj;
                ev.mId = subObj->mStType;
                ev.mValue = subObj->getStatusValue();
                ev.mValue2 = subObj->mStVal2;
                ev.mTimeLeft = subObj->getStatusTime();
                ev.mInterval = subObj->mStInterval;
                if (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_STATUS_ON_SELF) {
                    workOutEvent(attacker, attacker, &ev, move);
                } else {
                    workOutEvent(attacker, target, &ev, move);
                }
            }
        }
    }

    // A barrier absorbs damage up to its value.
    if (move->getRoundedDamage() > 0) {
        if (!(move->mFlags[0].flags & cf::CActorMove::RESULT_INSTANT_DEATH) && target->isStatusActive(cf::BATTLE_STATUS_REFLECT) &&
            !target->isSameSide(attacker) &&
            ((move->mFlags[1].flags & cf::CActorMove::MOVE_ATTACK) ||
             ((move->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) && !(move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)))) {
            move->mFlags[0].flags |= cf::CActorMove::RESULT_REFLECTED | cf::CActorMove::RESULT_SET;
        }
        u32 active = move->mFlags[0].flags & cf::CActorMove::RESULT_BARRIER;
        if ((active && (move->mFlags[1].flags & cf::CActorMove::MOVE_BARRIER_USED)) ||
            (!active && !(move->mFlags[1].flags & cf::CActorMove::MOVE_BARRIER_USED)) || active) {
            if (target->isStatusActive(cf::BATTLE_STATUS_BARRIER)) {
                cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_BARRIER);
                if (entry != nullptr) {
                    if (move->mFlags[1].flags & cf::CActorMove::MOVE_PRECALCULATING) {
                        s16 cap = entry->mValue2;
                        if (cap > 0 && move->mAbsorbLeft != -1) {
                            if (move->mAbsorbLeft == 0) {
                                move->mAbsorbLeft = cap;
                            }
                            move->mFullDamage = move->getRoundedDamage();
                            move->mDamage -= move->mAbsorbLeft;
                            move->mFlags[0].flags |= cf::CActorMove::RESULT_BARRIER | cf::CActorMove::RESULT_SET;
                            if (move->getRoundedDamage() > 0) {
                                move->mFlags[1].flags |= cf::CActorMove::MOVE_BARRIER_USED | cf::CActorMove::MOVE_SET;
                                move->mAbsorbLeft = -1;
                            } else {
                                move->mAbsorbLeft = -move->mDamage;
                            }
                        }
                    } else if (entry->mValue2 > 0) {
                        move->mFullDamage = move->getRoundedDamage();
                        move->mDamage -= entry->mValue2;
                        move->mFlags[0].flags |= cf::CActorMove::RESULT_BARRIER | cf::CActorMove::RESULT_SET;
                    }
                }
            }
        }
    }

    // Damage of an art without a blow: hit points and the statuses that react to damage.
    if ((int)subObj->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_EFFECT && move->getRoundedDamage() > 0) {
        if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_WORKED_OUT)) {
            move->mTargetHp -= move->getRoundedDamage();
        }
        if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_DEFEATED) && !target->isDead()) {
            if (target->isStatusActive(cf::BATTLE_STATUS_SURVIVE_CHANCE)) {
                s32 extra = 0;
                if (target->isStatusActive(cf::BATTLE_STATUS_GEM_CHANCE_UP)) {
                    extra = target->findStatusEntry(cf::BATTLE_STATUS_GEM_CHANCE_UP)->mValue;
                }
                cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_SURVIVE_CHANCE);
                if (entry != nullptr && move->mTargetHp <= 0.0f) {
                    s32 procRate = entry->mValue;
                    if (entry->mSource == cf::CBattleStateEntry::SOURCE_GEM) procRate += extra;
                    if ((s32)move->mRolls[cf::CActorMove::ROLL_HIT_EFFECT] % 100 < procRate) {
                        move->mFlags[0].flags |= cf::CActorMove::RESULT_SURVIVED | cf::CActorMove::RESULT_SET;
                        move->mTargetHp = 1.0f;
                    }
                }
            }
            if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_SURVIVE_USED) && target->isStatusActive(cf::BATTLE_STATUS_SURVIVE)) {
                cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_SURVIVE);
                if (entry != nullptr && move->mTargetHp <= 0.0f) {
                    move->mFlags[1].flags |= cf::CActorMove::MOVE_SURVIVE_USED | cf::CActorMove::MOVE_SET;
                    move->mTargetHp = 0.01f * ((f32)entry->mValue * target->getMaxHp());
                }
            }
            if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_SURVIVE_USED) && target->isStatusActive(cf::BATTLE_STATUS_SURVIVE_2)) {
                cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_SURVIVE_2);
                if (entry != nullptr && move->mTargetHp <= 0.0f) {
                    move->mFlags[1].flags |= cf::CActorMove::MOVE_SURVIVE_USED | cf::CActorMove::MOVE_SET;
                    move->mTargetHp = 0.01f * ((f32)entry->mValue * target->getMaxHp());
                }
            }
            if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_HEAL_USED) && target->isStatusActive(cf::BATTLE_STATUS_HEAL_ON_HIT)) {
                cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_HEAL_ON_HIT);
                if (entry != nullptr && move->mTargetHp > 0.0f) {
                    s32 v = entry->mValue;
                    v *= getHealRate(nullptr, target, nullptr);
                    move->mTargetHp += (f32)v;
                    if (entry->mValue2 > 0) {
                        if (move->mHitsLeft == 0) {
                            move->mHitsLeft = entry->mValue2;
                        }
                        if (--move->mHitsLeft <= 0) {
                            move->mHitsLeft = 0;
                            move->mFlags[1].flags |= cf::CActorMove::MOVE_HEAL_USED | cf::CActorMove::MOVE_SET;
                        }
                    }
                }
            }
            if (target->isStatusActive(cf::BATTLE_STATUS_HEAL_ON_HIT_CHANCE)) {
                s32 extra = 0;
                if (target->isStatusActive(cf::BATTLE_STATUS_GEM_CHANCE_UP)) {
                    extra = target->findStatusEntry(cf::BATTLE_STATUS_GEM_CHANCE_UP)->mValue;
                }
                cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_HEAL_ON_HIT_CHANCE);
                if (entry != nullptr && move->mTargetHp > 0.0f) {
                    s32 procRate = entry->mRate;
                    if (entry->mSource == cf::CBattleStateEntry::SOURCE_GEM) procRate += extra;
                    if ((s32)move->mRolls[cf::CActorMove::ROLL_HIT_EFFECT] % 100 < procRate) {
                        s32 v = entry->mValue;
                        v *= getHealRate(nullptr, target, nullptr);
                        move->mTargetHp += (f32)v;
                    }
                }
            }
            if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_HEAL_USED) && target->isStatusActive(cf::BATTLE_STATUS_HEAL_ON_HIT_RATE)) {
                cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_HEAL_ON_HIT_RATE);
                if (entry != nullptr && move->mTargetHp > 0.0f) {
                    s32 v = (s32)((f32)entry->mValue2 * target->getMaxHp() / 100.0f);
                    v *= getHealRate(nullptr, target, nullptr);
                    move->mTargetHp += (f32)v;
                    if (entry->mValue > 0) {
                        if (move->mHitsLeft == 0) {
                            move->mHitsLeft = entry->mValue;
                        }
                        if (--move->mHitsLeft <= 0) {
                            move->mHitsLeft = 0;
                            move->mFlags[1].flags |= cf::CActorMove::MOVE_HEAL_USED | cf::CActorMove::MOVE_SET;
                        }
                    }
                }
            }
        }
        if (move->mTargetHp <= 0.0f) {
            move->mFlags[1].flags |= cf::CActorMove::MOVE_DEFEATED | cf::CActorMove::MOVE_SET;
        }
    }
}

void cf::CBattleManager::hitTargets(cf::CfObjectActor* actor) {
    cf::CActorMove* src = actor->getMove();
    cf::CActorMove* dst = actor->getMoveSnapshot();

    // The actor has begun something else in the meantime.
    if (!src->isSameMove(dst)) return;
    if (actor->mTarget[0] == nullptr) return;

    cf::CfObjectActor* target =
        getObjectActor(findObjectById(src->mTargetId));
    cf::CAttackParam* arts = src->mArts;
    cf::CActorMove copy(*src);

    if (target != nullptr && target->mTarget[0] != nullptr) {
        if ((target->mKindFlags & cf::CfObject::KIND_ENE) == 0 && (target->mKindFlags & cf::CfObject::KIND_PC) == 0) return;
        if (arts == nullptr) return;

        // An art with a fatal vision was not prevented: the whole party falls.
        if (!target->isDead() &&
            !cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) &&
            (arts->mFlags & cf::CAttackParam::ARTS_FLAG_FATAL_VISION)) {
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CActorParam* o = getObjectActor(
                    holder.get()->getObjectAt(i));
                o->setHp(0.0f);
            }
            return;
        }

        if (src->isMainTargetListed()) {
            int ok = 1;
            if ((actor->mKindFlags & cf::CfObject::KIND_PC) && actor->mDataIndex == cf::CHARA_MELIA &&
                (src->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) &&
                actor->getMoveIndex() != 1) {
                ok = 0;
            }
            if (ok) {
                mChain.onHit(actor);
                mVisionTell.raiseDamage(actor);
            }
            suddenCommuStubHit(&mSuddenCommu.unk28, actor);
            CCharVoiceMan::noteVisionBreaker(actor, target);
            carryOutMove(actor, target, src);
            if (target->mKindFlags & cf::CfObject::KIND_ENE) {
                static_cast<cf::CfObjectImplEne*>(target->mImpl)->callGroupToBattle();
            }
        }
    }

    if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        // Hands the move on to every other participant: each gets a copy without the
        // damage, tagged with its own id and linked to the original.
        for (int i = 0; i < 16; i++) {
            if (copy.mTargetIds[i] == 0) continue;
            cf::CfObjectActor* pl =
                getObjectActor(findObjectById(copy.mTargetIds[i]));
            if (pl == nullptr || pl->isDead()) {
                copy.mTargetIds[i] = 0;
                continue;
            }
            if (pl == target) continue;

            cf::CActorMove ws = copy;
            clearDamage(&ws);
            ws.unk7C = 0;
            ws.mFlags[0].flags = 0;
            ws.mFlags[1].flags &= ~0xFF;
            ws.mTargetId = pl->mObjectId;
            ws.mParent = &copy;
            ws.mFlags[1].flags |= cf::CActorMove::MOVE_SPREAD | cf::CActorMove::MOVE_SET;

            workOutMove(actor, pl, &ws);
            carryOutMove(actor, pl, &ws);

            if (mActors.find(pl) == mActors.end() && (pl->mKindFlags & cf::CfObject::KIND_ENE) &&
                !(pl->mActorFlags & cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE)) {
                registerBattleActor(pl);
            }
        }
    }

    // Uses up NEXT_ARTS_UP.
    if (actor->isStatusActive(cf::BATTLE_STATUS_NEXT_ARTS_UP)) {
        if (arts != nullptr) {
            if ((u32)(arts->mAtkType - cf::CAttackParam::ARTS_ATK_TYPE_PHYSICAL) <= 1) {
                if (src->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) {
                    actor->clearStatusId(cf::BATTLE_STATUS_NEXT_ARTS_UP);
                }
            }
        }
    }

    // Sharla, led by the player, has put someone to sleep.
    if (actor->mDataIndex == cf::CHARA_SHARLA) {
        if (actor->mKindFlags & cf::CfObject::KIND_PC) {
            if (actor == cf::CfGameManager::getPlayer(0)) {
                if (arts != nullptr) {
                    if ((arts->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS) &&
                        (int)arts->mStType == cf::BATTLE_STATUS_SLEEP) {
                        cf::CAIActionSlot slot;
                        slot.setActionOn(actor->mObjectId, cf::CAIActionEntry::AI_ACTION_TYPE_1, 0, 0, 5.0f);
                        actor->pushActionFront(&slot);
                    }
                }
            }
        }
    }

    if (actor->mKindFlags & cf::CfObject::KIND_PC) {
        if (checkFlag(BATTLE_FLAG_NO_ATTACK_YET)) {
            clearFlags(BATTLE_FLAG_NO_ATTACK_YET);
        }
    }

    u32 sid = getStatusId(actor);
    if (testActorStatus(actor, &sid, cf::ACTOR_STATE_NOT_ATTACKED_YET)) {
        actor->mObjectState->clearObjState(cf::ACTOR_STATE_NOT_ATTACKED_YET);
    }

    if ((cf::CBattleManager::spInstance ? mVision.getActiveSub() : nullptr) != nullptr) {
        mVision.onHit(actor, target);
    }

    // Works the next hit out when the art has more of them.
    if (src->mTargetId != 0) {
        if ((s32)copy.mActionNo == (s32)src->mActionNo) {
            cf::CAttackParam* nextArts = src->mArts;
            actor->pushMove();
            if (nextArts != nullptr) {
                s32 hits = nextArts->mDmgTime;
                s32 done = actor->getMoveIndex();
                if (hits > done) {
                    cf::CActorMove* src2 = actor->getMove();
                    workOutMove(actor, target, src2);
                }
            }
        }
    }
}

void cf::CBattleManager::clearFlags(u32 mask) {
    mFlags &= ~mask;
}

// Carries a finished move out: passes it on by its type and then applies the statuses
// that follow it.
void cf::CBattleManager::carryOutMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move) {

    if (target == nullptr) return;

    if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_WORKED_OUT)) {
        workOutMove(actor, target, move);
    }

    cf::CAttackParam* sub = move->mArts;
    if (sub == nullptr) return;
    if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_FATAL_VISION) return;

    if (checkFlag(BATTLE_FLAG_VOICE_EVENT)) return;
    actor->addTpForAttack(move);

    cf::CActorMove local = *move;

    switch (sub->mAtkType) {
    case cf::CAttackParam::ARTS_ATK_TYPE_PHYSICAL:
    case cf::CAttackParam::ARTS_ATK_TYPE_ETHER:
        carryOutBlow(actor, target, move);
        break;
    case cf::CAttackParam::ARTS_ATK_TYPE_EFFECT:
        carryOutEffect(actor, target, move);
        break;
    case cf::CAttackParam::ARTS_ATK_TYPE_AURA:
    case cf::CAttackParam::ARTS_ATK_TYPE_AURA_PHYSICAL:
    case cf::CAttackParam::ARTS_ATK_TYPE_AURA_ETHER:
        carryOutAura(actor, target, move);
        break;
    }

    if (local.mFlags[1].flags & cf::CActorMove::MOVE_FIRST_STRIKE) {
        if (actor->getTensionLevel() == TENSION_LOWEST) {
            actor->setTensionLevel(TENSION_NORMAL);
        }
    }

    if (local.mFlags[1].flags & (cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_TALENT_ARTS)) {
        bool givesNoHeal = false;
        if (sub != nullptr) {
            if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_TALENT) {
                u16 artsId = sub->mArtsId;
                if ((artsId >= 0x2A && artsId <= 0x2C) || (artsId >= 0x3D && artsId <= 0x3E) || artsId == 1) {
                    givesNoHeal = true;
                }
            }
        }
        if (!givesNoHeal) {
            if (actor->isStatusActive(cf::BATTLE_STATUS_ARTS_HEAL)) {
                cf::CBattleStateEntry* entry = actor->findStatusEntry(cf::BATTLE_STATUS_ARTS_HEAL);
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                ev.mGiverId = actor->mObjectId;
                ev.mId = cf::BATTLE_STATUS_HEAL;
                ev.mValue = entry->mValue;
                ev.mSource = cf::CBattleStateEntry::SOURCE_STATUS;

                if (move->mTargetId != 0) {
                    applyBattleEvent(actor, actor, &ev, move);
                } else {
                    applyBattleEvent(actor, actor, &ev, &local);
                }
            }
        }
    }

    if (local.mFlags[1].flags & (cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_TALENT_ARTS)) {
        if (actor->isStatusActive(cf::BATTLE_STATUS_COMBO)) {
            if ((sub->mFlags & cf::CAttackParam::ARTS_FLAG_LAST_HIT_ONLY) &&
                (lastHitNumber(sub) != actor->getMoveIndex() + 1) &&

                (local.mFlags[0].flags & cf::CActorMove::RESULT_HIT) && !(local.mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) &&
                !(local.mFlags[0].flags & cf::CActorMove::RESULT_ARMOUR)) {
                // The combo stays until the last hit.
            } else {
                cf::CBattleStateEntry* entry = actor->findStatusEntry(cf::BATTLE_STATUS_COMBO);
                if (entry->mSourceArts != sub) {
                    actor->clearStatusId(cf::BATTLE_STATUS_COMBO);
                }
            }
        }
    }

    if (local.mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) {
        if (target->isStatusActive(cf::BATTLE_STATUS_ARTS_GUARD)) {
            if (actor != target) {
                if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_LAST_HIT_ONLY) {
                    if (lastHitNumber(sub) != actor->getMoveIndex() + 1) return;
                }
                if ((local.mFlags[0].flags & cf::CActorMove::RESULT_HIT) || (local.mFlags[1].flags & cf::CActorMove::MOVE_EVENT)) {
                    cf::CBattleStateEntry* entry = target->findTopStatusEntry(cf::BATTLE_STATUS_ARTS_GUARD);
                    if (entry->mMoveSerial != local.mSerial) {
                        target->removeStatusEntry(entry);
                    }
                }
            }
        }
    }
}

// name-guess: fires the status `id` when the attacker has `status` and the roll of the hit is below its chance.
// `value`: 0 = the value of the attacker's status. `periodic`: it acts again every two seconds.
inline void cf::CBattleManager::emitHitStatus(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move,
                                              cf::CBattleStateEntry& ev, s32 bonus, u32 status, u16 id, s32 value, bool periodic) {
    if (attacker->isStatusActive(status)) {
        cf::CBattleStateEntry* entry = attacker->findStatusEntry(status);
        s32 chance = entry->mRate;
        if (entry->mSource == cf::CBattleStateEntry::SOURCE_GEM_ATTACK) chance += bonus;
        if ((s32)move->mRolls[cf::CActorMove::ROLL_HIT_EFFECT] < chance) {
            std::memset(&ev, 0, sizeof(ev));
            ev.mGiverId = attacker->mObjectId;
            ev.mId = id;
            ev.mValue = value != 0 ? value : entry->mValue;
            ev.mTimeLeft = 10.0f;
            if (periodic) ev.mInterval = 2.0f;
            ev.mSource = cf::CBattleStateEntry::SOURCE_STATUS;
            applyBattleEvent(attacker, target, &ev, move);
        }
    }
}

// Who deals the damage: 1 or 2 for a party member behind the leader, else 0.
static inline s32 getAttackerKind(cf::CfObjectActor* attacker) { // name-guess
    s32 attackerKind = 0;

    if (attacker->isKind(cf::CfObject::KIND_PC)) {
        cf::CfObjectMove* member = attacker;
        if (member != cf::CfGameManager::getPlayer(0)) {
            CfEnumListHolder holder;
            cf::CfObjEnumList* list = holder.get();
            list->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
            list = holder.get();
            if (list->mObjList.mCount == 2) {
                attackerKind = 1;
            } else {
                cf::CtrlObjectParamSlots* table = cf::CtrlObjectParamWork::getSlots();
                u16 id = attacker->mDataIndex;
                if (id != table->ids.battle[1]) attackerKind = 1;
                else if (id != table->ids.battle[2]) attackerKind = 2;
            }
        }
    }
    return attackerKind;
}

// A physical or ether attack arrives at its target: damage, reactions, sounds and the
// statuses that follow.
void cf::CBattleManager::carryOutBlow(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    s32 appliedDamage;
    cf::CAttackParam* sub = move->mArts;
    cf::CActorMove localMove;

    if (target == nullptr) return;

    if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        if (target->isDead()) return;
        if (target->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD)) return;
    }
    if (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE) return;
    if (attacker->mTarget[0] == nullptr || target->mTarget[0] == nullptr) return;

    // ARTS_GUARD blocks a talent art completely when its value is at least the art's level.
    if (target->isStatusActive(cf::BATTLE_STATUS_ARTS_GUARD) &&
        (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) && !(move->mFlags[0].flags & cf::CActorMove::RESULT_ARTS_GUARDED)) {
        cf::CBattleStateEntry* guard = target->findTopStatusEntry(cf::BATTLE_STATUS_ARTS_GUARD);
        if (guard->mValue >= sub->getArtsLevel()) {
            move->mBaseDamage = 1.0f;
            move->mDamage = 1.0f;
            move->mFlags[0].flags = (move->mFlags[0].flags | cf::CActorMove::RESULT_ARTS_GUARDED | cf::CActorMove::RESULT_SET) &
                                     ~(cf::CActorMove::RESULT_KNOCK_BACK | cf::CActorMove::RESULT_BLOW);
        }
    }

    // GUARD_STANCE halves the damage of physical arts.
    if (target->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE) && !(move->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED)) {
        if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_PHYSICAL ||
            (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_AURA_PHYSICAL) {
            move->mFlags[0].flags &= ~(cf::CActorMove::RESULT_KNOCK_BACK | cf::CActorMove::RESULT_BLOW);
            if (!move->testFlag1(cf::CActorMove::MOVE_TALENT_ARTS)) {
                move->mFlags[0].flags |= cf::CActorMove::RESULT_GUARDED | cf::CActorMove::RESULT_SET;
                move->mBaseDamage *= 0.5f;
                move->mDamage = move->mBaseDamage * move->mDamageRate;
            }
        }
    }

    if (move->testFlag(cf::CActorMove::RESULT_HIT)) {
        f32 rateMul = 1.0f;

        if (target->isStatusActive(cf::BATTLE_STATUS_REFLECT) && !target->isSameSide(attacker)) {
            target->findStatusEntry(cf::BATTLE_STATUS_REFLECT);
            if ((move->mFlags[1].flags & cf::CActorMove::MOVE_ATTACK) ||
                ((move->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) && !(move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS))) {
                target = attacker;
                move->mFlags[0].flags |= cf::CActorMove::RESULT_REFLECTED | cf::CActorMove::RESULT_SET;
            }
        } else {
            move->mFlags[0].flags &= ~cf::CActorMove::RESULT_REFLECTED;
        }

        if (target->isStatusActive(cf::BATTLE_STATUS_COUNTER_DAMAGE)) {
            target->findStatusEntry(cf::BATTLE_STATUS_COUNTER_DAMAGE);
            if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) {
                if (move->mArts == nullptr) return;

                s32 rem = (s32)move->mRolls[cf::CActorMove::ROLL_STATUS] % 100;
                f32 rate = 1.0f;
                s32 th[3] = { move->mArts->getArtsLevel() / 2 + 3, move->mArts->getArtsLevel() + 10, 100 };
                f32 rates[3] = { 8.0f, 4.0f, 2.0f };
                for (int i = 0; i < 3; i++) {
                    if ((rem -= th[i]) < 0) {
                        rate = rates[i];
                        break;
                    }
                }

                if (target->getSkillTable() != nullptr) {
                    s32 v;
                    if (target->getSkillTable()->GetSum(cf::SKILL_SPIKE_UP, &v)) {
                        rate += 0.01f * (f32)v;
                    }
                }

                int dmgFlags = damageFlags(move);
                s32 power = move->getRoundedDamage();
                if (move->getRoundedDamage() <= 0) {
                    f32 v = move->mFullDamage;
                    power = (s32)(v + (v > 0.0f ? 0.5 : -0.5));
                }
                attacker->applyDamage((f32)-(s32)(power * rate + (power * rate > 0.0f ? 0.5 : -0.5)), cf::DAMAGE_TYPE_SPIKE, 0, dmgFlags);
                CCharVoiceMan::enqueueDamageVoice(attacker, target, (s32)(-move->mDamage * rate));
                CCharVoiceMan::clearPlayerMisses(target);
                awardHit(target, (s32)(move->mDamage * rate), move);
                attacker->addTpForDamage(move);
            }
        }

        // Set but never read.
        bool isAttack = false;
        if (move->mFlags[1].flags & cf::CActorMove::MOVE_ATTACK) {
            isAttack = true;
        }
        if (move->mArts == nullptr) return;
        if (!(sub->mFlags & cf::CAttackParam::ARTS_FLAG_LAST_HIT_ONLY) ||
            lastHitNumber(sub) == attacker->getMoveIndex() + 1) {
            carryOutEffect(attacker, target, move);
        }

        {
            appliedDamage = ml::math::round(move->mDamage * rateMul);
            if (move->mArts == nullptr) return;
            if (move->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) CCharVoiceMan::enqueueGuardedVoice(attacker);
            else if (move->mFlags[0].flags & 0x60) CCharVoiceMan::enqueueGuardedVoice(attacker);

            if (move->mArts == nullptr) return;
            if (move->mFlags[1].flags & cf::CActorMove::MOVE_ATTACK) {
                // Statuses of the attacker that give an attack an effect: each fires its event when
                // the roll of the hit is below its chance.
                s32 bonus = 0;
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                if (attacker->isStatusActive(cf::BATTLE_STATUS_HIT_CHANCE_UP)) {
                    bonus = attacker->findStatusEntry(cf::BATTLE_STATUS_HIT_CHANCE_UP)->mValue;
                }

                emitHitStatus(attacker, target, move, ev, bonus, cf::BATTLE_STATUS_HIT_STR_DOWN, cf::BATTLE_STATUS_STR_DOWN, 0, false);
                emitHitStatus(attacker, target, move, ev, bonus, cf::BATTLE_STATUS_HIT_AGI_DOWN, cf::BATTLE_STATUS_AGI_DOWN, 0, false);
                emitHitStatus(attacker, target, move, ev, bonus, cf::BATTLE_STATUS_HIT_ETH_DOWN, cf::BATTLE_STATUS_ETH_DOWN, 0, false);
                emitHitStatus(attacker, target, move, ev, bonus, cf::BATTLE_STATUS_HIT_PHYS_RESIST_DOWN,
                    cf::BATTLE_STATUS_PHYS_RESIST_DOWN, 0, false);
                emitHitStatus(attacker, target, move, ev, bonus, cf::BATTLE_STATUS_HIT_ETHER_RESIST_DOWN,
                    cf::BATTLE_STATUS_ETHER_RESIST_DOWN, 0, false);
                emitHitStatus(attacker, target, move, ev, bonus, cf::BATTLE_STATUS_HIT_DOT_A, cf::BATTLE_STATUS_DOT_A, 0, true);
                emitHitStatus(attacker, target, move, ev, bonus, cf::BATTLE_STATUS_HIT_DOT_B, cf::BATTLE_STATUS_DOT_B, 0, true);
                emitHitStatus(attacker, target, move, ev, bonus, cf::BATTLE_STATUS_HIT_DOT_C, cf::BATTLE_STATUS_DOT_C, 0, true);
                emitHitStatus(attacker, target, move, ev, bonus, cf::BATTLE_STATUS_HIT_DOT_D, cf::BATTLE_STATUS_DOT_D, 0, true);

                if (attacker->isStatusActive(cf::BATTLE_STATUS_HIT_AURA_DAMAGE_A)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(cf::BATTLE_STATUS_HIT_AURA_DAMAGE_A);
                    std::memset(&ev, 0, sizeof(ev));
                    ev.mGiverId = attacker->mObjectId;
                    ev.mId = cf::BATTLE_STATUS_AURA_DAMAGE_A;
                    ev.mValue = entry->mValue;
                    ev.mTimeLeft = ev.mInterval = 0.35f;
                    ev.mSource = cf::CBattleStateEntry::SOURCE_STATUS;
                    applyBattleEvent(attacker, target, &ev, move);
                }

                if (attacker->isStatusActive(cf::BATTLE_STATUS_HIT_DRAIN_HP)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(cf::BATTLE_STATUS_HIT_DRAIN_HP);
                    s32 chance = entry->mRate;
                    if (entry->mSource == cf::CBattleStateEntry::SOURCE_GEM_ATTACK) chance += bonus;
                    if ((s32)move->mRolls[cf::CActorMove::ROLL_HIT_EFFECT] < chance) {
                        std::memset(&ev, 0, sizeof(ev));
                        ev.mGiverId = attacker->mObjectId;
                        ev.mId = cf::BATTLE_STATUS_DRAIN_HP;
                        ev.mValue = entry->mValue;
                        ev.mValue2 = entry->mValue;
                        ev.mSource = cf::CBattleStateEntry::SOURCE_STATUS;
                        applyBattleEvent(attacker, target, &ev, move);
                    }
                }

                emitHitStatus(attacker, target, move, ev, bonus, cf::BATTLE_STATUS_HIT_ACT_FAIL, cf::BATTLE_STATUS_ACT_FAIL, 0x4B, false);
                emitHitStatus(attacker, target, move, ev, bonus, cf::BATTLE_STATUS_HIT_BREAK, cf::BATTLE_STATUS_BREAK, 0, false);
                emitHitStatus(attacker, target, move, ev, bonus, cf::BATTLE_STATUS_HIT_ATTACK_SPEED_DOWN,
                    cf::BATTLE_STATUS_ATTACK_SPEED_DOWN, 0x32, false);
                emitHitStatus(attacker, target, move, ev, bonus, cf::BATTLE_STATUS_HIT_BIND, cf::BATTLE_STATUS_BIND, 0, false);

                if (!(move->mFlags[0].flags & cf::CActorMove::RESULT_ARMOUR)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(cf::BATTLE_STATUS_PIERCE_ARMOUR);
                    if (entry != nullptr ||
                        (entry = attacker->findStatusEntry(cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR)) != nullptr) {
                        if ((int)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED || (int)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED) {
                            cf::CBattleStateEntry damageEvent;
                            std::memset(&damageEvent, 0, sizeof(damageEvent));
                            damageEvent.mGiverId = attacker->mObjectId;
                            damageEvent.mSourceKey = 0;
                            damageEvent.mId = cf::BATTLE_STATUS_ADDED_DAMAGE;
                            damageEvent.mValue = entry->mValue;
                            damageEvent.mTimeLeft = damageEvent.mInterval = 0.35f;
                            applyBattleEvent(attacker, target, &damageEvent, move);
                        }
                    }
                }

                if (attacker->getSkillTable() != nullptr) {
                    s32 value, chance;
                    if (attacker->getSkillTable()->GetSumMax(cf::SKILL_HIT_DRAIN_TP, &value, &chance) &&
                        (s32)move->mRolls[cf::CActorMove::ROLL_STATUS] < chance) {
                        cf::CBattleStateEntry drainEvent;
                        std::memset(&drainEvent, 0, sizeof(drainEvent));
                        drainEvent.mGiverId = attacker->mObjectId;
                        drainEvent.mSourceKey = 0;
                        drainEvent.mId = cf::BATTLE_STATUS_DRAIN_TP;
                        drainEvent.mValue = value;
                        applyBattleEvent(attacker, target, &drainEvent, move);
                    }
                }
            }

            localMove = *move;
            s32 attackerKind = getAttackerKind(attacker);

            cf::DamageType mvType = move->getDamageType();

            target->applyDamage((f32)-appliedDamage, mvType, attackerKind, move->mFlags[0].flags);
            CCharVoiceMan::enqueueDamageVoice(target, attacker, -appliedDamage);
            CCharVoiceMan::clearPlayerMisses(attacker);
            awardHit(attacker, appliedDamage, move);
            if (move->mArts == nullptr) return;

            if (appliedDamage >= 0) mSuddenCommu.onAttack(attacker, target, &localMove);

            // Hit effect: the one of the attack's animation, or else the one for the
            // element.
            if (attacker->getMainAnimTarget()->getActParam()->getHitEffect() != nullptr) {
                u32 kind = attacker->getMainAnimTarget()->getActParam()->getHitEffect()->mTargetFlags & 0x7F;
                cf::CfObjectActor* who = target;
                if (!kind) who = attacker;
                CTaskGameEff::createHitEffect(who, attacker,
                                           attacker->getMainAnimTarget()->getActParam()->getHitEffect()->mEffectId,
                                           attacker->getMainAnimTarget()->getActParam()->getHitEffect()->mMode);
            } else {
                if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_HIT_EFFECT_2) {
                    CTaskGameEff::createHitEffect(target, attacker, sElementEffectTable[sub->mElem][1], 0);
                } else if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_HIT_EFFECT_3) {
                    CTaskGameEff::createHitEffect(target, attacker, sElementEffectTable[sub->mElem][2], 0);
                } else {
                    CTaskGameEff::createHitEffect(target, attacker, sElementEffectTable[sub->mElem][0], 0);
                }
            }

            // Reactions and follow-up events, but not while a vision is played.
            bool counters = false;
            bool canCounter = true;
            if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
                u32 attackerId = attacker->mObjectId;
                if (attackerId != target->getTargetId()) {
                    canCounter = false;
                }
                if (hasStatus(target, cf::ACTOR_STATE_OUT_OF_BATTLE)) canCounter = false;
                if (hasStatus(target, cf::ACTOR_STATE_ANY_ACTION) ||
                    target->isStatusActive(cf::BATTLE_STATUS_ACT_FAIL) ||
                    target->isStatusActive(cf::BATTLE_STATUS_SWAY) ||
                    target->isStatusActive(cf::BATTLE_STATUS_SLEEP) ||
                    target->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
                    target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                    canCounter = false;
                }

                if (target->isDead()) {
                    if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_SPREAD)) attacker->setActorStatus(cf::ACTOR_STATE_TARGET_DEFEATED);
                    if (mChain.isRunning()) {
                        mPartyGauge.addClamped(0x64);
                    }
                    awardEnemyBeaten(target, attacker);
                    canCounter = false;
                } else {
                    if ((localMove.mFlags[0].flags & cf::CActorMove::RESULT_CRITICAL) && target->isKind(cf::CfObject::KIND_PC)) {
                        cf::CBattleManager::spInstance->applyTensionEvent(target, nullptr, cf::CBattleManager::TENSION_EVENT_CRITICAL_TAKEN, 0);
                    }
                }

                if (canCounter && (localMove.mFlags[1].flags & cf::CActorMove::MOVE_ATTACK)) {
                    if ((counters = target->isCounterRoll(localMove.mRolls[cf::CActorMove::ROLL_COUNTER]))) {
                        installSlot(target, attacker, cf::CAIActionEntry::AI_ACTION_COUNTER);
                    }
                }

                if (hasStatus(attacker, cf::ACTOR_STATE_NOT_ATTACKED_YET)) {
                    if (localMove.mFlags[0].flags & cf::CActorMove::RESULT_BACK) {
                        if (checkFlag(BATTLE_FLAG_NO_ATTACK_YET) != 0) {
                            cf::CBattleManager::spInstance->applyTensionEvent(attacker, target, cf::CBattleManager::TENSION_EVENT_FIRST_HIT_BACK, 0);
                        }
                    }
                }
                if (localMove.mFlags[0].flags & cf::CActorMove::RESULT_CRITICAL) {
                    if (attacker->isKind(cf::CfObject::KIND_PC)) {
                        s32 v = 0;
                        if (attacker->getSkillTable()) attacker->getSkillTable()->GetSum(cf::SKILL_CRITICAL_TENSION, &v);
                        cf::CBattleManager::spInstance->applyTensionEvent(attacker, target, cf::CBattleManager::TENSION_EVENT_CRITICAL, v);
                        mPartyGauge.addClamped(0xA);
                    }
                }
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    if ((localMove.mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) || (localMove.mFlags[0].flags & cf::CActorMove::RESULT_ARMOUR)) {
                        if (attacker->getTensionLevel() == TENSION_HIGHEST) mPartyGauge.addClamped(0xA);
                    }
                }
                if (localMove.mFlags[1].flags & (cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_TALENT_ARTS)) {
                    if (target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                        cf::CBattleManager::spInstance->applyTensionEvent(attacker, target, cf::CBattleManager::TENSION_EVENT_ARTS_ON_DOWN, 0);
                    }
                    if (target->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
                        target->isStatusActive(cf::BATTLE_STATUS_SLEEP)) {
                        cf::CBattleManager::spInstance->applyTensionEvent(attacker, target, cf::CBattleManager::TENSION_EVENT_ARTS_ON_FAINT, 0);
                    }
                }

                {
                    s32 v = 0;
                    if (attacker->getSkillTable()) attacker->getSkillTable()->GetSum(cf::SKILL_MISS_TENSION, &v);
                    if (localMove.mFlags[0].flags & (cf::CActorMove::RESULT_BLOCKED | cf::CActorMove::RESULT_STATUS_RESISTED)) {
                        cf::CBattleManager::spInstance->applyTensionEvent(attacker, nullptr, cf::CBattleManager::TENSION_EVENT_BLOCKED, v);
                    }
                    if (localMove.mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) {
                        cf::CBattleManager::spInstance->applyTensionEvent(attacker, nullptr, cf::CBattleManager::TENSION_EVENT_GUARDED, v);
                    }
                    if (target->isStatusActive(cf::BATTLE_STATUS_FAINT)) {
                        if (attacker->findStatusEntry(cf::BATTLE_STATUS_FAINT_TENSION) != nullptr) {
                            attacker->addTension(attacker->findStatusEntry(cf::BATTLE_STATUS_FAINT_TENSION)->mValue);
                        }
                    }
                }

                attacker->healOnCritical(&localMove);
                target->addTpForDamage(&localMove);
            } else {
                target->addTpForDamage(&localMove);
            }

            if (!target->isStatusActive(cf::BATTLE_STATUS_DOWN) ||
                ((target->mActorFlags & cf::CActorParam::ACTOR_FLAG_SPIKES) && hasStatus(target, cf::ACTOR_STATE_DOWN))) {
                if (!target->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL) && !(localMove.mFlags[0].flags & cf::CActorMove::RESULT_REFLECTED)) {
                    for (int id = 0x40; id < 0x68; id++) {
                        cf::CBattleStateEntry* st = target->getEntryByIndex(id);
                        int cat = 0;
                        switch (st->mId) {
                        case cf::BATTLE_STATUS_SPIKE_A: case cf::BATTLE_STATUS_SPIKE_AURA_A:
                            cat = getBuffElement(cf::BATTLE_STATUS_SPIKE_A);
                            break;
                        case cf::BATTLE_STATUS_SPIKE_B: case cf::BATTLE_STATUS_SPIKE_AURA_B:
                            cat = getBuffElement(cf::BATTLE_STATUS_SPIKE_B);
                            break;
                        case cf::BATTLE_STATUS_SPIKE_C: case cf::BATTLE_STATUS_SPIKE_AURA_C:
                            cat = getBuffElement(cf::BATTLE_STATUS_SPIKE_C);
                            break;
                        case cf::BATTLE_STATUS_SPIKE_D: case cf::BATTLE_STATUS_SPIKE_AURA_D:
                            cat = getBuffElement(cf::BATTLE_STATUS_SPIKE_D);
                            break;
                        case cf::BATTLE_STATUS_SPIKE_STATUS: case cf::BATTLE_STATUS_SPIKE_AURA_STATUS:
                            if (!mChain.isRunning()) {
                                if (st->mValue2 == 0 ||
                                    PSVECMag(ml::CVec3::difference(*attacker->getPosVector(), *target->getPosVector())) <= (f32)st->mValue2) {
                                    cf::CBattleStateEntry ev;
                                    std::memset(&ev, 0, sizeof(ev));
                                    ev.mGiverId = attacker->mObjectId;
                                    ev.mSourceKey = 0;
                                    ev.mId = st->mValue3;
                                    ev.mValue = st->mMaxValue;
                                    ev.mTimeLeft = 10.0f;
                                    ev.mInterval = 0.0f;
                                    ev.mFlags |= cf::CBattleStateEntry::FLAG_FROM_SPIKE;
                                    applyBattleEvent(target, attacker, &ev, &localMove);
                                    CTaskGameEff::createCasterEffect(0x42, static_cast<cf::CfObjectMove*>(attacker));
                                    cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, 0x1B6, 0, 0, 0.6f);
                                }
                            }
                            break;
                        }

                        if (cat != 0 && st->mValue2 != 0 &&
                            PSVECMag(ml::CVec3::difference(*attacker->getPosVector(), *target->getPosVector())) > (f32)st->mValue2) {
                            cat = 0;
                        }
                        if (cat == 0) continue;

                        cf::CActorStats* bs = attacker->getCurrentStats();
                        s32 val = st->mValue;
                        // Not used below.
                        f32 baseVal = val;
                        f32 rate = 1.0f;
                        s32 v;
                        if (target->getSkillTable() != nullptr &&
                            (target->findStatusEntry(cf::BATTLE_STATUS_SPIKE_B) != nullptr ||
                                target->findStatusEntry(cf::BATTLE_STATUS_SPIKE_AURA_B) != nullptr)) {
                            if (target->getSkillTable()->GetSum(cf::SKILL_SPIKE_UP, &v)) {
                                val = (s32)((f32)val * (1.0f + (f32)v / 100.0f));
                            }
                        }
                        if (attacker->isStatusActive(cf::BATTLE_STATUS_SPIKE_CUT)) {
                            rate -= 0.01f * (f32)attacker->findStatusEntry(cf::BATTLE_STATUS_SPIKE_CUT)->mValue;
                        }
                        if (attacker->getSkillTable() != nullptr) {
                            if (attacker->getSkillTable()->GetSum(cf::SKILL_SPIKE_DAMAGE_CUT, &v)) {
                                rate -= 0.01f * (f32)v;
                            }
                        }
                        val = (s32)((f32)val * rate);
                        if (val < 1) val = 0;
                        if (attacker->isStatusActive(cf::BATTLE_STATUS_NO_DAMAGE)) val = 0;

                        if (resistsElement(bs, TOLERANCE_ABSORBS, cat, 200)) {
                            val -= val * 2;
                        } else if (resistsElement(bs, TOLERANCE_HALVES, cat, 100)) {
                            val *= 0.5f;
                        }

                        if (val != 0) {
                            attacker->applyDamage((f32)-val, cf::DAMAGE_TYPE_SPIKE, 0, 0);
                        }
                        CTaskGameEff::createCasterEffect(getElementHitEffect(cat), static_cast<cf::CfObjectMove*>(attacker));
                        cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, statusSound(cat), 0, 0, 0.6f);
                    }
                }
            }

            if (target->isDead()) {
                CCharVoiceMan::enqueueQuickKillVoice(attacker, target);
                CCharVoiceMan::enqueueDeathVoice(target);
            } else {
                bool isHeavy = true, isStrong = true;
                if (!(localMove.mFlags[0].flags & cf::CActorMove::RESULT_CRITICAL)) {
                    if (!hasStatus(target, cf::ACTOR_STATE_KNOCK_BACK)) isStrong = false;
                }
                if (!isStrong) {
                    if (!hasStatus(target, cf::ACTOR_STATE_BLOWN_AWAY)) isHeavy = false;
                }
                CCharVoiceMan::enqueueHitVoice(target, attacker, isHeavy ? 1 : 0);
            }

            playHitSound(attacker, target);

            bool keepsCasting = false;
            if (target->isKind(cf::CfObject::KIND_ENE) && target->mDataIndex != 0 &&
                (u32)target->mDataIndex >= 0x9C5 && 0x9C7 >= target->mDataIndex &&
                    hasStatus(target, cf::ACTOR_STATE_ANY_CAST)) {
                keepsCasting = true;
            }

            if (!counters && !hasStatus(target, cf::ACTOR_STATE_FALL_DOWN) &&
                !hasStatus(target, cf::ACTOR_STATE_GET_UP) &&
                !hasStatus(target, cf::ACTOR_STATE_KNOCK_BACK) && !hasStatus(target, cf::ACTOR_STATE_BLOWN_AWAY) &&
                    !hasStatus(target, 0x1B) && !keepsCasting) {
                if (localMove.mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) {
                    if (!hasStatus(target, cf::ACTOR_STATE_ARTS) && !hasStatus(target, cf::ACTOR_STATE_TALENT_ARTS)) {
                        attacker->startAct(cf::ACTION_REPELLED, 0, -1, 1);
                        if (!mChain.isMember(target)) {
                            target->startAct(cf::ACTION_GUARD, 0, -1, 1);
                        }
                    }
                } else if (localMove.mFlags[0].flags & 0x60) {
                    if (!hasStatus(target, cf::ACTOR_STATE_ARTS) && !hasStatus(target, cf::ACTOR_STATE_TALENT_ARTS)) {
                        attacker->startAct(cf::ACTION_REPELLED, 0, -1, 1);
                        if (localMove.mFlags[0].flags & cf::CActorMove::RESULT_ARMOUR) {
                            CTaskGameEff::createCasterEffect(0xB0, static_cast<cf::CfObjectMove*>(target));
                        }
                    }
                } else if (!hasStatus(target, cf::ACTOR_STATE_TURNS) && !hasStatus(target, cf::ACTOR_STATE_BATTLE_START) &&
                           !hasStatus(target, cf::ACTOR_STATE_BATTLE_END) && !hasStatus(target, cf::ACTOR_STATE_JUMP)) {
                    if (localMove.mFlags[0].flags & cf::CActorMove::RESULT_KNOCK_BACK) {
                        if (!hasStatus(target, cf::ACTOR_STATE_ARTS) && !hasStatus(target, cf::ACTOR_STATE_TALENT_ARTS)) {
                            faceAttacker(target, attacker);
                            ml::CVec3 d = *target->getPosVector() - *attacker->getPosVector();
                            if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mKnockBackRotY = attacker->getRotY();
                            } else {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mKnockBackRotY = nw4r::math::Atan2Rad(d.x, d.z);
                            }
                            if (!mChain.isRunning()) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mKnockBackSpeed = sub->getKnockBackSpeed();
                            } else {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mKnockBackSpeed = 0.0f;
                            }
                            target->startAct(cf::ACTION_KNOCK_BACK, 0, -1, 1);
                        }
                    } else if (localMove.mFlags[0].flags & cf::CActorMove::RESULT_BLOW) {
                        if (target->isKind(cf::CfObject::KIND_PC)) {
                            faceAttacker(target, attacker);
                            ml::CVec3 d = *target->getPosVector() - *attacker->getPosVector();
                            if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mBlowRotY = attacker->getRotY();
                            } else {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mBlowRotY = nw4r::math::Atan2Rad(d.x, d.z);
                            }
                            if (!mChain.isRunning()) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->setLaunchSpeed(sub->getBlowSpeed(),
                                    sub->getBlowSpeedUp());
                            } else {
                                target->mTarget[0]->setLaunchSpeed(0.0f, ml::math::min(sub->getBlowSpeedUp(), 1.0f));
                            }
                            if (sub->getBlowFaintTime()) {
                                cf::CBattleStateEntry ev;
                                std::memset(&ev, 0, sizeof(ev));
                                ev.mGiverId = attacker->mObjectId;
                                ev.mSourceArts = sub;
                                ev.mId = cf::BATTLE_STATUS_FAINT;
                                ev.mGroup = cf::BATTLE_STATUS_FAINT;
                                if (workOutEvent(attacker, target, &ev, &localMove) != 0) {
                                    target->setFaintTime(sub->getBlowFaintTime());
                                    target->addFaintGauge(1);
                                }
                            }
                            target->startAct(cf::ACTION_BLOWN_AWAY, 0, -1, 1);
                        }
                    } else if (!hasStatus(target, cf::ACTOR_STATE_ANY_HURT) &&
                        !hasStatus(target, cf::ACTOR_STATE_REVIVE) &&
                               !hasStatus(target, cf::ACTOR_STATE_ANY_ACTION) && appliedDamage > 0) {
                        target->startAct(cf::ACTION_HURT, 0, -1, 1);
                    }
                }
            }

            if (target->isDead()) {
                onActorDefeated(target, attacker, &localMove);
                unregisterBattleActor(target);
            }
        }
    } else {
        // The move was evaded or blocked.
        if (move->testFlag(cf::CActorMove::RESULT_EVADED) || move->testFlag(cf::CActorMove::RESULT_BLOCKED)) {
            localMove = *move;
            s32 attackerKind = getAttackerKind(attacker);

            CMenuBattleDamage::setCritical(0);
            CMenuBattleDamage::setShowEfctPic(0);
            if (move->testFlag(cf::CActorMove::RESULT_BLOCKED)) {
                CMenuBattleDamage::setDamageType(cf::DAMAGE_TYPE_ONLY_RESISTED);
            } else {
                CMenuBattleDamage::setDamageType(cf::DAMAGE_TYPE_MISS);
            }
            CMenuBattleDamage::setDamageDir(attackerKind);
            CMenuBattleDamage::showNumber(target->mObjectId, 0);

            {
                s32 v = 0;
                if (attacker->getSkillTable()) attacker->getSkillTable()->GetSum(cf::SKILL_MISS_TENSION, &v);
                cf::CBattleManager::spInstance->applyTensionEvent(attacker, nullptr, cf::CBattleManager::TENSION_EVENT_MISSED, v);
            }
            mSuddenCommu.onEvade(attacker, target);

            u32 attackerId = attacker->mObjectId;
            bool canCounter = true;
            if (attackerId != target->getTargetId()) {
                canCounter = false;
            }
            if (hasStatus(target, cf::ACTOR_STATE_ANY_ACTION) ||
                target->isStatusActive(cf::BATTLE_STATUS_ACT_FAIL) ||
                target->isStatusActive(cf::BATTLE_STATUS_SWAY) ||
                target->isStatusActive(cf::BATTLE_STATUS_SLEEP) ||
                target->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
                target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                canCounter = false;
            }
            if (canCounter && (localMove.mFlags[1].flags & cf::CActorMove::MOVE_ATTACK)) {
                if (target->isCounterRoll(localMove.mRolls[cf::CActorMove::ROLL_COUNTER])) {
                    installSlot(target, attacker, cf::CAIActionEntry::AI_ACTION_COUNTER);
                }
            }

            if (!hasStatus(target, cf::ACTOR_STATE_ANY_ACTION) && !hasStatus(target, cf::ACTOR_STATE_FALL_DOWN) &&
                !hasStatus(target, cf::ACTOR_STATE_GET_UP) && !hasStatus(target, cf::ACTOR_STATE_KNOCK_BACK) &&
                !hasStatus(target, cf::ACTOR_STATE_BLOWN_AWAY) && !hasStatus(target, 0x1B)) {
                if (!mChain.isMember(target)) {
                    s32 variant = 0;
                    if (localMove.mFlags[1].flags & cf::CActorMove::MOVE_ATTACK) {
                        variant = sub->mIdx;
                        if (variant >= 3) variant -= 3;
                    } else if (localMove.mFlags[1].flags & cf::CActorMove::MOVE_ARTS) {
                        if (rand() & 1) variant = 1;
                    }
                    static_cast<CActInput*>(target->getController())->mDodgeVariant = variant;
                    if (!hasStatus(target, cf::ACTOR_STATE_OUT_OF_BATTLE)) {
                        target->startAct(cf::ACTION_DODGE, 0, -1, 1);
                    }
                }
            }

            if (target->isStatusActive(cf::BATTLE_STATUS_DUEL_DOUBLE_ATTACK)) {
                target->addTp(5.0f);
            }

            if (attacker->getSkillTable() != nullptr) {
                s32 value, chance;
                f32 rate;
                if (attacker->getSkillTable()->QuerySumMaxFloat(cf::SKILL_ATTACK_SPEED_UP_ON_MISS, &value, &chance, &rate) &&
                    (s32)localMove.mRolls[cf::CActorMove::ROLL_MISS_SKILL] < chance) {
                    cf::CBattleStateEntry ev;
                    std::memset(&ev, 0, sizeof(ev));
                    ev.mId = cf::BATTLE_STATUS_ATTACK_SPEED_UP;
                    ev.mValue = value;
                    ev.mTimeLeft = rate;
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceKey = cf::SKILL_ATTACK_SPEED_UP_ON_MISS;
                    ev.mSource = cf::CBattleStateEntry::SOURCE_SELF_EVENT;
                    ev.mFlags |= cf::CBattleStateEntry::FLAG_SILENT | cf::CBattleStateEntry::FLAG_SELF_EVENT;
                    cf::CBattleManager::spInstance->applyBattleEvent(nullptr, attacker, &ev, nullptr);
                    CMenuBattleDamage::showLabel(attacker->mObjectId, cf::SKILL_ATTACK_SPEED_UP_ON_MISS,
                                                 CMenuBattleDamage::LABEL_BUFF | CMenuBattleDamage::LABEL_SKILL);
                }
            }

            countMissedAttack(attacker);
            CCharVoiceMan::countPlayerMiss(attacker);
        } else {
            if (move->testFlag1(cf::CActorMove::MOVE_TALENT_ARTS)) {
                localMove = *move;
            }
        }
    }

    if (localMove.mFlags[0].flags & cf::CActorMove::RESULT_HIT) {
        if ((localMove.mFlags[1].flags & cf::CActorMove::MOVE_ATTACK) &&
            !(localMove.mFlags[1].flags & cf::CActorMove::MOVE_DOUBLE_ATTACK) &&
            !(localMove.mFlags[1].flags & cf::CActorMove::MOVE_COUNTER)) {
            if (!target->isStatusActive(cf::BATTLE_STATUS_ACT_FAIL)) {
                if (attacker->isDoubleAttackRoll(localMove.mRolls[cf::CActorMove::ROLL_DOUBLE_ATTACK])) {
                    installSlot(attacker, target, cf::CAIActionEntry::AI_ACTION_DOUBLE_ATTACK);
                }
            }
        }
    }

    f32 hateRate = getHateRate(attacker, &localMove);
    f32 rateMul = 1.0f;
    if (target->getSkillTable() != nullptr) {
        s32 percent;
        if (target->getSkillTable()->GetSum(cf::SKILL_HIT_HATE_LOSS_UP, &percent)) {
            rateMul = rateMul + (f32)percent / 100.0f;
        }
    }
    if (target->isStatusActive(cf::BATTLE_STATUS_HATE_STANCE)) rateMul = 0.0f;
    if (hateRate < 0.0f) hateRate = 0.0f;
    if (rateMul < 0.0f) rateMul = 0.0f;

    s32 hateBase = (s32)localMove.mDamage;
    if (localMove.mFlags[0].flags & cf::CActorMove::RESULT_BARRIER) {
        if (localMove.mDamage < 0.0f) hateBase = (s32)localMove.mFullDamage;
        else hateBase = (s32)(localMove.mFullDamage - localMove.mDamage);
    }

    target->addHate(attacker, hateRate * (0.5f * hateBase), 0.0f, 0.0f);
    if (!(localMove.mFlags[0].flags & cf::CActorMove::RESULT_BARRIER) || !(localMove.mDamage < 0.0f)) {
        attacker->addHate(target, rateMul * (-hateBase * hateRate), 0.0f, 0.0f);
    }

    if (target->getTargetId() == 0) {
        target->setTargetId(attacker->mObjectId);
    }

    if (hasStatus(target, cf::ACTOR_STATE_NOT_HIT_YET)) {
        target->mObjectState->clearObjState(cf::ACTOR_STATE_NOT_HIT_YET);
    }
}

void cf::CBattleManager::carryOutEffect(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (target == nullptr) return;

    if (move->mFlags[0].flags & cf::CActorMove::RESULT_REFLECTED) {
        target = actor;
    } else {
        target = getObjectActor(findObjectById(move->mTargetId));
    }

    if (target->isDead()) return;
    if (target->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD)) return;

    workOutEvents(actor, target, move);
    cf::CAttackParam* sub = move->mArts;

    if (move->mFlags[1].flags & cf::CActorMove::MOVE_SPREAD) {
        if (!isBattleActor(target) && target->isSameSide(actor)) {
            return;
        }
    }

    // Counter damage and spikes.
    if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_EFFECT && move->getRoundedDamage() > 0) {
        if (target->isStatusActive(cf::BATTLE_STATUS_COUNTER_DAMAGE)) {
            target->findStatusEntry(cf::BATTLE_STATUS_COUNTER_DAMAGE);
            if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) {
                if (move->mArts == nullptr) return;

                s32 rem = (s32)move->mRolls[cf::CActorMove::ROLL_STATUS] % 100;
                f32 rate = 1.0f;
                s32 th[3] = { move->mArts->getArtsLevel() / 2 + 3, move->mArts->getArtsLevel() + 10, 100 };
                f32 rates[3] = { 8.0f, 4.0f, 2.0f };
                for (int i = 0; i < 3; i++) {
                    if ((rem -= th[i]) < 0) {
                        rate = rates[i];
                        break;
                    }
                }

                if (target->getSkillTable() != nullptr) {
                    s32 v;
                    if (target->getSkillTable()->GetSum(cf::SKILL_SPIKE_UP, &v)) {
                        rate *= 1.0f + (f32)v / 100.0f;
                    }
                }

                int dmgFlags = damageFlags(move);
                f32 dmg = move->getRoundedDamage();
                s32 power = (s32)(dmg + (dmg > 0.0f ? 0.5 : -0.5));
                actor->applyDamage((f32)-(s32)(power * rate + (power * rate > 0.0f ? 0.5 : -0.5)), cf::DAMAGE_TYPE_SPIKE, 0, dmgFlags);
                CCharVoiceMan::enqueueDamageVoice(actor, target, (s32)(rate * (f32)-move->getRoundedDamage()));
                CCharVoiceMan::clearPlayerMisses(target);
                awardHit(target, (s32)(rate * (f32)move->getRoundedDamage()), move);
                actor->addTpForDamage(move);
            }
        }

        if (!target->isStatusActive(cf::BATTLE_STATUS_DOWN) ||
            ((target->mActorFlags & cf::CActorParam::ACTOR_FLAG_SPIKES) && hasStatus(target, cf::ACTOR_STATE_DOWN))) {
            if (!target->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL) && !(move->mFlags[0].flags & cf::CActorMove::RESULT_REFLECTED)) {
                for (int id = 0x40; id < 0x68; id++) {
                    cf::CBattleStateEntry* st = target->getEntryByIndex(id);
                    int cat = 0;
                    switch (st->mId) {
                    case cf::BATTLE_STATUS_SPIKE_A: case cf::BATTLE_STATUS_SPIKE_AURA_A:
                        cat = getBuffElement(cf::BATTLE_STATUS_SPIKE_A);
                        break;
                    case cf::BATTLE_STATUS_SPIKE_B: case cf::BATTLE_STATUS_SPIKE_AURA_B:
                        cat = getBuffElement(cf::BATTLE_STATUS_SPIKE_B);
                        break;
                    case cf::BATTLE_STATUS_SPIKE_C: case cf::BATTLE_STATUS_SPIKE_AURA_C:
                        cat = getBuffElement(cf::BATTLE_STATUS_SPIKE_C);
                        break;
                    case cf::BATTLE_STATUS_SPIKE_D: case cf::BATTLE_STATUS_SPIKE_AURA_D:
                        cat = getBuffElement(cf::BATTLE_STATUS_SPIKE_D);
                        break;
                    case cf::BATTLE_STATUS_SPIKE_STATUS: case cf::BATTLE_STATUS_SPIKE_AURA_STATUS:
                        if (!mChain.isRunning()) {
                            if (st->mValue2 == 0 ||
                                PSVECMag(ml::CVec3::difference(*actor->getPosVector(), *target->getPosVector())) <= (f32)st->mValue2) {
                                cf::CBattleStateEntry ev;
                                std::memset(&ev, 0, sizeof(ev));
                                ev.mGiverId = actor->mObjectId;
                                ev.mSourceKey = 0;
                                ev.mId = st->mValue3;
                                ev.mValue = st->mMaxValue;
                                ev.mTimeLeft = 10.0f;
                                ev.mInterval = 0.0f;
                                ev.mFlags |= cf::CBattleStateEntry::FLAG_FROM_SPIKE;
                                applyBattleEvent(target, actor, &ev, move);
                                CTaskGameEff::createCasterEffect(0x42, static_cast<cf::CfObjectMove*>(actor));
                                cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, 0x1B6, 0, 0, 0.6f);
                            }
                        }
                        break;
                    }

                    if (cat != 0 && st->mValue2 != 0 &&
                        PSVECMag(ml::CVec3::difference(*actor->getPosVector(), *target->getPosVector())) > (f32)st->mValue2) {
                        cat = 0;
                    }
                    if (cat == 0) continue;

                    cf::CActorStats* bs = actor->getCurrentStats();
                    s32 val = st->mValue;
                    // Not used below.
                    f32 baseVal = val;
                    f32 rate = 1.0f;
                    s32 v;
                    if (target->getSkillTable() != nullptr &&
                        (target->findStatusEntry(cf::BATTLE_STATUS_SPIKE_B) != nullptr ||
                            target->findStatusEntry(cf::BATTLE_STATUS_SPIKE_AURA_B) != nullptr)) {
                        if (target->getSkillTable()->GetSum(cf::SKILL_SPIKE_UP, &v)) {
                            val = (s32)((f32)val * (1.0f + (f32)v / 100.0f));
                        }
                    }
                    if (actor->isStatusActive(cf::BATTLE_STATUS_SPIKE_CUT)) {
                        rate -= 0.01f * (f32)actor->findStatusEntry(cf::BATTLE_STATUS_SPIKE_CUT)->mValue;
                    }
                    if (actor->getSkillTable() != nullptr) {
                        if (actor->getSkillTable()->GetSum(cf::SKILL_SPIKE_DAMAGE_CUT, &v)) {
                            rate -= 0.01f * (f32)v;
                        }
                    }
                    val = (s32)((f32)val * rate);
                    if (val < 1) val = 0;
                    if (actor->isStatusActive(cf::BATTLE_STATUS_NO_DAMAGE)) val = 0;

                    if (resistCheck(bs, 2, cat, 200)) {
                        val -= val * 2;
                    } else if (resistCheck(bs, 0, cat, 100)) {
                        val *= 0.5f;
                    }

                    if (val != 0) {
                        actor->applyDamage((f32)-val, cf::DAMAGE_TYPE_SPIKE, 0, 0);
                    }
                    CTaskGameEff::createCasterEffect(getElementHitEffect(cat), static_cast<cf::CfObjectMove*>(actor));
                    cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, statusSound(cat), 0, 0, 0.6f);
                }
            }
        }
    }

    if (!move->testFlag(cf::CActorMove::RESULT_BLOCKED) && target->isStatusActive(cf::BATTLE_STATUS_REFLECT) &&
        !target->isSameSide(actor)) {
        target->findStatusEntry(cf::BATTLE_STATUS_REFLECT);
        if ((move->mFlags[1].flags & cf::CActorMove::MOVE_ATTACK) ||
            ((move->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) && !(move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS))) {
            target = actor;
            move->mFlags[0].flags |= cf::CActorMove::RESULT_REFLECTED | cf::CActorMove::RESULT_SET;
        }
    }

    s32 hit = 0;
    f32 extraTime = 0.0f;
    if (!move->testFlag(cf::CActorMove::RESULT_BLOCKED) || (sub->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF)) {
        u8 kind = sub->mSpCond;
        switch (kind) {
        case cf::CAttackParam::ARTS_COND_TARGET_ARMOURED:
            if (actor->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) {
                if ((int)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED || (int)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED) hit = 1;
            } else {
                if ((int)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED) hit = 1;
            }
            break;
        case cf::CAttackParam::ARTS_COND_TARGET_FAMILY_3:
            if ((int)target->getFamily() == 3) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_FRONT:
            if (move->mFlags[0].flags & cf::CActorMove::RESULT_FRONT) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_SIDE:
            if (move->mFlags[0].flags & cf::CActorMove::RESULT_SIDE) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_BACK:
            if (move->mFlags[0].flags & cf::CActorMove::RESULT_BACK) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_COMBO:
            if (actor->isStatusActive(cf::BATTLE_STATUS_COMBO)) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_TARGET_DOWN:
            if (target->isStatusActive(cf::BATTLE_STATUS_DOWN)) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_TARGET_FAINT:
            if (target->isStatusActive(cf::BATTLE_STATUS_FAINT)) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_TARGET_AIMS_AT_USER:
        {
            u32 selfId = actor->mObjectId;
            u32 id = target->getTargetId();
            if (id == selfId) hit = 1;
            break;
        }
        case cf::CAttackParam::ARTS_COND_KILLS:
            if (move->mDamage >= target->getHp()) {
                hit = 1;
                actor->stopEffect(0x2B);
            }
            break;
        case cf::CAttackParam::ARTS_COND_NONE:
            if (sub->mSpProc != cf::CAttackParam::ARTS_PROC_NONE) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_WEATHER_1: case cf::CAttackParam::ARTS_COND_WEATHER_2:
        case cf::CAttackParam::ARTS_COND_WEATHER_3: case cf::CAttackParam::ARTS_COND_WEATHER_4:
        case cf::CAttackParam::ARTS_COND_WEATHER_5: case cf::CAttackParam::ARTS_COND_WEATHER_6:
        case cf::CAttackParam::ARTS_COND_WEATHER_7: case cf::CAttackParam::ARTS_COND_WEATHER_8:
        case cf::CAttackParam::ARTS_COND_WEATHER_9: case cf::CAttackParam::ARTS_COND_WEATHER_10:
        case cf::CAttackParam::ARTS_COND_WEATHER_11: case cf::CAttackParam::ARTS_COND_WEATHER_12:
        case cf::CAttackParam::ARTS_COND_WEATHER_13:
        {
            u16 weather = getWeather();
            if (weather == kind - (cf::CAttackParam::ARTS_COND_WEATHER_1 - 1)) hit = 1;
            break;
        }
        case cf::CAttackParam::ARTS_COND_SIDE_ARMOURED:
            if ((move->mFlags[0].flags & cf::CActorMove::RESULT_SIDE) && (int)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_TARGET_LOW_HP:
            if (target->getHpRatio() < 0.15f) hit = 1;
            break;
        }

        if ((sub->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF) && isFirstTargetMove(move) == 0) hit = 0;
        if (hit && (u32)(sub->mSpCond - cf::CAttackParam::ARTS_COND_WEATHER_1) > 12 &&
            sub->mSpCond != cf::CAttackParam::ARTS_COND_NONE) {
            move->mFlags[0].flags |= cf::CActorMove::RESULT_CONDITION_MET | cf::CActorMove::RESULT_SET;
        }
        if (hit) {
            if (actor->isKind(cf::CfObject::KIND_PC) && sub->mSpCond != cf::CAttackParam::ARTS_COND_NONE) {
                mPartyGauge.addClamped(0x14);
            }
            if ((int)sub->mSpProc == cf::CAttackParam::ARTS_PROC_STATUS_TIME) {
                extraTime += (f32)sub->mSpVal1 / 10.0f;
            }
        }
    }

    // The art's second event.
    if ((!move->testFlag(cf::CActorMove::RESULT_BLOCKED) ||
        (sub->mFlags & cf::CAttackParam::ARTS_FLAG_STATUS_ON_SELF)) && sub->mStType != 0) {
        cf::CBattleStateEntry ev;
        std::memset(&ev, 0, sizeof(ev));
        ev.mGiverId = actor->mObjectId;
        ev.mSourceArts = sub;
        ev.mId = sub->mStType;
        ev.mValue = sub->getStatusValue();
        ev.mValue2 = sub->mStVal2;
        ev.mTimeLeft = extraTime + sub->getStatusTime();
        ev.mInterval = sub->mStInterval;
        switch (ev.mId) {
        case cf::BATTLE_STATUS_HEAL:
        case cf::BATTLE_STATUS_HEAL_BY_DEBUFFS:
            ev.mValue = (s32)-move->mDamage;
            CCharVoiceMan::enqueueHealVoice(target, actor, move);
            break;
        case cf::BATTLE_STATUS_PIERCE_ARMOUR:
            if (actor->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) ev.mId = cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR;
            break;
        }
        if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_STATUS_ON_SELF) {
            applyBattleEvent(actor, actor, &ev, move);
        } else {
            applyBattleEvent(actor, target, &ev, move);
        }
    }

    if (hit) {
        cf::CBattleStateEntry ev;
        std::memset(&ev, 0, sizeof(ev));
        switch (sub->mSpProc) {
        case cf::CAttackParam::ARTS_PROC_TP:
            actor->addTp((f32)sub->mSpVal1);
            break;
        case cf::CAttackParam::ARTS_PROC_DOWN:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceArts = sub;
            ev.mId = cf::BATTLE_STATUS_DOWN;
            ev.mValue = 0;
            ev.mTimeLeft = (f32)sub->mSpVal1;
            ev.mInterval = 0.0f;
            if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF) {
                applyBattleEvent(actor, actor, &ev, move);
            } else {
                applyBattleEvent(actor, target, &ev, move);
            }
            break;
        case cf::CAttackParam::ARTS_PROC_DOWN_OTHERS: {
            ev.mGiverId = actor->mObjectId;
            ev.mSourceArts = sub;
            ev.mId = cf::BATTLE_STATUS_DOWN;
            ev.mValue = CBattleStateEntry::DOWN_IGNORES_GUARD | CBattleStateEntry::DOWN_NEEDS_NO_BREAK;
            ev.mTimeLeft = 3.0f;
            ev.mInterval = 0.0f;
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* o = getObjectActor(holder.get()->getObjectAt(i));
                if (o != target) {
                    applyBattleEvent(actor, o, &ev, move);
                }
            }
            break;
        }
        case cf::CAttackParam::ARTS_PROC_DOWN_3_SECONDS:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceArts = sub;
            ev.mId = cf::BATTLE_STATUS_DOWN;
            ev.mValue = CBattleStateEntry::DOWN_IGNORES_GUARD | CBattleStateEntry::DOWN_NEEDS_NO_BREAK;
            ev.mTimeLeft = 3.0f;
            ev.mInterval = 0.0f;
            applyBattleEvent(actor, target, &ev, move);
            break;
        case cf::CAttackParam::ARTS_PROC_TENSION:
            actor->addTension(sub->mSpVal1);
            break;
        case cf::CAttackParam::ARTS_PROC_FAINT:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceArts = sub;
            ev.mId = cf::BATTLE_STATUS_FAINT;
            ev.mValue = 0;
            ev.mTimeLeft = (f32)sub->mSpVal1;
            ev.mInterval = 0.0f;
            if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF) {
                applyBattleEvent(actor, actor, &ev, move);
            } else {
                applyBattleEvent(actor, target, &ev, move);
            }
            break;
        case cf::CAttackParam::ARTS_PROC_LOSE_HP:
            if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF) {
                s16 amount = sub->mSpVal1;
                f32 rate = actor->getMaxHp() / 100.0f;
                actor->addHp(-(rate * amount));
            } else {
                s16 amount = sub->mSpVal1;
                f32 rate = actor->getMaxHp() / 100.0f;
                target->addHp(-(rate * amount));
            }
            break;
        case cf::CAttackParam::ARTS_PROC_INSTANT_DEATH:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceArts = sub;
            ev.mId = cf::BATTLE_STATUS_INSTANT_DEATH;
            ev.mValue = sub->mSpVal1;
            if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF) {
                applyBattleEvent(actor, actor, &ev, move);
            } else {
                applyBattleEvent(actor, target, &ev, move);
            }
            break;
        case cf::CAttackParam::ARTS_PROC_STATUS:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceArts = sub;
            ev.mId = (s32)sub->mSpVal1;
            ev.mValue = sub->mSpVal2;
            ev.mTimeLeft = sub->getStatusTime();
            ev.mInterval = sub->mStInterval;
            if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF) {
                applyBattleEvent(actor, actor, &ev, move);
            } else {
                applyBattleEvent(actor, target, &ev, move);
            }
            break;
        case cf::CAttackParam::ARTS_PROC_START_COMBO:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceArts = sub;
            ev.mId = cf::BATTLE_STATUS_COMBO;
            ev.mTimeLeft = 5.0f;
            applyBattleEvent(actor, actor, &ev, move);
            break;
        }
    }

    // Hit reaction animation.
    if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_EFFECT &&
        !hasStatus(target, cf::ACTOR_STATE_ARTS) && !hasStatus(target, cf::ACTOR_STATE_TALENT_ARTS) &&
        !hasStatus(target, cf::ACTOR_STATE_FALL_DOWN) && !hasStatus(target, cf::ACTOR_STATE_GET_UP) &&
        !hasStatus(target, cf::ACTOR_STATE_KNOCK_BACK) &&
        !hasStatus(target, cf::ACTOR_STATE_BLOWN_AWAY) && !hasStatus(target, 0x1B)) {
        if (move->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) {
            actor->startAct(cf::ACTION_REPELLED, 0, -1, 1);
            if (!mChain.isMember(target)) {
                target->startAct(cf::ACTION_GUARD, 0, -1, 1);
            }
        } else if (move->mFlags[0].flags & 0x60) {
            actor->startAct(cf::ACTION_REPELLED, 0, -1, 1);
            if (move->mFlags[0].flags & cf::CActorMove::RESULT_ARMOUR) {
                CTaskGameEff::createCasterEffect(0xB0, static_cast<cf::CfObjectMove*>(target));
            }
        } else if (!hasStatus(target, cf::ACTOR_STATE_TURNS) && !hasStatus(target, cf::ACTOR_STATE_BATTLE_START) &&
                   !hasStatus(target, cf::ACTOR_STATE_BATTLE_END)) {
            if (move->mFlags[0].flags & cf::CActorMove::RESULT_KNOCK_BACK) {
                faceAttacker(target, actor);
                ml::CVec3 d = *target->getPosVector() - *actor->getPosVector();
                if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mKnockBackRotY = actor->getRotY();
                } else {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mKnockBackRotY = nw4r::math::Atan2Rad(d.x, d.z);
                }
                if (!mChain.isRunning()) {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mKnockBackSpeed = sub->getKnockBackSpeed();
                } else {
                    target->mTarget[0]->mKnockBackSpeed = 0.0f;
                }
                target->startAct(cf::ACTION_KNOCK_BACK, 0, -1, 1);
            } else if (move->mFlags[0].flags & cf::CActorMove::RESULT_BLOW) {
                faceAttacker(target, actor);
                ml::CVec3 d = *target->getPosVector() - *actor->getPosVector();
                if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mBlowRotY = actor->getRotY();
                } else {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mBlowRotY = nw4r::math::Atan2Rad(d.x, d.z);
                }
                if (!mChain.isRunning()) {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->setLaunchSpeed(sub->getBlowSpeed(), sub->getBlowSpeedUp());
                } else {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->setLaunchSpeed(0.0f,
                        ml::math::min(sub->getBlowSpeedUp(), 1.0f));
                }
                if (sub->getBlowFaintTime()) {
                    target->setFaintTime(sub->getBlowFaintTime());
                    target->addFaintGauge(1);
                }
                target->startAct(cf::ACTION_BLOWN_AWAY, 0, -1, 1);
            } else if (!hasStatus(target, cf::ACTOR_STATE_ANY_HURT) && !hasStatus(target, cf::ACTOR_STATE_REVIVE)) {
                hasStatus(target, cf::ACTOR_STATE_ANY_ACTION);
            }
        }
    }

    if (!actor->isSameSide(target)) {
        target->addHate(actor, 1.0f, 0.0f, 0.0f);
    } else if (hasStatus(target, cf::ACTOR_STATE_NOT_HIT_YET)) {
        target->mObjectState->clearObjState(cf::ACTOR_STATE_NOT_HIT_YET);
    }
}

// Carries out an art of Melia: the first part of her talent art lets an element go, the rest is an ordinary hit.
void cf::CBattleManager::carryOutAura(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (target == nullptr) return;
    cf::CAttackParam* sub = move->mArts;
    if (!(actor->mKindFlags & cf::CfObject::KIND_PC)) return;
    if (actor->mDataIndex != cf::CHARA_MELIA) return;

    s32 isFirst = isFirstTargetMove(move);
    if ((move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) && actor->getMoveIndex() == 0 && isFirst != 0) {
        int boosted = actor->isStatusActive(cf::BATTLE_STATUS_FULL_TP);
        s32 element = CPcEffect07::start(target, -1, boosted, 0);
        switch (element) {
        case cf::ELEMENT_ELECTRIC:
            actor->playSound(0x67 + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case cf::ELEMENT_FIRE:
            actor->playSound(0x69 + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case cf::ELEMENT_ICE:
            actor->playSound(0x6B + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case cf::ELEMENT_WIND:
            actor->playSound(0x6D + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case cf::ELEMENT_EARTH:
            actor->playSound(0x6F + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case cf::ELEMENT_WATER:
            actor->playSound(0x71 + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        }

        if (actor->isStatusActive(cf::BATTLE_STATUS_LAST_ELEMENT)) {
            cf::CBattleStateEntry* entry = actor->findStatusEntry(cf::BATTLE_STATUS_LAST_ELEMENT);
            if (entry->mValue != element) actor->addTp(5.0f);
            entry->mValue = element;
            entry->mTimeLeft = 5.0f;
        } else {
            cf::CBattleStateEntry ev;
            std::memset(&ev, 0, sizeof(ev));
            ev.mGiverId = actor->mObjectId;
            ev.mSourceArts = sub;
            ev.mId = cf::BATTLE_STATUS_LAST_ELEMENT;
            ev.mValue = element;
            ev.mTimeLeft = 5.0f;
            applyBattleEvent(actor, actor, &ev, nullptr);
        }
        actor->addTp(10.0f);
        cf::CActorMove* src = actor->getMoveAt(0);
        cf::CActorMove* dst = actor->getMoveAt(1);
        *dst = *src;
    } else if (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) {
        if (actor->getMoveIndex() != 1) return;
        bool boosted = actor->isStatusActive(cf::BATTLE_STATUS_FULL_TP);
        if (sub == nullptr) return;
        if ((u32)(sub->mAtkType - cf::CAttackParam::ARTS_ATK_TYPE_AURA_PHYSICAL) <= 1) {
            carryOutBlow(actor, target, move);
        } else {
            carryOutEffect(actor, target, move);
        }
        if (boosted) {
            u32 tbl[5] = { 80, 60, 40, 25, 10 };
            s32 points = move->mRolls[cf::CActorMove::ROLL_TALENT_GAUGE];
            if (points < (s32)tbl[actor->getTensionLevel()]) {
                actor->setTp(0.0f);
            }
        }
    } else {
        carryOutEffect(actor, target, move);
    }
}

// Damage the whole art is going to deal: works every hit out in turn and adds it up, then
// puts the move back as it was.
void cf::CBattleManager::preCalcTotalDamage(cf::CfObjectActor* actor, f32* outDamage, u32* outCount) {

    cf::CAttackParam* arts = actor->getSelectedMove()->mArts;
    cf::CfObjectActor* target = getObjectActor(
        findObjectById(actor->getSelectedMove()->mTargetId));

    *outDamage = 0.0f;
    *outCount = 0;
    if (target == nullptr) return;
    if (arts == nullptr) return;

    // An art of several hits, or a single one.
    if ((s32)arts->mDmgType == 1) *outCount = arts->mDmgTime;
    else *outCount = 1;

    // Bring the actors' values up to date.
    target->updateStats(nullptr);
    for (s32 i = 0; i < 3; i++) {
        cf::CfObjectActor* p = getObjectActor(cf::CfGameManager::getPlayer(i));
        if (p != nullptr && p != target) p->updateStats(nullptr);
    }
    actor->updateStats(nullptr);
    target->updateStats(nullptr);
    actor->clearMoves();

    // Work on a copy of the selected move.
    *actor->getMove() = *actor->getSelectedMove();

    // Hit points before the first hit.
    actor->getMove()->mAttackerHp = actor->getHp();
    actor->getMove()->mTargetHp = target->getHp();

    actor->getMove()->mHitsLeft = 0;
    actor->getMove()->mAbsorbLeft = 0;

    s32 idx = 0;
    while (idx < (s32)*outCount) {
        cf::CActorMove* slot = actor->getMove();
        slot->mFlags[1].flags |= cf::CActorMove::MOVE_PRECALCULATING | cf::CActorMove::MOVE_SET;
        cf::CBattleManager::spInstance->workOutMove(actor, target, slot);
        slot->mFlags[1].flags = (slot->mFlags[1].flags & ~cf::CActorMove::MOVE_PRECALCULATING) | cf::CActorMove::MOVE_PRECALCULATED | cf::CActorMove::MOVE_SET;

        *outDamage += (f32)roundedMoveDamage(slot);

        actor->pushMove();
        idx++;
    }

    // Put the move back.
    actor->resetMoveIndex();
    actor->getMove()->mHitsLeft = 0;
    actor->getMove()->mAbsorbLeft = 0;

    cf::CActorMove* srcB = actor->getMove();
    cf::CActorMove* dstB = actor->getSelectedMove();
    *dstB = *srcB;

    if (*outDamage < 0.0f) *outDamage = 0.0f;
}

void cf::CBattleManager::previewBattleDamage(cf::CVisionSub* vision, cf::CfObjectActor* attacker, f32* outDamage, s32* outHits) {
    cf::CAttackParam* arts = attacker->getMove()->mArts;
    cf::CfObjectActor* target = getObjectActor(findObjectById(
        attacker->getMove()->mTargetId));

    *outDamage = 0.0f;
    *outHits = 0;
    std::memset(vision->mStatusIds, 0, sizeof(vision->mStatusIds));

    if (target == nullptr) return;
    if (arts == nullptr) return;

    // The value is already known.
    if (vision->mFlags & cf::CVisionSub::VISION_FATAL) {
        *outDamage = (f32)(s32)(intptr_t)vision->getVisionDamage();
        return;
    }

    // An art of several hits, or a single one.
    if ((s32)arts->mDmgType == 1) {
        *outHits = arts->mDmgTime;
    } else {
        *outHits = 1;
    }

    // Bring the actors' values up to date.
    target->updateStats(nullptr);
    for (s32 i = 0; i < 3; i++) {
        cf::CfObjectActor* player = getObjectActor(cf::CfGameManager::getPlayer(i));
        if (player != nullptr && player != target) {
            player->updateStats(nullptr);
        }
    }
    attacker->updateStats(nullptr);
    target->updateStats(nullptr);

    vision->mMove.mFlags[1].flags &= ~cf::CActorMove::MOVE_DEFEATED;

    // Hit points before the first hit.
    {
        f32 dmg = attacker->getHp();
        attacker->getMove()->mAttackerHp = dmg;
    }
    {
        f32 dmg = target->getHp();
        attacker->getMove()->mTargetHp = dmg;
    }
    attacker->getMove()->mHitsLeft = 0;
    attacker->getMove()->mAbsorbLeft = 0;

    // Clear the results of every hit.
    for (s32 i = 0; i < *outHits; i++) {
        cf::CActorMove* slot = attacker->getMoveAt(i);
        slot->mFlags[0].flags = 0;
        slot->mFlags[1].flags = (slot->mFlags[1].flags & 0xFFFF0000) | (slot->mFlags[1].flags & 0x00000FC0);
        clearDamage(slot);
    }

    // Work the hits out in turn.
    s32 idx = 0;
    while (idx < *outHits) {
        cf::CActorMove* slot = attacker->getMove();
        slot->mFlags[1].flags |= cf::CActorMove::MOVE_PRECALCULATING | cf::CActorMove::MOVE_SET;
        cf::CBattleManager::spInstance->workOutMove(attacker, target, slot);
        slot->mFlags[1].flags &= ~cf::CActorMove::MOVE_PRECALCULATING;

        if (attacker->getMoveIndex() == 0) {
            // The first hit gives the values to show, the others only add their flags.
            vision->mMove = *attacker->getMove();
        } else {
            u32 fl = attacker->getMove()->mFlags[0].flags;
            if (fl & cf::CActorMove::RESULT_SET) {
                vision->mMove.mFlags[0].flags |= fl;
            } else {
                vision->mMove.mFlags[1].flags |= fl;
            }
        }

        *(&vision->mMoves[attacker->getMoveIndex()]) =
            *slot;

        if (slot->mFlags[1].flags & cf::CActorMove::MOVE_DEFEATED) {
            vision->mStatusIds[0] = 0;
            vision->mMove.mFlags[1].flags |= cf::CActorMove::MOVE_DEFEATED | cf::CActorMove::MOVE_SET;
            vision->mStatusIds[1] = 0;
        }

        accumulateMoveDamage(*outDamage, slot);
        attacker->pushMove();

        if (slot->mAttackerHp < 0.0f) break;
        idx++;
    }

    // Put the move back.
    attacker->resetMoveIndex();
    cf::CActorMove* src = attacker->getMove();
    cf::CActorMove* dst = attacker->getSelectedMove();
    *dst = *src;

    if (*outDamage < 0.0f) *outDamage = 0.0f;
    if (*outHits > 1) vision->mMove.mDamage = *outDamage;
}

// The target has been defeated: ends its status, gives the party its experience and AP and
// gives the party the effects of skills that follow a victory.
void cf::CBattleManager::onActorDefeated(cf::CfObjectActor* target, cf::CfObjectActor* attacker, cf::CActorMove* move) {
    s32 value, chance;
    f32 time;
    cf::CBattleStateEntry ev;
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        target->clearTimedStatuses();
        return;
    }

    {
        cf::CObjectState* holder4 = target->mObjectState;
        u32 sid = *holder4->getObjState();
        if (testActorStatus(target, &sid, cf::ACTOR_STATE_DEFEAT_HANDLED)) return;
    }

    target->resetBattleValues();

    if (attacker != nullptr && (target->mKindFlags & cf::CfObject::KIND_ENE)) {
        if (mActors.find(target) == mActors.end()) {
            registerBattleActor(target);
        }
    }

    if (attacker == nullptr) {
        s32 subId = target->getTargetId();
        attacker = getObjectActor(findObjectById(subId));
    }

    if (attacker != nullptr &&
        (attacker->mKindFlags & cf::CfObject::KIND_PC) &&
        (target->mKindFlags & cf::CfObject::KIND_ENE)) {
        if (!(target->mActorFlags & cf::CActorParam::ACTOR_FLAG_NO_REWARDS)) {
            // Every character's arts.
            for (s32 i = 1; i <= 8; i++) {
                s32 flag = (move != nullptr)
                    ? (s32)((move->mFlags[0].flags & cf::CActorMove::RESULT_IN_CHAIN) != 0)
                    : 0;
                cf::CtrlObjectParamEntry* arts = CtrlObjectParamWork::getCharEntry(i);
                arts->giveRewards(
                    (target)->getExp(),
                    (target)->getAp(),
                    (target)->getLevel(), flag, 0, 0);
            }
        }

        {
            int cnt = mEnemyActors.size();
            if (cnt <= 1) {
                CCharVoiceMan::noteBattleWon();
                awardBattleStart();
                cf::CHelpManager::sInstance->dispatchScenarioHelp();
            } else if (attacker->mKindFlags & cf::CfObject::KIND_PC) {
                CfEnumListHolder holder;
                holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);

                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* obj = getObjectActor(holder.get()->getObjectAt(i));
                    if (obj == attacker) {
                        if ((obj)->getSkillTable() &&
                            (obj)->getSkillTable()->QuerySumMaxFloat(cf::SKILL_ATTACK_SPEED_UP_ON_WIN, &value, &chance, &time) &&
                            ml::math::mtRand(100) < chance) {
                            // One skill gives the whole party this effect.
                            std::memset(&ev, 0, sizeof(ev));
                            ev.mValue = value;
                            ev.mTimeLeft = time;
                            ev.mId = cf::BATTLE_STATUS_ATTACK_SPEED_UP;
                            for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                                cf::CfObjectActor* sub = getObjectActor(holder.get()->getObjectAt(j));
                                ev.mGiverId = sub->mObjectId;
                                ev.mSourceKey = cf::SKILL_ATTACK_SPEED_UP_ON_WIN;
                                ev.mSource = cf::CBattleStateEntry::SOURCE_SELF_EVENT;
                                ev.mFlags |= cf::CBattleStateEntry::FLAG_SILENT | cf::CBattleStateEntry::FLAG_SELF_EVENT;
                                cf::CBattleManager::spInstance->applyBattleEvent(nullptr, sub, &ev, nullptr);
                                CMenuBattleDamage::showLabel(sub->mObjectId, cf::SKILL_ATTACK_SPEED_UP_ON_WIN,
                                                             CMenuBattleDamage::LABEL_BUFF | CMenuBattleDamage::LABEL_SKILL);
                            }
                        }
                    }
                    if (obj != attacker) {
                        if (obj->getSkillTable() &&
                            obj->getSkillTable()->QuerySumFloat(cf::SKILL_ETH_UP_ON_ALLY_WIN, &value, &time)) {
                            // Another answers the victory of someone else.
                            std::memset(&ev, 0, sizeof(ev));
                            ev.mValue = value;
                            ev.mTimeLeft = time;
                            ev.mId = cf::BATTLE_STATUS_ETH_UP;
                            ev.mGiverId = obj->mObjectId;
                            ev.mSourceKey = cf::SKILL_ETH_UP_ON_ALLY_WIN;
                            ev.mSource = cf::CBattleStateEntry::SOURCE_SELF_EVENT;
                            ev.mFlags |= cf::CBattleStateEntry::FLAG_SILENT | cf::CBattleStateEntry::FLAG_SELF_EVENT;
                            cf::CBattleManager::spInstance->applyBattleEvent(nullptr, obj, &ev, nullptr);
                            CMenuBattleDamage::showLabel(obj->mObjectId, cf::SKILL_ETH_UP_ON_ALLY_WIN,
                                                         CMenuBattleDamage::LABEL_BUFF | CMenuBattleDamage::LABEL_SKILL);
                        }
                    }
                }
            }
        }
    } else {
        // A party member is down.
        if (target->mKindFlags & cf::CfObject::KIND_PC) {
            cf::CHelpManager::sInstance->updateBattleHelpState(target);
        }
    }

    CCharVoiceMan::enqueueDeathVoice(target);
    target->setActorStatus(cf::ACTOR_STATE_DEFEAT_HANDLED);
}

// Adds hate against the target (three kinds) to every living actor of the other side.
// With checkId only actors that aim at `id` get it.
void cf::CBattleManager::broadcastHate(cf::CfObjectActor* target, s32 fixed, s32 timed1, s32 timed2, s32 checkId, u32 id) {
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return;
    }

    if (target->isStatusActive(cf::BATTLE_STATUS_MIN_HATE)) {
        if (fixed != 0) fixed = 1;
        if (timed1 != 0) timed1 = 1;
        if (timed2 != 0) timed2 = 1;
    }

    if (target->mKindFlags & cf::CfObject::KIND_PC) {
        for (reslist<cf::CfObjectActor*>::iterator it = mEnemyActors.begin();
             it != mEnemyActors.end(); ++it) {
            cf::CfObjectActor* obj = *it;
            if (obj != target && !obj->isDead()) {
                if (checkId == 1) {
                    u32 targetId = obj->getTargetId();
                    if (targetId == id) {
                        obj->addHate(target, (f32)fixed, (f32)timed1, (f32)timed2);
                    }
                } else {
                    obj->addHate(target, (f32)fixed, (f32)timed1, (f32)timed2);
                }
            }
        }
    } else {
        for (reslist<cf::CfObjectActor*>::iterator it = mPartyActors.begin();
             it != mPartyActors.end(); ++it) {
            cf::CfObjectActor* obj = *it;
            if (obj != target && !obj->isDead()) {
                if (checkId == 1) {
                    u32 targetId = obj->getTargetId();
                    if (targetId == id) {
                        obj->addHate(target, (f32)fixed, (f32)timed1, (f32)timed2);
                    }
                } else {
                    obj->addHate(target, (f32)fixed, (f32)timed1, (f32)timed2);
                }
            }
        }
    }
}

// Makes the other side forget its hate against the target.
void cf::CBattleManager::clearHateOf(cf::CfObjectActor* target) {
    if (target == nullptr) return;

    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) return;

    if (target->mKindFlags & cf::CfObject::KIND_PC) {
        for (reslist<cf::CfObjectActor*>::iterator it = mEnemyActors.begin(); it != mEnemyActors.end(); ++it) {
            cf::CfObjectActor* actor = *it;
            if (actor != target) {
                actor->clearHate(target->mObjectId);
            }
        }
    } else {
        for (reslist<cf::CfObjectActor*>::iterator it = mPartyActors.begin(); it != mPartyActors.end(); ++it) {
            cf::CfObjectActor* actor = *it;
            if (actor != target) {
                actor->clearHate(target->mObjectId);
            }
        }
    }
}

// First actor in the battle, or null.
cf::CfObjectActor* cf::CBattleManager::getFirstActor() {
    if (mActors.empty()) return nullptr;
    return mActors.front();
}

// The actor in the battle after the one given, or null.
cf::CfObjectActor* cf::CBattleManager::getNextActor(CfObject* obj) {
    if (obj == nullptr) return nullptr;

    reslist<CfObjectActor*>::iterator it = mActors.begin();
    while (it != mActors.end() && *it != obj)
        ++it;
    if (it != mActors.end()) {
        ++it;
        if (it != mActors.end()) return *it;
    }
    return nullptr;
}

int cf::CBattleManager::tryEngageVision(cf::CfObjectActor* obj, cf::CActorMove* move) {
    return mVision.tryStart(obj, move);
}

int cf::CBattleManager::setupVision(cf::CfObjectActor* obj, cf::CfObjectActor* obj2) {
    if (cf::CBattleManager::spInstance != nullptr) {
        return mVision.start(obj, obj2);
    }
    return 0;
}

cf::CVisionSub* cf::CBattleManager::getActiveVision() {
    return cf::CBattleManager::spInstance ? mVision.getActiveSub() : nullptr;
}

void cf::CBattleManager::setTimeScale(float scale, float time, unsigned long targets) {
    mTimeScaleLeft = time;
    mTimeScaleTargets = targets;
    mTimeScale = scale;
    applyTimeScale(scale, targets);
}

void cf::CBattleManager::resetTimeScale() {
    mTimeScaleLeft = 0.0f;
    applyTimeScale(1.0f, mTimeScaleTargets);
}

void cf::CBattleManager::applyTimeScale(f32 value, int flags) {
    if (flags & TIME_SCALE_SCENE) {
        gmScene->setTimeScale(value);
    }

    CfEnumListHolder objects;
    {
        CfEnumListHolder effects;

        if (flags & TIME_SCALE_MAP_OBJECTS) {
            objects.get()->startEnumObjects(cf::CfObjEnumList::ENUM_MAP | cf::CfObjEnumList::ENUM_OBJ, 0);
            for (u32 i = 0; i < objects.get()->mObjList.mCount; i++) {
                cf::CfObject* o = objects.get()->getObjectAt(i);
                cf::CfObjectModel* c = dynamic_cast<cf::CfObjectModel*>(o);
                (c)->setActSpeed((float)value);
            }
        }

        if (flags & TIME_SCALE_ACTORS) {
            objects.get()->startEnumObjects((cf::CfObjEnumList::ENUM_ENE_NOT_LISTED | cf::CfObjEnumList::ENUM_NPC |
                    cf::CfObjEnumList::ENUM_ENE | cf::CfObjEnumList::ENUM_PC), cf::CfObjEnumList::ENUM_OPT_NOT_READY);
            effects.get()->startEnumObjects(cf::CfObjEnumList::ENUM_EFFECT, 0);
            for (u32 i = 0; i < objects.get()->mObjList.mCount; i++) {
                cf::CfObject* o = objects.get()->getObjectAt(i);
                cf::CfObjectModel* actorObj = dynamic_cast<cf::CfObjectModel*>(o);
                (actorObj)->setActSpeed((float)value);
                for (u32 j = 0; j < effects.get()->mObjList.mCount; j++) {
                    cf::CfObject* effectObj = effects.get()->getObjectAt(j);
                    cf::CfObjectEff* typeObj = dynamic_cast<cf::CfObjectEff*>(effectObj);
                    if (typeObj->mCaster == actorObj)
                        typeObj->setActSpeed((float)value);
                    cf::CfObjectActor* a = getObjectActor(findObjectById((s32)(uintptr_t)actorObj));
                    if (a != nullptr) {
                        u32 b = a->mPartnerId;
                        if (b != 0) {
                            cf::CfObjectMove* c = (getObjectActor(findObjectById((s32)(uintptr_t)b)));
                            if (typeObj->mCaster == c)
                                typeObj->setActSpeed((float)value);
                        }
                    }
                }
            }
        }

        if (flags & TIME_SCALE_EFFECT_TASK) {
            CTaskGameEff::getInstance()->mSpeed = value;
        }

        if (flags & TIME_SCALE_VISION_EFFECTS) {
            objects.get()->startEnumObjects(cf::CfObjEnumList::ENUM_EFFECT, 0);
            for (u32 i = 0; i < objects.get()->mObjList.mCount; i++) {
                cf::CfObject* o = objects.get()->getObjectAt(i);
                cf::CfObjectEff* typeObj = dynamic_cast<cf::CfObjectEff*>(o);
                int t = typeObj->mDataIndex;
                // These effects belong to the vision.
                switch (t) {
                case 0x3D: case 0x3E: case 0x3F: case 0x40: case 0x41:
                case 0x42: case 0x43: case 0x44: case 0x45: case 0x46:
                case 0x47: case 0x48: case 0x49: case 0x4A: case 0x4B:
                case 0x4C:
                case 0x51: case 0x52: case 0x53: case 0x54: case 0x55:
                case 0x56: case 0x57: case 0x58: case 0x59:
                case 0x65: case 0x66:
                case 0x79: case 0x7A: case 0x7B: case 0x7C: case 0x7D:
                    typeObj->setActSpeed((float)value);
                    break;
                default:
                    break;
                }
            }
        }

        if (flags & TIME_SCALE_OTHER_EFFECTS) {
            objects.get()->startEnumObjects(cf::CfObjEnumList::ENUM_EFFECT, 0);
            for (u32 i = 0; i < objects.get()->mObjList.mCount; i++) {
                cf::CfObject* o = objects.get()->getObjectAt(i);
                cf::CfObjectEff* typeObj = dynamic_cast<cf::CfObjectEff*>(o);
                int t = typeObj->mDataIndex;
                if ((u32)(t - 0xA1) <= 3 || (u32)(t - 0xC0) <= 2 || t == 0xB8)
                    typeObj->setActSpeed((float)value);
            }
        }

        if (flags & TIME_SCALE_VISION) {
            cf::CVisionSub* vision;
            if (cf::CBattleManager::spInstance != nullptr) {
                vision = mVision.getActiveSub();
            } else {
                vision = nullptr;
            }
            if (vision != nullptr) {
                cf::CfObjectActor* ownerA = getObjectActor(findObjectById(vision->mActorId));
                cf::CfObjectActor* ownerB = getObjectActor(findObjectById(vision->mTargetId));
                ownerA->setActSpeed((float)value);
                ownerB->setActSpeed((float)value);
                effects.get()->startEnumObjects(cf::CfObjEnumList::ENUM_EFFECT, 0);
                for (u32 i = 0; i < effects.get()->mObjList.mCount; i++) {
                    cf::CfObjectEff* typeObj = dynamic_cast<cf::CfObjectEff*>(effects.get()->getObjectAt(i));
                    // Effects that belong to one of the vision's two actors.
                    if (typeObj->mCaster == ownerA ||
                        typeObj->mCaster == ownerB)
                        typeObj->setActSpeed((float)value);
                    if (ownerA != nullptr) {
                        u32 b = ownerA->mPartnerId;
                        if (b != 0) {
                            cf::CfObjectMove* c = (getObjectActor(findObjectById((s32)(uintptr_t)b)));
                            if (typeObj->mCaster == c)
                                typeObj->setActSpeed((float)value);
                        }
                    }
                }
            }
        }
    }
}

void cf::CBattleManager::detachVisionEffect(cf::CfObjectEff* effect) {
    mVision.detachEffect(effect);
}

void cf::CBattleManager::applySelfEvent(cf::CfObjectActor* actor, cf::CBattleStateEntry* event, u32 id, u32 arg) {
    event->mGiverId = actor->mObjectId;
    event->mSourceKey = id;
    event->mSource = cf::CBattleStateEntry::SOURCE_SELF_EVENT;
    event->mFlags |= cf::CBattleStateEntry::FLAG_SILENT | cf::CBattleStateEntry::FLAG_SELF_EVENT;
    cf::CBattleManager::spInstance->applyBattleEvent(nullptr, actor, event, nullptr);
    if (id != 0) {
        CMenuBattleDamage::showLabel(actor->mObjectId, id, CMenuBattleDamage::LABEL_BUFF | CMenuBattleDamage::LABEL_SKILL);
    }
}

// name-guess: raises the value of a battle event by a percentage.
static inline void raiseEventValue(cf::CBattleStateEntry* evt, s32 percent) {
    evt->mValue = (s32)(((f32)evt->mValue / 100.0f) * (f32)percent + (f32)evt->mValue);
}

// Whether the actor can never be toppled.
static inline bool isDownImmune(cf::CfObjectActor* actor) { // name-guess
    bool immune = false;
    if (*actor->getDownGuard() & cf::CActorParam::GUARD_IMMUNE) immune = true;
    if (actor->isStatusActive(cf::BATTLE_STATUS_NO_DOWN)) immune = true;
    if (actor->isStatusActive(cf::BATTLE_STATUS_NO_REACTION)) immune = true;
    return immune;
}

// The same for the daze.
static inline bool isFaintImmune(cf::CfObjectActor* actor) { // name-guess
    bool immune = false;
    if (*actor->getFaintGuard() & cf::CActorParam::GUARD_IMMUNE) immune = true;
    if (actor->isStatusActive(cf::BATTLE_STATUS_NO_FAINT)) immune = true;
    if (actor->isStatusActive(cf::BATTLE_STATUS_NO_REACTION)) immune = true;
    return immune;
}

// name-guess: a status with a chance to ward a battle event off: the move's own roll decides,
// or a new one when there is no move.
static inline bool rollStatusGuard(cf::CfObjectActor* actor, u32 id, cf::CActorMove* move) {
    cf::CBattleStateEntry* entry = actor->findStatusEntry(id);
    s32 roll = move != nullptr ? move->mRolls[cf::CActorMove::ROLL_STATUS_GUARD] : ml::math::mtRand(100);
    return roll < entry->mValue;
}

// Checks whether a battle event of a move takes hold of the target, and works out the values that depend on both actors.
// Sets the resisted or immune flag of the move when it does not. The three ways out at the end stay gotos: retail has
// each of them once, but one copy for each plain return in front of them.
s32 cf::CBattleManager::workOutEvent(cf::CfObjectActor* giver, cf::CfObjectActor* target, cf::CBattleStateEntry* evt, cf::CActorMove* move) {
    cf::CActorStats* giverStats = giver->getCurrentStats();
    target->getCurrentStats();

    cf::CAttackParam* arts = evt->mSourceArts;
    if (arts == nullptr && move != nullptr) {
        arts = move->mArts;
    }
    if (move != nullptr) {
        evt->mMoveSerial = move->mSerial;
    }

    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VOICE_EVENT)) return 0;

    if (target->isDead()) return 0;
    if (move != nullptr && (move->mFlags[1].flags & cf::CActorMove::MOVE_DEFEATED)) return 0;

    if (target->hasAntiState((evt->mId))) goto immune;

    if (target->hasResiState((evt->mId))) {
        // Resistance: a fixed chance, for break (18) by the target's size.
        s32 threshold = 50;
        if (evt->mId == cf::BATTLE_STATUS_BREAK) {
            s32 type = target->mSize;
            if (type == 1) threshold = 20;
            if (type == 2) threshold -= 20;
            if (type == 3) threshold += 20;
            if (type == 4) threshold += 50;
            if (type == 5) threshold += 50;
            if (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES) threshold += 30;
            if (mChain.isRunning()) threshold = 0;
        }
        if (move != nullptr) {
            if ((s32)move->mRolls[cf::CActorMove::ROLL_STATUS] % 100 < threshold) goto resisted;
        } else {
            if (ml::math::mtRand(100) < threshold) return 0;
        }
    }

    // DEBUFF_GUARD works by chance.
    if (target->isStatusActive(cf::BATTLE_STATUS_DEBUFF_GUARD) != nullptr) {
        if (target != giver || evt->mId != cf::BATTLE_STATUS_TARGET_LOCK) {
            if (isDebuffExceptDown(evt->mId)) {
                cf::CBattleStateEntry* e = target->findStatusEntry(cf::BATTLE_STATUS_DEBUFF_GUARD);
                if (e != nullptr) {
                    s32 roll =
                        move != nullptr ? move->mRolls[cf::CActorMove::ROLL_STATUS_GUARD] : ml::math::mtRand(100);
                    if (roll < e->mValue) goto resisted;
                }
            }
        }
    }

    // ARTS_GUARD holds off talent arts up to its level.
    if (target->isStatusActive(cf::BATTLE_STATUS_ARTS_GUARD) != nullptr) {
        if (move != nullptr && (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) {
            if (isDebuffStatus(evt->mId)) {
                cf::CBattleStateEntry* e = target->findTopStatusEntry(cf::BATTLE_STATUS_ARTS_GUARD);
                if (e->mValue >= arts->getArtsLevel()) {
                    move->mFlags[0].flags |= cf::CActorMove::RESULT_ARTS_GUARDED | cf::CActorMove::RESULT_SET;
                    goto resisted;
                }
            }
        }
    }

    // Resistance against the kind of status.
    {
        int sel = getBuffElement(evt->mId);
        cf::CActorStats* bs = target->getCurrentStats();
        if (resistsElement(bs, TOLERANCE_IMMUNE, sel, 150)) goto immune;
        if (resistsElement(bs, TOLERANCE_HALVES, sel, 100)) {
            if (move != nullptr) {
                if ((s32)move->mRolls[cf::CActorMove::ROLL_TOLERANCE] % 100 < 50) goto resisted;
            } else {
                if (ml::math::mtRand(100) < 50) goto resisted;
            }
        }
    }

    // A skill guards against bad statuses by chance.
    if (target->getSkillTable() != nullptr) {
        s32 val;
        if (move != nullptr) {
            if (isDebuffStatus(evt->mId) &&
                target->getSkillTable()->GetSum(cf::SKILL_DEBUFF_GUARD, &val) &&
                (s32)move->mRolls[cf::CActorMove::ROLL_STATUS_GUARD] < val) goto resisted;
        } else {
            if (isDebuffStatus(evt->mId) &&
                target->getSkillTable()->GetSum(cf::SKILL_DEBUFF_GUARD, &val) &&
                ml::math::mtRand(100) < val) goto resisted;
        }
    }

    switch (evt->mId) {
    case cf::BATTLE_STATUS_TARGET_LOCK:
        if (target->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK_GUARD) != nullptr) {
            if (target != giver) {
                cf::CBattleStateEntry* e = target->findStatusEntry(cf::BATTLE_STATUS_TARGET_LOCK_GUARD);
                s32 roll = move != nullptr ? move->mRolls[cf::CActorMove::ROLL_STATUS_GUARD] : ml::math::mtRand(100);
                if (roll < e->mValue) goto resisted;
            }
        }
        break;

    case cf::BATTLE_STATUS_ATTACK_SPEED_DOWN:
        if (target->isStatusActive(cf::BATTLE_STATUS_ATTACK_SPEED_DOWN_GUARD) != nullptr &&
            rollStatusGuard(target, cf::BATTLE_STATUS_ATTACK_SPEED_DOWN_GUARD, move)) goto resisted;
        break;

    case cf::BATTLE_STATUS_MOVE_SPEED_DOWN:
        break;

    case cf::BATTLE_STATUS_SLEEP:
        if (target->isStatusActive(cf::BATTLE_STATUS_SLEEP_GUARD) != nullptr &&
            rollStatusGuard(target, cf::BATTLE_STATUS_SLEEP_GUARD, move)) goto resisted;
        break;

    case cf::BATTLE_STATUS_BIND:
        if (target->isStatusActive(cf::BATTLE_STATUS_BIND_GUARD) != nullptr &&
            rollStatusGuard(target, cf::BATTLE_STATUS_BIND_GUARD, move)) goto resisted;
        break;

    case cf::BATTLE_STATUS_ACT_FAIL:
        if (target->isStatusActive(cf::BATTLE_STATUS_ACT_FAIL_GUARD) != nullptr &&
            rollStatusGuard(target, cf::BATTLE_STATUS_ACT_FAIL_GUARD, move)) goto resisted;
        break;

    case 8:
        break;

    case 10:
        break;

    case cf::BATTLE_STATUS_NO_DEFENCE:
        if (target->isStatusActive(cf::BATTLE_STATUS_NO_DEFENCE_GUARD) != nullptr &&
            rollStatusGuard(target, cf::BATTLE_STATUS_NO_DEFENCE_GUARD, move)) goto resisted;
        break;

    case cf::BATTLE_STATUS_SWAY:
        if (target->isStatusActive(cf::BATTLE_STATUS_SWAY_GUARD) != nullptr &&
            rollStatusGuard(target, cf::BATTLE_STATUS_SWAY_GUARD, move)) goto resisted;
        break;

    case cf::BATTLE_STATUS_ARTS_SEAL:
        if (target->isStatusActive(cf::BATTLE_STATUS_ARTS_SEAL_GUARD) != nullptr &&
            rollStatusGuard(target, cf::BATTLE_STATUS_ARTS_SEAL_GUARD, move)) goto resisted;
        break;

    // Topple if the target can be toppled, otherwise BIND.
    case cf::BATTLE_STATUS_DOWN_OR_BIND: {
        if (((u32)giver & 3) != 0 || (u32)giver < 0x80000000u || (u32)giver >= 0x93800000u) break;
        if (((u32)target & 3) != 0 || (u32)target < 0x80000000u || (u32)target >= 0x93800000u) break;

        cf::CActorMove* giverMove = giver->getMove();
        u32 brk = 0;
        if (*target->getDownGuard() == 7) brk = 1;
        s32 d = target->getLevel() - giver->getLevel();
        if (d > 10) brk = 1;

        if (brk == 0 && !hasStatus(target, cf::ACTOR_STATE_OUT_OF_BATTLE) &&
            target->isStatusActive(cf::BATTLE_STATUS_NO_REACTION) == nullptr) {
            // Chance by the target's size and the art's level.
            f32 power = 0.0f;
            s32 type = target->mSize;
            if (type == 1) power = 75.0f;
            else if (type == 2) power = 50.0f;
            else if (type == 3) power = 25.0f;
            else if (type == 4) power = 15.0f;
            else if (type == 5) power = 10.0f;
            else if (type == 6) power = 0.0f;
            cf::CAttackParam* giverArts = giverMove->mArts;
            if (((u32)giverArts & 3) == 0 && (u32)giverArts >= 0x80000000u && (u32)giverArts < 0x93800000u) {
                power += 2.5f * (f32)giverArts->getArtsLevel();
            }
            s32 roll = IsValidPtr(move) ? move->mRolls[cf::CActorMove::ROLL_STATUS_GUARD] : ml::math::mtRand(100);
            if ((s32)power <= roll) brk = 1;
        } else {
            brk = 1;
        }

        cf::CBattleStateEntry buf = *evt;
        buf.mId = cf::BATTLE_STATUS_DOWN;
        buf.mTimeLeft = (f32)evt->mValue;
        buf.mValue = 3;

        if (brk) {
            buf.mId = cf::BATTLE_STATUS_BIND;
            if (!workOutEvent(giver, target, &buf, move)) goto resisted;
        } else {
            buf.mFlags |= cf::CBattleStateEntry::FLAG_SILENT;
            if (workOutEvent(giver, target, &buf, move) == 0) {
                buf.mFlags &= ~cf::CBattleStateEntry::FLAG_SILENT;
                buf.mId = cf::BATTLE_STATUS_BIND;
                if (!workOutEvent(giver, target, &buf, move)) goto resisted;
            }
        }
        break;
    }

    // Topple: needs a broken target.
    case cf::BATTLE_STATUS_DOWN: {
        if (hasStatus(target, cf::ACTOR_STATE_ARTS)) {
            if (target->getMove()->mFlags[1].flags & cf::CActorMove::MOVE_PRECALCULATED) goto fail;
        }
        if (target->mKindFlags & cf::CfObject::KIND_PC) {
            if (mEnemyActors.size() == 0) goto fail;
        }
        if (giver != nullptr) {
            cf::CActorMove* tgt = move != nullptr ? move : giver->getMove();
            if (tgt->mFlags[0].flags & cf::CActorMove::RESULT_EVADED) goto fail;
            if (tgt->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) goto fail;
            if (hasStatus(target, cf::ACTOR_STATE_OUT_OF_BATTLE)) goto fail;
            if (!(evt->mValue & cf::CBattleStateEntry::DOWN_CERTAIN)) {
                u32 r = 0;
                if (*target->getDownGuard() & cf::CActorParam::GUARD_IMMUNE) r = 1;
                if (target->isStatusActive(cf::BATTLE_STATUS_NO_DOWN) != nullptr) r = 1;
                if (target->isStatusActive(cf::BATTLE_STATUS_NO_REACTION) != nullptr) r = 1;
                if (r) goto immune;
            }
            u32 r = 0;
            if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_IGNORES_GUARD | cf::CBattleStateEntry::DOWN_CERTAIN))) {
                if (target->isStatusActive(cf::BATTLE_STATUS_DOWN_GUARD) != nullptr &&
                    rollStatusGuard(target, cf::BATTLE_STATUS_DOWN_GUARD, move)) r = 1;
                if (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_ONLY_CHAIN_DOWN) {
                    if (!(tgt->mFlags[0].flags & cf::CActorMove::RESULT_IN_CHAIN)) r = 1;
                }
            }
            if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_NEEDS_NO_BREAK | cf::CBattleStateEntry::DOWN_CERTAIN))) {
                if (target->isStatusActive(cf::BATTLE_STATUS_BREAK) == nullptr &&
                    target->isStatusActive(cf::BATTLE_STATUS_DOWN) == nullptr &&
                    (target->mKindFlags & cf::CfObject::KIND_ENE)) r = 1;
                if (r) goto resisted;
            }
        } else {
            if (hasStatus(target, cf::ACTOR_STATE_OUT_OF_BATTLE)) goto fail;
            if (!(evt->mValue & cf::CBattleStateEntry::DOWN_CERTAIN)) {
                u32 r = 0;
                if (*target->getDownGuard() & cf::CActorParam::GUARD_IMMUNE) r = 1;
                if (target->isStatusActive(cf::BATTLE_STATUS_NO_DOWN) != nullptr) r = 1;
                if (target->isStatusActive(cf::BATTLE_STATUS_NO_REACTION) != nullptr) r = 1;
                if (r) goto immune;
            }
            u32 r = 0;
            if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_IGNORES_GUARD | cf::CBattleStateEntry::DOWN_CERTAIN))) {
                if (target->isStatusActive(cf::BATTLE_STATUS_DOWN_GUARD) != nullptr &&
                    rollStatusGuard(target, cf::BATTLE_STATUS_DOWN_GUARD, move)) goto resisted;
            }
            if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_NEEDS_NO_BREAK | cf::CBattleStateEntry::DOWN_CERTAIN))) {
                if (target->isStatusActive(cf::BATTLE_STATUS_BREAK) == nullptr &&
                    target->isStatusActive(cf::BATTLE_STATUS_DOWN) == nullptr &&
                    (target->mKindFlags & cf::CfObject::KIND_ENE)) r = 1;
                if (r) goto resisted;
            }
        }
        evt->mSourceKey = 0;
        evt->mGiverId = 0;
        break;
    }

    // Daze: needs a toppled target.
    case cf::BATTLE_STATUS_FAINT: {
        if (hasStatus(target, cf::ACTOR_STATE_ARTS)) {
            if (target->getMove()->mFlags[1].flags & cf::CActorMove::MOVE_PRECALCULATED) goto fail;
        }
        if (target->mKindFlags & cf::CfObject::KIND_PC) {
            if (mEnemyActors.size() == 0) goto fail;
        }
        if (giver != nullptr) {
            cf::CActorMove* tgt = move != nullptr ? move : giver->getMove();
            if (tgt->mFlags[0].flags & cf::CActorMove::RESULT_EVADED) goto fail;
            if (tgt->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) goto fail;
            if (hasStatus(target, cf::ACTOR_STATE_OUT_OF_BATTLE)) goto fail;
            if (!(evt->mFlags & cf::CBattleStateEntry::FLAG_NO_FAINT_CHECKS)) {
                if (!(evt->mValue & cf::CBattleStateEntry::DOWN_CERTAIN)) {
                    u32 r = 0;
                    if (*target->getFaintGuard() & cf::CActorParam::GUARD_IMMUNE) r = 1;
                    if (target->isStatusActive(cf::BATTLE_STATUS_NO_FAINT) != nullptr) r = 1;
                    if (target->isStatusActive(cf::BATTLE_STATUS_NO_REACTION) != nullptr) r = 1;
                    if (r) goto resisted;
                }
                u32 r = 0;
                if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_IGNORES_GUARD |
                    cf::CBattleStateEntry::DOWN_CERTAIN))) {
                    if (target->isStatusActive(cf::BATTLE_STATUS_FAINT_GUARD) != nullptr &&
                        rollStatusGuard(target, cf::BATTLE_STATUS_FAINT_GUARD, move)) r = 1;
                    if (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_ONLY_CHAIN_DOWN) {
                        if (!(tgt->mFlags[0].flags & cf::CActorMove::RESULT_IN_CHAIN)) r = 1;
                    }
                }
                if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_NEEDS_NO_BREAK |
                    cf::CBattleStateEntry::DOWN_CERTAIN))) {
                    if (target->isStatusActive(cf::BATTLE_STATUS_DOWN) == nullptr && (target->mKindFlags & cf::CfObject::KIND_ENE)) r = 1;
                    if (r) goto resisted;
                }
                // Statuses of the giver that lengthen or shorten the daze.
                if (giver->isStatusActive(cf::BATTLE_STATUS_FAINT_LONGER) != nullptr) {
                    s32 v = giver->findStatusEntry(cf::BATTLE_STATUS_FAINT_LONGER)->mValue;
                    f32 ratio = (f32)v / 100.0f;
                    evt->mTimeLeft = evt->mTimeLeft * (1.0f + ratio);
                } else if (giver->isStatusActive(cf::BATTLE_STATUS_FAINT_SHORTER) != nullptr) {
                    s32 v = giver->findStatusEntry(cf::BATTLE_STATUS_FAINT_SHORTER)->mValue;
                    f32 ratio = (f32)v / 100.0f;
                    evt->mTimeLeft = evt->mTimeLeft / (1.0f + ratio);
                }
            }
        } else {
            if (hasStatus(target, cf::ACTOR_STATE_OUT_OF_BATTLE)) goto fail;
            if (target->isStatusActive(cf::BATTLE_STATUS_NO_REACTION) != nullptr) goto fail;
            if (!(evt->mFlags & cf::CBattleStateEntry::FLAG_NO_FAINT_CHECKS)) {
                if (!(evt->mValue & cf::CBattleStateEntry::DOWN_CERTAIN)) {
                    u32 r = 0;
                    if (*target->getFaintGuard() & cf::CActorParam::GUARD_IMMUNE) r = 1;
                    if (target->isStatusActive(cf::BATTLE_STATUS_NO_FAINT) != nullptr) r = 1;
                    if (target->isStatusActive(cf::BATTLE_STATUS_NO_REACTION) != nullptr) r = 1;
                    if (r) goto resisted;
                }
                u32 r = 0;
                if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_IGNORES_GUARD |
                    cf::CBattleStateEntry::DOWN_CERTAIN))) {
                    if (target->isStatusActive(cf::BATTLE_STATUS_FAINT_GUARD) != nullptr &&
                        rollStatusGuard(target, cf::BATTLE_STATUS_FAINT_GUARD, move)) r = 1;
                }
                if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_NEEDS_NO_BREAK |
                    cf::CBattleStateEntry::DOWN_CERTAIN))) {
                    if (target->isStatusActive(cf::BATTLE_STATUS_DOWN) == nullptr && (target->mKindFlags & cf::CfObject::KIND_ENE)) r = 1;
                    if (r) goto resisted;
                }
            }
        }
        evt->mSourceKey = 0;
        evt->mGiverId = 0;
        break;
    }

    case cf::BATTLE_STATUS_BREAK:
        break;

    case cf::BATTLE_STATUS_DOT_A:
        if (target->isStatusActive(cf::BATTLE_STATUS_DOT_A_CUT) != nullptr) {
            if (target->findStatusEntry(cf::BATTLE_STATUS_DOT_A_CUT)->mValue >= 100) goto resisted;
        }
        break;
    case cf::BATTLE_STATUS_DOT_B:
        if (target->isStatusActive(cf::BATTLE_STATUS_DOT_B_CUT) != nullptr) {
            if (target->findStatusEntry(cf::BATTLE_STATUS_DOT_B_CUT)->mValue >= 100) goto resisted;
        }
        break;
    case cf::BATTLE_STATUS_DOT_C:
        if (target->isStatusActive(cf::BATTLE_STATUS_DOT_C_CUT) != nullptr) {
            if (target->findStatusEntry(cf::BATTLE_STATUS_DOT_C_CUT)->mValue >= 100) goto resisted;
        }
        break;
    case cf::BATTLE_STATUS_DOT_D:
        if (target->isStatusActive(cf::BATTLE_STATUS_DOT_D_CUT) != nullptr) {
            if (target->findStatusEntry(cf::BATTLE_STATUS_DOT_D_CUT)->mValue >= 100) goto resisted;
        }
        break;

    case cf::BATTLE_STATUS_STR_DOWN:
        if (target->getSkillTable() != nullptr) {
            if (target->getSkillTable()->TestBit(cf::SKILL_STR_DOWN_GUARD)) goto resisted;
            if (target->getSkillTable()->TestBit(cf::SKILL_STAT_DOWN_GUARD)) goto resisted;
        }
        break;

    case cf::BATTLE_STATUS_ETH_DOWN:
        if (target->getSkillTable() != nullptr) {
            if (target->getSkillTable()->TestBit(cf::SKILL_ETH_DOWN_GUARD)) goto resisted;
            if (target->getSkillTable()->TestBit(cf::SKILL_STAT_DOWN_GUARD)) goto resisted;
        }
        break;

    case cf::BATTLE_STATUS_AGI_DOWN:
    case cf::BATTLE_STATUS_MAX_HP_DOWN:
        if (target->getSkillTable() != nullptr) {
            if (target->getSkillTable()->TestBit(cf::SKILL_STAT_DOWN_GUARD)) goto resisted;
        }
        break;

    case cf::BATTLE_STATUS_PHYS_RESIST_DOWN:
    case cf::BATTLE_STATUS_ETHER_RESIST_DOWN:
        if (target->getSkillTable() != nullptr) {
            if (target->getSkillTable()->TestBit(cf::SKILL_STAT_DOWN_GUARD)) goto resisted;
        }
        break;

    // Instant defeat by chance.
    case cf::BATTLE_STATUS_INSTANT_DEATH:
        if (target->isStatusActive(cf::BATTLE_STATUS_INSTANT_DEATH_GUARD) != nullptr &&
            rollStatusGuard(target, cf::BATTLE_STATUS_INSTANT_DEATH_GUARD, move)) goto resisted;
        if (move != nullptr) {
            if ((s32)move->mRolls[cf::CActorMove::ROLL_STATUS] % 100 >= evt->mValue) goto fail;
            // Both branches do the same.
            if (arts != nullptr && (int)arts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_EFFECT) {
                if (giver != target) {
                    if (move->mDamage < target->getMaxHp()) move->mDamage = target->getMaxHp();
                }
            } else {
                if (giver != target) {
                    if (move->mDamage < target->getMaxHp()) move->mDamage = target->getMaxHp();
                }
            }
        } else {
            if (ml::math::mtRand(100) >= evt->mValue) goto resisted;
        }
        if (move != nullptr) {
            move->mFlags[0].flags |= cf::CActorMove::RESULT_INSTANT_DEATH | cf::CActorMove::RESULT_SET;
            target->isStatusActive(cf::BATTLE_STATUS_SURVIVE);
            target->isStatusActive(cf::BATTLE_STATUS_SURVIVE_2);
        }
        break;

    // A random amount.
    case cf::BATTLE_STATUS_DRAIN_HP: {
        if (move == nullptr) break;
        s32 span = evt->mValue2 - evt->mValue + 1;
        s32 base = evt->mValue + ((s32)move->mRolls[cf::CActorMove::ROLL_STATUS] % span);
        move->mAddedDamage = (f32)base;
        base *= move->mDamageRate + getHealRate(giver, giver, move);
        move->mFullDamage = (f32)base;
        break;
    }

    // A share of the target's hit points.
    case cf::BATTLE_STATUS_DRAIN_HP_RATE: {
        if (move == nullptr) break;
        s32 base = arts->getStatusValue();
        base = (s32)(0.01f * ((f32)base * target->getMaxHp()));
        move->mAddedDamage = (f32)base;
        base *= move->mDamageRate + getHealRate(giver, giver, move);
        move->mFullDamage = (f32)base;
        break;
    }

    // Healing: negative damage that goes to the target at once.
    case cf::BATTLE_STATUS_HEAL:
    case cf::BATTLE_STATUS_HEAL_BY_DEBUFFS: {
        if (move == nullptr) break;
        s16 mult = giverStats->atkEth;
        f32 scaled = 0.01f * (f32)(s32)move->mRolls[cf::CActorMove::ROLL_HEAL];
        s32 minRate = arts->getRate(0);
        s32 maxRate = arts->getRate(1);
        f32 power = scaled * (f32)(maxRate - minRate);
        f64 rnd = power > 0.0f ? 0.5 : -0.5;
        f32 rounded = (f32)(s32)(power + rnd);
        s32 baseRate = arts->getRate(0);
        f32 pct = 0.01f * (rounded + (f32)baseRate);
        move->mDamage = (f32)mult * pct;
        f32 dmg = getHealRate(giver, target, move);
        f32 total = move->mDamageRate + dmg;
        if (giver->mKindFlags & cf::CfObject::KIND_PC) {
            if (giver->mDataIndex == cf::CHARA_SHARLA) {
                s16 bonus = arts->mTp;
                f32 gauge = giver->getTp();
                s32 v = (s32)(gauge + (f32)bonus);
                if (v < 0) v = 0;
                else if (v > 100) v = 100;
                total += (f32)(50 - v) / 200.0f;
            }
        }
        if (arts->mStType == cf::BATTLE_STATUS_HEAL_BY_DEBUFFS) {
            s32 count = 0;
            for (f32 x = 0.0f; x < 32.0f; x += 1.0f) {
                if (target->getDebuffEntry(x)->mId != 0) count++;
            }
            total += 0.1f * (f32)count;
        }
        if (giver->mKindFlags & cf::CfObject::KIND_PC) {
            s32 idx = giver->getTensionLevel();
            if ((s32)move->mRolls[cf::CActorMove::ROLL_CRITICAL] % 100 < sHealBonusChances[idx]) {
                total += 0.25f;
                move->mFlags[0].flags |= cf::CActorMove::RESULT_TENSION_BONUS | cf::CActorMove::RESULT_SET;
            }
        }
        move->mDamage *= total;
        move->mDamage *= -1.0f;
        break;
    }

    default:
        break;
    }

    // The vision shows the first two statuses its move will cause.
    {
        cf::CVisionSub* vobj = cf::CBattleManager::spInstance != nullptr ? mVision.getActiveSub() : nullptr;
        if (vobj != nullptr && giver != nullptr) {
            if (giver->mObjectId == vobj->mActorId &&
                target->mObjectId == vobj->mTargetId) {
                if (evt->mGroup == 0 || (evt->mFlags & cf::CBattleStateEntry::FLAG_GROUP_MAIN)) {
                    if (evt->mId != cf::BATTLE_STATUS_INSTANT_DEATH && isDebuffStatus(evt->mId)) {
                        if (vobj->mStatusIds[0] == 0) {
                            vobj->mStatusIds[0] = evt->mId;
                        } else {
                            vobj->mStatusIds[1] = evt->mId;
                        }
                    }
                }
            }
        }
    }
    return 1;

resisted:
    if (move != nullptr) move->mFlags[0].flags |= cf::CActorMove::RESULT_STATUS_RESISTED | cf::CActorMove::RESULT_SET;
    return 0;

immune:
    if (move != nullptr) move->mFlags[0].flags |= cf::CActorMove::RESULT_IMMUNE | cf::CActorMove::RESULT_SET;
    return 0;

fail:
    return 0;
}

void cf::CBattleManager::runBattleEvent(cf::CfObjectActor* actor, cf::CBattleStateEntry* event, cf::CActorMove* move) {
    applyBattleEvent(nullptr, actor, event, move);
}

s32 cf::CBattleManager::applyBattleEvent(cf::CfObjectActor* giver, cf::CfObjectActor* target, cf::CBattleStateEntry* evt, cf::CActorMove* move) {
    f32 power = 0.0f;
    cf::CAttackParam* arts = nullptr;
    u32 objId;
    u16 artsHate;

    if (move != nullptr) {
        arts = move->mArts;
    }

    if (move != nullptr) {
        evt->mMoveSerial = move->mSerial;
    }

    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VOICE_EVENT)) {
        return 0;
    }

    if (target->isDead()) {
        return 0;
    }

    if (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE) {
        return 0;
    }

    // While the game waits for a vision only the vision's own events count.
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        bool isIgnored = false;

        if (!mVision.isState(&cf::CVision::playAttack)) {
            if (!mVision.isState(&cf::CVision::showDamage)) {
                isIgnored = true;
            }
        }

        if (isIgnored) {
            return 0;
        }

        evt->mFlags |= cf::CBattleStateEntry::FLAG_VISION;
    }

    // A new held status replaces the old one.
    if (isHeldStatus(evt->mId)) {
        if (evt->mGiverId == 0 || target->mObjectId == evt->mGiverId) {
            u32 heldId = target->mHeldStatusId;
            if (heldId != 0) {
                target->clearStatusId(heldId);
            }
        }
    }

    // Hate for the attacker.
    if (arts != nullptr && move != nullptr && giver != nullptr) {
        power = getHateRate(giver, move);

        if (evt->mGroup == 0 || (evt->mFlags & cf::CBattleStateEntry::FLAG_GROUP_MAIN)) {
            if (isDebuffStatus(evt->mId)) {
                u16 artsHate = arts->mHate;
                s32 level = giver->getLevel();
                s32 product = artsHate * (level + 14);
                f32 fprod = (f32)product;
                target->addHate(giver, 0.0f, power * fprod, 0.0f);
            } else if (isHeldStatus(evt->mId)) {
                u16 artsHate = arts->mHate;
                s32 level = giver->getLevel();
                s32 product = artsHate * (level + 14);
                s32 damage = (s32)(power * (f32)product);
                broadcastHate(giver, 0, damage, 0, 1, target->mObjectId);
            } else if (isBuffStatus(evt->mId)) {
                if (evt->mGroup == 0) {
                    u16 artsHate = arts->mHate;
                    s32 level = giver->getLevel();
                    s32 product = artsHate * (level + 14);
                    s32 damage = (s32)(power * (f32)product);
                    broadcastHate(giver, 0, damage, 0, 1, target->mObjectId);
                }
            }
        }
    }

    // Immune.
    if (target->hasAntiState(evt->mId)) {
        return markImmune(target, evt, move);
    }

    // Resistance: a fixed chance, for break (18) by the target's size.
    if (target->hasResiState(evt->mId)) {
        bool resisted = false;
        s32 resistanceChance = 0x32;

        if (evt->mId == cf::BATTLE_STATUS_BREAK) {
            s32 size = target->mSize;
            if (size == 1) resistanceChance = 0x14;
            if (size == 2) resistanceChance -= 0x14;
            if (size == 3) resistanceChance += 0x14;
            if (size == 4) resistanceChance += 0x32;
            if (size == 5) resistanceChance += 0x32;

            if (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES) {
                resistanceChance += 0x1E;
            }

            if (mChain.isRunning()) resistanceChance = 0;
        }

        if (move != nullptr) {
            if ((s32)move->mRolls[cf::CActorMove::ROLL_STATUS] % 100 < resistanceChance) {
                resisted = true;
                move->mFlags[0].flags |= cf::CActorMove::RESULT_STATUS_RESISTED | cf::CActorMove::RESULT_SET;
            }
        } else {
            if (ml::math::mtRand(100) < resistanceChance) resisted = true;
        }

        if (resisted) {
            return markResisted(target, evt, move);
        }
    }

    // DEBUFF_GUARD works by chance.
    if (target->isStatusActive(cf::BATTLE_STATUS_DEBUFF_GUARD)) {
        if (!(target == giver && evt->mId == cf::BATTLE_STATUS_TARGET_LOCK)) {
            if (isDebuffExceptDown(evt->mId)) {
                cf::CBattleStateEntry* guardEntry = target->findStatusEntry(cf::BATTLE_STATUS_DEBUFF_GUARD);
                if (guardEntry != nullptr) {
                    s32 rollVal2;
                    if (move != nullptr) {
                        rollVal2 = move->mRolls[cf::CActorMove::ROLL_STATUS_GUARD];
                    } else {
                        rollVal2 = ml::math::mtRand(100);
                    }
                    s32 rate = guardEntry->mValue;
                    if (rollVal2 < rate) {
                        return markResisted(target, evt, move);
                    }
                }
            }
        }
    }

    // ARTS_GUARD holds off talent arts up to its level.
    if (target->isStatusActive(cf::BATTLE_STATUS_ARTS_GUARD) && move != nullptr && (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) &&
        isDebuffStatus(evt->mId)) {
        cf::CBattleStateEntry* artsGuard = target->findTopStatusEntry(cf::BATTLE_STATUS_ARTS_GUARD);
        if (artsGuard->mValue >= arts->getArtsLevel()) {
            move->mFlags[0].flags |= cf::CActorMove::RESULT_ARTS_GUARDED | cf::CActorMove::RESULT_SET;
            return markResisted(target, evt, move);
        }
    }

    // Resistance against the kind of status.
    int sel = getBuffElement(evt->mId);
    cf::CActorStats* bs = target->getCurrentStats();
    if (resistsElement(bs, TOLERANCE_IMMUNE, sel, 150)) return 0;
    if (resistsElement(bs, TOLERANCE_HALVES, sel, 100)) {
        if (move != nullptr) {
            if ((s32)move->mRolls[cf::CActorMove::ROLL_TOLERANCE] % 100 < 50) return markResisted(target, evt, move);
        } else {
            if (ml::math::mtRand(100) < 50) return markResisted(target, evt, move);
        }
    }

    // A skill lengthens held statuses.
    if (giver != nullptr) {
        if (giver->getSkillTable() != nullptr) {
            if (isHeldStatus(evt->mId)) {
                s32 stackVal;
                if (giver->getSkillTable()->GetSum(cf::SKILL_HELD_STATUS_LONGER, &stackVal)) {
                    f32 statMul = (f32)stackVal;
                    evt->mTimeLeft += statMul;
                }
            }
        }
    }

    // A skill guards against bad statuses by chance.
    if (target->getSkillTable() != nullptr) {
        s32 stackVal2;
        if (move != nullptr) {
            if (isDebuffStatus(evt->mId) &&
                target->getSkillTable()->GetSum(cf::SKILL_DEBUFF_GUARD, &stackVal2) &&
                (s32)move->mRolls[cf::CActorMove::ROLL_STATUS_GUARD] < stackVal2) {
                return markResisted(target, evt, move);
            }
        } else {
            if (isDebuffStatus(evt->mId) &&
                target->getSkillTable()->GetSum(cf::SKILL_DEBUFF_GUARD, &stackVal2) &&
                ml::math::mtRand(100) < stackVal2) {
                return markResisted(target, evt, move);
            }
        }
    }

    if (isBuffStatus(evt->mId)) {
        CCharVoiceMan::enqueueBuffVoice(target, giver, move);
    }

    switch (evt->mId) {
    case cf::BATTLE_STATUS_TARGET_LOCK: {
        // Its guard status works by chance.
        if (target->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK_GUARD)) {
            if (target != giver) {
                cf::CBattleStateEntry* lockGuard = target->findStatusEntry(cf::BATTLE_STATUS_TARGET_LOCK_GUARD);
                s32 rollVal;
                if (move != nullptr) rollVal = move->mRolls[cf::CActorMove::ROLL_STATUS_GUARD];
                else rollVal = ml::math::mtRand(100);
                s32 rate = lockGuard->mValue;
                if (rollVal < rate) {
                    return markResisted(target, evt, move);
                }
            }
        }

        if (target->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) {
            target->clearStatusId(cf::BATTLE_STATUS_TARGET_LOCK);
        }

        s32 initialValue = evt->mValue;
        if (initialValue != 0) break;
        if (evt->mValue2 != 0) break;

        // The giver gets the event as it was.
        cf::CBattleStateEntry lockOfGiver = *evt;
        evt->mValue = giver->mObjectId;

        if (move != nullptr && (move->mFlags[1].flags & cf::CActorMove::MOVE_SPREAD)) {
            evt->mValue2 = 1;
        }

        if (!applyBattleEvent(giver, target, evt, move)) {
            return markResisted(target, evt, move);
        }

        // The target now aims at the user.
        target->mImpl->changeTarget(giver->mObjectId);

        if (target == cf::CfGameManager::getPlayer(0)) {
            CfObjectSelectorData::getInstance()->requestTarget(giver->mObjectId);
        }

        // And the user at the target.
        if (move == nullptr || !(move->mFlags[1].flags & cf::CActorMove::MOVE_SPREAD)) {
            lockOfGiver.mId = cf::BATTLE_STATUS_TARGET_LOCK;
            lockOfGiver.mValue = target->mObjectId;
            lockOfGiver.mFlags |= cf::CBattleStateEntry::FLAG_SILENT;

            applyBattleEvent(giver, giver, &lockOfGiver, move);

            giver->mImpl->changeTarget(target->mObjectId);

            if (giver == cf::CfGameManager::getPlayer(0)) {
                CfObjectSelectorData::getInstance()->requestTarget(target->mObjectId);
            }
        }
        return 1;
    }

    case cf::BATTLE_STATUS_ATTACK_SPEED_DOWN: {
        if (target->isStatusActive(cf::BATTLE_STATUS_ATTACK_SPEED_DOWN_GUARD) && rollStatusGuard(target, cf::BATTLE_STATUS_ATTACK_SPEED_DOWN_GUARD, move)) {
            return markResisted(target, evt, move);
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry slowMove = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        slowMove.mId = cf::BATTLE_STATUS_MOVE_SPEED_DOWN;
        applyBattleEvent(giver, target, &slowMove, move);
        break;
    }

    case cf::BATTLE_STATUS_SLEEP: {
        if (target->isStatusActive(cf::BATTLE_STATUS_SLEEP_GUARD) && rollStatusGuard(target, cf::BATTLE_STATUS_SLEEP_GUARD, move)) {
            return markResisted(target, evt, move);
        }
        break;
    }

    case cf::BATTLE_STATUS_BIND: {
        if (target->isStatusActive(cf::BATTLE_STATUS_BIND_GUARD) && rollStatusGuard(target, cf::BATTLE_STATUS_BIND_GUARD, move)) {
            return markResisted(target, evt, move);
        }
        break;
    }

    case cf::BATTLE_STATUS_ACT_FAIL: {
        if (target->isStatusActive(cf::BATTLE_STATUS_ACT_FAIL_GUARD) && rollStatusGuard(target, cf::BATTLE_STATUS_ACT_FAIL_GUARD, move)) {
            return markResisted(target, evt, move);
        }
        break;
    }

    case cf::BATTLE_STATUS_NO_DEFENCE: {
        if (target->isStatusActive(cf::BATTLE_STATUS_NO_DEFENCE_GUARD) && rollStatusGuard(target, cf::BATTLE_STATUS_NO_DEFENCE_GUARD, move)) {
            return markResisted(target, evt, move);
        }
        break;
    }

    case cf::BATTLE_STATUS_SWAY: {
        if (target->isStatusActive(cf::BATTLE_STATUS_SWAY_GUARD) && rollStatusGuard(target, cf::BATTLE_STATUS_SWAY_GUARD, move)) {
            return markResisted(target, evt, move);
        }
        break;
    }

    case cf::BATTLE_STATUS_ARTS_SEAL: {
        if (target->isStatusActive(cf::BATTLE_STATUS_ARTS_SEAL_GUARD) && rollStatusGuard(target, cf::BATTLE_STATUS_ARTS_SEAL_GUARD, move)) {
            return markResisted(target, evt, move);
        }
        break;
    }

    case cf::BATTLE_STATUS_PHYS_ARTS_UP: {
        if (evt->mTimeLeft == 0.0f) {
            evt->mTimeLeft = 5.0f;
        }
        break;
    }

    case cf::BATTLE_STATUS_SPAWN_CHILDREN: {
        u32 row = target->mGroupId >> 4;
        u16 enemyId = evt->mValue;
        CfPopManager::spawnChildren(row, enemyId);
        break;
    }

    case cf::BATTLE_STATUS_SET_WEATHER: {
        if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
            setCurWeatherArea(evt->mValue);
        }
        break;
    }

    case cf::BATTLE_STATUS_DOWN_OR_BIND: {
        if (giver == nullptr) break;

        cf::CActorMove* giverMove = giver->getMove();
        s32 flag = 0;

        if (*target->getDownGuard() == 7) flag = 1;

        s32 d = target->getLevel() - giver->getLevel();
        if (d > 10) flag = 1;

        if (flag == 0 && !hasStatus(target, cf::ACTOR_STATE_OUT_OF_BATTLE) &&
            !target->isStatusActive(cf::BATTLE_STATUS_NO_REACTION)) {
            // Chance by the target's size and the art's level.
            f32 power = 0.0f;
            s32 state = target->mSize;
            if (state == 1) power = 75.0f;
            else if (state == 2) power = 50.0f;
            else if (state == 3) power = 25.0f;
            else if (state == 4) power = 15.0f;
            else if (state == 5) power = 10.0f;
            else if (state == 6) power = 0.0f;
            cf::CAttackParam* giverArts = giverMove->mArts;
            if (giverArts != nullptr) {
                power += 2.5f * (f32)giverArts->getArtsLevel();
            }
            s32 rollVal = move != nullptr ? move->mRolls[cf::CActorMove::ROLL_STATUS_GUARD] : ml::math::mtRand(100);
            if ((s32)power <= rollVal) flag = 1;
        } else {
            flag = 1;
        }

        cf::CBattleStateEntry part = *evt;
        part.mId = cf::BATTLE_STATUS_DOWN;
        part.mTimeLeft = (f32)evt->mValue;
        part.mValue = 3;

        if (flag) {
            part.mId = cf::BATTLE_STATUS_BIND;
            if (applyBattleEvent(giver, target, &part, move)) {
                break;
            }
            return 0;
        }

        part.mFlags |= cf::CBattleStateEntry::FLAG_HIDE_FAILURE;
        if (applyBattleEvent(giver, target, &part, move)) {
            break;
        }
        part.mId = cf::BATTLE_STATUS_BIND;
        if (applyBattleEvent(giver, target, &part, move)) {
            break;
        }
        return 0;
    }

    case cf::BATTLE_STATUS_DOWN: {
        if (hasStatus(target, cf::ACTOR_STATE_ARTS)) {
            cf::CActorMove* targetMove = target->getMove();
            if (targetMove->mFlags[1].flags & cf::CActorMove::MOVE_PRECALCULATED) {
                return 0;
            }
        }

        if (target->mKindFlags & cf::CfObject::KIND_PC) {
            if (mEnemyActors.size() == 0) {
                return 0;
            }
        }

        if (giver != nullptr) {
            cf::CActorMove* used;
            if (move != nullptr) used = move;
            else used = giver->getMove();

            if (!(used->mFlags[0].flags & cf::CActorMove::RESULT_EVADED) && !(used->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED)) {
                if (!(evt->mValue & cf::CBattleStateEntry::DOWN_CERTAIN)) {
                    // The target cannot be toppled.
                    if (isDownImmune(target)) {
                        return markImmune(target, evt, used);
                    }
                }

                // Its guard status works by chance.
                s32 resisted = 0;
                if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_IGNORES_GUARD |
                    cf::CBattleStateEntry::DOWN_CERTAIN))) {
                    if (target->isStatusActive(cf::BATTLE_STATUS_DOWN_GUARD) && rollStatusGuard(target, cf::BATTLE_STATUS_DOWN_GUARD, move)) {
                        resisted = 1;
                    }
                    if ((target->mActorFlags & cf::CActorParam::ACTOR_FLAG_ONLY_CHAIN_DOWN) &&
                        !(used->mFlags[0].flags & cf::CActorMove::RESULT_IN_CHAIN)) {
                        resisted = 1;
                    }
                }
                if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_NEEDS_NO_BREAK |
                    cf::CBattleStateEntry::DOWN_CERTAIN))) {
                    if (!target->isStatusActive(cf::BATTLE_STATUS_BREAK) &&
                        !target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                        if (target->mKindFlags & cf::CfObject::KIND_ENE) resisted = 1;
                    }
                    if (resisted) {
                        return markResisted(target, evt, used);
                    }
                }

                // Statuses of the giver that lengthen or shorten the topple.
                if (giver->isStatusActive(cf::BATTLE_STATUS_DOWN_LONGER)) {
                    cf::CBattleStateEntry* longer = giver->findStatusEntry(cf::BATTLE_STATUS_DOWN_LONGER);
                    evt->mTimeLeft *= 1.0f + (f32)longer->mValue / 100.0f;
                } else if (giver->isStatusActive(cf::BATTLE_STATUS_DOWN_SHORTER)) {
                    cf::CBattleStateEntry* shorter = giver->findStatusEntry(cf::BATTLE_STATUS_DOWN_SHORTER);
                    evt->mTimeLeft /= 1.0f + (f32)shorter->mValue / 100.0f;
                }
            } else {
                return 0;
            }
        } else {
            if (!(evt->mValue & cf::CBattleStateEntry::DOWN_CERTAIN)) {
                if (isDownImmune(target)) {
                    return markImmune(target, evt, move);
                }
            }

            // Its guard status works by chance.
            s32 resisted = 0;
            if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_IGNORES_GUARD | cf::CBattleStateEntry::DOWN_CERTAIN))) {
                if (target->isStatusActive(cf::BATTLE_STATUS_DOWN_GUARD) && rollStatusGuard(target, cf::BATTLE_STATUS_DOWN_GUARD, move)) {
                    resisted = 1;
                }
            }
            if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_NEEDS_NO_BREAK | cf::CBattleStateEntry::DOWN_CERTAIN))) {
                if (!target->isStatusActive(cf::BATTLE_STATUS_BREAK) &&
                    !target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                    if (target->mKindFlags & cf::CfObject::KIND_ENE) resisted = 1;
                }
                if (resisted) {
                    return markResisted(target, evt, move);
                }
            }
        }

        evt->mSourceKey = 0;
        evt->mGiverId = 0;
        break;
    }

    case cf::BATTLE_STATUS_FAINT: {
        if (hasStatus(target, cf::ACTOR_STATE_ARTS)) {
            cf::CActorMove* targetMove = target->getMove();
            if (targetMove->mFlags[1].flags & cf::CActorMove::MOVE_PRECALCULATED) {
                return 0;
            }
        }

        if (target->mKindFlags & cf::CfObject::KIND_PC) {
            if (mEnemyActors.size() == 0) {
                return 0;
            }
        }

        if (giver != nullptr) {
            cf::CActorMove* used;
            if (move != nullptr) used = move;
            else used = giver->getMove();

            if (!(used->mFlags[0].flags & cf::CActorMove::RESULT_EVADED) && !(used->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED)) {
                if (!(evt->mFlags & cf::CBattleStateEntry::FLAG_NO_FAINT_CHECKS)) {
                    if (!(evt->mValue & cf::CBattleStateEntry::DOWN_CERTAIN)) {
                        // The target cannot be dazed.
                        if (isFaintImmune(target)) {
                            return markImmune(target, evt, used);
                        }
                    }

                    // Its guard status works by chance.
                    s32 resisted = 0;
                    if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_IGNORES_GUARD |
                        cf::CBattleStateEntry::DOWN_CERTAIN))) {
                        if (target->isStatusActive(cf::BATTLE_STATUS_FAINT_GUARD) && rollStatusGuard(target, cf::BATTLE_STATUS_FAINT_GUARD, move)) {
                            resisted = 1;
                        }
                        if ((target->mActorFlags & cf::CActorParam::ACTOR_FLAG_ONLY_CHAIN_DOWN) &&
                            !(used->mFlags[0].flags & cf::CActorMove::RESULT_IN_CHAIN)) {
                            resisted = 1;
                        }
                    }
                    if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_NEEDS_NO_BREAK |
                        cf::CBattleStateEntry::DOWN_CERTAIN))) {
                        if (!target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                            if (target->mKindFlags & cf::CfObject::KIND_ENE) resisted = 1;
                        }
                        if (resisted) {
                            used->mFlags[0].flags |= cf::CActorMove::RESULT_STATUS_RESISTED | cf::CActorMove::RESULT_SET;
                            return markResisted(target, evt, move);
                        }
                    }

                    // Statuses of the giver that lengthen or shorten the daze.
                    if (giver->isStatusActive(cf::BATTLE_STATUS_FAINT_LONGER)) {
                        cf::CBattleStateEntry* longer = giver->findStatusEntry(cf::BATTLE_STATUS_FAINT_LONGER);
                        evt->mTimeLeft *= 1.0f + (f32)longer->mValue / 100.0f;
                    } else if (giver->isStatusActive(cf::BATTLE_STATUS_FAINT_SHORTER)) {
                        cf::CBattleStateEntry* shorter = giver->findStatusEntry(cf::BATTLE_STATUS_FAINT_SHORTER);
                        evt->mTimeLeft /= 1.0f + (f32)shorter->mValue / 100.0f;
                    }
                }
            } else {
                return 0;
            }
        } else {
            if (!target->isStatusActive(cf::BATTLE_STATUS_NO_REACTION)) {
                if (!(evt->mFlags & cf::CBattleStateEntry::FLAG_NO_FAINT_CHECKS)) {
                    if (!(evt->mValue & cf::CBattleStateEntry::DOWN_CERTAIN)) {
                        if (isFaintImmune(target)) {
                            return markImmune(target, evt, move);
                        }
                    }

                    // Its guard status works by chance.
                    s32 resisted = 0;
                    if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_IGNORES_GUARD |
                        cf::CBattleStateEntry::DOWN_CERTAIN))) {
                        if (target->isStatusActive(cf::BATTLE_STATUS_FAINT_GUARD) && rollStatusGuard(target, cf::BATTLE_STATUS_FAINT_GUARD, move)) {
                            resisted = 1;
                        }
                    }
                    if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_NEEDS_NO_BREAK |
                        cf::CBattleStateEntry::DOWN_CERTAIN))) {
                        if (!target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                            if (target->mKindFlags & cf::CfObject::KIND_ENE) resisted = 1;
                        }
                        if (resisted) {
                            if (move != nullptr) {
                                move->mFlags[0].flags |= cf::CActorMove::RESULT_STATUS_RESISTED | cf::CActorMove::RESULT_SET;
                            }
                            return markResisted(target, evt, move);
                        }
                    }
                }
            } else {
                return 0;
            }
        }

        evt->mSourceKey = 0;
        evt->mGiverId = 0;
        break;
    }

    case cf::BATTLE_STATUS_DOT_A: {
        if (target->isStatusActive(cf::BATTLE_STATUS_DOT_A_CUT)) {
            cf::CBattleStateEntry* cut = target->findStatusEntry(cf::BATTLE_STATUS_DOT_A_CUT);
            if (cut->mValue >= 100) {
                return markResisted(target, evt, move);
            }
        }

        if (evt->mSource != cf::CBattleStateEntry::SOURCE_STATUS && move != nullptr) {
            evt->mValue = (s32)((f32)evt->mValue * ((f32)roundedMoveDamage(move) / 100.0f));
        }

        if (giver != nullptr && giver->isStatusActive(cf::BATTLE_STATUS_DOT_A_UP)) {
            raiseEventValue(evt, giver->findStatusEntry(cf::BATTLE_STATUS_DOT_A_UP)->mValue);
        }
        break;
    }

    case cf::BATTLE_STATUS_DOT_B: {
        if (target->isStatusActive(cf::BATTLE_STATUS_DOT_B_CUT)) {
            cf::CBattleStateEntry* cut = target->findStatusEntry(cf::BATTLE_STATUS_DOT_B_CUT);
            if (cut->mValue >= 100) {
                return markResisted(target, evt, move);
            }
        }

        if (evt->mSource != cf::CBattleStateEntry::SOURCE_STATUS && move != nullptr) {
            evt->mValue = (s32)((f32)evt->mValue * ((f32)roundedMoveDamage(move) / 100.0f));
        }

        if (giver != nullptr && giver->isStatusActive(cf::BATTLE_STATUS_DOT_B_UP)) {
            raiseEventValue(evt, giver->findStatusEntry(cf::BATTLE_STATUS_DOT_B_UP)->mValue);
        }
        if (giver != nullptr && giver->getSkillTable() != nullptr) {
            s32 bonus;
            if (giver->getSkillTable()->GetSum(cf::SKILL_DOT_B_LONGER, &bonus)) {
                evt->mTimeLeft += (f32)bonus;
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_DOT_C: {
        if (target->isStatusActive(cf::BATTLE_STATUS_DOT_C_CUT)) {
            cf::CBattleStateEntry* cut = target->findStatusEntry(cf::BATTLE_STATUS_DOT_C_CUT);
            if (cut->mValue >= 100) {
                return markResisted(target, evt, move);
            }
        }

        if (evt->mSource != cf::CBattleStateEntry::SOURCE_STATUS && move != nullptr) {
            evt->mValue = (s32)((f32)evt->mValue * ((f32)roundedMoveDamage(move) / 100.0f));
        }

        if (giver != nullptr && giver->isStatusActive(cf::BATTLE_STATUS_DOT_C_UP)) {
            raiseEventValue(evt, giver->findStatusEntry(cf::BATTLE_STATUS_DOT_C_UP)->mValue);
        }
        if (giver != nullptr && giver->getSkillTable() != nullptr) {
            s32 bonus;
            if (giver->getSkillTable()->GetSum(cf::SKILL_DOT_C_LONGER, &bonus)) {
                evt->mTimeLeft += (f32)bonus;
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_DOT_D: {
        if (target->isStatusActive(cf::BATTLE_STATUS_DOT_D_CUT)) {
            cf::CBattleStateEntry* cut = target->findStatusEntry(cf::BATTLE_STATUS_DOT_D_CUT);
            if (cut->mValue >= 100) {
                return markResisted(target, evt, move);
            }
        }

        if (evt->mSource != cf::CBattleStateEntry::SOURCE_STATUS && move != nullptr) {
            evt->mValue = (s32)((f32)evt->mValue * ((f32)roundedMoveDamage(move) / 100.0f));
        }

        if (giver != nullptr && giver->isStatusActive(cf::BATTLE_STATUS_DOT_D_UP)) {
            raiseEventValue(evt, giver->findStatusEntry(cf::BATTLE_STATUS_DOT_D_UP)->mValue);
        }
        if (giver != nullptr && giver->getSkillTable() != nullptr) {
            s32 bonus;
            if (giver->getSkillTable()->GetSum(cf::SKILL_DOT_D_LONGER, &bonus)) {
                evt->mTimeLeft += (f32)bonus;
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_AURA_DAMAGE_A: {
        if (giver != nullptr && giver->isStatusActive(cf::BATTLE_STATUS_ELECTRIC_UP)) {
            raiseEventValue(evt, giver->findStatusEntry(cf::BATTLE_STATUS_ELECTRIC_UP)->mValue);
        }
        break;
    }

    case cf::BATTLE_STATUS_BARRIER: {
        if (arts != nullptr) {
            evt->mValue2 = arts->getStatusValue() * 10;
        } else {
            // A share of the hit points.
            evt->mValue2 = (s32)((f32)evt->mValue / 100.0f *
                                 target->getMaxHp());
        }
        break;
    }

    case cf::BATTLE_STATUS_ARTS_GUARD: {
        if (evt->mValue != 0) break;
        if (arts != nullptr) {
            evt->mValue = arts->getArtsLevel();
        }
        break;
    }

    case cf::BATTLE_STATUS_HEAL_ON_HIT: {
        if (arts != nullptr) {
            evt->mValue2 += arts->getArtsLevel() - 1;
        }
        break;
    }

    case cf::BATTLE_STATUS_STR_DOWN: {
        if (target->getSkillTable() != nullptr) {
            if (target->getSkillTable()->TestBit(cf::SKILL_STR_DOWN_GUARD)) {
                return markResisted(target, evt, move);
            }
            if (target->getSkillTable()->TestBit(cf::SKILL_STAT_DOWN_GUARD)) {
                return markResisted(target, evt, move);
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_ETH_DOWN: {
        if (target->getSkillTable() != nullptr) {
            if (target->getSkillTable()->TestBit(cf::SKILL_ETH_DOWN_GUARD)) {
                return markResisted(target, evt, move);
            }
            if (target->getSkillTable()->TestBit(cf::SKILL_STAT_DOWN_GUARD)) {
                return markResisted(target, evt, move);
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_AGI_DOWN:
    case cf::BATTLE_STATUS_MAX_HP_DOWN: {
        if (target->getSkillTable() != nullptr) {
            if (target->getSkillTable()->TestBit(cf::SKILL_STAT_DOWN_GUARD)) {
                return markResisted(target, evt, move);
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_PHYS_RESIST_DOWN:

    case cf::BATTLE_STATUS_ETHER_RESIST_DOWN: {
        if (target->getSkillTable() != nullptr) {
            if (target->getSkillTable()->TestBit(cf::SKILL_STAT_DOWN_GUARD)) {
                return markResisted(target, evt, move);
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_HATE_FROM_TARGET: {
        if (target != nullptr &&
            !target->isDead()) {
            f32 factor = 100.0f * getHateRate(giver, move);
            evt->mValue = (s32)((f32)evt->mValue * factor);
            evt->mValue2 = (s32)((f32)evt->mValue2 * factor);
            evt->mValue3 = (s32)((f32)evt->mValue3 * factor);
        }
        break;
    }

    case cf::BATTLE_STATUS_HATE_FROM_ALL: {
        f32 factor = 100.0f * getHateRate(giver, move);
        evt->mValue = (s32)((f32)evt->mValue * factor);
        evt->mValue2 = (s32)((f32)evt->mValue2 * factor);
        evt->mValue3 = (s32)((f32)evt->mValue3 * factor);
        break;
    }

    case cf::BATTLE_STATUS_HATE_CUT: {
        if (evt->mValue != 0) {
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(i));
                cf::CActorHate* res = actor->findHateEntry(target->mObjectId);
                if (res != nullptr) {
                    res->mFixed *=
                        1.0f - (f32)evt->mValue / 100.0f;
                    res->mTimed1 *=
                        1.0f - (f32)evt->mValue / 100.0f;
                    res->mTimed2 *=
                        1.0f - (f32)evt->mValue / 100.0f;
                }
            }
        } else {
            clearHateOf(giver);
        }
        break;
    }

    case cf::BATTLE_STATUS_HEAL:
    case cf::BATTLE_STATUS_HEAL_BY_DEBUFFS: {
        if (target->isDead()) break;
        if (target->isStatusActive(cf::BATTLE_STATUS_NO_HEAL)) break;

        s32 dmgBase = evt->mValue;
        if (evt->mSource == cf::CBattleStateEntry::SOURCE_STATUS) {
            dmgBase *= getHealRate(giver, target, move);
        }

        f32 hateRate = getHateRate(giver, move);
        if (giver != nullptr) {
            objId = target->mObjectId;
            f32 prod;
            if (arts != nullptr) {
                artsHate = arts->mHate;
                s32 level = giver->getLevel();
                prod = hateRate * (f32)(artsHate * (level + 14));
            } else {
                prod = 0.0f;
            }
            broadcastHate(giver, (s32)(1.25f * (f32)dmgBase * hateRate), prod, 0, 1, objId);
        }

        target->takeDamageValue((f32)dmgBase, move->mFlags[0].flags);
        break;
    }

    case cf::BATTLE_STATUS_REVIVE: {
        if (target->isDead()) {
            CTaskGameEff::createCasterEffect(0x4C, target);

            s32 scaleInt = (s32)target->getMaxHp();
            target->revive(0);

            CMenuBattleDamage::setDamageType(cf::DAMAGE_TYPE_RECOVERY);
            CMenuBattleDamage::setDamageDir(0);
            CMenuBattleDamage::showNumber(target->mObjectId, scaleInt);
        }
        break;
    }

    case cf::BATTLE_STATUS_CURE_DEBUFFS: {
        if (target->isDead()) break;

        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;

        for (s32 i = 0; i < 0x20; i++) {
            cf::CBattleStateEntry* entry = target->getDebuffEntry(i);
            if (!isHeldStatus(entry->mGroup) &&
                (entry->mSource & (cf::CBattleStateEntry::SOURCE_SELF_EVENT | cf::CBattleStateEntry::SOURCE_GEM | cf::CBattleStateEntry::SOURCE_GEM_ATTACK)) == 0) {
                target->removeStatusEntry(entry);
            }
        }

        part.mId = cf::BATTLE_STATUS_DEBUFF_GUARD;
        part.mValue = 0x64;
        applyBattleEvent(giver, target, &part, move);
        break;
    }

    case cf::BATTLE_STATUS_REMOVE_BUFFS: {
        if (target->isDead()) break;

        s32 slot = evt->mValue;
        if (slot == -1) {
            // Starts at a random entry and goes round once.
            s32 start = rand() % 32;
            for (s32 i = 0; i < 0x20; i++) {
                cf::CBattleStateEntry* entry = target->getBuffEntry((start + i) % 32);
                if (entry->mId != 0 &&
                    (entry->mGroup == 0 ||
                     !isHeldStatus(entry->mGroup)) &&
                    (entry->mSource & (cf::CBattleStateEntry::SOURCE_SELF_EVENT | cf::CBattleStateEntry::SOURCE_GEM | cf::CBattleStateEntry::SOURCE_GEM_ATTACK)) == 0) {
                    target->removeStatusEntry(entry);
                    if (evt->mValue2 != 0) {
                        f32 f = giver->getMaxTp() / 100.0f;
                        giver->addTp((f32)evt->mValue2 * f);
                    }
                    break;
                }
            }
        } else if (slot == 0) {
            for (s32 i = 0; i < 0x20; i++) {
                cf::CBattleStateEntry* entry = target->getBuffEntry(i);
                if (entry->mId != 0 &&
                    (entry->mGroup == 0 ||
                     !isHeldStatus(entry->mGroup)) &&
                    (entry->mSource & (cf::CBattleStateEntry::SOURCE_SELF_EVENT | cf::CBattleStateEntry::SOURCE_GEM | cf::CBattleStateEntry::SOURCE_GEM_ATTACK)) == 0) {
                    if (evt->mValue2 != 0) {
                        f32 f = giver->getMaxTp() / 100.0f;
                        giver->addTp((f32)evt->mValue2 * f);
                    }
                    target->removeStatusEntry(entry);
                }
            }
        } else {
            target->clearStatusId(slot);
            if (evt->mValue2 != 0) {
                f32 f = giver->getMaxTp() / 100.0f;
                giver->addTp((f32)evt->mValue2 * f);
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_REMOVE_ENEMY_AURAS: {
        if (target->isDead()) break;
        target->clearStatusId(cf::BATTLE_STATUS_LEVEL_UP);
        target->clearStatusId(cf::BATTLE_STATUS_AIM_AT_ONE);
        target->clearStatusId(cf::BATTLE_STATUS_ENEMY_REGENERATION);
        target->clearStatusId(cf::BATTLE_STATUS_ENEMY_EVASION);
        target->clearStatusId(0x115);
        break;
    }

    case cf::BATTLE_STATUS_ADD_HATE: {
        cf::CfObjectActor* hateOwner = getObjectActor(findObjectById(evt->mGiverId));
        f32 hateRate = getHateRate(giver, move);
        s32 product = evt->mValue * (giver->getLevel() + 14);
        target->addHate(hateOwner, 0.0f, hateRate * (f32)product, 0.0f);
        break;
    }

    case cf::BATTLE_STATUS_TP_TO_HATE: {
        cf::CfObjectActor* hateOwner = getObjectActor(findObjectById(evt->mGiverId));
        s32 hateBase = evt->mValue * 100 + (giver->getLevel() - 1) * 120;

        f32 power = getHateRate(giver, move);
        if (giver != nullptr) {
            if (giver->getSkillTable() != nullptr) {
                s32 sv;
                if (giver->getSkillTable()->GetSum(cf::SKILL_TP_HATE_UP, &sv)) {
                    power += (f32)sv / 100.0f;
                }
                // This one counts only while the target aims at someone else.
                if (giver->getSkillTable()->GetSum(cf::SKILL_TP_HATE_UP_FOR_NEW_TARGET, &sv)) {
                    objId = giver->mObjectId;
                    u32 targetId = target->getTargetId();
                    if (targetId != objId) {
                        power += (f32)sv / 100.0f;
                    }
                }
            }
        }
        if (giver->isStatusActive(cf::BATTLE_STATUS_DUEL)) {
            power += 0.25f;
        }

        s32 hateTotal = (s32)((f32)hateBase * power);

        if (giver->isStatusActive(cf::BATTLE_STATUS_HATE_AROUND)) {
            // HATE_AROUND: every enemy around gets the hate.
            f32 hateRange = (arts != nullptr) ? arts->mRange
                                             : 0.0f;
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_ENE, 0);

            ml::CVec3* idObj = giver->getPosVector();

            holder.get()->filterInRange(idObj, 8, hateRange);

            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(i));
                actor->addHate(giver, 0.0f, 0.0f, (f32)hateTotal);
            }
        } else {
            target->addHate(hateOwner, 0.0f, 0.0f, (f32)hateTotal);
        }

        giver->setTp(0.0f);
        break;
    }

    case cf::BATTLE_STATUS_INSTANT_DEATH: {
        // Its guard status works by chance.
        if (target->isStatusActive(cf::BATTLE_STATUS_INSTANT_DEATH_GUARD) && rollStatusGuard(target, cf::BATTLE_STATUS_INSTANT_DEATH_GUARD, move)) {
            return markResisted(target, evt, move);
        }

        if (move != nullptr) {
            if ((s32)move->mRolls[cf::CActorMove::ROLL_STATUS] % 100 >= evt->mValue) {
                return 0;
            }
            if (arts != nullptr && (int)arts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_EFFECT) {
                if (giver != target) {
                    target->addHp(-target->getMaxHp());
                } else {
                    target->setHp(0.0f);
                }
            } else {
                if (giver != target) {
                    if (evt->mFlags & cf::CBattleStateEntry::FLAG_FROM_SPIKE) {
                        target->takeDamageValue(-target->getMaxHp(), 0x90000000);
                    }
                } else {
                    target->setHp(0.0f);
                }
            }
        } else {
            if (ml::math::mtRand(100) >= evt->mValue) {
                return 0;
            }
            target->takeDamageValue(-target->getHp(), 0x90000000);
        }

        if (target->isStatusActive(cf::BATTLE_STATUS_BARRIER)) {
            target->clearStatusId(cf::BATTLE_STATUS_BARRIER);
        }
        if (move != nullptr) {
            move->mFlags[0].flags |= cf::CActorMove::RESULT_INSTANT_DEATH | cf::CActorMove::RESULT_SET;
            target->isStatusActive(cf::BATTLE_STATUS_SURVIVE);
            target->isStatusActive(cf::BATTLE_STATUS_SURVIVE_2);
        }
        if (target == giver) {
            target->mActorFlags |= cf::CActorParam::ACTOR_FLAG_NO_REWARDS;
            evt->mFlags |= cf::CBattleStateEntry::FLAG_SILENT;
        }
        break;
    }

    case cf::BATTLE_STATUS_GIVE_HP: {
        if (giver == nullptr) break;

        f32 total = move->mDamageRate + getHealRate(giver, target, move);

        s32 healed = (s32)((f32)evt->mValue * giver->getMaxHp() / 100.0f);
        s32 lost = (s32)((f32)evt->mValue2 * giver->getMaxHp() / 100.0f);
        healed *= total;

        target->addHp((f32)healed);
        giver->addHp((f32)(-lost));

        f32 dmg = getHateRate(giver, move);
        if (giver != nullptr) {
            objId = target->mObjectId;
            f32 prod;
            if (arts != nullptr) {
                artsHate = arts->mHate;
                s32 level = giver->getLevel();
                prod = dmg * (f32)(artsHate * (level + 14));
            } else {
                prod = 0.0f;
            }
            broadcastHate(giver, (s32)(1.25f * (f32)healed * dmg), prod, 0, 1, objId);
        }
        break;
    }

    case cf::BATTLE_STATUS_GIVE_TP: {
        if (giver == nullptr) break;
        target->addTp((f32)evt->mValue);
        break;
    }

    case cf::BATTLE_STATUS_MAX_HP_TO_TP: {
        target->addHp(-((f32)evt->mValue2 * target->getMaxHp() / 100.0f));
        target->addTp((f32)evt->mValue);
        break;
    }

    case cf::BATTLE_STATUS_HP_TO_TP: {
        target->addHp(-((f32)evt->mValue2 * target->getHp() / 100.0f));
        target->addTp((f32)evt->mValue);
        break;
    }

    case cf::BATTLE_STATUS_DRAIN_HP: {
        if (giver != nullptr && move != nullptr) {
            if (evt->mSource == cf::CBattleStateEntry::SOURCE_STATUS) {
                s32 eventHp = evt->mValue + (rand() % (evt->mValue2 - evt->mValue + 1));
                target->addHp((f32)(-eventHp));
                eventHp *= getHealRate(giver, giver, move);
                giver->addHp((f32)eventHp);
            } else {
                giver->addHp(move->mFullDamage);
                target->addHp(-move->mAddedDamage);
            }
        } else {
            s32 eventHp = evt->mValue + (rand() % (evt->mValue2 - evt->mValue + 1));
            target->addHp((f32)(-eventHp));
            eventHp *= move->mDamageRate + getHealRate(giver, giver, move);
            giver->addHp((f32)eventHp);
        }
        break;
    }

    case cf::BATTLE_STATUS_DRAIN_HP_RATE: {
        if (giver != nullptr && move != nullptr) {
            giver->addHp(move->mFullDamage);
            target->addHp(-move->mAddedDamage);
        } else {
            s32 eventHp = evt->mValue;
            eventHp = (s32)(0.01f * ((f32)eventHp * target->getMaxHp()));
            target->addHp((f32)(-eventHp));
            eventHp *= move->mDamageRate + getHealRate(giver, giver, move);
            giver->addHp((f32)eventHp);
        }
        break;
    }

    case cf::BATTLE_STATUS_DRAIN_DAMAGE: {
        if (move != nullptr) {
            f32 v = 0.01f * (move->mDamage * (f32)evt->mValue);
            s32 eventHp = (s32)((f64)v + ((v > 0.0f) ? 0.5 : -0.5));
            f32 f = getHealRate(giver, giver, move);
            s32 scaledHp = (s32)((f32)eventHp * f);
            giver->addHp((f32)scaledHp);
        }
        break;
    }

    case cf::BATTLE_STATUS_DRAIN_TP: {
        if (giver == nullptr) break;
        if (target == giver) break;
        s32 gaugeAmt;
        if (move != nullptr) {
            gaugeAmt = evt->mValue +
                  ((s32)move->mRolls[cf::CActorMove::ROLL_STATUS] % (evt->mValue2 - evt->mValue + 1));
        } else {
            gaugeAmt = evt->mValue + (rand() % (evt->mValue2 - evt->mValue + 1));
        }
        target->addTp((f32)(-gaugeAmt));
        giver->addTp((f32)gaugeAmt);
        break;
    }

    case cf::BATTLE_STATUS_MONADO_ARTS: {
        evt->mGroup = evt->mId;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        cf::CArtsSet* artsSet = target->getArtsSet();
        artsSet->mActiveRow = 1;
        break;
    }

    case cf::BATTLE_STATUS_GUARD_STANCE: {
        if (target->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE)) {
            target->clearStatusId(cf::BATTLE_STATUS_GUARD_STANCE);
            return 0;
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        part.mId = cf::BATTLE_STATUS_NO_REACTION;
        part.mValue = 0;
        applyBattleEvent(giver, target, &part, move);
        break;
    }

    case cf::BATTLE_STATUS_HATE_AROUND: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;

        part.mId = cf::BATTLE_STATUS_STR_UP;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_ATTACK_CONE;
        part.mValue = 0x78;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_PHYS_RESIST_DOWN;
        part.mValue = 0x19;
        applyBattleEvent(giver, target, &part, move);
        break;
    }

    case cf::BATTLE_STATUS_DUEL: {
        if (giver == nullptr) {
            break;
        }
        evt->mGroup = evt->mId;

        cf::CBattleStateEntry giverPart = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        cf::CBattleStateEntry targetPart = *evt;

        // The target aims at the user.
        targetPart.mId = cf::BATTLE_STATUS_TARGET_LOCK;
        targetPart.mValue = giver->mObjectId;
        if (!applyBattleEvent(giver, target, &targetPart, move)) {
            return 0;
        }

        target->mImpl->changeTarget(giver->mObjectId);
        target->mImpl->changeTarget(giver->mObjectId);

        // The user gets the same event, then aims at the target.
        giverPart.mId = cf::BATTLE_STATUS_DUEL;
        applyBattleEvent(nullptr, giver, &giverPart, move);

        giverPart.mId = cf::BATTLE_STATUS_TARGET_LOCK;
        giverPart.mValue = target->mObjectId;
        giverPart.mFlags |= cf::CBattleStateEntry::FLAG_SILENT;
        applyBattleEvent(giver, giver, &giverPart, move);
        return 1;
    }

    case cf::BATTLE_STATUS_SPIKE_STANCE: {
        evt->mGroup = evt->mId;
        s16 savedValue3 = evt->mValue3;
        cf::CBattleStateEntry ev = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        ev.mId = cf::BATTLE_STATUS_PHYS_RESIST_UP;
        applyBattleEvent(giver, target, &ev, move);

        ev.mId = cf::BATTLE_STATUS_SPIKE_B;
        {
            cf::CActorStats* giverStats = giver->getCurrentStats();
            ev.mValue = giverStats->atkEth * 2;
        }
        applyBattleEvent(giver, target, &ev, move);

        ev.mId = cf::BATTLE_STATUS_TP_REGENERATION;
        ev.mValue = 0x14;
        ev.mValue2 = 2;
        ev.mValue3 = savedValue3;
        ev.mInterval = 1.0f;
        applyBattleEvent(giver, target, &ev, move);
        break;
    }

    case cf::BATTLE_STATUS_PARTY_STR_UP: {
        CfEnumListHolder holder;
        f32 artsRange = arts != nullptr ? arts->mRange : 0.0f;
        u32 artsHate = arts != nullptr ? arts->mHate : 0;

        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        part.mId = cf::BATTLE_STATUS_STR_UP;

        {
            // Everyone of the party near the user.
            {
                cf::CfObjEnumList* list = holder.get();
                list->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);

                ml::CVec3* idObj = giver->getPosVector();

                list = holder.get();
                list->filterInRange(idObj, 0, artsRange);

                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(i));
                    applyBattleEvent(giver, actor, &part, move);
                }
            }

            // Everyone but the target sways no longer.
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(i));
                if (actor == target) continue;
                actor->clearStatusId(cf::BATTLE_STATUS_SWAY);
            }

            f32 hateRate = getHateRate(giver, move);

            // Hate of every enemy near the user.
            {
                cf::CfObjEnumList* list = holder.get();
                list->startEnumObjects(cf::CfObjEnumList::ENUM_ENE, 0);

                ml::CVec3* idObj = giver->getPosVector();

                list = holder.get();
                list->filterInRange(idObj, 8, artsRange);

                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(i));
                    if (actor == target) continue;

                    // Not those that already aim at the user.
                    {
                        objId = giver->mObjectId;
                        u32 targetId = actor->getTargetId();
                        if (targetId == objId) continue;

                        s32 product = artsHate * (giver->getLevel() + 14);
                        actor->addHate(giver, 0.0f, hateRate * (f32)product, 0.0f);
                    }
                }
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_HATE_STANCE: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        part.mId = cf::BATTLE_STATUS_BLOW_GUARD;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_KNOCK_BACK_GUARD;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_HATE_FROM_ALL;
        part.mValue = 2;
        part.mValue2 = 0;
        part.mInterval = 1.0f;
        applyBattleEvent(giver, target, &part, move);
        break;
    }

    case cf::BATTLE_STATUS_DUEL_DOUBLE_ATTACK: {
        if (giver == nullptr) {
            break;
        }
        evt->mGroup = evt->mId;

        cf::CBattleStateEntry giverPart = *evt;

        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;

        cf::CBattleStateEntry targetPart = *evt;

        targetPart.mId = cf::BATTLE_STATUS_TARGET_LOCK;
        targetPart.mValue = giver->mObjectId;
        if (!applyBattleEvent(giver, target, &targetPart, move)) {
            return 0;
        }

        target->mImpl->changeTarget(giver->mObjectId);

        giverPart.mId = cf::BATTLE_STATUS_DOUBLE_ATTACK_UP;
        giverPart.mValue = 0x19;
        applyBattleEvent(nullptr, giver, &giverPart, move);

        giverPart.mId = cf::BATTLE_STATUS_DUEL_DOUBLE_ATTACK;
        applyBattleEvent(nullptr, giver, &giverPart, move);

        giverPart.mId = cf::BATTLE_STATUS_TARGET_LOCK;
        giverPart.mValue = target->mObjectId;
        giverPart.mFlags |= cf::CBattleStateEntry::FLAG_SILENT;
        applyBattleEvent(giver, giver, &giverPart, move);
        return 1;
    }

    case cf::BATTLE_STATUS_RECAST_STANCE: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        part.mId = cf::BATTLE_STATUS_RECAST_FAST;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_NO_ATTACK;
        part.mValue = 0;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_NO_MOVE;
        part.mValue = 0;
        applyBattleEvent(giver, target, &part, move);
        break;
    }

    case cf::BATTLE_STATUS_REGENERATION_STANCE: {
        if (target->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS)) {
            return 0;
        }

        s32 amount = 0x23;
        if (target->getSkillTable() != nullptr) {
            s32 sv;
            if (target->getSkillTable()->GetSum(cf::SKILL_STANCE_TP_LOSS, &sv)) {
                amount /= (f32)(0x64 - sv) / 100.0f;
            }
        }

        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        part.mId = cf::BATTLE_STATUS_TP_LOSS;
        part.mValue = amount;
        part.mValue2 = cf::BATTLE_STATUS_REGENERATION_STANCE;
        part.mInterval = 1.0f;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_REGENERATION;
        part.mValue = 0;
        part.mValue2 = 3;
        part.mInterval = 1.0f;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_NO_CAST_TIME;
        part.mValue = 0;
        applyBattleEvent(giver, target, &part, move);
        break;
    }

    case cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS: {
        evt->mGroup = evt->mId;
        s32 amount = 0x0F;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        if (target->getSkillTable() != nullptr) {
            s32 sv;
            if (target->getSkillTable()->GetSum(cf::SKILL_STANCE_TP_LOSS, &sv)) {
                amount /= (f32)(0x64 - sv) / 100.0f;
            }
        }

        part.mId = cf::BATTLE_STATUS_TP_LOSS;
        part.mValue = amount;
        part.mValue2 = cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS;
        part.mInterval = 1.0f;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_REGENERATION;
        part.mValue = 0;
        part.mValue2 = 3;
        part.mInterval = 1.0f;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_NO_CAST_TIME;
        part.mValue = 0;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_NO_ARTS;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_NO_TALENT_ARTS;
        applyBattleEvent(giver, target, &part, move);
        break;
    }

    case cf::BATTLE_STATUS_VANISH: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        part.mId = cf::BATTLE_STATUS_HATE_CUT;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_NO_HATE;
        part.mValue = 0;
        applyBattleEvent(giver, target, &part, move);
        break;
    }

    case cf::BATTLE_STATUS_STEAL_TP: {
        s32 rnd = ml::math::mtRand(evt->mValue2, evt->mValue);

        // The target loses talent points, the user gets them.
        target->addTp((f32)(-rnd));
        giver->addTp((f32)rnd);

        if (giver->getTp() > 99.0f) {
            giver->setTp(99.0f);
        }

        evt->mGroup = evt->mId;
        evt->mTimeLeft = (f32)rnd;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        part.mId = cf::BATTLE_STATUS_MIN_HP;
        part.mValue = 0;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_NO_HEAL;
        part.mValue = 0;
        applyBattleEvent(giver, target, &part, move);
        break;
    }

    case cf::BATTLE_STATUS_REFLECT: {
        evt->mValue = 0;
        break;
    }

    case cf::BATTLE_STATUS_AIM_AT_ONE: {
        if (target->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)) {
            return 0;
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        part.mId = cf::BATTLE_STATUS_STR_UP;
        part.mValue = 0x19;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_ATTACK_SPEED_UP;
        part.mValue = 0x32;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_NO_FAINT;
        part.mValue = 0;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_NO_DOWN;
        part.mValue = 0;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_ATTACK_SPEED_DOWN_GUARD;
        part.mValue = 0x64;
        applyBattleEvent(giver, target, &part, move);

        target->setTp(0.0f);

        // The actor it aims at, or else someone of the party at random.
        {
            cf::CfObject* obj = findObjectById(target->getTargetId());
            cf::CfObjectActor* target = getObjectActor(obj);
            if (target != nullptr) {
                if (!target->isDead()) {
                    evt->mValue = target->mObjectId;
                    break;
                }
            }
        }

        {
            CfEnumListHolder holder;
            cf::CfObjEnumList* list = holder.get();
            list->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);

            if (holder.get()->mObjList.mCount != 0) {
                u32 idx = rand() % holder.get()->mObjList.mCount;
                cf::CfObject* item = holder.get()->getObjectAt(idx);
                evt->mValue = item->mObjectId;
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_LEVEL_UP: {
        if (target->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)) {
            return 0;
        }
        evt->mGroup = evt->mId;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;

        // The amount by the target's level.
        {
            s32 level = target->getLevel();
            s32 count;
            if (level < 0x0A) {
                count = 0;
            } else if (level < 0x14) {
                count = rand() % 2 + 1;
            } else if (level < 0x1E) {
                count = rand() % 2 + 2;
            } else if (level < 0x28) {
                count = rand() % 2 + 2;
            } else if (level < 0x32) {
                count = rand() % 2 + 2;
            } else if (level < 0x3C) {
                count = rand() % 3 + 2;
            } else if (level < 0x46) {
                count = rand() % 3 + 2;
            } else if (level < 0x50) {
                count = rand() % 3 + 2;
            } else if (level < 0x5A) {
                count = rand() % 3 + 2;
            } else {
                s32 roll = rand() % 3;
                count = roll + 2;
            }

            if (count != 0) {
                if ((s32)target->getFamily() == 5) {
                    count--;
                }

                BdatHeader* file = CBdat::getInstance()->getFP(target->mObjectName);
                BdatValue str;
                str = getBdatStringColumnValue(file, "Lv_up_str", target->mDataIndex);
                BdatValue agi = getBdatStringColumnValue(file, "Lv_up_agi", target->mDataIndex);
                BdatValue eth = getBdatStringColumnValue(file, "Lv_up_eth", target->mDataIndex);

                evt->mValue = count;
                evt->mValue2 = count * str.h;
                evt->mValue3 = count * agi.h;
                evt->mMaxValue = count * eth.h;
            }
        }

        target->setTp(0.0f);
        break;
    }

    case cf::BATTLE_STATUS_ENEMY_REGENERATION: {
        if (target->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)) {
            return 0;
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        part.mId = cf::BATTLE_STATUS_REGENERATION;
        part.mValue = 0;
        part.mValue2 = 4;
        part.mInterval = 2.0f;
        applyBattleEvent(giver, target, &part, move);
        break;
    }

    case cf::BATTLE_STATUS_ENEMY_EVASION: {
        if (target->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)) {
            return 0;
        }
        break;
    }

    case 277: {
        if (target->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)) {
            return 0;
        }
        evt->mGroup = evt->mId;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        break;
    }

    case cf::BATTLE_STATUS_EVADES_ALL: {
        if (target->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)) {
            return 0;
        }
        break;
    }

    case cf::BATTLE_STATUS_ALL_RESIST_UP: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        part.mFlags |= cf::CBattleStateEntry::FLAG_SILENT;
        part.mId = cf::BATTLE_STATUS_PHYS_RESIST_UP;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_ETHER_RESIST_UP;
        applyBattleEvent(giver, target, &part, move);
        break;
    }

    case cf::BATTLE_STATUS_ADD_PARTY_GAUGE: {
        mPartyGauge.addClamped(evt->mValue);
        break;
    }

    case 255: {
        return 1;
    }

    case cf::BATTLE_STATUS_COMBO: {
        evt->mTimeLeft = 5.0f;
        break;
    }

    case 153: {
        target->addTp((f32)evt->mValue);
        break;
    }

    case cf::BATTLE_STATUS_MIN_HATE: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        part.mId = cf::BATTLE_STATUS_HATE_CUT;
        part.mValue = 0;
        applyBattleEvent(giver, target, &part, move);

        part.mId = cf::BATTLE_STATUS_CRIT_RATE_UP;
        part.mValue = 0x64;
        applyBattleEvent(giver, target, &part, move);
        break;
    }

    case cf::BATTLE_STATUS_HASTE_AND_CURE: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        part.mId = cf::BATTLE_STATUS_ATTACK_SPEED_UP;
        applyBattleEvent(giver, target, &part, move);

        // Removes the statuses that may be lifted.
        for (s32 i = 0; i < 0x20; i++) {
            cf::CBattleStateEntry* r = target->getDebuffEntry(i);

            if (isHeldStatus(r->mGroup)) continue;
            if (r->mSource & (cf::CBattleStateEntry::SOURCE_SELF_EVENT | cf::CBattleStateEntry::SOURCE_GEM | cf::CBattleStateEntry::SOURCE_GEM_ATTACK)) continue;

            target->removeStatusEntry(r);
        }
        break;
    }

    case cf::BATTLE_STATUS_FAINT_BY_HELD_STATUS: {
        if (giver != nullptr && giver->mHeldStatusId != 0) {
            cf::CBattleStateEntry part = *evt;
            part.mId = cf::BATTLE_STATUS_FAINT;
            part.mValue = 0x03;
            applyBattleEvent(giver, target, &part, move);
        } else {
            return 0;
        }
        return 1;
    }

    case cf::BATTLE_STATUS_TAKE_HATE: {
        {
            CfEnumListHolder actorList;
            actorList.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE, 0);
            for (u32 i = 0; i < actorList.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actor = getObjectActor(actorList.get()->getObjectAt(i));
                cf::CActorHate* result = actor->findHateEntry(target->mObjectId);
                if (result != nullptr) {
                    actor->addHate(giver, result->mFixed * ((f32)evt->mValue / 100.0f), result->mTimed1 * ((f32)evt->mValue / 100.0f), result->mTimed2 * ((f32)evt->mValue / 100.0f));
                    result->mFixed *=
                        1.0f - ((f32)evt->mValue / 100.0f);
                    result->mTimed1 *=
                        1.0f - ((f32)evt->mValue / 100.0f);
                    result->mTimed2 *=
                        1.0f - ((f32)evt->mValue / 100.0f);
                }
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_HELD_LONGER: {
        if (target->mHeldStatusId != 0) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(target->mHeldStatusId);
            s32 prevType = entry->mGroup;
            if (prevType != 0) {
                for (s32 i = 0; i < 0x68; i++) {
                    cf::CBattleStateEntry* item = target->getEntryByIndex(i);
                    if (item->mGroup == prevType) {
                        if (item->mTimeLeft > 0.0f) {
                            item->mTimeLeft += evt->mTimeLeft;
                            if (item->mId == cf::BATTLE_STATUS_TARGET_LOCK) {
                                cf::CfObjectActor* actor = getObjectActor(
                                    findObjectById(item->mValue));
                                if (actor != nullptr &&
                                    actor->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) {
                                    cf::CBattleStateEntry* entry2 = actor->findStatusEntry(cf::BATTLE_STATUS_TARGET_LOCK);
                                    if (entry2 != nullptr) {
                                        entry2->mTimeLeft += evt->mTimeLeft;
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                if (entry->mTimeLeft > 0.0f) {
                    entry->mTimeLeft += evt->mTimeLeft;
                }
            }
            CfEnumListHolder actorList;
            actorList.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);
            for (u32 i = 0; i < actorList.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actor = getObjectActor(actorList.get()->getObjectAt(i));
                if (actor != nullptr && actor != target) {
                    for (s32 j = 0; j < 0x20; j++) {
                        if (prevType == actor->getBuffEntry(j)->mGroup) {
                            actor->getBuffEntry(j)->mTimeLeft += evt->mTimeLeft;
                        }
                    }
                    for (s32 j = 0; j < 0x20; j++) {
                        if (prevType == actor->getOtherEntry(j)->mGroup) {
                            actor->getOtherEntry(j)->mTimeLeft += evt->mTimeLeft;
                        }
                    }
                }
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_ADD_TENSION: {
        target->addTension(evt->mValue);
        break;
    }

    case cf::BATTLE_STATUS_RANDOM_BUFF: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        if (giver == target) {
            const s32 eventTypes[5] = { cf::BATTLE_STATUS_STR_UP, cf::BATTLE_STATUS_AGI_UP, cf::BATTLE_STATUS_ETH_UP,
                cf::BATTLE_STATUS_ARM_PHY_UP, cf::BATTLE_STATUS_ARM_ETH_UP };
            part.mId = eventTypes[ml::math::mtRand(5)];
            applyBattleEvent(giver, target, &part, move);
        }
        part.mId = cf::BATTLE_STATUS_TENSION_KEPT;
        part.mValue = 0;
        applyBattleEvent(giver, target, &part, move);
        if (giver == target) {
            break;
        }
        return 1;
    }

    case cf::BATTLE_STATUS_STEAL: {
        const s32 weights[6] = { 2, 5, 40, 25, 25, 100 };
        s32 roll = ml::math::mtRand(100);
        s32 chosen = 0;
        s32 i = 0;
        s32 named = target->mNamed;
        if ((named != 2 && named != 0) || sStolenItems.mCount >= 4) {
            i = 3;
        }
        if ((s32)(target->getLevel() - giver->getLevel()) > 10) i = 5;
        for (; i < 6; i++) {
            roll -= weights[i];
            if (roll < 0) { chosen = i; break; }
        }
        s32 none = 0;
        u32 source = 0x10000;
        for (;;) {
            s32 itemDrop = 0;
            s32 message = -1;
            s32 voice = 0;
            switch (chosen) {
            case 0: itemDrop = 3; voice = 0; break;
            case 1: itemDrop = 2; voice = 1; break;
            case 2: itemDrop = 1; voice = 2; break;
            case 3: {
                if (giver != nullptr) {
                    cf::CActorParamSkillTable* statObj = giver->getSkillTable();
                    if (statObj != nullptr) {
                        statObj = giver->getSkillTable();
                        if (statObj->TestBit(cf::SKILL_STEAL_EXP)) {
                            for (s32 n = 1; n <= 8; n++) {
                                cf::CtrlObjectParamEntry* obj = CtrlObjectParamWork::getCharEntry(n);
                                obj->giveRewards(target->getExp() >> 1, 0, target->getLevel(), 0, 1, 0);
                            }
                            message = 1; voice = 3;
                            break;
                        }
                    }
                }
                chosen = 5;
                continue;
            }
            case 4: {
                if (giver != nullptr) {
                    cf::CActorParamSkillTable* statObj = giver->getSkillTable();
                    if (statObj != nullptr) {
                        statObj = giver->getSkillTable();
                        if (statObj->TestBit(cf::SKILL_STEAL_AP)) {
                            for (s32 n = 1; n <= 8; n++) {
                                cf::CtrlObjectParamEntry* obj = CtrlObjectParamWork::getCharEntry(n);
                                obj->giveRewards(0, target->getAp() >> 1, target->getLevel(), 0, 1, 0);
                            }
                            message = 2; voice = 4;
                            break;
                        }
                    }
                }
                chosen = 5;
                continue;
            }
            case 5: {
                cf::CBattleStateEntry targetPart = *evt;
                targetPart.mId = none;
                targetPart.mValue = none;
                targetPart.mTimeLeft = 0.0f;
                targetPart.mSource = source;
                targetPart.mFlags |= cf::CBattleStateEntry::FLAG_UNTIL_RESET | cf::CBattleStateEntry::FLAG_SHOW_IN_GROUP;
                cf::CBattleStateEntry giverPart = targetPart;
                giverPart.mFlags |= cf::CBattleStateEntry::FLAG_ADD_UP;
                getCfObjectPc(giver);
                switch (rand() % 4) {
                case 0: {
                    s32 k = (s32)(0.5f * giver->getMaxHp());
                    target->addHp((f32)-k);
                    k *= getHealRate(giver, giver, move);
                    giver->addHp((f32)k);
                    message = 3; voice = 8;
                    break;
                }
                case 1: {
                    targetPart.mId = cf::BATTLE_STATUS_STR_DOWN;
                    targetPart.mValue = 10;
                    giverPart.mId = cf::BATTLE_STATUS_STR_UP;
                    {
                        cf::CActorStats* targetStats = target->getTableStats();
                        s32 pct = ml::math::round(0.1f * targetStats->str);
                        cf::CActorStats* giverStats = giver->getTableStats();
                        s32 giverStr = giverStats->str;
                        giverPart.mMaxValue = 50;
                        giverPart.mValue = pct * 100 / giverStr;
                    }
                    message = 4; voice = 5;
                    break;
                }
                case 2: {
                    targetPart.mId = cf::BATTLE_STATUS_AGI_DOWN;
                    targetPart.mValue = 10;
                    giverPart.mId = cf::BATTLE_STATUS_AGI_UP;
                    {
                        cf::CActorStats* targetStats = target->getTableStats();
                        s32 pct = ml::math::round(0.1f * targetStats->agi);
                        cf::CActorStats* giverStats = giver->getTableStats();
                        s32 giverAgi = giverStats->agi;
                        giverPart.mMaxValue = 50;
                        giverPart.mValue = pct * 100 / giverAgi;
                    }
                    message = 5; voice = 7;
                    break;
                }
                case 3: {
                    targetPart.mId = cf::BATTLE_STATUS_ETH_DOWN;
                    targetPart.mValue = 10;
                    giverPart.mId = cf::BATTLE_STATUS_ETH_UP;
                    {
                        cf::CActorStats* targetStats = target->getTableStats();
                        s32 pct = ml::math::round(0.1f * targetStats->eth);
                        cf::CActorStats* giverStats = giver->getTableStats();
                        s32 giverEth = giverStats->eth;
                        giverPart.mMaxValue = 50;
                        giverPart.mValue = pct * 100 / giverEth;
                    }
                    message = 6; voice = 6;
                    break;
                }
                }
                if (targetPart.mId != 0) {
                    if (!applyBattleEvent(giver, target, &targetPart, move)) return 0;
                    if (!applyBattleEvent(giver, giver, &giverPart, move)) return 0;
                }
                break;
            }
            }
            // The three best results are an item. When none can be stolen one of the effects comes
            // instead.
            if (itemDrop != 0) {
                if (!CItemFour::stealItem(itemDrop, target->mDataIndex)) {
                    chosen = 5;
                    continue;
                }
                message = 0;
            }
            CUICfManager::createBattleMessageMenu((u8)message);
            CCharVoiceMan::enqueueRandomArtsVoice(giver, voice);
            return 1;
        }
    }

    case cf::BATTLE_STATUS_DISTRACT: {
        evt->mGroup = evt->mId;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        if (target->isStatusActive(cf::BATTLE_STATUS_AIM_AT_ONE)) {
            cf::CAttackParam* arts = move->mArts;
            s32 artsVal = arts->getArtsLevel();
            s32 rate = artsVal * 5 + 50;
            if (giver->getTensionLevel() == TENSION_LOW) rate -= 25;
            if (giver->getTensionLevel() == TENSION_LOWEST) rate = 0;
            if (ml::math::mtRand(100) < rate) {
                target->clearStatusId(cf::BATTLE_STATUS_AIM_AT_ONE);
            }
        }
        cf::CBattleStateEntry part = *evt;
        part.mId = cf::BATTLE_STATUS_ACT_FAIL;
        part.mValue = giver->mObjectId;
        if (!applyBattleEvent(giver, target, &part, move)) return 0;
        break;
    }

    case cf::BATTLE_STATUS_DAMAGE_BY_DEBUFFS: {
        for (s32 i = 0; i < 0x20; i++) {
            cf::CBattleStateEntry* item = target->getDebuffEntry(i);
            if (!isHeldStatus(item->mGroup)) {
                if (!(item->mSource & (cf::CBattleStateEntry::SOURCE_SELF_EVENT | cf::CBattleStateEntry::SOURCE_GEM | cf::CBattleStateEntry::SOURCE_GEM_ATTACK))) {
                    target->removeStatusEntry(item);
                }
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_SPAWN_ELEMENT: {
        s32 element = CPcEffect07::spawnLast();
        if (element < 0) return 0;
        if (ml::math::mtRand(100) < evt->mValue) {
            CPcEffect07::spawnLast();
        }
        s32 elements[6] = { cf::ELEMENT_ELECTRIC, cf::ELEMENT_FIRE, cf::ELEMENT_ICE, cf::ELEMENT_WIND, cf::ELEMENT_EARTH,
            cf::ELEMENT_WATER };
        s32 eventTypes[6] = { cf::BATTLE_STATUS_ELEMENT_AURA_ELECTRIC, cf::BATTLE_STATUS_ELEMENT_AURA_FIRE,
            cf::BATTLE_STATUS_ELEMENT_AURA_ICE, cf::BATTLE_STATUS_ELEMENT_AURA_WIND, cf::BATTLE_STATUS_ELEMENT_AURA_EARTH,
            cf::BATTLE_STATUS_ELEMENT_AURA_WATER };
        cf::CBattleStateEntry part;
        memset(&part, 0, sizeof(part));
        part.mGiverId = giver->mObjectId;
        for (s32 i = 0; i < 6; i++) {
            if (element != elements[i]) continue;
            if (giver->isStatusActive(eventTypes[i])) break;
            for (s32 idx = 0; idx <= 1; idx++) {
                for (s32 slot = 0; slot < 8; slot++) {
                    cf::CArtsParam* artsParam = giver->getArtsSet()->getArtsParamRC2(idx, slot);
                    if ((int)artsParam->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_AURA &&
                        element == artsParam->mElem) {
                        part.mId = eventTypes[i];
                        part.mValue = artsParam->getStatusValue();
                        part.mValue2 =
                                     artsParam->mStVal2;
                        cf::CBattleManager::spInstance->applyBattleEvent(giver, target, &part, nullptr);
                        break;
                    }
                }
            }
            break;
        }
        return 1;
    }

    case cf::BATTLE_STATUS_CURE_AND_REGENERATE: {
        for (s32 i = 0; i < 0x20; i++) {
            cf::CBattleStateEntry* item = target->getDebuffEntry(i);
            if (!isHeldStatus(item->mGroup)) {
                if (!(item->mSource & (cf::CBattleStateEntry::SOURCE_SELF_EVENT | cf::CBattleStateEntry::SOURCE_GEM | cf::CBattleStateEntry::SOURCE_GEM_ATTACK))) {
                    target->removeStatusEntry(item);
                }
            }
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        part.mId = cf::BATTLE_STATUS_REGENERATION;
        applyBattleEvent(giver, target, &part, move);
        break;
    }

    case cf::BATTLE_STATUS_BERSERK: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        part.mId = cf::BATTLE_STATUS_ATTACK_SPEED_UP;
        applyBattleEvent(giver, target, &part, move);
        part.mId = cf::BATTLE_STATUS_DOUBLE_ATTACK_UP;
        part.mValue = 25;
        applyBattleEvent(giver, target, &part, move);
        part.mId = cf::BATTLE_STATUS_PHYS_RESIST_DOWN;
        part.mValue = 25;
        applyBattleEvent(giver, target, &part, move);
        break;
    }

    case cf::BATTLE_STATUS_DUEL_CRITICAL: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry giverPart = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        cf::CBattleStateEntry targetPart = *evt;
        targetPart.mId = cf::BATTLE_STATUS_TARGET_LOCK;
        targetPart.mValue = giver->mObjectId;
        if (!applyBattleEvent(giver, target, &targetPart, move)) return 0;
        target->mImpl->changeTarget(giver->mObjectId);
        giverPart.mId = cf::BATTLE_STATUS_CRIT_RATE_UP;
        giverPart.mValue = 0x32;
        applyBattleEvent(giver, giver, &giverPart, move);
        giverPart.mId = cf::BATTLE_STATUS_TP_ON_HIT;
        giverPart.mValue = 5;
        applyBattleEvent(giver, giver, &giverPart, move);
        giverPart.mId = cf::BATTLE_STATUS_TARGET_LOCK;
        giverPart.mValue = target->mObjectId;
        giverPart.mFlags |= cf::CBattleStateEntry::FLAG_SILENT;
        applyBattleEvent(giver, giver, &giverPart, move);
        target = giver;
        break;
    }

    case cf::BATTLE_STATUS_STEAL_ETH: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        part.mFlags |= cf::CBattleStateEntry::FLAG_SHOW_IN_GROUP;
        part.mId = cf::BATTLE_STATUS_ETH_DOWN;
        if (!applyBattleEvent(giver, target, &part, move)) return 0;
        part.mId = cf::BATTLE_STATUS_ETH_UP;
        cf::CBattleStateEntry* entry = giver->matchStatusEntry(cf::BATTLE_STATUS_ETH_UP, part.mGiverId, part.mSourceKey, 0);
        if (entry != nullptr) {
            entry->mValue += 5;
            entry->mTimeLeft = evt->mTimeLeft;
            break;
        }
        applyBattleEvent(giver, giver, &part, move);
        break;
    }

    case cf::BATTLE_STATUS_STEAL_STR: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry part = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        part.mFlags |= cf::CBattleStateEntry::FLAG_SHOW_IN_GROUP;
        part.mId = cf::BATTLE_STATUS_STR_DOWN;
        if (!applyBattleEvent(giver, target, &part, move)) return 0;
        part.mId = cf::BATTLE_STATUS_STR_UP;
        cf::CBattleStateEntry* entry = giver->matchStatusEntry(cf::BATTLE_STATUS_STR_UP, part.mGiverId, part.mSourceKey, 0);
        if (entry != nullptr) {
            entry->mValue += 5;
            entry->mTimeLeft = evt->mTimeLeft;
            break;
        }
        applyBattleEvent(giver, giver, &part, move);
        break;
    }

    case cf::BATTLE_STATUS_REMOVE_ALL: {
        u16 tgtId;
        for (s32 i = 0; i < 0x20; i++) {
            if (!isHeldStatus(target->getBuffEntry(i)->mGroup)) {
                if (move != nullptr) {
                    tgtId = move->mSerial;
                    u16 ownerId = target->getBuffEntry(i)->mMoveSerial;
                    if (ownerId == tgtId) continue;
                }
                target->clearStatusId(target->getBuffEntry(i)->mId);
            }
        }
        for (s32 i = 0; i < 0x20; i++) {
            if (!isHeldStatus(target->getDebuffEntry(i)->mGroup)) {
                if (move != nullptr) {
                    tgtId = move->mSerial;
                    u16 ownerId = target->getDebuffEntry(i)->mMoveSerial;
                    if (ownerId == tgtId) continue;
                }
                target->clearStatusId(target->getDebuffEntry(i)->mId);
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_NO_REACTION: {
        if (giver != nullptr) {
            if ((giver->mKindFlags & cf::CfObject::KIND_PC) && (giver->mDataIndex == cf::CHARA_REYN)) {
                if (giver->isStatusActive(cf::BATTLE_STATUS_NO_REACTION)) {
                    giver->clearStatusId(cf::BATTLE_STATUS_NO_REACTION);
                    return 0;
                }
            }
        }
        break;
    }

    default:
        break;
    }

    // What every event has in common.

    // A held status can come with regeneration.
    if (isHeldStatus(evt->mId)) {
        cf::CBattleStateEntry* regeneration = target->findStatusEntry(cf::BATTLE_STATUS_HELD_REGENERATION);
        if (regeneration != nullptr) {
            cf::CBattleStateEntry tailEvent = *evt;
            tailEvent.mId = cf::BATTLE_STATUS_REGENERATION;
            tailEvent.mGiverId = target->mObjectId;
            tailEvent.mSourceKey = 0x90;
            tailEvent.mValue = regeneration->mValue;
            tailEvent.mValue2 = 0;
            tailEvent.mInterval = 2.0f;
            tailEvent.mFlags |= regeneration->mFlags;
            applyBattleEvent(giver, target, &tailEvent, move);
        }
    }

    // Good statuses can last longer on the target.
    if (giver != nullptr) {
        if (isBuffStatus(evt->mId)) {
            cf::CBattleStateEntry* longer = target->findStatusEntry(cf::BATTLE_STATUS_BUFF_LONGER);
            if (longer != nullptr) {
                if (evt->mSource == cf::CBattleStateEntry::SOURCE_STATUS) {
                    s32 percent = longer->mValue;
                    evt->mTimeLeft *= (1.0f + (f32)percent / 100.0f);
                }
            }
        }
    }

    // Bad statuses can last longer from this giver.
    if (giver != nullptr) {
        if (isDebuffStatus(evt->mId)) {
            cf::CBattleStateEntry* longer = giver->findStatusEntry(cf::BATTLE_STATUS_DEBUFF_LONGER);
            if (longer != nullptr) {
                if (evt->mSource == cf::CBattleStateEntry::SOURCE_STATUS) {
                    s32 percent = longer->mValue;
                    evt->mTimeLeft *= (1.0f + (f32)percent / 100.0f);
                }
            }
        }
    }

    // The actor takes the status.
    target->enterStatusEntry(evt);

    return 1;
}

// The target is immune: marks the move and shows it. Always returns 0.
s32 cf::CBattleManager::markImmune(cf::CfObjectActor* actor, cf::CBattleStateEntry* evt, cf::CActorMove* move) {
    if (move != nullptr) {
        u32* flags = &move->mFlags[0].flags;
        *flags = *flags | cf::CActorMove::RESULT_SET | cf::CActorMove::RESULT_IMMUNE;
    }

    u32 evtFlags = evt->mFlags;
    if (evtFlags & cf::CBattleStateEntry::FLAG_SILENT) return 0;
    if (evtFlags & cf::CBattleStateEntry::FLAG_HIDE_FAILURE) return 0;

    cf::CAttackParam* arts = (move != nullptr) ? move->mArts : nullptr;
    if (arts == nullptr || (s32)arts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_EFFECT) {
        CMenuBattleDamage::setCritical(0);
        CMenuBattleDamage::setShowEfctPic(0);
        CMenuBattleDamage::setAsteriskNum(0);
        CMenuBattleDamage::setDamageType(cf::DAMAGE_TYPE_ONLY_IMMUNE);
        CMenuBattleDamage::setDamageDir(0);
        CMenuBattleDamage::showNumber(actor->mObjectId, 0);
    }
    return 0;
}

// The target has resisted: marks the move and shows it, except for follow-up events.
// Always returns 0.
s32 cf::CBattleManager::markResisted(cf::CfObjectActor* actor, cf::CBattleStateEntry* evt, cf::CActorMove* move) {
    if (move != nullptr) {
        u32* flags = &move->mFlags[0].flags;
        *flags = *flags | cf::CActorMove::RESULT_SET | cf::CActorMove::RESULT_STATUS_RESISTED;

        if (*flags & cf::CActorMove::RESULT_IMMUNE) return 0;
    }

    u32 evtFlags = evt->mFlags;
    if (evtFlags & cf::CBattleStateEntry::FLAG_SILENT) return 0;
    if (evtFlags & cf::CBattleStateEntry::FLAG_HIDE_FAILURE) return 0;

    // A follow-up event shows nothing.
    if (evt->mGroup == 0 || (evtFlags & (cf::CBattleStateEntry::FLAG_GROUP_MAIN | cf::CBattleStateEntry::FLAG_SHOW_IN_GROUP)) != 0) {
        cf::CAttackParam* arts = (move != nullptr) ? move->mArts : nullptr;
        if (arts == nullptr || (s32)arts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_EFFECT) {
            CMenuBattleDamage::setCritical(0);
            CMenuBattleDamage::setShowEfctPic(0);
            CMenuBattleDamage::setAsteriskNum(0);
            CMenuBattleDamage::setDamageType(cf::DAMAGE_TYPE_ONLY_RESISTED);
            CMenuBattleDamage::setDamageDir(0);
            CMenuBattleDamage::showNumber(actor->mObjectId, 0);
        }
    }

    return 0;
}

// Gives the actor a status without a time limit.
void cf::CBattleManager::giveEndlessStatus(cf::CfObjectActor* actor, u16 id) {
    cf::CBattleStateEntry buf;
    std::memset(&buf, 0, sizeof(buf));
    buf.mId = id;
    buf.mFlags |= cf::CBattleStateEntry::FLAG_NO_TIME_LIMIT;
    applyBattleEvent(nullptr, actor, &buf, nullptr);
}

void cf::CBattleManager::clearActorStatus(cf::CfObjectActor* actor, u32 id) {
    actor->clearStatusId(id);
}

void cf::CBattleManager::applyTensionEvent(cf::CfObjectActor* actor, cf::CfObjectActor* other, TensionEvent event, s32 bonus) {
    s32 who = sTensionEvents[event].mWho;
    s32 amount = sTensionEvents[event].mAmount;
    s32 level = -1;

    if (amount == 999) {
        level = TENSION_HIGHEST;
        amount = 0;
    }

    amount += bonus;

    if (sTensionEvents[event].mAffinityBonus != 0) {
        s32 affinity = cf::CfGameManager::getAffinity(
            actor->mDataIndex,
            other->mDataIndex);
        if (affinity != -1) {
            amount += (affinity / 1000) * sTensionEvents[event].mAffinityBonus;
        }
    }

    if (who == 0) {
        if (level != -1) {
            actor->setTensionLevel(level);
            actor->setTensionValue(amount);
        } else {
            actor->addTension(amount);
        }
    } else if (who == 1) {
        if (level != -1) {
            other->setTensionLevel(level);
            other->setTensionValue(amount);
        } else {
            other->addTension(amount);
        }
    } else if (who == 2) {
        if (level != -1) {
            actor->setTensionLevel(level);
            actor->setTensionValue(amount);
        } else {
            actor->addTension(amount);
        }

        if (level != -1) {
            other->setTensionLevel(level);
            other->setTensionValue(amount);
        } else {
            other->addTension(amount);
        }
    } else {
        for (reslist<cf::CfObjectActor*>::iterator it = mPartyActors.begin(); it != mPartyActors.end(); ++it) {
            cf::CfObjectActor* member = *it;
            if (level != -1) {
                member->setTensionLevel(level);
                member->setTensionValue(amount);
            } else {
                member->addTension(amount);
            }
        }
    }
}

void cf::CBattleManager::setObserving(u32 enable) {
    setFlag(BATTLE_FLAG_COUNTS_DEFEATS, enable);
    if (enable != 0) {
        std::memset(&mDefeats, 0, sizeof(cf::DefeatCounts));
    }
}

// Counts one more for the key. A new key takes the first empty slot.
void cf::CBattleManager::countDefeat(s32 key) {
    if (!checkFlag(BATTLE_FLAG_COUNTS_DEFEATS)) return;

    cf::DefeatCount* slot = mDefeats.mCounts;
    s32 best = -1;

    for (s32 i = 0; i < 32; i++) {
        if (slot->key == key) {
            slot->count++;
            return;
        }
        if (slot->key == 0 && best < 0) {
            best = i;
        }
        slot++;
    }

    if (best == -1) return;
    cf::DefeatCount* chosen = &mDefeats.mCounts[best];
    chosen->key = key;
    chosen->count++;
}

// How often the key was counted.
int cf::CBattleManager::getDefeatCount(int key) {
    const DefeatCount* item = mDefeats.mCounts;
    for (int i = 0; i < 32; ++i) {
        if (item->key == key) return item->count;
        item++;
    }
    return 0;
}

// Whether an enemy of this kind (mNamed) takes part in the battle, or, when there is no enemy, is
// aimed at by someone who does.
s32 cf::CBattleManager::hasNamedEnemy(s32 named) {
    for (reslist<cf::CfObjectActor*>::iterator it = mEnemyActors.begin(); it != mEnemyActors.end(); ++it) {
        cf::CfObjectActor* enemy = *it;
        if (enemy->mNamed == named)
            return 1;
    }

    if (mEnemyActors.size() == 0) {
        for (reslist<cf::CfObjectActor*>::iterator it = mActors.begin(); it != mActors.end(); ++it) {
            cf::CfObjectActor* actor = *it;
            s32 vresult = actor->getTargetId();
            if (vresult != 0) {
                cf::CfObjectActor* found =
                    getObjectActor(findObjectById(vresult));
                if (found != nullptr && (found->mKindFlags & cf::CfObject::KIND_ENE) &&
                    found->mNamed == named) {
                    return 1;
                }
            }
        }
    }

    return 0;
}

void cf::CBattleManager::startVoiceEvent() {
    clearFlags(BATTLE_FLAG_VOICE_EVENT);
    gmGameFlags |= GAME_FLAG_VOICE_EVENT;
}

void cf::CBattleManager::endVoiceEvent() {
    clearFlags(BATTLE_FLAG_VOICE_EVENT);
    gmGameFlags &= ~GAME_FLAG_VOICE_EVENT;
}

// Has every enemy removed with the next update of the object list.
void cf::CBattleManager::removeEnemies() {
    for (reslist<cf::CfObjectActor*>::iterator it = mEnemyActors.begin(); it != mEnemyActors.end(); ++it) {
        (*it)->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
    }
}

// Ends the battle for a script: its enemies count as defeated and are removed, the party breaks off.
void cf::CBattleManager::endBattle() {
    mChain.discardVoice();

    resetPartyAfterBattle();

    {
        for (reslist<cf::CfObjectActor*>::iterator it = mEnemyActors.begin(); it != mEnemyActors.end(); ++it) {
            cf::CfObjectActor* actor = *it;
            actor->mObjectFlags |= cf::CfObject::OBJ_REMOVE;

            {
                cf::CfObjectEne* result = getObjectEne(actor);
                if (result != nullptr) {
                    result->mLoadFlags |= cf::CfObject::LOAD_DEFEATED;
                    CfPopManager::defeatEnemy(result, 0, 0);
                }
            }
        }
    }

    for (reslist<cf::CfObjectActor*>::iterator it = mPartyActors.begin(); it != mPartyActors.end(); ++it) {
        (*it)->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
    }
}

// No enemy is left: hands out the items stolen from them, unless the game is busy.
void cf::CBattleManager::onEnemiesGone() {
    if (sStolenItems.mCount == 0) return;

    if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_MAP_JUMP)) {
        if (!cf::CfGameManager::getInstance()->isEventBusy()) {
            if (!cf::CfGameManager::getInstance()->isEventRunning()) {
                {
                    CfEnumListHolder holder;
                    cf::CfObjEnumList* list = holder.get();
                    list->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);

                    list = holder.get();
                    if (list->mObjList.mCount != 0) {
                        CUIWindowManager::createGetItemMulti(&sStolenItems, 0);

                        CItemFour::clearStolenItems();

                        for (int i = 0; i < 3; i++) {
                            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
                            if (player != nullptr) {
                                if (player->mDataIndex == cf::CHARA_RIKI) {
                                    cf::CfObjectActor* action = getObjectActor(player);
                                    CCharVoiceMan::enqueueItemVoice(action);
                                    break;
                                }
                            }
                        }
                    } else {
                        CItemFour::clearStolenItems();
                    }
                }
                return;
            }
        }
    }
    CItemFour::clearStolenItems();
}

void cf::CBattleManager::resetStateMask() {
    mFlags = 0;
}
