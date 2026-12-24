#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/menu/CMenuBattleDamage.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/chain/CChain.hpp"
#include "kyoshin/cf/CBattleManagerImports.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/code_8028130C.hpp"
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
#include "kyoshin/UnkClass_805764CC.hpp"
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
#include "kyoshin/cf/code_800F42AC.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/action/CActInput.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

// The vision's default state, which initBattleActorState compares against.
__attribute__((used)) cf::CVision::StateFunc lbl_eu_8052B110 = &cf::CVision::runVisionResetWindows;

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

bool isBattleEventKind1(int);
int classifyBattleCommand(int);

#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "kyoshin/CSysWinBuff.hpp"
#include "kyoshin/code_8028130C.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/CFlagBuffer.hpp"

namespace cf {
void applyBattleDamage(CfObjectPc* pObjectPc, CfObjectEne* pObjectEne);
}

s32 findFreeBattleSlot(cf::CActorMove* obj);

// Once the battle lists are empty, sets every battle actor up again and resets its battle
// status and status counter.
static inline void resetEnumeratedBattleActors() {
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0x20, 0);

    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CActorParam* actor = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
        actor->clearRecasts();
        actor->clearTimedStatuses();
        actor->initTension();
    }
}

// name-guess: turns the target towards the attacker, unless its pose is locked.
static inline void faceAttacker(cf::CfObjectActor* target, cf::CfObjectActor* attacker) {
    if (!(static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field530 & 1)) {
        target->setRotY(ml::pi + attacker->getRotY());
    }
}

// name-guess: the damage values back to nothing.
static inline void clearDamage(cf::CActorMove* move) {
    move->mBaseDamage = 0.0f;
    move->mDamageRate = 0.0f;
    move->mDamage = 0.0f;
    move->mAddedDamage = 0.0f;
    move->unk64 = 0.0f;
}

// Category and type of an art.
static inline int artsCategory(const cf::CAttackParam* arts) { return arts->mAtkType; }
static inline int artsType(const cf::CAttackParam* arts) { return arts->mElem; }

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

// Party slot (from 1) an art belongs to.
static inline int artsOwnerSlot(const cf::CAttackParam* arts) { return arts->mDmgTime; }

// Damage a finished move deals, rounded.
static inline s32 roundedMoveDamage(cf::CActorMove* slot) {
    f32 sum = slot->mDamage + slot->mAddedDamage;
    if (sum < 0.0f) return 0;
    if (slot->mFlags[0].flags & 0x80) return 0;
    return (s32)(sum + (sum > 0.0f ? 0.5 : -0.5));
}

static inline void accumulateMoveDamage(f32& total, cf::CActorMove* slot) {
    total += (f32)roundedMoveDamage(slot);
}

static inline u32 getStatusId(cf::CfObjectActor* o) {
    return *o->mObjectState->getStateData();
}

static inline s32 hasStatus(cf::CfObjectActor* o, int id) {
    u32 sid = getStatusId(o);
    return testActorStatus(o, &sid, id);
}

static inline void installSlot(cf::CfObjectActor* obj, cf::CfObjectActor* src, u8 typeByte) {
    cf::CAIActionSlot slot;
    slot.mTargetId = src->mObjectId;
    slot.entry.b9 = typeByte;
    slot.entry.b10 = 0x64;
    slot.mArtsSlot = -1;
    slot.mDelay = 0.0f;
    slot.entry.flags = 0;
    slot.entry.b2 = cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
    obj->ringPrepend(&slot);
}

// Resist bit for an effect category.
static inline u8 resistMask(const cf::CActorStats* bs, int idx, u8 mask) {
    return bs->elemTol.mEntries[idx].mBits & mask;
}

static inline bool resistBit(const cf::CActorStats* bs, int idx, int cat) {
    switch (cat) {
    case 1: case 2: case 3: return resistMask(bs, idx, 0x80) != 0;
    case 4: return resistMask(bs, idx, 0x01) != 0;
    case 5: return resistMask(bs, idx, 0x02) != 0;
    case 6: return resistMask(bs, idx, 0x04) != 0;
    case 7: return resistMask(bs, idx, 0x08) != 0;
    case 8: return resistMask(bs, idx, 0x10) != 0;
    case 9: return resistMask(bs, idx, 0x20) != 0;
    default: return false;
    }
}

// Status categories 4..9 also resist once their resistance value reaches the threshold.
static inline int resistCheck(const cf::CActorStats* bs, int idx, int cat, int threshold) {
    switch (cat) {
    case 1: case 2: case 3:
        return resistBit(bs, idx, cat);
    case 0:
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
    case 0:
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
        case 4: return 0x1B6;
        case 5: return 0x1BA;
        case 6: return 0x1B5;
        case 7: return 0x1B7;
        case 8: return 0x1B8;
        case 9: return 0x1B9;
        default: return 0;
    }
}

// The move's hit flags without those the damage display does not know.
static inline int damageFlags(const cf::CActorMove* m) {
    int flags = m->mFlags[0].flags & ~0x80000002;
    flags &= ~0x8000041A;
    return flags;
}

// Whether a pointer lies in main memory.
static inline int IsValidPtr(const void* p) {
    int ok = 0;
    if (((u32)p & 3) == 0 && (u32)p >= 0x80000000u && (u32)p < 0x93800000u) ok = 1;
    return ok;
}

