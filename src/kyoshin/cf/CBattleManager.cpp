#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/menu/CMenuBattleDamage.hpp"
#include "kyoshin/cf/CPartyGauge.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/chain/CChain.hpp"
#include "kyoshin/cf/CBattleManagerImports.hpp"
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
#include "kyoshin/cf/CfCamSymbols.hpp"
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
#include "kyoshin/cf/CVisionSub.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/action/CActInput.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

// The vision's default state, which initBattleActorState compares against.
cf::CVision::StateFunc sVisionResetWindows = &cf::CVision::runResetWindows;

// Tension and score changes: the selector picks the actors, the value 999 means "back to
// state 4" and the last byte is a percentage.
static const BattleTableEntry sBattleEventTable[28] = {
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

// Rate bonus per tension level.
static inline f32 getStatusCountRate(cf::CfObjectActor* actor) {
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

// Critical rate bonus per tension level.
static const s16 sCritRateByStatusCount[6] = {-20, -10, 0, 15, 30, 0};

// Chance per tension level of the extra damage in emitBattleMoveEvents.
static const s16 sStatusCountTable[6] = {0, 0, 10, 15, 30, 0};

namespace cf {
CBattleManager* cf::CBattleManager::spInstance = nullptr;
}

#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/CSysWinBuff.hpp"
#include "kyoshin/Award.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/CFlagBuffer.hpp"

namespace cf {
void applyBattleDamage(CfObjectActor* attacker, CfObjectActor* target);
}

s32 findFreeBattleSlot(cf::CActorMove* obj);

// Once the battle lists are empty, sets every battle actor up again and resets its battle
// status and status counter.
static inline void resetEnumeratedBattleActors() {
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

static inline s32 hasStatus(cf::CfObjectActor* o, int id) {
    u32 sid = getStatusId(o);
    return testActorStatus(o, &sid, id);
}

static inline void installSlot(cf::CfObjectActor* obj, cf::CfObjectActor* src, u8 typeByte) {
    cf::CAIActionSlot slot;
    slot.mTargetId = src->mObjectId;
    slot.entry.mType = typeByte;
    slot.entry.mRate = 0x64;
    slot.mArtsSlot = -1;
    slot.mDelay = 0.0f;
    slot.entry.flags = 0;
    slot.entry.mTarget = cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
    obj->ringPrepend(&slot);
}

// Resist bit for an effect category.
static inline u8 resistMask(const cf::CActorStats* bs, int idx, u8 mask) {
    return bs->elemTol.mEntries[idx].mBits & mask;
}

static inline bool resistBit(const cf::CActorStats* bs, int idx, int cat) {
    switch (cat) {
    case 1: case 2: case 3: return resistMask(bs, idx, 0x80) != 0;
    case cf::ELEMENT_FIRE: return resistMask(bs, idx, 0x01) != 0;
    case cf::ELEMENT_WATER: return resistMask(bs, idx, 0x02) != 0;
    case cf::ELEMENT_ELECTRIC: return resistMask(bs, idx, 0x04) != 0;
    case cf::ELEMENT_ICE: return resistMask(bs, idx, 0x08) != 0;
    case cf::ELEMENT_WIND: return resistMask(bs, idx, 0x10) != 0;
    case cf::ELEMENT_EARTH: return resistMask(bs, idx, 0x20) != 0;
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
        if (value16(bs, cat) >= threshold) return 1;
        return resistBit(bs, idx, cat);
    }
}

// Weakness check: categories 1 to 3 use the nullify bit, 4 to 9 are weak when their
// resistance value is negative or their weakness bit is set.
static inline int weakCheck(const cf::CActorStats* bs, int cat) {
    switch (cat) {
    case 1: case 2: case 3:
        return resistBit(bs, 2, cat);
    case cf::ELEMENT_NONE:
        return 0;
    default:
        if (value16(bs, cat) < 0) return 1;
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
    // Plays the attack sound of a move that has hit.
    void applyBattleDamage(CfObjectActor* attacker, CfObjectActor* target){
        CActorMove* move = attacker->getMove();

        if(move->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED){
            CfSoundMan::playActorSound(0, 0x192, 0, 0, 0.6f);
            CfSoundMan::playActorSound(0, 0x191, 0, 0, 0.6f);
        }else if(move->mFlags[0].flags & cf::CActorMove::RESULT_ARTS_GUARDED){
            CfSoundMan::playActorSound(0, 0x1C5, 0, 0, 0.6f);
        }else{
            cf::CAttackParam* sub = move->mArts;

            if(sub != nullptr){
                if(sub->mFlags & CActorMove::FLAG_BIT_24){
                    if((s32)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED ||
                    (s32)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED){
                        if(!(sub->mFlags & CActorMove::FLAG_BIT_9)){
                            CfSoundMan::playActorSound(0, 0x1B4, 0, 0, 0.6f);
                            return;
                        }
                    }else if(!(sub->mFlags & CActorMove::FLAG_BIT_9)){
                        CfSoundMan::playActorSound(0, 0x1B5, 0, 0, 0.6f);
                        return;
                    }
                }else if((sub->mFlags & CActorMove::FLAG_BIT_25)
                && !(sub->mFlags & CActorMove::FLAG_BIT_9)){
                    CfSoundMan::playActorSound(0, 0x1B5, 0, 0, 0.6f);
                    return;
                }
                
                u16 type = sub->mElem;
                if((s32)type == 1){
                    if(sub->mFlags & CActorMove::FLAG_BIT_8){
                        CfSoundMan::playActorSound(0, 0x1AF, 0, 0, 0.6f);
                    }else{
                        if(target != nullptr && (target->mKindFlags & cf::CfObject::KIND_PC)){
                            cf::CtrlObjectParamEntry* arts = CtrlObjectParamWork::getCharEntry(target->mDataIndex);
                            arts->equip.getStats(1);
                        }

                        if((s32)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED ||
                        (s32)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED){
                            CfSoundMan::playActorSound(0, 0x1AE, 0, 0, 0.6f);
                        }else{
                            CfSoundMan::playActorSound(0, 0x1AD, 0, 0, 0.6f);
                        }
                    }
                }else if((s32)type == 2){
                    if(sub->mFlags & CActorMove::FLAG_BIT_8){
                        CfSoundMan::playActorSound(0, 0x1AC, 0, 0, 0.6f);
                    }else{
                        if(target != nullptr && (target->mKindFlags & cf::CfObject::KIND_PC)){
                            cf::CtrlObjectParamEntry* arts = CtrlObjectParamWork::getCharEntry(target->mDataIndex);
                            arts->equip.getStats(1);
                        }

                        if((s32)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED ||
                        (s32)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED){
                            CfSoundMan::playActorSound(0, 0x1AB, 0, 0, 0.6f);
                        }else{
                            CfSoundMan::playActorSound(0, 0x1AA, 0, 0, 0.6f);
                        }
                    }
                }else{
                    u32 soundId = sAttackSoundIdTable[type];
                    CfSoundMan::playActorSound(0, soundId, 0, 0, 0.6f);
                }
            }
        }
    }
}

// A move block is free when it is not in use, or when the move it came from has no
// participant left and the block's first participant is itself.
s32 findFreeBattleSlot(cf::CActorMove* obj) {
    s32 result = 0;
    if ((obj->mFlags[1].flags & cf::CActorMove::MOVE_SPREAD) == 0) {
        result = 1;
    } else {
        cf::CActorMove* parent = obj->mParent;
        if (parent != nullptr) {
            if (!parent->hasTargetInList() || findObjectById(parent->mTargetId) == nullptr) {
                // The first participant decides: the block is free when it is the block
                // itself.
                for (s32 j = 0; j < 16; j++) {
                    if (obj->mTargetIds[j] != 0) {
                        u32 id = obj->mTargetIds[j];
                        if (id == obj->mTargetId) {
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

// Sums the damage and healing changes of the status effects. Never below 0.
f32 applyBattleStatusRate(cf::CfObjectActor* obj, cf::CActorMove* targetData) {
    if (obj == nullptr || targetData == nullptr) return 1.0f;

    f32 result = 1.0f;
    u32 targetFlags = targetData->mFlags[1].flags;
    s32 stackVal;

    if (targetFlags & cf::CActorMove::MOVE_ATTACK) {
        if (obj->isStatusActive(0xB4)) {
            cf::CBattleStateEntry* entry = obj->findStatusEntry(0xB4);
            result -= 0.01f * (f32)entry->mValue;
        }
    } else if (targetFlags & (cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_TALENT_ARTS)) {
        if (obj->isStatusActive(0xB5)) {
            cf::CBattleStateEntry* entry = obj->findStatusEntry(0xB5);
            result -= 0.01f * (f32)entry->mValue;
        }
    }

    if (obj->isStatusActive(0xB3)) {
        cf::CBattleStateEntry* entry = obj->findStatusEntry(0xB3);
        result += 0.01f * (f32)entry->mValue;
    }

    if (obj->isStatusActive(0xB6)) {
        cf::CBattleStateEntry* entry = obj->findStatusEntry(0xB6);
        result -= 0.01f * (f32)entry->mValue;
    }

    if (obj->getStatusTable() != nullptr) {
        if (targetData->mFlags[1].flags & (cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_TALENT_ARTS)) {
            if (obj->getStatusTable()->GetSum(0x64, &stackVal)) {
                result -= 0.01f * (f32)stackVal;
            }
        }

        if (targetData->mDamage > 0.0f) {
            if (obj->getStatusTable()->GetSum(0x6F, &stackVal)) {
                result += 0.01f * (f32)stackVal;
            }
        }

        if (obj->getStatusTable()->GetSum(0x71, &stackVal)) {
            if (obj->mHeldStatusId != 0) {
                result -= 0.01f * (f32)stackVal;
            }
        }

        if (obj->getStatusTable()->GetSum(0x70, &stackVal)) {
            if (obj->mActorFlags & cf::CActorParam::ACTOR_FLAG_UNARMOURED) {
                result += 0.01f * (f32)stackVal;
            }
        }
    }

    if (result < 0.0f) result = 0.0f;
    return result;
}

// Calculates the cumulative damage multiplier from status / chain / arts bonuses.
float cf::CBattleManager::calcBattleDamage(cf::CfObjectActor* obj, cf::CfObjectActor* target,
                                           cf::CActorMove* source) {
    float result = 1.0f;
    s32 v;
    cf::CAttackParam* src;

    // The art used, if there is a move.
    if (source != nullptr) {
        src = source->mArts;
    } else {
        src = nullptr;
    }

    // Bonuses of the target.
    if (target != nullptr) {
        if (target->isStatusActive(cf::BATTLE_STATUS_NATURAL_RECOVERY_UP) != 0) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_NATURAL_RECOVERY_UP);
            result += 0.01f * (f32)entry->mValue;
        } else if (target->isStatusActive(cf::BATTLE_STATUS_NATURAL_RECOVERY_DOWN) != 0) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_NATURAL_RECOVERY_DOWN);
            result += 0.01f * (f32)entry->mValue;
        }

        if (target->getStatusTable() != nullptr && src != nullptr &&
            (src->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS) && artsCategory(src) == 3) {
            if (target->getStatusTable()->GetSum(0x3e, &v) != 0) {
                result += 0.01f * (f32)v;
            }
        }
    }

    // Bonuses of the attacker.
    if (obj != nullptr) {
        // Chain bonus when the art is a chain art or there is none.
        if (src == nullptr || artsCategory(src) == 3) {
            if (cf::CBattleManager::spInstance->mChain.HasMemberEntry(obj) != 0) {
                result += cf::CBattleManager::spInstance->mChain.mChainCombo.mGauge.mVal1;
            }
        }

        if (obj->getStatusTable() != nullptr) {
            if (src != nullptr && (src->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS) && artsCategory(src) == 3) {
                if (obj->getStatusTable()->GetSum(0x3d, &v) != 0) {
                    result += 0.01f * (f32)v;
                }
            }

            if (src != nullptr && (src->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS) && artsElem(src) == 5) {
                if (obj->getStatusTable()->GetSum(0x42, &v) != 0) {
                    result += 0.01f * (f32)v;
                }
            }

            // Bonus of status value 0x3f, unless the target's flags or hit rate rule it
            // out.
            if (src != nullptr && (src->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS)) {
                if (obj->getStatusTable()->GetSum(0x3f, &v) != 0 &&
                    target != nullptr &&
                    obj->isSameSide(target) != 0 &&
                    target->getHpRatio() < 0.5f) {
                    result += 0.01f * (f32)v;
                }
            }
        }
    }

    return result;
}

namespace cf {
    CBattleManager::CBattleManager() : mFlags(0) {
        mtl::ALLOC_HANDLE heapIndex = CWorkThreadSystem::getWorkMem();
        mActorList1.reserve(heapIndex, 64);
        mActorList2.reserve(heapIndex, 8);
        mActorList3.reserve(heapIndex, 56);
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
        mActorList1.clear();
        mActorList2.clear();
        mActorList3.clear();
        mVision.reset();
        mArtsCombo.reset();
        mChain.reset();
        mChainState.reset();
        mSuddenCommu.resetPairingState();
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

    mVision.driveRingFx();
    mPartyGauge.tickDecay();
    mArtsCombo.updateTimer();
    mChain.UpdatePerFrame();
    mChainState.update();
    mSuddenCommu.driveFrame();
    emptyStubB20(&mSuddenCommu.unk28);
    pollAwardBattleEnd();

    if (mTimeScaleLeft > 0.0f) {
        mTimeScaleLeft -= delta;
        if (mTimeScaleLeft < 0.0f) {
            resetTimeScale();
        } else {
            applyTimeScale(mTimeScale, mTimeScaleTargets);
        }
    }

    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) == 0) {
        // Once per second, drops actors that left the field and unregisters a dead one.
        // One per pass: unregistering changes the list.
        mVision.mCleanUpTimer += delta;
        if (mVision.mCleanUpTimer >= 1.0f) {
            for (reslist<cf::CfObjectActor*>::iterator it = mActorList1.begin(); it != mActorList1.end(); ++it) {
                cf::CfObjectActor* obj = *it;
                if (cf::CfGameManager::isObjectAlive(obj) == 0) {
                    mActorList1.remove(obj);
                    for (reslist<cf::CfObjectActor*>::iterator it = mActorList2.begin(); it != mActorList2.end(); ++it) {
                        cf::CfObjectActor* item = *it;
                        if (obj == item) {
                            mActorList2.remove(item);
                            break;
                        }
                    }
                    for (reslist<cf::CfObjectActor*>::iterator it = mActorList3.begin(); it != mActorList3.end(); ++it) {
                        cf::CfObjectActor* item = *it;
                        if (obj == item) {
                            mActorList3.remove(item);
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
        if(mActorList1.find(target) != mActorList1.end()){
            mActorList1.remove(target);
            mChain.NotifyStateChange(target);

            if(target->mKindFlags & cf::CfObject::KIND_PC){
                mActorList2.remove(target);
            }else{
                mActorList3.remove(target);
            }

            if(cf::CBattleManager::spInstance->mActorList3.size() != 0) return;
            onActorsEmpty();
            if(cf::CBattleManager::spInstance->mActorList1.size() != 0) return;

            for(int i = 0; i < 3; i++){
                cf::CfObjectActor* action = getObjectActor(cf::CfGameManager::getPlayer(i));
                if(action != nullptr){
                    endBattleStance(action);
                }
            }

            setFlag(BATTLE_FLAG_NO_ATTACK_YET, 1);
            gmPauseFlags &= ~PAUSE_FLAG_VISION_BGM;
            mChain.discardVoice();

            resetEnumeratedBattleActors();
        }
    }
}

void cf::CBattleManager::registerBattleActor(cf::CfObjectActor* actor) {
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) != 0) return;

    if (actor->mActorFlags & cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE) return;
    if (actor->mActorFlags & cf::CActorParam::ACTOR_FLAG_NOT_LISTED) return;

    if (mActorList1.find(actor) == mActorList1.end() && actor->isDead() == 0) {
        mActorList1.push_back(actor);
        mChain.addActor(actor);
        if (actor->mKindFlags & cf::CfObject::KIND_PC) {
            mActorList2.push_back(actor);
        } else {
            mActorList3.push_back(actor);
        }

        actor->mImpl->sweepReposition();
        broadcastHate(actor, 0, 0, 0, 0, 0);

        // Tells every battle event.
        for (reslist<cf::IBattleEvent*>::iterator it = mBattleEventList.begin(); it != mBattleEventList.end(); ++it) {
            (*it)->onActorRegister(actor);
        }

        // A solo (or empty) party resets the voice state.
        int count = getPartyActorCount();
        if (count <= 1 && (actor->mKindFlags & cf::CfObject::KIND_PC)) {
            CCharVoiceMan::resetAndAppend();
            resetAwardState();
            mSuddenCommu.resetPairTimer();
        }

        if (actor->mKindFlags & cf::CfObject::KIND_ENE) {
            static_cast<cf::CfObjectImplEne*>(actor->mImpl)->scanTimelineCount();
            CCharVoiceMan::latchPendingVoiceId(actor);
        }
    } else {
        actor->isDead();
    }
}

void cf::CBattleManager::unregisterBattleActor(cf::CfObjectActor* target) {
    if(cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) != 0) return;

    // Only actors that take part in the battle can be removed.
    if(mActorList1.find(target) != mActorList1.end()){
        mActorList1.remove(target);
        mChain.NotifyStateChange(target);

        if(target->mKindFlags & cf::CfObject::KIND_PC){
            mActorList2.remove(target);
        }else{
            mActorList3.remove(target);
        }
    }else{
        return;
    }

    target->mImpl->resetStateDriver();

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
    for (reslist<cf::CfObjectActor*>::iterator it = mActorList1.begin(); it != mActorList1.end(); ++it) {}

    if(cf::CBattleManager::spInstance->mActorList3.size() != 0) return;
    onActorsEmpty();
    if(!(target->mKindFlags & cf::CfObject::KIND_ENE)){
        if(cf::CBattleManager::spInstance->mActorList1.size() != 0) return;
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

    resetEnumeratedBattleActors();
}

// Whether the actor takes part in the battle.
bool cf::CBattleManager::isBattleMember(cf::CfObjectActor* actor) {
    return mActorList1.find(actor) != mActorList1.end();
}

void cf::CBattleManager::initBattleActorState(cf::CfObjectActor* actor, u32 param) {
    // Only while the vision is in its default state.
    if (mVision.isState(sVisionResetWindows)) {
        return;
    }

    if (mActorList1.find(actor) == mActorList1.end()) {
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

    CCharVoiceMan::checkAutoTalk(actor);
    mChain.StartArtsCombo(actor);
    dispatchBattleAI(actor, res, sub);

    // Kinds of objects to look for per target type of the art: column 0 for party
    // members, column 1 for everyone else.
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

        // Skill 0x77 raises the range of the art.
        s32 bonus;
        if (actor->getStatusTable() != nullptr &&
            actor->getStatusTable()->GetSum(0x77, &bonus) != 0 &&
            (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS) && 20.0f >= power && power >= 15.0f) {
            power += (f32)bonus;
            if (power > 25.0f) {
                power = 25.0f;
            }
        }

        // Doubled range for the flagged actors.
        if ((subObj->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS) && (actor->mKindFlags & cf::CfObject::KIND_ENE) &&
            subObj->mCast) {
            power *= 2.0f;
        }

        // Origin: the sample point 0x64, or else the actor's position, with the height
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
        if (cf::CBattleManager::spInstance->mChain.isActive()) {
            origin = *actor->getPosVector();
        }

        // Status 0x95 forces a cone with its own angle.
        if (!(subObj->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS)) {
            cf::CBattleStateEntry* entry = actor->findStatusEntry(0x95);
            if (entry != nullptr) {
                range = (f32)entry->mValue * ml::deg2rad;
                shape = cf::CAttackParam::ARTS_RANGE_TYPE_CONE;
            }
        }

        u32 filter = 8;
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
            holder.get()->rebuildByDistanceCone(&origin, filter, power, range, facing);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_CONE_REVERSE) {
            holder.get()->startEnumObjects(mask, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
            holder.get()->rebuildByDistanceCone(&origin, filter, power, range, facing + ml::pi);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_DUAL_CONE) {
            holder.get()->startEnumObjects(mask, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
            holder.get()->rebuildByDualCone(&origin, filter, power, range, facing + ml::pi / 2.0f,
                                            range, facing - ml::pi / 2.0f);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_RANGE) {
            holder.get()->startEnumObjects(mask, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
            holder.get()->filterInRange(&origin, filter, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_SWEEP) {
            holder.get()->startEnumObjects(mask, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
            range = (f32)subObj->mRangeVal / 100.0f;
            holder.get()->filterInSweep(&origin, power, range, facing, filter);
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

        // Records the participants that are not battle-locked.
        holder.get();
        std::memset(sub->mTargetIds, 0, sizeof(sub->mTargetIds));
        u32 i = 0;
        int n = 0;
        for (; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjectActor* o = getObjectActor(holder.get()->getObjectAt(i));
            if (o->isDead() == 0 &&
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
                if (actor->isStatusActive(0x12C)) {
                    cf::CBattleStateEntry* entry = actor->findStatusEntry(0x12C);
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
        actor->clearStatusId(0xEA);
    }

    if (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS) {
        if (actor->mKindFlags & cf::CfObject::KIND_PC) {
            if (subObj->mArtsId != 1) {
                CTaskGameEff::bindIndexedEffect(0x7A, static_cast<cf::CfObjectMove*>(actor));
                s32 voiceId = 0;
                if (actor->getStatusTable() != nullptr) {
                    cf::CActorParamStatusTable* skill2 = actor->getStatusTable();
                    skill2->GetSum(0x3B, &voiceId);
                }
                cf::CBattleManager::spInstance->applyTensionEvent(actor, nullptr, 0x0B, voiceId);
            }
        } else {
            if (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_TALENT) {
                CTaskGameEff::bindIndexedEffect(0x7D, static_cast<cf::CfObjectMove*>(actor));
            } else {
                CTaskGameEff::bindIndexedEffect(0x7C, static_cast<cf::CfObjectMove*>(actor));
            }
        }
        advanceAwardOwnerLadder(actor);
        CCharVoiceMan::enqueueFreqAndLevelVoice(actor);
    } else {
        CCharVoiceMan::enqueueDownedActorVoice(actor);
        if (sub->mFlags[1].flags & cf::CActorMove::MOVE_COUNTER) {
            CMenuBattleDamage::filterNotifyDamage(actor->mObjectId, 2, 0x10);
        } else if (sub->mFlags[1].flags & cf::CActorMove::MOVE_DOUBLE_ATTACK) {
            CMenuBattleDamage::filterNotifyDamage(actor->mObjectId, 1, 0x10);
        }
    }

    if (actor->getStatusTable() != nullptr) {
        if (findFreeBattleSlot(sub) != 0) {
            cf::CActorParamStatusTable* skill3 = actor->getStatusTable();
            if (skill3->TestBit(0x3C) != 0) {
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

// Finishes one move against one enemy: rolls the dice, works out from which side the blow
// comes and passes the move on by its art type.
void cf::CBattleManager::dispatchBattleAI(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorMove* move) {
    if(enemy == nullptr) return;

    if(move->mFlags[1].flags & cf::CActorMove::MOVE_WORKED_OUT) return;

    // The dice of the move. Two flags fix the first and the fifth.
    for(int i = 0; i < 13; i++){
        if(move->mFlags[1].flags & cf::CActorMove::MOVE_ROLLED) continue;
        move->mRolls[i] = ml::math::mtRand(100);
        if(checkFlag(BATTLE_FLAG_ROLLS_99) != 0){
            if(i == 4 || i == 0) move->mRolls[i] = 0x63;
        }else if(checkFlag(BATTLE_FLAG_ROLLS_0) != 0){
            if(i == 4 || i == 0) move->mRolls[i] = 0;
        }
    }

    move->mFlags[1].flags |= cf::CActorMove::MOVE_ROLLED | cf::CActorMove::MOVE_SET;
    cf::CAttackParam* sub = move->mArts;
    if(sub == nullptr) return;

    // Bearing from the attacker to the enemy.
    ml::CVec3* objPos = actorPos(obj);
    ml::CVec3 diff = *actorPos(enemy) - *objPos;

    // Relative angle, wrapped into [-pi, pi).
    f32 angle;
    if(enemy->mKindFlags & cf::CfObject::KIND_PC){
        f32 bearing = nw4r::math::Atan2Rad(diff.x, diff.z);
        angle = bearing - enemy->getRotY();
        while(ml::pi <= angle) angle -= ml::tau;
        while(angle < -ml::pi) angle += ml::tau;
    }else{
        CActInput* input = enemy->getController();
        angle = relativeBearing(diff.x, diff.z, input->mMoveAngle);
        while(ml::pi <= angle) angle -= ml::tau;
        while(angle < -ml::pi) angle += ml::tau;
    }

    // From which side the blow comes.
    if(-halfHitRange(enemy) <= angle &&
       angle <= halfHitRange(enemy)){
        move->mFlags[0].flags |= cf::CActorMove::RESULT_BACK | cf::CActorMove::RESULT_SET;
    }else{
        if(sideConeMin(enemy) <= angle &&
           angle <= sideConeMax(enemy)){
            move->mFlags[0].flags |= cf::CActorMove::RESULT_SIDE | cf::CActorMove::RESULT_SET;
        }else{
            move->mFlags[0].flags |= cf::CActorMove::RESULT_FRONT | cf::CActorMove::RESULT_SET;
        }
    }

    switch(sub->mAtkType){
    case cf::CAttackParam::ARTS_ATK_TYPE_1:
    case cf::CAttackParam::ARTS_ATK_TYPE_2:
        setupBattleMove(obj, enemy, move);
        break;
    case cf::CAttackParam::ARTS_ATK_TYPE_3:
        handleBattleMoveEvent(obj, enemy, move);
        break;
    case cf::CAttackParam::ARTS_ATK_TYPE_4:
    case cf::CAttackParam::ARTS_ATK_TYPE_5:
    case cf::CAttackParam::ARTS_ATK_TYPE_6:
        handleMoveType45(obj, enemy, move);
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
            if ((s32)move->mRolls[12] >= e->mValue) {
                move->mFlags[0].flags |= cf::CActorMove::RESULT_KNOCK_BACK | cf::CActorMove::RESULT_SET;
            }
        } else {
            move->mFlags[0].flags |= cf::CActorMove::RESULT_KNOCK_BACK | cf::CActorMove::RESULT_SET;
        }
    }
}

// Sets up a move: resets its results, decides hit, evade and block, then runs the checks
// that set the knockback and launch flags before the damage is worked out.
void cf::CBattleManager::setupBattleMove(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorMove* move) {
    if (enemy == nullptr) return;

    move->mDamageRate = 1.0f;
    cf::CAttackParam* arts = move->mArts;
    move->mBaseDamage = 1.0f;
    move->mDamage = 0.0f;
    move->mAddedDamage = 0.0f;
    move->mFullDamage = 0.0f;

    if (obj->mKindFlags & cf::CfObject::KIND_PC) {
        if (move->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) {
            mArtsCombo.countArts(obj);
        }
    }

    if (arts->mFlags & cf::CAttackParam::ARTS_FLAG_ALWAYS_HITS) {
        move->mFlags[0].flags |= cf::CActorMove::RESULT_HIT | cf::CActorMove::RESULT_SET;
    } else {
        prepareBattleMove(obj, enemy, move);
    }

    if (mChain.HasMemberEntry(obj) != 0) {
        move->mFlags[0].flags |= cf::CActorMove::RESULT_IN_CHAIN | cf::CActorMove::RESULT_SET;
    }

    if (move->mFlags[1].flags & cf::CActorMove::MOVE_GUARD_DONE) return;

    if ((move->mFlags[0].flags & cf::CActorMove::RESULT_HIT) && !(move->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) &&
        !(enemy->mActorFlags & cf::CActorParam::ACTOR_FLAG_IMMOBILE) &&
        enemy->getMoveSpeedRate() &&
        enemy->isStatusActive(cf::BATTLE_STATUS_NO_REACTION) == 0) {
        s32 flag = 0;

        if (enemy->isStatusActive(cf::BATTLE_STATUS_ARTS_GUARD) && (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) {
            cf::CBattleStateEntry* entry = enemy->findTopStatusEntry(cf::BATTLE_STATUS_ARTS_GUARD);
            s32 val = arts->getArtsLevel();
            if (entry->mValue >= val) flag = 1;
        }

        if (flag == 0 &&
            (!(arts->mFlags & cf::CAttackParam::ARTS_FLAG_LAST_HIT_ONLY) ||
             lastHitNumber(arts) == obj->getMoveIndex() + 1)) {
            int type = arts->mKbType;
            if (type == 1) {
                knockBack(enemy, move);
            } else if (type == 2) {
                int canApply = 1;
                if (enemy->getStatusTable()) {
                    if (enemy->getStatusTable()->TestBit(0x76)) canApply = 0;
                }
                if (enemy->isStatusActive(cf::BATTLE_STATUS_BLOW_GUARD)) {
                    cf::CBattleStateEntry* e = enemy->findStatusEntry(cf::BATTLE_STATUS_BLOW_GUARD);
                    if ((s32)move->mRolls[12] < e->mValue) canApply = 0;
                }
                if (canApply) move->mFlags[0].flags |= cf::CActorMove::RESULT_BLOW | cf::CActorMove::RESULT_SET;
            }
        }
    }

    calcMoveDamage(obj, enemy, move);
}

// The checks of setupBattleMove that set the knockback and launch flags, followed by the
// move's battle events.
void cf::CBattleManager::handleBattleMoveEvent(cf::CfObjectActor* attacker, cf::CfObjectActor* enemy, cf::CActorMove* move) {
    if (enemy == nullptr) return;

    cf::CAttackParam* arts = move->mArts;

    move->mFlags[1].flags |= cf::CActorMove::MOVE_EVENT | cf::CActorMove::MOVE_SET;

    if (!(move->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) &&
        !(enemy->mActorFlags & cf::CActorParam::ACTOR_FLAG_IMMOBILE) &&
        enemy->getMoveSpeedRate() &&
        enemy->isStatusActive(cf::BATTLE_STATUS_NO_REACTION) == 0) {
        s32 flag = 0;

        if (enemy->isStatusActive(cf::BATTLE_STATUS_ARTS_GUARD) && (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) {
            cf::CBattleStateEntry* entry = enemy->findTopStatusEntry(cf::BATTLE_STATUS_ARTS_GUARD);
            s32 val = arts->getArtsLevel();
            if (entry->mValue >= val) flag = 1;
        }

        if (flag == 0) {
            int type = arts->mKbType;
            if (type == 1) {
                knockBack(enemy, move);
            } else if (type == 2) {
                int canApply = 1;
                if (enemy->getStatusTable()) {
                    if (enemy->getStatusTable()->TestBit(0x76)) canApply = 0;
                }
                if (enemy->isStatusActive(cf::BATTLE_STATUS_BLOW_GUARD)) {
                    cf::CBattleStateEntry* e = enemy->findStatusEntry(cf::BATTLE_STATUS_BLOW_GUARD);
                    if ((s32)move->mRolls[12] < e->mValue) canApply = 0;
                }
                if (canApply) move->mFlags[0].flags |= cf::CActorMove::RESULT_BLOW | cf::CActorMove::RESULT_SET;
            }
        }
    }

    emitBattleEvents(attacker, enemy, move);
}

void cf::CBattleManager::handleMoveType45(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorMove* move) {
    cf::CAttackParam* subObj = move->mArts;
    if (subObj == nullptr) return;
    
    if (obj->mKindFlags & cf::CfObject::KIND_PC) {
        if (obj->mDataIndex == cf::CHARA_MELIA) {
            if (move->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) {
                int result = CPcEffect07::findFreeSlot();
                if (result != -1) {
                    CPcEffect07::spawn(subObj->mElem, -1);
                }
            }
        }
    }
    
    switch (subObj->mAtkType) {
    case cf::CAttackParam::ARTS_ATK_TYPE_5:
    case cf::CAttackParam::ARTS_ATK_TYPE_6:
        setupBattleMove(obj, enemy, move);
        break;
    }
}

// Decides whether a move hits, is evaded, blocked or critical, from the status effects of
// both actors, the levels and the attack values.
void cf::CBattleManager::prepareBattleMove(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (target == nullptr) return;

    cf::CActorStats* attackerStats = attacker->getCurrentStats();
    cf::CActorStats* targetStats = target->getCurrentStats();
    cf::CAttackParam* sub = move->mArts;

    s32 hitVal = 0;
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
            !target->isStatusActive(0xf0) && !target->isStatusActive(0xf1) &&
            !target->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD) && !target->isStatusActive(cf::BATTLE_STATUS_REFLECT) &&
            !target->isStatusActive(cf::BATTLE_STATUS_COUNTER_DAMAGE) && target->mTarget[0] != nullptr &&
            target->mTarget[0]->getCurrentActionId() != 0x31) {
            f32 chance = 0.0f;
            if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 ||
                (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_5) {
                // Evade chance.
                f32 lo = 0.0f;
                f32 hi = 95.0f;
                f32 mod = 1.0f;
                chance = lo;
                if (attacker->getStatusTable() != nullptr) {
                    s32 q;
                    if (attacker->getStatusTable()->GetSum(0x1D, &q)) {
                        mod -= (f32)q / 100.0f;
                    }
                    if (attacker->getStatusTable()->GetSum(0x7E, &q) &&
                        (move->mFlags[0].flags & cf::CActorMove::RESULT_BACK)) {
                        chance = lo - (f32)q;
                    }
                }
                if ((attacker->mKindFlags & cf::CfObject::KIND_PC) && attacker->getTensionLevel() == TENSION_LOWEST) res = 1;
                if ((attacker->mKindFlags & cf::CfObject::KIND_PC) && attacker->getTensionLevel() == TENSION_LOW) chance += 50.0f * mod;
                if (target->isStatusActive(0x116)) res = 1;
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
                if ((int)cf::CfGameManager::getTimeOfDay() == 4) {
                    if ((attacker->mKindFlags & cf::CfObject::KIND_PC) && attacker->isStatusActive(cf::BATTLE_STATUS_NIGHT_ACCURACY)) {
                        chance -= (f32)attacker->findStatusEntry(cf::BATTLE_STATUS_NIGHT_ACCURACY)->mValue;
                    } else if ((target->mKindFlags & cf::CfObject::KIND_PC) && target->isStatusActive(cf::BATTLE_STATUS_NIGHT_ACCURACY)) {
                        chance += (f32)(target->findStatusEntry(cf::BATTLE_STATUS_NIGHT_ACCURACY)->mValue / 2);
                    }
                }
                if (target->isStatusActive(cf::BATTLE_STATUS_EVADE)) chance += 200.0f;
                if (target->isStatusActive(0xf5)) {
                    chance += 50.0f;
                    if (target->getHpRatio() < 0.15f) chance += 25.0f;
                } else if (attacker->isStatusActive(0xf5)) {
                    chance -= 50.0f;
                    if (target->getHpRatio() < 0.15f) chance -= 25.0f;
                }
                if (target->isStatusActive(0x114)) chance += 200.0f;
                chance -= (f32)(sub->mDex * sub->getArtsLevel());
                f32 rate = chance + (f32)(targetStats->agi - attackerStats->agi);
                if (rate < lo) {
                    rate = lo;
                } else if (rate > hi) {
                    rate = hi;
                }
                if (res == 0 && (s32)move->mRolls[1] % 100 < (int)rate) res = 1;
                hitVal = (s32)rate;
            } else {
                // Block chance.
                f32 lo = chance;
                f32 hi = 90.0f;
                if ((int)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED || (int)target->getFamily() == 0xa) {
                    if ((attacker->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR) &&
                        !(attacker->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR)) res = 3;
                }
                if ((attacker->mKindFlags & cf::CfObject::KIND_PC) && attacker->getTensionLevel() == TENSION_LOWEST) res = 3;
                if (target->isStatusActive(0x116)) res = 3;
                if ((attacker->mKindFlags & cf::CfObject::KIND_PC) && attacker->getTensionLevel() == TENSION_LOW) chance += 25.0f;
                if (attacker->getStatusTable() != nullptr) {
                    if (attacker->getStatusTable()->TestBit(0x82)) {
                        chance -= (f32)(sub->mDex * sub->getArtsLevel());
                    }
                    s32 q;
                    if (attacker->getStatusTable()->GetSum(0x7E, &q) &&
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
                if (res == 0 && (s32)move->mRolls[1] % 100 < (int)chance) res = 3;
                hitVal = (s32)chance;
            }
        }
        if (res == 0) res = 2;
    }

    // 1 = evaded, 2 = hit, 3 = blocked.
    if (res == 1) move->mFlags[0].flags |= cf::CActorMove::RESULT_EVADED | cf::CActorMove::RESULT_SET;
    if (res == 2) move->mFlags[0].flags |= cf::CActorMove::RESULT_HIT | cf::CActorMove::RESULT_SET;
    if (res == 3) move->mFlags[0].flags |= cf::CActorMove::RESULT_BLOCKED | cf::CActorMove::RESULT_SET;

    if (move->mFlags[1].flags & cf::CActorMove::MOVE_DEFEATED) return;

    if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 ||
        (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_5) {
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
                if (!attacker->isStatusActive(0xea) && !attacker->isStatusActive(cf::BATTLE_STATUS_PIERCE_ARMOUR) &&
                    !attacker->isStatusActive(cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR) &&
                        !(attacker->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR) &&
                    (s32)move->mRolls[1] < threshold) {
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
                    (s32)move->mRolls[1] < threshold) {
                    move->mBaseDamage = 1.0f;
                    move->mFlags[0].flags |= cf::CActorMove::RESULT_HIT | cf::CActorMove::RESULT_ARMOUR | cf::CActorMove::RESULT_SET;
                    goto guarded;
                }
            } else if ((int)target->getFamily() == 0xa) {
                if ((attacker->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR) &&
                    !(attacker->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) && (s32)move->mRolls[1] < 100) {
                    move->mBaseDamage = 1.0f;
                    move->mFlags[0].flags |= cf::CActorMove::RESULT_HIT | cf::CActorMove::RESULT_ARMOUR | cf::CActorMove::RESULT_SET;
                    goto guarded;
                }
            }
        }
    } else if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_2 ||
               (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_6) {
        if (target->isStatusActive(cf::BATTLE_STATUS_REFLECT) && target->isSameSide(attacker) == 0 &&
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

    // Critical hit.
    {
        s32 crit = 0;
        if (hasStatus(target, cf::ACTOR_STATE_ANY_DOWN) || hasStatus(target, cf::ACTOR_STATE_JUMP) ||
            hasStatus(target, cf::ACTOR_STATE_KNOCK_BACK) ||
            hasStatus(target, cf::ACTOR_STATE_BLOWN_AWAY) || hasStatus(target, 0x1b) ||
            target->isStatusActive(cf::BATTLE_STATUS_SLEEP) ||
            target->isStatusActive(cf::BATTLE_STATUS_SWAY) || target->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
            target->isStatusActive(0xf0) || target->isStatusActive(0xf1) ||
            target->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD)) {
            crit = 1;
        }
        if (crit == 0 && (int)sub->mAtkType != cf::CAttackParam::ARTS_ATK_TYPE_1) crit = 1;
        if (crit == 0 && target->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE) &&
            !(move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) crit = 2;
        if (crit == 0 && target->isStatusActive(0x10c) && !(move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) crit = 2;
        if (crit == 0 && (attacker->mKindFlags & cf::CfObject::KIND_ENE) &&
            (sub->mFlags & cf::CAttackParam::ARTS_FLAG_TALENT)) crit = 1;
        if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_ALWAYS_HITS) crit = 1;
        if (crit == 0) {
            s32 thr;
            if (target->mKindFlags & cf::CfObject::KIND_PC) {
                thr = targetStats->guardRate;
                s32 d = target->getLevel() - attacker->getLevel();
                if (d < -2 || d > 2) thr += d * 5;
            } else {
                thr = hitVal + targetStats->guardRate;
            }
            if (thr < 0) {
                thr = 0;
            } else if (thr > 0x5f) {
                thr = 0x5f;
            }
            if ((s32)move->mRolls[2] % 100 < thr) crit = 2;
        }
        if (crit == 2) move->mFlags[0].flags |= cf::CActorMove::RESULT_GUARDED | cf::CActorMove::RESULT_SET;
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
    atkValue += (s32)move->mRolls[4] % (s32)(atkParam->dmgHi - atkParam->dmgLow + 1.0f);
}

void cf::CBattleManager::calcMoveDamage(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    s32 roll;

    if (target == nullptr) return;

    {
        u32 tag = move->mFlags[0].flags;
        move->mDamageRate = 1.0f;
        move->mBaseDamage = 1.0f;
        move->mDamage = 0.0f;
        move->mAddedDamage = 0.0f;
        move->mFullDamage = 0.0f;
        if (!(tag & cf::CActorMove::RESULT_HIT)) return;
    }

    cf::CAttackParam* sub = move->mArts;
    cf::CActorStats* atkParam =
        attacker->getCurrentStats();
    cf::CActorStats* tgtParam =
        target->getCurrentStats();
    {
        cf::CActorStats* tableStats = target->getTableStats();

        // Physical arts and arts of type 5.
        if ((s32)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 ||
            (s32)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_5) {
        // Physical attack against physical defence.
            f32 baseRate = (f32)tableStats->elemPhx / 100.0f;
            f32 rateGap = (f32)tgtParam->elemPhx / 100.0f;
            rateGap -= baseRate;
            s32 atkValue = atkParam->atkPhy;
            s32 tgtValue = tgtParam->armPhy;
            {
                u32 tag = move->mFlags[0].flags;
                if (tag & cf::CActorMove::RESULT_BACK) {
                    u16 hf = *target->getElemTolDir();
                    if (!(hf & cf::CActorParam::TOL_DIR_BACK)) baseRate = 0.0f;
                } else if (tag & cf::CActorMove::RESULT_SIDE) {
                    u16 hf = *target->getElemTolDir();
                    if (!(hf & cf::CActorParam::TOL_DIR_SIDE)) baseRate = 0.0f;
                } else if (tag & cf::CActorMove::RESULT_FRONT) {
                    u16 hf = *target->getElemTolDir();
                    if (!(hf & cf::CActorParam::TOL_DIR_FRONT)) baseRate = 0.0f;
                }
            }
            rateGap += baseRate;

            // The art uses the average of strength and agility.
            if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_USES_AGILITY) {
                atkValue = (atkValue + atkParam->agi) / 2;
            }

            if (rateGap < -1.0f) rateGap = -1.0f;
            else if (rateGap > 0.9f) rateGap = 0.9f;

            if (target->isStatusActive(cf::BATTLE_STATUS_NO_DEFENCE)) {
                tgtValue = 0;
                rateGap = (f32)tgtValue;
            }
            if (attacker->isKind(cf::CfObject::KIND_ENE) &&
                (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) {
                tgtValue = 0;
                rateGap = (f32)tgtValue;
            }

            // Marks a partly resisted hit, the second flag from half upwards.
            if (0.0f < rateGap && rateGap < 0.5f) {
                move->mFlags[0].flags |= cf::CActorMove::RESULT_PHYS_RESIST_LOW | cf::CActorMove::RESULT_SET;
            } else if (0.5f <= rateGap && rateGap < 1.0f) {
                move->mFlags[0].flags |= cf::CActorMove::RESULT_PHYS_RESIST_HIGH | cf::CActorMove::RESULT_SET;
            }

            if (move->mFlags[1].flags & cf::CActorMove::MOVE_ATTACK) {
                s32 rangeValue = sub->getRate(0);
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    addWeaponDamage(atkValue, atkParam, move);
                } else {
                    f32 rate = (s32)move->mRolls[4] % 21 + 90;
                    rangeValue *= rate / 100.0f;
                }
                s32 diff = atkValue - tgtValue;
                move->mBaseDamage = (f32)diff * (f32)rangeValue / 100.0f;

                if (attacker->isStatusActive(cf::BATTLE_STATUS_TP_ATTACK)) {
                    attacker->findStatusEntry(cf::BATTLE_STATUS_TP_ATTACK);
                    move->mBaseDamage *= 0.5f;
                }
                if (move->mBaseDamage < 1.0f)
                    move->mBaseDamage = 1.0f;
                move->mBaseDamage = move->mBaseDamage - move->mBaseDamage * rateGap;
            } else if (move->mFlags[1].flags & (cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_TALENT_ARTS)) {
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    addWeaponDamage(atkValue, atkParam, move);
                }
                s32 lo = sub->getRate(0);
                s32 hi = sub->getRate(1);
                roll = move->mRolls[4];
                s32 base = sub->getRate(0);
                s32 picked = base + roll % (hi - lo + 1);
                s32 diff = atkValue - tgtValue;
                move->mBaseDamage = (f32)diff * (f32)picked / 100.0f;

                if (move->mBaseDamage < 1.0f)
                    move->mBaseDamage = 1.0f;
                move->mBaseDamage = move->mBaseDamage - move->mBaseDamage * rateGap;

                // Statuses that raise the damage rate.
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
                    if ((target->hasActorStatus(cf::ACTOR_STATE_ANY_CAST) != 0 ||
                        (target->trailer.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_CASTING)) &&
                        target->getSelectedMove()->mArts != nullptr &&
                        (s32)target->getSelectedMove()->mArts->mAtkType != cf::CAttackParam::ARTS_ATK_TYPE_1 &&
                        target->getSelectedMove()->mArts->getArtsType() != 1) {
                        move->mDamageRate += 0.5f;
                    }
                }
            }

            // Bonus or penalty for the level difference.
            {
                s32 tl = target->getLevel();
                s32 al = attacker->getLevel();
                s32 diff = tl - al;
                if (diff >= -2) {
                    if (diff >= 6) move->mBaseDamage *= 0.5f;
                    else if (diff >= 3) move->mBaseDamage *= 0.75f;
                } else {
                    if (diff < -9) move->mBaseDamage *= 2.0f;
                    else if (diff < -5) move->mBaseDamage *= 1.5f;
                    else move->mBaseDamage *= 1.25f;
                }
            }

            // Rate by tension level.
            if (move->mFlags[0].flags & cf::CActorMove::RESULT_IN_CHAIN) {
                move->mDamageRate += getStatusCountRate(attacker);
            }

            if (!target->isStatusActive(cf::BATTLE_STATUS_NO_DEFENCE)) {
                if (resistCheck(tgtParam, 2, sub->mElem, 200)) {
                    move->mFlags[0].flags |= cf::CActorMove::RESULT_ABSORBED | cf::CActorMove::RESULT_SET;
                    move->mBaseDamage *= -1.0f;
                } else if (resistCheck(tgtParam, 0, sub->mElem, 100)) {
                    move->mBaseDamage *= 0.5f;
                } else if (weakCheck(tgtParam, sub->mElem)) {
                    move->mDamageRate += 0.25f;
                }
            }
            // Bonus on certain targets when the two stand at different heights.
            if (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_HEIGHT_BONUS) {
                f32 ty = target->getPosVector()->y;
                f32 d = __fabs(attacker->getPosVector()->y - ty);
                if (d >= 10.0f) move->mDamageRate += 2.0f;
            }

            // Status 0xCE reaction.
            if (target->isStatusActive(cf::BATTLE_STATUS_ARTS_GUARD)) {
                if (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) {
                    cf::CBattleStateEntry* entry = target->findTopStatusEntry(cf::BATTLE_STATUS_ARTS_GUARD);
                    if (entry->mValue >= sub->getArtsLevel()) {
                        move->mBaseDamage = 1.0f;
                        move->mFlags[0].flags |= cf::CActorMove::RESULT_ARTS_GUARDED | cf::CActorMove::RESULT_SET;
                    }
                }
            }

            if (move->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) {
                f32 rate = 0.5f;
                rate -= tgtParam->guardCut;
                move->mBaseDamage *= rate;
            } else {
                // Critical hits.
                s32 critRate = atkParam->critRate;
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    critRate += sCritRateByStatusCount[attacker->getTensionLevel()];
                }
                bool critBoost = false;
                if ((sub->mFlags & cf::CAttackParam::ARTS_FLAG_CRITICAL_ON_FLYING) &&
                    (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES)) {
                    critBoost = true;
                    critRate += 0x19;
                }
                if (sub->testFlag(cf::CAttackParam::ARTS_FLAG_CRITICAL_BY_TP)) {
                    critRate += attacker->getTp() / 2;
                }
                if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_ALWAYS_CRITICAL) {
                    critRate = 100;
                }
                {
                    cf::CActorParamStatusTable* st = attacker->getStatusTable();
                    if (st != nullptr) {
                        st = attacker->getStatusTable();
                        if (st->TestBit(0x59) && (move->mFlags[1].flags & cf::CActorMove::MOVE_COUNTER)) {
                            critRate = 100;
                        }
                        st = attacker->getStatusTable();
                        if (st->TestBit(0x5A) && (move->mFlags[1].flags & cf::CActorMove::MOVE_DOUBLE_ATTACK)) {
                            critRate = 100;
                        }
                    }
                }
                if (target->isStatusActive(cf::BATTLE_STATUS_CRIT_GUARD)) {
                    cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_CRIT_GUARD);
                    critRate -= entry->mValue;
                }
                if ((s32)move->mRolls[5] % 100 < critRate) {
                    f32 critBonus = 0.25f;
                    if (target->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
                        target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                        critBonus += 0.25f;
                    }
                    if (critBoost) critBonus += 0.25f;
                    if (attacker->getStatusTable() != nullptr) {
                        s32 sv;
                        if (attacker->getStatusTable()->GetSum(0x51, &sv)) {
                            critBonus += (f32)sv / 100.0f;
                        }
                    }
                    move->mDamageRate += critBonus;
                    move->mFlags[0].flags |= cf::CActorMove::RESULT_CRITICAL | cf::CActorMove::RESULT_SET;
                }
            }
        } else {
            // Ether attack against ether defence, with the same steps.
            f32 baseRate;
            f32 rateGap;
            baseRate = (f32)tableStats->elemEth / 100.0f;
            rateGap = (f32)tgtParam->elemEth / 100.0f;
            rateGap -= baseRate;
            s32 atkValue = atkParam->atkEth;
            s32 tgtValue = tgtParam->armEth;

            {
                u32 tag = move->mFlags[0].flags;
                if (tag & cf::CActorMove::RESULT_BACK) {
                    u16 hf = *target->getElemTolDir();
                    if (!(hf & cf::CActorParam::TOL_DIR_BACK)) baseRate = 0.0f;
                } else if (tag & cf::CActorMove::RESULT_SIDE) {
                    u16 hf = *target->getElemTolDir();
                    if (!(hf & cf::CActorParam::TOL_DIR_SIDE)) baseRate = 0.0f;
                } else if (tag & cf::CActorMove::RESULT_FRONT) {
                    u16 hf = *target->getElemTolDir();
                    if (!(hf & cf::CActorParam::TOL_DIR_FRONT)) baseRate = 0.0f;
                }
            }
            rateGap += baseRate;

            if (rateGap < -1.0f) rateGap = -1.0f;
            else if (rateGap > 0.9f) rateGap = 0.9f;

            if (target->isStatusActive(cf::BATTLE_STATUS_NO_DEFENCE)) {
                tgtValue = 0;
                rateGap = (f32)tgtValue;
            }
            if (attacker->isKind(cf::CfObject::KIND_ENE) &&
                (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) {
                tgtValue = 0;
                rateGap = (f32)tgtValue;
            }

            // Marks a partly resisted hit, the second flag from half upwards.
            if (0.0f < rateGap && rateGap < 0.5f) {
                move->mFlags[0].flags |= cf::CActorMove::RESULT_ETHER_RESIST_LOW | cf::CActorMove::RESULT_SET;
            } else if (0.5f <= rateGap && rateGap < 1.0f) {
                move->mFlags[0].flags |= cf::CActorMove::RESULT_ETHER_RESIST_HIGH | cf::CActorMove::RESULT_SET;
            }

            if (move->mFlags[1].flags & cf::CActorMove::MOVE_ATTACK) {
                s32 rangeValue = sub->getRate(0);
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    addWeaponDamage(atkValue, atkParam, move);
                } else {
                    // The roll varies the damage by 10 percent.
                    f32 rate = (s32)move->mRolls[4] % 21 + 90;
                    rangeValue *= rate / 100.0f;
                }
                s32 diff = atkValue - tgtValue;
                move->mBaseDamage = (f32)diff * (f32)rangeValue / 100.0f;

                if (attacker->isStatusActive(cf::BATTLE_STATUS_TP_ATTACK)) {
                    attacker->findStatusEntry(cf::BATTLE_STATUS_TP_ATTACK);
                    move->mBaseDamage *= 0.5f;
                }
                if (move->mBaseDamage < 1.0f) move->mBaseDamage = 1.0f;
                move->mBaseDamage = move->mBaseDamage - move->mBaseDamage * rateGap;
            } else if (move->mFlags[1].flags & (cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_TALENT_ARTS)) {
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    addWeaponDamage(atkValue, atkParam, move);
                }
                s32 lo = sub->getRate(0);
                s32 hi = sub->getRate(1);
                roll = move->mRolls[4];
                s32 base = sub->getRate(0);
                s32 picked = base + roll % (hi - lo + 1);
                s32 diff = atkValue - tgtValue;
                move->mBaseDamage = (f32)diff * (f32)picked / 100.0f;

                // Party members hit the two armoured families at half strength unless
                // they have the matching enchantment.
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    f32 familyRate = 1.0f;
                    s32 etype = target->getFamily();
                    if (etype == cf::CActorParam::FAMILY_ARMOURED) {
                        if (attacker->mDataIndex != cf::CHARA_SHULK && attacker->mDataIndex != cf::CHARA_FIORA_MECHON &&
                            !attacker->isStatusActive(cf::BATTLE_STATUS_PIERCE_ARMOUR) &&
                            !attacker->isStatusActive(cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR) &&
                            !(attacker->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR)) {
                            familyRate = 0.5f;
                        }
                    } else {
                        s32 etype2 = target->getFamily();
                        if (etype2 == cf::CActorParam::FAMILY_FULLY_ARMOURED) {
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
                move->mBaseDamage = move->mBaseDamage - move->mBaseDamage * rateGap;

                if (attacker->isStatusActive(cf::BATTLE_STATUS_NEXT_ARTS_UP)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(cf::BATTLE_STATUS_NEXT_ARTS_UP);
                    move->mDamageRate +=
                        (f32)entry->mValue / 10.0f - 1.0f;
                }
                // Statuses of the attacker that raise ether damage.
                {
                    cf::CActorParamStatusTable* st = attacker->getStatusTable();
                    if (st != nullptr) {
                        s32 sv;
                        st = attacker->getStatusTable();
                        if (st->GetSum(0x4E, &sv)) {
                            move->mDamageRate += (f32)sv / 100.0f;
                        }
                        if ((int)sub->mElem == cf::ELEMENT_ELECTRIC) {
                            st = attacker->getStatusTable();
                            if (st->GetSum(0x55, &sv)) {
                                move->mDamageRate += (f32)sv / 100.0f;
                            }
                        }
                        if ((int)sub->mElem == cf::ELEMENT_WIND) {
                            st = attacker->getStatusTable();
                            if (st->GetSum(0x56, &sv)) {
                                move->mDamageRate += (f32)sv / 100.0f;
                            }
                        }
                    }
                }
            }
            {
                cf::CActorMove* p = target->getSelectedMove();
                if (p->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) {
                    if ((target->hasActorStatus(cf::ACTOR_STATE_ANY_CAST) != 0 ||
                        (target->trailer.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_CASTING)) &&
                        target->getSelectedMove()->mArts != nullptr &&
                        (s32)target->getSelectedMove()->mArts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 &&
                        target->getSelectedMove()->mArts->getArtsType() != 1) {
                        move->mDamageRate += 0.5f;
                    }
                }
            }

            // Bonus or penalty for the level difference.
            {
                s32 tl = target->getLevel();
                s32 al = attacker->getLevel();
                s32 diff = tl - al;
                if (diff >= 7) move->mBaseDamage *= 0.5f;
                else if (diff >= 4) move->mBaseDamage *= 0.75f;
                else if (diff <= -7) move->mBaseDamage *= 1.5f;
                else if (diff <= -4) move->mBaseDamage *= 1.25f;
            }

            // Rate by tension level.
            if (move->mFlags[0].flags & cf::CActorMove::RESULT_IN_CHAIN) {
                move->mDamageRate += getStatusCountRate(attacker);
            }

            if (!target->isStatusActive(cf::BATTLE_STATUS_NO_DEFENCE)) {
                if (resistCheck(tgtParam, 2, sub->mElem, 200)) {
                    move->mFlags[0].flags |= cf::CActorMove::RESULT_ABSORBED | cf::CActorMove::RESULT_SET;
                    move->mBaseDamage *= -1.0f;
                } else if (resistCheck(tgtParam, 0, sub->mElem, 100)) {
                    move->mBaseDamage *= 0.5f;
                } else if (weakCheck(tgtParam, sub->mElem)) {
                    move->mDamageRate += 0.25f;
                }
            }
            // Only for ether arts: the attacker's status 0x4E raises element 6.
            if ((int)sub->mElem == cf::ELEMENT_ELECTRIC) {
                if (attacker->isStatusActive(cf::BATTLE_STATUS_ELECTRIC_UP)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(cf::BATTLE_STATUS_ELECTRIC_UP);
                    move->mDamageRate += 0.01f * (f32)entry->mValue;
                }
            }
            // Bonus by the difference in position.
            if (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_HEIGHT_BONUS) {
                f32 ty = target->getPosVector()->y;
                f32 d = __fabs(attacker->getPosVector()->y - ty);
                if (d >= 10.0f) move->mDamageRate += 2.0f;
            }

            if (target->isStatusActive(cf::BATTLE_STATUS_ARTS_GUARD)) {
                if (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) {
                    cf::CBattleStateEntry* entry = target->findTopStatusEntry(cf::BATTLE_STATUS_ARTS_GUARD);
                    if (entry->mValue >= sub->getArtsLevel()) {
                        move->mBaseDamage = 1.0f;
                        move->mFlags[0].flags |= cf::CActorMove::RESULT_ARTS_GUARDED | cf::CActorMove::RESULT_SET;
                    }
                }
            }

            // A blocked hit cannot be critical.
            if (!move->testFlag(cf::CActorMove::RESULT_BLOCKED)) {
                // Critical hits.
                s32 critRate = atkParam->critRateEth;
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    critRate += sCritRateByStatusCount[attacker->getTensionLevel()];
                }
                bool critBoost = false;
                if ((sub->mFlags & cf::CAttackParam::ARTS_FLAG_CRITICAL_ON_FLYING) &&
                    (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES)) {
                    critBoost = true;
                    critRate += 0x19;
                }
                if (sub->testFlag(cf::CAttackParam::ARTS_FLAG_CRITICAL_BY_TP)) {
                    critRate += attacker->getTp() / 2;
                }
                if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_ALWAYS_CRITICAL) {
                    critRate = 100;
                }
                if (target->isStatusActive(cf::BATTLE_STATUS_CRIT_GUARD)) {
                    cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_CRIT_GUARD);
                    critRate -= entry->mValue;
                }
                // Status 0x10 on the target always makes the hit critical.
                s32 rem = (s32)move->mRolls[5] % 100;
                if (rem < critRate || target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                    f32 critBonus = 0.25f;
                    if (target->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
                        target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                        critBonus += 0.25f;
                    }
                    if (critBoost) critBonus += 0.25f;
                    if (attacker->getStatusTable() != nullptr) {
                        s32 sv;
                        if (attacker->getStatusTable()->GetSum(0x51, &sv)) {
                            critBonus += (f32)sv / 100.0f;
                        }
                    }
                    move->mDamageRate += critBonus;
                    move->mFlags[0].flags |= cf::CActorMove::RESULT_CRITICAL | cf::CActorMove::RESULT_SET;
                }
            }

        }
    }

    // Statuses that raise the damage on a dazed (0xF) or toppled (0x10) target.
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

    // Attacks with this flag gain from the attacker's own bonuses, above all on targets
    // that are not in battle yet.
    if (move->mFlags[0].flags & cf::CActorMove::RESULT_BACK) {
        if (attacker->hasActorStatus(cf::ACTOR_STATE_NOT_ATTACKED_YET) != 0) {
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
    if (attacker->hasActorStatus(cf::ACTOR_STATE_NOT_ATTACKED_YET) != 0) {
        if (attacker->isStatusActive(0xB1)) {
            cf::CBattleStateEntry* entry = attacker->findStatusEntry(0xB1);
            move->mDamageRate +=
                (f32)entry->mValue / 100.0f;
        }
        {
            cf::CActorParamStatusTable* st = attacker->getStatusTable();
            if (st != nullptr) {
                s32 sv;
                st = attacker->getStatusTable();
                if (st->GetSum(0x52, &sv)) {
                    move->mDamageRate += (f32)sv / 100.0f;
                }
            }
        }
    }
    {
        cf::CActorParamStatusTable* st = attacker->getStatusTable();
        if (st != nullptr) {
            s32 sv;
            st = attacker->getStatusTable();
            if (st->GetSum(0x53, &sv) &&
                attacker->mHeldStatusId != 0 &&
                (s32)target->getFamily() == 9) {
                move->mDamageRate += (f32)sv / 100.0f;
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
        if (attacker->getStatusTable() != nullptr) {
            s32 sv;
            if (attacker->getStatusTable()->GetSum(0x58, &sv)) {
                move->mDamageRate += (f32)sv / 100.0f;
            }
        }
        move->mFlags[0].flags |= cf::CActorMove::RESULT_CRITICAL | cf::CActorMove::RESULT_SET;
    }

    // This art gains with the attacker's active entries.
    if ((s32)sub->mStType == cf::BATTLE_STATUS_DAMAGE_BY_DEBUFFS) {
        s32 count = 0;
        for (f32 i = 0.0f; i < 32.0f; i += 1.0f) {
            if (target->getDebuffEntry((s32)i)->mId != 0) count++;
        }
        move->mDamageRate += (f32)count;
    }

    if (attacker->isStatusActive(0x10C) ||
        attacker->isStatusActive(0xFD)) {
        move->mDamageRate -= 0.25f;
    }

    // The target's skills that reduce damage.
    {
        cf::CActorParamStatusTable* st = target->getStatusTable();
        if (st != nullptr) {
            s32 sv;
            if (move->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) {
                st = target->getStatusTable();
                if (st->GetSum(0x4E, &sv) && (int)sub->mElem == cf::ELEMENT_ELECTRIC) {
                    move->mDamageRate += (f32)sv / 100.0f;
                }
                st = target->getStatusTable();
                if (st->GetSum(0x4E, &sv) && (int)sub->mElem == cf::ELEMENT_WIND) {
                    move->mDamageRate += (f32)sv / 100.0f;
                }
            }
            if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 ||
                (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_5) {
                st = target->getStatusTable();
                if (st->GetSum(0x4F, &sv)) {
                    move->mDamageRate *= 1.0f - (f32)sv / 100.0f;
                }
            } else {
                st = target->getStatusTable();
                if (st->GetSum(0x50, &sv)) {
                    move->mDamageRate *= 1.0f - (f32)sv / 100.0f;
                }
                st = target->getStatusTable();
                if (st->GetSum(0x54, &sv) && sub->mRangeType != cf::CAttackParam::ARTS_RANGE_TYPE_NORMAL) {
                    move->mDamageRate *= 1.0f - (f32)sv / 100.0f;
                }
            }
        }
    }

    // Chain bonus.
    if (mChain.HasMemberEntry(attacker)) {
        f32 gauge = mChain.mChainCombo.mGauge.mVal0;
        move->mDamageRate += gauge;
    }
    emitBattleEvents(attacker, target, move);

    // At least 1, and nothing against status 1.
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
        target->isDead() == 0 &&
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
                if ((s32)move->mRolls[9] % 100 < procRate) {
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
        target->isDead() == 0) {
        if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_HEAL_USED) &&
            target->isStatusActive(cf::BATTLE_STATUS_HEAL_ON_HIT)) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_HEAL_ON_HIT);
            if (entry != nullptr && move->mTargetHp > 0.0f) {
                s32 v = entry->mValue;
                v *= calcBattleDamage(nullptr, target, nullptr);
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
                if ((s32)move->mRolls[9] % 100 < procRate) {
                    s32 v = entry->mValue;
                    v *= calcBattleDamage(nullptr, target, nullptr);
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
                v *= calcBattleDamage(nullptr, target, nullptr);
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

    // Status 0x106: the attacker loses a multiple of the damage it deals.
    if (target->isStatusActive(cf::BATTLE_STATUS_COUNTER_DAMAGE)) {
        target->findStatusEntry(cf::BATTLE_STATUS_COUNTER_DAMAGE);
        if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) {
            if (move->mArts == nullptr) return;

            s32 rem = (s32)move->mRolls[11] % 100;
            f32 mult = 1.0f;
            s32 th[3] = { move->mArts->getArtsLevel() / 2 + 3, move->mArts->getArtsLevel() + 10, 100 };
            f32 rates[3] = { 8.0f, 4.0f, 2.0f };
            for (int i = 0; i < 3; i++) {
                if ((rem -= th[i]) < 0) {
                    mult = rates[i];
                    break;
                }
            }
            if (target->getStatusTable() != nullptr) {
                s32 sv;
                if (target->getStatusTable()->GetSum(0x5B, &sv)) {
                    mult *= 1.0f + (f32)sv / 100.0f;
                }
            }
            f32 dmg = (f32)roundedMoveDamage(move);
            s32 rounded = (s32)(dmg + (dmg > 0.0f ? 0.5 : -0.5));
            move->mAttackerHp -= (f32)(s32)(rounded * mult + (rounded * mult > 0.0f ? 0.5 : -0.5));
        }
    }

    if (target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
        if (!(target->mActorFlags & cf::CActorParam::ACTOR_FLAG_SPIKES)) return;
        if (target->hasActorStatus(cf::ACTOR_STATE_DOWN) == 0) return;
    }
    if (target->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)) return;
    if (move->mFlags[0].flags & cf::CActorMove::RESULT_REFLECTED) return;

    // Spikes: statuses 0x40 to 0x67 of the target hurt an attacker who is near enough.
    for (int id = 0x40; id < 0x68; id++) {
        cf::CBattleStateEntry* entry = target->getEntryByIndex(id);
        int skillId = 0;
        switch (entry->mId) {
        case cf::BATTLE_STATUS_SPIKE_A: case cf::BATTLE_STATUS_SPIKE_AURA_A:
            skillId = getBuffElement(cf::BATTLE_STATUS_SPIKE_A);
            break;
        case cf::BATTLE_STATUS_SPIKE_B: case cf::BATTLE_STATUS_SPIKE_AURA_B:
            skillId = getBuffElement(cf::BATTLE_STATUS_SPIKE_B);
            break;
        case cf::BATTLE_STATUS_SPIKE_C: case cf::BATTLE_STATUS_SPIKE_AURA_C:
            skillId = getBuffElement(cf::BATTLE_STATUS_SPIKE_C);
            break;
        case cf::BATTLE_STATUS_SPIKE_D: case cf::BATTLE_STATUS_SPIKE_AURA_D:
            skillId = getBuffElement(cf::BATTLE_STATUS_SPIKE_D);
            break;
        }

        if (skillId != 0 && entry->mValue2 != 0 &&
            PSVECMag(ml::CVec3::difference(*attacker->getPosVector(), *target->getPosVector())) > (f32)entry->mValue2) {
            skillId = 0;
        }
        if (skillId == 0) continue;

        cf::CActorStats* atkP =
            attacker->getCurrentStats();
        s32 val = entry->mValue;
        // Not used below.
        f32 baseVal = val;
        f32 rateMul = 1.0f;
        s32 sv;
        if (target->getStatusTable() != nullptr) {
            if (target->findStatusEntry(cf::BATTLE_STATUS_SPIKE_B) != nullptr ||
                target->findStatusEntry(cf::BATTLE_STATUS_SPIKE_AURA_B) != nullptr) {
                if (target->getStatusTable()->GetSum(0x5B, &sv)) {
                    val = (s32)((f32)val *
                                (1.0f + (f32)sv / 100.0f));
                }
            }
        }
        // Reductions of the spike damage.
        if (attacker->isStatusActive(cf::BATTLE_STATUS_SPIKE_CUT)) {
            cf::CBattleStateEntry* e = attacker->findStatusEntry(cf::BATTLE_STATUS_SPIKE_CUT);
            rateMul -= 0.01f * (f32)e->mValue;
        }
        if (attacker->getStatusTable() != nullptr) {
            if (attacker->getStatusTable()->GetSum(0x57, &sv)) {
                rateMul -= 0.01f * (f32)sv;
            }
        }
        val *= rateMul;
        if (val < 1) val = 0;
        if (attacker->isStatusActive(cf::BATTLE_STATUS_NO_DAMAGE)) val = 0;

        if (resistTest(atkP, 2, skillId, 200)) {
            val -= val * 2;
        } else if (resistTest(atkP, 0, skillId, 100)) {
            val *= 0.5f;
        }

        if (val != 0) {
            move->mAttackerHp -= (f32)val;
        }
    }
}

// Sends out the battle events of a move. A target with the reflect status 0xF7 sends the
// move back at the attacker. First comes the art's own event, if its condition holds,
// then its second event, the barrier and the statuses that react to damage.
void cf::CBattleManager::emitBattleEvents(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (target == nullptr) return;

    if (!move->testFlag(cf::CActorMove::RESULT_BLOCKED) && target->isStatusActive(cf::BATTLE_STATUS_REFLECT) &&
        target->isSameSide(attacker) == 0) {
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
            case cf::CAttackParam::ARTS_COND_TARGET_ACTOR_TYPE_PARTY:
                if (attacker->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) {
                    if ((int)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED || (int)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED) hit = 1;
                } else {
                    if ((int)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED) hit = 1;
                }
                break;
            case cf::CAttackParam::ARTS_COND_TARGET_ACTOR_TYPE_MECHON:
                if ((int)target->getFamily() == 3) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_MOVE_FLAG_01:
                if (move->mFlags[0].flags & cf::CActorMove::RESULT_FRONT) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_MOVE_FLAG_04:
                if (move->mFlags[0].flags & cf::CActorMove::RESULT_SIDE) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_MOVE_FLAG_02:
                if (move->mFlags[0].flags & cf::CActorMove::RESULT_BACK) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_ATTACKER_STATUS_C1:
                if (attacker->isStatusActive(0xC1)) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_TARGET_DOWN:
                if (target->isStatusActive(cf::BATTLE_STATUS_DOWN)) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_TARGET_FAINT:
                if (target->isStatusActive(cf::BATTLE_STATUS_FAINT)) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_SELF_TARGET:
            {
                u32 selfId = attacker->mObjectId;
                u32 id = target->getTargetId();
                if (id == selfId) hit = 1;
                break;
            }
            case cf::CAttackParam::ARTS_COND_TARGET_HP_BELOW_POWER:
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
            case cf::CAttackParam::ARTS_COND_MOVE_FLAG_04_PARTY:
                if (move->mFlags[0].flags & cf::CActorMove::RESULT_SIDE) {
                    if ((int)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED || (int)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED) hit = 1;
                }
                break;
            case cf::CAttackParam::ARTS_COND_HIT_RATE_LOW:
                if (target->getHpRatio() < 0.15f) hit = 1;
                break;
            }

            if ((subObj->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF) && findFreeBattleSlot(move) == 0) hit = 0;
            if (!(move->mFlags[0].flags & cf::CActorMove::RESULT_INSTANT_DEATH)) {
                move->mDamage = move->mBaseDamage * move->mDamageRate;
            }

            if (hit) {
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                switch (subObj->mSpProc) {
                case cf::CAttackParam::ARTS_PROC_POWER_MOD:
                    if (move->mFlags[1].flags & cf::CActorMove::MOVE_WORKED_OUT) break;
                    move->mDamageRate += (f32)(subObj->mSpVal1 - 1);
                    move->mDamage = move->mBaseDamage * move->mDamageRate;
                    if (attacker->getStatusTable() != nullptr &&
                        attacker->getStatusTable()->TestBit(0x9C) &&
                        (int)subObj->mSpCond == cf::CAttackParam::ARTS_COND_MOVE_FLAG_02) {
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
                        emitBattleMoveEvents(attacker, attacker, &ev, move);
                    } else {
                        emitBattleMoveEvents(attacker, target, &ev, move);
                    }
                    break;
                case cf::CAttackParam::ARTS_PROC_DOWN_OTHERS: {
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceArts = subObj;
                    ev.mId = cf::BATTLE_STATUS_DOWN;
                    ev.mValue = 3;
                    ev.mTimeLeft = 3.0f;
                    ev.mInterval = 0.0f;
                    CfEnumListHolder holder;
                    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE, 0);
                    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                        cf::CfObjectActor* o = getObjectActor(holder.get()->getObjectAt(i));
                        if (o != target) {
                            emitBattleMoveEvents(attacker, o, &ev, move);
                        }
                    }
                    break;
                }
                case cf::CAttackParam::ARTS_PROC_DOWN_FIXED:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceArts = subObj;
                    ev.mId = cf::BATTLE_STATUS_DOWN;
                    ev.mValue = 3;
                    ev.mTimeLeft = 3.0f;
                    ev.mInterval = 0.0f;
                    emitBattleMoveEvents(attacker, target, &ev, move);
                    break;
                case cf::CAttackParam::ARTS_PROC_FAINT:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceArts = subObj;
                    ev.mId = cf::BATTLE_STATUS_FAINT;
                    ev.mValue = 0;
                    ev.mTimeLeft = (f32)subObj->mSpVal1;
                    ev.mInterval = 0.0f;
                    if (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF) {
                        emitBattleMoveEvents(attacker, attacker, &ev, move);
                    } else {
                        emitBattleMoveEvents(attacker, target, &ev, move);
                    }
                    break;
                case cf::CAttackParam::ARTS_PROC_EVENT_DC:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceArts = subObj;
                    ev.mId = cf::BATTLE_STATUS_INSTANT_DEATH;
                    ev.mValue = subObj->mSpVal1;
                    if (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF) {
                        emitBattleMoveEvents(attacker, attacker, &ev, move);
                    } else {
                        emitBattleMoveEvents(attacker, target, &ev, move);
                    }
                    break;
                case cf::CAttackParam::ARTS_PROC_EVENT_DEFAULT:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceArts = subObj;
                    ev.mId = (s32)subObj->mSpVal1;
                    ev.mValue = subObj->mSpVal2;
                    ev.mTimeLeft = subObj->getStatusTime();
                    ev.mInterval = subObj->mStInterval;
                    if (subObj->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF) {
                        emitBattleMoveEvents(attacker, attacker, &ev, move);
                    } else {
                        emitBattleMoveEvents(attacker, target, &ev, move);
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
                    emitBattleMoveEvents(attacker, attacker, &ev, move);
                } else {
                    emitBattleMoveEvents(attacker, target, &ev, move);
                }
            }
        }
    }

    // Status 0x33 is a barrier: it absorbs damage up to its value.
    if (move->getRoundedDamage() > 0) {
        if (!(move->mFlags[0].flags & cf::CActorMove::RESULT_INSTANT_DEATH) && target->isStatusActive(cf::BATTLE_STATUS_REFLECT) &&
            target->isSameSide(attacker) == 0 &&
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

    // Physical and ether damage: hit points and the statuses that react to damage.
    if ((int)subObj->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3 && move->getRoundedDamage() > 0) {
        if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_WORKED_OUT)) {
            move->mTargetHp -= move->getRoundedDamage();
        }
        if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_DEFEATED) && target->isDead() == 0) {
            if (target->isStatusActive(cf::BATTLE_STATUS_SURVIVE_CHANCE)) {
                s32 extra = 0;
                if (target->isStatusActive(cf::BATTLE_STATUS_GEM_CHANCE_UP)) {
                    extra = target->findStatusEntry(cf::BATTLE_STATUS_GEM_CHANCE_UP)->mValue;
                }
                cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_SURVIVE_CHANCE);
                if (entry != nullptr && move->mTargetHp <= 0.0f) {
                    s32 procRate = entry->mValue;
                    if (entry->mSource == cf::CBattleStateEntry::SOURCE_GEM) procRate += extra;
                    if ((s32)move->mRolls[9] % 100 < procRate) {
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
                    v *= calcBattleDamage(nullptr, target, nullptr);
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
                    if ((s32)move->mRolls[9] % 100 < procRate) {
                        s32 v = entry->mValue;
                        v *= calcBattleDamage(nullptr, target, nullptr);
                        move->mTargetHp += (f32)v;
                    }
                }
            }
            if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_HEAL_USED) && target->isStatusActive(cf::BATTLE_STATUS_HEAL_ON_HIT_RATE)) {
                cf::CBattleStateEntry* entry = target->findStatusEntry(cf::BATTLE_STATUS_HEAL_ON_HIT_RATE);
                if (entry != nullptr && move->mTargetHp > 0.0f) {
                    s32 v = (s32)((f32)entry->mValue2 * target->getMaxHp() / 100.0f);
                    v *= calcBattleDamage(nullptr, target, nullptr);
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

void cf::CBattleManager::evalBattleTarget(cf::CfObjectActor* actor) {
    cf::CActorMove* src = actor->getMove();
    cf::CActorMove* dst = actor->getMoveSnapshot();

    // Only the same move is merged.
    if (!src->isSameMove(dst)) return;
    if (actor->mTarget[0] == nullptr) return;

    cf::CfObjectActor* action =
        getObjectActor(findObjectById(src->mTargetId));
    cf::CAttackParam* targetPtr = src->mArts;
    cf::CActorMove copy(*src);

    if (action != nullptr && action->mTarget[0] != nullptr) {
        if ((action->mKindFlags & cf::CfObject::KIND_ENE) == 0 && (action->mKindFlags & cf::CfObject::KIND_PC) == 0) return;
        if (targetPtr == nullptr) return;

        // Tells the party members about an actor that is out of reach.
        if (action->isDead() == 0 &&
            !cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) &&
            (targetPtr->mFlags & cf::CAttackParam::ARTS_FLAG_FATAL_VISION)) {
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CActorParam* o = getObjectActor(
                    holder.get()->getObjectAt(i));
                o->setHp(0.0f);
            }
            return;
        }

        if (src->hasTargetInList()) {
            int ok = 1;
            if ((actor->mKindFlags & cf::CfObject::KIND_PC) && actor->mDataIndex == cf::CHARA_MELIA &&
                (src->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) &&
                actor->getMoveIndex() != 1) {
                ok = 0;
            }
            if (ok) {
                mChain.RegisterCombo(actor);
                mChainState.raiseDamage(actor);
            }
            emptyStubB24(&mSuddenCommu.unk28, actor);
            CCharVoiceMan::hookBattleSlotVoice(actor, action);
            dispatchBattleMove(actor, action, src);
            if (action->mKindFlags & cf::CfObject::KIND_ENE) {
                static_cast<cf::CfObjectImplEne*>(action->mImpl)->scanTimelineCount();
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
            if (pl == nullptr || pl->isDead() != 0) {
                copy.mTargetIds[i] = 0;
                continue;
            }
            if (pl == action) continue;

            cf::CActorMove ws = copy;
            clearDamage(&ws);
            ws.unk7C = 0;
            ws.mFlags[0].flags = 0;
            ws.mFlags[1].flags &= ~0xFF;
            ws.mTargetId = pl->mObjectId;
            ws.mParent = &copy;
            ws.mFlags[1].flags |= cf::CActorMove::MOVE_SPREAD | cf::CActorMove::MOVE_SET;

            dispatchBattleAI(actor, pl, &ws);
            dispatchBattleMove(actor, pl, &ws);

            if (mActorList1.find(pl) == mActorList1.end() && (pl->mKindFlags & cf::CfObject::KIND_ENE) &&
                !(pl->mActorFlags & cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE)) {
                registerBattleActor(pl);
            }
        }
    }

    // Uses up status 0xC0.
    if (actor->isStatusActive(cf::BATTLE_STATUS_NEXT_ARTS_UP)) {
        if (targetPtr != nullptr) {
            if ((u32)(targetPtr->mAtkType - cf::CAttackParam::ARTS_ATK_TYPE_1) <= 1) {
                if (src->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) {
                    actor->clearStatusId(cf::BATTLE_STATUS_NEXT_ARTS_UP);
                }
            }
        }
    }

    // The sixth party member starts an AI action of its own.
    if (actor->mDataIndex == cf::CHARA_SHARLA) {
        if (actor->mKindFlags & cf::CfObject::KIND_PC) {
            if (actor == cf::CfGameManager::getPlayer(0)) {
                if (targetPtr != nullptr) {
                    if ((targetPtr->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS) &&
                        (int)targetPtr->mStType == cf::BATTLE_STATUS_SLEEP) {
                        cf::CAIActionSlot slot;
                        slot.mTargetId = actor->mObjectId;
                        slot.entry.mType = cf::CAIActionEntry::AI_ACTION_TYPE_1;
                        slot.entry.mRate = 0x64;
                        slot.mArtsSlot = 0;
                        slot.mDelay = 5.0f;
                        slot.entry.flags = 0;
                        slot.entry.mTarget = cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
                        actor->ringPrepend(&slot);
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
        mVision.onHit(actor, action);
    }

    // Runs again when the selected art's level is above the actor's.
    if (src->mTargetId != 0) {
        if ((s32)copy.mActionNo == (s32)src->mActionNo) {
            cf::CAttackParam* arts = src->mArts;
            actor->pushMove();
            if (arts != nullptr) {
                s32 lv = arts->mDmgTime;
                s32 cur = actor->getMoveIndex();
                if (lv > cur) {
                    cf::CActorMove* src2 = actor->getMove();
                    dispatchBattleAI(actor, action, src2);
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
void cf::CBattleManager::dispatchBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move) {

    if (target == nullptr) return;

    if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_WORKED_OUT)) {
        dispatchBattleAI(actor, target, move);
    }

    cf::CAttackParam* sub = move->mArts;
    if (sub == nullptr) return;
    if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_FATAL_VISION) return;

    if (checkFlag(BATTLE_FLAG_VOICE_EVENT)) return;
    actor->addTpForAttack(move);

    cf::CActorMove local = *move;

    switch (sub->mAtkType) {
    case cf::CAttackParam::ARTS_ATK_TYPE_1:
    case cf::CAttackParam::ARTS_ATK_TYPE_2:
        updateBattleAction(actor, target, move);
        break;
    case cf::CAttackParam::ARTS_ATK_TYPE_3:
        processBattleMove(actor, target, move);
        break;
    case cf::CAttackParam::ARTS_ATK_TYPE_4:
    case cf::CAttackParam::ARTS_ATK_TYPE_5:
    case cf::CAttackParam::ARTS_ATK_TYPE_6:
        followUpBattleMove(actor, target, move);
        break;
    }

    if (local.mFlags[1].flags & cf::CActorMove::MOVE_FIRST_STRIKE) {
        if (actor->getTensionLevel() == TENSION_LOWEST) {
            actor->setTensionLevel(TENSION_NORMAL);
        }
    }

    if (local.mFlags[1].flags & (cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_TALENT_ARTS)) {
        bool canCounter = false;
        if (sub != nullptr) {
            if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_TALENT) {
                u16 artsId = sub->mArtsId;
                if ((artsId >= 0x2A && artsId <= 0x2C) || (artsId >= 0x3D && artsId <= 0x3E) || artsId == 1) {
                    canCounter = true;
                }
            }
        }
        if (!canCounter) {
            // Counter by status 0x91.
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
        if (actor->isStatusActive(0xC1)) {
            if ((sub->mFlags & cf::CAttackParam::ARTS_FLAG_LAST_HIT_ONLY) &&
                (lastHitNumber(sub) != actor->getMoveIndex() + 1) &&

                (local.mFlags[0].flags & cf::CActorMove::RESULT_HIT) && !(local.mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) &&
                !(local.mFlags[0].flags & cf::CActorMove::RESULT_ARMOUR)) {
                // A guarded status stays.
            } else {
                cf::CBattleStateEntry* entry = actor->findStatusEntry(0xC1);
                if (entry->mSourceArts != sub) {
                    actor->clearStatusId(0xC1);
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
        if ((s32)move->mRolls[9] < chance) {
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
                if (id != table->ids.arr1[1]) attackerKind = 1;
                else if (id != table->ids.arr1[2]) attackerKind = 2;
            }
        }
    }
    return attackerKind;
}

// A physical or ether attack arrives at its target: damage, reactions, sounds and the
// statuses that follow.
void cf::CBattleManager::updateBattleAction(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    s32 appliedDamage;
    cf::CAttackParam* sub = move->mArts;
    cf::CActorMove localMove;

    if (target == nullptr) return;

    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) == 0) {
        if (target->isDead() != 0) return;
        if (target->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD)) return;
    }
    if (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE) return;
    if (attacker->mTarget[0] == nullptr || target->mTarget[0] == nullptr) return;

    // Status 0xCE blocks a hit completely when its value is at least the art's level.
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

    // Status 0xEB halves the damage of physical arts.
    if (target->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE) && !(move->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED)) {
        if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 ||
            (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_5) {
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

        if (target->isStatusActive(cf::BATTLE_STATUS_REFLECT) && target->isSameSide(attacker) == 0) {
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

                s32 rem = (s32)move->mRolls[11] % 100;
                f32 rate = 1.0f;
                s32 th[3] = { move->mArts->getArtsLevel() / 2 + 3, move->mArts->getArtsLevel() + 10, 100 };
                f32 rates[3] = { 8.0f, 4.0f, 2.0f };
                for (int i = 0; i < 3; i++) {
                    if ((rem -= th[i]) < 0) {
                        rate = rates[i];
                        break;
                    }
                }

                if (target->getStatusTable() != nullptr) {
                    s32 v;
                    if (target->getStatusTable()->GetSum(0x5B, &v)) {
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
                CCharVoiceMan::clearPlayerVoiceCount(target);
                pollAwardSequence(target, (s32)(move->mDamage * rate), move);
                attacker->addTpForDamage(move);
            }
        }

        // Set but never read.
        bool isArtsHit = false;
        if (move->mFlags[1].flags & cf::CActorMove::MOVE_ATTACK) {
            isArtsHit = true;
        }
        if (move->mArts == nullptr) return;
        if (!(sub->mFlags & cf::CAttackParam::ARTS_FLAG_LAST_HIT_ONLY) ||
            lastHitNumber(sub) == attacker->getMoveIndex() + 1) {
            processBattleMove(attacker, target, move);
        }

        {
            appliedDamage = ml::math::round(move->mDamage * rateMul);
            if (move->mArts == nullptr) return;
            if (move->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) CCharVoiceMan::hookPendingBattleVoice(attacker);
            else if (move->mFlags[0].flags & 0x60) CCharVoiceMan::hookPendingBattleVoice(attacker);

            if (move->mArts == nullptr) return;
            if (move->mFlags[1].flags & cf::CActorMove::MOVE_ATTACK) {
                // Arts-hit statuses on the attacker: each fires its event when the hit's
                // roll is below its chance.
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
                    if ((s32)move->mRolls[9] < chance) {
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

                if (attacker->getStatusTable() != nullptr) {
                    s32 value, chance;
                    if (attacker->getStatusTable()->GetSumMax(0x6D, &value, &chance) &&
                        (s32)move->mRolls[11] < chance) {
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
            CCharVoiceMan::clearPlayerVoiceCount(attacker);
            pollAwardSequence(attacker, appliedDamage, move);
            if (move->mArts == nullptr) return;

            if (appliedDamage >= 0) mSuddenCommu.dispatchAttacker(attacker, target, &localMove);

            // Hit effect: the one of the attack's animation, or else the one for the
            // element.
            if (attacker->getMainAnimTarget()->getActParam()->getHitEffect() != nullptr) {
                u32 kind = attacker->getMainAnimTarget()->getActParam()->getHitEffect()->mTargetFlags & 0x7F;
                cf::CfObjectActor* who = target;
                if (!kind) who = attacker;
                CTaskGameEff::attachEffect(who, attacker,
                                           attacker->getMainAnimTarget()->getActParam()->getHitEffect()->mEffectId,
                                           attacker->getMainAnimTarget()->getActParam()->getHitEffect()->mMode);
            } else {
                if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_HIT_EFFECT_2) {
                    CTaskGameEff::attachEffect(target, attacker, sElementEffectTable[sub->mElem][1], 0);
                } else if (sub->mFlags & cf::CAttackParam::ARTS_FLAG_HIT_EFFECT_3) {
                    CTaskGameEff::attachEffect(target, attacker, sElementEffectTable[sub->mElem][2], 0);
                } else {
                    CTaskGameEff::attachEffect(target, attacker, sElementEffectTable[sub->mElem][0], 0);
                }
            }

            // Reactions and follow-up events, outside of the chain attack's own scenes.
            bool slotInstalled = false;
            bool isSelfTarget = true;
            if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) == 0) {
                u32 attackerId = attacker->mObjectId;
                if (attackerId != target->getTargetId()) {
                    isSelfTarget = false;
                }
                if (hasStatus(target, cf::ACTOR_STATE_OUT_OF_BATTLE)) isSelfTarget = false;
                if (hasStatus(target, cf::ACTOR_STATE_ANY_ACTION) ||
                    target->isStatusActive(cf::BATTLE_STATUS_ACT_FAIL) ||
                    target->isStatusActive(cf::BATTLE_STATUS_SWAY) ||
                    target->isStatusActive(cf::BATTLE_STATUS_SLEEP) ||
                    target->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
                    target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                    isSelfTarget = false;
                }

                if (target->isDead() != 0) {
                    if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_SPREAD)) attacker->setActorStatus(cf::ACTOR_STATE_TARGET_DEFEATED);
                    if (mChain.isActive()) {
                        mPartyGauge.addClamped(0x64);
                    }
                    driveAwardPair(target, attacker);
                    isSelfTarget = false;
                } else {
                    if ((localMove.mFlags[0].flags & cf::CActorMove::RESULT_CRITICAL) && target->isKind(cf::CfObject::KIND_PC)) {
                        cf::CBattleManager::spInstance->applyTensionEvent(target, nullptr, 0x16, 0);
                    }
                }

                if (isSelfTarget && (localMove.mFlags[1].flags & cf::CActorMove::MOVE_ATTACK)) {
                    if ((slotInstalled = target->isCounterRoll(localMove.mRolls[6]))) {
                        installSlot(target, attacker, cf::CAIActionEntry::AI_ACTION_TYPE_84);
                    }
                }

                if (hasStatus(attacker, cf::ACTOR_STATE_NOT_ATTACKED_YET)) {
                    if (localMove.mFlags[0].flags & cf::CActorMove::RESULT_BACK) {
                        if (checkFlag(BATTLE_FLAG_NO_ATTACK_YET) != 0) {
                            cf::CBattleManager::spInstance->applyTensionEvent(attacker, target, 2, 0);
                        }
                    }
                }
                if (localMove.mFlags[0].flags & cf::CActorMove::RESULT_CRITICAL) {
                    if (attacker->isKind(cf::CfObject::KIND_PC)) {
                        s32 v = 0;
                        if (attacker->getStatusTable()) attacker->getStatusTable()->GetSum(0x3A, &v);
                        cf::CBattleManager::spInstance->applyTensionEvent(attacker, target, 3, v);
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
                        cf::CBattleManager::spInstance->applyTensionEvent(attacker, target, 4, 0);
                    }
                    if (target->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
                        target->isStatusActive(cf::BATTLE_STATUS_SLEEP)) {
                        cf::CBattleManager::spInstance->applyTensionEvent(attacker, target, 5, 0);
                    }
                }

                {
                    s32 v = 0;
                    if (attacker->getStatusTable()) attacker->getStatusTable()->GetSum(0x74, &v);
                    if (localMove.mFlags[0].flags & (cf::CActorMove::RESULT_BLOCKED | cf::CActorMove::RESULT_STATUS_RESISTED)) {
                        cf::CBattleManager::spInstance->applyTensionEvent(attacker, nullptr, 0xD, v);
                    }
                    if (localMove.mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) {
                        cf::CBattleManager::spInstance->applyTensionEvent(attacker, nullptr, 0xE, v);
                    }
                    if (target->isStatusActive(cf::BATTLE_STATUS_FAINT)) {
                        if (attacker->findStatusEntry(cf::BATTLE_STATUS_FAINT_TENSION) != nullptr) {
                            attacker->addTension(attacker->findStatusEntry(cf::BATTLE_STATUS_FAINT_TENSION)->mValue);
                        }
                    }
                }

                attacker->applyStatusHeal(&localMove);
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
                            if (!mChain.isActive()) {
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
                                    CTaskGameEff::bindIndexedEffect(0x42, static_cast<cf::CfObjectMove*>(attacker));
                                    cf::CfSoundMan::playActorSound(0, 0x1B6, 0, 0, 0.6f);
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
                        if (target->getStatusTable() != nullptr &&
                            (target->findStatusEntry(cf::BATTLE_STATUS_SPIKE_B) != nullptr ||
                                target->findStatusEntry(cf::BATTLE_STATUS_SPIKE_AURA_B) != nullptr)) {
                            if (target->getStatusTable()->GetSum(0x5B, &v)) {
                                val = (s32)((f32)val * (1.0f + (f32)v / 100.0f));
                            }
                        }
                        if (attacker->isStatusActive(cf::BATTLE_STATUS_SPIKE_CUT)) {
                            rate -= 0.01f * (f32)attacker->findStatusEntry(cf::BATTLE_STATUS_SPIKE_CUT)->mValue;
                        }
                        if (attacker->getStatusTable() != nullptr) {
                            if (attacker->getStatusTable()->GetSum(0x57, &v)) {
                                rate -= 0.01f * (f32)v;
                            }
                        }
                        val = (s32)((f32)val * rate);
                        if (val < 1) val = 0;
                        if (attacker->isStatusActive(cf::BATTLE_STATUS_NO_DAMAGE)) val = 0;

                        if (resistTest(bs, 2, cat, 200)) {
                            val -= val * 2;
                        } else if (resistTest(bs, 0, cat, 100)) {
                            val *= 0.5f;
                        }

                        if (val != 0) {
                            attacker->applyDamage((f32)-val, cf::DAMAGE_TYPE_SPIKE, 0, 0);
                        }
                        CTaskGameEff::bindIndexedEffect(effectClass(cat), static_cast<cf::CfObjectMove*>(attacker));
                        cf::CfSoundMan::playActorSound(0, statusSound(cat), 0, 0, 0.6f);
                    }
                }
            }

            if (target->isDead() != 0) {
                CCharVoiceMan::playPairVoice(attacker, target);
                CCharVoiceMan::triggerBattleOrPlainVoice(target);
            } else {
                bool gaugeVoice = true, breakVoice = true;
                if (!(localMove.mFlags[0].flags & cf::CActorMove::RESULT_CRITICAL)) {
                    if (hasStatus(target, cf::ACTOR_STATE_KNOCK_BACK) == 0) breakVoice = false;
                }
                if (!breakVoice) {
                    if (hasStatus(target, cf::ACTOR_STATE_BLOWN_AWAY) == 0) gaugeVoice = false;
                }
                CCharVoiceMan::enqueueBreakAndGaugeVoice(target, attacker, gaugeVoice ? 1 : 0);
            }

            applyBattleDamage(attacker, target);

            bool frozen = false;
            if (target->isKind(cf::CfObject::KIND_ENE) && target->mDataIndex != 0 &&
                (u32)target->mDataIndex >= 0x9C5 && 0x9C7 >= target->mDataIndex &&
                    hasStatus(target, cf::ACTOR_STATE_ANY_CAST)) {
                frozen = true;
            }

            if (!slotInstalled && !hasStatus(target, cf::ACTOR_STATE_FALL_DOWN) &&
                !hasStatus(target, cf::ACTOR_STATE_GET_UP) &&
                !hasStatus(target, cf::ACTOR_STATE_KNOCK_BACK) && !hasStatus(target, cf::ACTOR_STATE_BLOWN_AWAY) &&
                    !hasStatus(target, 0x1B) && !frozen) {
                if (localMove.mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) {
                    if (!hasStatus(target, cf::ACTOR_STATE_ARTS) && !hasStatus(target, cf::ACTOR_STATE_TALENT_ARTS)) {
                        attacker->startAct(cf::ACTION_REPELLED, 0, -1, 1);
                        if (mChain.HasMemberEntry(target) == 0) {
                            target->startAct(cf::ACTION_GUARD, 0, -1, 1);
                        }
                    }
                } else if (localMove.mFlags[0].flags & 0x60) {
                    if (!hasStatus(target, cf::ACTOR_STATE_ARTS) && !hasStatus(target, cf::ACTOR_STATE_TALENT_ARTS)) {
                        attacker->startAct(cf::ACTION_REPELLED, 0, -1, 1);
                        if (localMove.mFlags[0].flags & cf::CActorMove::RESULT_ARMOUR) {
                            CTaskGameEff::bindIndexedEffect(0xB0, static_cast<cf::CfObjectMove*>(target));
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
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mKnockBackRotY = nw4r::math::Atan2FIdx(d.x, d.z) * 0.024543693f;
                            }
                            if (!mChain.isActive()) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mKnockBackSpeed = sub->getFacing();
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
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mBlowRotY = nw4r::math::Atan2FIdx(d.x, d.z) * 0.024543693f;
                            }
                            if (!mChain.isActive()) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->setLaunchSpeed(sub->getClampedRate(),
                                    sub->getScaledSpeed());
                            } else {
                                target->mTarget[0]->setLaunchSpeed(0.0f, ml::math::min(sub->getScaledSpeed(), 1.0f));
                            }
                            if (sub->getGaugeRate()) {
                                cf::CBattleStateEntry ev;
                                std::memset(&ev, 0, sizeof(ev));
                                ev.mGiverId = attacker->mObjectId;
                                ev.mSourceArts = sub;
                                ev.mId = cf::BATTLE_STATUS_FAINT;
                                ev.mGroup = cf::BATTLE_STATUS_FAINT;
                                if (emitBattleMoveEvents(attacker, target, &ev, &localMove) != 0) {
                                    target->setFaintTime(sub->getGaugeRate());
                                    target->addFaintGauge(1);
                                }
                            }
                            target->startAct(cf::ACTION_BLOWN_AWAY, 0, -1, 1);
                        }
                    } else if (!hasStatus(target, 0x800) && !hasStatus(target, cf::ACTOR_STATE_REVIVE) &&
                               !hasStatus(target, cf::ACTOR_STATE_ANY_ACTION) && appliedDamage > 0) {
                        target->startAct(0x4, 0, -1, 1);
                    }
                }
            }

            if (target->isDead() != 0) {
                spreadChainArtsHits(target, attacker, &localMove);
                unregisterBattleActor(target);
            }
        }
    } else {
        // The move was evaded or blocked.
        if (move->testFlag(cf::CActorMove::RESULT_EVADED) || move->testFlag(cf::CActorMove::RESULT_BLOCKED)) {
            localMove = *move;
            s32 attackerKind = getAttackerKind(attacker);

            CMenuBattleDamage::setSelectAnim2Flag(0);
            CMenuBattleDamage::setShowEfctPic(0);
            if (move->testFlag(cf::CActorMove::RESULT_BLOCKED)) {
                CMenuBattleDamage::setDamageType(cf::DAMAGE_TYPE_8);
            } else {
                CMenuBattleDamage::setDamageType(cf::DAMAGE_TYPE_4);
            }
            CMenuBattleDamage::setDamageDir(attackerKind);
            CMenuBattleDamage::notifyDamage(target->mObjectId, 0);

            {
                s32 v = 0;
                if (attacker->getStatusTable()) attacker->getStatusTable()->GetSum(0x74, &v);
                cf::CBattleManager::spInstance->applyTensionEvent(attacker, nullptr, 0xC, v);
            }
            mSuddenCommu.dispatchPartner(attacker, target);

            u32 attackerId = attacker->mObjectId;
            bool idMatch = true;
            if (attackerId != target->getTargetId()) {
                idMatch = false;
            }
            if (hasStatus(target, cf::ACTOR_STATE_ANY_ACTION) ||
                target->isStatusActive(cf::BATTLE_STATUS_ACT_FAIL) ||
                target->isStatusActive(cf::BATTLE_STATUS_SWAY) ||
                target->isStatusActive(cf::BATTLE_STATUS_SLEEP) ||
                target->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
                target->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                idMatch = false;
            }
            if (idMatch && (localMove.mFlags[1].flags & cf::CActorMove::MOVE_ATTACK)) {
                if (target->isCounterRoll(localMove.mRolls[6])) {
                    installSlot(target, attacker, cf::CAIActionEntry::AI_ACTION_TYPE_84);
                }
            }

            if (!hasStatus(target, cf::ACTOR_STATE_ANY_ACTION) && !hasStatus(target, cf::ACTOR_STATE_FALL_DOWN) &&
                !hasStatus(target, cf::ACTOR_STATE_GET_UP) && !hasStatus(target, cf::ACTOR_STATE_KNOCK_BACK) &&
                !hasStatus(target, cf::ACTOR_STATE_BLOWN_AWAY) && !hasStatus(target, 0x1B)) {
                if (mChain.HasMemberEntry(target) == 0) {
                    s32 chainSlot = 0;
                    if (localMove.mFlags[1].flags & cf::CActorMove::MOVE_ATTACK) {
                        chainSlot = sub->mIdx;
                        if (chainSlot >= 3) chainSlot -= 3;
                    } else if (localMove.mFlags[1].flags & cf::CActorMove::MOVE_ARTS) {
                        if (rand() & 1) chainSlot = 1;
                    }
                    static_cast<CActInput*>(target->getController())->mDamageVariant = chainSlot;
                    if (!hasStatus(target, cf::ACTOR_STATE_OUT_OF_BATTLE)) {
                        target->startAct(cf::ACTION_FLINCH, 0, -1, 1);
                    }
                }
            }

            if (target->isStatusActive(0xF4)) {
                target->addTp(5.0f);
            }

            if (attacker->getStatusTable() != nullptr) {
                s32 value, chance;
                f32 rate;
                if (attacker->getStatusTable()->QuerySumMaxFloat(0x32, &value, &chance, &rate) &&
                    (s32)localMove.mRolls[8] < chance) {
                    cf::CBattleStateEntry ev;
                    std::memset(&ev, 0, sizeof(ev));
                    ev.mId = cf::BATTLE_STATUS_ATTACK_SPEED_UP;
                    ev.mValue = value;
                    ev.mTimeLeft = rate;
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceKey = 0x32;
                    ev.mSource = cf::CBattleStateEntry::SOURCE_SELF_EVENT;
                    ev.mFlags |= cf::CBattleStateEntry::FLAG_SILENT | cf::CBattleStateEntry::FLAG_SELF_EVENT;
                    cf::CBattleManager::spInstance->applyBattleEvent(nullptr, attacker, &ev, nullptr);
                    CMenuBattleDamage::filterNotifyDamage(attacker->mObjectId, 0x32, 9);
                }
            }

            tickAwardCounter0B(attacker);
            CCharVoiceMan::tickPlayerVoiceCount(attacker);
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
                if (attacker->isDoubleAttackRoll(localMove.mRolls[7])) {
                    installSlot(attacker, target, cf::CAIActionEntry::AI_ACTION_TYPE_85);
                }
            }
        }
    }

    f32 statusRate = applyBattleStatusRate(attacker, &localMove);
    f32 rateMul = 1.0f;
    if (target->getStatusTable() != nullptr) {
        s32 percent;
        if (target->getStatusTable()->GetSum(0x6E, &percent)) {
            rateMul = rateMul + (f32)percent / 100.0f;
        }
    }
    if (target->isStatusActive(0xFE)) rateMul = 0.0f;
    if (statusRate < 0.0f) statusRate = 0.0f;
    if (rateMul < 0.0f) rateMul = 0.0f;

    s32 hateBase = (s32)localMove.mDamage;
    if (localMove.mFlags[0].flags & cf::CActorMove::RESULT_BARRIER) {
        if (localMove.mDamage < 0.0f) hateBase = (s32)localMove.mFullDamage;
        else hateBase = (s32)(localMove.mFullDamage - localMove.mDamage);
    }

    target->addHate(attacker, statusRate * (0.5f * hateBase), 0.0f, 0.0f);
    if (!(localMove.mFlags[0].flags & cf::CActorMove::RESULT_BARRIER) || !(localMove.mDamage < 0.0f)) {
        attacker->addHate(target, rateMul * (-hateBase * statusRate), 0.0f, 0.0f);
    }

    if (target->getTargetId() == 0) {
        target->setTargetId(attacker->mObjectId);
    }

    if (hasStatus(target, cf::ACTOR_STATE_NOT_HIT_YET)) {
        target->mObjectState->clearObjState(cf::ACTOR_STATE_NOT_HIT_YET);
    }
}

void cf::CBattleManager::processBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (target == nullptr) return;

    if (move->mFlags[0].flags & cf::CActorMove::RESULT_REFLECTED) {
        target = actor;
    } else {
        target = getObjectActor(findObjectById(move->mTargetId));
    }

    if (target->isDead() != 0) return;
    if (target->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD)) return;

    emitBattleEvents(actor, target, move);
    cf::CAttackParam* sub = move->mArts;

    if (move->mFlags[1].flags & cf::CActorMove::MOVE_SPREAD) {
        if (!isBattleActor(target) && target->isSameSide(actor) != 0) {
            return;
        }
    }

    // Counter damage and the reflect statuses.
    if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3 && move->getRoundedDamage() > 0) {
        if (target->isStatusActive(cf::BATTLE_STATUS_COUNTER_DAMAGE)) {
            target->findStatusEntry(cf::BATTLE_STATUS_COUNTER_DAMAGE);
            if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) {
                if (move->mArts == nullptr) return;

                s32 rem = (s32)move->mRolls[11] % 100;
                f32 rate = 1.0f;
                s32 th[3] = { move->mArts->getArtsLevel() / 2 + 3, move->mArts->getArtsLevel() + 10, 100 };
                f32 rates[3] = { 8.0f, 4.0f, 2.0f };
                for (int i = 0; i < 3; i++) {
                    if ((rem -= th[i]) < 0) {
                        rate = rates[i];
                        break;
                    }
                }

                if (target->getStatusTable() != nullptr) {
                    s32 v;
                    if (target->getStatusTable()->GetSum(0x5B, &v)) {
                        rate *= 1.0f + (f32)v / 100.0f;
                    }
                }

                int dmgFlags = damageFlags(move);
                f32 dmg = move->getRoundedDamage();
                s32 power = (s32)(dmg + (dmg > 0.0f ? 0.5 : -0.5));
                actor->applyDamage((f32)-(s32)(power * rate + (power * rate > 0.0f ? 0.5 : -0.5)), cf::DAMAGE_TYPE_SPIKE, 0, dmgFlags);
                CCharVoiceMan::enqueueDamageVoice(actor, target, (s32)(rate * (f32)-move->getRoundedDamage()));
                CCharVoiceMan::clearPlayerVoiceCount(target);
                pollAwardSequence(target, (s32)(rate * (f32)move->getRoundedDamage()), move);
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
                        if (!mChain.isActive()) {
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
                                CTaskGameEff::bindIndexedEffect(0x42, static_cast<cf::CfObjectMove*>(actor));
                                cf::CfSoundMan::playActorSound(0, 0x1B6, 0, 0, 0.6f);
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
                    if (target->getStatusTable() != nullptr &&
                        (target->findStatusEntry(cf::BATTLE_STATUS_SPIKE_B) != nullptr ||
                            target->findStatusEntry(cf::BATTLE_STATUS_SPIKE_AURA_B) != nullptr)) {
                        if (target->getStatusTable()->GetSum(0x5B, &v)) {
                            val = (s32)((f32)val * (1.0f + (f32)v / 100.0f));
                        }
                    }
                    if (actor->isStatusActive(cf::BATTLE_STATUS_SPIKE_CUT)) {
                        rate -= 0.01f * (f32)actor->findStatusEntry(cf::BATTLE_STATUS_SPIKE_CUT)->mValue;
                    }
                    if (actor->getStatusTable() != nullptr) {
                        if (actor->getStatusTable()->GetSum(0x57, &v)) {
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
                    CTaskGameEff::bindIndexedEffect(effectClass(cat), static_cast<cf::CfObjectMove*>(actor));
                    cf::CfSoundMan::playActorSound(0, statusSound(cat), 0, 0, 0.6f);
                }
            }
        }
    }

    if (!move->testFlag(cf::CActorMove::RESULT_BLOCKED) && target->isStatusActive(cf::BATTLE_STATUS_REFLECT) &&
        target->isSameSide(actor) == 0) {
        target->findStatusEntry(cf::BATTLE_STATUS_REFLECT);
        if ((move->mFlags[1].flags & cf::CActorMove::MOVE_ATTACK) ||
            ((move->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) && !(move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS))) {
            target = actor;
            move->mFlags[0].flags |= cf::CActorMove::RESULT_REFLECTED | cf::CActorMove::RESULT_SET;
        }
    }

    s32 hit = 0;
    f32 rateBonus = 0.0f;
    if (!move->testFlag(cf::CActorMove::RESULT_BLOCKED) || (sub->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF)) {
        u8 kind = sub->mSpCond;
        switch (kind) {
        case cf::CAttackParam::ARTS_COND_TARGET_ACTOR_TYPE_PARTY:
            if (actor->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) {
                if ((int)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED || (int)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED) hit = 1;
            } else {
                if ((int)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED) hit = 1;
            }
            break;
        case cf::CAttackParam::ARTS_COND_TARGET_ACTOR_TYPE_MECHON:
            if ((int)target->getFamily() == 3) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_MOVE_FLAG_01:
            if (move->mFlags[0].flags & cf::CActorMove::RESULT_FRONT) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_MOVE_FLAG_04:
            if (move->mFlags[0].flags & cf::CActorMove::RESULT_SIDE) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_MOVE_FLAG_02:
            if (move->mFlags[0].flags & cf::CActorMove::RESULT_BACK) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_ATTACKER_STATUS_C1:
            if (actor->isStatusActive(0xC1)) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_TARGET_DOWN:
            if (target->isStatusActive(cf::BATTLE_STATUS_DOWN)) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_TARGET_FAINT:
            if (target->isStatusActive(cf::BATTLE_STATUS_FAINT)) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_SELF_TARGET:
        {
            u32 selfId = actor->mObjectId;
            u32 id = target->getTargetId();
            if (id == selfId) hit = 1;
            break;
        }
        case cf::CAttackParam::ARTS_COND_TARGET_HP_BELOW_POWER:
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
        case cf::CAttackParam::ARTS_COND_MOVE_FLAG_04_PARTY:
            if ((move->mFlags[0].flags & cf::CActorMove::RESULT_SIDE) && (int)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_HIT_RATE_LOW:
            if (target->getHpRatio() < 0.15f) hit = 1;
            break;
        }

        if ((sub->mFlags & cf::CAttackParam::ARTS_FLAG_PROC_ON_SELF) && findFreeBattleSlot(move) == 0) hit = 0;
        if (hit && (u32)(sub->mSpCond - cf::CAttackParam::ARTS_COND_WEATHER_1) > 12 &&
            sub->mSpCond != cf::CAttackParam::ARTS_COND_NONE) {
            move->mFlags[0].flags |= cf::CActorMove::RESULT_CONDITION_MET | cf::CActorMove::RESULT_SET;
        }
        if (hit) {
            if (actor->isKind(cf::CfObject::KIND_PC) && sub->mSpCond != cf::CAttackParam::ARTS_COND_NONE) {
                mPartyGauge.addClamped(0x14);
            }
            if ((int)sub->mSpProc == cf::CAttackParam::ARTS_PROC_SPECIAL) {
                rateBonus += (f32)sub->mSpVal1 / 10.0f;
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
        ev.mTimeLeft = rateBonus + sub->getStatusTime();
        ev.mInterval = sub->mStInterval;
        switch (ev.mId) {
        case cf::BATTLE_STATUS_HEAL:
        case cf::BATTLE_STATUS_HEAL_BY_DEBUFFS:
            ev.mValue = (s32)-move->mDamage;
            CCharVoiceMan::enqueueHurtVoice(target, actor, move);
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
        case cf::CAttackParam::ARTS_PROC_ARTS_GAUGE:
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
            ev.mValue = 3;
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
        case cf::CAttackParam::ARTS_PROC_DOWN_FIXED:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceArts = sub;
            ev.mId = cf::BATTLE_STATUS_DOWN;
            ev.mValue = 3;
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
        case cf::CAttackParam::ARTS_PROC_HP_DAMAGE:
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
        case cf::CAttackParam::ARTS_PROC_EVENT_DC:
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
        case cf::CAttackParam::ARTS_PROC_EVENT_DEFAULT:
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
        case cf::CAttackParam::ARTS_PROC_EVENT_C1:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceArts = sub;
            ev.mId = 0xC1;
            ev.mTimeLeft = 5.0f;
            applyBattleEvent(actor, actor, &ev, move);
            break;
        }
    }

    // Hit reaction animation.
    if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3 &&
        !hasStatus(target, cf::ACTOR_STATE_ARTS) && !hasStatus(target, cf::ACTOR_STATE_TALENT_ARTS) &&
        !hasStatus(target, cf::ACTOR_STATE_FALL_DOWN) && !hasStatus(target, cf::ACTOR_STATE_GET_UP) &&
        !hasStatus(target, cf::ACTOR_STATE_KNOCK_BACK) &&
        !hasStatus(target, cf::ACTOR_STATE_BLOWN_AWAY) && !hasStatus(target, 0x1B)) {
        if (move->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) {
            actor->startAct(cf::ACTION_REPELLED, 0, -1, 1);
            if (mChain.HasMemberEntry(target) == 0) {
                target->startAct(cf::ACTION_GUARD, 0, -1, 1);
            }
        } else if (move->mFlags[0].flags & 0x60) {
            actor->startAct(cf::ACTION_REPELLED, 0, -1, 1);
            if (move->mFlags[0].flags & cf::CActorMove::RESULT_ARMOUR) {
                CTaskGameEff::bindIndexedEffect(0xB0, static_cast<cf::CfObjectMove*>(target));
            }
        } else if (!hasStatus(target, cf::ACTOR_STATE_TURNS) && !hasStatus(target, cf::ACTOR_STATE_BATTLE_START) &&
                   !hasStatus(target, cf::ACTOR_STATE_BATTLE_END)) {
            if (move->mFlags[0].flags & cf::CActorMove::RESULT_KNOCK_BACK) {
                faceAttacker(target, actor);
                ml::CVec3 d = *target->getPosVector() - *actor->getPosVector();
                if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mKnockBackRotY = actor->getRotY();
                } else {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mKnockBackRotY = nw4r::math::Atan2FIdx(d.x, d.z) * 0.024543693f;
                }
                if (!mChain.isActive()) {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mKnockBackSpeed = sub->getFacing();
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
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->mBlowRotY = nw4r::math::Atan2FIdx(d.x, d.z) * 0.024543693f;
                }
                if (!mChain.isActive()) {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->setLaunchSpeed(sub->getClampedRate(), sub->getScaledSpeed());
                } else {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->setLaunchSpeed(0.0f,
                        ml::math::min(sub->getScaledSpeed(), 1.0f));
                }
                if (sub->getGaugeRate()) {
                    target->setFaintTime(sub->getGaugeRate());
                    target->addFaintGauge(1);
                }
                target->startAct(cf::ACTION_BLOWN_AWAY, 0, -1, 1);
            } else if (!hasStatus(target, 0x800) && !hasStatus(target, cf::ACTOR_STATE_REVIVE)) {
                hasStatus(target, cf::ACTOR_STATE_ANY_ACTION);
            }
        }
    }

    if (actor->isSameSide(target) == 0) {
        target->addHate(actor, 1.0f, 0.0f, 0.0f);
    } else if (hasStatus(target, cf::ACTOR_STATE_NOT_HIT_YET)) {
        target->mObjectState->clearObjState(cf::ACTOR_STATE_NOT_HIT_YET);
    }
}

// Second part of arts of the types 4 to 6: checks the target, sends status event 0x12E or
// the default event, then handles the rest like an ordinary hit.
void cf::CBattleManager::followUpBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (target == nullptr) return;
    cf::CAttackParam* sub = move->mArts;
    if (!(actor->mKindFlags & cf::CfObject::KIND_PC)) return;
    if (actor->mDataIndex != cf::CHARA_MELIA) return;

    s32 freeSlot = findFreeBattleSlot(move);
    if ((move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) && actor->getMoveIndex() == 0 && freeSlot != 0) {
        // Chain-arts pass: pick the follow-up art per chain type.
        int boosted = actor->isStatusActive(cf::BATTLE_STATUS_FULL_TP);
        s32 type = CPcEffect07::start(target, -1, boosted, 0);
        switch (type) {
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
            if (entry->mValue != type) actor->addTp(5.0f);
            entry->mValue = type;
            entry->mTimeLeft = 5.0f;
        } else {
            cf::CBattleStateEntry ev;
            std::memset(&ev, 0, sizeof(ev));
            ev.mGiverId = actor->mObjectId;
            ev.mSourceArts = sub;
            ev.mId = cf::BATTLE_STATUS_LAST_ELEMENT;
            ev.mValue = type;
            ev.mTimeLeft = 5.0f;
            applyBattleEvent(actor, actor, &ev, nullptr);
        }
        actor->addTp(10.0f);
        cf::CActorMove* src = actor->getMoveAt(0);
        cf::CActorMove* dst = actor->getMoveAt(1);
        *dst = *src;
    } else if (move->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) {
        if (actor->getMoveIndex() != 1) return;
        int boosted = actor->isStatusActive(cf::BATTLE_STATUS_FULL_TP);
        if (sub == nullptr) return;
        if ((u32)(sub->mAtkType - cf::CAttackParam::ARTS_ATK_TYPE_5) <= 1) {
            updateBattleAction(actor, target, move);
        } else {
            processBattleMove(actor, target, move);
        }
        if (boosted) {
            u32 tbl[5] = { 80, 60, 40, 25, 10 };
            s32 points = move->mRolls[3];
            if (points < (s32)tbl[actor->getTensionLevel()]) {
                actor->setTp(0.0f);
            }
        }
    } else {
        processBattleMove(actor, target, move);
    }
}

// Damage the whole art is going to deal: works every hit out in turn and adds it up, then
// puts the move back as it was.
void cf::CBattleManager::preCalcTotalDamage(cf::CfObjectActor* actor, f32* outDamage, u32* outCount) {

    cf::CAttackParam* sub = actor->getSelectedMove()->mArts;
    cf::CfObjectActor* action = getObjectActor(
        findObjectById(actor->getSelectedMove()->mTargetId));

    *outDamage = 0.0f;
    *outCount = 0;
    if (action == nullptr) return;
    if (sub == nullptr) return;

    // An art of several hits, or a single one.
    if ((s32)sub->mDmgType == 1) *outCount = sub->mDmgTime;
    else *outCount = 1;

    // Bring the actors' values up to date.
    action->updateStats(nullptr);
    for (s32 i = 0; i < 3; i++) {
        cf::CfObjectActor* p = getObjectActor(cf::CfGameManager::getPlayer(i));
        if (p != nullptr && p != action) p->updateStats(nullptr);
    }
    actor->updateStats(nullptr);
    action->updateStats(nullptr);
    actor->clearMoves();

    // Work on a copy of the selected move.
    *actor->getMove() = *actor->getSelectedMove();

    // Hit points before the first hit.
    actor->getMove()->mAttackerHp = actor->getHp();
    actor->getMove()->mTargetHp = action->getHp();

    actor->getMove()->mHitsLeft = 0;
    actor->getMove()->mAbsorbLeft = 0;

    s32 idx = 0;
    while (idx < (s32)*outCount) {
        cf::CActorMove* slot = actor->getMove();
        slot->mFlags[1].flags |= cf::CActorMove::MOVE_PRECALCULATING | cf::CActorMove::MOVE_SET;
        cf::CBattleManager::spInstance->dispatchBattleAI(actor, action, slot);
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

void cf::CBattleManager::previewBattleDamage(cf::CVisionSub* actor, cf::CfObjectActor* obj, f32* outDamage, s32* outFlag) {
    cf::CAttackParam* subObj = obj->getMove()->mArts;
    cf::CfObjectActor* action = getObjectActor(findObjectById(
        obj->getMove()->mTargetId));

    *outDamage = 0.0f;
    *outFlag = 0;
    std::memset(actor->mStatusIds, 0, sizeof(actor->mStatusIds));

    if (action == nullptr) return;
    if (subObj == nullptr) return;

    // The value is already known.
    if (actor->mFlags & cf::CVisionSub::VISION_FATAL) {
        *outDamage = (f32)(s32)(intptr_t)actor->getVisionDamage();
        return;
    }

    // An art of several hits, or a single one.
    if ((s32)subObj->mDmgType == 1) {
        *outFlag = subObj->mDmgTime;
    } else {
        *outFlag = 1;
    }

    // Bring the actors' values up to date.
    action->updateStats(nullptr);
    for (s32 i = 0; i < 3; i++) {
        cf::CfObjectActor* player = getObjectActor(cf::CfGameManager::getPlayer(i));
        if (player != nullptr && player != action) {
            player->updateStats(nullptr);
        }
    }
    obj->updateStats(nullptr);
    action->updateStats(nullptr);

    actor->mMove.mFlags[1].flags &= ~cf::CActorMove::MOVE_DEFEATED;

    // Hit points before the first hit.
    {
        f32 dmg = obj->getHp();
        obj->getMove()->mAttackerHp = dmg;
    }
    {
        f32 dmg = action->getHp();
        obj->getMove()->mTargetHp = dmg;
    }
    obj->getMove()->mHitsLeft = 0;
    obj->getMove()->mAbsorbLeft = 0;

    // Clear the results of every hit.
    for (s32 i = 0; i < *outFlag; i++) {
        cf::CActorMove* slot = obj->getMoveAt(i);
        slot->mFlags[0].flags = 0;
        slot->mFlags[1].flags = (slot->mFlags[1].flags & 0xFFFF0000) | (slot->mFlags[1].flags & 0x00000FC0);
        clearDamage(slot);
    }

    // Work the hits out in turn.
    s32 idx = 0;
    while (idx < *outFlag) {
        cf::CActorMove* slot = obj->getMove();
        slot->mFlags[1].flags |= cf::CActorMove::MOVE_PRECALCULATING | cf::CActorMove::MOVE_SET;
        cf::CBattleManager::spInstance->dispatchBattleAI(obj, action, slot);
        slot->mFlags[1].flags &= ~cf::CActorMove::MOVE_PRECALCULATING;

        if (obj->getMoveIndex() == 0) {
            // The first hit gives the values to show, the others only add their flags.
            actor->mMove = *obj->getMove();
        } else {
            u32 fl = obj->getMove()->mFlags[0].flags;
            if (fl & cf::CActorMove::RESULT_SET) {
                actor->mMove.mFlags[0].flags |= fl;
            } else {
                actor->mMove.mFlags[1].flags |= fl;
            }
        }

        *(&actor->mMoves[obj->getMoveIndex()]) =
            *slot;

        if (slot->mFlags[1].flags & cf::CActorMove::MOVE_DEFEATED) {
            actor->mStatusIds[0] = 0;
            actor->mMove.mFlags[1].flags |= cf::CActorMove::MOVE_DEFEATED | cf::CActorMove::MOVE_SET;
            actor->mStatusIds[1] = 0;
        }

        accumulateMoveDamage(*outDamage, slot);
        obj->pushMove();

        if (slot->mAttackerHp < 0.0f) break;
        idx++;
    }

    // Put the move back.
    obj->resetMoveIndex();
    cf::CActorMove* src = obj->getMove();
    cf::CActorMove* dst = obj->getSelectedMove();
    *dst = *src;

    if (*outDamage < 0.0f) *outDamage = 0.0f;
    if (*outFlag > 1) actor->mMove.mDamage = *outDamage;
}

// The target has been defeated: ends its status, brings the party's arts up to date and
// gives the party the effects of skills that follow a victory.
void cf::CBattleManager::spreadChainArtsHits(cf::CfObjectActor* target, cf::CfObjectActor* attacker, cf::CActorMove* move) {
    s32 out14, out10;
    f32 out0c;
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
        if (mActorList1.find(target) == mActorList1.end()) {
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
                    ? (s32)((move->mFlags[0].flags >> 14) & 1)
                    : 0;
                cf::CtrlObjectParamEntry* arts = CtrlObjectParamWork::getCharEntry(i);
                arts->giveRewards(
                    (target)->getExp(),
                    (target)->getAp(),
                    (target)->getLevel(), flag, 0, 0);
            }
        }

        {
            int cnt = mActorList3.size();
            if (cnt <= 1) {
                CCharVoiceMan::flagBattleActiveVoice();
                pollAwardBattleStart();
                cf::CHelpManager::sInstance->dispatchScenarioHelp();
            } else if (attacker->mKindFlags & cf::CfObject::KIND_PC) {
                CfEnumListHolder holder;
                holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);

                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* obj = getObjectActor(holder.get()->getObjectAt(i));
                    if (obj == attacker) {
                        if ((obj)->getStatusTable() &&
                            (obj)->getStatusTable()->QuerySumMaxFloat(0x35, &out14, &out10, &out0c) &&
                            ml::math::mtRand(100) < out10) {
                            // Skill 0x35 gives the whole party this effect.
                            std::memset(&ev, 0, sizeof(ev));
                            ev.mValue = out14;
                            ev.mTimeLeft = out0c;
                            ev.mId = cf::BATTLE_STATUS_ATTACK_SPEED_UP;
                            for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                                cf::CfObjectActor* sub = getObjectActor(holder.get()->getObjectAt(j));
                                ev.mGiverId = sub->mObjectId;
                                ev.mSourceKey = 0x35;
                                ev.mSource = cf::CBattleStateEntry::SOURCE_SELF_EVENT;
                                ev.mFlags |= cf::CBattleStateEntry::FLAG_SILENT | cf::CBattleStateEntry::FLAG_SELF_EVENT;
                                cf::CBattleManager::spInstance->applyBattleEvent(nullptr, sub, &ev, nullptr);
                                CMenuBattleDamage::filterNotifyDamage(sub->mObjectId, 0x35, 9);
                            }
                        }
                    }
                    if (obj != attacker) {
                        if (obj->getStatusTable() &&
                            obj->getStatusTable()->QuerySumFloat(0x13, &out14, &out0c)) {
                            // Skill 0x13 answers a victory of someone else.
                            std::memset(&ev, 0, sizeof(ev));
                            ev.mValue = out14;
                            ev.mTimeLeft = out0c;
                            ev.mId = cf::BATTLE_STATUS_ETH_UP;
                            ev.mGiverId = obj->mObjectId;
                            ev.mSourceKey = 0x13;
                            ev.mSource = cf::CBattleStateEntry::SOURCE_SELF_EVENT;
                            ev.mFlags |= cf::CBattleStateEntry::FLAG_SILENT | cf::CBattleStateEntry::FLAG_SELF_EVENT;
                            cf::CBattleManager::spInstance->applyBattleEvent(nullptr, obj, &ev, nullptr);
                            CMenuBattleDamage::filterNotifyDamage(obj->mObjectId, 0x13, 9);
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

    CCharVoiceMan::triggerBattleOrPlainVoice(target);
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
        for (reslist<cf::CfObjectActor*>::iterator it = mActorList3.begin();
             it != mActorList3.end(); ++it) {
            cf::CfObjectActor* obj = *it;
            if (obj != target && obj->isDead() == 0) {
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
        for (reslist<cf::CfObjectActor*>::iterator it = mActorList2.begin();
             it != mActorList2.end(); ++it) {
            cf::CfObjectActor* obj = *it;
            if (obj != target && obj->isDead() == 0) {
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

// Makes the other side forget its hate against the actor.
void cf::CBattleManager::sendActorEvent(cf::CfObjectActor* target) {
    if (target == nullptr) return;

    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) return;

    if (target->mKindFlags & cf::CfObject::KIND_PC) {
        for (reslist<cf::CfObjectActor*>::iterator it = mActorList3.begin(); it != mActorList3.end(); ++it) {
            cf::CfObjectActor* actor = *it;
            if (actor != target) {
                actor->clearHate(target->mObjectId);
            }
        }
    } else {
        for (reslist<cf::CfObjectActor*>::iterator it = mActorList2.begin(); it != mActorList2.end(); ++it) {
            cf::CfObjectActor* actor = *it;
            if (actor != target) {
                actor->clearHate(target->mObjectId);
            }
        }
    }
}

// First actor in the battle, or null.
cf::CfObjectActor* cf::CBattleManager::getFirstActor() {
    if (mActorList1.empty()) return nullptr;
    return mActorList1.front();
}

// The actor in the battle after the one given, or null.
cf::CfObjectActor* cf::CBattleManager::getNextActor(CfObject* obj) {
    if (obj == nullptr) return nullptr;

    reslist<CfObjectActor*>::iterator it = mActorList1.begin();
    while (it != mActorList1.end() && *it != obj)
        ++it;
    if (it != mActorList1.end()) {
        ++it;
        if (it != mActorList1.end()) return *it;
    }
    return nullptr;
}

int cf::CBattleManager::tryEngageVision(cf::CfObjectActor* obj, cf::CActorMove* move) {
    return mVision.tryEngageCutscene(obj, move);
}

int cf::CBattleManager::setupVision(cf::CfObjectActor* obj, cf::CfObjectActor* obj2) {
    if (cf::CBattleManager::spInstance != nullptr) {
        return mVision.setupEngagement(obj, obj2);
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
            objects.get()->startEnumObjects((cf::CfObjEnumList::ENUM_BIT_22 | cf::CfObjEnumList::ENUM_NPC |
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
                // These objects take part in the vision.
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
        CMenuBattleDamage::filterNotifyDamage(actor->mObjectId, id, 9);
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
    s32 roll = move != nullptr ? move->mRolls[12] : ml::math::mtRand(100);
    return roll < entry->mValue;
}

// Checks whether a battle event of a move takes hold of actorB, and works out the values that depend on both actors.
// Sets the resisted or immune flag of the move when it does not. The three ways out at the end stay gotos: retail has
// each of them once, but one copy for each plain return in front of them.
s32 cf::CBattleManager::emitBattleMoveEvents(cf::CfObjectActor* actorA, cf::CfObjectActor* actorB, cf::CBattleStateEntry* evt, cf::CActorMove* stat) {
    cf::CActorStats* statsA = actorA->getCurrentStats();
    actorB->getCurrentStats();

    cf::CAttackParam* subObj = evt->mSourceArts;
    if (subObj == nullptr && stat != nullptr) {
        subObj = stat->mArts;
    }
    if (stat != nullptr) {
        evt->mMoveSerial = stat->mSerial;
    }

    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VOICE_EVENT)) return 0;

    if (actorB->isDead()) return 0;
    if (stat != nullptr && (stat->mFlags[1].flags & cf::CActorMove::MOVE_DEFEATED)) return 0;

    if (actorB->hasAntiState((evt->mId))) goto fail_1000;

    if (actorB->hasResiState((evt->mId))) {
        // Resistance: a fixed chance, for break (18) by the target's size.
        s32 threshold = 50;
        if (evt->mId == cf::BATTLE_STATUS_BREAK) {
            s32 type = actorB->mSize;
            if (type == 1) threshold = 20;
            if (type == 2) threshold -= 20;
            if (type == 3) threshold += 20;
            if (type == 4) threshold += 50;
            if (type == 5) threshold += 50;
            if (actorB->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES) threshold += 30;
            if (mChain.isActive()) threshold = 0;
        }
        if (stat != nullptr) {
            if ((s32)stat->mRolls[11] % 100 < threshold) goto fail_10;
        } else {
            if (ml::math::mtRand(100) < threshold) return 0;
        }
    }

    // Status 39 guards against debuffs by chance.
    if (actorB->isStatusActive(cf::BATTLE_STATUS_DEBUFF_GUARD) != nullptr) {
        if (actorB != actorA || evt->mId != cf::BATTLE_STATUS_TARGET_LOCK) {
            if (isBattleEventKind1(evt->mId)) {
                cf::CBattleStateEntry* e = actorB->findStatusEntry(cf::BATTLE_STATUS_DEBUFF_GUARD);
                if (e != nullptr) {
                    s32 roll = stat != nullptr ? stat->mRolls[12] : ml::math::mtRand(100);
                    if (roll < e->mValue) goto fail_10;
                }
            }
        }
    }

    // Status 206 guards against arts up to its level.
    if (actorB->isStatusActive(cf::BATTLE_STATUS_ARTS_GUARD) != nullptr) {
        if (stat != nullptr && (stat->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS)) {
            if (isBattleStatusKind1(evt->mId)) {
                cf::CBattleStateEntry* e = actorB->findTopStatusEntry(cf::BATTLE_STATUS_ARTS_GUARD);
                if (e->mValue >= subObj->getArtsLevel()) {
                    stat->mFlags[0].flags |= cf::CActorMove::RESULT_ARTS_GUARDED | cf::CActorMove::RESULT_SET;
                    goto fail_10;
                }
            }
        }
    }

    // Resistance against the kind of status.
    {
        int sel = getBuffElement(evt->mId);
        cf::CActorStats* bs = actorB->getCurrentStats();
        if (resistTest(bs, 1, sel, 150)) goto fail_1000;
        if (resistTest(bs, 0, sel, 100)) {
            if (stat != nullptr) {
                if ((s32)stat->mRolls[10] % 100 < 50) goto fail_10;
            } else {
                if (ml::math::mtRand(100) < 50) goto fail_10;
            }
        }
    }

    // Skill 124 guards against bad statuses by chance.
    if (actorB->getStatusTable() != nullptr) {
        s32 val;
        if (stat != nullptr) {
            if (isBattleStatusKind1(evt->mId) &&
                actorB->getStatusTable()->GetSum(124, &val) &&
                (s32)stat->mRolls[12] < val) goto fail_10;
        } else {
            if (isBattleStatusKind1(evt->mId) &&
                actorB->getStatusTable()->GetSum(124, &val) &&
                ml::math::mtRand(100) < val) goto fail_10;
        }
    }

    switch (evt->mId) {
    case cf::BATTLE_STATUS_TARGET_LOCK:
        if (actorB->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK_GUARD) != nullptr) {
            if (actorB != actorA) {
                cf::CBattleStateEntry* e = actorB->findStatusEntry(cf::BATTLE_STATUS_TARGET_LOCK_GUARD);
                s32 roll = stat != nullptr ? stat->mRolls[12] : ml::math::mtRand(100);
                if (roll < e->mValue) goto fail_10;
            }
        }
        break;

    case cf::BATTLE_STATUS_ATTACK_SPEED_DOWN:
        if (actorB->isStatusActive(cf::BATTLE_STATUS_ATTACK_SPEED_DOWN_GUARD) != nullptr &&
            rollStatusGuard(actorB, cf::BATTLE_STATUS_ATTACK_SPEED_DOWN_GUARD, stat)) goto fail_10;
        break;

    case cf::BATTLE_STATUS_MOVE_SPEED_DOWN:
        break;

    case cf::BATTLE_STATUS_SLEEP:
        if (actorB->isStatusActive(cf::BATTLE_STATUS_SLEEP_GUARD) != nullptr &&
            rollStatusGuard(actorB, cf::BATTLE_STATUS_SLEEP_GUARD, stat)) goto fail_10;
        break;

    case cf::BATTLE_STATUS_BIND:
        if (actorB->isStatusActive(cf::BATTLE_STATUS_BIND_GUARD) != nullptr &&
            rollStatusGuard(actorB, cf::BATTLE_STATUS_BIND_GUARD, stat)) goto fail_10;
        break;

    case cf::BATTLE_STATUS_ACT_FAIL:
        if (actorB->isStatusActive(cf::BATTLE_STATUS_ACT_FAIL_GUARD) != nullptr &&
            rollStatusGuard(actorB, cf::BATTLE_STATUS_ACT_FAIL_GUARD, stat)) goto fail_10;
        break;

    case 8:
        break;

    case 10:
        break;

    case cf::BATTLE_STATUS_NO_DEFENCE:
        if (actorB->isStatusActive(cf::BATTLE_STATUS_NO_DEFENCE_GUARD) != nullptr &&
            rollStatusGuard(actorB, cf::BATTLE_STATUS_NO_DEFENCE_GUARD, stat)) goto fail_10;
        break;

    case cf::BATTLE_STATUS_SWAY:
        if (actorB->isStatusActive(cf::BATTLE_STATUS_SWAY_GUARD) != nullptr &&
            rollStatusGuard(actorB, cf::BATTLE_STATUS_SWAY_GUARD, stat)) goto fail_10;
        break;

    case cf::BATTLE_STATUS_ARTS_SEAL:
        if (actorB->isStatusActive(cf::BATTLE_STATUS_ARTS_SEAL_GUARD) != nullptr &&
            rollStatusGuard(actorB, cf::BATTLE_STATUS_ARTS_SEAL_GUARD, stat)) goto fail_10;
        break;

    // Topple if the target can be toppled, otherwise event 6.
    case cf::BATTLE_STATUS_DOWN_OR_BIND: {
        if (((u32)actorA & 3) != 0) break;
        if ((u32)actorA < 0x80000000u) break;
        if ((u32)actorA >= 0x93800000u) break;
        if (((u32)actorB & 3) != 0) break;
        if ((u32)actorB < 0x80000000u) break;
        if ((u32)actorB >= 0x93800000u) break;

        cf::CActorMove* moveA = actorA->getMove();
        u32 brk = 0;
        if (*actorB->getDownGuard() == 7) brk = 1;
        s32 d = actorB->getLevel() - actorA->getLevel();
        if (d > 10) brk = 1;

        if (brk == 0 && !hasStatus(actorB, cf::ACTOR_STATE_OUT_OF_BATTLE) &&
            actorB->isStatusActive(cf::BATTLE_STATUS_NO_REACTION) == nullptr) {
            // Chance by the target's size and the art's level.
            f32 power = 0.0f;
            s32 type = actorB->mSize;
            if (type == 1) power = 75.0f;
            else if (type == 2) power = 50.0f;
            else if (type == 3) power = 25.0f;
            else if (type == 4) power = 15.0f;
            else if (type == 5) power = 10.0f;
            else if (type == 6) power = 0.0f;
            cf::CAttackParam* sub = moveA->mArts;
            if (((u32)sub & 3) == 0 && (u32)sub >= 0x80000000u && (u32)sub < 0x93800000u) {
                power += 2.5f * (f32)sub->getArtsLevel();
            }
            s32 roll = IsValidPtr(stat) ? stat->mRolls[12] : ml::math::mtRand(100);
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
            if (!emitBattleMoveEvents(actorA, actorB, &buf, stat)) goto fail_10;
        } else {
            buf.mFlags |= cf::CBattleStateEntry::FLAG_SILENT;
            if (emitBattleMoveEvents(actorA, actorB, &buf, stat) == 0) {
                buf.mFlags &= ~cf::CBattleStateEntry::FLAG_SILENT;
                buf.mId = cf::BATTLE_STATUS_BIND;
                if (!emitBattleMoveEvents(actorA, actorB, &buf, stat)) goto fail_10;
            }
        }
        break;
    }

    // Topple: needs a broken target.
    case cf::BATTLE_STATUS_DOWN: {
        if (hasStatus(actorB, cf::ACTOR_STATE_ARTS)) {
            if (actorB->getMove()->mFlags[1].flags & cf::CActorMove::MOVE_PRECALCULATED) goto fail;
        }
        if (actorB->mKindFlags & cf::CfObject::KIND_PC) {
            if (mActorList3.size() == 0) goto fail;
        }
        if (actorA != nullptr) {
            cf::CActorMove* tgt = stat != nullptr ? stat : actorA->getMove();
            if (tgt->mFlags[0].flags & cf::CActorMove::RESULT_EVADED) goto fail;
            if (tgt->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) goto fail;
            if (hasStatus(actorB, cf::ACTOR_STATE_OUT_OF_BATTLE)) goto fail;
            if (!(evt->mValue & cf::CBattleStateEntry::DOWN_CERTAIN)) {
                u32 r = 0;
                if (*actorB->getDownGuard() & cf::CActorParam::GUARD_IMMUNE) r = 1;
                if (actorB->isStatusActive(cf::BATTLE_STATUS_NO_DOWN) != nullptr) r = 1;
                if (actorB->isStatusActive(cf::BATTLE_STATUS_NO_REACTION) != nullptr) r = 1;
                if (r) goto fail_1000;
            }
            u32 r = 0;
            if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_IGNORES_GUARD | cf::CBattleStateEntry::DOWN_CERTAIN))) {
                if (actorB->isStatusActive(cf::BATTLE_STATUS_DOWN_GUARD) != nullptr &&
                    rollStatusGuard(actorB, cf::BATTLE_STATUS_DOWN_GUARD, stat)) r = 1;
                if (actorB->mActorFlags & cf::CActorParam::ACTOR_FLAG_ONLY_CHAIN_DOWN) {
                    if (!(tgt->mFlags[0].flags & cf::CActorMove::RESULT_IN_CHAIN)) r = 1;
                }
            }
            if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_NEEDS_NO_BREAK | cf::CBattleStateEntry::DOWN_CERTAIN))) {
                if (actorB->isStatusActive(cf::BATTLE_STATUS_BREAK) == nullptr &&
                    actorB->isStatusActive(cf::BATTLE_STATUS_DOWN) == nullptr &&
                    (actorB->mKindFlags & cf::CfObject::KIND_ENE)) r = 1;
                if (r) goto fail_10;
            }
        } else {
            if (hasStatus(actorB, cf::ACTOR_STATE_OUT_OF_BATTLE)) goto fail;
            if (!(evt->mValue & cf::CBattleStateEntry::DOWN_CERTAIN)) {
                u32 r = 0;
                if (*actorB->getDownGuard() & cf::CActorParam::GUARD_IMMUNE) r = 1;
                if (actorB->isStatusActive(cf::BATTLE_STATUS_NO_DOWN) != nullptr) r = 1;
                if (actorB->isStatusActive(cf::BATTLE_STATUS_NO_REACTION) != nullptr) r = 1;
                if (r) goto fail_1000;
            }
            u32 r = 0;
            if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_IGNORES_GUARD | cf::CBattleStateEntry::DOWN_CERTAIN))) {
                if (actorB->isStatusActive(cf::BATTLE_STATUS_DOWN_GUARD) != nullptr &&
                    rollStatusGuard(actorB, cf::BATTLE_STATUS_DOWN_GUARD, stat)) goto fail_10;
            }
            if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_NEEDS_NO_BREAK | cf::CBattleStateEntry::DOWN_CERTAIN))) {
                if (actorB->isStatusActive(cf::BATTLE_STATUS_BREAK) == nullptr &&
                    actorB->isStatusActive(cf::BATTLE_STATUS_DOWN) == nullptr &&
                    (actorB->mKindFlags & cf::CfObject::KIND_ENE)) r = 1;
                if (r) goto fail_10;
            }
        }
        evt->mSourceKey = 0;
        evt->mGiverId = 0;
        break;
    }

    // Daze: needs a toppled target.
    case cf::BATTLE_STATUS_FAINT: {
        if (hasStatus(actorB, cf::ACTOR_STATE_ARTS)) {
            if (actorB->getMove()->mFlags[1].flags & cf::CActorMove::MOVE_PRECALCULATED) goto fail;
        }
        if (actorB->mKindFlags & cf::CfObject::KIND_PC) {
            if (mActorList3.size() == 0) goto fail;
        }
        if (actorA != nullptr) {
            cf::CActorMove* tgt = stat != nullptr ? stat : actorA->getMove();
            if (tgt->mFlags[0].flags & cf::CActorMove::RESULT_EVADED) goto fail;
            if (tgt->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) goto fail;
            if (hasStatus(actorB, cf::ACTOR_STATE_OUT_OF_BATTLE)) goto fail;
            if (!(evt->mFlags & cf::CBattleStateEntry::FLAG_NO_FAINT_CHECKS)) {
                if (!(evt->mValue & cf::CBattleStateEntry::DOWN_CERTAIN)) {
                    u32 r = 0;
                    if (*actorB->getFaintGuard() & cf::CActorParam::GUARD_IMMUNE) r = 1;
                    if (actorB->isStatusActive(cf::BATTLE_STATUS_NO_FAINT) != nullptr) r = 1;
                    if (actorB->isStatusActive(cf::BATTLE_STATUS_NO_REACTION) != nullptr) r = 1;
                    if (r) goto fail_10;
                }
                u32 r = 0;
                if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_IGNORES_GUARD |
                    cf::CBattleStateEntry::DOWN_CERTAIN))) {
                    if (actorB->isStatusActive(cf::BATTLE_STATUS_FAINT_GUARD) != nullptr &&
                        rollStatusGuard(actorB, cf::BATTLE_STATUS_FAINT_GUARD, stat)) r = 1;
                    if (actorB->mActorFlags & cf::CActorParam::ACTOR_FLAG_ONLY_CHAIN_DOWN) {
                        if (!(tgt->mFlags[0].flags & cf::CActorMove::RESULT_IN_CHAIN)) r = 1;
                    }
                }
                if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_NEEDS_NO_BREAK |
                    cf::CBattleStateEntry::DOWN_CERTAIN))) {
                    if (actorB->isStatusActive(cf::BATTLE_STATUS_DOWN) == nullptr && (actorB->mKindFlags & cf::CfObject::KIND_ENE)) r = 1;
                    if (r) goto fail_10;
                }
                // Skills that lengthen or shorten the daze.
                if (actorA->isStatusActive(cf::BATTLE_STATUS_FAINT_LONGER) != nullptr) {
                    s32 v = actorA->findStatusEntry(cf::BATTLE_STATUS_FAINT_LONGER)->mValue;
                    f32 ratio = (f32)v / 100.0f;
                    evt->mTimeLeft = evt->mTimeLeft * (1.0f + ratio);
                } else if (actorA->isStatusActive(cf::BATTLE_STATUS_FAINT_SHORTER) != nullptr) {
                    s32 v = actorA->findStatusEntry(cf::BATTLE_STATUS_FAINT_SHORTER)->mValue;
                    f32 ratio = (f32)v / 100.0f;
                    evt->mTimeLeft = evt->mTimeLeft / (1.0f + ratio);
                }
            }
        } else {
            if (hasStatus(actorB, cf::ACTOR_STATE_OUT_OF_BATTLE)) goto fail;
            if (actorB->isStatusActive(cf::BATTLE_STATUS_NO_REACTION) != nullptr) goto fail;
            if (!(evt->mFlags & cf::CBattleStateEntry::FLAG_NO_FAINT_CHECKS)) {
                if (!(evt->mValue & cf::CBattleStateEntry::DOWN_CERTAIN)) {
                    u32 r = 0;
                    if (*actorB->getFaintGuard() & cf::CActorParam::GUARD_IMMUNE) r = 1;
                    if (actorB->isStatusActive(cf::BATTLE_STATUS_NO_FAINT) != nullptr) r = 1;
                    if (actorB->isStatusActive(cf::BATTLE_STATUS_NO_REACTION) != nullptr) r = 1;
                    if (r) goto fail_10;
                }
                u32 r = 0;
                if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_IGNORES_GUARD |
                    cf::CBattleStateEntry::DOWN_CERTAIN))) {
                    if (actorB->isStatusActive(cf::BATTLE_STATUS_FAINT_GUARD) != nullptr &&
                        rollStatusGuard(actorB, cf::BATTLE_STATUS_FAINT_GUARD, stat)) r = 1;
                }
                if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_NEEDS_NO_BREAK |
                    cf::CBattleStateEntry::DOWN_CERTAIN))) {
                    if (actorB->isStatusActive(cf::BATTLE_STATUS_DOWN) == nullptr && (actorB->mKindFlags & cf::CfObject::KIND_ENE)) r = 1;
                    if (r) goto fail_10;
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
        if (actorB->isStatusActive(cf::BATTLE_STATUS_DOT_A_CUT) != nullptr) {
            if (actorB->findStatusEntry(cf::BATTLE_STATUS_DOT_A_CUT)->mValue >= 100) goto fail_10;
        }
        break;
    case cf::BATTLE_STATUS_DOT_B:
        if (actorB->isStatusActive(cf::BATTLE_STATUS_DOT_B_CUT) != nullptr) {
            if (actorB->findStatusEntry(cf::BATTLE_STATUS_DOT_B_CUT)->mValue >= 100) goto fail_10;
        }
        break;
    case cf::BATTLE_STATUS_DOT_C:
        if (actorB->isStatusActive(cf::BATTLE_STATUS_DOT_C_CUT) != nullptr) {
            if (actorB->findStatusEntry(cf::BATTLE_STATUS_DOT_C_CUT)->mValue >= 100) goto fail_10;
        }
        break;
    case cf::BATTLE_STATUS_DOT_D:
        if (actorB->isStatusActive(cf::BATTLE_STATUS_DOT_D_CUT) != nullptr) {
            if (actorB->findStatusEntry(cf::BATTLE_STATUS_DOT_D_CUT)->mValue >= 100) goto fail_10;
        }
        break;

    case cf::BATTLE_STATUS_STR_DOWN:
        if (actorB->getStatusTable() != nullptr) {
            if (actorB->getStatusTable()->TestBit(0x7B)) goto fail_10;
            if (actorB->getStatusTable()->TestBit(0x66)) goto fail_10;
        }
        break;

    case cf::BATTLE_STATUS_ETH_DOWN:
        if (actorB->getStatusTable() != nullptr) {
            if (actorB->getStatusTable()->TestBit(0x7D)) goto fail_10;
            if (actorB->getStatusTable()->TestBit(0x66)) goto fail_10;
        }
        break;

    case cf::BATTLE_STATUS_AGI_DOWN:
    case cf::BATTLE_STATUS_MAX_HP_DOWN:
        if (actorB->getStatusTable() != nullptr) {
            if (actorB->getStatusTable()->TestBit(0x66)) goto fail_10;
        }
        break;

    case cf::BATTLE_STATUS_PHYS_RESIST_DOWN:
    case cf::BATTLE_STATUS_ETHER_RESIST_DOWN:
        if (actorB->getStatusTable() != nullptr) {
            if (actorB->getStatusTable()->TestBit(0x66)) goto fail_10;
        }
        break;

    // Instant defeat by chance.
    case cf::BATTLE_STATUS_INSTANT_DEATH:
        if (actorB->isStatusActive(cf::BATTLE_STATUS_INSTANT_DEATH_GUARD) != nullptr &&
            rollStatusGuard(actorB, cf::BATTLE_STATUS_INSTANT_DEATH_GUARD, stat)) goto fail_10;
        if (stat != nullptr) {
            if ((s32)stat->mRolls[11] % 100 >= evt->mValue) goto fail;
            // Both branches do the same.
            if (subObj != nullptr && (int)subObj->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3) {
                if (actorA != actorB) {
                    if (stat->mDamage < actorB->getMaxHp()) stat->mDamage = actorB->getMaxHp();
                }
            } else {
                if (actorA != actorB) {
                    if (stat->mDamage < actorB->getMaxHp()) stat->mDamage = actorB->getMaxHp();
                }
            }
        } else {
            if (ml::math::mtRand(100) >= evt->mValue) goto fail_10;
        }
        if (stat != nullptr) {
            stat->mFlags[0].flags |= cf::CActorMove::RESULT_INSTANT_DEATH | cf::CActorMove::RESULT_SET;
            actorB->isStatusActive(cf::BATTLE_STATUS_SURVIVE);
            actorB->isStatusActive(cf::BATTLE_STATUS_SURVIVE_2);
        }
        break;

    // A random amount.
    case cf::BATTLE_STATUS_DRAIN_HP: {
        if (stat == nullptr) break;
        s32 span = evt->mValue2 - evt->mValue + 1;
        s32 base = evt->mValue + ((s32)stat->mRolls[11] % span);
        stat->mAddedDamage = (f32)base;
        base *= stat->mDamageRate + calcBattleDamage(actorA, actorA, stat);
        stat->mFullDamage = (f32)base;
        break;
    }

    // A share of the target's hit points.
    case cf::BATTLE_STATUS_DRAIN_HP_RATE: {
        if (stat == nullptr) break;
        s32 base = subObj->getStatusValue();
        base = (s32)(0.01f * ((f32)base * actorB->getMaxHp()));
        stat->mAddedDamage = (f32)base;
        base *= stat->mDamageRate + calcBattleDamage(actorA, actorA, stat);
        stat->mFullDamage = (f32)base;
        break;
    }

    // Damage that goes against the target at once.
    case cf::BATTLE_STATUS_HEAL:
    case cf::BATTLE_STATUS_HEAL_BY_DEBUFFS: {
        if (stat == nullptr) break;
        s16 mult = statsA->atkEth;
        f32 scaled = 0.01f * (f32)(s32)stat->mRolls[0];
        s32 minRate = subObj->getRate(0);
        s32 maxRate = subObj->getRate(1);
        f32 power = scaled * (f32)(maxRate - minRate);
        f64 rnd = power > 0.0f ? 0.5 : -0.5;
        f32 rounded = (f32)(s32)(power + rnd);
        s32 baseRate = subObj->getRate(0);
        f32 pct = 0.01f * (rounded + (f32)baseRate);
        stat->mDamage = (f32)mult * pct;
        f32 dmg = calcBattleDamage(actorA, actorB, stat);
        f32 total = stat->mDamageRate + dmg;
        if (actorA->mKindFlags & cf::CfObject::KIND_PC) {
            if (actorA->mDataIndex == cf::CHARA_SHARLA) {
                s16 bonus = subObj->mTp;
                f32 gauge = actorA->getTp();
                s32 v = (s32)(gauge + (f32)bonus);
                if (v < 0) v = 0;
                else if (v > 100) v = 100;
                total += (f32)(50 - v) / 200.0f;
            }
        }
        if (subObj->mStType == cf::BATTLE_STATUS_HEAL_BY_DEBUFFS) {
            s32 count = 0;
            for (f32 x = 0.0f; x < 32.0f; x += 1.0f) {
                if (actorB->getDebuffEntry(x)->mId != 0) count++;
            }
            total += 0.1f * (f32)count;
        }
        if (actorA->mKindFlags & cf::CfObject::KIND_PC) {
            s32 idx = actorA->getTensionLevel();
            if ((s32)stat->mRolls[5] % 100 < sStatusCountTable[idx]) {
                total += 0.25f;
                stat->mFlags[0].flags |= cf::CActorMove::RESULT_TENSION_BONUS | cf::CActorMove::RESULT_SET;
            }
        }
        stat->mDamage *= total;
        stat->mDamage *= -1.0f;
        break;
    }

    default:
        break;
    }

    // The vision shows the first two statuses its move will cause.
    {
        cf::CVisionSub* vobj = cf::CBattleManager::spInstance != nullptr ? mVision.getActiveSub() : nullptr;
        if (vobj != nullptr && actorA != nullptr) {
            if (actorA->mObjectId == vobj->mActorId &&
                actorB->mObjectId == vobj->mTargetId) {
                if (evt->mGroup == 0 || (evt->mFlags & cf::CBattleStateEntry::FLAG_GROUP_MAIN)) {
                    if (evt->mId != cf::BATTLE_STATUS_INSTANT_DEATH && isBattleStatusKind1(evt->mId)) {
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

fail_10:
    // Resisted.
    if (stat != nullptr) stat->mFlags[0].flags |= cf::CActorMove::RESULT_STATUS_RESISTED | cf::CActorMove::RESULT_SET;
    return 0;

fail_1000:
    // Immune.
    if (stat != nullptr) stat->mFlags[0].flags |= cf::CActorMove::RESULT_IMMUNE | cf::CActorMove::RESULT_SET;
    return 0;

fail:
    return 0;
}

void cf::CBattleManager::runBattleEvent(cf::CfObjectActor* accessor, cf::CBattleStateEntry* event, cf::CActorMove* target) {
    applyBattleEvent(nullptr, accessor, event, target);
}

s32 cf::CBattleManager::applyBattleEvent(cf::CfObjectActor* pc, cf::CfObjectActor* acc, cf::CBattleStateEntry* evt, cf::CActorMove* tgt) {
    f32 power = 0.0f;
    cf::CAttackParam* artsData = nullptr;
    u32 objId;
    u16 artsId;

    if (tgt != nullptr) {
        artsData = tgt->mArts;
    }

    if (tgt != nullptr) {
        evt->mMoveSerial = tgt->mSerial;
    }

    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VOICE_EVENT)) {
        return 0;
    }

    if (acc->isDead()) {
        return 0;
    }

    if (acc->mActorFlags & cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE) {
        return 0;
    }

    // While the game waits for a vision only the vision's own events count.
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        bool rejectsConfirmation = false;

        if (!mVision.isState(&cf::CVision::runTierWindows)) {
            if (!mVision.isState(&cf::CVision::gateByFusionParam)) {
                rejectsConfirmation = true;
            }
        }

        if (rejectsConfirmation) {
            return 0;
        }

        evt->mFlags |= cf::CBattleStateEntry::FLAG_VISION;
    }

    // A new held status replaces the old one.
    if (isBattleStatusKind3(evt->mId)) {
        if (evt->mGiverId == 0 || acc->mObjectId == evt->mGiverId) {
            u32 stagingId = acc->mHeldStatusId;
            if (stagingId != 0) {
                acc->clearStatusId(stagingId);
            }
        }
    }

    // Hate for the attacker.
    if (artsData != nullptr && tgt != nullptr && pc != nullptr) {
        power = applyBattleStatusRate(pc, tgt);

        if (evt->mGroup == 0 || (evt->mFlags & cf::CBattleStateEntry::FLAG_GROUP_MAIN)) {
            if (isBattleStatusKind1(evt->mId)) {
                u16 artsId = artsData->mHate;
                s32 level = pc->getLevel();
                s32 product = artsId * (level + 14);
                f32 fprod = (f32)product;
                acc->addHate(pc, 0.0f, power * fprod, 0.0f);
            } else if (isBattleStatusKind3(evt->mId)) {
                u16 artsId = artsData->mHate;
                s32 level = pc->getLevel();
                s32 product = artsId * (level + 14);
                s32 damage = (s32)(power * (f32)product);
                broadcastHate(pc, 0, damage, 0, 1, acc->mObjectId);
            } else if (isBattleStatusKind0(evt->mId)) {
                if (evt->mGroup == 0) {
                    u16 artsId = artsData->mHate;
                    s32 level = pc->getLevel();
                    s32 product = artsId * (level + 14);
                    s32 damage = (s32)(power * (f32)product);
                    broadcastHate(pc, 0, damage, 0, 1, acc->mObjectId);
                }
            }
        }
    }

    // Immune.
    if (acc->hasAntiState(evt->mId)) {
        return markImmune(acc, evt, tgt);
    }

    // Resistance: a fixed chance, for break (18) by the target's size.
    if (acc->hasResiState(evt->mId)) {
        bool resisted = false;
        s32 resistanceChance = 0x32;

        if (evt->mId == cf::BATTLE_STATUS_BREAK) {
            s32 partySize = acc->mSize;
            if (partySize == 1) resistanceChance = 0x14;
            if (partySize == 2) resistanceChance -= 0x14;
            if (partySize == 3) resistanceChance += 0x14;
            if (partySize == 4) resistanceChance += 0x32;
            if (partySize == 5) resistanceChance += 0x32;

            if (acc->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES) {
                resistanceChance += 0x1E;
            }

            if (mChain.isActive()) resistanceChance = 0;
        }

        if (tgt != nullptr) {
            if ((s32)tgt->mRolls[11] % 100 < resistanceChance) {
                resisted = true;
                tgt->mFlags[0].flags |= cf::CActorMove::RESULT_STATUS_RESISTED | cf::CActorMove::RESULT_SET;
            }
        } else {
            if (ml::math::mtRand(100) < resistanceChance) resisted = true;
        }

        if (resisted) {
            return markResisted(acc, evt, tgt);
        }
    }

    // Status 39 guards against debuffs by chance.
    if (acc->isStatusActive(cf::BATTLE_STATUS_DEBUFF_GUARD)) {
        if (!(acc == pc && evt->mId == cf::BATTLE_STATUS_TARGET_LOCK)) {
            if (isBattleEventKind1(evt->mId)) {
                cf::CBattleStateEntry* guardEntry = acc->findStatusEntry(cf::BATTLE_STATUS_DEBUFF_GUARD);
                if (guardEntry != nullptr) {
                    s32 rollVal2;
                    if (tgt != nullptr) {
                        rollVal2 = tgt->mRolls[12];
                    } else {
                        rollVal2 = ml::math::mtRand(100);
                    }
                    s32 rate = guardEntry->mValue;
                    if (rollVal2 < rate) {
                        return markResisted(acc, evt, tgt);
                    }
                }
            }
        }
    }

    // Status 206 guards against arts up to its level.
    if (acc->isStatusActive(cf::BATTLE_STATUS_ARTS_GUARD) && tgt != nullptr && (tgt->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) &&
        isBattleStatusKind1(evt->mId)) {
        cf::CBattleStateEntry* artsGuard = acc->findTopStatusEntry(cf::BATTLE_STATUS_ARTS_GUARD);
        if (artsGuard->mValue >= artsData->getArtsLevel()) {
            tgt->mFlags[0].flags |= cf::CActorMove::RESULT_ARTS_GUARDED | cf::CActorMove::RESULT_SET;
            return markResisted(acc, evt, tgt);
        }
    }

    // Resistance against the kind of status.
    int sel = getBuffElement(evt->mId);
    cf::CActorStats* bs = acc->getCurrentStats();
    if (resistTest(bs, 1, sel, 150)) return 0;
    if (resistTest(bs, 0, sel, 100)) {
        if (tgt != nullptr) {
            if ((s32)tgt->mRolls[10] % 100 < 50) return markResisted(acc, evt, tgt);
        } else {
            if (ml::math::mtRand(100) < 50) return markResisted(acc, evt, tgt);
        }
    }

    // Skill 0x75 lengthens held statuses.
    if (pc != nullptr) {
        if (pc->getStatusTable() != nullptr) {
            if (isBattleStatusKind3(evt->mId)) {
                s32 stackVal;
                if (pc->getStatusTable()->GetSum(0x75, &stackVal)) {
                    f32 statMul = (f32)stackVal;
                    evt->mTimeLeft += statMul;
                }
            }
        }
    }

    // Skill 0x7C guards against bad statuses by chance.
    if (acc->getStatusTable() != nullptr) {
        s32 stackVal2;
        if (tgt != nullptr) {
            if (isBattleStatusKind1(evt->mId) &&
                acc->getStatusTable()->GetSum(0x7C, &stackVal2) &&
                (s32)tgt->mRolls[12] < stackVal2) {
                return markResisted(acc, evt, tgt);
            }
        } else {
            if (isBattleStatusKind1(evt->mId) &&
                acc->getStatusTable()->GetSum(0x7C, &stackVal2) &&
                ml::math::mtRand(100) < stackVal2) {
                return markResisted(acc, evt, tgt);
            }
        }
    }

    if (isBattleStatusKind0(evt->mId)) {
        CCharVoiceMan::enqueueBattleEventVoice(acc, pc, tgt);
    }

    switch (evt->mId) {
    case cf::BATTLE_STATUS_TARGET_LOCK: {
        // Status 0x22 guards against it by chance.
        if (acc->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK_GUARD)) {
            if (acc != pc) {
                cf::CBattleStateEntry* lockGuard = acc->findStatusEntry(cf::BATTLE_STATUS_TARGET_LOCK_GUARD);
                s32 rollVal;
                if (tgt != nullptr) rollVal = tgt->mRolls[12];
                else rollVal = ml::math::mtRand(100);
                s32 rate = lockGuard->mValue;
                if (rollVal < rate) {
                    return markResisted(acc, evt, tgt);
                }
            }
        }

        if (acc->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) {
            acc->clearStatusId(cf::BATTLE_STATUS_TARGET_LOCK);
        }

        s32 initialValue = evt->mValue;
        if (initialValue != 0) break;
        if (evt->mValue2 != 0) break;

        // The follow-up needs the event as it was.
        cf::CBattleStateEntry case17Followup = *evt;
        evt->mValue = pc->mObjectId;

        if (tgt != nullptr && (tgt->mFlags[1].flags & cf::CActorMove::MOVE_SPREAD)) {
            evt->mValue2 = 1;
        }

        if (!applyBattleEvent(pc, acc, evt, tgt)) {
            return markResisted(acc, evt, tgt);
        }

        // The target now aims at the user.
        acc->mImpl->changeTarget(pc->mObjectId);

        if (acc == cf::CfGameManager::getPlayer(0)) {
            CfObjectSelectorData::getInstance()->updateFilter(pc->mObjectId);
        }

        // And the user at the target.
        if (tgt == nullptr || !(tgt->mFlags[1].flags & cf::CActorMove::MOVE_SPREAD)) {
            case17Followup.mId = cf::BATTLE_STATUS_TARGET_LOCK;
            case17Followup.mValue = acc->mObjectId;
            case17Followup.mFlags |= cf::CBattleStateEntry::FLAG_SILENT;

            applyBattleEvent(pc, pc, &case17Followup, tgt);

            pc->mImpl->changeTarget(acc->mObjectId);

            if (pc == cf::CfGameManager::getPlayer(0)) {
                CfObjectSelectorData::getInstance()->updateFilter(acc->mObjectId);
            }
        }
        return 1;
    }

    case cf::BATTLE_STATUS_ATTACK_SPEED_DOWN: {
        if (acc->isStatusActive(cf::BATTLE_STATUS_ATTACK_SPEED_DOWN_GUARD) && rollStatusGuard(acc, cf::BATTLE_STATUS_ATTACK_SPEED_DOWN_GUARD, tgt)) {
            return markResisted(acc, evt, tgt);
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case4Followup = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case4Followup.mId = cf::BATTLE_STATUS_MOVE_SPEED_DOWN;
        applyBattleEvent(pc, acc, &case4Followup, tgt);
        break;
    }

    case cf::BATTLE_STATUS_SLEEP: {
        if (acc->isStatusActive(cf::BATTLE_STATUS_SLEEP_GUARD) && rollStatusGuard(acc, cf::BATTLE_STATUS_SLEEP_GUARD, tgt)) {
            return markResisted(acc, evt, tgt);
        }
        break;
    }

    case cf::BATTLE_STATUS_BIND: {
        if (acc->isStatusActive(cf::BATTLE_STATUS_BIND_GUARD) && rollStatusGuard(acc, cf::BATTLE_STATUS_BIND_GUARD, tgt)) {
            return markResisted(acc, evt, tgt);
        }
        break;
    }

    case cf::BATTLE_STATUS_ACT_FAIL: {
        if (acc->isStatusActive(cf::BATTLE_STATUS_ACT_FAIL_GUARD) && rollStatusGuard(acc, cf::BATTLE_STATUS_ACT_FAIL_GUARD, tgt)) {
            return markResisted(acc, evt, tgt);
        }
        break;
    }

    case cf::BATTLE_STATUS_NO_DEFENCE: {
        if (acc->isStatusActive(cf::BATTLE_STATUS_NO_DEFENCE_GUARD) && rollStatusGuard(acc, cf::BATTLE_STATUS_NO_DEFENCE_GUARD, tgt)) {
            return markResisted(acc, evt, tgt);
        }
        break;
    }

    case cf::BATTLE_STATUS_SWAY: {
        if (acc->isStatusActive(cf::BATTLE_STATUS_SWAY_GUARD) && rollStatusGuard(acc, cf::BATTLE_STATUS_SWAY_GUARD, tgt)) {
            return markResisted(acc, evt, tgt);
        }
        break;
    }

    case cf::BATTLE_STATUS_ARTS_SEAL: {
        if (acc->isStatusActive(cf::BATTLE_STATUS_ARTS_SEAL_GUARD) && rollStatusGuard(acc, cf::BATTLE_STATUS_ARTS_SEAL_GUARD, tgt)) {
            return markResisted(acc, evt, tgt);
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
        u32 fmt = acc->mGroupId >> 4;
        u16 artsId = evt->mValue;
        CfPopManager::spawnChildren(fmt, artsId);
        break;
    }

    case cf::BATTLE_STATUS_SET_WEATHER: {
        if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
            setCurWeatherArea(evt->mValue);
        }
        break;
    }

    case cf::BATTLE_STATUS_DOWN_OR_BIND: {
        if (pc == nullptr) break;

        cf::CActorMove* pcStat = pc->getMove();
        s32 flag = 0;

        if (*acc->getDownGuard() == 7) flag = 1;

        s32 d = acc->getLevel() - pc->getLevel();
        if (d > 10) flag = 1;

        if (flag == 0 && !hasStatus(acc, cf::ACTOR_STATE_OUT_OF_BATTLE) &&
            !acc->isStatusActive(cf::BATTLE_STATUS_NO_REACTION)) {
            // Chance by the target's size and the art's level.
            f32 power = 0.0f;
            s32 state = acc->mSize;
            if (state == 1) power = 75.0f;
            else if (state == 2) power = 50.0f;
            else if (state == 3) power = 25.0f;
            else if (state == 4) power = 15.0f;
            else if (state == 5) power = 10.0f;
            else if (state == 6) power = 0.0f;
            cf::CAttackParam* pcArts = pcStat->mArts;
            if (pcArts != nullptr) {
                power += 2.5f * (f32)pcArts->getArtsLevel();
            }
            s32 rollVal = tgt != nullptr ? tgt->mRolls[12] : ml::math::mtRand(100);
            if ((s32)power <= rollVal) flag = 1;
        } else {
            flag = 1;
        }

        cf::CBattleStateEntry case227Event = *evt;
        case227Event.mId = cf::BATTLE_STATUS_DOWN;
        case227Event.mTimeLeft = (f32)evt->mValue;
        case227Event.mValue = 3;

        if (flag) {
            case227Event.mId = cf::BATTLE_STATUS_BIND;
            if (applyBattleEvent(pc, acc, &case227Event, tgt)) {
                break;
            }
            return 0;
        }

        case227Event.mFlags |= cf::CBattleStateEntry::FLAG_HIDE_FAILURE;
        if (applyBattleEvent(pc, acc, &case227Event, tgt)) {
            break;
        }
        case227Event.mId = cf::BATTLE_STATUS_BIND;
        if (applyBattleEvent(pc, acc, &case227Event, tgt)) {
            break;
        }
        return 0;
    }

    case cf::BATTLE_STATUS_DOWN: {
        if (hasStatus(acc, cf::ACTOR_STATE_ARTS)) {
            cf::CActorMove* accStat = acc->getMove();
            if (accStat->mFlags[1].flags & cf::CActorMove::MOVE_PRECALCULATED) {
                return 0;
            }
        }

        if (acc->mKindFlags & cf::CfObject::KIND_PC) {
            if (mActorList3.size() == 0) {
                return 0;
            }
        }

        if (pc != nullptr) {
            cf::CActorMove* targetStats;
            if (tgt != nullptr) targetStats = tgt;
            else targetStats = pc->getMove();

            if (!(targetStats->mFlags[0].flags & cf::CActorMove::RESULT_EVADED) && !(targetStats->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED)) {
                if (!(evt->mValue & cf::CBattleStateEntry::DOWN_CERTAIN)) {
                    // The target cannot be toppled.
                    if (isDownImmune(acc)) {
                        return markImmune(acc, evt, targetStats);
                    }
                }

                // Status 0x21 guards by chance.
                s32 rollFlag = 0;
                if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_IGNORES_GUARD |
                    cf::CBattleStateEntry::DOWN_CERTAIN))) {
                    if (acc->isStatusActive(cf::BATTLE_STATUS_DOWN_GUARD) && rollStatusGuard(acc, cf::BATTLE_STATUS_DOWN_GUARD, tgt)) {
                        rollFlag = 1;
                    }
                    if ((acc->mActorFlags & cf::CActorParam::ACTOR_FLAG_ONLY_CHAIN_DOWN) &&
                        !(targetStats->mFlags[0].flags & cf::CActorMove::RESULT_IN_CHAIN)) {
                        rollFlag = 1;
                    }
                }
                if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_NEEDS_NO_BREAK |
                    cf::CBattleStateEntry::DOWN_CERTAIN))) {
                    if (!acc->isStatusActive(cf::BATTLE_STATUS_BREAK) &&
                        !acc->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                        if (acc->mKindFlags & cf::CfObject::KIND_ENE) rollFlag = 1;
                    }
                    if (rollFlag) {
                        return markResisted(acc, evt, targetStats);
                    }
                }

                // Skills that lengthen or shorten the topple.
                if (pc->isStatusActive(cf::BATTLE_STATUS_DOWN_LONGER)) {
                    cf::CBattleStateEntry* longer = pc->findStatusEntry(cf::BATTLE_STATUS_DOWN_LONGER);
                    evt->mTimeLeft *= 1.0f + (f32)longer->mValue / 100.0f;
                } else if (pc->isStatusActive(cf::BATTLE_STATUS_DOWN_SHORTER)) {
                    cf::CBattleStateEntry* shorter = pc->findStatusEntry(cf::BATTLE_STATUS_DOWN_SHORTER);
                    evt->mTimeLeft /= 1.0f + (f32)shorter->mValue / 100.0f;
                }
            } else {
                return 0;
            }
        } else {
            if (!(evt->mValue & cf::CBattleStateEntry::DOWN_CERTAIN)) {
                if (isDownImmune(acc)) {
                    return markImmune(acc, evt, tgt);
                }
            }

            // Status 0x21 guards by chance.
            s32 rollFlag = 0;
            if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_IGNORES_GUARD | cf::CBattleStateEntry::DOWN_CERTAIN))) {
                if (acc->isStatusActive(cf::BATTLE_STATUS_DOWN_GUARD) && rollStatusGuard(acc, cf::BATTLE_STATUS_DOWN_GUARD, tgt)) {
                    rollFlag = 1;
                }
            }
            if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_NEEDS_NO_BREAK | cf::CBattleStateEntry::DOWN_CERTAIN))) {
                if (!acc->isStatusActive(cf::BATTLE_STATUS_BREAK) &&
                    !acc->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                    if (acc->mKindFlags & cf::CfObject::KIND_ENE) rollFlag = 1;
                }
                if (rollFlag) {
                    return markResisted(acc, evt, tgt);
                }
            }
        }

        evt->mSourceKey = 0;
        evt->mGiverId = 0;
        break;
    }

    case cf::BATTLE_STATUS_FAINT: {
        if (hasStatus(acc, cf::ACTOR_STATE_ARTS)) {
            cf::CActorMove* accStat = acc->getMove();
            if (accStat->mFlags[1].flags & cf::CActorMove::MOVE_PRECALCULATED) {
                return 0;
            }
        }

        if (acc->mKindFlags & cf::CfObject::KIND_PC) {
            if (mActorList3.size() == 0) {
                return 0;
            }
        }

        if (pc != nullptr) {
            cf::CActorMove* targetStats;
            if (tgt != nullptr) targetStats = tgt;
            else targetStats = pc->getMove();

            if (!(targetStats->mFlags[0].flags & cf::CActorMove::RESULT_EVADED) && !(targetStats->mFlags[0].flags & cf::CActorMove::RESULT_GUARDED)) {
                if (!(evt->mFlags & cf::CBattleStateEntry::FLAG_NO_FAINT_CHECKS)) {
                    if (!(evt->mValue & cf::CBattleStateEntry::DOWN_CERTAIN)) {
                        // The target cannot be dazed.
                        if (isFaintImmune(acc)) {
                            return markImmune(acc, evt, targetStats);
                        }
                    }

                    // Status 0x20 guards by chance.
                    s32 rollFlag = 0;
                    if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_IGNORES_GUARD |
                        cf::CBattleStateEntry::DOWN_CERTAIN))) {
                        if (acc->isStatusActive(cf::BATTLE_STATUS_FAINT_GUARD) && rollStatusGuard(acc, cf::BATTLE_STATUS_FAINT_GUARD, tgt)) {
                            rollFlag = 1;
                        }
                        if ((acc->mActorFlags & cf::CActorParam::ACTOR_FLAG_ONLY_CHAIN_DOWN) &&
                            !(targetStats->mFlags[0].flags & cf::CActorMove::RESULT_IN_CHAIN)) {
                            rollFlag = 1;
                        }
                    }
                    if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_NEEDS_NO_BREAK |
                        cf::CBattleStateEntry::DOWN_CERTAIN))) {
                        if (!acc->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                            if (acc->mKindFlags & cf::CfObject::KIND_ENE) rollFlag = 1;
                        }
                        if (rollFlag) {
                            targetStats->mFlags[0].flags |= cf::CActorMove::RESULT_STATUS_RESISTED | cf::CActorMove::RESULT_SET;
                            return markResisted(acc, evt, tgt);
                        }
                    }

                    // Skills that lengthen or shorten the daze.
                    if (pc->isStatusActive(cf::BATTLE_STATUS_FAINT_LONGER)) {
                        cf::CBattleStateEntry* longer = pc->findStatusEntry(cf::BATTLE_STATUS_FAINT_LONGER);
                        evt->mTimeLeft *= 1.0f + (f32)longer->mValue / 100.0f;
                    } else if (pc->isStatusActive(cf::BATTLE_STATUS_FAINT_SHORTER)) {
                        cf::CBattleStateEntry* shorter = pc->findStatusEntry(cf::BATTLE_STATUS_FAINT_SHORTER);
                        evt->mTimeLeft /= 1.0f + (f32)shorter->mValue / 100.0f;
                    }
                }
            } else {
                return 0;
            }
        } else {
            if (!acc->isStatusActive(cf::BATTLE_STATUS_NO_REACTION)) {
                if (!(evt->mFlags & cf::CBattleStateEntry::FLAG_NO_FAINT_CHECKS)) {
                    if (!(evt->mValue & cf::CBattleStateEntry::DOWN_CERTAIN)) {
                        if (isFaintImmune(acc)) {
                            return markImmune(acc, evt, tgt);
                        }
                    }

                    // Status 0x20 guards by chance.
                    s32 rollFlag = 0;
                    if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_IGNORES_GUARD |
                        cf::CBattleStateEntry::DOWN_CERTAIN))) {
                        if (acc->isStatusActive(cf::BATTLE_STATUS_FAINT_GUARD) && rollStatusGuard(acc, cf::BATTLE_STATUS_FAINT_GUARD, tgt)) {
                            rollFlag = 1;
                        }
                    }
                    if (!(evt->mValue & (cf::CBattleStateEntry::DOWN_NEEDS_NO_BREAK |
                        cf::CBattleStateEntry::DOWN_CERTAIN))) {
                        if (!acc->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                            if (acc->mKindFlags & cf::CfObject::KIND_ENE) rollFlag = 1;
                        }
                        if (rollFlag) {
                            if (tgt != nullptr) {
                                tgt->mFlags[0].flags |= cf::CActorMove::RESULT_STATUS_RESISTED | cf::CActorMove::RESULT_SET;
                            }
                            return markResisted(acc, evt, tgt);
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
        if (acc->isStatusActive(cf::BATTLE_STATUS_DOT_A_CUT)) {
            cf::CBattleStateEntry* cut = acc->findStatusEntry(cf::BATTLE_STATUS_DOT_A_CUT);
            if (cut->mValue >= 0x64) {
                return markResisted(acc, evt, tgt);
            }
        }

        if (evt->mSource != cf::CBattleStateEntry::SOURCE_STATUS && tgt != nullptr) {
            evt->mValue = (s32)((f32)evt->mValue * ((f32)roundedMoveDamage(tgt) / 100.0f));
        }

        // Skill 0x85 raises the value.
        if (pc != nullptr && pc->isStatusActive(cf::BATTLE_STATUS_DOT_A_UP)) {
            raiseEventValue(evt, pc->findStatusEntry(cf::BATTLE_STATUS_DOT_A_UP)->mValue);
        }
        break;
    }

    case cf::BATTLE_STATUS_DOT_B: {
        if (acc->isStatusActive(cf::BATTLE_STATUS_DOT_B_CUT)) {
            cf::CBattleStateEntry* cut = acc->findStatusEntry(cf::BATTLE_STATUS_DOT_B_CUT);
            if (cut->mValue >= 0x64) {
                return markResisted(acc, evt, tgt);
            }
        }

        if (evt->mSource != cf::CBattleStateEntry::SOURCE_STATUS && tgt != nullptr) {
            evt->mValue = (s32)((f32)evt->mValue * ((f32)roundedMoveDamage(tgt) / 100.0f));
        }

        if (pc != nullptr && pc->isStatusActive(cf::BATTLE_STATUS_DOT_B_UP)) {
            raiseEventValue(evt, pc->findStatusEntry(cf::BATTLE_STATUS_DOT_B_UP)->mValue);
        }
        if (pc != nullptr && pc->getStatusTable() != nullptr) {
            s32 bonus;
            if (pc->getStatusTable()->GetSum(0x80, &bonus)) {
                evt->mTimeLeft += (f32)bonus;
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_DOT_C: {
        if (acc->isStatusActive(cf::BATTLE_STATUS_DOT_C_CUT)) {
            cf::CBattleStateEntry* cut = acc->findStatusEntry(cf::BATTLE_STATUS_DOT_C_CUT);
            if (cut->mValue >= 0x64) {
                return markResisted(acc, evt, tgt);
            }
        }

        if (evt->mSource != cf::CBattleStateEntry::SOURCE_STATUS && tgt != nullptr) {
            evt->mValue = (s32)((f32)evt->mValue * ((f32)roundedMoveDamage(tgt) / 100.0f));
        }

        if (pc != nullptr && pc->isStatusActive(cf::BATTLE_STATUS_DOT_C_UP)) {
            raiseEventValue(evt, pc->findStatusEntry(cf::BATTLE_STATUS_DOT_C_UP)->mValue);
        }
        if (pc != nullptr && pc->getStatusTable() != nullptr) {
            s32 bonus;
            if (pc->getStatusTable()->GetSum(0x7F, &bonus)) {
                evt->mTimeLeft += (f32)bonus;
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_DOT_D: {
        if (acc->isStatusActive(cf::BATTLE_STATUS_DOT_D_CUT)) {
            cf::CBattleStateEntry* cut = acc->findStatusEntry(cf::BATTLE_STATUS_DOT_D_CUT);
            if (cut->mValue >= 0x64) {
                return markResisted(acc, evt, tgt);
            }
        }

        if (evt->mSource != cf::CBattleStateEntry::SOURCE_STATUS && tgt != nullptr) {
            evt->mValue = (s32)((f32)evt->mValue * ((f32)roundedMoveDamage(tgt) / 100.0f));
        }

        if (pc != nullptr && pc->isStatusActive(cf::BATTLE_STATUS_DOT_D_UP)) {
            raiseEventValue(evt, pc->findStatusEntry(cf::BATTLE_STATUS_DOT_D_UP)->mValue);
        }
        if (pc != nullptr && pc->getStatusTable() != nullptr) {
            s32 bonus;
            if (pc->getStatusTable()->GetSum(0x81, &bonus)) {
                evt->mTimeLeft += (f32)bonus;
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_AURA_DAMAGE_A: {
        if (pc != nullptr && pc->isStatusActive(cf::BATTLE_STATUS_ELECTRIC_UP)) {
            raiseEventValue(evt, pc->findStatusEntry(cf::BATTLE_STATUS_ELECTRIC_UP)->mValue);
        }
        break;
    }

    case cf::BATTLE_STATUS_BARRIER: {
        if (artsData != nullptr) {
            evt->mValue2 = artsData->getStatusValue() * 10;
        } else {
            // A share of the hit points.
            evt->mValue2 = (s32)((f32)evt->mValue / 100.0f *
                                 acc->getMaxHp());
        }
        break;
    }

    case cf::BATTLE_STATUS_ARTS_GUARD: {
        if (evt->mValue != 0) break;
        if (artsData != nullptr) {
            evt->mValue = artsData->getArtsLevel();
        }
        break;
    }

    case cf::BATTLE_STATUS_HEAL_ON_HIT: {
        if (artsData != nullptr) {
            evt->mValue2 += artsData->getArtsLevel() - 1;
        }
        break;
    }

    case cf::BATTLE_STATUS_STR_DOWN: {
        if (acc->getStatusTable() != nullptr) {
            if (acc->getStatusTable()->TestBit(0x7B)) {
                return markResisted(acc, evt, tgt);
            }
            if (acc->getStatusTable()->TestBit(0x66)) {
                return markResisted(acc, evt, tgt);
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_ETH_DOWN: {
        if (acc->getStatusTable() != nullptr) {
            if (acc->getStatusTable()->TestBit(0x7D)) {
                return markResisted(acc, evt, tgt);
            }
            if (acc->getStatusTable()->TestBit(0x66)) {
                return markResisted(acc, evt, tgt);
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_AGI_DOWN:
    case cf::BATTLE_STATUS_MAX_HP_DOWN: {
        if (acc->getStatusTable() != nullptr) {
            if (acc->getStatusTable()->TestBit(0x66)) {
                return markResisted(acc, evt, tgt);
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_PHYS_RESIST_DOWN:

    case cf::BATTLE_STATUS_ETHER_RESIST_DOWN: {
        if (acc->getStatusTable() != nullptr) {
            if (acc->getStatusTable()->TestBit(0x66)) {
                return markResisted(acc, evt, tgt);
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_HATE_FROM_TARGET: {
        if (acc != nullptr &&
            acc->isDead() == 0) {
            f32 factor = 100.0f * applyBattleStatusRate(pc, tgt);
            evt->mValue = (s32)((f32)evt->mValue * factor);
            evt->mValue2 = (s32)((f32)evt->mValue2 * factor);
            evt->mValue3 = (s32)((f32)evt->mValue3 * factor);
        }
        break;
    }

    case cf::BATTLE_STATUS_HATE_FROM_ALL: {
        f32 factor = 100.0f * applyBattleStatusRate(pc, tgt);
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
                cf::CfObjectActor* actorAcc = getObjectActor(holder.get()->getObjectAt(i));
                cf::CActorHate* res = actorAcc->findHateEntry(acc->mObjectId);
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
            sendActorEvent(pc);
        }
        break;
    }

    case cf::BATTLE_STATUS_HEAL:
    case cf::BATTLE_STATUS_HEAL_BY_DEBUFFS: {
        if (acc->isDead() != 0) break;
        if (acc->isStatusActive(cf::BATTLE_STATUS_NO_HEAL)) break;

        s32 dmgBase = evt->mValue;
        if (evt->mSource == cf::CBattleStateEntry::SOURCE_STATUS) {
            dmgBase *= calcBattleDamage(pc, acc, tgt);
        }

        f32 statusRate = applyBattleStatusRate(pc, tgt);
        if (pc != nullptr) {
            objId = acc->mObjectId;
            f32 prod;
            if (artsData != nullptr) {
                artsId = artsData->mHate;
                s32 level = pc->getLevel();
                prod = statusRate * (f32)(artsId * (level + 14));
            } else {
                prod = 0.0f;
            }
            broadcastHate(pc, (s32)(1.25f * (f32)dmgBase * statusRate), prod, 0, 1, objId);
        }

        acc->takeDamageValue((f32)dmgBase, tgt->mFlags[0].flags);
        break;
    }

    case cf::BATTLE_STATUS_REVIVE: {
        if (acc->isDead() != 0) {
            CTaskGameEff::bindIndexedEffect(0x4C, acc);

            s32 scaleInt = (s32)acc->getMaxHp();
            acc->revive(0);

            CMenuBattleDamage::setDamageType(cf::DAMAGE_TYPE_RECOVERY);
            CMenuBattleDamage::setDamageDir(0);
            CMenuBattleDamage::notifyDamage(acc->mObjectId, scaleInt);
        }
        break;
    }

    case cf::BATTLE_STATUS_CURE_DEBUFFS: {
        if (acc->isDead() != 0) break;

        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case215Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;

        for (s32 i = 0; i < 0x20; i++) {
            cf::CBattleStateEntry* evt2 = acc->getDebuffEntry(i);
            if (isBattleStatusKind3(evt2->mGroup) == 0 &&
                (evt2->mSource & (cf::CBattleStateEntry::SOURCE_SELF_EVENT | cf::CBattleStateEntry::SOURCE_GEM | cf::CBattleStateEntry::SOURCE_GEM_ATTACK)) == 0) {
                acc->removeStatusEntry(evt2);
            }
        }

        case215Event.mId = cf::BATTLE_STATUS_DEBUFF_GUARD;
        case215Event.mValue = 0x64;
        applyBattleEvent(pc, acc, &case215Event, tgt);
        break;
    }

    case cf::BATTLE_STATUS_REMOVE_BUFFS: {
        if (acc->isDead() != 0) break;

        s32 slot = evt->mValue;
        if (slot == -1) {
            // Starts at a random entry and goes round once.
            s32 start = rand() % 32;
            for (s32 i = 0; i < 0x20; i++) {
                cf::CBattleStateEntry* evt2 = acc->getBuffEntry((start + i) % 32);
                if (evt2->mId != 0 &&
                    (evt2->mGroup == 0 ||
                     isBattleStatusKind3(evt2->mGroup) == 0) &&
                    (evt2->mSource & (cf::CBattleStateEntry::SOURCE_SELF_EVENT | cf::CBattleStateEntry::SOURCE_GEM | cf::CBattleStateEntry::SOURCE_GEM_ATTACK)) == 0) {
                    acc->removeStatusEntry(evt2);
                    if (evt->mValue2 != 0) {
                        f32 f = pc->getMaxTp() / 100.0f;
                        pc->addTp((f32)evt->mValue2 * f);
                    }
                    break;
                }
            }
        } else if (slot == 0) {
            for (s32 i = 0; i < 0x20; i++) {
                cf::CBattleStateEntry* evt2 = acc->getBuffEntry(i);
                if (evt2->mId != 0 &&
                    (evt2->mGroup == 0 ||
                     isBattleStatusKind3(evt2->mGroup) == 0) &&
                    (evt2->mSource & (cf::CBattleStateEntry::SOURCE_SELF_EVENT | cf::CBattleStateEntry::SOURCE_GEM | cf::CBattleStateEntry::SOURCE_GEM_ATTACK)) == 0) {
                    if (evt->mValue2 != 0) {
                        f32 f = pc->getMaxTp() / 100.0f;
                        pc->addTp((f32)evt->mValue2 * f);
                    }
                    acc->removeStatusEntry(evt2);
                }
            }
        } else {
            acc->clearStatusId(slot);
            if (evt->mValue2 != 0) {
                f32 f = pc->getMaxTp() / 100.0f;
                pc->addTp((f32)evt->mValue2 * f);
            }
        }
        break;
    }

    case 217: {
        if (acc->isDead() != 0) break;
        acc->clearStatusId(cf::BATTLE_STATUS_LEVEL_UP);
        acc->clearStatusId(cf::BATTLE_STATUS_AIM_AT_ONE);
        acc->clearStatusId(0x113);
        acc->clearStatusId(0x114);
        acc->clearStatusId(0x115);
        break;
    }

    case cf::BATTLE_STATUS_ADD_HATE: {
        cf::CfObjectActor* hateOwner = getObjectActor(findObjectById(evt->mGiverId));
        f32 statusRate = applyBattleStatusRate(pc, tgt);
        s32 product = evt->mValue * (pc->getLevel() + 14);
        acc->addHate(hateOwner, 0.0f, statusRate * (f32)product, 0.0f);
        break;
    }

    case cf::BATTLE_STATUS_TP_TO_HATE: {
        cf::CfObjectActor* hateOwner = getObjectActor(findObjectById(evt->mGiverId));
        s32 hateBase = evt->mValue * 100 + (pc->getLevel() - 1) * 120;

        f32 power = applyBattleStatusRate(pc, tgt);
        if (pc != nullptr) {
            if (pc->getStatusTable() != nullptr) {
                s32 sv;
                if (pc->getStatusTable()->GetSum(0x67, &sv)) {
                    power += (f32)sv / 100.0f;
                }
                // Skill 0x68 counts only while the target aims at someone else.
                if (pc->getStatusTable()->GetSum(0x68, &sv)) {
                    objId = pc->mObjectId;
                    u32 targetId = acc->getTargetId();
                    if (targetId != objId) {
                        power += (f32)sv / 100.0f;
                    }
                }
            }
        }
        if (pc->isStatusActive(0xEE)) {
            power += 0.25f;
        }

        s32 hateTotal = (s32)((f32)hateBase * power);

        if (pc->isStatusActive(cf::BATTLE_STATUS_HATE_AROUND)) {
            // Status 0xED: every enemy around gets the hate.
            f32 hateRange = (artsData != nullptr) ? artsData->mRange
                                             : 0.0f;
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_ENE, 0);

            ml::CVec3* idObj = pc->getPosVector();

            holder.get()->filterInRange(idObj, 8, hateRange);

            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actorAcc = getObjectActor(holder.get()->getObjectAt(i));
                actorAcc->addHate(pc, 0.0f, 0.0f, (f32)hateTotal);
            }
        } else {
            acc->addHate(hateOwner, 0.0f, 0.0f, (f32)hateTotal);
        }

        pc->setTp(0.0f);
        break;
    }

    case cf::BATTLE_STATUS_INSTANT_DEATH: {
        // Status 0x26 guards by chance.
        if (acc->isStatusActive(cf::BATTLE_STATUS_INSTANT_DEATH_GUARD) && rollStatusGuard(acc, cf::BATTLE_STATUS_INSTANT_DEATH_GUARD, tgt)) {
            return markResisted(acc, evt, tgt);
        }

        if (tgt != nullptr) {
            if ((s32)tgt->mRolls[11] % 100 >= evt->mValue) {
                return 0;
            }
            if (artsData != nullptr && (int)artsData->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3) {
                if (pc != acc) {
                    acc->addHp(-acc->getMaxHp());
                } else {
                    acc->setHp(0.0f);
                }
            } else {
                if (pc != acc) {
                    if (evt->mFlags & cf::CBattleStateEntry::FLAG_FROM_SPIKE) {
                        acc->takeDamageValue(-acc->getMaxHp(), 0x90000000);
                    }
                } else {
                    acc->setHp(0.0f);
                }
            }
        } else {
            if (ml::math::mtRand(100) >= evt->mValue) {
                return 0;
            }
            acc->takeDamageValue(-acc->getHp(), 0x90000000);
        }

        if (acc->isStatusActive(cf::BATTLE_STATUS_BARRIER)) {
            acc->clearStatusId(cf::BATTLE_STATUS_BARRIER);
        }
        if (tgt != nullptr) {
            tgt->mFlags[0].flags |= cf::CActorMove::RESULT_INSTANT_DEATH | cf::CActorMove::RESULT_SET;
            acc->isStatusActive(cf::BATTLE_STATUS_SURVIVE);
            acc->isStatusActive(cf::BATTLE_STATUS_SURVIVE_2);
        }
        if (acc == pc) {
            acc->mActorFlags |= cf::CActorParam::ACTOR_FLAG_NO_REWARDS;
            evt->mFlags |= cf::CBattleStateEntry::FLAG_SILENT;
        }
        break;
    }

    case cf::BATTLE_STATUS_GIVE_HP: {
        if (pc == nullptr) break;

        f32 total = tgt->mDamageRate + calcBattleDamage(pc, acc, tgt);

        s32 pcAddedHp = (s32)((f32)evt->mValue * pc->getMaxHp() / 100.0f);
        s32 pcSubHp = (s32)((f32)evt->mValue2 * pc->getMaxHp() / 100.0f);
        pcAddedHp *= total;

        acc->addHp((f32)pcAddedHp);
        pc->addHp((f32)(-pcSubHp));

        f32 dmg = applyBattleStatusRate(pc, tgt);
        if (pc != nullptr) {
            objId = acc->mObjectId;
            f32 prod;
            if (artsData != nullptr) {
                artsId = artsData->mHate;
                s32 level = pc->getLevel();
                prod = dmg * (f32)(artsId * (level + 14));
            } else {
                prod = 0.0f;
            }
            broadcastHate(pc, (s32)(1.25f * (f32)pcAddedHp * dmg), prod, 0, 1, objId);
        }
        break;
    }

    case cf::BATTLE_STATUS_GIVE_TP: {
        if (pc == nullptr) break;
        acc->addTp((f32)evt->mValue);
        break;
    }

    case cf::BATTLE_STATUS_MAX_HP_TO_TP: {
        acc->addHp(-((f32)evt->mValue2 * acc->getMaxHp() / 100.0f));
        acc->addTp((f32)evt->mValue);
        break;
    }

    case cf::BATTLE_STATUS_HP_TO_TP: {
        acc->addHp(-((f32)evt->mValue2 * acc->getHp() / 100.0f));
        acc->addTp((f32)evt->mValue);
        break;
    }

    case cf::BATTLE_STATUS_DRAIN_HP: {
        if (pc != nullptr && tgt != nullptr) {
            if (evt->mSource == cf::CBattleStateEntry::SOURCE_STATUS) {
                s32 eventHp = evt->mValue + (rand() % (evt->mValue2 - evt->mValue + 1));
                acc->addHp((f32)(-eventHp));
                eventHp *= calcBattleDamage(pc, pc, tgt);
                pc->addHp((f32)eventHp);
            } else {
                pc->addHp(tgt->mFullDamage);
                acc->addHp(-tgt->mAddedDamage);
            }
        } else {
            s32 eventHp = evt->mValue + (rand() % (evt->mValue2 - evt->mValue + 1));
            acc->addHp((f32)(-eventHp));
            eventHp *= tgt->mDamageRate + calcBattleDamage(pc, pc, tgt);
            pc->addHp((f32)eventHp);
        }
        break;
    }

    case cf::BATTLE_STATUS_DRAIN_HP_RATE: {
        if (pc != nullptr && tgt != nullptr) {
            pc->addHp(tgt->mFullDamage);
            acc->addHp(-tgt->mAddedDamage);
        } else {
            s32 eventHp = evt->mValue;
            eventHp = (s32)(0.01f * ((f32)eventHp * acc->getMaxHp()));
            acc->addHp((f32)(-eventHp));
            eventHp *= tgt->mDamageRate + calcBattleDamage(pc, pc, tgt);
            pc->addHp((f32)eventHp);
        }
        break;
    }

    case cf::BATTLE_STATUS_DRAIN_DAMAGE: {
        if (tgt != nullptr) {
            f32 v = 0.01f * (tgt->mDamage * (f32)evt->mValue);
            s32 eventHp = (s32)((f64)v + ((v > 0.0f) ? 0.5 : -0.5));
            f32 f = calcBattleDamage(pc, pc, tgt);
            s32 scaledHp = (s32)((f32)eventHp * f);
            pc->addHp((f32)scaledHp);
        }
        break;
    }

    case cf::BATTLE_STATUS_DRAIN_TP: {
        if (pc == nullptr) break;
        if (acc == pc) break;
        s32 gaugeAmt;
        if (tgt != nullptr) {
            gaugeAmt = evt->mValue +
                  ((s32)tgt->mRolls[11] % (evt->mValue2 - evt->mValue + 1));
        } else {
            gaugeAmt = evt->mValue + (rand() % (evt->mValue2 - evt->mValue + 1));
        }
        acc->addTp((f32)(-gaugeAmt));
        pc->addTp((f32)gaugeAmt);
        break;
    }

    case 234: {
        evt->mGroup = evt->mId;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        cf::CArtsSet* artsSet = acc->getArtsSet();
        artsSet->mActiveRow = 1;
        break;
    }

    case cf::BATTLE_STATUS_GUARD_STANCE: {
        if (acc->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE)) {
            acc->clearStatusId(cf::BATTLE_STATUS_GUARD_STANCE);
            return 0;
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case235Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case235Event.mId = cf::BATTLE_STATUS_NO_REACTION;
        case235Event.mValue = 0;
        applyBattleEvent(pc, acc, &case235Event, tgt);
        break;
    }

    case cf::BATTLE_STATUS_HATE_AROUND: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case237Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;

        case237Event.mId = cf::BATTLE_STATUS_STR_UP;
        applyBattleEvent(pc, acc, &case237Event, tgt);

        case237Event.mId = 0x95;
        case237Event.mValue = 0x78;
        applyBattleEvent(pc, acc, &case237Event, tgt);

        case237Event.mId = cf::BATTLE_STATUS_PHYS_RESIST_DOWN;
        case237Event.mValue = 0x19;
        applyBattleEvent(pc, acc, &case237Event, tgt);
        break;
    }

    case 238: {
        if (pc == nullptr) {
            break;
        }
        evt->mGroup = evt->mId;

        cf::CBattleStateEntry case238PlayerEvent = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        cf::CBattleStateEntry case238ActorEvent = *evt;

        // The target aims at the user.
        case238ActorEvent.mId = cf::BATTLE_STATUS_TARGET_LOCK;
        case238ActorEvent.mValue = pc->mObjectId;
        if (!applyBattleEvent(pc, acc, &case238ActorEvent, tgt)) {
            return 0;
        }

        acc->mImpl->changeTarget(pc->mObjectId);
        acc->mImpl->changeTarget(pc->mObjectId);

        // The user gets the same event, then aims at the target.
        case238PlayerEvent.mId = 0xEE;
        applyBattleEvent(nullptr, pc, &case238PlayerEvent, tgt);

        case238PlayerEvent.mId = cf::BATTLE_STATUS_TARGET_LOCK;
        case238PlayerEvent.mValue = acc->mObjectId;
        case238PlayerEvent.mFlags |= cf::CBattleStateEntry::FLAG_SILENT;
        applyBattleEvent(pc, pc, &case238PlayerEvent, tgt);
        return 1;
    }

    case 253: {
        evt->mGroup = evt->mId;
        s16 savedValue3 = evt->mValue3;
        cf::CBattleStateEntry ev = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        ev.mId = cf::BATTLE_STATUS_PHYS_RESIST_UP;
        applyBattleEvent(pc, acc, &ev, tgt);

        ev.mId = cf::BATTLE_STATUS_SPIKE_B;
        {
            cf::CActorStats* pcStat = pc->getCurrentStats();
            ev.mValue = pcStat->atkEth * 2;
        }
        applyBattleEvent(pc, acc, &ev, tgt);

        ev.mId = cf::BATTLE_STATUS_TP_REGENERATION;
        ev.mValue = 0x14;
        ev.mValue2 = 2;
        ev.mValue3 = savedValue3;
        ev.mInterval = 1.0f;
        applyBattleEvent(pc, acc, &ev, tgt);
        break;
    }

    case 243: {
        CfEnumListHolder holder;
        f32 artsRange = artsData != nullptr ? artsData->mRange : 0.0f;
        u32 artsId = artsData != nullptr ? artsData->mHate : 0;

        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case243Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case243Event.mId = cf::BATTLE_STATUS_STR_UP;

        {
            // Everyone of the party near the user.
            {
                cf::CfObjEnumList* list = holder.get();
                list->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);

                ml::CVec3* idObj = pc->getPosVector();

                list = holder.get();
                list->filterInRange(idObj, 0, artsRange);

                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* actorAcc = getObjectActor(holder.get()->getObjectAt(i));
                    applyBattleEvent(pc, actorAcc, &case243Event, tgt);
                }
            }

            // Everyone but the target loses status 0x0B.
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actorAcc = getObjectActor(holder.get()->getObjectAt(i));
                if (actorAcc == acc) continue;
                actorAcc->clearStatusId(cf::BATTLE_STATUS_SWAY);
            }

            f32 statusRate = applyBattleStatusRate(pc, tgt);

            // Hate of every enemy near the user.
            {
                cf::CfObjEnumList* list = holder.get();
                list->startEnumObjects(cf::CfObjEnumList::ENUM_ENE, 0);

                ml::CVec3* idObj = pc->getPosVector();

                list = holder.get();
                list->filterInRange(idObj, 8, artsRange);

                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* actorAcc = getObjectActor(holder.get()->getObjectAt(i));
                    if (actorAcc == acc) continue;

                    // Not those that already aim at the user.
                    {
                        objId = pc->mObjectId;
                        u32 targetId = actorAcc->getTargetId();
                        if (targetId == objId) continue;

                        s32 product = artsId * (pc->getLevel() + 14);
                        actorAcc->addHate(pc, 0.0f, statusRate * (f32)product, 0.0f);
                    }
                }
            }
        }
        break;
    }

    case 254: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case254Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case254Event.mId = cf::BATTLE_STATUS_BLOW_GUARD;
        applyBattleEvent(pc, acc, &case254Event, tgt);

        case254Event.mId = cf::BATTLE_STATUS_KNOCK_BACK_GUARD;
        applyBattleEvent(pc, acc, &case254Event, tgt);

        case254Event.mId = cf::BATTLE_STATUS_HATE_FROM_ALL;
        case254Event.mValue = 2;
        case254Event.mValue2 = 0;
        case254Event.mInterval = 1.0f;
        applyBattleEvent(pc, acc, &case254Event, tgt);
        break;
    }

    case 244: {
        if (pc == nullptr) {
            break;
        }
        evt->mGroup = evt->mId;

        cf::CBattleStateEntry case244PlayerEvent = *evt;

        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;

        cf::CBattleStateEntry case244ActorEvent = *evt;

        case244ActorEvent.mId = cf::BATTLE_STATUS_TARGET_LOCK;
        case244ActorEvent.mValue = pc->mObjectId;
        if (!applyBattleEvent(pc, acc, &case244ActorEvent, tgt)) {
            return 0;
        }

        acc->mImpl->changeTarget(pc->mObjectId);

        case244PlayerEvent.mId = cf::BATTLE_STATUS_DOUBLE_ATTACK_UP;
        case244PlayerEvent.mValue = 0x19;
        applyBattleEvent(nullptr, pc, &case244PlayerEvent, tgt);

        case244PlayerEvent.mId = 0xF4;
        applyBattleEvent(nullptr, pc, &case244PlayerEvent, tgt);

        case244PlayerEvent.mId = cf::BATTLE_STATUS_TARGET_LOCK;
        case244PlayerEvent.mValue = acc->mObjectId;
        case244PlayerEvent.mFlags |= cf::CBattleStateEntry::FLAG_SILENT;
        applyBattleEvent(pc, pc, &case244PlayerEvent, tgt);
        return 1;
    }

    case cf::BATTLE_STATUS_RECAST_STANCE: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case239Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case239Event.mId = cf::BATTLE_STATUS_RECAST_FAST;
        applyBattleEvent(pc, acc, &case239Event, tgt);

        case239Event.mId = cf::BATTLE_STATUS_NO_ATTACK;
        case239Event.mValue = 0;
        applyBattleEvent(pc, acc, &case239Event, tgt);

        case239Event.mId = cf::BATTLE_STATUS_NO_MOVE;
        case239Event.mValue = 0;
        applyBattleEvent(pc, acc, &case239Event, tgt);
        break;
    }

    case 240: {
        // Status 0xF1 rejects the event.
        if (acc->isStatusActive(0xF1)) {
            return 0;
        }

        s32 amount = 0x23;
        if (acc->getStatusTable() != nullptr) {
            s32 sv;
            if (acc->getStatusTable()->GetSum(0x83, &sv)) {
                amount /= (f32)(0x64 - sv) / 100.0f;
            }
        }

        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case240Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case240Event.mId = cf::BATTLE_STATUS_TP_LOSS;
        case240Event.mValue = amount;
        case240Event.mValue2 = 0xF0;
        case240Event.mInterval = 1.0f;
        applyBattleEvent(pc, acc, &case240Event, tgt);

        case240Event.mId = cf::BATTLE_STATUS_REGENERATION;
        case240Event.mValue = 0;
        case240Event.mValue2 = 3;
        case240Event.mInterval = 1.0f;
        applyBattleEvent(pc, acc, &case240Event, tgt);

        case240Event.mId = 0x2E;
        case240Event.mValue = 0;
        applyBattleEvent(pc, acc, &case240Event, tgt);
        break;
    }

    case 241: {
        evt->mGroup = evt->mId;
        s32 amount = 0x0F;
        cf::CBattleStateEntry case241Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        if (acc->getStatusTable() != nullptr) {
            s32 sv;
            if (acc->getStatusTable()->GetSum(0x83, &sv)) {
                amount /= (f32)(0x64 - sv) / 100.0f;
            }
        }

        case241Event.mId = cf::BATTLE_STATUS_TP_LOSS;
        case241Event.mValue = amount;
        case241Event.mValue2 = 0xF1;
        case241Event.mInterval = 1.0f;
        applyBattleEvent(pc, acc, &case241Event, tgt);

        case241Event.mId = cf::BATTLE_STATUS_REGENERATION;
        case241Event.mValue = 0;
        case241Event.mValue2 = 3;
        case241Event.mInterval = 1.0f;
        applyBattleEvent(pc, acc, &case241Event, tgt);

        case241Event.mId = 0x2E;
        case241Event.mValue = 0;
        applyBattleEvent(pc, acc, &case241Event, tgt);

        case241Event.mId = cf::BATTLE_STATUS_NO_ARTS;
        applyBattleEvent(pc, acc, &case241Event, tgt);

        case241Event.mId = 0xCC;
        applyBattleEvent(pc, acc, &case241Event, tgt);
        break;
    }

    case 242: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case242Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case242Event.mId = cf::BATTLE_STATUS_HATE_CUT;
        applyBattleEvent(pc, acc, &case242Event, tgt);

        case242Event.mId = cf::BATTLE_STATUS_NO_HATE;
        case242Event.mValue = 0;
        applyBattleEvent(pc, acc, &case242Event, tgt);
        break;
    }

    case 246: {
        s32 rnd = ml::math::mtRand(evt->mValue2, evt->mValue);

        // The target loses tension points, the user gets them.
        acc->addTp((f32)(-rnd));
        pc->addTp((f32)rnd);

        if (pc->getTp() > 99.0f) {
            pc->setTp(99.0f);
        }

        evt->mGroup = evt->mId;
        evt->mTimeLeft = (f32)rnd;
        cf::CBattleStateEntry case246Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case246Event.mId = 0xC3;
        case246Event.mValue = 0;
        applyBattleEvent(pc, acc, &case246Event, tgt);

        case246Event.mId = cf::BATTLE_STATUS_NO_HEAL;
        case246Event.mValue = 0;
        applyBattleEvent(pc, acc, &case246Event, tgt);
        break;
    }

    case cf::BATTLE_STATUS_REFLECT: {
        evt->mValue = 0;
        break;
    }

    case cf::BATTLE_STATUS_AIM_AT_ONE: {
        if (acc->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)) {
            return 0;
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case274Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case274Event.mId = cf::BATTLE_STATUS_STR_UP;
        case274Event.mValue = 0x19;
        applyBattleEvent(pc, acc, &case274Event, tgt);

        case274Event.mId = cf::BATTLE_STATUS_ATTACK_SPEED_UP;
        case274Event.mValue = 0x32;
        applyBattleEvent(pc, acc, &case274Event, tgt);

        case274Event.mId = cf::BATTLE_STATUS_NO_FAINT;
        case274Event.mValue = 0;
        applyBattleEvent(pc, acc, &case274Event, tgt);

        case274Event.mId = cf::BATTLE_STATUS_NO_DOWN;
        case274Event.mValue = 0;
        applyBattleEvent(pc, acc, &case274Event, tgt);

        case274Event.mId = cf::BATTLE_STATUS_ATTACK_SPEED_DOWN_GUARD;
        case274Event.mValue = 0x64;
        applyBattleEvent(pc, acc, &case274Event, tgt);

        acc->setTp(0.0f);

        // The actor that gave the status, or else someone of the party at random.
        {
            cf::CfObject* obj = findObjectById(acc->getTargetId());
            cf::CfObjectActor* acc = getObjectActor(obj);
            if (acc != nullptr) {
                if (acc->isDead() == 0) {
                    evt->mValue = acc->mObjectId;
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
        if (acc->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)) {
            return 0;
        }
        evt->mGroup = evt->mId;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;

        // The amount by the target's level.
        {
            s32 level = acc->getLevel();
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
                if ((s32)acc->getFamily() == 5) {
                    count--;
                }

                BdatHeader* file = CBdat::getInstance()->getFP(acc->mObjectName);
                BdatValue str;
                str = getBdatStringColumnValue(file, "Lv_up_str", acc->mDataIndex);
                BdatValue agi = getBdatStringColumnValue(file, "Lv_up_agi", acc->mDataIndex);
                BdatValue eth = getBdatStringColumnValue(file, "Lv_up_eth", acc->mDataIndex);

                evt->mValue = count;
                evt->mValue2 = count * str.h;
                evt->mValue3 = count * agi.h;
                evt->mMaxValue = count * eth.h;
            }
        }

        acc->setTp(0.0f);
        break;
    }

    case 275: {
        if (acc->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)) {
            return 0;
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case275Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case275Event.mId = cf::BATTLE_STATUS_REGENERATION;
        case275Event.mValue = 0;
        case275Event.mValue2 = 4;
        case275Event.mInterval = 2.0f;
        applyBattleEvent(pc, acc, &case275Event, tgt);
        break;
    }

    case 276: {
        if (acc->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)) {
            return 0;
        }
        break;
    }

    case 277: {
        if (acc->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)) {
            return 0;
        }
        evt->mGroup = evt->mId;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        break;
    }

    case 278: {
        if (acc->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)) {
            return 0;
        }
        break;
    }

    case 236: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case236Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case236Event.mFlags |= cf::CBattleStateEntry::FLAG_SILENT;
        case236Event.mId = cf::BATTLE_STATUS_PHYS_RESIST_UP;
        applyBattleEvent(pc, acc, &case236Event, tgt);

        case236Event.mId = cf::BATTLE_STATUS_ETHER_RESIST_UP;
        applyBattleEvent(pc, acc, &case236Event, tgt);
        break;
    }

    case cf::BATTLE_STATUS_ADD_PARTY_GAUGE: {
        mPartyGauge.addClamped(evt->mValue);
        break;
    }

    case 255: {
        return 1;
    }

    case 193: {
        evt->mTimeLeft = 5.0f;
        break;
    }

    case 153: {
        acc->addTp((f32)evt->mValue);
        break;
    }

    case cf::BATTLE_STATUS_MIN_HATE: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case257Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case257Event.mId = cf::BATTLE_STATUS_HATE_CUT;
        case257Event.mValue = 0;
        applyBattleEvent(pc, acc, &case257Event, tgt);

        case257Event.mId = cf::BATTLE_STATUS_CRIT_RATE_UP;
        case257Event.mValue = 0x64;
        applyBattleEvent(pc, acc, &case257Event, tgt);
        break;
    }

    case 258: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case258Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case258Event.mId = cf::BATTLE_STATUS_ATTACK_SPEED_UP;
        applyBattleEvent(pc, acc, &case258Event, tgt);

        // Removes the statuses that may be lifted.
        for (s32 i = 0; i < 0x20; i++) {
            cf::CBattleStateEntry* r = acc->getDebuffEntry(i);

            if (isBattleStatusKind3(r->mGroup)) continue;
            if (r->mSource & (cf::CBattleStateEntry::SOURCE_SELF_EVENT | cf::CBattleStateEntry::SOURCE_GEM | cf::CBattleStateEntry::SOURCE_GEM_ATTACK)) continue;

            acc->removeStatusEntry(r);
        }
        break;
    }

    case 259: {
        if (pc != nullptr && pc->mHeldStatusId != 0) {
            cf::CBattleStateEntry case259Event = *evt;
            case259Event.mId = cf::BATTLE_STATUS_FAINT;
            case259Event.mValue = 0x03;
            applyBattleEvent(pc, acc, &case259Event, tgt);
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
                cf::CActorHate* result = actor->findHateEntry(acc->mObjectId);
                if (result != nullptr) {
                    actor->addHate(pc, result->mFixed * ((f32)evt->mValue / 100.0f), result->mTimed1 * ((f32)evt->mValue / 100.0f), result->mTimed2 * ((f32)evt->mValue / 100.0f));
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
        if (acc->mHeldStatusId != 0) {
            cf::CBattleStateEntry* entry = acc->findStatusEntry(acc->mHeldStatusId);
            s32 prevType = entry->mGroup;
            if (prevType != 0) {
                for (s32 i = 0; i < 0x68; i++) {
                    cf::CBattleStateEntry* item = acc->getEntryByIndex(i);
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
                if (actor != nullptr && actor != acc) {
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
        acc->addTension(evt->mValue);
        break;
    }

    case 249: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case249Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        if (pc == acc) {
            const s32 eventTypes[5] = { cf::BATTLE_STATUS_STR_UP, cf::BATTLE_STATUS_AGI_UP, cf::BATTLE_STATUS_ETH_UP,
                cf::BATTLE_STATUS_ARM_PHY_UP, cf::BATTLE_STATUS_ARM_ETH_UP };
            case249Event.mId = eventTypes[ml::math::mtRand(5)];
            applyBattleEvent(pc, acc, &case249Event, tgt);
        }
        case249Event.mId = 0xBF;
        case249Event.mValue = 0;
        applyBattleEvent(pc, acc, &case249Event, tgt);
        if (pc == acc) {
            break;
        }
        return 1;
    }

    case 260: {
        const s32 weights[6] = { 2, 5, 40, 25, 25, 100 };
        s32 roll = ml::math::mtRand(100);
        s32 chosen = 0;
        s32 i = 0;
        s32 named = acc->mNamed;
        if ((named != 2 && named != 0) || sCItemFourSharedBlock.mCount >= 4) {
            i = 3;
        }
        if ((s32)(acc->getLevel() - pc->getLevel()) > 10) i = 5;
        for (; i < 6; i++) {
            roll -= weights[i];
            if (roll < 0) { chosen = i; break; }
        }
        s32 clearedValue = 0;
        u32 inheritedFlag = 0x10000;
        for (;;) {
            s32 chainLevel = 0;
            s32 chainResult = -1;
            s32 selectedArts = 0;
            switch (chosen) {
            case 0: chainLevel = 3; selectedArts = 0; break;
            case 1: chainLevel = 2; selectedArts = 1; break;
            case 2: chainLevel = 1; selectedArts = 2; break;
            case 3: {
                if (pc != nullptr) {
                    cf::CActorParamStatusTable* statObj = pc->getStatusTable();
                    if (statObj != nullptr) {
                        statObj = pc->getStatusTable();
                        if (statObj->TestBit(0x78)) {
                            for (s32 n = 1; n <= 8; n++) {
                                cf::CtrlObjectParamEntry* obj = CtrlObjectParamWork::getCharEntry(n);
                                obj->giveRewards(acc->getExp() >> 1, 0, acc->getLevel(), 0, 1, 0);
                            }
                            chainResult = 1; selectedArts = 3;
                            break;
                        }
                    }
                }
                chosen = 5;
                continue;
            }
            case 4: {
                if (pc != nullptr) {
                    cf::CActorParamStatusTable* statObj = pc->getStatusTable();
                    if (statObj != nullptr) {
                        statObj = pc->getStatusTable();
                        if (statObj->TestBit(0x79)) {
                            for (s32 n = 1; n <= 8; n++) {
                                cf::CtrlObjectParamEntry* obj = CtrlObjectParamWork::getCharEntry(n);
                                obj->giveRewards(0, acc->getAp() >> 1, acc->getLevel(), 0, 1, 0);
                            }
                            chainResult = 2; selectedArts = 4;
                            break;
                        }
                    }
                }
                chosen = 5;
                continue;
            }
            case 5: {
                cf::CBattleStateEntry actorEvent = *evt;
                actorEvent.mId = clearedValue;
                actorEvent.mValue = clearedValue;
                actorEvent.mTimeLeft = 0.0f;
                actorEvent.mSource = inheritedFlag;
                actorEvent.mFlags |= cf::CBattleStateEntry::FLAG_UNTIL_RESET | cf::CBattleStateEntry::FLAG_SHOW_IN_GROUP;
                cf::CBattleStateEntry playerEvent = actorEvent;
                playerEvent.mFlags |= cf::CBattleStateEntry::FLAG_ADD_UP;
                getCfObjectPc(pc);
                switch (rand() % 4) {
                case 0: {
                    s32 k = (s32)(0.5f * pc->getMaxHp());
                    acc->addHp((f32)-k);
                    k *= calcBattleDamage(pc, pc, tgt);
                    pc->addHp((f32)k);
                    chainResult = 3; selectedArts = 8;
                    break;
                }
                case 1: {
                    actorEvent.mId = cf::BATTLE_STATUS_STR_DOWN;
                    actorEvent.mValue = 10;
                    playerEvent.mId = cf::BATTLE_STATUS_STR_UP;
                    {
                        cf::CActorStats* accArts = acc->getTableStats();
                        s32 pct = ml::math::round(0.1f * accArts->str);
                        cf::CActorStats* pcArts = pc->getTableStats();
                        s32 pcStr = pcArts->str;
                        playerEvent.mMaxValue = 50;
                        playerEvent.mValue = pct * 100 / pcStr;
                    }
                    chainResult = 4; selectedArts = 5;
                    break;
                }
                case 2: {
                    actorEvent.mId = cf::BATTLE_STATUS_AGI_DOWN;
                    actorEvent.mValue = 10;
                    playerEvent.mId = cf::BATTLE_STATUS_AGI_UP;
                    {
                        cf::CActorStats* accArts = acc->getTableStats();
                        s32 pct = ml::math::round(0.1f * accArts->agi);
                        cf::CActorStats* pcArts = pc->getTableStats();
                        s32 pcAgi = pcArts->agi;
                        playerEvent.mMaxValue = 50;
                        playerEvent.mValue = pct * 100 / pcAgi;
                    }
                    chainResult = 5; selectedArts = 7;
                    break;
                }
                case 3: {
                    actorEvent.mId = cf::BATTLE_STATUS_ETH_DOWN;
                    actorEvent.mValue = 10;
                    playerEvent.mId = cf::BATTLE_STATUS_ETH_UP;
                    {
                        cf::CActorStats* accArts = acc->getTableStats();
                        s32 pct = ml::math::round(0.1f * accArts->eth);
                        cf::CActorStats* pcArts = pc->getTableStats();
                        s32 pcEth = pcArts->eth;
                        playerEvent.mMaxValue = 50;
                        playerEvent.mValue = pct * 100 / pcEth;
                    }
                    chainResult = 6; selectedArts = 6;
                    break;
                }
                }
                if (actorEvent.mId != 0) {
                    if (!applyBattleEvent(pc, acc, &actorEvent, tgt)) return 0;
                    if (!applyBattleEvent(pc, pc, &playerEvent, tgt)) return 0;
                }
                break;
            }
            }
            // The three best results are a gift. Without room for it one of the effects comes
            // instead.
            if (chainLevel != 0) {
                if (!CItemFour::rollBoxEntry(chainLevel, acc->mDataIndex)) {
                    chosen = 5;
                    continue;
                }
                chainResult = 0;
            }
            CUICfManager::queueGetItemMultiMenu((u8)chainResult);
            CCharVoiceMan::enqueueArtsVoice(pc, selectedArts);
            return 1;
        }
    }

    case 261: {
        evt->mGroup = evt->mId;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        if (acc->isStatusActive(cf::BATTLE_STATUS_AIM_AT_ONE)) {
            cf::CAttackParam* artsData = tgt->mArts;
            s32 artsVal = artsData->getArtsLevel();
            s32 rate = artsVal * 5 + 50;
            if (pc->getTensionLevel() == TENSION_LOW) rate -= 25;
            if (pc->getTensionLevel() == TENSION_LOWEST) rate = 0;
            if (ml::math::mtRand(100) < rate) {
                acc->clearStatusId(cf::BATTLE_STATUS_AIM_AT_ONE);
            }
        }
        cf::CBattleStateEntry case261Event = *evt;
        case261Event.mId = cf::BATTLE_STATUS_ACT_FAIL;
        case261Event.mValue = pc->mObjectId;
        if (!applyBattleEvent(pc, acc, &case261Event, tgt)) return 0;
        break;
    }

    case cf::BATTLE_STATUS_DAMAGE_BY_DEBUFFS: {
        for (s32 i = 0; i < 0x20; i++) {
            cf::CBattleStateEntry* item = acc->getDebuffEntry(i);
            if (!isBattleStatusKind3(item->mGroup)) {
                if (!(item->mSource & (cf::CBattleStateEntry::SOURCE_SELF_EVENT | cf::CBattleStateEntry::SOURCE_GEM | cf::CBattleStateEntry::SOURCE_GEM_ATTACK))) {
                    acc->removeStatusEntry(item);
                }
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_SPAWN_ELEMENT: {
        s32 artsNo = CPcEffect07::spawnLast();
        if (artsNo < 0) return 0;
        if (ml::math::mtRand(100) < evt->mValue) {
            CPcEffect07::spawnLast();
        }
        s32 artsNumbers[6] = { 6, 4, 7, 8, 9, 5 };
        s32 eventTypes[6] = { cf::BATTLE_STATUS_ELEMENT_AURA_ELECTRIC, cf::BATTLE_STATUS_ELEMENT_AURA_FIRE,
            cf::BATTLE_STATUS_ELEMENT_AURA_ICE, cf::BATTLE_STATUS_ELEMENT_AURA_WIND, cf::BATTLE_STATUS_ELEMENT_AURA_EARTH,
            cf::BATTLE_STATUS_ELEMENT_AURA_WATER };
        cf::CBattleStateEntry case287Event;
        memset(&case287Event, 0, sizeof(case287Event));
        case287Event.mGiverId = pc->mObjectId;
        for (s32 i = 0; i < 6; i++) {
            if (artsNo != artsNumbers[i]) continue;
            if (pc->isStatusActive(eventTypes[i])) break;
            for (s32 idx = 0; idx <= 1; idx++) {
                for (s32 slot = 0; slot < 8; slot++) {
                    cf::CArtsParam* artsParam = pc->getArtsSet()->getArtsParamRC2(idx, slot);
                    if ((int)artsParam->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_4 &&
                        artsNo == artsParam->mElem) {
                        case287Event.mId = eventTypes[i];
                        case287Event.mValue = artsParam->getStatusValue();
                        case287Event.mValue2 =
                                     artsParam->mStVal2;
                        cf::CBattleManager::spInstance->applyBattleEvent(pc, acc, &case287Event, nullptr);
                        break;
                    }
                }
            }
            break;
        }
        return 1;
    }

    case 250: {
        for (s32 i = 0; i < 0x20; i++) {
            cf::CBattleStateEntry* item = acc->getDebuffEntry(i);
            if (!isBattleStatusKind3(item->mGroup)) {
                if (!(item->mSource & (cf::CBattleStateEntry::SOURCE_SELF_EVENT | cf::CBattleStateEntry::SOURCE_GEM | cf::CBattleStateEntry::SOURCE_GEM_ATTACK))) {
                    acc->removeStatusEntry(item);
                }
            }
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case250Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case250Event.mId = cf::BATTLE_STATUS_REGENERATION;
        applyBattleEvent(pc, acc, &case250Event, tgt);
        break;
    }

    case 251: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case251Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case251Event.mId = cf::BATTLE_STATUS_ATTACK_SPEED_UP;
        applyBattleEvent(pc, acc, &case251Event, tgt);
        case251Event.mId = cf::BATTLE_STATUS_DOUBLE_ATTACK_UP;
        case251Event.mValue = 25;
        applyBattleEvent(pc, acc, &case251Event, tgt);
        case251Event.mId = cf::BATTLE_STATUS_PHYS_RESIST_DOWN;
        case251Event.mValue = 25;
        applyBattleEvent(pc, acc, &case251Event, tgt);
        break;
    }

    case 267: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case267PrimaryEvent = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        cf::CBattleStateEntry case267SecondaryEvent = *evt;
        case267SecondaryEvent.mId = cf::BATTLE_STATUS_TARGET_LOCK;
        case267SecondaryEvent.mValue = pc->mObjectId;
        if (!applyBattleEvent(pc, acc, &case267SecondaryEvent, tgt)) return 0;
        acc->mImpl->changeTarget(pc->mObjectId);
        case267PrimaryEvent.mId = cf::BATTLE_STATUS_CRIT_RATE_UP;
        case267PrimaryEvent.mValue = 0x32;
        applyBattleEvent(pc, pc, &case267PrimaryEvent, tgt);
        case267PrimaryEvent.mId = cf::BATTLE_STATUS_TP_ON_HIT;
        case267PrimaryEvent.mValue = 5;
        applyBattleEvent(pc, pc, &case267PrimaryEvent, tgt);
        case267PrimaryEvent.mId = cf::BATTLE_STATUS_TARGET_LOCK;
        case267PrimaryEvent.mValue = acc->mObjectId;
        case267PrimaryEvent.mFlags |= cf::CBattleStateEntry::FLAG_SILENT;
        applyBattleEvent(pc, pc, &case267PrimaryEvent, tgt);
        acc = pc;
        break;
    }

    case 290: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case290Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case290Event.mFlags |= cf::CBattleStateEntry::FLAG_SHOW_IN_GROUP;
        case290Event.mId = cf::BATTLE_STATUS_ETH_DOWN;
        if (!applyBattleEvent(pc, acc, &case290Event, tgt)) return 0;
        case290Event.mId = cf::BATTLE_STATUS_ETH_UP;
        cf::CBattleStateEntry* entry = pc->matchStatusEntry(cf::BATTLE_STATUS_ETH_UP, case290Event.mGiverId, case290Event.mSourceKey, 0);
        if (entry != nullptr) {
            entry->mValue += 5;
            entry->mTimeLeft = evt->mTimeLeft;
            break;
        }
        applyBattleEvent(pc, pc, &case290Event, tgt);
        break;
    }

    case 291: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case291Event = *evt;
        evt->mFlags |= cf::CBattleStateEntry::FLAG_GROUP_MAIN;
        case291Event.mFlags |= cf::CBattleStateEntry::FLAG_SHOW_IN_GROUP;
        case291Event.mId = cf::BATTLE_STATUS_STR_DOWN;
        if (!applyBattleEvent(pc, acc, &case291Event, tgt)) return 0;
        case291Event.mId = cf::BATTLE_STATUS_STR_UP;
        cf::CBattleStateEntry* entry = pc->matchStatusEntry(cf::BATTLE_STATUS_STR_UP, case291Event.mGiverId, case291Event.mSourceKey, 0);
        if (entry != nullptr) {
            entry->mValue += 5;
            entry->mTimeLeft = evt->mTimeLeft;
            break;
        }
        applyBattleEvent(pc, pc, &case291Event, tgt);
        break;
    }

    case cf::BATTLE_STATUS_REMOVE_ALL: {
        u16 tgtId;
        for (s32 i = 0; i < 0x20; i++) {
            if (!isBattleStatusKind3(acc->getBuffEntry(i)->mGroup)) {
                if (tgt != nullptr) {
                    tgtId = tgt->mSerial;
                    u16 ownerId = acc->getBuffEntry(i)->mMoveSerial;
                    if (ownerId == tgtId) continue;
                }
                acc->clearStatusId(acc->getBuffEntry(i)->mId);
            }
        }
        for (s32 i = 0; i < 0x20; i++) {
            if (!isBattleStatusKind3(acc->getDebuffEntry(i)->mGroup)) {
                if (tgt != nullptr) {
                    tgtId = tgt->mSerial;
                    u16 ownerId = acc->getDebuffEntry(i)->mMoveSerial;
                    if (ownerId == tgtId) continue;
                }
                acc->clearStatusId(acc->getDebuffEntry(i)->mId);
            }
        }
        break;
    }

    case cf::BATTLE_STATUS_NO_REACTION: {
        if (pc != nullptr) {
            if ((pc->mKindFlags & cf::CfObject::KIND_PC) && (pc->mDataIndex == cf::CHARA_REYN)) {
                if (pc->isStatusActive(cf::BATTLE_STATUS_NO_REACTION)) {
                    pc->clearStatusId(cf::BATTLE_STATUS_NO_REACTION);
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

    // A held status comes with event 0x34.
    if (isBattleStatusKind3(evt->mId)) {
        cf::CBattleStateEntry* regeneration = acc->findStatusEntry(cf::BATTLE_STATUS_HELD_REGENERATION);
        if (regeneration != nullptr) {
            cf::CBattleStateEntry tailEvent = *evt;
            tailEvent.mId = cf::BATTLE_STATUS_REGENERATION;
            tailEvent.mGiverId = acc->mObjectId;
            tailEvent.mSourceKey = 0x90;
            tailEvent.mValue = regeneration->mValue;
            tailEvent.mValue2 = 0;
            tailEvent.mInterval = 2.0f;
            tailEvent.mFlags |= regeneration->mFlags;
            applyBattleEvent(pc, acc, &tailEvent, tgt);
        }
    }

    // Skill 0x9E changes good statuses.
    if (pc != nullptr) {
        if (isBattleStatusKind0(evt->mId)) {
            cf::CBattleStateEntry* longer = acc->findStatusEntry(cf::BATTLE_STATUS_BUFF_LONGER);
            if (longer != nullptr) {
                if (evt->mSource == cf::CBattleStateEntry::SOURCE_STATUS) {
                    s32 percent = longer->mValue;
                    evt->mTimeLeft *= (1.0f + (f32)percent / 100.0f);
                }
            }
        }
    }

    // Skill 0x9F changes bad statuses.
    if (pc != nullptr) {
        if (isBattleStatusKind1(evt->mId)) {
            cf::CBattleStateEntry* longer = pc->findStatusEntry(cf::BATTLE_STATUS_DEBUFF_LONGER);
            if (longer != nullptr) {
                if (evt->mSource == cf::CBattleStateEntry::SOURCE_STATUS) {
                    s32 percent = longer->mValue;
                    evt->mTimeLeft *= (1.0f + (f32)percent / 100.0f);
                }
            }
        }
    }

    // The actor takes the status.
    acc->enterStatusEntry(evt);

    return 1;
}

// The target is immune: marks the move and shows it. Always returns 0.
s32 cf::CBattleManager::markImmune(cf::CfObjectActor* accessor, cf::CBattleStateEntry* evt, cf::CActorMove* target) {
    if (target != nullptr) {
        u32* flags = &target->mFlags[0].flags;
        *flags = *flags | cf::CActorMove::RESULT_SET | cf::CActorMove::RESULT_IMMUNE;
    }

    u32 evtFlags = evt->mFlags;
    if (evtFlags & cf::CBattleStateEntry::FLAG_SILENT) return 0;
    if (evtFlags & cf::CBattleStateEntry::FLAG_HIDE_FAILURE) return 0;

    cf::CAttackParam* subObj = (target != nullptr) ? target->mArts : nullptr;
    if (subObj == nullptr || (s32)subObj->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3) {
        CMenuBattleDamage::setSelectAnim2Flag(0);
        CMenuBattleDamage::setShowEfctPic(0);
        CMenuBattleDamage::setAsteriskNum(0);
        CMenuBattleDamage::setDamageType(cf::DAMAGE_TYPE_9);
        CMenuBattleDamage::setDamageDir(0);
        CMenuBattleDamage::notifyDamage(accessor->mObjectId, 0);
    }
    return 0;
}

// The target has resisted: marks the move and shows it, except for follow-up events.
// Always returns 0.
s32 cf::CBattleManager::markResisted(cf::CfObjectActor* accessor, cf::CBattleStateEntry* evt, cf::CActorMove* target) {
    if (target != nullptr) {
        u32* flags = &target->mFlags[0].flags;
        *flags = *flags | cf::CActorMove::RESULT_SET | cf::CActorMove::RESULT_STATUS_RESISTED;

        if (*flags & cf::CActorMove::RESULT_IMMUNE) return 0;
    }

    u32 evtFlags = evt->mFlags;
    if (evtFlags & cf::CBattleStateEntry::FLAG_SILENT) return 0;
    if (evtFlags & cf::CBattleStateEntry::FLAG_HIDE_FAILURE) return 0;

    // A follow-up event shows nothing.
    if (evt->mGroup == 0 || (evtFlags & (cf::CBattleStateEntry::FLAG_GROUP_MAIN | cf::CBattleStateEntry::FLAG_SHOW_IN_GROUP)) != 0) {
        cf::CAttackParam* subObj = (target != nullptr) ? target->mArts : nullptr;
        if (subObj == nullptr || (s32)subObj->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3) {
            CMenuBattleDamage::setSelectAnim2Flag(0);
            CMenuBattleDamage::setShowEfctPic(0);
            CMenuBattleDamage::setAsteriskNum(0);
            CMenuBattleDamage::setDamageType(cf::DAMAGE_TYPE_8);
            CMenuBattleDamage::setDamageDir(0);
            CMenuBattleDamage::notifyDamage(accessor->mObjectId, 0);
        }
    }

    return 0;
}

void cf::CBattleManager::clearEventNotify(cf::CfObjectActor* actor, u16 subId) {
    cf::CBattleStateEntry buf;
    std::memset(&buf, 0, sizeof(buf));
    buf.mId = subId;
    buf.mFlags |= cf::CBattleStateEntry::FLAG_NO_TIME_LIMIT;
    applyBattleEvent(nullptr, actor, &buf, nullptr);
}

void cf::CBattleManager::clearActorStatus(cf::CfObjectActor* actor, u32 id) {
    actor->clearStatusId(id);
}

void cf::CBattleManager::applyTensionEvent(cf::CfObjectActor* obj1, cf::CfObjectActor* obj2, s32 idx, s32 addVal) {
    s32 selector = sBattleEventTable[idx].selector;
    s32 val3 = sBattleEventTable[idx].val;
    s32 val2 = -1;

    if (val3 == 0x3e7) {
        val2 = 4;
        val3 = 0;
    }

    val3 += addVal;

    if (sBattleEventTable[idx].byteVal != 0) {
        s32 result = cf::CfGameManager::getAffinity(
            obj1->mDataIndex,
            obj2->mDataIndex);
        if (result != -1) {
            val3 += (result / 1000) * sBattleEventTable[idx].byteVal;
        }
    }

    if (selector == 0) {
        if (val2 != -1) {
            obj1->setTensionLevel(val2);
            obj1->setTensionValue(val3);
        } else {
            obj1->addTension(val3);
        }
    } else if (selector == 1) {
        if (val2 != -1) {
            obj2->setTensionLevel(val2);
            obj2->setTensionValue(val3);
        } else {
            obj2->addTension(val3);
        }
    } else if (selector == 2) {
        if (val2 != -1) {
            obj1->setTensionLevel(val2);
            obj1->setTensionValue(val3);
        } else {
            obj1->addTension(val3);
        }

        if (val2 != -1) {
            obj2->setTensionLevel(val2);
            obj2->setTensionValue(val3);
        } else {
            obj2->addTension(val3);
        }
    } else {
        for (reslist<cf::CfObjectActor*>::iterator it = mActorList2.begin(); it != mActorList2.end(); ++it) {
            cf::CfObjectActor* actor = *it;
            if (val2 != -1) {
                (actor)->setTensionLevel(val2);
                (actor)->setTensionValue(val3);
            } else {
                (actor)->addTension(val3);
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

// Whether an enemy with this id takes part in the battle, or, when there is no enemy, is
// aimed at by someone who does.
s32 cf::CBattleManager::findActorByKind(s32 named) {
    for (reslist<cf::CfObjectActor*>::iterator it = mActorList3.begin(); it != mActorList3.end(); ++it) {
        cf::CfObjectActor* enemy = *it;
        if (enemy->mNamed == named)
            return 1;
    }

    if (mActorList3.size() == 0) {
        for (reslist<cf::CfObjectActor*>::iterator it = mActorList1.begin(); it != mActorList1.end(); ++it) {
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
    for (reslist<cf::CfObjectActor*>::iterator it = mActorList3.begin(); it != mActorList3.end(); ++it) {
        (*it)->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
    }
}

void cf::CBattleManager::refreshChainEnum() {
    mChain.discardVoice();

    resetEnumeratedBattleActors();

    {
        for (reslist<cf::CfObjectActor*>::iterator it = mActorList3.begin(); it != mActorList3.end(); ++it) {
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

    for (reslist<cf::CfObjectActor*>::iterator it = mActorList2.begin(); it != mActorList2.end(); ++it) {
        (*it)->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
    }
}

// The battle is over: hands out the items won in it, unless the game is busy.
void cf::CBattleManager::onActorsEmpty() {
    if (sCItemFourSharedBlock.mCount == 0) return;

    if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_MAP_JUMP)) {
        if (!cf::CfGameManager::getInstance()->isEventBusy()) {
            if (!cf::CfGameManager::getInstance()->isEventRunning()) {
                {
                    CfEnumListHolder holder;
                    cf::CfObjEnumList* list = holder.get();
                    list->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);

                    list = holder.get();
                    if (list->mObjList.mCount != 0) {
                        CUIWindowManager::createGetItemMulti(&sCItemFourSharedBlock, 0);

                        CItemFour::clearSharedBox();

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
                        CItemFour::clearSharedBox();
                    }
                }
                return;
            }
        }
    }
    CItemFour::clearSharedBox();
}

void cf::CBattleManager::resetStateMask() {
    mFlags = 0;
}