namespace cf {
    // Plays the attack sound when a party member hits an enemy.
    void applyBattleDamage(CfObjectPc* pObjectPc, CfObjectEne* pObjectEne){
        CActorMove* param = pObjectPc->getMove();
        cf::CfObjectActor* ene = (cf::CfObjectActor*)pObjectEne;

        if(param->mFlags[0].flags & CActorMove::FLAG_BIT_1){
            CfSoundMan::playActorSound(0, 0x192, 0, 0, 0.6f);
            CfSoundMan::playActorSound(0, 0x191, 0, 0, 0.6f);
        }else if(param->mFlags[0].flags & 0x2000){
            CfSoundMan::playActorSound(0, 0x1C5, 0, 0, 0.6f);
        }else{
            cf::CAttackParam* sub = param->mArts;

            if(sub != nullptr){
                if(sub->mFlags & CActorMove::FLAG_BIT_24){
                    if((s32)pObjectEne->getFamily() == 1 ||
                    (s32)pObjectEne->getFamily() == 2){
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
                        if(pObjectEne != nullptr && (ene->mKindFlags & cf::CfObject::KIND_PC)){
                            cf::CtrlObjectParamEntry* arts = CtrlObjectParam_GetCharEntry(ene->mDataIndex);
                            arts->equip.getStats(1);
                        }

                        if((s32)pObjectEne->getFamily() == 1 ||
                        (s32)pObjectEne->getFamily() == 2){
                            CfSoundMan::playActorSound(0, 0x1AE, 0, 0, 0.6f);
                        }else{
                            CfSoundMan::playActorSound(0, 0x1AD, 0, 0, 0.6f);
                        }
                    }
                }else if((s32)type == 2){
                    if(sub->mFlags & CActorMove::FLAG_BIT_8){
                        CfSoundMan::playActorSound(0, 0x1AC, 0, 0, 0.6f);
                    }else{
                        if(pObjectEne != nullptr && (ene->mKindFlags & cf::CfObject::KIND_PC)){
                            cf::CtrlObjectParamEntry* arts = CtrlObjectParam_GetCharEntry(ene->mDataIndex);
                            arts->equip.getStats(1);
                        }

                        if((s32)pObjectEne->getFamily() == 1 ||
                        (s32)pObjectEne->getFamily() == 2){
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
    if ((obj->mFlags[1].flags & 1) == 0) {
        result = 1;
    } else {
        cf::CActorMove* parent = obj->mParent;
        if (parent != nullptr) {
            if (!parent->hasParticipant() || findObjectById(parent->mTargetId) == 0) {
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
f32 CBattleMan_ApplyStatusRate(cf::CfObjectActor* obj, cf::CActorMove* targetData) {
    if (obj == nullptr || targetData == nullptr) return 1.0f;

    f32 result = 1.0f;
    u32 targetFlags = targetData->mFlags[1].flags;
    s32 stackVal;

    if (targetFlags & 0x200) {
        if (obj->isStatusActive(0xB4)) {
            cf::CBattleStateEntry* entry = obj->findStatusEntry(0xB4);
            result -= 0.01f * (f32)entry->mValue;
        }
    } else if (targetFlags & 0xC00) {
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
        if (targetData->mFlags[1].flags & 0xC00) {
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
            if (obj->mActorFlags & 0x200000) {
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
        if (target->isStatusActive(0x8f) != 0) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(0x8f);
            result += 0.01f * (f32)entry->mValue;
        } else if (target->isStatusActive(0x8e) != 0) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(0x8e);
            result += 0.01f * (f32)entry->mValue;
        }

        if (target->getStatusTable() != nullptr && src != nullptr &&
            (src->mFlags & 0x40000000) && artsCategory(src) == 3) {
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
            if (src != nullptr && (src->mFlags & 0x40000000) && artsCategory(src) == 3) {
                if (obj->getStatusTable()->GetSum(0x3d, &v) != 0) {
                    result += 0.01f * (f32)v;
                }
            }

            if (src != nullptr && (src->mFlags & 0x40000000) && artsType(src) == 5) {
                if (obj->getStatusTable()->GetSum(0x42, &v) != 0) {
                    result += 0.01f * (f32)v;
                }
            }

            // Bonus of status value 0x3f, unless the target's flags or hit rate rule it
            // out.
            if (src != nullptr && (src->mFlags & 0x40000000)) {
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
    CBattleManager::CBattleManager() : unk84(0) {
        mtl::ALLOC_HANDLE heapIndex = CWorkThreadSystem::getWorkMem();
        mActorList1.reserve(heapIndex, 64);
        mActorList2.reserve(heapIndex, 8);
        mActorList3.reserve(heapIndex, 56);
        mBattleEventList.reserve(heapIndex, 4);
        ::getInstance()->registerFactoryEvent(this);
        mVision.unk26238 = 0.0f;
    }

    CBattleManager::~CBattleManager(){
        ::getInstance()->unlinkFactoryById(this);
    }

    CBattleManager* CBattleManager::getInstance() {
        return cf::CBattleManager::spInstance;
    }

    void CBattleManager::getBattleStateA(){
        cf::CBattleManager::spInstance = new (mtl::MemManager::getHandleMEM1()) CBattleManager();
    }

    void CBattleManager::getBattleStateB(){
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
        unk19C.reset();
        mChain.CChain_ResetChainState();
        unk20C8.Tmr_Reset();
        mSuddenCommu.resetPairingState();
        mSuddenCommu.resetPairTimer();
        unk88 = 0.0f;
        unk8C = 0;
        unk90 = 0.0f;
        mVision.unk26234 = 0;
        unk94.clear();
        setPartyMaskFlag(2, 0);
    }
}

// Per-frame update: counts the art timer down, updates the parts and once a second
// removes the actors that have left the field or died.
void cf::CBattleManager::updateBattleManager() {
    // The frame time in seconds.
    f32 delta = gmScene->getFrameDelta() * (1.0f / 30.0f);

    if (CheckUnk84Flag(0x10)) {
        CBattleMan_ClearStateMask(0x10);
        gmGameFlags |= 0x10000000;
    }

    mVision.driveVisionRingFx();
    unk194.tickDecay();
    unk19C.updateTimer();
    mChain.UpdatePerFrame();
    unk20C8.Tmr_Update();
    mSuddenCommu.driveFrame();
    SysWinBuff_EmptyStubB20(&mSuddenCommu.unk28);
    SysWinLog_PollBattleEnd();

    if (unk88 > 0.0f) {
        unk88 -= delta;
        if (unk88 < 0.0f) {
            CBattleMan_ResetTimer();
        } else {
            refreshBattleActors(unk90, unk8C);
        }
    }

    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) == 0) {
        // Once per second, drops actors that left the field and unregisters a dead one.
        // One per pass: unregistering changes the list.
        mVision.unk26238 += delta;
        if (mVision.unk26238 >= 1.0f) {
            for (reslist<cf::CfObjectActor*>::iterator it = mActorList1.begin(); it != mActorList1.end(); ++it) {
                cf::CfObjectActor* obj = *it;
                if (cf::CfGameManager::isObjectAlive(obj) == 0) {
                    mActorList1.remove(obj);
                    _reslist_node<cf::CfObjectActor*>* n;
                    for (n = mActorList2.mStartNodePtr->mNext; n != mActorList2.mStartNodePtr; n = n->mNext) {
                        cf::CfObjectActor* item = n->mItem;
                        if (obj == item) {
                            mActorList2.remove(item);
                            break;
                        }
                    }
                    for (n = mActorList3.mStartNodePtr->mNext; n != mActorList3.mStartNodePtr; n = n->mNext) {
                        cf::CfObjectActor* item = n->mItem;
                        if (obj == item) {
                            mActorList3.remove(item);
                            break;
                        }
                    }
                    break;
                }
                if (obj != nullptr) {
                    u32 state = *obj->mObjectState->getStateData();
                    if (testActorStatus(obj, &state, 0x802)) {
                        unregisterBattleActor(obj);
                        break;
                    }
                }
            }
            mVision.unk26238 = 0.0f;
        }
    }
}

namespace cf {
    void CBattleManager::FactoryEvent2(CfObject* obj){
        // An object has been removed.
        if(obj->mKindFlags & cf::CfObject::KIND_EFFECT){
            this->CBattleMan_EmitVisionEvent(dynamic_cast<cf::CfObjectEff*>(obj));
            return;
        }

        // Only party members and enemies take part in battles.
        if(!(obj->mKindFlags & cf::CfObject::KIND_PC) && !(obj->mKindFlags & cf::CfObject::KIND_ENE)) return;

        cf::CfObjectActor* target = MapFx_ResolveOwner(obj);

        // Unregisters the target everywhere when it takes part in the battle.
        if(mActorList1.find(target) != mActorList1.end()){
            mActorList1.remove(target);
            mChain.NotifyStateChange((u32)target);

            if(target->mKindFlags & cf::CfObject::KIND_PC){
                mActorList2.remove(target);
            }else{
                mActorList3.remove(target);
            }

            if(cf::CBattleManager::spInstance->mActorList3.size() != 0) return;
            onActorsEmpty();
            if(cf::CBattleManager::spInstance->mActorList1.size() != 0) return;

            for(int i = 0; i < 3; i++){
                cf::CfObjectActor* action = MapFx_ResolveOwner(cf::CfGameManager::getPlayer(i));
                if(action != nullptr){
                    action->mObjectState->clearStateFlags8(0x400000);
                    action->mObjectState->clearStateFlags8(0x800000);
                    action->mObjectState->clearStateFlags8(0x80000000);
                    action->dispatchItemLoad(0x8000000);
                    action->dispatchItemLoad(0x10000000);
                }
            }

            setPartyMaskFlag(1, 1);
            gmPauseFlags &= ~0x8;
            mChain.discardVoice();

            resetEnumeratedBattleActors();
        }
    }
}

void cf::CBattleManager::registerBattleActor(cf::CfObjectActor* actor) {
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) return;

    if (actor->mActorFlags & 0x08000000) return;
    if (actor->mActorFlags & 0x00002000) return;

    if (mActorList1.find(actor) == mActorList1.end() && actor->isDead() == 0) {
        mActorList1.push_back(actor);
        mChain.chkActorList(actor);
        if (actor->mKindFlags & cf::CfObject::KIND_PC) {
            mActorList2.push_back(actor);
        } else {
            mActorList3.push_back(actor);
        }

        actor->mImpl->sweepReposition();
        broadcastBattleDamage(actor, 0, 0, 0, 0, 0);

        // Tells every battle event.
        for (reslist<cf::IBattleEvent*>::iterator it = mBattleEventList.begin(); it != mBattleEventList.end(); ++it) {
            ((cf::IBattleEvent*)*it)->onActorRegister(actor);
        }

        // A solo (or empty) party resets the voice state.
        int count = getPartyActorCount();
        if (count <= 1 && (actor->mKindFlags & cf::CfObject::KIND_PC)) {
            CCharVoiceMan_ResetAndAppend();
            SysWinLog_ResetState();
            mSuddenCommu.resetPairTimer();
        }

        if (actor->mKindFlags & cf::CfObject::KIND_ENE) {
            static_cast<cf::CfObjectImplEne*>(actor->mImpl)->scanTimelineCount();
            CCharVoiceMan_LatchPendingVoiceId(actor);
        }
    } else {
        actor->isDead();
    }
}

void cf::CBattleManager::unregisterBattleActor(cf::CfObjectActor* target) {
    if(cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) return;

    // Only actors that take part in the battle can be removed.
    if(mActorList1.find(target) != mActorList1.end()){
        mActorList1.remove(target);
        mChain.NotifyStateChange((u32)target);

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
        target->CObjectParam_setTargetId(0);
    }

    // Tells every battle event.
    for (reslist<cf::IBattleEvent*>::iterator it = mBattleEventList.begin(); it != mBattleEventList.end(); ++it) {
        cf::IBattleEvent* event = *it;
        event->onActorUnregister(target);
    }

    {
        _reslist_node<cf::CfObjectActor*>* cur = mActorList1.mStartNodePtr->mNext;
        _reslist_node<cf::CfObjectActor*>* head = mActorList1.mStartNodePtr;
        while(cur != head) cur = cur->mNext;
    }

    if(cf::CBattleManager::spInstance->mActorList3.size() != 0) return;
    onActorsEmpty();
    if(!(target->mKindFlags & cf::CfObject::KIND_ENE)){
        if(cf::CBattleManager::spInstance->mActorList1.size() != 0) return;
    }

    for(int i = 0; i < 3; i++){
        cf::CActorParam* player = (cf::CActorParam*)cf::CfGameManager::getPlayer(i);
        cf::CActorParam* action = (cf::CActorParam*)MapFx_ResolveOwner(player);
        if(action != nullptr){
            action->mObjectState->clearStateFlags8(0x400000);
            action->mObjectState->clearStateFlags8(0x800000);
            action->mObjectState->clearStateFlags8(0x80000000);
            action->dispatchItemLoad(0x8000000);
            action->dispatchItemLoad(0x10000000);
        }
    }

    setPartyMaskFlag(1, 1);

    gmPauseFlags &= ~0x8;
    mChain.discardVoice();

    resetEnumeratedBattleActors();
}

// Whether the actor takes part in the battle.
bool cf::CBattleManager::listHasValue(cf::CfObjectActor* actor) {
    _reslist_node<CfObjectActor*>* sentinel = mActorList1.mStartNodePtr;
    _reslist_node<CfObjectActor*>* current = sentinel->mNext;
    while (current != sentinel && current->mItem != actor)
        current = current->mNext;
    return current != sentinel;
}

void cf::CBattleManager::initBattleActorState(cf::CfObjectActor* actor, u32 param) {
    // Only while the vision is in its default state.
    if (mVision.isState(lbl_eu_8052B110)) {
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
        cf::CfObjectPc* pc = getCfObjectPc(static_cast<cf::CfObjectMove*>(actor));
        targetId = sub->mTargetId == 0 ? pc->CObjectParam_getTargetId() : sub->mTargetId;
        if (targetId == 0) return;
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        if (static_cast<cf::CfObjectMove*>(pc) == player) {
            CheckUnk84Flag(1);
        }
    } else {
        targetId = actor->CObjectParam_getTargetId();
    }

    // The target must be a party member or an enemy.
    cf::CfObject* targetObj = findObjectById(targetId);
    if (targetObj == nullptr) return;
    if (!(targetObj->mKindFlags & cf::CfObject::KIND_ENE) && !(targetObj->mKindFlags & cf::CfObject::KIND_PC)) return;
    cf::CfObjectActor* res = MapFx_ResolveOwner(targetObj);

    // A move that is not kept starts afresh.
    if (!(sub->mFlags[1].flags & 0x08000000)) {
        sub->mFlags[0].flags = 0;
        sub->mFlags[1].flags &= 0xFFFF0F00;
        std::memset(sub->mTargetIds, 0, sizeof(sub->mTargetIds));
        sub->mTargetHp = res->getHp();
    }

    CCharVoiceMan_CheckAutoTalk(actor);
    mChain.StartArtsCombo(actor);
    dispatchBattleAI(actor, res, sub);

    // Kinds of objects to look for per target type of the art: column 0 for party
    // members, column 1 for everyone else.
    u32 enumMask[12][2] = {
        {0x00, 0x00}, {0x100, 0x20}, {0x20, 0x100}, {0x20, 0x100},
        {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00},
        {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x20, 0x100}
    };

    {
        CfEnumListHolder holder;

        f32 power = subObj->getRadius();
        f32 range = ml::math::degToRad(subObj->mRangeVal);
        u32 mask = enumMask[subObj->mTargetType][!(actor->mKindFlags & cf::CfObject::KIND_PC)];
        s32 shape = subObj->mRangeType;

        // Skill 0x77 raises the range of the art.
        s32 bonus;
        if (actor->getStatusTable() != 0 &&
            actor->getStatusTable()->GetSum(0x77, &bonus) != 0 &&
            (subObj->mFlags & 0x40000000) && 20.0f >= power && power >= 15.0f) {
            power += (f32)bonus;
            if (power > 25.0f) {
                power = 25.0f;
            }
        }

        // Doubled range for the flagged actors.
        if ((subObj->mFlags & 0x40000000) && (actor->mKindFlags & cf::CfObject::KIND_ENE) &&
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
        if (cf::CBattleManager::spInstance->mChain.isBattleType()) {
            origin = *actor->getPosVector();
        }

        // Status 0x95 forces a cone with its own angle.
        if (!(subObj->mFlags & 0x40000000)) {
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
            holder.get()->startEnumObjects(mask, 0x1000);
            holder.get()->rebuildByDistanceCone(&origin, filter, power, range, facing);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_CONE_REVERSE) {
            holder.get()->startEnumObjects(mask, 0x1000);
            holder.get()->rebuildByDistanceCone(&origin, filter, power, range, facing + ml::pi);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_DUAL_CONE) {
            holder.get()->startEnumObjects(mask, 0x1000);
            holder.get()->rebuildByDualCone(&origin, filter, power, range, facing + ml::pi / 2.0f,
                                            range, facing - ml::pi / 2.0f);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_RANGE) {
            holder.get()->startEnumObjects(mask, 0x1000);
            holder.get()->filterInRange(&origin, filter, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_SWEEP) {
            holder.get()->startEnumObjects(mask, 0x1000);
            range = (f32)subObj->mRangeVal / 100.0f;
            holder.get()->filterInSweep(&origin, power, range, facing, filter);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_TARGET_RANGE) {
            holder.get()->startEnumObjects(mask, 0x1000);
            range = (f32)subObj->mRangeVal / 100.0f;
            ml::CVec3* pos = res->getPosVector();
            holder.get()->filterInRange(pos, filter, range);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_ENUM_ONLY) {
            holder.get()->startEnumObjects(mask, 0x1000);
        } else {
            holder.get()->clear();
            if ((int)subObj->mTargetType == 2) {
                holder.get()->appendObjectById(actor->mObjectId);
            } else {
                holder.get()->appendObjectById(res->mObjectId);
                holder.get()->filterInRange(&origin, 0, power);
            }
        }

        // Self-targeting arts always include the user.
        if ((int)subObj->mTargetType == 2) {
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
        cf::CfObjEnumList* list = holder.get();
        std::memset(sub->mTargetIds, 0, sizeof(sub->mTargetIds));
        u32 i = 0;
        int n = 0;
        for (; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjectActor* o = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
            if (o->isDead() == 0 &&
                ((int)subObj->mTargetType != 0xB || o != actor)) {
                sub->mTargetIds[n++] = o->mObjectId;
            }
        }
    }

    // Copies the current move into the selected one and publishes it.
    if (!(sub->mFlags[1].flags & 0x08000000)) {
        actor->clearMoves();
    }
    cf::CActorMove* snapshot = actor->getMove();
    *snapshot = *sub;
    *actor->getMoveSnapshot() = *snapshot;

    if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
        if (!actor->isStatusActive(0x2F)) {
            subObj->mRecastLeft = subObj->getRecast();
        }
        if (!actor->isStatusActive(0x30)) {
            actor->addValue08(0.0f);
        }
        if (!actor->isStatusActive(0x31)) {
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

    if (actor->mDataIndex == 1 && (actor->mKindFlags & cf::CfObject::KIND_PC) &&
        (subObj->mFlags & 0x4000)) {
        cf::CArtsSet* artsSet = actor->getArtsSet();
        artsSet->unk0 = 0;
        actor->clearStatusId(0xEA);
    }

    if (subObj->mFlags & 0x40000000) {
        if (actor->mKindFlags & cf::CfObject::KIND_PC) {
            if (subObj->mArtsId != 1) {
                bindIndexedEffect(0x7A, static_cast<cf::CfObjectMove*>(actor));
                s32 voiceId = 0;
                if (actor->getStatusTable() != 0) {
                    cf::CActorParamStatusTable* skill2 = actor->getStatusTable();
                    skill2->GetSum(0x3B, &voiceId);
                }
                cf::CBattleManager::spInstance->func_800F3970(actor, nullptr, 0x0B, voiceId);
            }
        } else {
            if (subObj->mFlags & 0x80000000) {
                bindIndexedEffect(0x7D, static_cast<cf::CfObjectMove*>(actor));
            } else {
                bindIndexedEffect(0x7C, static_cast<cf::CfObjectMove*>(actor));
            }
        }
        SysWinLog_AdvanceOwnerLadder(actor);
        CCharVoiceMan_EnqueueFreqAndLevelVoice(actor);
    } else {
        CCharVoiceMan_EnqueueDownedActorVoice(actor);
        if (sub->mFlags[1].flags & 0x02000000) {
            BtlDmg_FilterNotifyDamage(actor->mObjectId, 2, 0x10);
        } else if (sub->mFlags[1].flags & 0x01000000) {
            BtlDmg_FilterNotifyDamage(actor->mObjectId, 1, 0x10);
        }
    }

    if (actor->getStatusTable() != 0) {
        if (findFreeBattleSlot(sub) != 0) {
            cf::CActorParamStatusTable* skill3 = actor->getStatusTable();
            if (skill3->TestBit(0x3C) != 0) {
                if (sub->mFlags[1].flags & 0x800) {
                    if (subObj->mArtsId != 1) {
                        actor->setTensionLevel(actor->getTensionLevel() + 1);
                    }
                } else if (sub->mFlags[1].flags & 0x400) {
                    if (subObj->mFlags & 0x4000) {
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

    if(move->mFlags[1].flags & 0x10) return;

    // The dice of the move. Two flags fix the first and the fifth.
    for(int i = 0; i < 13; i++){
        if(move->mFlags[1].flags & 0x40) continue;
        move->mRolls[i] = ml::math::mtRand(100);
        if(CheckUnk84Flag(0x2000) != 0){
            if(i == 4 || i == 0) move->mRolls[i] = 0x63;
        }else if(CheckUnk84Flag(0x4000) != 0){
            if(i == 4 || i == 0) move->mRolls[i] = 0;
        }
    }

    move->mFlags[1].flags |= 0x40000040;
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
        CActInput* input = static_cast<CActInput*>(enemy->getController());
        angle = relativeBearing(diff.x, diff.z, input->mFieldC);
        while(ml::pi <= angle) angle -= ml::tau;
        while(angle < -ml::pi) angle += ml::tau;
    }

    // From which side the blow comes.
    if(-halfHitRange(enemy) <= angle &&
       angle <= halfHitRange(enemy)){
        move->mFlags[0].flags |= 0x82000000;
    }else{
        if(sideConeMin(enemy) <= angle &&
           angle <= sideConeMax(enemy)){
            move->mFlags[0].flags |= 0x84000000;
        }else{
            move->mFlags[0].flags |= 0x81000000;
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

    move->mFlags[1].flags |= 0x40000010;
    move->mSerial = mVision.unk26234;
    mVision.unk26234++;
}

// Sets up a move: resets its results, decides hit, evade and block, then runs the checks
// that set the knockback and launch flags before the damage is worked out.
void cf::CBattleManager::setupBattleMove(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorMove* move) {
    if (enemy == 0) return;

    move->mDamageRate = 1.0f;
    cf::CAttackParam* arts = move->mArts;
    move->mBaseDamage = 1.0f;
    move->mDamage = 0.0f;
    move->mAddedDamage = 0.0f;
    move->unk64 = 0.0f;

    if (obj->mKindFlags & cf::CfObject::KIND_PC) {
        if (move->mFlags[1].flags & 0x400) {
            unk19C.refreshAccum(obj);
        }
    }

    if (arts->mFlags & 0x8) {
        move->mFlags[0].flags |= 0x80000001;
    } else {
        prepareBattleMove(obj, enemy, move);
    }

    if (mChain.HasMemberEntry(obj) != 0) {
        move->mFlags[0].flags |= 0x80004000;
    }

    if (move->mFlags[1].flags & 0x20) return;

    if ((move->mFlags[0].flags & 1) && !(move->mFlags[0].flags & 2) &&
        !(enemy->mActorFlags & 0x1000) &&
        enemy->getMoveSpeedRate() &&
        enemy->isStatusActive(0x32) == 0) {
        s32 flag = 0;

        if (enemy->isStatusActive(0xCE) && (move->mFlags[1].flags & 0x800)) {
            cf::CBattleStateEntry* entry = enemy->findTopStatusEntry(0xCE);
            s32 val = arts->getArtsLevel();
            if (entry->mValue >= val) flag = 1;
        }

        if (flag == 0 &&
            (!(arts->mFlags & 0x2000) ||
             artsOwnerSlot(arts) == obj->getMoveIndex() + 1)) {
            int type = arts->mKbType;
            if (type == 1) {
                if (!enemy->isStatusActive(0xF) &&
                    !enemy->isStatusActive(0x10)) {
                    if (enemy->isStatusActive(0x29)) {
                        cf::CBattleStateEntry* e = enemy->findStatusEntry(0x29);
                        if ((s32)move->mRolls[12] >= e->mValue) {
                            move->mFlags[0].flags |= 0x80010000;
                        }
                    } else {
                        move->mFlags[0].flags |= 0x80010000;
                    }
                }
            } else if (type == 2) {
                int canApply = 1;
                if (enemy->getStatusTable()) {
                    if (enemy->getStatusTable()->TestBit(0x76)) canApply = 0;
                }
                if (enemy->isStatusActive(0x28)) {
                    cf::CBattleStateEntry* e = enemy->findStatusEntry(0x28);
                    if ((s32)move->mRolls[12] < e->mValue) canApply = 0;
                }
                if (canApply) move->mFlags[0].flags |= 0x80020000;
            }
        }
    }

    func_800DCB54(obj, enemy, move);
}

// The checks of setupBattleMove that set the knockback and launch flags, followed by the
// move's battle events.
void cf::CBattleManager::handleBattleMoveEvent(cf::CfObjectActor* attacker, cf::CfObjectActor* enemy, cf::CActorMove* move) {
    if (enemy == nullptr) return;

    cf::CAttackParam* arts = move->mArts;

    move->mFlags[1].flags |= 0x40000100;

    if (!(move->mFlags[0].flags & 2) &&
        !(enemy->mActorFlags & 0x1000) &&
        enemy->getMoveSpeedRate() &&
        enemy->isStatusActive(0x32) == 0) {
        s32 flag = 0;

        if (enemy->isStatusActive(0xCE) && (move->mFlags[1].flags & 0x800)) {
            cf::CBattleStateEntry* entry = enemy->findTopStatusEntry(0xCE);
            s32 val = arts->getArtsLevel();
            if (entry->mValue >= val) flag = 1;
        }

        if (flag == 0) {
            int type = arts->mKbType;
            if (type == 1) {
                if (!enemy->isStatusActive(0xF) &&
                    !enemy->isStatusActive(0x10)) {
                    if (enemy->isStatusActive(0x29)) {
                        cf::CBattleStateEntry* e = enemy->findStatusEntry(0x29);
                        if ((s32)move->mRolls[12] >= e->mValue) {
                            move->mFlags[0].flags |= 0x80010000;
                        }
                    } else {
                        move->mFlags[0].flags |= 0x80010000;
                    }
                }
            } else if (type == 2) {
                int canApply = 1;
                if (enemy->getStatusTable()) {
                    if (enemy->getStatusTable()->TestBit(0x76)) canApply = 0;
                }
                if (enemy->isStatusActive(0x28)) {
                    cf::CBattleStateEntry* e = enemy->findStatusEntry(0x28);
                    if ((s32)move->mRolls[12] < e->mValue) canApply = 0;
                }
                if (canApply) move->mFlags[0].flags |= 0x80020000;
            }
        }
    }

    emitBattleEvents(attacker, enemy, move);
}

void cf::CBattleManager::handleMoveType45(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorMove* move) {
    cf::CAttackParam* subObj = move->mArts;
    if (subObj == nullptr) return;
    
    if (obj->mKindFlags & cf::CfObject::KIND_PC) {
        if (obj->mDataIndex == 7) {
            if (move->mFlags[1].flags & 0x400) {
                int result = getFirstFreeSlot();
                if (result != -1) {
                    spawnPcEffect(subObj->mElem, -1);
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
void cf::CBattleManager::prepareBattleMove(cf::CfObjectActor* arg1, cf::CfObjectActor* arg2, cf::CActorMove* move) {
    if (arg2 == nullptr) return;

    cf::CActorStats* prm1 = arg1->getCurrentStats();
    cf::CActorStats* prm2 = arg2->getCurrentStats();
    cf::CAttackParam* sub = move->mArts;

    s32 hitVal = 0;
    s32 res = 0;
    if (sub->mFlags & 0x8) res = 2;
    if ((arg1->mKindFlags & cf::CfObject::KIND_ENE) && (sub->mFlags & 0x80000000)) res = 2;
    if (move->mFlags[1].flags & 0x1000) res = 2;

    if (res == 0) {
        // The target must be able to react at all.
        if (!hasStatus(arg2, 0x805) && !arg2->isStatusActive(0x9) &&
            !arg2->isStatusActive(0xb) && !arg2->isStatusActive(0xf) &&
            !hasStatus(arg2, 0x4) && !hasStatus(arg2, 0x19) && !hasStatus(arg2, 0x1a) &&
            !hasStatus(arg2, 0x1b) && !arg2->isStatusActive(0x32) &&
            !arg2->isStatusActive(0xf8) && !arg2->isStatusActive(0xeb) &&
            !arg2->isStatusActive(0xf0) && !arg2->isStatusActive(0xf1) &&
            !arg2->isStatusActive(0xf8) && !arg2->isStatusActive(0xf7) &&
            !arg2->isStatusActive(0x106) && arg2->mTarget[0] != nullptr &&
            arg2->mTarget[0]->getAnimModelId() != 0x31) {
            f32 chance = 0.0f;
            if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 ||
                (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_5) {
                // Evade chance.
                f32 lo = 0.0f;
                f32 hi = 95.0f;
                f32 mod = 1.0f;
                chance = lo;
                if (arg1->getStatusTable() != 0) {
                    s32 q;
                    if (arg1->getStatusTable()->GetSum(0x1D, &q)) {
                        mod -= (f32)q / 100.0f;
                    }
                    if (arg1->getStatusTable()->GetSum(0x7E, &q) &&
                        (move->mFlags[0].flags & 0x2000000)) {
                        chance = lo - (f32)q;
                    }
                }
                if ((arg1->mKindFlags & cf::CfObject::KIND_PC) && arg1->getTensionLevel() == 0) res = 1;
                if ((arg1->mKindFlags & cf::CfObject::KIND_PC) && arg1->getTensionLevel() == 1) chance += 50.0f * mod;
                if (arg2->isStatusActive(0x116)) res = 1;
                s32 lv = arg2->getLevel() - arg1->getLevel();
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
                chance -= (f32)prm2->evasion;
                if (arg1->mKindFlags & cf::CfObject::KIND_PC) chance += 0.25f * (f32)prm1->evasion;
                if ((int)cf::CfGameManager::getTimeOfDay() == 4) {
                    if ((arg1->mKindFlags & cf::CfObject::KIND_PC) && arg1->isStatusActive(0xa2)) {
                        chance -= (f32)arg1->findStatusEntry(0xa2)->mValue;
                    } else if ((arg2->mKindFlags & cf::CfObject::KIND_PC) && arg2->isStatusActive(0xa2)) {
                        chance += (f32)(arg2->findStatusEntry(0xa2)->mValue / 2);
                    }
                }
                if (arg2->isStatusActive(0xd1)) chance += 200.0f;
                if (arg2->isStatusActive(0xf5)) {
                    chance += 50.0f;
                    if (arg2->getHpRatio() < 0.15f) chance += 25.0f;
                } else if (arg1->isStatusActive(0xf5)) {
                    chance -= 50.0f;
                    if (arg2->getHpRatio() < 0.15f) chance -= 25.0f;
                }
                if (arg2->isStatusActive(0x114)) chance += 200.0f;
                chance -= (f32)(sub->mDex * sub->getArtsLevel());
                f32 rate = chance + (f32)(prm2->agi - prm1->agi);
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
                if ((int)arg2->getFamily() == 2 || (int)arg2->getFamily() == 0xa) {
                    if ((arg1->mActorFlags & 0x4000) && !(arg1->mActorFlags & 0x8000)) res = 3;
                }
                if ((arg1->mKindFlags & cf::CfObject::KIND_PC) && arg1->getTensionLevel() == 0) res = 3;
                if (arg2->isStatusActive(0x116)) res = 3;
                if ((arg1->mKindFlags & cf::CfObject::KIND_PC) && arg1->getTensionLevel() == 1) chance += 25.0f;
                if (arg1->getStatusTable() != 0) {
                    if (arg1->getStatusTable()->TestBit(0x82)) {
                        chance -= (f32)(sub->mDex * sub->getArtsLevel());
                    }
                    s32 q;
                    if (arg1->getStatusTable()->GetSum(0x7E, &q) &&
                        (move->mFlags[0].flags & 0x2000000)) {
                        chance -= (f32)q;
                    }
                }
                s32 lv = arg2->getLevel() - arg1->getLevel();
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
                if (arg1->mKindFlags & cf::CfObject::KIND_PC) chance -= (f32)(sub->mDex * sub->getArtsLevel());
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
    if (res == 1) move->mFlags[0].flags |= 0x80000004;
    if (res == 2) move->mFlags[0].flags |= 0x80000001;
    if (res == 3) move->mFlags[0].flags |= 0x80000008;

    if (move->mFlags[1].flags & 0x1000) return;

    if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 ||
        (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_5) {
        // A physical hit on a target that can still guard may be guarded completely,
        // depending on the target's family.
        if (!(sub->mFlags & 0x8) && (move->mFlags[0].flags & 1)) {
            s32 threshold = 100;
            if ((int)arg2->getFamily() == 1) {
                if (arg2->isStatusActive(0x9) || arg2->isStatusActive(0xf) ||
                    arg2->isStatusActive(0x10)) {
                    threshold = 0;
                }
                if (!arg1->isStatusActive(0xea) && !arg1->isStatusActive(0xcf) &&
                    !arg1->isStatusActive(0xd0) && !(arg1->mActorFlags & 0x4000) &&
                    (s32)move->mRolls[1] < threshold) {
                    move->mBaseDamage = 1.0f;
                    move->mFlags[0].flags |= 0x80000041;
                    goto guarded;
                }
            } else if ((int)arg2->getFamily() == 2) {
                if (arg2->isStatusActive(0x9) || arg2->isStatusActive(0xf) ||
                    arg2->isStatusActive(0x10)) {
                    threshold = 0;
                }
                if (!(arg1->mActorFlags & 0x8000) && !arg1->isStatusActive(0xd0) &&
                    (s32)move->mRolls[1] < threshold) {
                    move->mBaseDamage = 1.0f;
                    move->mFlags[0].flags |= 0x80000041;
                    goto guarded;
                }
            } else if ((int)arg2->getFamily() == 0xa) {
                if ((arg1->mActorFlags & 0x4000) && !(arg1->mActorFlags & 0x8000) && (s32)move->mRolls[1] < 100) {
                    move->mBaseDamage = 1.0f;
                    move->mFlags[0].flags |= 0x80000041;
                    goto guarded;
                }
            }
        }
    } else if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_2 ||
               (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_6) {
        if (arg2->isStatusActive(0xf7) && arg2->isSameSide(arg1) == 0 &&
            (move->mFlags[0].flags & 1)) {
            arg2->findStatusEntry(0xf7);
            u32 f78 = move->mFlags[1].flags;
            if ((f78 & 0x200) || ((f78 & 0x400) && !(f78 & 0x800))) {
                move->mFlags[0].flags |= 0x80000080;
            }
        }
    }

    if (!(move->mFlags[0].flags & 1)) return;

    // Critical hit.
    {
        s32 crit = 0;
        if (hasStatus(arg2, 0x805) || hasStatus(arg2, 0x4) || hasStatus(arg2, 0x19) ||
            hasStatus(arg2, 0x1a) || hasStatus(arg2, 0x1b) || arg2->isStatusActive(0x9) ||
            arg2->isStatusActive(0xb) || arg2->isStatusActive(0xf) ||
            arg2->isStatusActive(0xf0) || arg2->isStatusActive(0xf1) ||
            arg2->isStatusActive(0xf8)) {
            crit = 1;
        }
        if (crit == 0 && (int)sub->mAtkType != cf::CAttackParam::ARTS_ATK_TYPE_1) crit = 1;
        if (crit == 0 && arg2->isStatusActive(0xeb) && !(move->mFlags[1].flags & 0x800)) crit = 2;
        if (crit == 0 && arg2->isStatusActive(0x10c) && !(move->mFlags[1].flags & 0x800)) crit = 2;
        if (crit == 0 && (arg1->mKindFlags & cf::CfObject::KIND_ENE) && (sub->mFlags & 0x80000000)) crit = 1;
        if (sub->mFlags & 0x8) crit = 1;
        if (crit == 0) {
            s32 thr;
            if (arg2->mKindFlags & cf::CfObject::KIND_PC) {
                thr = prm2->guardRate;
                s32 d = arg2->getLevel() - arg1->getLevel();
                if (d < -2 || d > 2) thr += d * 5;
            } else {
                thr = hitVal + prm2->guardRate;
            }
            if (thr < 0) {
                thr = 0;
            } else if (thr > 0x5f) {
                thr = 0x5f;
            }
            if ((s32)move->mRolls[2] % 100 < thr) crit = 2;
        }
        if (crit == 2) move->mFlags[0].flags |= 0x80000002;
    }
    return;

guarded:
    // Guarded completely. Retail shares this block between the three families; a helper or a
    // flag for it compiles differently, so the gotos stay.
    move->mDamage = move->mBaseDamage * move->mDamageRate;
    if (arg2->isStatusActive(0x1)) move->mDamage = 0.0f;
    move->mFlags[1].flags |= 0x40000020;
    move->mSerial = mVision.unk26234;
    mVision.unk26234++;
}

void cf::CBattleManager::func_800DCB54(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    cf::CAttackParam* sub;
    s32 roll;

    if (target == 0) return;

    {
        u32 tag = move->mFlags[0].flags;
        f32 zero = 0.0f;
        f32 one = 1.0f;
        move->mDamageRate = one;
        move->mBaseDamage = one;
        move->mDamage = zero;
        move->mAddedDamage = zero;
        move->unk64 = zero;
        if (!(tag & 0x1)) return;
    }

    sub = move->mArts;
    cf::CActorStats* atkParam =
        attacker->getCurrentStats();
    cf::CActorStats* tgtParam =
        target->getCurrentStats();
    {
        cf::CActorStats* res20C = target->getTableStats();

        // Physical arts and arts of type 5.
        if ((s32)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 ||
            (s32)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_5) {
        // Physical attack against physical defence.
            f32 baseRate;
            f32 rateGap;
            baseRate = (f32)res20C->elemPhx / 100.0f;
            rateGap = (f32)tgtParam->elemPhx / 100.0f;
            rateGap -= baseRate;
            s32 atkValue = atkParam->atkPhy;
            s32 tgtValue = tgtParam->armPhy;
            {
                u32 tag = move->mFlags[0].flags;
                if (tag & 0x2000000) {
                    u16 hf = *target->getElemTolDir();
                    if (!(hf & 0x2)) baseRate = 0.0f;
                } else if (tag & 0x4000000) {
                    u16 hf = *target->getElemTolDir();
                    if (!(hf & 0x4)) baseRate = 0.0f;
                } else if (tag & 0x1000000) {
                    u16 hf = *target->getElemTolDir();
                    if (!(hf & 0x1)) baseRate = 0.0f;
                }
            }
            rateGap += baseRate;

            // The art uses the average of strength and agility.
            if (sub->mFlags & 0x80) {
                atkValue = (atkValue + atkParam->agi) / 2;
            }

            if (rateGap < -1.0f) rateGap = -1.0f;
            else if (rateGap > 0.9f) rateGap = 0.9f;

            if (target->isStatusActive(0x13)) {
                tgtValue = 0;
                rateGap = (f32)tgtValue;
            }
            if (attacker->isKind(cf::CfObject::KIND_ENE) &&
                (move->mFlags[1].flags & 0x800)) {
                tgtValue = 0;
                rateGap = (f32)tgtValue;
            }

            // Marks a partly resisted hit, the second flag from half upwards.
            if (0.0f < rateGap && rateGap < 0.5f) {
                move->mFlags[0].flags |= 0x80100000;
            } else if (0.5f <= rateGap && rateGap < 1.0f) {
                move->mFlags[0].flags |= 0x80200000;
            }

            if (move->mFlags[1].flags & 0x200) {
                s32 rangeValue = sub->getRate(0);
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    atkValue += atkParam->dmgLow;
                    atkValue += (s32)move->mRolls[4] % (s32)(atkParam->dmgHi - atkParam->dmgLow + 1.0f);
                } else {
                    f32 rate = (s32)move->mRolls[4] % 21 + 90;
                    rangeValue *= rate / 100.0f;
                }
                s32 diff = atkValue - tgtValue;
                move->mBaseDamage = (f32)diff * (f32)rangeValue / 100.0f;

                if (attacker->isStatusActive(0xC8)) {
                    attacker->findStatusEntry(0xC8);
                    move->mBaseDamage *= 0.5f;
                }
                if (move->mBaseDamage < 1.0f)
                    move->mBaseDamage = 1.0f;
                move->mBaseDamage = move->mBaseDamage - move->mBaseDamage * rateGap;
            } else if (move->mFlags[1].flags & 0xC00) {
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    atkValue += atkParam->dmgLow;
                    atkValue += (s32)move->mRolls[4] % (s32)(atkParam->dmgHi - atkParam->dmgLow + 1.0f);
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
                if (attacker->isStatusActive(0x93)) {
                    move->mDamageRate += 0.5f;
                }
                if (attacker->isStatusActive(0xC0)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(0xC0);
                    move->mDamageRate +=
                        (f32)entry->mValue / 10.0f - 1.0f;
                }
            }

            {
                cf::CActorMove* p = target->getSelectedMove();
                if (p->mFlags[1].flags & 0x400) {
                    if ((target->hasActorStatus(0x806) != 0 || (target->trailer.entry.flags & 0x20)) &&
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
            if (move->mFlags[0].flags & 0x4000) {
                move->mDamageRate += getStatusCountRate(attacker);
            }

            if (!target->isStatusActive(0x13)) {
                if (resistCheck(tgtParam, 2, sub->mElem, 200)) {
                    move->mFlags[0].flags |= 0x80000800;
                    move->mBaseDamage *= -1.0f;
                } else if (resistCheck(tgtParam, 0, sub->mElem, 100)) {
                    move->mBaseDamage *= 0.5f;
                } else if (weakCheck(tgtParam, sub->mElem)) {
                    move->mDamageRate += 0.25f;
                }
            }
            // Bonus on certain targets when the two stand at different heights.
            if (target->mActorFlags & 0x20000) {
                f32 ty = target->getPosVector()->y;
                f32 d = __fabs(attacker->getPosVector()->y - ty);
                if (d >= 10.0f) move->mDamageRate += 2.0f;
            }

            // Status 0xCE reaction.
            if (target->isStatusActive(0xCE)) {
                if (move->mFlags[1].flags & 0x800) {
                    cf::CBattleStateEntry* entry = target->findTopStatusEntry(0xCE);
                    if (entry->mValue >= sub->getArtsLevel()) {
                        move->mBaseDamage = 1.0f;
                        move->mFlags[0].flags |= 0x80002000;
                    }
                }
            }

            if (move->mFlags[0].flags & 0x2) {
                f32 rate = 0.5f;
                rate -= tgtParam->field_54;
                move->mBaseDamage *= rate;
            } else {
                // Critical hits.
                s32 critRate = atkParam->critRate;
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    critRate += sCritRateByStatusCount[attacker->getTensionLevel()];
                }
                bool critBoost = false;
                if ((sub->mFlags & 0x4) &&
                    (target->mActorFlags & 0x100)) {
                    critBoost = true;
                    critRate += 0x19;
                }
                if (sub->testFlag(0x10)) {
                    critRate += attacker->getTp() / 2;
                }
                if (sub->mFlags & 0x2) {
                    critRate = 100;
                }
                {
                    cf::CActorParamStatusTable* st = attacker->getStatusTable();
                    if (st != 0) {
                        st = attacker->getStatusTable();
                        if (st->TestBit(0x59) && (move->mFlags[1].flags & 0x2000000)) {
                            critRate = 100;
                        }
                        st = attacker->getStatusTable();
                        if (st->TestBit(0x5A) && (move->mFlags[1].flags & 0x1000000)) {
                            critRate = 100;
                        }
                    }
                }
                if (target->isStatusActive(0xC2)) {
                    cf::CBattleStateEntry* entry = target->findStatusEntry(0xC2);
                    critRate -= entry->mValue;
                }
                if ((s32)move->mRolls[5] % 100 < critRate) {
                    f32 critBonus = 0.25f;
                    if (target->isStatusActive(0xF) ||
                        target->isStatusActive(0x10)) {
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
                    move->mFlags[0].flags |= 0x80000100;
                }
            }
        } else {
            // Ether attack against ether defence, with the same steps.
            f32 baseRate;
            f32 rateGap;
            baseRate = (f32)res20C->elemEth / 100.0f;
            rateGap = (f32)tgtParam->elemEth / 100.0f;
            rateGap -= baseRate;
            s32 atkValue = atkParam->atkEth;
            s32 tgtValue = tgtParam->armEth;

            {
                u32 tag = move->mFlags[0].flags;
                if (tag & 0x2000000) {
                    u16 hf = *target->getElemTolDir();
                    if (!(hf & 0x2)) baseRate = 0.0f;
                } else if (tag & 0x4000000) {
                    u16 hf = *target->getElemTolDir();
                    if (!(hf & 0x4)) baseRate = 0.0f;
                } else if (tag & 0x1000000) {
                    u16 hf = *target->getElemTolDir();
                    if (!(hf & 0x1)) baseRate = 0.0f;
                }
            }
            rateGap += baseRate;

            if (rateGap < -1.0f) rateGap = -1.0f;
            else if (rateGap > 0.9f) rateGap = 0.9f;

            if (target->isStatusActive(0x13)) {
                tgtValue = 0;
                rateGap = (f32)tgtValue;
            }
            if (attacker->isKind(cf::CfObject::KIND_ENE) &&
                (move->mFlags[1].flags & 0x800)) {
                tgtValue = 0;
                rateGap = (f32)tgtValue;
            }

            // Marks a partly resisted hit, the second flag from half upwards.
            if (0.0f < rateGap && rateGap < 0.5f) {
                move->mFlags[0].flags |= 0x80400000;
            } else if (0.5f <= rateGap && rateGap < 1.0f) {
                move->mFlags[0].flags |= 0x80800000;
            }

            if (move->mFlags[1].flags & 0x200) {
                s32 rangeValue = sub->getRate(0);
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    atkValue += atkParam->dmgLow;
                    atkValue += (s32)move->mRolls[4] % (s32)(atkParam->dmgHi - atkParam->dmgLow + 1.0f);
                } else {
                    // The roll varies the damage by 10 percent.
                    f32 rate = (s32)move->mRolls[4] % 21 + 90;
                    rangeValue *= rate / 100.0f;
                }
                s32 diff = atkValue - tgtValue;
                move->mBaseDamage = (f32)diff * (f32)rangeValue / 100.0f;

                if (attacker->isStatusActive(0xC8)) {
                    attacker->findStatusEntry(0xC8);
                    move->mBaseDamage *= 0.5f;
                }
                if (move->mBaseDamage < 1.0f) move->mBaseDamage = 1.0f;
                move->mBaseDamage = move->mBaseDamage - move->mBaseDamage * rateGap;
            } else if (move->mFlags[1].flags & 0xC00) {
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    atkValue += atkParam->dmgLow;
                    atkValue += (s32)move->mRolls[4] % (s32)(atkParam->dmgHi - atkParam->dmgLow + 1.0f);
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
                    f32 f26b = 1.0f;
                    s32 etype = target->getFamily();
                    if (etype == 1) {
                        if (attacker->mDataIndex != 1 && attacker->mDataIndex != 8 &&
                            !attacker->isStatusActive(0xCF) &&
                            !attacker->isStatusActive(0xD0) &&
                            !(attacker->mActorFlags & 0x4000)) {
                            f26b = 0.5f;
                        }
                    } else {
                        s32 etype2 = target->getFamily();
                        if (etype2 == 2) {
                            if (attacker->mDataIndex != 8 &&
                                !attacker->isStatusActive(0xD0) &&
                                !(attacker->mActorFlags & 0x8000)) {
                                f26b = 0.5f;
                            }
                        }
                    }
                    move->mBaseDamage *= f26b;
                }

                if ((move->mFlags[1].flags & 0x800) &&
                    attacker->isStatusActive(0x10A)) {
                    move->mDamageRate += 1.0f;
                }

                if (move->mBaseDamage < 1.0f) move->mBaseDamage = 1.0f;
                move->mBaseDamage = move->mBaseDamage - move->mBaseDamage * rateGap;

                if (attacker->isStatusActive(0xC0)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(0xC0);
                    move->mDamageRate +=
                        (f32)entry->mValue / 10.0f - 1.0f;
                }
                // Statuses of the attacker that raise ether damage.
                {
                    cf::CActorParamStatusTable* st = attacker->getStatusTable();
                    if (st != 0) {
                        s32 sv;
                        st = attacker->getStatusTable();
                        if (st->GetSum(0x4E, &sv)) {
                            move->mDamageRate += (f32)sv / 100.0f;
                        }
                        if ((int)sub->mElem == 6) {
                            st = attacker->getStatusTable();
                            if (st->GetSum(0x55, &sv)) {
                                move->mDamageRate += (f32)sv / 100.0f;
                            }
                        }
                        if ((int)sub->mElem == 8) {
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
                if (p->mFlags[1].flags & 0x400) {
                    if ((target->hasActorStatus(0x806) != 0 || (target->trailer.entry.flags & 0x20)) &&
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
            if (move->mFlags[0].flags & 0x4000) {
                move->mDamageRate += getStatusCountRate(attacker);
            }

            if (!target->isStatusActive(0x13)) {
                if (resistCheck(tgtParam, 2, sub->mElem, 200)) {
                    move->mFlags[0].flags |= 0x80000800;
                    move->mBaseDamage *= -1.0f;
                } else if (resistCheck(tgtParam, 0, sub->mElem, 100)) {
                    move->mBaseDamage *= 0.5f;
                } else if (weakCheck(tgtParam, sub->mElem)) {
                    move->mDamageRate += 0.25f;
                }
            }
            // Only for ether arts: the attacker's status 0x4E raises element 6.
            if ((int)sub->mElem == 6) {
                if (attacker->isStatusActive(0x4E)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(0x4E);
                    move->mDamageRate += 0.01f * (f32)entry->mValue;
                }
            }
            // Bonus by the difference in position.
            if (target->mActorFlags & 0x20000) {
                f32 ty = target->getPosVector()->y;
                f32 d = __fabs(attacker->getPosVector()->y - ty);
                if (d >= 10.0f) move->mDamageRate += 2.0f;
            }

            if (target->isStatusActive(0xCE)) {
                if (move->mFlags[1].flags & 0x800) {
                    cf::CBattleStateEntry* entry = target->findTopStatusEntry(0xCE);
                    if (entry->mValue >= sub->getArtsLevel()) {
                        move->mBaseDamage = 1.0f;
                        move->mFlags[0].flags |= 0x80002000;
                    }
                }
            }

            // A blocked hit cannot be critical.
            if (!move->testFlag(cf::CActorMove::FLAG_BIT_3)) {
                // Critical hits.
                s32 critRate = atkParam->unk3A;
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    critRate += sCritRateByStatusCount[attacker->getTensionLevel()];
                }
                bool critBoost = false;
                if ((sub->mFlags & 0x4) &&
                    (target->mActorFlags & 0x100)) {
                    critBoost = true;
                    critRate += 0x19;
                }
                if (sub->testFlag(0x10)) {
                    critRate += attacker->getTp() / 2;
                }
                if (sub->mFlags & 0x2) {
                    critRate = 100;
                }
                if (target->isStatusActive(0xC2)) {
                    cf::CBattleStateEntry* entry = target->findStatusEntry(0xC2);
                    critRate -= entry->mValue;
                }
                // Status 0x10 on the target always makes the hit critical.
                s32 rem = (s32)move->mRolls[5] % 100;
                if (rem < critRate || target->isStatusActive(0x10)) {
                    f32 critBonus = 0.25f;
                    if (target->isStatusActive(0xF) ||
                        target->isStatusActive(0x10)) {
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
                    move->mFlags[0].flags |= 0x80000100;
                }
            }

        }
    }

    // Statuses that raise the damage on a dazed (0xF) or toppled (0x10) target.
    if (target->isStatusActive(0xF)) {
        if (attacker->isStatusActive(0x83)) {
            cf::CBattleStateEntry* entry = attacker->findStatusEntry(0x83);
            move->mDamageRate +=
                (f32)entry->mValue / 100.0f;
        }
    }
    if (target->isStatusActive(0x10)) {
        if (attacker->isStatusActive(0x84)) {
            cf::CBattleStateEntry* entry = attacker->findStatusEntry(0x84);
            move->mDamageRate +=
                (f32)entry->mValue / 100.0f;
        }
    }

    // Attacks with this flag gain from the attacker's own bonuses, above all on targets
    // that are not in battle yet.
    if (move->mFlags[0].flags & 0x2000000) {
        if (attacker->hasActorStatus(0x08000000) != 0) {
            if (!isBattleActor(target)) {
                move->mDamageRate += 1.0;
                move->mFlags[1].flags |= 0x40000002;
            }
        }
        if (attacker->isStatusActive(0xB2)) {
            cf::CBattleStateEntry* entry = attacker->findStatusEntry(0xB2);
            move->mDamageRate +=
                (f32)entry->mValue / 100.0f;
        }
    }

    // The attacker's skill values.
    if (attacker->hasActorStatus(0x08000000) != 0) {
        if (attacker->isStatusActive(0xB1)) {
            cf::CBattleStateEntry* entry = attacker->findStatusEntry(0xB1);
            move->mDamageRate +=
                (f32)entry->mValue / 100.0f;
        }
        {
            cf::CActorParamStatusTable* st = attacker->getStatusTable();
            if (st != 0) {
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
        if (st != 0) {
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
        (attacker->mDataIndex) == 5 &&
        (move->mFlags[1].flags & 0x400)) {
        f32 artsGauge = attacker->getTp();
        move->mDamageRate += artsGauge / 150.0f;
    }
    if (target->isStatusActive(0x9)) {
        move->mDamageRate += 0.5f;
        if (attacker->getStatusTable() != nullptr) {
            s32 sv;
            if (attacker->getStatusTable()->GetSum(0x58, &sv)) {
                move->mDamageRate += (f32)sv / 100.0f;
            }
        }
        move->mFlags[0].flags |= 0x80000100;
    }

    // This art gains with the attacker's active entries.
    if ((s32)sub->mStType == 0x108) {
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
        if (st != 0) {
            s32 sv;
            if (move->mFlags[1].flags & 0x400) {
                st = target->getStatusTable();
                if (st->GetSum(0x4E, &sv) && (int)sub->mElem == 6) {
                    move->mDamageRate += (f32)sv / 100.0f;
                }
                st = target->getStatusTable();
                if (st->GetSum(0x4E, &sv) && (int)sub->mElem == 8) {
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
    if (target->isStatusActive(0x1)) {
        move->mDamage = 0.0f;
    } else if (!(move->mFlags[0].flags & 0x8000) && move->mDamage < 1.0f) {
        move->mDamage = 1.0f;
    }

    // The hit points the target will have left.
    if (!(move->mFlags[0].flags & 0x80)) {
        if (!(move->mFlags[0].flags & 0x8000) || roundedMoveDamage(move) > 0) {
            move->mTargetHp -= (f32)roundedMoveDamage(move);
        }
    }

    // Statuses that keep a defeated target alive.
    if (!(move->mFlags[1].flags & 0x1000) &&
        target->isDead() == 0 &&
        move->mDamage > 0.0f) {
        // A chance to survive with 1 hit point.
        if (target->isStatusActive(0x92)) {
            s32 extra = 0;
            if (target->isStatusActive(0xA1)) {
                cf::CBattleStateEntry* e = target->findStatusEntry(0xA1);
                extra = e->mValue;
            }
            cf::CBattleStateEntry* entry = target->findStatusEntry(0x92);
            if (entry != 0 && move->mTargetHp <= 0.0f) {
                s32 procRate = entry->mValue;
                if (entry->mSource == 0x2000) procRate += extra;
                if ((s32)move->mRolls[9] % 100 < procRate) {
                    move->mFlags[0].flags |= 0xA0000000;
                    move->mTargetHp = 1.0f;
                }
            }
        }
        if (!(move->mFlags[1].flags & 0x2000) &&
            target->isStatusActive(0xFC)) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(0xFC);
            if (entry != 0 && move->mTargetHp <= 0.0f) {
                move->mFlags[1].flags |= 0x40002000;
                f32 dmgScale = target->getMaxHp();
                move->mTargetHp = 0.01f * ((f32)entry->mValue * dmgScale);
            }
        }
        if (!(move->mFlags[1].flags & 0x2000) &&
            target->isStatusActive(0x100)) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(0x100);
            if (entry != 0 && move->mTargetHp <= 0.0f) {
                move->mFlags[1].flags |= 0x40002000;
                f32 dmgScale = target->getMaxHp();
                move->mTargetHp = 0.01f * ((f32)entry->mValue * dmgScale);
            }
        }
    }

    // Statuses that give the target hit points back when it is hit.
    if (!(move->mFlags[1].flags & 0x1000) &&
        target->isDead() == 0) {
        if (!(move->mFlags[1].flags & 0x4000) &&
            target->isStatusActive(0x36)) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(0x36);
            if (entry != 0 && move->mTargetHp > 0.0f) {
                s32 v = entry->mValue;
                v *= calcBattleDamage(0, target, 0);
                move->mTargetHp += (f32)v;
                if (entry->mValue2 > 0) {
                    if (move->mHitsLeft == 0) {
                        move->mHitsLeft = entry->mValue2;
                    }
                    move->mHitsLeft -= 1;
                    if (move->mHitsLeft <= 0) {
                        move->mHitsLeft = 0;
                        move->mFlags[1].flags |= 0x40004000;
                    }
                }
            }
        }
        if (target->isStatusActive(0x37)) {
            s32 extra = 0;
            if (target->isStatusActive(0xA1)) {
                cf::CBattleStateEntry* e = target->findStatusEntry(0xA1);
                extra = e->mValue;
            }
            cf::CBattleStateEntry* entry = target->findStatusEntry(0x37);
            if (entry != 0 && move->mTargetHp > 0.0f) {
                s32 procRate = entry->mRate;
                if (entry->mSource == 0x2000) procRate += extra;
                if ((s32)move->mRolls[9] % 100 < procRate) {
                    s32 v = entry->mValue;
                    v *= calcBattleDamage(0, target, 0);
                    move->mTargetHp += (f32)v;
                }
            }
        }
        if (!(move->mFlags[1].flags & 0x4000) &&
            target->isStatusActive(0x11E)) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(0x11E);
            if (entry != 0 && move->mTargetHp > 0.0f) {
                f32 dmgScale = target->getMaxHp();
                s32 v = (s32)((f32)entry->mValue2 * dmgScale / 100.0f);
                v *= calcBattleDamage(0, target, 0);
                move->mTargetHp += (f32)v;
                if (entry->mValue > 0) {
                    if (move->mHitsLeft == 0) {
                        move->mHitsLeft = entry->mValue;
                    }
                    move->mHitsLeft -= 1;
                    if (move->mHitsLeft <= 0) {
                        move->mHitsLeft = 0;
                        move->mFlags[1].flags |= 0x40004000;
                    }
                }
            }
        }
    }

    // The target is defeated.
    if (move->mTargetHp <= 0.0f) {
        move->mFlags[1].flags |= 0x40001000;
    }

    // Status 0x106: the attacker loses a multiple of the damage it deals.
    if (target->isStatusActive(0x106)) {
        target->findStatusEntry(0x106);
        if (!(move->mFlags[1].flags & 0x800)) {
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

    if (target->isStatusActive(0x10)) {
        if (!(target->mActorFlags & 0x40000)) return;
        if (target->hasActorStatus(0x17) == 0) return;
    }
    if (target->isStatusActive(0x117)) return;
    if (move->mFlags[0].flags & 0x80) return;

    // Spikes: statuses 0x40 to 0x67 of the target hurt an attacker who is near enough.
    for (int id = 0x40; id < 0x68; id++) {
        cf::CBattleStateEntry* entry = target->getEntryByIndex(id);
        int skillId = 0;
        switch (entry->mId) {
        case 0x6E: case 0x78:
            skillId = classifyBattleCommand(0x6E);
            break;
        case 0x6F: case 0x79:
            skillId = classifyBattleCommand(0x6F);
            break;
        case 0x70: case 0x7A:
            skillId = classifyBattleCommand(0x70);
            break;
        case 0x71: case 0x7B:
            skillId = classifyBattleCommand(0x71);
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
            if (target->findStatusEntry(0x6F) != 0 ||
                target->findStatusEntry(0x79) != 0) {
                if (target->getStatusTable()->GetSum(0x5B, &sv)) {
                    val = (s32)((f32)val *
                                (1.0f + (f32)sv / 100.0f));
                }
            }
        }
        // Reductions of the spike damage.
        if (attacker->isStatusActive(0x8D)) {
            cf::CBattleStateEntry* e = attacker->findStatusEntry(0x8D);
            rateMul -= 0.01f * (f32)e->mValue;
        }
        if (attacker->getStatusTable() != nullptr) {
            if (attacker->getStatusTable()->GetSum(0x57, &sv)) {
                rateMul -= 0.01f * (f32)sv;
            }
        }
        val *= rateMul;
        if (val < 1) val = 0;
        if (attacker->isStatusActive(0x1)) val = 0;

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

    if (!move->testFlag(cf::CActorMove::FLAG_BIT_3) && target->isStatusActive(0xF7) &&
        target->isSameSide(attacker) == 0) {
        target->findStatusEntry(0xF7);
        if ((move->mFlags[1].flags & 0x200) ||
            ((move->mFlags[1].flags & 0x400) && !(move->mFlags[1].flags & 0x800))) {
            target = attacker;
            move->mFlags[0].flags |= 0x80000080;
        }
    }

    move->mAddedDamage = 0.0f;
    cf::CAttackParam* subObj = move->mArts;
    move->unk64 = 0.0f;
    attacker->getCurrentStats();
    target->getCurrentStats();

    if (!move->testFlag(cf::CActorMove::FLAG_BIT_3) || (subObj->mFlags & 0x800)) {
        s32 hit = 0;
        if (!(subObj->mFlags & 0x2000) || artsOwnerSlot(subObj) == attacker->getMoveIndex() + 1) {
            u8 kind = subObj->mSpCond;
            switch (kind) {
            case cf::CAttackParam::ARTS_COND_TARGET_ACTOR_TYPE_PARTY:
                if (attacker->mActorFlags & 0x8000) {
                    if ((int)target->getFamily() == 1 || (int)target->getFamily() == 2) hit = 1;
                } else {
                    if ((int)target->getFamily() == 1) hit = 1;
                }
                break;
            case cf::CAttackParam::ARTS_COND_TARGET_ACTOR_TYPE_MECHON:
                if ((int)target->getFamily() == 3) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_MOVE_FLAG_01:
                if (move->mFlags[0].flags & 0x01000000) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_MOVE_FLAG_04:
                if (move->mFlags[0].flags & 0x04000000) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_MOVE_FLAG_02:
                if (move->mFlags[0].flags & 0x02000000) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_ATTACKER_STATUS_C1:
                if (attacker->isStatusActive(0xC1)) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_TARGET_DOWN:
                if (target->isStatusActive(0x10)) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_TARGET_FAINT:
                if (target->isStatusActive(0x0F)) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_SELF_TARGET:
            {
                u32 selfId = attacker->mObjectId;
                u32 id = target->CObjectParam_getTargetId();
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
                u16 weather = CfWeather_get();
                if (weather == kind - (cf::CAttackParam::ARTS_COND_WEATHER_1 - 1)) hit = 1;
                break;
            }
            case cf::CAttackParam::ARTS_COND_MOVE_FLAG_04_PARTY:
                if (move->mFlags[0].flags & 0x04000000) {
                    if ((int)target->getFamily() == 1 || (int)target->getFamily() == 2) hit = 1;
                }
                break;
            case cf::CAttackParam::ARTS_COND_HIT_RATE_LOW:
                if (target->getHpRatio() < 0.15f) hit = 1;
                break;
            }

            if ((subObj->mFlags & 0x800) && findFreeBattleSlot(move) == 0) hit = 0;
            if (!(move->mFlags[0].flags & 0x10000000)) {
                move->mDamage = move->mBaseDamage * move->mDamageRate;
            }

            if (hit) {
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                switch (subObj->mSpProc) {
                case cf::CAttackParam::ARTS_PROC_POWER_MOD:
                    if (move->mFlags[1].flags & 0x10) break;
                    move->mDamageRate += (f32)(subObj->mSpVal1 - 1);
                    move->mDamage = move->mBaseDamage * move->mDamageRate;
                    if (attacker->getStatusTable() != 0 &&
                        attacker->getStatusTable()->TestBit(0x9C) &&
                        (int)subObj->mSpCond == cf::CAttackParam::ARTS_COND_MOVE_FLAG_02) {
                        move->mDamageRate += 1.0f;
                    }
                    break;
                case cf::CAttackParam::ARTS_PROC_DOWN:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceKey = (u32)subObj;
                    ev.mId = 0x10;
                    ev.mValue = 0;
                    ev.mTimeLeft = (f32)subObj->mSpVal1;
                    ev.mInterval = 0.0f;
                    if (subObj->mFlags & 0x800) {
                        emitBattleMoveEvents(attacker, attacker, &ev, move);
                    } else {
                        emitBattleMoveEvents(attacker, target, &ev, move);
                    }
                    break;
                case cf::CAttackParam::ARTS_PROC_DOWN_OTHERS: {
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceKey = (u32)subObj;
                    ev.mId = 0x10;
                    ev.mValue = 3;
                    ev.mTimeLeft = 3.0f;
                    ev.mInterval = 0.0f;
                    CfEnumListHolder holder;
                    holder.get()->startEnumObjects(0x80000000, 0);
                    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                        cf::CfObjectActor* o = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                        if (o != target) {
                            emitBattleMoveEvents(attacker, o, &ev, move);
                        }
                    }
                    break;
                }
                case cf::CAttackParam::ARTS_PROC_DOWN_FIXED:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceKey = (u32)subObj;
                    ev.mId = 0x10;
                    ev.mValue = 3;
                    ev.mTimeLeft = 3.0f;
                    ev.mInterval = 0.0f;
                    emitBattleMoveEvents(attacker, target, &ev, move);
                    break;
                case cf::CAttackParam::ARTS_PROC_FAINT:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceKey = (u32)subObj;
                    ev.mId = 0x0F;
                    ev.mValue = 0;
                    ev.mTimeLeft = (f32)subObj->mSpVal1;
                    ev.mInterval = 0.0f;
                    if (subObj->mFlags & 0x800) {
                        emitBattleMoveEvents(attacker, attacker, &ev, move);
                    } else {
                        emitBattleMoveEvents(attacker, target, &ev, move);
                    }
                    break;
                case cf::CAttackParam::ARTS_PROC_EVENT_DC:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceKey = (u32)subObj;
                    ev.mId = 0xDC;
                    ev.mValue = subObj->mSpVal1;
                    if (subObj->mFlags & 0x800) {
                        emitBattleMoveEvents(attacker, attacker, &ev, move);
                    } else {
                        emitBattleMoveEvents(attacker, target, &ev, move);
                    }
                    break;
                case cf::CAttackParam::ARTS_PROC_EVENT_DEFAULT:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceKey = (u32)subObj;
                    ev.mId = (s32)subObj->mSpVal1;
                    ev.mValue = subObj->mSpVal2;
                    ev.mTimeLeft = subObj->getStatusTime();
                    ev.mInterval = subObj->mStInterval;
                    if (subObj->mFlags & 0x800) {
                        emitBattleMoveEvents(attacker, attacker, &ev, move);
                    } else {
                        emitBattleMoveEvents(attacker, target, &ev, move);
                    }
                    break;
                }
            }
        }
    }

    if (!(move->mFlags[0].flags & 0x10000000)) {
        move->mDamage = move->mBaseDamage * move->mDamageRate;
    }

    // The art's second event.
    if (!move->testFlag(cf::CActorMove::FLAG_BIT_3) || (subObj->mFlags & 0x400)) {
        if (!(subObj->mFlags & 0x2000) || artsOwnerSlot(subObj) == attacker->getMoveIndex() + 1) {
            if (subObj->mStType != 0) {
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                ev.mGiverId = attacker->mObjectId;
                ev.mSourceKey = (u32)subObj;
                ev.mId = subObj->mStType;
                ev.mValue = subObj->getStatusValue();
                ev.mValue2 = subObj->mStVal2;
                ev.mTimeLeft = subObj->getStatusTime();
                ev.mInterval = subObj->mStInterval;
                if (subObj->mFlags & 0x400) {
                    emitBattleMoveEvents(attacker, attacker, &ev, move);
                } else {
                    emitBattleMoveEvents(attacker, target, &ev, move);
                }
            }
        }
    }

    // Status 0x33 is a barrier: it absorbs damage up to its value.
    if (move->getRoundedDamage() > 0) {
        if (!(move->mFlags[0].flags & 0x10000000) && target->isStatusActive(0xF7) &&
            target->isSameSide(attacker) == 0 &&
            ((move->mFlags[1].flags & 0x200) ||
             ((move->mFlags[1].flags & 0x400) && !(move->mFlags[1].flags & 0x800)))) {
            move->mFlags[0].flags |= 0x80000080;
        }
        u32 active = move->mFlags[0].flags & 0x8000;
        if ((active && (move->mFlags[1].flags & 0x8000)) ||
            (!active && !(move->mFlags[1].flags & 0x8000)) || active) {
            if (target->isStatusActive(0x33)) {
                cf::CBattleStateEntry* entry = target->findStatusEntry(0x33);
                if (entry != nullptr) {
                    if (move->mFlags[1].flags & 0x04000000) {
                        s16 cap = entry->mValue2;
                        if (cap > 0 && move->mAbsorbLeft != -1) {
                            if (move->mAbsorbLeft == 0) {
                                move->mAbsorbLeft = cap;
                            }
                            move->unk64 = move->getRoundedDamage();
                            move->mDamage -= move->mAbsorbLeft;
                            move->mFlags[0].flags |= 0x80008000;
                            if (move->getRoundedDamage() > 0) {
                                move->mFlags[1].flags |= 0x40008000;
                                move->mAbsorbLeft = -1;
                            } else {
                                move->mAbsorbLeft = -move->mDamage;
                            }
                        }
                    } else if (entry->mValue2 > 0) {
                        move->unk64 = move->getRoundedDamage();
                        move->mDamage -= entry->mValue2;
                        move->mFlags[0].flags |= 0x80008000;
                    }
                }
            }
        }
    }

    // Physical and ether damage: hit points and the statuses that react to damage.
    if ((int)subObj->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3 && move->getRoundedDamage() > 0) {
        if (!(move->mFlags[1].flags & 0x10)) {
            move->mTargetHp -= move->getRoundedDamage();
        }
        if (!(move->mFlags[1].flags & 0x1000) && target->isDead() == 0) {
            if (target->isStatusActive(0x92)) {
                s32 extra = 0;
                if (target->isStatusActive(0xA1)) {
                    extra = target->findStatusEntry(0xA1)->mValue;
                }
                cf::CBattleStateEntry* entry = target->findStatusEntry(0x92);
                if (entry != nullptr && move->mTargetHp <= 0.0f) {
                    s32 procRate = entry->mValue;
                    if (entry->mSource == 0x2000) procRate += extra;
                    if ((s32)move->mRolls[9] % 100 < procRate) {
                        move->mFlags[0].flags |= 0xA0000000;
                        move->mTargetHp = 1.0f;
                    }
                }
            }
            if (!(move->mFlags[1].flags & 0x2000) && target->isStatusActive(0xFC)) {
                cf::CBattleStateEntry* entry = target->findStatusEntry(0xFC);
                if (entry != nullptr && move->mTargetHp <= 0.0f) {
                    move->mFlags[1].flags |= 0x40002000;
                    move->mTargetHp = 0.01f * ((f32)entry->mValue * target->getMaxHp());
                }
            }
            if (!(move->mFlags[1].flags & 0x2000) && target->isStatusActive(0x100)) {
                cf::CBattleStateEntry* entry = target->findStatusEntry(0x100);
                if (entry != nullptr && move->mTargetHp <= 0.0f) {
                    move->mFlags[1].flags |= 0x40002000;
                    move->mTargetHp = 0.01f * ((f32)entry->mValue * target->getMaxHp());
                }
            }
            if (!(move->mFlags[1].flags & 0x4000) && target->isStatusActive(0x36)) {
                cf::CBattleStateEntry* entry = target->findStatusEntry(0x36);
                if (entry != nullptr && move->mTargetHp > 0.0f) {
                    s32 v = entry->mValue;
                    v *= calcBattleDamage(0, target, 0);
                    move->mTargetHp += (f32)v;
                    if (entry->mValue2 > 0) {
                        if (move->mHitsLeft == 0) {
                            move->mHitsLeft = entry->mValue2;
                        }
                        if (--move->mHitsLeft <= 0) {
                            move->mHitsLeft = 0;
                            move->mFlags[1].flags |= 0x40004000;
                        }
                    }
                }
            }
            if (target->isStatusActive(0x37)) {
                s32 extra = 0;
                if (target->isStatusActive(0xA1)) {
                    extra = target->findStatusEntry(0xA1)->mValue;
                }
                cf::CBattleStateEntry* entry = target->findStatusEntry(0x37);
                if (entry != nullptr && move->mTargetHp > 0.0f) {
                    s32 procRate = entry->mRate;
                    if (entry->mSource == 0x2000) procRate += extra;
                    if ((s32)move->mRolls[9] % 100 < procRate) {
                        s32 v = entry->mValue;
                        v *= calcBattleDamage(0, target, 0);
                        move->mTargetHp += (f32)v;
                    }
                }
            }
            if (!(move->mFlags[1].flags & 0x4000) && target->isStatusActive(0x11E)) {
                cf::CBattleStateEntry* entry = target->findStatusEntry(0x11E);
                if (entry != nullptr && move->mTargetHp > 0.0f) {
                    s32 v = (s32)((f32)entry->mValue2 * target->getMaxHp() / 100.0f);
                    v *= calcBattleDamage(0, target, 0);
                    move->mTargetHp += (f32)v;
                    if (entry->mValue > 0) {
                        if (move->mHitsLeft == 0) {
                            move->mHitsLeft = entry->mValue;
                        }
                        if (--move->mHitsLeft <= 0) {
                            move->mHitsLeft = 0;
                            move->mFlags[1].flags |= 0x40004000;
                        }
                    }
                }
            }
        }
        if (move->mTargetHp <= 0.0f) {
            move->mFlags[1].flags |= 0x40001000;
        }
    }
}

void cf::CBattleManager::evalBattleTarget(cf::CfObjectActor* actor) {
    cf::CActorMove* src = actor->getMove();
    cf::CActorMove* dst = actor->getMoveSnapshot();

    // Only the same move is merged.
    if (!src->isSameMove(dst)) return;
    if (actor->mTarget[0] == 0) return;

    cf::CfObjectActor* action =
        MapFx_ResolveOwner(findObjectById(src->mTargetId));
    cf::CAttackParam* targetPtr = src->mArts;
    cf::CActorMove copy(*src);

    if (action != nullptr && action->mTarget[0] != 0) {
        if ((action->mKindFlags & cf::CfObject::KIND_ENE) == 0 && (action->mKindFlags & cf::CfObject::KIND_PC) == 0) return;
        if (targetPtr == nullptr) return;

        // Tells the party members about an actor that is out of reach.
        if (action->isDead() == 0 &&
            !cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) &&
            (targetPtr->mFlags & 0x8000)) {
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(0x20, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CActorParam* o = MapFx_ResolveOwner(
                    holder.get()->getObjectAt(i));
                o->setHp(0.0f);
            }
            return;
        }

        if (src->hasParticipant()) {
            int ok = 1;
            if ((actor->mKindFlags & cf::CfObject::KIND_PC) && actor->mDataIndex == 7 &&
                (src->mFlags[1].flags & 0x800) &&
                actor->getMoveIndex() != 1) {
                ok = 0;
            }
            if (ok) {
                mChain.RegisterCombo(actor);
                unk20C8.Tmr_CheckArts(actor);
            }
            SysWinBuff_EmptyStubB24(&mSuddenCommu.unk28, actor);
            CCharVoiceMan_HookBattleSlotVoice(actor, action);
            dispatchBattleMove(actor, action, src);
            if (action->mKindFlags & cf::CfObject::KIND_ENE) {
                static_cast<cf::CfObjectImplEne*>(action->mImpl)->scanTimelineCount();
            }
        }
    }

    if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000)) {
        // Hands the move on to every other participant: each gets a copy without the
        // damage, tagged with its own id and linked to the original.
        for (int i = 0; i < 16; i++) {
            if (copy.mTargetIds[i] == 0) continue;
            cf::CfObjectActor* pl =
                MapFx_ResolveOwner(findObjectById(copy.mTargetIds[i]));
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
            ws.mFlags[1].flags |= 0x40000001;

            dispatchBattleAI(actor, pl, &ws);
            dispatchBattleMove(actor, pl, &ws);

            if (mActorList1.find(pl) == mActorList1.end() && (pl->mKindFlags & cf::CfObject::KIND_ENE) &&
                !(pl->mActorFlags & 0x08000000)) {
                registerBattleActor(pl);
            }
        }
    }

    // Uses up status 0xC0.
    if (actor->isStatusActive(0xC0)) {
        if (targetPtr != nullptr) {
            if ((u32)(targetPtr->mAtkType - cf::CAttackParam::ARTS_ATK_TYPE_1) <= 1) {
                if (src->mFlags[1].flags & 0x400) {
                    actor->clearStatusId(0xC0);
                }
            }
        }
    }

    // The sixth party member starts an AI action of its own.
    if (actor->mDataIndex == 5) {
        if (actor->mKindFlags & cf::CfObject::KIND_PC) {
            if (static_cast<cf::CfObjectMove*>(actor) == cf::CfGameManager::getPlayer(0)) {
                if (targetPtr != nullptr) {
                    if ((targetPtr->mFlags & 0x40000000) && (int)targetPtr->mStType == 9) {
                        cf::CAIActionSlot slot;
                        slot.mTargetId = actor->mObjectId;
                        slot.entry.b9 = cf::CAIActionEntry::AI_ACTION_TYPE_1;
                        slot.entry.b10 = 0x64;
                        slot.mArtsSlot = 0;
                        slot.mDelay = 5.0f;
                        slot.entry.flags = 0;
                        slot.entry.b2 = cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
                        actor->ringPrepend(&slot);
                    }
                }
            }
        }
    }

    if (actor->mKindFlags & cf::CfObject::KIND_PC) {
        if (CheckUnk84Flag(1)) {
            CBattleMan_ClearStateMask(1);
        }
    }

    u32 sid = getStatusId(actor);
    if (testActorStatus(actor, &sid, 0x8000000)) {
        actor->mObjectState->clearStateFlags8(0x8000000);
    }

    if ((cf::CBattleManager::spInstance ? mVision.getActiveSub() : 0) != nullptr) {
        mVision.matchVisionModelCallback(actor, action);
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

void cf::CBattleManager::CBattleMan_ClearStateMask(u32 mask) {
    unk84 &= ~mask;
}

// Carries a finished move out: passes it on by its type and then applies the statuses
// that follow it.
void cf::CBattleManager::dispatchBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move) {
    cf::CfObjectActor* giver = actor;
    cf::CfObjectActor* victim = target;
    cf::CActorMove* moveArg = move;

    if (victim == nullptr) return;

    if (!(moveArg->mFlags[1].flags & 0x10)) {
        dispatchBattleAI(actor, target, move);
    }

    cf::CAttackParam* sub = moveArg->mArts;
    if (sub == nullptr) return;
    if (sub->mFlags & 0x8000) return;

    if (CheckUnk84Flag(0x10)) return;
    giver->addTpForAttack(moveArg);

    cf::CActorMove local = *moveArg;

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

    if (local.mFlags[1].flags & 0x2) {
        if (giver->getTensionLevel() == 0) {
            giver->setTensionLevel(2);
        }
    }

    if (local.mFlags[1].flags & 0xC00) {
        bool canCounter = false;
        if (sub != nullptr) {
            if (sub->mFlags & 0x80000000) {
                u16 id28 = sub->mArtsId;
                if ((id28 >= 0x2A && id28 <= 0x2C) || (id28 >= 0x3D && id28 <= 0x3E) || id28 == 1) {
                    canCounter = true;
                }
            }
        }
        if (!canCounter) {
            // Counter by status 0x91.
            if (giver->isStatusActive(0x91)) {
                cf::CBattleStateEntry* entry = giver->findStatusEntry(0x91);
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                ev.mGiverId = giver->mObjectId;
                ev.mId = 0xD5;
                ev.mValue = entry->mValue;
                ev.mSource = 0x00008000;

                if (moveArg->mTargetId != 0) {
                    func_800EC918(giver, giver, &ev, moveArg);
                } else {
                    func_800EC918(giver, giver, &ev, &local);
                }
            }
        }
    }

    if (local.mFlags[1].flags & 0xC00) {
        if (giver->isStatusActive(0xC1)) {
            if ((sub->mFlags & 0x2000) &&
                (artsOwnerSlot(sub) != giver->getMoveIndex() + 1) &&

                (local.mFlags[0].flags & 1) && !(local.mFlags[0].flags & 0x2) &&
                !(local.mFlags[0].flags & 0x40)) {
                // A guarded status stays.
            } else {
                cf::CBattleStateEntry* entryC1 = (cf::CBattleStateEntry*)giver->findStatusEntry(0xC1);
                if (entryC1->mSourceKey != (u32)sub) {
                    giver->clearStatusId(0xC1);
                }
            }
        }
    }

    if (local.mFlags[1].flags & 0x800) {
        if (victim->isStatusActive(0xCE)) {
            if (giver != victim) {
                if (sub->mFlags & 0x2000) {
                    if (artsOwnerSlot(sub) != giver->getMoveIndex() + 1) return;
                }
                if ((local.mFlags[0].flags & 1) || (local.mFlags[1].flags & 0x100)) {
                    cf::CBattleStateEntry* entry = victim->findTopStatusEntry(0xCE);
                    if (entry->mMoveSerial != local.mSerial) {
                        victim->removeStatusEntry(entry);
                    }
                }
            }
        }
    }
}

// A physical or ether attack arrives at its target: damage, reactions, sounds and the
// statuses that follow.
void cf::CBattleManager::updateBattleAction(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    s32 appliedDamage;
    cf::CAttackParam* sub = move->mArts;
    cf::CActorMove localMove;

    if (target == nullptr) return;

    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) == 0) {
        if (target->isDead() != 0) return;
        if (target->isStatusActive(0xF8)) return;
    }
    if (target->mActorFlags & 0x08000000) return;
    if (attacker->mTarget[0] == nullptr || target->mTarget[0] == nullptr) return;

    // Status 0xCE blocks a hit completely when its value is at least the art's level.
    if (target->isStatusActive(0xCE) &&
        (move->mFlags[1].flags & 0x800) && !(move->mFlags[0].flags & 0x2000)) {
        cf::CBattleStateEntry* guard = target->findTopStatusEntry(0xCE);
        if (guard->mValue >= sub->getArtsLevel()) {
            move->mBaseDamage = 1.0f;
            move->mDamage = 1.0f;
            move->mFlags[0].flags = (move->mFlags[0].flags | 0x80002000) & ~0x30000;
        }
    }

    // Status 0xEB halves the damage of physical arts.
    if (target->isStatusActive(0xEB) && !(move->mFlags[0].flags & 0x2)) {
        if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 ||
            (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_5) {
            move->mFlags[0].flags &= ~0x30000;
            if (!move->testFlag1(0x800)) {
                move->mFlags[0].flags |= 0x80000002;
                move->mBaseDamage *= 0.5f;
                move->mDamage = move->mBaseDamage * move->mDamageRate;
            }
        }
    }

    if (move->testFlag(cf::CActorMove::FLAG_BIT_0)) {
        f32 rateMul = 1.0f;

        if (target->isStatusActive(0xF7) && target->isSameSide(attacker) == 0) {
            target->findStatusEntry(0xF7);
            if ((move->mFlags[1].flags & 0x200) ||
                ((move->mFlags[1].flags & 0x400) && !(move->mFlags[1].flags & 0x800))) {
                target = attacker;
                move->mFlags[0].flags |= 0x80000080;
            }
        } else {
            move->mFlags[0].flags &= ~0x80;
        }

        if (target->isStatusActive(0x106)) {
            target->findStatusEntry(0x106);
            if (!(move->mFlags[1].flags & 0x800)) {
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

                if (target->getStatusTable() != 0) {
                    s32 v;
                    if (target->getStatusTable()->GetSum(0x5B, &v)) {
                        rate += 0.01f * (f32)v;
                    }
                }

                int dmgFlags = damageFlags(move);
                s32 power = move->getRoundedDamage();
                if (move->getRoundedDamage() <= 0) {
                    f32 v = move->unk64;
                    power = (s32)(v + (v > 0.0f ? 0.5 : -0.5));
                }
                attacker->applyDamage((f32)-(s32)(power * rate + (power * rate > 0.0f ? 0.5 : -0.5)), cf::DAMAGE_TYPE_SPIKE, 0, dmgFlags);
                CCharVoiceMan_EnqueueDamageVoice(attacker, target, (s32)(-move->mDamage * rate));
                CCharVoiceMan_ClearPlayerVoiceCount(target);
                SysWinLog_PollSequenceProgress(target, (s32)(move->mDamage * rate), move);
                attacker->addTpForDamage(move);
            }
        }

        // Set but never read.
        bool isArtsHit = false;
        if (move->mFlags[1].flags & 0x200) {
            isArtsHit = true;
        }
        if (move->mArts == nullptr) return;
        if (!(sub->mFlags & 0x2000) || artsOwnerSlot(sub) == attacker->getMoveIndex() + 1) {
            processBattleMove(attacker, target, move);
        }

        {
            appliedDamage = ml::math::round(move->mDamage * rateMul);
            if (move->mArts == nullptr) return;
            if (move->mFlags[0].flags & 0x2) CCharVoiceMan_HookPendingBattleVoice(attacker);
            else if (move->mFlags[0].flags & 0x60) CCharVoiceMan_HookPendingBattleVoice(attacker);

            if (move->mArts == nullptr) return;
            if (move->mFlags[1].flags & 0x200) {
                // Arts-hit statuses on the attacker: each fires its event when the hit's
                // roll is below its chance.
                s32 bonus = 0;
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                if (attacker->isStatusActive(0xA0)) {
                    bonus = attacker->findStatusEntry(0xA0)->mValue;
                }

#define EMIT_TAG(tag, evType, value, extra)                                          \
    if (attacker->isStatusActive(tag)) {                                \
        cf::CBattleStateEntry* entry = attacker->findStatusEntry(tag); \
        s32 chance = entry->mRate;                                                   \
        if (entry->mSource == 0x4000) chance += bonus;                                 \
        if ((s32)move->mRolls[9] < chance) {                                          \
            std::memset(&ev, 0, sizeof(ev));                                         \
            ev.mGiverId = attacker->mObjectId;                                         \
            ev.mId = evType;                                                       \
            ev.mValue = value;                                                        \
            ev.mTimeLeft = 10.0f;                                                        \
            extra                                                                    \
            ev.mSource = 0x8000;                                                       \
            func_800EC918(attacker, target, &ev, move);                              \
        }                                                                            \
    }

                EMIT_TAG(0xA3, 0x52, entry->mValue, )
                EMIT_TAG(0xA4, 0x53, entry->mValue, )
                EMIT_TAG(0xA5, 0x54, entry->mValue, )
                EMIT_TAG(0xAC, 0x3C, entry->mValue, )
                EMIT_TAG(0xAD, 0x3D, entry->mValue, )
                EMIT_TAG(0x7E, 0x66, entry->mValue, ev.mInterval = 2.0f;)
                EMIT_TAG(0x7F, 0x67, entry->mValue, ev.mInterval = 2.0f;)
                EMIT_TAG(0x80, 0x68, entry->mValue, ev.mInterval = 2.0f;)
                EMIT_TAG(0x81, 0x69, entry->mValue, ev.mInterval = 2.0f;)

                if (attacker->isStatusActive(0x82)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(0x82);
                    std::memset(&ev, 0, sizeof(ev));
                    ev.mGiverId = attacker->mObjectId;
                    ev.mId = 0x6A;
                    ev.mValue = entry->mValue;
                    ev.mTimeLeft = ev.mInterval = 0.35f;
                    ev.mSource = 0x8000;
                    func_800EC918(attacker, target, &ev, move);
                }

                if (attacker->isStatusActive(0xA8)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(0xA8);
                    s32 chance = entry->mRate;
                    if (entry->mSource == 0x4000) chance += bonus;
                    if ((s32)move->mRolls[9] < chance) {
                        std::memset(&ev, 0, sizeof(ev));
                        ev.mGiverId = attacker->mObjectId;
                        ev.mId = 0xDF;
                        ev.mValue = entry->mValue;
                        ev.mValue2 = entry->mValue;
                        ev.mSource = 0x8000;
                        func_800EC918(attacker, target, &ev, move);
                    }
                }

                EMIT_TAG(0xA9, 0x07, 0x4B, )
                EMIT_TAG(0xAA, 0x12, entry->mValue, )
                EMIT_TAG(0xA6, 0x04, 0x32, )
                EMIT_TAG(0xA7, 0x06, entry->mValue, )

#undef EMIT_TAG

                if (!(move->mFlags[0].flags & 0x40)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(0xCF);
                    if (entry != nullptr ||
                        (entry = attacker->findStatusEntry(0xD0)) != nullptr) {
                        if ((int)target->getFamily() == 1 || (int)target->getFamily() == 2) {
                            cf::CBattleStateEntry ev2;
                            std::memset(&ev2, 0, sizeof(ev2));
                            ev2.mGiverId = attacker->mObjectId;
                            ev2.mSourceKey = 0;
                            ev2.mId = 0x7D;
                            ev2.mValue = entry->mValue;
                            ev2.mTimeLeft = ev2.mInterval = 0.35f;
                            func_800EC918(attacker, target, &ev2, move);
                        }
                    }
                }

                if (attacker->getStatusTable() != 0) {
                    s32 value, chance;
                    if (attacker->getStatusTable()->GetSumMax(0x6D, &value, &chance) &&
                        (s32)move->mRolls[11] < chance) {
                        cf::CBattleStateEntry ev3;
                        std::memset(&ev3, 0, sizeof(ev3));
                        ev3.mGiverId = attacker->mObjectId;
                        ev3.mSourceKey = 0;
                        ev3.mId = 0xE2;
                        ev3.mValue = value;
                        func_800EC918(attacker, target, &ev3, move);
                    }
                }
            }

            localMove = *move;
            s32 attackerKind = 0;

            if (attacker->isKind(cf::CfObject::KIND_PC)) {
                cf::CfObjectMove* sub2 = attacker;
                if (sub2 != cf::CfGameManager::getPlayer(0)) {
                    CfEnumListHolder holder;
                    cf::CfObjEnumList* list = holder.get();
                    list->startEnumObjects(0x20, 0);
                    list = holder.get();
                    if (list->mObjList.mCount == 2) {
                        attackerKind = 1;
                    } else {
                        cf::CtrlObjectParamSlots* table = CtrlObjectParam_GetSlotTableBase();
                        u16 id = attacker->mDataIndex;
                        if (id != table->ids.arr1[1]) attackerKind = 1;
                        else if (id != table->ids.arr1[2]) attackerKind = 2;
                    }
                }
            }

            cf::DamageType mvType = move->getDamageType();

            target->applyDamage((f32)-appliedDamage, mvType, attackerKind, move->mFlags[0].flags);
            CCharVoiceMan_EnqueueDamageVoice(target, attacker, -appliedDamage);
            CCharVoiceMan_ClearPlayerVoiceCount(attacker);
            SysWinLog_PollSequenceProgress(attacker, appliedDamage, move);
            if (move->mArts == nullptr) return;

            if (appliedDamage >= 0) mSuddenCommu.dispatchAttacker(attacker, target, &localMove);

            // Hit effect: the one of the attack's animation, or else the one for the
            // element.
            if (attacker->mTarget[0]->mData.getLiveParamPtr() != nullptr) {
                u32 kind = attacker->mTarget[0]->mData.getLiveParamPtr()->unk0C & 0x7F;
                CActParamData* data;
                cf::CfObjectActor* who = target;
                if (!kind) who = attacker;
                data = &attacker->mTarget[0]->mData;
                attachEffectById(who, attacker, data->getLiveParamPtr()->unk0A, data->getLiveParamPtr()->unk08);
            } else {
                if (sub->mFlags & 0x100) {
                    attachEffectById(target, attacker, sElementEffectTable[sub->mElem][1], 0);
                } else if (sub->mFlags & 0x200) {
                    attachEffectById(target, attacker, sElementEffectTable[sub->mElem][2], 0);
                } else {
                    attachEffectById(target, attacker, sElementEffectTable[sub->mElem][0], 0);
                }
            }

            // Reactions and follow-up events, outside of the chain attack's own scenes.
            bool slotInstalled = false;
            bool isSelfTarget = true;
            if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) == 0) {
                u32 attackerId = attacker->mObjectId;
                if (attackerId != target->CObjectParam_getTargetId()) {
                    isSelfTarget = false;
                }
                if (hasStatus(target, 0x802)) isSelfTarget = false;
                if (hasStatus(target, 0x801) ||
                    target->isStatusActive(0x7) ||
                    target->isStatusActive(0xB) ||
                    target->isStatusActive(0x9) ||
                    target->isStatusActive(0xF) ||
                    target->isStatusActive(0x10)) {
                    isSelfTarget = false;
                }

                if (target->isDead() != 0) {
                    if (!(move->mFlags[1].flags & 0x1)) attacker->dispatchItemLoad(0x400000);
                    if (mChain.isBattleType()) {
                        unk194.addClamped(0x64);
                    }
                    SysWinLog_DrivePair(target, attacker);
                    isSelfTarget = false;
                } else {
                    if ((localMove.mFlags[0].flags & 0x100) && target->isKind(cf::CfObject::KIND_PC)) {
                        cf::CBattleManager::spInstance->func_800F3970(target, 0, 0x16, 0);
                    }
                }

                if (isSelfTarget && (localMove.mFlags[1].flags & 0x200)) {
                    if ((slotInstalled = target->isCounterRoll(localMove.mRolls[6]))) {
                        installSlot(target, attacker, cf::CAIActionEntry::AI_ACTION_TYPE_84);
                    }
                }

                if (hasStatus(attacker, 0x8000000)) {
                    if (localMove.mFlags[0].flags & 0x02000000) {
                        if (CheckUnk84Flag(1) != 0) {
                            cf::CBattleManager::spInstance->func_800F3970(attacker, target, 2, 0);
                        }
                    }
                }
                if (localMove.mFlags[0].flags & 0x100) {
                    if (attacker->isKind(cf::CfObject::KIND_PC)) {
                        s32 v = 0;
                        if (attacker->getStatusTable()) attacker->getStatusTable()->GetSum(0x3A, &v);
                        cf::CBattleManager::spInstance->func_800F3970(attacker, target, 3, v);
                        unk194.addClamped(0xA);
                    }
                }
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    if ((localMove.mFlags[0].flags & 0x2) || (localMove.mFlags[0].flags & 0x40)) {
                        if (attacker->getTensionLevel() == 4) unk194.addClamped(0xA);
                    }
                }
                if (localMove.mFlags[1].flags & 0xC00) {
                    if (target->isStatusActive(0x10)) {
                        cf::CBattleManager::spInstance->func_800F3970(attacker, target, 4, 0);
                    }
                    if (target->isStatusActive(0xF) ||
                        target->isStatusActive(0x9)) {
                        cf::CBattleManager::spInstance->func_800F3970(attacker, target, 5, 0);
                    }
                }

                {
                    s32 v = 0;
                    if (attacker->getStatusTable()) attacker->getStatusTable()->GetSum(0x74, &v);
                    if (localMove.mFlags[0].flags & 0x18) {
                        cf::CBattleManager::spInstance->func_800F3970(attacker, 0, 0xD, v);
                    }
                    if (localMove.mFlags[0].flags & 0x2) {
                        cf::CBattleManager::spInstance->func_800F3970(attacker, 0, 0xE, v);
                    }
                    if (target->isStatusActive(0xF)) {
                        if (attacker->findStatusEntry(0xBD) != nullptr) {
                            attacker->addTension(attacker->findStatusEntry(0xBD)->mValue);
                        }
                    }
                }

                attacker->applyStatusHeal(&localMove);
                target->addTpForDamage(&localMove);
            } else {
                target->addTpForDamage(&localMove);
            }

            if (!target->isStatusActive(0x10) ||
                ((target->mActorFlags & 0x40000) && hasStatus(target, 0x17))) {
                if (!target->isStatusActive(0x117) && !(localMove.mFlags[0].flags & 0x80)) {
                    for (int id = 0x40; id < 0x68; id++) {
                        cf::CBattleStateEntry* st = target->getEntryByIndex(id);
                        int cat = 0;
                        switch (st->mId) {
                        case 0x6E: case 0x78:
                            cat = classifyBattleCommand(0x6E);
                            break;
                        case 0x6F: case 0x79:
                            cat = classifyBattleCommand(0x6F);
                            break;
                        case 0x70: case 0x7A:
                            cat = classifyBattleCommand(0x70);
                            break;
                        case 0x71: case 0x7B:
                            cat = classifyBattleCommand(0x71);
                            break;
                        case 0x72: case 0x7C:
                            if (!mChain.isBattleType()) {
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
                                    ev.mFlags |= 0x20000;
                                    func_800EC918(target, attacker, &ev, &localMove);
                                    bindIndexedEffect(0x42, static_cast<cf::CfObjectMove*>(attacker));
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
                        if (target->getStatusTable() != 0 &&
                            (target->findStatusEntry(0x6F) != nullptr || target->findStatusEntry(0x79) != nullptr)) {
                            if (target->getStatusTable()->GetSum(0x5B, &v)) {
                                val = (s32)((f32)val * (1.0f + (f32)v / 100.0f));
                            }
                        }
                        if (attacker->isStatusActive(0x8D)) {
                            rate -= 0.01f * (f32)attacker->findStatusEntry(0x8D)->mValue;
                        }
                        if (attacker->getStatusTable() != 0) {
                            if (attacker->getStatusTable()->GetSum(0x57, &v)) {
                                rate -= 0.01f * (f32)v;
                            }
                        }
                        val = (s32)((f32)val * rate);
                        if (val < 1) val = 0;
                        if (attacker->isStatusActive(0x01)) val = 0;

                        if (resistTest(bs, 2, cat, 200)) {
                            val -= val * 2;
                        } else if (resistTest(bs, 0, cat, 100)) {
                            val *= 0.5f;
                        }

                        if (val != 0) {
                            attacker->applyDamage((f32)-val, cf::DAMAGE_TYPE_SPIKE, 0, 0);
                        }
                        bindIndexedEffect(effectClass(cat), static_cast<cf::CfObjectMove*>(attacker));
                        cf::CfSoundMan::playActorSound(0, statusSound(cat), 0, 0, 0.6f);
                    }
                }
            }

            if (target->isDead() != 0) {
                CCharVoiceMan_PlayPairVoice(attacker, target);
                CCharVoiceMan_TriggerBattleOrPlainVoice(target);
            } else {
                bool gaugeVoice = true, breakVoice = true;
                if (!(localMove.mFlags[0].flags & 0x100)) {
                    if (hasStatus(target, 0x19) == 0) breakVoice = false;
                }
                if (!breakVoice) {
                    if (hasStatus(target, 0x1A) == 0) gaugeVoice = false;
                }
                CCharVoiceMan_EnqueueBreakAndGaugeVoice(target, attacker, gaugeVoice ? 1 : 0);
            }

            applyBattleDamage((cf::CfObjectPc*)attacker, (cf::CfObjectEne*)target);

            bool frozen = false;
            if (target->isKind(cf::CfObject::KIND_ENE) && target->mDataIndex != 0 &&
                (u32)target->mDataIndex >= 0x9C5 && 0x9C7 >= target->mDataIndex && hasStatus(target, 0x806)) {
                frozen = true;
            }

            if (!slotInstalled && !hasStatus(target, 0x16) && !hasStatus(target, 0x18) &&
                !hasStatus(target, 0x19) && !hasStatus(target, 0x1A) && !hasStatus(target, 0x1B) && !frozen) {
                if (localMove.mFlags[0].flags & 0x2) {
                    if (!hasStatus(target, 0xA) && !hasStatus(target, 0xB)) {
                        attacker->startAct(0x2D, 0, -1, 1);
                        if (mChain.HasMemberEntry(target) == 0) {
                            target->startAct(0x2E, 0, -1, 1);
                        }
                    }
                } else if (localMove.mFlags[0].flags & 0x60) {
                    if (!hasStatus(target, 0xA) && !hasStatus(target, 0xB)) {
                        attacker->startAct(0x2D, 0, -1, 1);
                        if (localMove.mFlags[0].flags & 0x40) {
                            bindIndexedEffect(0xB0, static_cast<cf::CfObjectMove*>(target));
                        }
                    }
                } else if (!hasStatus(target, 0x1000) && !hasStatus(target, 0x7) &&
                           !hasStatus(target, 0x8) && !hasStatus(target, 0x4)) {
                    if (localMove.mFlags[0].flags & 0x10000) {
                        if (!hasStatus(target, 0xA) && !hasStatus(target, 0xB)) {
                            faceAttacker(target, attacker);
                            ml::CVec3 d = *target->getPosVector() - *attacker->getPosVector();
                            if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field46C = attacker->getRotY();
                            } else {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field46C = nw4r::math::Atan2FIdx(d.x, d.z) * 0.024543693f;
                            }
                            if (!mChain.isBattleType()) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field468 = getArtsFacing(sub);
                            } else {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field468 = 0.0f;
                            }
                            target->startAct(0x1D, 0, -1, 1);
                        }
                    } else if (localMove.mFlags[0].flags & 0x20000) {
                        if (target->isKind(cf::CfObject::KIND_PC)) {
                            faceAttacker(target, attacker);
                            ml::CVec3 d = *target->getPosVector() - *attacker->getPosVector();
                            if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field478 = attacker->getRotY();
                            } else {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field478 = nw4r::math::Atan2FIdx(d.x, d.z) * 0.024543693f;
                            }
                            if (!mChain.isBattleType()) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->setLaunchSpeed(getArtsClampedRate(sub), getArtsScaledSpeed(sub));
                            } else {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->setLaunchSpeed(0.0f, ml::math::min(getArtsScaledSpeed(sub), 1.0f));
                            }
                            if (getArtsGaugeRate(sub)) {
                                cf::CBattleStateEntry ev;
                                std::memset(&ev, 0, sizeof(ev));
                                ev.mGiverId = attacker->mObjectId;
                                ev.mSourceKey = (u32)sub;
                                ev.mId = 0xF;
                                ev.mGroup = 0xF;
                                if (emitBattleMoveEvents(attacker, target, &ev, &localMove) != 0) {
                                    target->setFaintTime(getArtsGaugeRate(sub));
                                    target->addFaintGauge(1);
                                }
                            }
                            target->startAct(0x1E, 0, -1, 1);
                        }
                    } else if (!hasStatus(target, 0x800) && !hasStatus(target, 0x1D) &&
                               !hasStatus(target, 0x801) && appliedDamage > 0) {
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
        if (move->testFlag(cf::CActorMove::FLAG_BIT_2) || move->testFlag(cf::CActorMove::FLAG_BIT_3)) {
            localMove = *move;
            s32 attackerKind = 0;

            if (attacker->mKindFlags & cf::CfObject::KIND_PC) {
                cf::CfObjectMove* sub2 = attacker;
                if (sub2 != cf::CfGameManager::getPlayer(0)) {
                    CfEnumListHolder holder;
                    cf::CfObjEnumList* list = holder.get();
                    list->startEnumObjects(0x20, 0);
                    list = holder.get();
                    if (list->mObjList.mCount == 2) {
                        attackerKind = 1;
                    } else {
                        cf::CtrlObjectParamSlots* table = CtrlObjectParam_GetSlotTableBase();
                        u16 id = attacker->mDataIndex;
                        if (id != table->ids.arr1[1]) attackerKind = 1;
                        else if (id != table->ids.arr1[2]) attackerKind = 2;
                    }
                }
            }

            BtlDmg_SetField779(0);
            BtlDmg_SetByte778(0);
            if (move->testFlag(cf::CActorMove::FLAG_BIT_3)) {
                BtlDmg_SetDamageType(cf::DAMAGE_TYPE_8);
            } else {
                BtlDmg_SetDamageType(cf::DAMAGE_TYPE_4);
            }
            BtlDmg_SetDamageDir(attackerKind);
            BtlDmg_NotifyDamage(target->mObjectId, 0);

            {
                s32 v = 0;
                if (attacker->getStatusTable()) attacker->getStatusTable()->GetSum(0x74, &v);
                cf::CBattleManager::spInstance->func_800F3970(attacker, 0, 0xC, v);
            }
            mSuddenCommu.dispatchPartner(attacker, target);

            u32 attackerId = attacker->mObjectId;
            bool idMatch = true;
            if (attackerId != target->CObjectParam_getTargetId()) {
                idMatch = false;
            }
            if (hasStatus(target, 0x801) ||
                target->isStatusActive(0x7) ||
                target->isStatusActive(0xB) ||
                target->isStatusActive(0x9) ||
                target->isStatusActive(0xF) ||
                target->isStatusActive(0x10)) {
                idMatch = false;
            }
            if (idMatch && (localMove.mFlags[1].flags & 0x200)) {
                if (target->isCounterRoll(localMove.mRolls[6])) {
                    installSlot(target, attacker, cf::CAIActionEntry::AI_ACTION_TYPE_84);
                }
            }

            if (!hasStatus(target, 0x801) && !hasStatus(target, 0x16) &&
                !hasStatus(target, 0x18) && !hasStatus(target, 0x19) &&
                !hasStatus(target, 0x1A) && !hasStatus(target, 0x1B)) {
                if (mChain.HasMemberEntry(target) == 0) {
                    s32 chainSlot = 0;
                    if (localMove.mFlags[1].flags & 0x200) {
                        chainSlot = sub->mIdx;
                        if (chainSlot >= 3) chainSlot -= 3;
                    } else if (localMove.mFlags[1].flags & 0x400) {
                        if (rand() & 1) chainSlot = 1;
                    }
                    static_cast<CActInput*>(target->getController())->mField1C = chainSlot;
                    if (!hasStatus(target, 0x802)) {
                        target->startAct(0x2C, 0, -1, 1);
                    }
                }
            }

            if (target->isStatusActive(0xF4)) {
                target->addTp(5.0f);
            }

            if (attacker->getStatusTable() != 0) {
                s32 value, chance;
                f32 rate;
                if (attacker->getStatusTable()->QuerySumMaxFloat(0x32, &value, &chance, &rate) &&
                    (s32)localMove.mRolls[8] < chance) {
                    cf::CBattleStateEntry ev;
                    std::memset(&ev, 0, sizeof(ev));
                    ev.mId = 2;
                    ev.mValue = value;
                    ev.mTimeLeft = rate;
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceKey = 0x32;
                    ev.mSource = 0x1000;
                    ev.mFlags |= 0x1800;
                    cf::CBattleManager::spInstance->func_800EC918(0, attacker, &ev, 0);
                    BtlDmg_FilterNotifyDamage(attacker->mObjectId, 0x32, 9);
                }
            }

            SysWinLog_TickCounter0B(attacker);
            CCharVoiceMan_TickPlayerVoiceCount(attacker);
        } else {
            if (move->testFlag1(0x800)) {
                localMove = *move;
            }
        }
    }

    if (localMove.mFlags[0].flags & 0x1) {
        if ((localMove.mFlags[1].flags & 0x200) &&
            !(localMove.mFlags[1].flags & 0x01000000) &&
            !(localMove.mFlags[1].flags & 0x02000000)) {
            if (!target->isStatusActive(0x7)) {
                if (attacker->isDoubleAttackRoll(localMove.mRolls[7])) {
                    installSlot(attacker, target, cf::CAIActionEntry::AI_ACTION_TYPE_85);
                }
            }
        }
    }

    f32 statusRate = CBattleMan_ApplyStatusRate(attacker, &localMove);
    f32 rateMul = 1.0f;
    if (target->getStatusTable() != nullptr) {
        s32 tmp;
        if (target->getStatusTable()->GetSum(0x6E, &tmp)) {
            rateMul = rateMul + (f32)tmp / 100.0f;
        }
    }
    if (target->isStatusActive(0xFE)) rateMul = 0.0f;
    if (statusRate < 0.0f) statusRate = 0.0f;
    if (rateMul < 0.0f) rateMul = 0.0f;

    s32 hateBase = (s32)localMove.mDamage;
    if (localMove.mFlags[0].flags & 0x8000) {
        if (localMove.mDamage < 0.0f) hateBase = (s32)localMove.unk64;
        else hateBase = (s32)(localMove.unk64 - localMove.mDamage);
    }

    target->addHate(attacker, statusRate * (0.5f * hateBase), 0.0f, 0.0f);
    if (!(localMove.mFlags[0].flags & 0x8000) || !(localMove.mDamage < 0.0f)) {
        attacker->addHate(target, rateMul * (-hateBase * statusRate), 0.0f, 0.0f);
    }

    if (target->CObjectParam_getTargetId() == 0) {
        target->CObjectParam_setTargetId(attacker->mObjectId);
    }

    if (hasStatus(target, 0x10000000)) {
        target->mObjectState->clearStateFlags8(0x10000000);
    }
}

void cf::CBattleManager::processBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (target == nullptr) return;

    if (move->mFlags[0].flags & 0x80) {
        target = actor;
    } else {
        target = MapFx_ResolveOwner(findObjectById(move->mTargetId));
    }

    if (target->isDead() != 0) return;
    if (target->isStatusActive(0xF8)) return;

    emitBattleEvents(actor, target, move);
    cf::CAttackParam* sub = move->mArts;

    if (move->mFlags[1].flags & 0x1) {
        if (!isBattleActor(target) && target->isSameSide(actor) != 0) {
            return;
        }
    }

    // Counter damage and the reflect statuses.
    if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3 && move->getRoundedDamage() > 0) {
        if (target->isStatusActive(0x106)) {
            target->findStatusEntry(0x106);
            if (!(move->mFlags[1].flags & 0x800)) {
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

                if (target->getStatusTable() != 0) {
                    s32 v;
                    if (target->getStatusTable()->GetSum(0x5B, &v)) {
                        rate *= 1.0f + (f32)v / 100.0f;
                    }
                }

                int dmgFlags = damageFlags(move);
                f32 dmg = move->getRoundedDamage();
                s32 power = (s32)(dmg + (dmg > 0.0f ? 0.5 : -0.5));
                actor->applyDamage((f32)-(s32)(power * rate + (power * rate > 0.0f ? 0.5 : -0.5)), cf::DAMAGE_TYPE_SPIKE, 0, dmgFlags);
                CCharVoiceMan_EnqueueDamageVoice(actor, target, (s32)(rate * (f32)-move->getRoundedDamage()));
                CCharVoiceMan_ClearPlayerVoiceCount(target);
                SysWinLog_PollSequenceProgress(target, (s32)(rate * (f32)move->getRoundedDamage()), move);
                actor->addTpForDamage(move);
            }
        }

        if (!target->isStatusActive(0x10) ||
            ((target->mActorFlags & 0x40000) && hasStatus(target, 0x17))) {
            if (!target->isStatusActive(0x117) && !(move->mFlags[0].flags & 0x80)) {
                for (int id = 0x40; id < 0x68; id++) {
                    cf::CBattleStateEntry* st = target->getEntryByIndex(id);
                    int cat = 0;
                    switch (st->mId) {
                    case 0x6E: case 0x78:
                        cat = classifyBattleCommand(0x6E);
                        break;
                    case 0x6F: case 0x79:
                        cat = classifyBattleCommand(0x6F);
                        break;
                    case 0x70: case 0x7A:
                        cat = classifyBattleCommand(0x70);
                        break;
                    case 0x71: case 0x7B:
                        cat = classifyBattleCommand(0x71);
                        break;
                    case 0x72: case 0x7C:
                        if (!mChain.isBattleType()) {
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
                                ev.mFlags |= 0x20000;
                                func_800EC918(target, actor, &ev, move);
                                bindIndexedEffect(0x42, static_cast<cf::CfObjectMove*>(actor));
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
                    if (target->getStatusTable() != 0 &&
                        (target->findStatusEntry(0x6F) != nullptr || target->findStatusEntry(0x79) != nullptr)) {
                        if (target->getStatusTable()->GetSum(0x5B, &v)) {
                            val = (s32)((f32)val * (1.0f + (f32)v / 100.0f));
                        }
                    }
                    if (actor->isStatusActive(0x8D)) {
                        rate -= 0.01f * (f32)actor->findStatusEntry(0x8D)->mValue;
                    }
                    if (actor->getStatusTable() != 0) {
                        if (actor->getStatusTable()->GetSum(0x57, &v)) {
                            rate -= 0.01f * (f32)v;
                        }
                    }
                    val = (s32)((f32)val * rate);
                    if (val < 1) val = 0;
                    if (actor->isStatusActive(0x01)) val = 0;

                    if (resistCheck(bs, 2, cat, 200)) {
                        val -= val * 2;
                    } else if (resistCheck(bs, 0, cat, 100)) {
                        val *= 0.5f;
                    }

                    if (val != 0) {
                        actor->applyDamage((f32)-val, cf::DAMAGE_TYPE_SPIKE, 0, 0);
                    }
                    bindIndexedEffect(effectClass(cat), static_cast<cf::CfObjectMove*>(actor));
                    cf::CfSoundMan::playActorSound(0, statusSound(cat), 0, 0, 0.6f);
                }
            }
        }
    }

    if (!move->testFlag(cf::CActorMove::FLAG_BIT_3) && target->isStatusActive(0xF7) &&
        target->isSameSide(actor) == 0) {
        target->findStatusEntry(0xF7);
        if ((move->mFlags[1].flags & 0x200) ||
            ((move->mFlags[1].flags & 0x400) && !(move->mFlags[1].flags & 0x800))) {
            target = actor;
            move->mFlags[0].flags |= 0x80000080;
        }
    }

    s32 hit = 0;
    f32 rateBonus = 0.0f;
    if (!move->testFlag(cf::CActorMove::FLAG_BIT_3) || (sub->mFlags & 0x800)) {
        u8 kind = sub->mSpCond;
        switch (kind) {
        case cf::CAttackParam::ARTS_COND_TARGET_ACTOR_TYPE_PARTY:
            if (actor->mActorFlags & 0x8000) {
                if ((int)target->getFamily() == 1 || (int)target->getFamily() == 2) hit = 1;
            } else {
                if ((int)target->getFamily() == 1) hit = 1;
            }
            break;
        case cf::CAttackParam::ARTS_COND_TARGET_ACTOR_TYPE_MECHON:
            if ((int)target->getFamily() == 3) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_MOVE_FLAG_01:
            if (move->mFlags[0].flags & 0x01000000) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_MOVE_FLAG_04:
            if (move->mFlags[0].flags & 0x04000000) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_MOVE_FLAG_02:
            if (move->mFlags[0].flags & 0x02000000) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_ATTACKER_STATUS_C1:
            if (actor->isStatusActive(0xC1)) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_TARGET_DOWN:
            if (target->isStatusActive(0x10)) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_TARGET_FAINT:
            if (target->isStatusActive(0x0F)) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_SELF_TARGET:
        {
            u32 selfId = actor->mObjectId;
            u32 id = target->CObjectParam_getTargetId();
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
            u16 weather = CfWeather_get();
            if (weather == kind - (cf::CAttackParam::ARTS_COND_WEATHER_1 - 1)) hit = 1;
            break;
        }
        case cf::CAttackParam::ARTS_COND_MOVE_FLAG_04_PARTY:
            if ((move->mFlags[0].flags & 0x04000000) && (int)target->getFamily() == 1) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_HIT_RATE_LOW:
            if (target->getHpRatio() < 0.15f) hit = 1;
            break;
        }

        if ((sub->mFlags & 0x800) && findFreeBattleSlot(move) == 0) hit = 0;
        if (hit && (u32)(sub->mSpCond - cf::CAttackParam::ARTS_COND_WEATHER_1) > 12 &&
            sub->mSpCond != cf::CAttackParam::ARTS_COND_NONE) {
            move->mFlags[0].flags |= 0x80000400;
        }
        if (hit) {
            if (actor->isKind(cf::CfObject::KIND_PC) && sub->mSpCond != cf::CAttackParam::ARTS_COND_NONE) {
                unk194.addClamped(0x14);
            }
            if ((int)sub->mSpProc == cf::CAttackParam::ARTS_PROC_SPECIAL) {
                rateBonus += (f32)sub->mSpVal1 / 10.0f;
            }
        }
    }

    // The art's second event.
    if ((!move->testFlag(cf::CActorMove::FLAG_BIT_3) || (sub->mFlags & 0x400)) && sub->mStType != 0) {
        cf::CBattleStateEntry ev;
        std::memset(&ev, 0, sizeof(ev));
        ev.mGiverId = actor->mObjectId;
        ev.mSourceKey = (u32)sub;
        ev.mId = sub->mStType;
        ev.mValue = sub->getStatusValue();
        ev.mValue2 = sub->mStVal2;
        ev.mTimeLeft = rateBonus + sub->getStatusTime();
        ev.mInterval = sub->mStInterval;
        switch (ev.mId) {
        case 0xD5:
        case 0x107:
            ev.mValue = (s32)-move->mDamage;
            CCharVoiceMan_EnqueueHurtVoice(target, actor, move);
            break;
        case 0xCF:
            if (actor->mActorFlags & 0x8000) ev.mId = 0xD0;
            break;
        }
        if (sub->mFlags & 0x400) {
            func_800EC918(actor, actor, &ev, move);
        } else {
            func_800EC918(actor, target, &ev, move);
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
            ev.mSourceKey = (u32)sub;
            ev.mId = 0x10;
            ev.mValue = 0;
            ev.mTimeLeft = (f32)sub->mSpVal1;
            ev.mInterval = 0.0f;
            if (sub->mFlags & 0x800) {
                func_800EC918(actor, actor, &ev, move);
            } else {
                func_800EC918(actor, target, &ev, move);
            }
            break;
        case cf::CAttackParam::ARTS_PROC_DOWN_OTHERS: {
            ev.mGiverId = actor->mObjectId;
            ev.mSourceKey = (u32)sub;
            ev.mId = 0x10;
            ev.mValue = 3;
            ev.mTimeLeft = 3.0f;
            ev.mInterval = 0.0f;
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(0x80000000, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* o = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                if (o != target) {
                    func_800EC918(actor, o, &ev, move);
                }
            }
            break;
        }
        case cf::CAttackParam::ARTS_PROC_DOWN_FIXED:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceKey = (u32)sub;
            ev.mId = 0x10;
            ev.mValue = 3;
            ev.mTimeLeft = 3.0f;
            ev.mInterval = 0.0f;
            func_800EC918(actor, target, &ev, move);
            break;
        case cf::CAttackParam::ARTS_PROC_TENSION:
            actor->addTension(sub->mSpVal1);
            break;
        case cf::CAttackParam::ARTS_PROC_FAINT:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceKey = (u32)sub;
            ev.mId = 0x0F;
            ev.mValue = 0;
            ev.mTimeLeft = (f32)sub->mSpVal1;
            ev.mInterval = 0.0f;
            if (sub->mFlags & 0x800) {
                func_800EC918(actor, actor, &ev, move);
            } else {
                func_800EC918(actor, target, &ev, move);
            }
            break;
        case cf::CAttackParam::ARTS_PROC_HP_DAMAGE:
            if (sub->mFlags & 0x800) {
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
            ev.mSourceKey = (u32)sub;
            ev.mId = 0xDC;
            ev.mValue = sub->mSpVal1;
            if (sub->mFlags & 0x800) {
                func_800EC918(actor, actor, &ev, move);
            } else {
                func_800EC918(actor, target, &ev, move);
            }
            break;
        case cf::CAttackParam::ARTS_PROC_EVENT_DEFAULT:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceKey = (u32)sub;
            ev.mId = (s32)sub->mSpVal1;
            ev.mValue = sub->mSpVal2;
            ev.mTimeLeft = sub->getStatusTime();
            ev.mInterval = sub->mStInterval;
            if (sub->mFlags & 0x800) {
                func_800EC918(actor, actor, &ev, move);
            } else {
                func_800EC918(actor, target, &ev, move);
            }
            break;
        case cf::CAttackParam::ARTS_PROC_EVENT_C1:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceKey = (u32)sub;
            ev.mId = 0xC1;
            ev.mTimeLeft = 5.0f;
            func_800EC918(actor, actor, &ev, move);
            break;
        }
    }

    // Hit reaction animation.
    if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3 &&
        !hasStatus(target, 0x0A) && !hasStatus(target, 0x0B) &&
        !hasStatus(target, 0x16) && !hasStatus(target, 0x18) && !hasStatus(target, 0x19) &&
        !hasStatus(target, 0x1A) && !hasStatus(target, 0x1B)) {
        if (move->mFlags[0].flags & 0x2) {
            actor->startAct(0x2D, 0, -1, 1);
            if (mChain.HasMemberEntry(target) == 0) {
                target->startAct(0x2E, 0, -1, 1);
            }
        } else if (move->mFlags[0].flags & 0x60) {
            actor->startAct(0x2D, 0, -1, 1);
            if (move->mFlags[0].flags & 0x40) {
                bindIndexedEffect(0xB0, static_cast<cf::CfObjectMove*>(target));
            }
        } else if (!hasStatus(target, 0x1000) && !hasStatus(target, 0x7) && !hasStatus(target, 0x8)) {
            if (move->mFlags[0].flags & 0x10000) {
                faceAttacker(target, actor);
                ml::CVec3 d = *target->getPosVector() - *actor->getPosVector();
                if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field46C = actor->getRotY();
                } else {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field46C = nw4r::math::Atan2FIdx(d.x, d.z) * 0.024543693f;
                }
                if (!mChain.isBattleType()) {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field468 = getArtsFacing(sub);
                } else {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field468 = 0.0f;
                }
                target->startAct(0x1D, 0, -1, 1);
            } else if (move->mFlags[0].flags & 0x20000) {
                faceAttacker(target, actor);
                ml::CVec3 d = *target->getPosVector() - *actor->getPosVector();
                if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field478 = actor->getRotY();
                } else {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field478 = nw4r::math::Atan2FIdx(d.x, d.z) * 0.024543693f;
                }
                if (!mChain.isBattleType()) {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->setLaunchSpeed(getArtsClampedRate(sub), getArtsScaledSpeed(sub));
                } else {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->setLaunchSpeed(0.0f, ml::math::min(getArtsScaledSpeed(sub), 1.0f));
                }
                if (getArtsGaugeRate(sub)) {
                    target->setFaintTime(getArtsGaugeRate(sub));
                    target->addFaintGauge(1);
                }
                target->startAct(0x1E, 0, -1, 1);
            } else if (!hasStatus(target, 0x800) && !hasStatus(target, 0x1D)) {
                hasStatus(target, 0x801);
            }
        }
    }

    if (actor->isSameSide(target) == 0) {
        target->addHate(actor, 1.0f, 0.0f, 0.0f);
    } else if (hasStatus(target, 0x10000000)) {
        target->mObjectState->clearStateFlags8(0x10000000);
    }
}

// Second part of arts of the types 4 to 6: checks the target, sends status event 0x12E or
// the default event, then handles the rest like an ordinary hit.
void cf::CBattleManager::followUpBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (target == nullptr) return;
    cf::CAttackParam* sub = move->mArts;
    if (!(actor->mKindFlags & cf::CfObject::KIND_PC)) return;
    if (actor->mDataIndex != 7) return;

    s32 freeSlot = findFreeBattleSlot(move);
    if ((move->mFlags[1].flags & 0x800) && actor->getMoveIndex() == 0 && freeSlot != 0) {
        // Chain-arts pass: pick the follow-up art per chain type.
        int boosted = actor->isStatusActive(0x10A);
        s32 type = startPcEffect((uintptr_t)static_cast<cf::CfObjectMove*>(target), -1, boosted, 0);
        switch (type) {
        case 6:
            actor->playSound(0x67 + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case 4:
            actor->playSound(0x69 + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case 7:
            actor->playSound(0x6B + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case 8:
            actor->playSound(0x6D + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case 9:
            actor->playSound(0x6F + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case 5:
            actor->playSound(0x71 + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        }

        if (actor->isStatusActive(0x12E)) {
            cf::CBattleStateEntry* entry = actor->findStatusEntry(0x12E);
            if (entry->mValue != type) actor->addTp(5.0f);
            entry->mValue = type;
            entry->mTimeLeft = 5.0f;
        } else {
            cf::CBattleStateEntry ev;
            std::memset(&ev, 0, sizeof(ev));
            ev.mGiverId = actor->mObjectId;
            ev.mSourceKey = (u32)sub;
            ev.mId = 0x12E;
            ev.mValue = type;
            ev.mTimeLeft = 5.0f;
            func_800EC918(actor, actor, &ev, 0);
        }
        actor->addTp(10.0f);
        cf::CActorMove* src = actor->getMoveAt(0);
        cf::CActorMove* dst = actor->getMoveAt(1);
        *dst = *src;
    } else if (move->mFlags[1].flags & 0x800) {
        if (actor->getMoveIndex() != 1) return;
        int boosted = actor->isStatusActive(0x10A);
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
    cf::CfObjectActor* obj = actor;

    cf::CAttackParam* sub = obj->getSelectedMove()->mArts;
    cf::CfObjectActor* action = MapFx_ResolveOwner(
        findObjectById(obj->getSelectedMove()->mTargetId));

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
        cf::CfObjectActor* p = MapFx_ResolveOwner(cf::CfGameManager::getPlayer(i));
        if (p != nullptr && p != action) p->updateStats(nullptr);
    }
    obj->updateStats(nullptr);
    action->updateStats(nullptr);
    obj->clearMoves();

    // Work on a copy of the selected move.
    *obj->getMove() = *obj->getSelectedMove();

    // Hit points before the first hit.
    obj->getMove()->mAttackerHp = obj->getHp();
    obj->getMove()->mTargetHp = action->getHp();

    obj->getMove()->mHitsLeft = 0;
    obj->getMove()->mAbsorbLeft = 0;

    s32 idx = 0;
    while (idx < (s32)*outCount) {
        cf::CActorMove* slot = obj->getMove();
        slot->mFlags[1].flags |= 0x44000000;
        cf::CBattleManager::spInstance->dispatchBattleAI(obj, action, slot);
        slot->mFlags[1].flags = (slot->mFlags[1].flags & ~0x04000000) | 0x48000000;

        *outDamage += (f32)roundedMoveDamage(slot);

        obj->pushMove();
        idx++;
    }

    // Put the move back.
    obj->resetMoveIndex();
    obj->getMove()->mHitsLeft = 0;
    obj->getMove()->mAbsorbLeft = 0;

    cf::CActorMove* srcB = obj->getMove();
    cf::CActorMove* dstB = obj->getSelectedMove();
    *dstB = *srcB;

    if (*outDamage < 0.0f) *outDamage = 0.0f;
}

void cf::CBattleManager::previewBattleDamage(cf::CVisionSub* actor, cf::CActorParam* obj, f32* outDamage, s32* outFlag) {
    cf::CAttackParam* subObj = obj->getMove()->mArts;
    cf::CfObjectActor* action = MapFx_ResolveOwner(findObjectById(
        obj->getMove()->mTargetId));

    *outDamage = 0.0f;
    *outFlag = 0;
    std::memset(actor->mStatusIds, 0, sizeof(actor->mStatusIds));

    if (action == nullptr) return;
    if (subObj == nullptr) return;

    // The value is already known.
    if (actor->mFlags & 0x20000) {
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
    action->updateStats(0);
    for (s32 i = 0; i < 3; i++) {
        cf::CfObjectActor* player = MapFx_ResolveOwner(cf::CfGameManager::getPlayer(i));
        if (player != nullptr && player != action) {
            player->updateStats(0);
        }
    }
    obj->updateStats(0);
    action->updateStats(0);

    actor->mMove.mFlags[1].flags &= ~0x1000;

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
        slot->mFlags[1].flags |= 0x44000000;
        cf::CBattleManager::spInstance->dispatchBattleAI((cf::CfObjectActor*)obj, action, slot);
        slot->mFlags[1].flags &= ~0x04000000;

        if (obj->getMoveIndex() == 0) {
            // The first hit gives the values to show, the others only add their flags.
            actor->mMove = *obj->getMove();
        } else {
            u32 fl = obj->getMove()->mFlags[0].flags;
            if (fl & 0x80000000) {
                actor->mMove.mFlags[0].flags |= fl;
            } else {
                actor->mMove.mFlags[1].flags |= fl;
            }
        }

        *(&actor->items[obj->getMoveIndex()]) =
            *slot;

        if (slot->mFlags[1].flags & 0x1000) {
            actor->mStatusIds[0] = 0;
            actor->mMove.mFlags[1].flags |= 0x40001000;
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
    u32 sid;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
        target->clearTimedStatuses();
        return;
    }

    {
        cf::CObjectState* holder4 = target->mObjectState;
        sid = *holder4->getStateData();
        if (testActorStatus(target, &sid, 0x02000000)) return;
    }

    target->resetBattleValues();

    if (attacker != nullptr && (target->mKindFlags & cf::CfObject::KIND_ENE)) {
        _reslist_node<cf::CfObjectActor*>* s = mActorList1.mStartNodePtr;
        _reslist_node<cf::CfObjectActor*>* c;
        for (c = s->mNext; c != s && c->mItem != target; c = c->mNext) {}
        if (c == s) {
            registerBattleActor(target);
        }
    }

    if (attacker == nullptr) {
        s32 subId = target->CObjectParam_getTargetId();
        attacker = MapFx_ResolveOwner(findObjectById(subId));
    }

    if (attacker != nullptr &&
        (attacker->mKindFlags & cf::CfObject::KIND_PC) &&
        (target->mKindFlags & cf::CfObject::KIND_ENE)) {
        if (!(target->mActorFlags & 0x04000000)) {
            // Every character's arts.
            for (s32 i = 1; i <= 8; i++) {
                s32 flag = (move != nullptr)
                    ? (s32)((move->mFlags[0].flags >> 14) & 1)
                    : 0;
                cf::CtrlObjectParamEntry* arts = CtrlObjectParam_GetCharEntry(i);
                arts->runPartyArtsFlow(
                    (target)->getExp(),
                    (target)->getAp(),
                    (target)->getLevel(), flag, 0, 0);
            }
        }

        {
            _reslist_node<cf::CfObjectActor*>* cur;
            s32 cnt = 0;
            _reslist_node<cf::CfObjectActor*>* sentinel = mActorList3.mStartNodePtr;
            for (cur = sentinel->mNext; cur != sentinel; cur = cur->mNext) { cnt++; }
            if (cnt <= 1) {
                CCharVoiceMan_FlagBattleActiveVoice();
                SysWinLog_PollBattleStart();
                cf::CHelpManager::sInstance->dispatchScenarioHelp();
            } else if (attacker->mKindFlags & cf::CfObject::KIND_PC) {
                CfEnumListHolder holder;
                holder.get()->startEnumObjects(0x20, 0x800);

                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* obj = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                    cf::CfObjectActor* listActor = obj;
                    if (obj == attacker) {
                        if ((obj)->getStatusTable() &&
                            (obj)->getStatusTable()->QuerySumMaxFloat(0x35, &out14, &out10, &out0c) &&
                            ml::math::mtRand(100) < out10) {
                            // Skill 0x35 gives the whole party this effect.
                            std::memset(&ev, 0, sizeof(ev));
                            ev.mValue = out14;
                            ev.mTimeLeft = out0c;
                            ev.mId = 2;
                            for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                                cf::CfObjectActor* sub = MapFx_ResolveOwner(holder.get()->getObjectAt(j));
                                ev.mGiverId = sub->mObjectId;
                                ev.mSourceKey = 0x35;
                                ev.mSource = 0x1000;
                                ev.mFlags |= 0x1800;
                                cf::CBattleManager::spInstance->func_800EC918(0, sub, &ev, 0);
                                BtlDmg_FilterNotifyDamage(sub->mObjectId, 0x35, 9);
                            }
                        }
                    }
                    if (listActor != attacker) {
                        if (listActor->getStatusTable() &&
                            listActor->getStatusTable()->QuerySumFloat(0x13, &out14, &out0c)) {
                            // Skill 0x13 answers a victory of someone else.
                            std::memset(&ev, 0, sizeof(ev));
                            ev.mValue = out14;
                            ev.mTimeLeft = out0c;
                            ev.mId = 0x5A;
                            ev.mGiverId = listActor->mObjectId;
                            ev.mSourceKey = 0x13;
                            ev.mSource = 0x1000;
                            ev.mFlags |= 0x1800;
                            cf::CBattleManager::spInstance->func_800EC918(0, listActor, &ev, 0);
                            BtlDmg_FilterNotifyDamage(listActor->mObjectId, 0x13, 9);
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

    CCharVoiceMan_TriggerBattleOrPlainVoice(target);
    target->dispatchItemLoad(0x2000000);
}

// Adds hate against the target (three kinds) to every living actor of the other side.
// With checkId only actors that aim at `id` get it.
void cf::CBattleManager::broadcastBattleDamage(cf::CfObjectActor* target, s32 arg2, s32 arg3, s32 arg4, s32 checkId, u32 id) {
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000)) {
        return;
    }

    if (target->isStatusActive(0x101)) {
        if (arg2 != 0) arg2 = 1;
        if (arg3 != 0) arg3 = 1;
        if (arg4 != 0) arg4 = 1;
    }

    if (target->mKindFlags & cf::CfObject::KIND_PC) {
        for (reslist<cf::CfObjectActor*>::iterator it = mActorList3.begin();
             it != mActorList3.end(); ++it) {
            cf::CfObjectActor* obj = *it;
            if (obj != target && obj->isDead() == 0) {
                if (checkId == 1) {
                    u32 targetId = obj->CObjectParam_getTargetId();
                    if (targetId == id) {
                        obj->addHate(target, (f32)arg2, (f32)arg3, (f32)arg4);
                    }
                } else {
                    obj->addHate(target, (f32)arg2, (f32)arg3, (f32)arg4);
                }
            }
        }
    } else {
        for (reslist<cf::CfObjectActor*>::iterator it = mActorList2.begin();
             it != mActorList2.end(); ++it) {
            cf::CfObjectActor* obj = *it;
            if (obj != target && obj->isDead() == 0) {
                if (checkId == 1) {
                    u32 targetId = obj->CObjectParam_getTargetId();
                    if (targetId == id) {
                        obj->addHate(target, (f32)arg2, (f32)arg3, (f32)arg4);
                    }
                } else {
                    obj->addHate(target, (f32)arg2, (f32)arg3, (f32)arg4);
                }
            }
        }
    }
}

// Makes the other side forget its hate against the actor.
void cf::CBattleManager::sendActorEvent(cf::CfObjectActor* arg1) {
    if (arg1 == nullptr) return;

    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000)) return;

    if (arg1->mKindFlags & cf::CfObject::KIND_PC) {
        for (reslist<cf::CfObjectActor*>::iterator it = mActorList3.begin(); it != mActorList3.end(); ++it) {
            cf::CfObjectActor* actor = *it;
            if (actor != arg1) {
                actor->clearHate(arg1->mObjectId);
            }
        }
    } else {
        for (reslist<cf::CfObjectActor*>::iterator it = mActorList2.begin(); it != mActorList2.end(); ++it) {
            cf::CfObjectActor* actor = *it;
            if (actor != arg1) {
                actor->clearHate(arg1->mObjectId);
            }
        }
    }
}

// First actor in the battle, or null.
cf::CfObjectActor* cf::CBattleManager::getFirstActor() {
    if (mActorList1.empty()) return nullptr;
    return mActorList1.mStartNodePtr->mNext->mItem;
}

// The actor in the battle after the one given, or null.
cf::CfObjectActor* cf::CBattleManager::getNextActor(CfObject* obj) {
    if (obj == nullptr) return nullptr;

    _reslist_node<CfObjectActor*>* sentinel = mActorList1.mStartNodePtr;
    _reslist_node<CfObjectActor*>* cur = sentinel->mNext;
    while (cur != sentinel && static_cast<CfObject*>(cur->mItem) != obj)
        cur = cur->mNext;
    if (cur != sentinel) {
        _reslist_node<CfObjectActor*>* next = cur->mNext;
        if (next != sentinel) return next->mItem;
    }
    return nullptr;
}

int cf::CBattleManager::CBattleMan_TickVision(cf::CfObjectActor* obj, cf::CActorMove* move) {
    return mVision.tryEngageVisionCutscene(obj, move);
}

int cf::CBattleManager::CBattleMan_QueryVision(cf::CfObjectActor* obj, cf::CfObjectActor* obj2) {
    if (cf::CBattleManager::spInstance != nullptr) {
        return mVision.setupVisionEngagement(obj, obj2);
    }
    return 0;
}

cf::CVisionSub* cf::CBattleManager::CBattleMan_FetchVisionObj() {
    return cf::CBattleManager::spInstance ? mVision.getActiveSub() : 0;
}

void cf::CBattleManager::CBattleMan_SetTimers(float a, float b, unsigned long c) {
    unk88 = b;
    unk8C = c;
    unk90 = a;
    refreshBattleActors(a, c);
}

void cf::CBattleManager::CBattleMan_ResetTimer() {
    unk88 = 0.0f;
    refreshBattleActors(1.0f, unk8C);
}

void cf::CBattleManager::refreshBattleActors(f32 value, int flags) {
    if (flags & 0x8) {
        gmScene->setTimeScale(value);
    }

    CfEnumListHolder h1;
    {
        CfEnumListHolder h2;

        if (flags & 0x1) {
            h1.get()->startEnumObjects(0x408, 0);
            for (u32 i = 0; i < h1.get()->mObjList.mCount; i++) {
                cf::CfObject* o = (cf::CfObject*)h1.get()->getObjectAt(i);
                cf::CfObjectModel* c = dynamic_cast<cf::CfObjectModel*>(o);
                (c)->setActSpeed((float)value);
            }
        }

        if (flags & 0x2) {
            h1.get()->startEnumObjects((0x40 << 16) + 0x320, 1);
            h2.get()->startEnumObjects(0x80000, 0);
            for (u32 i = 0; i < h1.get()->mObjList.mCount; i++) {
                cf::CfObject* o = (cf::CfObject*)h1.get()->getObjectAt(i);
                cf::CfObjectModel* actorObj = dynamic_cast<cf::CfObjectModel*>(o);
                (actorObj)->setActSpeed((float)value);
                for (u32 j = 0; j < h2.get()->mObjList.mCount; j++) {
                    cf::CfObject* o2 = (cf::CfObject*)h2.get()->getObjectAt(j);
                    cf::CfObjectEff* typeObj = dynamic_cast<cf::CfObjectEff*>(o2);
                    if (typeObj->mCaster == actorObj)
                        typeObj->setActSpeed((float)value);
                    cf::CfObjectActor* a = MapFx_ResolveOwner(findObjectById((s32)(uintptr_t)actorObj));
                    if (a != nullptr) {
                        u32 b = a->mPartnerId;
                        if (b != 0) {
                            cf::CfObjectMove* c = static_cast<cf::CfObjectMove*>(MapFx_ResolveOwner(findObjectById((s32)(uintptr_t)b)));
                            if (typeObj->mCaster == c)
                                typeObj->setActSpeed((float)value);
                        }
                    }
                }
            }
        }

        if (flags & 0x10) {
            getEffectTask()->field_0x6C = value;
        }

        if (flags & 0x20) {
            h1.get()->startEnumObjects(0x80000, 0);
            for (u32 i = 0; i < h1.get()->mObjList.mCount; i++) {
                cf::CfObject* o = (cf::CfObject*)h1.get()->getObjectAt(i);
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

        if (flags & 0x40) {
            h1.get()->startEnumObjects(0x80000, 0);
            for (u32 i = 0; i < h1.get()->mObjList.mCount; i++) {
                cf::CfObject* o = (cf::CfObject*)h1.get()->getObjectAt(i);
                cf::CfObjectEff* typeObj = dynamic_cast<cf::CfObjectEff*>(o);
                int t = typeObj->mDataIndex;
                if ((u32)(t - 0xA1) <= 3 || (u32)(t - 0xC0) <= 2 || t == 0xB8)
                    typeObj->setActSpeed((float)value);
            }
        }

        if (flags & 0x4) {
            cf::CVisionSub* vision;
            if (cf::CBattleManager::spInstance != 0) {
                vision = mVision.getActiveSub();
            } else {
                vision = nullptr;
            }
            if (vision != nullptr) {
                cf::CfObjectActor* ownerA = MapFx_ResolveOwner(findObjectById(vision->mActorId));
                cf::CfObjectActor* ownerB = MapFx_ResolveOwner(findObjectById(vision->mTargetId));
                ownerA->setActSpeed((float)value);
                ownerB->setActSpeed((float)value);
                h2.get()->startEnumObjects(0x80000, 0);
                for (u32 i = 0; i < h2.get()->mObjList.mCount; i++) {
                    cf::CfObjectEff* typeObj = dynamic_cast<cf::CfObjectEff*>(static_cast<cf::CfObject*>(h2.get()->getObjectAt(i)));
                    // Effects that belong to one of the vision's two actors.
                    if (typeObj->mCaster == static_cast<cf::CfObjectMove*>(ownerA) ||
                        typeObj->mCaster == static_cast<cf::CfObjectMove*>(ownerB))
                        typeObj->setActSpeed((float)value);
                    if (ownerA != nullptr) {
                        u32 b = ownerA->mPartnerId;
                        if (b != 0) {
                            cf::CfObjectMove* c = static_cast<cf::CfObjectMove*>(MapFx_ResolveOwner(findObjectById((s32)(uintptr_t)b)));
                            if (typeObj->mCaster == c)
                                typeObj->setActSpeed((float)value);
                        }
                    }
                }
            }
        }
    }
}

void cf::CBattleManager::CBattleMan_EmitVisionEvent(cf::CfObjectEff* effect) {
    mVision.detachVisionEffect(effect);
}

void cf::CBattleManager::fireActorEvent918(cf::CfObjectActor* actor, cf::CBattleStateEntry* event, u32 id, u32 arg) {
    event->mGiverId = actor->mObjectId;
    event->mSourceKey = id;
    event->mSource = 0x1000;
    event->mFlags |= 0x1800;
    cf::CBattleManager::spInstance->func_800EC918(0, actor, event, 0);
    if (id != 0) {
        BtlDmg_FilterNotifyDamage(actor->mObjectId, id, 9);
    }
}

// name-guess: raises the value of a battle event by a percentage.
static inline void raiseEventValue(cf::CBattleStateEntry* evt, s32 percent) {
    evt->mValue = (s32)(((f32)evt->mValue / 100.0f) * (f32)percent + (f32)evt->mValue);
}

// name-guess: a status with a chance to ward a battle event off: the move's own roll decides,
// or a new one when there is no move.
static inline bool rollStatusGuard(cf::CfObjectActor* actor, u32 id, cf::CActorMove* move) {
    cf::CBattleStateEntry* entry = actor->findStatusEntry(id);
    s32 roll = move != nullptr ? move->mRolls[12] : ml::math::mtRand(100);
    return roll < entry->mValue;
}

// Checks whether a battle event of a move takes hold of actorB, and works out the values
// that depend on both actors. Sets the resisted or immune flag of the move when it does
// not. The three ways out at the end stay gotos: the results are shared tails in retail,
// and neither returns nor an inlined check give that.
s32 cf::CBattleManager::emitBattleMoveEvents(cf::CfObjectActor* actorA, cf::CfObjectActor* actorB, cf::CBattleStateEntry* evt, cf::CActorMove* stat) {
    cf::CActorStats* a224 = actorA->getCurrentStats();
    actorB->getCurrentStats();

    cf::CAttackParam* subObj = (cf::CAttackParam*)evt->mSourceKey;
    if (subObj == nullptr && stat != nullptr) {
        subObj = stat->mArts;
    }
    if (stat != nullptr) {
        evt->mMoveSerial = stat->mSerial;
    }

    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000)) return 0;

    if (actorB->isDead()) return 0;
    if (stat != nullptr && (stat->mFlags[1].flags & 0x1000)) return 0;

    if (actorB->hasAntiState((evt->mId))) goto fail_1000;

    if (actorB->hasResiState((evt->mId))) {
        // Resistance: a fixed chance, for break (18) by the target's size.
        s32 threshold = 50;
        if (evt->mId == 18) {
            s32 type = actorB->mSize;
            if (type == 1) threshold = 20;
            if (type == 2) threshold -= 20;
            if (type == 3) threshold += 20;
            if (type == 4) threshold += 50;
            if (type == 5) threshold += 50;
            if (actorB->mActorFlags & 0x100) threshold += 30;
            if (mChain.isBattleType()) threshold = 0;
        }
        if (stat != nullptr) {
            if ((s32)stat->mRolls[11] % 100 < threshold) goto fail_10;
        } else {
            if (ml::math::mtRand(100) < threshold) return 0;
        }
    }

    // Status 39 guards against debuffs by chance.
    if (actorB->isStatusActive(39) != nullptr) {
        if (actorB != actorA || evt->mId != 17) {
            if (isBattleEventKind1(evt->mId)) {
                cf::CBattleStateEntry* e = actorB->findStatusEntry(39);
                if (e != nullptr) {
                    s32 roll = stat != nullptr ? stat->mRolls[12] : ml::math::mtRand(100);
                    if (roll < e->mValue) goto fail_10;
                }
            }
        }
    }

    // Status 206 guards against arts up to its level.
    if (actorB->isStatusActive(206) != nullptr) {
        if (stat != nullptr && (stat->mFlags[1].flags & 0x800)) {
            if (isBattleStatusKind1(evt->mId)) {
                cf::CBattleStateEntry* e = actorB->findTopStatusEntry(206);
                if (e->mValue >= subObj->getArtsLevel()) {
                    stat->mFlags[0].flags |= 0x80002000;
                    goto fail_10;
                }
            }
        }
    }

    // Resistance against the kind of status.
    {
        int sel = classifyBattleCommand(evt->mId);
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
    case 17:
        if (actorB->isStatusActive(34) != nullptr) {
            if (actorB != actorA) {
                cf::CBattleStateEntry* e = actorB->findStatusEntry(34);
                s32 roll = stat != nullptr ? stat->mRolls[12] : ml::math::mtRand(100);
                if (roll < e->mValue) goto fail_10;
            }
        }
        break;

    case 4:
        if (actorB->isStatusActive(21) != nullptr && rollStatusGuard(actorB, 21, stat)) goto fail_10;
        break;

    case 5:
        break;

    case 9:
        if (actorB->isStatusActive(26) != nullptr && rollStatusGuard(actorB, 26, stat)) goto fail_10;
        break;

    case 6:
        if (actorB->isStatusActive(23) != nullptr && rollStatusGuard(actorB, 23, stat)) goto fail_10;
        break;

    case 7:
        if (actorB->isStatusActive(24) != nullptr && rollStatusGuard(actorB, 24, stat)) goto fail_10;
        break;

    case 8:
        break;

    case 10:
        break;

    case 19:
        if (actorB->isStatusActive(36) != nullptr && rollStatusGuard(actorB, 36, stat)) goto fail_10;
        break;

    case 11:
        if (actorB->isStatusActive(28) != nullptr && rollStatusGuard(actorB, 28, stat)) goto fail_10;
        break;

    case 12:
        if (actorB->isStatusActive(29) != nullptr && rollStatusGuard(actorB, 29, stat)) goto fail_10;
        break;

    // Topple if the target can be toppled, otherwise event 6.
    case 227: {
        if (((u32)actorA & 3) != 0) break;
        if ((u32)actorA < 0x80000000u) break;
        if ((u32)actorA >= 0x93800000u) break;
        if (((u32)actorB & 3) != 0) break;
        if ((u32)actorB < 0x80000000u) break;
        if ((u32)actorB >= 0x93800000u) break;

        cf::CActorMove* a298 = actorA->getMove();
        u32 brk = 0;
        if (*actorB->getDownGuard() == 7) brk = 1;
        s32 d = actorB->getLevel() - actorA->getLevel();
        if (d > 10) brk = 1;

        if (brk == 0 && !hasStatus(actorB, 0x802) &&
            actorB->isStatusActive(50) == nullptr) {
            // Chance by the target's size and the art's level.
            f32 power = 0.0f;
            s32 type = actorB->mSize;
            if (type == 1) power = 75.0f;
            else if (type == 2) power = 50.0f;
            else if (type == 3) power = 25.0f;
            else if (type == 4) power = 15.0f;
            else if (type == 5) power = 10.0f;
            else if (type == 6) power = 0.0f;
            cf::CAttackParam* sub = a298->mArts;
            if (((u32)sub & 3) == 0 && (u32)sub >= 0x80000000u && (u32)sub < 0x93800000u) {
                power += 2.5f * (f32)sub->getArtsLevel();
            }
            s32 roll = IsValidPtr(stat) ? stat->mRolls[12] : ml::math::mtRand(100);
            if ((s32)power <= roll) brk = 1;
        } else {
            brk = 1;
        }

        cf::CBattleStateEntry buf = *evt;
        buf.mId = 16;
        buf.mTimeLeft = (f32)evt->mValue;
        buf.mValue = 3;

        if (brk) {
            buf.mId = 6;
            if (!emitBattleMoveEvents(actorA, actorB, &buf, stat)) goto fail_10;
        } else {
            buf.mFlags |= 0x800;
            if (emitBattleMoveEvents(actorA, actorB, &buf, stat) == 0) {
                buf.mFlags &= ~0x800;
                buf.mId = 6;
                if (!emitBattleMoveEvents(actorA, actorB, &buf, stat)) goto fail_10;
            }
        }
        break;
    }

    // Topple: needs a broken target.
    case 16: {
        if (hasStatus(actorB, 0xA)) {
            if (actorB->getMove()->mFlags[1].flags & 0x08000000) goto fail;
        }
        if (actorB->mKindFlags & cf::CfObject::KIND_PC) {
            if (mActorList3.size() == 0) goto fail;
        }
        if (actorA != nullptr) {
            cf::CActorMove* tgt = stat != nullptr ? stat : actorA->getMove();
            if (tgt->mFlags[0].flags & 4) goto fail;
            if (tgt->mFlags[0].flags & 2) goto fail;
            if (hasStatus(actorB, 0x802)) goto fail;
            if (!(evt->mValue & 4)) {
                u32 r = 0;
                if (*actorB->getDownGuard() & 8) r = 1;
                if (actorB->isStatusActive(58) != nullptr) r = 1;
                if (actorB->isStatusActive(50) != nullptr) r = 1;
                if (r) goto fail_1000;
            }
            u32 r = 0;
            if (!(evt->mValue & 5)) {
                if (actorB->isStatusActive(33) != nullptr && rollStatusGuard(actorB, 33, stat)) r = 1;
                if (actorB->mActorFlags & 0x80) {
                    if (!(tgt->mFlags[0].flags & 0x4000)) r = 1;
                }
            }
            if (!(evt->mValue & 6)) {
                if (actorB->isStatusActive(18) == nullptr &&
                    actorB->isStatusActive(16) == nullptr &&
                    (actorB->mKindFlags & cf::CfObject::KIND_ENE)) r = 1;
                if (r) goto fail_10;
            }
        } else {
            if (hasStatus(actorB, 0x802)) goto fail;
            if (!(evt->mValue & 4)) {
                u32 r = 0;
                if (*actorB->getDownGuard() & 8) r = 1;
                if (actorB->isStatusActive(58) != nullptr) r = 1;
                if (actorB->isStatusActive(50) != nullptr) r = 1;
                if (r) goto fail_1000;
            }
            u32 r = 0;
            if (!(evt->mValue & 5)) {
                if (actorB->isStatusActive(33) != nullptr && rollStatusGuard(actorB, 33, stat)) goto fail_10;
            }
            if (!(evt->mValue & 6)) {
                if (actorB->isStatusActive(18) == nullptr &&
                    actorB->isStatusActive(16) == nullptr &&
                    (actorB->mKindFlags & cf::CfObject::KIND_ENE)) r = 1;
                if (r) goto fail_10;
            }
        }
        evt->mSourceKey = 0;
        evt->mGiverId = 0;
        break;
    }

    // Daze: needs a toppled target.
    case 15: {
        if (hasStatus(actorB, 0xA)) {
            if (actorB->getMove()->mFlags[1].flags & 0x08000000) goto fail;
        }
        if (actorB->mKindFlags & cf::CfObject::KIND_PC) {
            if (mActorList3.size() == 0) goto fail;
        }
        if (actorA != nullptr) {
            cf::CActorMove* tgt = stat != nullptr ? stat : actorA->getMove();
            if (tgt->mFlags[0].flags & 4) goto fail;
            if (tgt->mFlags[0].flags & 2) goto fail;
            if (hasStatus(actorB, 0x802)) goto fail;
            if (!(evt->mFlags & 0x80)) {
                if (!(evt->mValue & 4)) {
                    u32 r = 0;
                    if (*actorB->getFaintGuard() & 8) r = 1;
                    if (actorB->isStatusActive(59) != nullptr) r = 1;
                    if (actorB->isStatusActive(50) != nullptr) r = 1;
                    if (r) goto fail_10;
                }
                u32 r = 0;
                if (!(evt->mValue & 5)) {
                    if (actorB->isStatusActive(32) != nullptr && rollStatusGuard(actorB, 32, stat)) r = 1;
                    if (actorB->mActorFlags & 0x80) {
                        if (!(tgt->mFlags[0].flags & 0x4000)) r = 1;
                    }
                }
                if (!(evt->mValue & 6)) {
                    if (actorB->isStatusActive(16) == nullptr && (actorB->mKindFlags & cf::CfObject::KIND_ENE)) r = 1;
                    if (r) goto fail_10;
                }
                // Skills that lengthen or shorten the daze.
                if (actorA->isStatusActive(154) != nullptr) {
                    s32 v = actorA->findStatusEntry(154)->mValue;
                    f32 ratio = (f32)v / 100.0f;
                    evt->mTimeLeft = evt->mTimeLeft * (1.0f + ratio);
                } else if (actorA->isStatusActive(155) != nullptr) {
                    s32 v = actorA->findStatusEntry(155)->mValue;
                    f32 ratio = (f32)v / 100.0f;
                    evt->mTimeLeft = evt->mTimeLeft / (1.0f + ratio);
                }
            }
        } else {
            if (hasStatus(actorB, 0x802)) goto fail;
            if (actorB->isStatusActive(50) != nullptr) goto fail;
            if (!(evt->mFlags & 0x80)) {
                if (!(evt->mValue & 4)) {
                    u32 r = 0;
                    if (*actorB->getFaintGuard() & 8) r = 1;
                    if (actorB->isStatusActive(59) != nullptr) r = 1;
                    if (actorB->isStatusActive(50) != nullptr) r = 1;
                    if (r) goto fail_10;
                }
                u32 r = 0;
                if (!(evt->mValue & 5)) {
                    if (actorB->isStatusActive(32) != nullptr && rollStatusGuard(actorB, 32, stat)) r = 1;
                }
                if (!(evt->mValue & 6)) {
                    if (actorB->isStatusActive(16) == nullptr && (actorB->mKindFlags & cf::CfObject::KIND_ENE)) r = 1;
                    if (r) goto fail_10;
                }
            }
        }
        evt->mSourceKey = 0;
        evt->mGiverId = 0;
        break;
    }

    case 18:
        break;

    case 102:
        if (actorB->isStatusActive(134) != nullptr) {
            if (actorB->findStatusEntry(134)->mValue >= 100) goto fail_10;
        }
        break;
    case 103:
        if (actorB->isStatusActive(136) != nullptr) {
            if (actorB->findStatusEntry(136)->mValue >= 100) goto fail_10;
        }
        break;
    case 104:
        if (actorB->isStatusActive(138) != nullptr) {
            if (actorB->findStatusEntry(138)->mValue >= 100) goto fail_10;
        }
        break;
    case 105:
        if (actorB->isStatusActive(140) != nullptr) {
            if (actorB->findStatusEntry(140)->mValue >= 100) goto fail_10;
        }
        break;

    case 82:
        if (actorB->getStatusTable() != nullptr) {
            if (actorB->getStatusTable()->TestBit(0x7B)) goto fail_10;
            if (actorB->getStatusTable()->TestBit(0x66)) goto fail_10;
        }
        break;

    case 84:
        if (actorB->getStatusTable() != nullptr) {
            if (actorB->getStatusTable()->TestBit(0x7D)) goto fail_10;
            if (actorB->getStatusTable()->TestBit(0x66)) goto fail_10;
        }
        break;

    case 83:
    case 87:
        if (actorB->getStatusTable() != nullptr) {
            if (actorB->getStatusTable()->TestBit(0x66)) goto fail_10;
        }
        break;

    case 60:
    case 61:
        if (actorB->getStatusTable() != nullptr) {
            if (actorB->getStatusTable()->TestBit(0x66)) goto fail_10;
        }
        break;

    // Instant defeat by chance.
    case 220:
        if (actorB->isStatusActive(38) != nullptr && rollStatusGuard(actorB, 38, stat)) goto fail_10;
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
            stat->mFlags[0].flags |= 0x90000000;
            actorB->isStatusActive(252);
            actorB->isStatusActive(256);
        }
        break;

    // A random amount.
    case 223: {
        if (stat == nullptr) break;
        s32 span = evt->mValue2 - evt->mValue + 1;
        s32 base = evt->mValue + ((s32)stat->mRolls[11] % span);
        stat->mAddedDamage = (f32)base;
        base *= stat->mDamageRate + calcBattleDamage(actorA, actorA, stat);
        stat->unk64 = (f32)base;
        break;
    }

    // A share of the target's hit points.
    case 224: {
        if (stat == nullptr) break;
        s32 base = subObj->getStatusValue();
        base = (s32)(0.01f * ((f32)base * actorB->getMaxHp()));
        stat->mAddedDamage = (f32)base;
        base *= stat->mDamageRate + calcBattleDamage(actorA, actorA, stat);
        stat->unk64 = (f32)base;
        break;
    }

    // Damage that goes against the target at once.
    case 213:
    case 263: {
        if (stat == nullptr) break;
        s16 mult = a224->atkEth;
        f32 scaled = 0.01f * (f32)(s32)stat->mRolls[0];
        s32 v1 = subObj->getRate(0);
        s32 v2 = subObj->getRate(1);
        f32 power = scaled * (f32)(v2 - v1);
        f64 rnd = power > 0.0f ? 0.5 : -0.5;
        f32 rounded = (f32)(s32)(power + rnd);
        s32 v2b = subObj->getRate(0);
        f32 pct = 0.01f * (rounded + (f32)v2b);
        stat->mDamage = (f32)mult * pct;
        f32 dmg = calcBattleDamage(actorA, actorB, stat);
        f32 total = stat->mDamageRate + dmg;
        if (actorA->mKindFlags & cf::CfObject::KIND_PC) {
            if (actorA->mDataIndex == 5) {
                s16 bonus = subObj->mTp;
                f32 gauge = actorA->getTp();
                s32 v = (s32)(gauge + (f32)bonus);
                if (v < 0) v = 0;
                else if (v > 100) v = 100;
                total += (f32)(50 - v) / 200.0f;
            }
        }
        if (subObj->mStType == 263) {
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
                stat->mFlags[0].flags |= 0x80000200;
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
        cf::CVisionSub* vobj = cf::CBattleManager::spInstance != 0 ? mVision.getActiveSub() : nullptr;
        if (vobj != nullptr && actorA != nullptr) {
            if (actorA->mObjectId == vobj->mActorId &&
                actorB->mObjectId == vobj->mTargetId) {
                if (evt->mGroup == 0 || (evt->mFlags & 2)) {
                    if (evt->mId != 220 && isBattleStatusKind1(evt->mId)) {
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
    if (stat != nullptr) stat->mFlags[0].flags |= 0x80000010;
    return 0;

fail_1000:
    // Immune.
    if (stat != nullptr) stat->mFlags[0].flags |= 0x80001000;
    return 0;

fail:
    return 0;
}

void cf::CBattleManager::runBattleEvent(cf::CfObjectActor* accessor, cf::CBattleStateEntry* event, cf::CActorMove* target) {
    func_800EC918(0, accessor, event, target);
}
#pragma push
#pragma inline_max_size(10000)
#pragma inline_max_total_size(100000)

s32 cf::CBattleManager::func_800EC918(cf::CfObjectActor* pc, cf::CfObjectActor* acc, cf::CBattleStateEntry* evt, cf::CActorMove* tgt) {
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

    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000)) {
        return 0;
    }

    if (acc->isDead()) {
        return 0;
    }

    if (acc->mActorFlags & 0x08000000) {
        return 0;
    }

    // While the game waits for a vision only the vision's own events count.
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
        bool rejectsConfirmation = false;

        if (!mVision.isState(&cf::CVision::runVisionTierWindows)) {
            if (!mVision.isState(&cf::CVision::gateVisionByFusionParam)) {
                rejectsConfirmation = true;
            }
        }

        if (rejectsConfirmation) {
            return 0;
        }

        evt->mFlags |= 0x10;
    }

    // A new held status replaces the old one.
    if (isBattleEventKind3(evt->mId)) {
        if (evt->mGiverId == 0 || acc->mObjectId == evt->mGiverId) {
            u32 stagingId = acc->mHeldStatusId;
            if (stagingId != 0) {
                acc->clearStatusId(stagingId);
            }
        }
    }

    // Hate for the attacker.
    if (artsData != nullptr && tgt != nullptr && pc != nullptr) {
        power = CBattleMan_ApplyStatusRate(pc, tgt);

        if (evt->mGroup == 0 || (evt->mFlags & 0x2)) {
            if (isBattleStatusKind1(evt->mId)) {
                u16 artsId = artsData->mHate;
                s32 level = pc->getLevel();
                s32 product = artsId * (level + 14);
                f32 fprod = (f32)product;
                acc->addHate(pc, 0.0f, power * fprod, 0.0f);
            } else if (isBattleEventKind3(evt->mId)) {
                u16 artsId = artsData->mHate;
                s32 level = pc->getLevel();
                s32 product = artsId * (level + 14);
                s32 damage = (s32)(power * (f32)product);
                broadcastBattleDamage(pc, 0, damage, 0, 1, acc->mObjectId);
            } else if (isBattleStatusKind0(evt->mId)) {
                if (evt->mGroup == 0) {
                    u16 artsId = artsData->mHate;
                    s32 level = pc->getLevel();
                    s32 product = artsId * (level + 14);
                    s32 damage = (s32)(power * (f32)product);
                    broadcastBattleDamage(pc, 0, damage, 0, 1, acc->mObjectId);
                }
            }
        }
    }

    // Immune.
    if (acc->hasAntiState(evt->mId)) {
        return applyHitStop9(acc, evt, tgt);
    }

    // Resistance: a fixed chance, for break (18) by the target's size.
    if (acc->hasResiState(evt->mId)) {
        bool resisted = false;
        s32 resistanceChance = 0x32;

        if (evt->mId == 0x12) {
            s32 f15E4 = acc->mSize;
            if (f15E4 == 1) resistanceChance = 0x14;
            if (f15E4 == 2) resistanceChance -= 0x14;
            if (f15E4 == 3) resistanceChance += 0x14;
            if (f15E4 == 4) resistanceChance += 0x32;
            if (f15E4 == 5) resistanceChance += 0x32;

            if (acc->mActorFlags & 0x100) {
                resistanceChance += 0x1E;
            }

            if (mChain.isBattleType()) resistanceChance = 0;
        }

        if (tgt != nullptr) {
            if ((s32)tgt->mRolls[11] % 100 < resistanceChance) {
                resisted = true;
                tgt->mFlags[0].flags |= 0x80000010;
            }
        } else {
            if (ml::math::mtRand(100) < resistanceChance) resisted = true;
        }

        if (resisted) {
            return applyHitStop10(acc, evt, tgt);
        }
    }

    // Status 39 guards against debuffs by chance.
    if (acc->isStatusActive(0x27)) {
        if (!(acc == pc && evt->mId == 0x11)) {
            if (isBattleEventKind1(evt->mId)) {
                cf::CBattleStateEntry* entry27 = acc->findStatusEntry(0x27);
                if (entry27 != nullptr) {
                    s32 rollVal2;
                    if (tgt != nullptr) {
                        rollVal2 = tgt->mRolls[12];
                    } else {
                        rollVal2 = ml::math::mtRand(100);
                    }
                    s32 rate = entry27->mValue;
                    if (rollVal2 < rate) {
                        return applyHitStop10(acc, evt, tgt);
                    }
                }
            }
        }
    }

    // Status 206 guards against arts up to its level.
    if (acc->isStatusActive(0xCE) && tgt != nullptr && (tgt->mFlags[1].flags & 0x800) &&
        isBattleStatusKind1(evt->mId)) {
        cf::CBattleStateEntry* entryCE = acc->findTopStatusEntry(0xCE);
        if (entryCE->mValue >= artsData->getArtsLevel()) {
            tgt->mFlags[0].flags |= 0x80002000;
            return applyHitStop10(acc, evt, tgt);
        }
    }

    // Resistance against the kind of status.
    int sel = classifyBattleCommand(evt->mId);
    cf::CActorStats* bs = acc->getCurrentStats();
    if (resistTest(bs, 1, sel, 150)) return 0;
    if (resistTest(bs, 0, sel, 100)) {
        if (tgt != nullptr) {
            if ((s32)tgt->mRolls[10] % 100 < 50) return applyHitStop10(acc, evt, tgt);
        } else {
            if (ml::math::mtRand(100) < 50) return applyHitStop10(acc, evt, tgt);
        }
    }

    // Skill 0x75 lengthens held statuses.
    if (pc != nullptr) {
        cf::CActorParamStatusTable* statObj = pc->getStatusTable();
        if (statObj != nullptr) {
            if (isBattleEventKind3(evt->mId)) {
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
                return applyHitStop10(acc, evt, tgt);
            }
        } else {
            if (isBattleStatusKind1(evt->mId) &&
                acc->getStatusTable()->GetSum(0x7C, &stackVal2) &&
                ml::math::mtRand(100) < stackVal2) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
    }

    if (isBattleStatusKind0(evt->mId)) {
        CCharVoiceMan_EnqueueBattleEventVoice(acc, pc, tgt);
    }

    switch (evt->mId) {
    case 17: {
        // Status 0x22 guards against it by chance.
        if (acc->isStatusActive(0x22)) {
            if (acc != pc) {
                cf::CBattleStateEntry* entry22 = acc->findStatusEntry(0x22);
                s32 rollVal;
                if (tgt != nullptr) rollVal = tgt->mRolls[12];
                else rollVal = ml::math::mtRand(100);
                s32 rate = entry22->mValue;
                if (rollVal < rate) {
                    return applyHitStop10(acc, evt, tgt);
                }
            }
        }

        if (acc->isStatusActive(0x11)) {
            acc->clearStatusId(0x11);
        }

        s32 initialValue = evt->mValue;
        if (initialValue != 0) break;
        if (evt->mValue2 != 0) break;

        // The follow-up needs the event as it was.
        cf::CBattleStateEntry case17Followup = *evt;
        evt->mValue = pc->mObjectId;

        if (tgt != nullptr && (tgt->mFlags[1].flags & 1)) {
            evt->mValue2 = 1;
        }

        s32 subResult = func_800EC918(pc, acc, evt, tgt);
        if (!subResult) {
            return applyHitStop10(acc, evt, tgt);
        }

        // The target now aims at the user.
        acc->mImpl->rebindHandler(pc->mObjectId);

        cf::CfObjectMove* subIdent = static_cast<cf::CfObjectMove*>(acc);
        if (subIdent == cf::CfGameManager::getPlayer(0)) {
            Selector_GetInstance()->updateFilter(pc->mObjectId);
        }

        // And the user at the target.
        if (tgt == nullptr || !(tgt->mFlags[1].flags & 1)) {
            case17Followup.mId = 0x11;
            case17Followup.mValue = acc->mObjectId;
            case17Followup.mFlags |= 0x800;

            func_800EC918(pc, pc, &case17Followup, tgt);

            pc->mImpl->rebindHandler(acc->mObjectId);

            cf::CfObjectMove* pcSubIdent = static_cast<cf::CfObjectMove*>(pc);
            if (pcSubIdent == cf::CfGameManager::getPlayer(0)) {
                Selector_GetInstance()->updateFilter(acc->mObjectId);
            }
        }
        return 1;
    }

    case 4: {
        if (acc->isStatusActive(0x15) && rollStatusGuard(acc, 0x15, tgt)) {
            return applyHitStop10(acc, evt, tgt);
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case4Followup = *evt;
        evt->mFlags |= 2;
        case4Followup.mId = 5;
        func_800EC918(pc, acc, &case4Followup, tgt);
        break;
    }

    case 9: {
        if (acc->isStatusActive(0x1A) && rollStatusGuard(acc, 0x1A, tgt)) {
            return applyHitStop10(acc, evt, tgt);
        }
        break;
    }

    case 6: {
        if (acc->isStatusActive(0x17) && rollStatusGuard(acc, 0x17, tgt)) {
            return applyHitStop10(acc, evt, tgt);
        }
        break;
    }

    case 7: {
        if (acc->isStatusActive(0x18) && rollStatusGuard(acc, 0x18, tgt)) {
            return applyHitStop10(acc, evt, tgt);
        }
        break;
    }

    case 19: {
        if (acc->isStatusActive(0x24) && rollStatusGuard(acc, 0x24, tgt)) {
            return applyHitStop10(acc, evt, tgt);
        }
        break;
    }

    case 11: {
        if (acc->isStatusActive(0x1C) && rollStatusGuard(acc, 0x1C, tgt)) {
            return applyHitStop10(acc, evt, tgt);
        }
        break;
    }

    case 12: {
        if (acc->isStatusActive(0x1D) && rollStatusGuard(acc, 0x1D, tgt)) {
            return applyHitStop10(acc, evt, tgt);
        }
        break;
    }

    case 147: {
        if (evt->mTimeLeft == 0.0f) {
            evt->mTimeLeft = 5.0f;
        }
        break;
    }

    case 280: {
        u32 fmt = acc->mGroupId >> 4;
        u16 artsId = evt->mValue;
        CPartsChange_SubmitSpawnRequest(fmt, artsId);
        break;
    }

    case 299: {
        if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
            CfWeather_setArea(evt->mValue);
        }
        break;
    }

    case 227: {
        if (pc == nullptr) break;

        cf::CActorMove* pcStat = pc->getMove();
        s32 flag = 0;

        if (*acc->getDownGuard() == 7) flag = 1;

        s32 d = acc->getLevel() - pc->getLevel();
        if (d > 10) flag = 1;

        if (flag == 0 && !hasStatus(acc, 0x802) && !acc->isStatusActive(0x32)) {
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
        case227Event.mId = 0x10;
        case227Event.mTimeLeft = (f32)evt->mValue;
        case227Event.mValue = 3;

        if (flag) {
            case227Event.mId = 6;
            if (func_800EC918(pc, acc, &case227Event, tgt)) {
                break;
            }
            return 0;
        }

        case227Event.mFlags |= 0x2000;
        if (func_800EC918(pc, acc, &case227Event, tgt)) {
            break;
        }
        case227Event.mId = 6;
        if (func_800EC918(pc, acc, &case227Event, tgt)) {
            break;
        }
        return 0;
    }

    case 16: {
        if (hasStatus(acc, 0xA)) {
            cf::CActorMove* accStat = acc->getMove();
            if (accStat->mFlags[1].flags & 0x08000000) {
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

            if (!(targetStats->mFlags[0].flags & 0x4) && !(targetStats->mFlags[0].flags & 0x2)) {
                if (!(evt->mValue & 0x4)) {
                    // The target cannot be toppled.
                    s32 menuFlag = 0;
                    if (*acc->getDownGuard() & 0x8) menuFlag = 1;
                    if (acc->isStatusActive(0x3A)) menuFlag = 1;
                    if (acc->isStatusActive(0x32)) menuFlag = 1;
                    if (menuFlag) {
                        return applyHitStop9(acc, evt, targetStats);
                    }
                }

                // Status 0x21 guards by chance.
                s32 rollFlag = 0;
                if (!(evt->mValue & 0x5)) {
                    if (acc->isStatusActive(0x21) && rollStatusGuard(acc, 0x21, tgt)) {
                        rollFlag = 1;
                    }
                    if ((acc->mActorFlags & 0x80) &&
                        !(targetStats->mFlags[0].flags & 0x4000)) {
                        rollFlag = 1;
                    }
                }
                if (!(evt->mValue & 0x6)) {
                    if (!acc->isStatusActive(0x12) &&
                        !acc->isStatusActive(0x10)) {
                        if (acc->mKindFlags & cf::CfObject::KIND_ENE) rollFlag = 1;
                    }
                    if (rollFlag) {
                        return applyHitStop10(acc, evt, targetStats);
                    }
                }

                // Skills that lengthen or shorten the topple.
                if (pc->isStatusActive(0x9C)) {
                    cf::CBattleStateEntry* entry9C = pc->findStatusEntry(0x9C);
                    evt->mTimeLeft *= 1.0f + (f32)entry9C->mValue / 100.0f;
                } else if (pc->isStatusActive(0x9D)) {
                    cf::CBattleStateEntry* entry9D = pc->findStatusEntry(0x9D);
                    evt->mTimeLeft /= 1.0f + (f32)entry9D->mValue / 100.0f;
                }
            } else {
                return 0;
            }
        } else {
            if (!(evt->mValue & 0x4)) {
                s32 menuFlag = 0;
                if (*acc->getDownGuard() & 0x8) menuFlag = 1;
                if (acc->isStatusActive(0x3A)) menuFlag = 1;
                if (acc->isStatusActive(0x32)) menuFlag = 1;
                if (menuFlag) {
                    return applyHitStop9(acc, evt, tgt);
                }
            }

            // Status 0x21 guards by chance.
            s32 rollFlag = 0;
            if (!(evt->mValue & 0x5)) {
                if (acc->isStatusActive(0x21) && rollStatusGuard(acc, 0x21, tgt)) {
                    rollFlag = 1;
                }
            }
            if (!(evt->mValue & 0x6)) {
                if (!acc->isStatusActive(0x12) &&
                    !acc->isStatusActive(0x10)) {
                    if (acc->mKindFlags & cf::CfObject::KIND_ENE) rollFlag = 1;
                }
                if (rollFlag) {
                    return applyHitStop10(acc, evt, tgt);
                }
            }
        }

        evt->mSourceKey = 0;
        evt->mGiverId = 0;
        break;
    }

    case 15: {
        if (hasStatus(acc, 0xA)) {
            cf::CActorMove* accStat = acc->getMove();
            if (accStat->mFlags[1].flags & 0x08000000) {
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

            if (!(targetStats->mFlags[0].flags & 0x4) && !(targetStats->mFlags[0].flags & 0x2)) {
                if (!(evt->mFlags & 0x80)) {
                    if (!(evt->mValue & 0x4)) {
                        // The target cannot be dazed.
                        s32 menuFlag = 0;
                        if (*acc->getFaintGuard() & 0x8) menuFlag = 1;
                        if (acc->isStatusActive(0x3B)) menuFlag = 1;
                        if (acc->isStatusActive(0x32)) menuFlag = 1;
                        if (menuFlag) {
                            return applyHitStop9(acc, evt, targetStats);
                        }
                    }

                    // Status 0x20 guards by chance.
                    s32 rollFlag = 0;
                    if (!(evt->mValue & 0x5)) {
                        if (acc->isStatusActive(0x20) && rollStatusGuard(acc, 0x20, tgt)) {
                            rollFlag = 1;
                        }
                        if ((acc->mActorFlags & 0x80) &&
                            !(targetStats->mFlags[0].flags & 0x4000)) {
                            rollFlag = 1;
                        }
                    }
                    if (!(evt->mValue & 0x6)) {
                        if (!acc->isStatusActive(0x10)) {
                            if (acc->mKindFlags & cf::CfObject::KIND_ENE) rollFlag = 1;
                        }
                        if (rollFlag) {
                            targetStats->mFlags[0].flags |= 0x80000010;
                            return applyHitStop10(acc, evt, tgt);
                        }
                    }

                    // Skills that lengthen or shorten the daze.
                    if (pc->isStatusActive(0x9A)) {
                        cf::CBattleStateEntry* entry9A = pc->findStatusEntry(0x9A);
                        evt->mTimeLeft *= 1.0f + (f32)entry9A->mValue / 100.0f;
                    } else if (pc->isStatusActive(0x9B)) {
                        cf::CBattleStateEntry* entry9B = pc->findStatusEntry(0x9B);
                        evt->mTimeLeft /= 1.0f + (f32)entry9B->mValue / 100.0f;
                    }
                }
            } else {
                return 0;
            }
        } else {
            if (!acc->isStatusActive(0x32)) {
                if (!(evt->mFlags & 0x80)) {
                    if (!(evt->mValue & 0x4)) {
                        s32 menuFlag = 0;
                        if (*acc->getFaintGuard() & 0x8) menuFlag = 1;
                        if (acc->isStatusActive(0x3B)) menuFlag = 1;
                        if (acc->isStatusActive(0x32)) menuFlag = 1;
                        if (menuFlag) {
                            return applyHitStop9(acc, evt, tgt);
                        }
                    }

                    // Status 0x20 guards by chance.
                    s32 rollFlag = 0;
                    if (!(evt->mValue & 0x5)) {
                        if (acc->isStatusActive(0x20) && rollStatusGuard(acc, 0x20, tgt)) {
                            rollFlag = 1;
                        }
                    }
                    if (!(evt->mValue & 0x6)) {
                        if (!acc->isStatusActive(0x10)) {
                            if (acc->mKindFlags & cf::CfObject::KIND_ENE) rollFlag = 1;
                        }
                        if (rollFlag) {
                            if (tgt != nullptr) {
                                tgt->mFlags[0].flags |= 0x80000010;
                            }
                            return applyHitStop10(acc, evt, tgt);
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

    case 102: {
        if (acc->isStatusActive(0x86)) {
            cf::CBattleStateEntry* entry86 = acc->findStatusEntry(0x86);
            if (entry86->mValue >= 0x64) {
                return applyHitStop10(acc, evt, tgt);
            }
        }

        if (evt->mSource != 0x8000 && tgt != nullptr) {
            evt->mValue = (s32)((f32)evt->mValue * ((f32)roundedMoveDamage(tgt) / 100.0f));
        }

        // Skill 0x85 raises the value.
        if (pc != nullptr && pc->isStatusActive(0x85)) {
            raiseEventValue(evt, pc->findStatusEntry(0x85)->mValue);
        }
        break;
    }

    case 103: {
        if (acc->isStatusActive(0x88)) {
            cf::CBattleStateEntry* entry88 = acc->findStatusEntry(0x88);
            if (entry88->mValue >= 0x64) {
                return applyHitStop10(acc, evt, tgt);
            }
        }

        if (evt->mSource != 0x8000 && tgt != nullptr) {
            evt->mValue = (s32)((f32)evt->mValue * ((f32)roundedMoveDamage(tgt) / 100.0f));
        }

        if (pc != nullptr && pc->isStatusActive(0x87)) {
            raiseEventValue(evt, pc->findStatusEntry(0x87)->mValue);
        }
        if (pc != nullptr && pc->getStatusTable() != nullptr) {
            s32 bonus;
            if (pc->getStatusTable()->GetSum(0x80, &bonus)) {
                evt->mTimeLeft += (f32)bonus;
            }
        }
        break;
    }

    case 104: {
        if (acc->isStatusActive(0x8A)) {
            cf::CBattleStateEntry* entry8A = acc->findStatusEntry(0x8A);
            if (entry8A->mValue >= 0x64) {
                return applyHitStop10(acc, evt, tgt);
            }
        }

        if (evt->mSource != 0x8000 && tgt != nullptr) {
            evt->mValue = (s32)((f32)evt->mValue * ((f32)roundedMoveDamage(tgt) / 100.0f));
        }

        if (pc != nullptr && pc->isStatusActive(0x89)) {
            raiseEventValue(evt, pc->findStatusEntry(0x89)->mValue);
        }
        if (pc != nullptr && pc->getStatusTable() != nullptr) {
            s32 bonus;
            if (pc->getStatusTable()->GetSum(0x7F, &bonus)) {
                evt->mTimeLeft += (f32)bonus;
            }
        }
        break;
    }

    case 105: {
        if (acc->isStatusActive(0x8C)) {
            cf::CBattleStateEntry* entry8C = acc->findStatusEntry(0x8C);
            if (entry8C->mValue >= 0x64) {
                return applyHitStop10(acc, evt, tgt);
            }
        }

        if (evt->mSource != 0x8000 && tgt != nullptr) {
            evt->mValue = (s32)((f32)evt->mValue * ((f32)roundedMoveDamage(tgt) / 100.0f));
        }

        if (pc != nullptr && pc->isStatusActive(0x8B)) {
            raiseEventValue(evt, pc->findStatusEntry(0x8B)->mValue);
        }
        if (pc != nullptr && pc->getStatusTable() != nullptr) {
            s32 bonus;
            if (pc->getStatusTable()->GetSum(0x81, &bonus)) {
                evt->mTimeLeft += (f32)bonus;
            }
        }
        break;
    }

    case 106: {
        if (pc != nullptr && pc->isStatusActive(0x4E)) {
            raiseEventValue(evt, pc->findStatusEntry(0x4E)->mValue);
        }
        break;
    }

    case 51: {
        if (artsData != nullptr) {
            evt->mValue2 = artsData->getStatusValue() * 10;
        } else {
            // A share of the hit points.
            evt->mValue2 = (s32)((f32)evt->mValue / 100.0f *
                                 acc->getMaxHp());
        }
        break;
    }

    case 206: {
        if (evt->mValue != 0) break;
        if (artsData != nullptr) {
            evt->mValue = artsData->getArtsLevel();
        }
        break;
    }

    case 54: {
        if (artsData != nullptr) {
            evt->mValue2 += artsData->getArtsLevel() - 1;
        }
        break;
    }

    case 82: {
        if (acc->getStatusTable() != nullptr) {
            if (acc->getStatusTable()->TestBit(0x7B)) {
                return applyHitStop10(acc, evt, tgt);
            }
            if (acc->getStatusTable()->TestBit(0x66)) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;
    }

    case 84: {
        if (acc->getStatusTable() != nullptr) {
            if (acc->getStatusTable()->TestBit(0x7D)) {
                return applyHitStop10(acc, evt, tgt);
            }
            if (acc->getStatusTable()->TestBit(0x66)) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;
    }

    case 83:
    case 87: {
        if (acc->getStatusTable() != nullptr) {
            if (acc->getStatusTable()->TestBit(0x66)) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;
    }

    case 60:

    case 61: {
        if (acc->getStatusTable() != nullptr) {
            if (acc->getStatusTable()->TestBit(0x66)) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;
    }

    case 197: {
        if (acc != nullptr &&
            acc->isDead() == 0) {
            f32 factor = 100.0f * CBattleMan_ApplyStatusRate(pc, tgt);
            evt->mValue = (s32)((f32)evt->mValue * factor);
            evt->mValue2 = (s32)((f32)evt->mValue2 * factor);
            evt->mValue3 = (s32)((f32)evt->mValue3 * factor);
        }
        break;
    }

    case 198: {
        f32 factor = 100.0f * CBattleMan_ApplyStatusRate(pc, tgt);
        evt->mValue = (s32)((f32)evt->mValue * factor);
        evt->mValue2 = (s32)((f32)evt->mValue2 * factor);
        evt->mValue3 = (s32)((f32)evt->mValue3 * factor);
        break;
    }

    case 212: {
        if (evt->mValue != 0) {
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(0x80000000, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actorAcc = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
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

    case 213:
    case 263: {
        if (acc->isDead() != 0) break;
        if (acc->isStatusActive(0x120)) break;

        s32 dmgBase = evt->mValue;
        if (evt->mSource == 0x8000) {
            dmgBase *= calcBattleDamage(pc, acc, tgt);
        }

        f32 statusRate = CBattleMan_ApplyStatusRate(pc, tgt);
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
            broadcastBattleDamage(pc, (s32)(1.25f * (f32)dmgBase * statusRate), prod, 0, 1, objId);
        }

        acc->takeDamageValue((f32)dmgBase, tgt->mFlags[0].flags);
        break;
    }

    case 214: {
        if (acc->isDead() != 0) {
            cf::CfObjectMove* obj = acc;
            bindIndexedEffect(0x4C, obj);

            s32 scaleInt = (s32)acc->getMaxHp();
            acc->revive(0);

            BtlDmg_SetDamageType(cf::DAMAGE_TYPE_RECOVERY);
            BtlDmg_SetDamageDir(0);
            BtlDmg_NotifyDamage(acc->mObjectId, scaleInt);
        }
        break;
    }

    case 215: {
        if (acc->isDead() != 0) break;

        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case215Event = *evt;
        evt->mFlags |= 2;

        for (s32 i = 0; i < 0x20; i++) {
            cf::CBattleStateEntry* evt2 = acc->getDebuffEntry(i);
            if (isBattleEventKind3(evt2->mGroup) == 0 &&
                (evt2->mSource & 0x7000) == 0) {
                acc->removeStatusEntry(evt2);
            }
        }

        case215Event.mId = 0x27;
        case215Event.mValue = 0x64;
        func_800EC918(pc, acc, &case215Event, tgt);
        break;
    }

    case 216: {
        if (acc->isDead() != 0) break;

        s32 slot = evt->mValue;
        if (slot == -1) {
            // Starts at a random entry and goes round once.
            s32 start = rand() % 32;
            for (s32 i = 0; i < 0x20; i++) {
                cf::CBattleStateEntry* evt2 = acc->getBuffEntry((start + i) % 32);
                if (evt2->mId != 0 &&
                    (evt2->mGroup == 0 ||
                     isBattleEventKind3(evt2->mGroup) == 0) &&
                    (evt2->mSource & 0x7000) == 0) {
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
                     isBattleEventKind3(evt2->mGroup) == 0) &&
                    (evt2->mSource & 0x7000) == 0) {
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
        acc->clearStatusId(0x111);
        acc->clearStatusId(0x112);
        acc->clearStatusId(0x113);
        acc->clearStatusId(0x114);
        acc->clearStatusId(0x115);
        break;
    }

    case 218: {
        cf::CfObjectActor* hateOwner = MapFx_ResolveOwner(findObjectById(evt->mGiverId));
        f32 statusRate = CBattleMan_ApplyStatusRate(pc, tgt);
        s32 product = evt->mValue * (pc->getLevel() + 14);
        acc->addHate(hateOwner, 0.0f, statusRate * (f32)product, 0.0f);
        break;
    }

    case 219: {
        cf::CfObjectActor* hateOwner = MapFx_ResolveOwner(findObjectById(evt->mGiverId));
        s32 hateBase = evt->mValue * 100 + (pc->getLevel() - 1) * 120;

        f32 power = CBattleMan_ApplyStatusRate(pc, tgt);
        if (pc != nullptr) {
            if (pc->getStatusTable() != nullptr) {
                s32 sv;
                if (pc->getStatusTable()->GetSum(0x67, &sv)) {
                    power += (f32)sv / 100.0f;
                }
                // Skill 0x68 counts only while the target aims at someone else.
                if (pc->getStatusTable()->GetSum(0x68, &sv)) {
                    objId = pc->mObjectId;
                    u32 targetId = acc->CObjectParam_getTargetId();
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

        if (pc->isStatusActive(0xED)) {
            // Status 0xED: every enemy around gets the hate.
            f32 f28b = (artsData != nullptr) ? artsData->mRange
                                             : 0.0f;
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(0x100, 0);

            ml::CVec3* idObj = pc->getPosVector();

            holder.get()->filterInRange(idObj, 8, f28b);

            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actorAcc = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                actorAcc->addHate(pc, 0.0f, 0.0f, (f32)hateTotal);
            }
        } else {
            acc->addHate(hateOwner, 0.0f, 0.0f, (f32)hateTotal);
        }

        pc->setTp(0.0f);
        break;
    }

    case 220: {
        // Status 0x26 guards by chance.
        if (acc->isStatusActive(0x26) && rollStatusGuard(acc, 0x26, tgt)) {
            return applyHitStop10(acc, evt, tgt);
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
                    if (evt->mFlags & 0x20000) {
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

        if (acc->isStatusActive(0x33)) {
            acc->clearStatusId(0x33);
        }
        if (tgt != nullptr) {
            tgt->mFlags[0].flags |= 0x90000000;
            acc->isStatusActive(0xFC);
            acc->isStatusActive(0x100);
        }
        if (acc == pc) {
            acc->mActorFlags |= 0x04000000;
            evt->mFlags |= 0x800;
        }
        break;
    }

    case 221: {
        if (pc == nullptr) break;

        f32 total = tgt->mDamageRate + calcBattleDamage(pc, acc, tgt);

        s32 pcAddedHp = (s32)((f32)evt->mValue * pc->getMaxHp() / 100.0f);
        s32 pcSubHp = (s32)((f32)evt->mValue2 * pc->getMaxHp() / 100.0f);
        pcAddedHp *= total;

        acc->addHp((f32)pcAddedHp);
        pc->addHp((f32)(-pcSubHp));

        f32 dmg = CBattleMan_ApplyStatusRate(pc, tgt);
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
            broadcastBattleDamage(pc, (s32)(1.25f * (f32)pcAddedHp * dmg), prod, 0, 1, objId);
        }
        break;
    }

    case 282: {
        if (pc == nullptr) break;
        acc->addTp((f32)evt->mValue);
        break;
    }

    case 222: {
        acc->addHp(-((f32)evt->mValue2 * acc->getMaxHp() / 100.0f));
        acc->addTp((f32)evt->mValue);
        break;
    }

    case 269: {
        acc->addHp(-((f32)evt->mValue2 * acc->getHp() / 100.0f));
        acc->addTp((f32)evt->mValue);
        break;
    }

    case 223: {
        if (pc != nullptr && tgt != nullptr) {
            if (evt->mSource == 0x8000) {
                s32 eventHp = evt->mValue + (rand() % (evt->mValue2 - evt->mValue + 1));
                acc->addHp((f32)(-eventHp));
                eventHp *= calcBattleDamage(pc, pc, tgt);
                pc->addHp((f32)eventHp);
            } else {
                pc->addHp(tgt->unk64);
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

    case 224: {
        if (pc != nullptr && tgt != nullptr) {
            pc->addHp(tgt->unk64);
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

    case 225: {
        if (tgt != nullptr) {
            f32 v = 0.01f * (tgt->mDamage * (f32)evt->mValue);
            s32 eventHp = (s32)((f64)v + ((v > 0.0f) ? 0.5 : -0.5));
            f32 f = calcBattleDamage(pc, pc, tgt);
            s32 scaledHp = (s32)((f32)eventHp * f);
            pc->addHp((f32)scaledHp);
        }
        break;
    }

    case 226: {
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
        evt->mFlags |= 2;
        cf::CArtsSet* artsSet = acc->getArtsSet();
        artsSet->unk0 = 1;
        break;
    }

    case 235: {
        if (acc->isStatusActive(0xEB)) {
            acc->clearStatusId(0xEB);
            return 0;
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case235Event = *evt;
        evt->mFlags |= 2;
        case235Event.mId = 0x32;
        case235Event.mValue = 0;
        func_800EC918(pc, acc, &case235Event, tgt);
        break;
    }

    case 237: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case237Event = *evt;
        evt->mFlags |= 2;

        case237Event.mId = 0x58;
        func_800EC918(pc, acc, &case237Event, tgt);

        case237Event.mId = 0x95;
        case237Event.mValue = 0x78;
        func_800EC918(pc, acc, &case237Event, tgt);

        case237Event.mId = 0x3C;
        case237Event.mValue = 0x19;
        func_800EC918(pc, acc, &case237Event, tgt);
        break;
    }

    case 238: {
        if (pc == nullptr) {
            break;
        }
        evt->mGroup = evt->mId;

        cf::CBattleStateEntry case238PlayerEvent = *evt;
        evt->mFlags |= 2;
        cf::CBattleStateEntry case238ActorEvent = *evt;

        // The target aims at the user.
        case238ActorEvent.mId = 0x11;
        case238ActorEvent.mValue = pc->mObjectId;
        if (!func_800EC918(pc, acc, &case238ActorEvent, tgt)) {
            return 0;
        }

        acc->mImpl->rebindHandler(pc->mObjectId);
        acc->mImpl->rebindHandler(pc->mObjectId);

        // The user gets the same event, then aims at the target.
        case238PlayerEvent.mId = 0xEE;
        func_800EC918(0, pc, &case238PlayerEvent, tgt);

        case238PlayerEvent.mId = 0x11;
        case238PlayerEvent.mValue = acc->mObjectId;
        case238PlayerEvent.mFlags |= 0x800;
        func_800EC918(pc, pc, &case238PlayerEvent, tgt);
        return 1;
    }

    case 253: {
        evt->mGroup = evt->mId;
        s16 savedField16 = evt->mValue3;
        cf::CBattleStateEntry ev = *evt;
        evt->mFlags |= 2;
        ev.mId = 0x44;
        func_800EC918(pc, acc, &ev, tgt);

        ev.mId = 0x6F;
        {
            cf::CActorStats* pcStat = pc->getCurrentStats();
            ev.mValue = pcStat->atkEth * 2;
        }
        func_800EC918(pc, acc, &ev, tgt);

        ev.mId = 0x97;
        ev.mValue = 0x14;
        ev.mValue2 = 2;
        ev.mValue3 = savedField16;
        ev.mInterval = 1.0f;
        func_800EC918(pc, acc, &ev, tgt);
        break;
    }

    case 243: {
        CfEnumListHolder holder;
        f32 artsRange = artsData != nullptr ? artsData->mRange : 0.0f;
        u32 artsId = artsData != nullptr ? artsData->mHate : 0;

        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case243Event = *evt;
        evt->mFlags |= 2;
        case243Event.mId = 0x58;

        {
            // Everyone of the party near the user.
            {
                cf::CfObjEnumList* list = holder.get();
                list->startEnumObjects(0x20, 0x800);

                ml::CVec3* idObj = pc->getPosVector();

                list = holder.get();
                list->filterInRange(idObj, 0, artsRange);

                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* actorAcc = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                    func_800EC918(pc, actorAcc, &case243Event, tgt);
                }
            }

            // Everyone but the target loses status 0x0B.
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actorAcc = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                if (actorAcc == acc) continue;
                actorAcc->clearStatusId(0x0B);
            }

            f32 statusRate = CBattleMan_ApplyStatusRate(pc, tgt);

            // Hate of every enemy near the user.
            {
                cf::CfObjEnumList* list = holder.get();
                list->startEnumObjects(0x100, 0);

                ml::CVec3* idObj = pc->getPosVector();

                list = holder.get();
                list->filterInRange(idObj, 8, artsRange);

                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* actorAcc = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                    if (actorAcc == acc) continue;

                    // Not those that already aim at the user.
                    {
                        objId = pc->mObjectId;
                        u32 targetId = actorAcc->CObjectParam_getTargetId();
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
        evt->mFlags |= 2;
        case254Event.mId = 0x28;
        func_800EC918(pc, acc, &case254Event, tgt);

        case254Event.mId = 0x29;
        func_800EC918(pc, acc, &case254Event, tgt);

        case254Event.mId = 0xC6;
        case254Event.mValue = 2;
        case254Event.mValue2 = 0;
        case254Event.mInterval = 1.0f;
        func_800EC918(pc, acc, &case254Event, tgt);
        break;
    }

    case 244: {
        if (pc == nullptr) {
            break;
        }
        evt->mGroup = evt->mId;

        cf::CBattleStateEntry case244PlayerEvent = *evt;

        evt->mFlags |= 2;

        cf::CBattleStateEntry case244ActorEvent = *evt;

        case244ActorEvent.mId = 0x11;
        case244ActorEvent.mValue = pc->mObjectId;
        if (!func_800EC918(pc, acc, &case244ActorEvent, tgt)) {
            return 0;
        }

        acc->mImpl->rebindHandler(pc->mObjectId);

        case244PlayerEvent.mId = 0x60;
        case244PlayerEvent.mValue = 0x19;
        func_800EC918(0, pc, &case244PlayerEvent, tgt);

        case244PlayerEvent.mId = 0xF4;
        func_800EC918(0, pc, &case244PlayerEvent, tgt);

        case244PlayerEvent.mId = 0x11;
        case244PlayerEvent.mValue = acc->mObjectId;
        case244PlayerEvent.mFlags |= 0x800;
        func_800EC918(pc, pc, &case244PlayerEvent, tgt);
        return 1;
    }

    case 239: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case239Event = *evt;
        evt->mFlags |= 2;
        case239Event.mId = 0x2D;
        func_800EC918(pc, acc, &case239Event, tgt);

        case239Event.mId = 0xCA;
        case239Event.mValue = 0;
        func_800EC918(pc, acc, &case239Event, tgt);

        case239Event.mId = 0xCD;
        case239Event.mValue = 0;
        func_800EC918(pc, acc, &case239Event, tgt);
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
        evt->mFlags |= 2;
        case240Event.mId = 0x94;
        case240Event.mValue = amount;
        case240Event.mValue2 = 0xF0;
        case240Event.mInterval = 1.0f;
        func_800EC918(pc, acc, &case240Event, tgt);

        case240Event.mId = 0x34;
        case240Event.mValue = 0;
        case240Event.mValue2 = 3;
        case240Event.mInterval = 1.0f;
        func_800EC918(pc, acc, &case240Event, tgt);

        case240Event.mId = 0x2E;
        case240Event.mValue = 0;
        func_800EC918(pc, acc, &case240Event, tgt);
        break;
    }

    case 241: {
        evt->mGroup = evt->mId;
        s32 amount = 0x0F;
        cf::CBattleStateEntry case241Event = *evt;
        evt->mFlags |= 2;
        if (acc->getStatusTable() != nullptr) {
            s32 sv;
            if (acc->getStatusTable()->GetSum(0x83, &sv)) {
                amount /= (f32)(0x64 - sv) / 100.0f;
            }
        }

        case241Event.mId = 0x94;
        case241Event.mValue = amount;
        case241Event.mValue2 = 0xF1;
        case241Event.mInterval = 1.0f;
        func_800EC918(pc, acc, &case241Event, tgt);

        case241Event.mId = 0x34;
        case241Event.mValue = 0;
        case241Event.mValue2 = 3;
        case241Event.mInterval = 1.0f;
        func_800EC918(pc, acc, &case241Event, tgt);

        case241Event.mId = 0x2E;
        case241Event.mValue = 0;
        func_800EC918(pc, acc, &case241Event, tgt);

        case241Event.mId = 0xCB;
        func_800EC918(pc, acc, &case241Event, tgt);

        case241Event.mId = 0xCC;
        func_800EC918(pc, acc, &case241Event, tgt);
        break;
    }

    case 242: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case242Event = *evt;
        evt->mFlags |= 2;
        case242Event.mId = 0xD4;
        func_800EC918(pc, acc, &case242Event, tgt);

        case242Event.mId = 0xC7;
        case242Event.mValue = 0;
        func_800EC918(pc, acc, &case242Event, tgt);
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
        evt->mFlags |= 2;
        case246Event.mId = 0xC3;
        case246Event.mValue = 0;
        func_800EC918(pc, acc, &case246Event, tgt);

        case246Event.mId = 0x120;
        case246Event.mValue = 0;
        func_800EC918(pc, acc, &case246Event, tgt);
        break;
    }

    case 247: {
        evt->mValue = 0;
        break;
    }

    case 274: {
        if (acc->isStatusActive(0x117)) {
            return 0;
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case274Event = *evt;
        evt->mFlags |= 2;
        case274Event.mId = 0x58;
        case274Event.mValue = 0x19;
        func_800EC918(pc, acc, &case274Event, tgt);

        case274Event.mId = 0x02;
        case274Event.mValue = 0x32;
        func_800EC918(pc, acc, &case274Event, tgt);

        case274Event.mId = 0x3B;
        case274Event.mValue = 0;
        func_800EC918(pc, acc, &case274Event, tgt);

        case274Event.mId = 0x3A;
        case274Event.mValue = 0;
        func_800EC918(pc, acc, &case274Event, tgt);

        case274Event.mId = 0x15;
        case274Event.mValue = 0x64;
        func_800EC918(pc, acc, &case274Event, tgt);

        acc->setTp(0.0f);

        // The actor that gave the status, or else someone of the party at random.
        {
            void* obj = findObjectById(acc->CObjectParam_getTargetId());
            cf::CfObjectActor* acc = MapFx_ResolveOwner(obj);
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
            list->startEnumObjects(0x20, 0x800);

            if (holder.get()->mObjList.mCount != 0) {
                u32 idx = rand() % holder.get()->mObjList.mCount;
                cf::CfObject* item = static_cast<cf::CfObject*>(holder.get()->getObjectAt(idx));
                evt->mValue = item->mObjectId;
            }
        }
        break;
    }

    case 273: {
        if (acc->isStatusActive(0x117)) {
            return 0;
        }
        evt->mGroup = evt->mId;
        evt->mFlags |= 2;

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

                Bdat_GetTable_AA34();
                BdatHeader* file = getFP(acc->mObjectName);
                BdatValue str, agi, eth;
                str = getBdatStringColumnValue(file, "Lv_up_str", acc->mDataIndex);
                agi = getBdatStringColumnValue(file, "Lv_up_agi", acc->mDataIndex);
                eth = getBdatStringColumnValue(file, "Lv_up_eth", acc->mDataIndex);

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
        if (acc->isStatusActive(0x117)) {
            return 0;
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case275Event = *evt;
        evt->mFlags |= 2;
        case275Event.mId = 0x34;
        case275Event.mValue = 0;
        case275Event.mValue2 = 4;
        case275Event.mInterval = 2.0f;
        func_800EC918(pc, acc, &case275Event, tgt);
        break;
    }

    case 276: {
        if (acc->isStatusActive(0x117)) {
            return 0;
        }
        break;
    }

    case 277: {
        if (acc->isStatusActive(0x117)) {
            return 0;
        }
        evt->mGroup = evt->mId;
        evt->mFlags |= 2;
        break;
    }

    case 278: {
        if (acc->isStatusActive(0x117)) {
            return 0;
        }
        break;
    }

    case 236: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case236Event = *evt;
        evt->mFlags |= 2;
        case236Event.mFlags |= 0x800;
        case236Event.mId = 0x44;
        func_800EC918(pc, acc, &case236Event, tgt);

        case236Event.mId = 0x45;
        func_800EC918(pc, acc, &case236Event, tgt);
        break;
    }

    case 281: {
        unk194.addClamped(evt->mValue);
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

    case 257: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case257Event = *evt;
        evt->mFlags |= 2;
        case257Event.mId = 0xD4;
        case257Event.mValue = 0;
        func_800EC918(pc, acc, &case257Event, tgt);

        case257Event.mId = 0x62;
        case257Event.mValue = 0x64;
        func_800EC918(pc, acc, &case257Event, tgt);
        break;
    }

    case 258: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case258Event = *evt;
        evt->mFlags |= 2;
        case258Event.mId = 0x02;
        func_800EC918(pc, acc, &case258Event, tgt);

        // Removes the statuses that may be lifted.
        for (s32 i = 0; i < 0x20; i++) {
            cf::CBattleStateEntry* r = acc->getDebuffEntry(i);

            if (isBattleEventKind3(r->mGroup)) continue;
            if (r->mSource & 0x7000) continue;

            acc->removeStatusEntry(r);
        }
        break;
    }

    case 259: {
        if (pc != nullptr && pc->mHeldStatusId != 0) {
            cf::CBattleStateEntry case259Event = *evt;
            case259Event.mId = 0x0F;
            case259Event.mValue = 0x03;
            func_800EC918(pc, acc, &case259Event, tgt);
        } else {
            return 0;
        }
        return 1;
    }

    case 283: {
        {
            CfEnumListHolder actorList;
            actorList.get()->startEnumObjects(0x80000000, 0);
            for (u32 i = 0; i < actorList.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actor = MapFx_ResolveOwner(actorList.get()->getObjectAt(i));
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

    case 284: {
        if (acc->mHeldStatusId != 0) {
            cf::CBattleStateEntry* entry = acc->findStatusEntry(acc->mHeldStatusId);
            s32 prevType = entry->mGroup;
            if (prevType != 0) {
                for (s32 i = 0; i < 0x68; i++) {
                    cf::CBattleStateEntry* item = acc->getEntryByIndex(i);
                    if (item->mGroup == prevType) {
                        if (item->mTimeLeft > 0.0f) {
                            item->mTimeLeft += evt->mTimeLeft;
                            if (item->mId == 0x11) {
                                cf::CfObjectActor* actor = MapFx_ResolveOwner(
                                    findObjectById(item->mValue));
                                if (actor != nullptr &&
                                    actor->isStatusActive(0x11)) {
                                    cf::CBattleStateEntry* entry2 = actor->findStatusEntry(0x11);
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
            actorList.get()->startEnumObjects(0x20, 0x800);
            for (u32 i = 0; i < actorList.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actor = MapFx_ResolveOwner(actorList.get()->getObjectAt(i));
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

    case 285: {
        acc->addTension(evt->mValue);
        break;
    }

    case 249: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case249Event = *evt;
        evt->mFlags |= 2;
        if (pc == acc) {
            const s32 eventTypes[5] = { 0x58, 0x59, 0x5A, 0x5B, 0x5C };
            case249Event.mId = eventTypes[ml::math::mtRand(5)];
            func_800EC918(pc, acc, &case249Event, tgt);
        }
        case249Event.mId = 0xBF;
        case249Event.mValue = 0;
        func_800EC918(pc, acc, &case249Event, tgt);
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
        s32 f15F0 = acc->mNamed;
        if ((f15F0 != 2 && f15F0 != 0) || sCItemFourSharedBlock.mCount >= 4) {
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
                                cf::CtrlObjectParamEntry* obj = CtrlObjectParam_GetCharEntry(n);
                                obj->runPartyArtsFlow(acc->getExp() >> 1, 0, acc->getLevel(), 0, 1, 0);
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
                                cf::CtrlObjectParamEntry* obj = CtrlObjectParam_GetCharEntry(n);
                                obj->runPartyArtsFlow(0, acc->getAp() >> 1, acc->getLevel(), 0, 1, 0);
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
                actorEvent.mFlags |= 0x500;
                cf::CBattleStateEntry playerEvent = actorEvent;
                playerEvent.mFlags |= 0x4;
                getCfObjectPc(static_cast<cf::CfObjectMove*>(pc));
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
                    actorEvent.mId = 0x52;
                    actorEvent.mValue = 10;
                    playerEvent.mId = 0x58;
                    {
                        cf::CActorStats* accArts = acc->getTableStats();
                        s32 pct = ml::math::round(0.1f * accArts->str);
                        cf::CActorStats* pcArts = pc->getTableStats();
                        s32 v2 = pcArts->str;
                        playerEvent.mMaxValue = 50;
                        playerEvent.mValue = pct * 100 / v2;
                    }
                    chainResult = 4; selectedArts = 5;
                    break;
                }
                case 2: {
                    actorEvent.mId = 0x53;
                    actorEvent.mValue = 10;
                    playerEvent.mId = 0x59;
                    {
                        cf::CActorStats* accArts = acc->getTableStats();
                        s32 pct = ml::math::round(0.1f * accArts->agi);
                        cf::CActorStats* pcArts = pc->getTableStats();
                        s32 v2 = pcArts->agi;
                        playerEvent.mMaxValue = 50;
                        playerEvent.mValue = pct * 100 / v2;
                    }
                    chainResult = 5; selectedArts = 7;
                    break;
                }
                case 3: {
                    actorEvent.mId = 0x54;
                    actorEvent.mValue = 10;
                    playerEvent.mId = 0x5A;
                    {
                        cf::CActorStats* accArts = acc->getTableStats();
                        s32 pct = ml::math::round(0.1f * accArts->eth);
                        cf::CActorStats* pcArts = pc->getTableStats();
                        s32 v2 = pcArts->eth;
                        playerEvent.mMaxValue = 50;
                        playerEvent.mValue = pct * 100 / v2;
                    }
                    chainResult = 6; selectedArts = 6;
                    break;
                }
                }
                if (actorEvent.mId != 0) {
                    if (!func_800EC918(pc, acc, &actorEvent, tgt)) return 0;
                    if (!func_800EC918(pc, pc, &playerEvent, tgt)) return 0;
                }
                break;
            }
            }
            // The three best results are a gift. Without room for it one of the effects comes
            // instead.
            if (chainLevel != 0) {
                if (!CItem_rollBoxEntry(chainLevel, acc->mDataIndex)) {
                    chosen = 5;
                    continue;
                }
                chainResult = 0;
            }
            CUICfManager::queueGetItemMultiMenu((u8)chainResult);
            CCharVoiceMan_EnqueueArtsVoice(pc, selectedArts);
            return 1;
        }
    }

    case 261: {
        evt->mGroup = evt->mId;
        evt->mFlags |= 0x2;
        if (acc->isStatusActive(0x112)) {
            cf::CAttackParam* artsData = tgt->mArts;
            s32 artsVal;
            artsVal = artsData->getArtsLevel();
            s32 rate = artsVal * 5 + 50;
            if (pc->getTensionLevel() == 1) rate -= 25;
            if (pc->getTensionLevel() == 0) rate = 0;
            if (ml::math::mtRand(100) < rate) {
                acc->clearStatusId(0x112);
            }
        }
        cf::CBattleStateEntry case261Event = *evt;
        case261Event.mId = 7;
        case261Event.mValue = pc->mObjectId;
        if (!func_800EC918(pc, acc, &case261Event, tgt)) return 0;
        break;
    }

    case 264: {
        for (s32 i = 0; i < 0x20; i++) {
            cf::CBattleStateEntry* item = acc->getDebuffEntry(i);
            if (!isBattleEventKind3(item->mGroup)) {
                if (!(item->mSource & 0x7000)) {
                    acc->removeStatusEntry(item);
                }
            }
        }
        break;
    }

    case 287: {
        s32 artsNo = spawnBankByte();
        if (artsNo < 0) return 0;
        if (ml::math::mtRand(100) < evt->mValue) {
            spawnBankByte();
        }
        s32 artsNumbers[6] = { 6, 4, 7, 8, 9, 5 };
        s32 eventTypes[6] = { 0x125, 0x126, 0x127, 0x128, 0x129, 0x12A };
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
                        cf::CBattleManager::spInstance->func_800EC918(pc, acc, &case287Event, nullptr);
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
            cf::CBattleStateEntry* item = (cf::CBattleStateEntry*)acc->getDebuffEntry(i);
            if (!isBattleEventKind3(item->mGroup)) {
                if (!(item->mSource & 0x7000)) {
                    acc->removeStatusEntry(item);
                }
            }
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case250Event = *evt;
        evt->mFlags |= 2;
        case250Event.mId = 0x34;
        func_800EC918(pc, acc, &case250Event, tgt);
        break;
    }

    case 251: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case251Event = *evt;
        evt->mFlags |= 2;
        case251Event.mId = 2;
        func_800EC918(pc, acc, &case251Event, tgt);
        case251Event.mId = 0x60;
        case251Event.mValue = 25;
        func_800EC918(pc, acc, &case251Event, tgt);
        case251Event.mId = 0x3C;
        case251Event.mValue = 25;
        func_800EC918(pc, acc, &case251Event, tgt);
        break;
    }

    case 267: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case267PrimaryEvent = *evt;
        evt->mFlags |= 0x2;
        cf::CBattleStateEntry case267SecondaryEvent = *evt;
        case267SecondaryEvent.mId = 0x11;
        case267SecondaryEvent.mValue = pc->mObjectId;
        if (!func_800EC918(pc, acc, &case267SecondaryEvent, tgt)) return 0;
        acc->mImpl->rebindHandler(pc->mObjectId);
        case267PrimaryEvent.mId = 0x62;
        case267PrimaryEvent.mValue = 0x32;
        func_800EC918(pc, pc, &case267PrimaryEvent, tgt);
        case267PrimaryEvent.mId = 0x121;
        case267PrimaryEvent.mValue = 5;
        func_800EC918(pc, pc, &case267PrimaryEvent, tgt);
        case267PrimaryEvent.mId = 0x11;
        case267PrimaryEvent.mValue = acc->mObjectId;
        case267PrimaryEvent.mFlags |= 0x800;
        func_800EC918(pc, pc, &case267PrimaryEvent, tgt);
        acc = pc;
        break;
    }

    case 290: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case290Event = *evt;
        evt->mFlags |= 2;
        case290Event.mFlags |= 0x400;
        case290Event.mId = 0x54;
        if (!func_800EC918(pc, acc, &case290Event, tgt)) return 0;
        case290Event.mId = 0x5A;
        cf::CBattleStateEntry* entry = pc->matchStatusEntry(0x5A, case290Event.mGiverId, case290Event.mSourceKey, 0);
        if (entry != nullptr) {
            entry->mValue += 5;
            entry->mTimeLeft = evt->mTimeLeft;
            break;
        }
        func_800EC918(pc, pc, &case290Event, tgt);
        break;
    }

    case 291: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case291Event = *evt;
        evt->mFlags |= 2;
        case291Event.mFlags |= 0x400;
        case291Event.mId = 0x52;
        if (!func_800EC918(pc, acc, &case291Event, tgt)) return 0;
        case291Event.mId = 0x58;
        cf::CBattleStateEntry* entry = pc->matchStatusEntry(0x58, case291Event.mGiverId, case291Event.mSourceKey, 0);
        if (entry != nullptr) {
            entry->mValue += 5;
            entry->mTimeLeft = evt->mTimeLeft;
            break;
        }
        func_800EC918(pc, pc, &case291Event, tgt);
        break;
    }

    case 292: {
        u16 tgtId;
        for (s32 i = 0; i < 0x20; i++) {
            if (!isBattleEventKind3(acc->getBuffEntry(i)->mGroup)) {
                if (tgt != nullptr) {
                    tgtId = tgt->mSerial;
                    u16 ownerId = acc->getBuffEntry(i)->mMoveSerial;
                    if (ownerId == tgtId) continue;
                }
                acc->clearStatusId(acc->getBuffEntry(i)->mId);
            }
        }
        for (s32 i = 0; i < 0x20; i++) {
            if (!isBattleEventKind3(acc->getDebuffEntry(i)->mGroup)) {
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

    case 50: {
        if (pc != nullptr) {
            if ((pc->mKindFlags & cf::CfObject::KIND_PC) && (pc->mDataIndex == 0x2)) {
                if (pc->isStatusActive(0x32)) {
                    pc->clearStatusId(0x32);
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
    if (isBattleEventKind3(evt->mId)) {
        cf::CBattleStateEntry* data90 = acc->findStatusEntry(0x90);
        if (data90 != nullptr) {
            cf::CBattleStateEntry tailEvent = *evt;
            tailEvent.mId = 0x34;
            tailEvent.mGiverId = acc->mObjectId;
            tailEvent.mSourceKey = 0x90;
            tailEvent.mValue = data90->mValue;
            tailEvent.mValue2 = 0;
            tailEvent.mInterval = 2.0f;
            tailEvent.mFlags |= data90->mFlags;
            func_800EC918(pc, acc, &tailEvent, tgt);
        }
    }

    // Skill 0x9E changes good statuses.
    if (pc != nullptr) {
        if (isBattleStatusKind0(evt->mId)) {
            cf::CBattleStateEntry* data9E = acc->findStatusEntry(0x9E);
            if (data9E != nullptr) {
                if (evt->mSource == 0x8000) {
                    s32 val9E = data9E->mValue;
                    evt->mTimeLeft *= (1.0f + (f32)val9E / 100.0f);
                }
            }
        }
    }

    // Skill 0x9F changes bad statuses.
    if (pc != nullptr) {
        if (isBattleStatusKind1(evt->mId)) {
            cf::CBattleStateEntry* data9F = (cf::CBattleStateEntry*)pc->findStatusEntry(0x9F);
            if (data9F != nullptr) {
                if (evt->mSource == 0x8000) {
                    s32 val9F = data9F->mValue;
                    evt->mTimeLeft *= (1.0f + (f32)val9F / 100.0f);
                }
            }
        }
    }

    // The actor takes the status.
    acc->enterStatusEntry(evt);

    return 1;
}
#pragma pop

// The target is immune: marks the move and shows it. Always returns 0.
s32 cf::CBattleManager::applyHitStop9(cf::CfObjectActor* accessor, cf::CBattleStateEntry* evt, cf::CActorMove* target) {
    if (target != nullptr) {
        u32* flags = &target->mFlags[0].flags;
        *flags = *flags | 0x80000000 | 0x1000;
    }

    u32 evtFlags = evt->mFlags;
    if (evtFlags & 0x800) return 0;
    if (evtFlags & 0x2000) return 0;

    cf::CAttackParam* subObj = (target != nullptr) ? target->mArts : nullptr;
    if (subObj == nullptr || (s32)subObj->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3) {
        BtlDmg_SetField779(0);
        BtlDmg_SetByte778(0);
        BtlDmg_SetByte777(0);
        BtlDmg_SetDamageType(cf::DAMAGE_TYPE_9);
        BtlDmg_SetDamageDir(0);
        BtlDmg_NotifyDamage(accessor->mObjectId, 0);
    }
    return 0;
}

// The target has resisted: marks the move and shows it, except for follow-up events.
// Always returns 0.
s32 cf::CBattleManager::applyHitStop10(cf::CfObjectActor* accessor, cf::CBattleStateEntry* evt, cf::CActorMove* target) {
    if (target != nullptr) {
        u32* flags = &target->mFlags[0].flags;
        *flags = *flags | 0x80000000 | 0x10;

        if (*flags & 0x1000) return 0;
    }

    u32 evtFlags = evt->mFlags;
    if (evtFlags & 0x800) return 0;
    if (evtFlags & 0x2000) return 0;

    // A follow-up event shows nothing.
    if (evt->mGroup == 0 || (evtFlags & 0x402) != 0) {
        cf::CAttackParam* subObj = (target != nullptr) ? target->mArts : nullptr;
        if (subObj == nullptr || (s32)subObj->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3) {
            BtlDmg_SetField779(0);
            BtlDmg_SetByte778(0);
            BtlDmg_SetByte777(0);
            BtlDmg_SetDamageType(cf::DAMAGE_TYPE_8);
            BtlDmg_SetDamageDir(0);
            BtlDmg_NotifyDamage(accessor->mObjectId, 0);
        }
    }

    return 0;
}

void cf::CBattleManager::clearEventNotify(cf::CfObjectActor* actor, u16 subId) {
    cf::CBattleStateEntry buf;
    std::memset(&buf, 0, sizeof(buf));
    buf.mId = subId;
    buf.mFlags |= 1;
    func_800EC918(0, actor, &buf, 0);
}

void cf::CBattleManager::clearActorStatus(cf::CfObjectActor* actor, u32 id) {
    actor->clearStatusId(id);
}

void cf::CBattleManager::func_800F3970(cf::CfObjectActor* obj1, cf::CfObjectActor* obj2, s32 idx, s32 addVal) {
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

void cf::CBattleManager::setPartyFlagReset(u32 arg) {
    setPartyMaskFlag(2, arg);
    if (arg != 0) {
        std::memset(&unk94, 0, sizeof(cf::CBattleManager_Struct2));
    }
}

// Counts one more for the key. A new key takes the first empty slot.
void cf::CBattleManager::bumpUnk94Key(s32 key) {
    if (!CheckUnk84Flag(2)) return;

    cf::CBattleManager_Struct1* slot = unk94.unk0;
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
    cf::CBattleManager_Struct1* chosen = &unk94.unk0[best];
    chosen->key = key;
    chosen->count++;
}

// How often the key was counted.
int cf::CBattleManager::getUnk94Count(int key) {
    const CBattleManager_Struct1* item = unk94.unk0;
    for (int i = 0; i < 32; ++i) {
        if (item->key == key) return item->count;
        item++;
    }
    return 0;
}

// Whether an enemy with this id takes part in the battle, or, when there is no enemy, is
// aimed at by someone who does.
s32 cf::CBattleManager::findActorByKind(s32 arg1) {
    _reslist_node<cf::CfObjectActor*>* end = mActorList3.mStartNodePtr;
    _reslist_node<cf::CfObjectActor*>* cur = end->mNext;
    while (cur != end) {
        if (cur->mItem->mNamed == arg1)
            return 1;
        cur = cur->mNext;
    }

    if (mActorList3.size() == 0) {
        cur = mActorList1.mStartNodePtr->mNext;
        while (cur != mActorList1.mStartNodePtr) {
            cf::CfObjectActor* actor = cur->mItem;
            s32 vresult = actor->CObjectParam_getTargetId();
            if (vresult != 0) {
                cf::CfObjectActor* found =
                    MapFx_ResolveOwner(findObjectById(vresult));
                if (found != nullptr && (found->mKindFlags & cf::CfObject::KIND_ENE) &&
                    found->mNamed == arg1) {
                    return 1;
                }
            }
            cur = cur->mNext;
        }
    }

    return 0;
}

void cf::CBattleManager::raiseBattleFlag10() {
    CBattleMan_ClearStateMask(0x10);
    gmGameFlags |= 0x10000000;
}

void cf::CBattleManager::dropBattleFlag10() {
    CBattleMan_ClearStateMask(0x10);
    gmGameFlags &= ~0x10000000;
}

// Sets flag 0x40 on every enemy.
void cf::CBattleManager::markList3ActorsFlag40() {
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
                cf::CfObjectEne* result = getEffOwner__(actor);
                if (result != nullptr) {
                    result->mLoadFlags |= 0x8000000;
                    CPartsChange_ResetBattleEntry(result, 0, 0);
                }
            }
        }
    }

    {
        _reslist_node<cf::CfObjectActor*>* cur =
            mActorList2.mStartNodePtr->mNext;
        while (cur != mActorList2.mStartNodePtr) {
            cf::CfObjectActor* actor = cur->mItem;
            actor->startAct(0x31, 0, -1, 1);
            cur = cur->mNext;
        }
    }
}

// The battle is over: hands out the items won in it, unless the game is busy.
void cf::CBattleManager::onActorsEmpty() {
    if (sCItemFourSharedBlock.mCount == 0) return;

    if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(4)) {
        if (!cf::CfGameManager::getInstance()->checkFlags_48000()) {
            if (!cf::CfGameManager::getInstance()->getE24Bit22()) {
                {
                    CfEnumListHolder holder;
                    cf::CfObjEnumList* list = holder.get();
                    list->startEnumObjects(0x20, 0x800);

                    list = holder.get();
                    if (list->mObjList.mCount != 0) {
                        CUIWindowManager::createGetItemMulti(&sCItemFourSharedBlock, 0);

                        CItem_clearSharedBox();

                        for (int i = 0; i < 3; i++) {
                            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
                            if (player != nullptr) {
                                if (player->mDataIndex == 6) {
                                    cf::CfObjectActor* action = MapFx_ResolveOwner(player);
                                    CCharVoiceMan_EnqueueItemVoice(action);
                                    break;
                                }
                            }
                        }
                    } else {
                        CItem_clearSharedBox();
                    }
                }
                return;
            }
        }
    }
    CItem_clearSharedBox();
}

void cf::CBattleManager::CBattleMan_ZeroStateMask() {
    unk84 = 0;
}
