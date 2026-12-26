// Resources of the playable characters: body parts, motion, weapons, sound, effects.

#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfResTag.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfResPcImpl.hpp"
#include "kyoshin/cf/CfResBuffer.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include <types.h>
#include <nw4r/math/math_types.h>
#include <string.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfSpawnRecord.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"

#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

using namespace cf;

cf::CfResPcImpl::CfResPcImpl(CfObjectMove* parent)
    : mWeaponMotionEntry(nullptr), mReloadDelay(3), mKeepPartIds(0) {
    mObject = parent;
    if (parent != nullptr) {
        parent->mUpdateStep = 0;
    }
    memset(mResIds, 0, sizeof(mResIds));
    mMotionEntryIndex = -1;
    field_3A = -1;
    mWeaponMotionEntryIndex = -1;
}

// The object is sound-enabled (mObjectFlags bit 0x200000) and its move is active.
inline bool cf::CfResPcImpl::isParentLive() const {
    return (mObject->mObjectFlags & cf::CfObject::OBJ_WEAPON_VISIBLE) != 0 && mObject->isReady();
}

// Close the sound record of the character.
cf::CfResPcImpl::~CfResPcImpl() {
    s16 state = mSharedSlot;
    if (state >= 0) {
        bool live = isParentLive();
        if (live) {
            CfSoundMan::closeRecord(state + 2);
        }
    }
}

bool cf::CfResPcImpl::isReady() const
{
    return (unsigned int)mState >= STATE_READY;
}

// Playable characters.
int cf::CfResPcImpl::getObjectTypeMask() { return cf::CfObject::KIND_PC; }

// Drop the models and forget the shared table entries.
void cf::CfResPcImpl::release() {
    mObject->releaseWeaponMotion();
    mObject->releaseMotion();
    mObject->detachEffects();
    mObject->releaseModel();
    mObject->mModelData = nullptr;
    mObject->mMotionData = nullptr;
    mObject->mWeaponMotionData = nullptr;
    mObject->resetAct();
    mMotionEntryIndex = -1;
    field_3A = -1;
    mWeaponMotionEntryIndex = -1;
    mWeaponMotionEntry = nullptr;
}

// Objects on shared table entries (bit 31) only: invalidate the motion entry
// first, so that it is read again (used when the voice language changes).
void cf::CfResPcImpl::forceReload() {
    if (mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) {
        int res = getResId(0);
        if (res != 0) {
            ResInfoTable* inst = CfRes::getTable();
            s16 state = mMotionEntryIndex;
            if (inst != nullptr && state > 0) {
                CfRes::tryReregisterSlot(state, res);
                release();
            }
        }
    }
}

u32 cf::CfResPcImpl::getResId(int idx)
{
    if (idx < 8) {
        return mResIds[idx];
    }
    return 0;
}

// Start over with the character's spawn record: motion, body parts and weapons.
// With keepPartIds the caller has set the tokens itself.
void cf::CfResPcImpl::loadPcState(int keepPartIds) {
    CfSpawnRecord buf;
    release();
    cf::CfGameManager::fillPcSpawnRecord(mObject->mDataIndex, &buf, 0, 1);
    mKeepPartIds = keepPartIds;
    if (keepPartIds == 0) {
        setResId(0, buf.mMotionRes);
        setResId(1, buf.mHeadRes);
        setResId(2, buf.mBodyRes);
        setResId(4, buf.mWaistRes);
        setResId(3, buf.mArmRes);
        setResId(5, buf.mLegRes);
        setResId(6, buf.mWeaponRes);
    }
    if (buf.mLeftMount != 0) {
        setResId(7, buf.mWeaponRes);
    }
    mObject->mWeaponMounts[0] = buf.mRightMount;
    mObject->mWeaponMounts[1] = buf.mLeftMount;
    mObject->mWeaponIds[0] = buf.mRightWeapon;
    mObject->mWeaponIds[1] = buf.mLeftWeapon;
    mObject->mLoadFlags |= cf::CfObject::LOAD_REQUEST;
    mState = STATE_REQUEST;
    mReloadDelay = 3;
    mObject->mLoadFlags |= cf::CfObject::LOAD_REQUEST;
}

// Play a sound of the character's record and give it the priority when one is
// given. relayId is never read.
void cf::CfResPcImpl::playSound(int soundId, int relayId, int priority, f32 volume, f32 maxVolume) {
    s16 state = mSharedSlot;
    if (state >= 0 && isParentLive()) {
        cf::CfSoundSlot* slot =
            CfSoundMan::touchSlotById((u16)CfSoundMan::playActorParam(state + 2, soundId, mObject->mObjectId, volume, maxVolume));
        if (slot != nullptr && priority != 0 && slot->mHandle.IsAttachedSound()) {
            slot->mHandle.detail_GetAttachedSound()->SetPlayerPriority(priority);
        }
    }
}

void cf::CfResPcImpl::stopSound(int soundId, int fade) {
    s16 state = mSharedSlot;
    if (state >= 0 && isParentLive()) {
        CfSoundMan::stopSlotByMode(state + 2, soundId, fade);
    }
}

void cf::CfResPcImpl::pauseSound(int soundId, bool pause, int fade) {
    s16 state = mSharedSlot;
    if (state >= 0 && isParentLive()) {
        CfSoundMan::pauseSlotByMode(state + 2, soundId, pause, fade);
    }
}

// Records 2..4 belong to the three shared slots.
int cf::CfResPcImpl::getSoundRecord() const {
    s16 state = mSharedSlot;
    if (state >= 0 && isParentLive()) {
        return state + 2;
    }
    return -1;
}

// Request the second motion file of a party member; characters 4, 12 and 13
// have another one for weapon type 0x2B. Returns its token.
int cf::CfResPcImpl::requestBattleMotion() {
    int result = 0;
    if (mObject->mKindFlags & cf::CfObject::KIND_PC) {
        s16 state = mEntryIndex;
        result = mObject->mDataIndex;
        if (state < 0) {
            return 0;
        }
        u32 token = (cf::CfBdat::resolveWpnTok(CtrlObjectParamWork::getCharEntry(result)->mItemRows[5]) >> 20) & 0x7F;
        if ((result == 4 || (u32)(result - 0xC) <= 1) && token == 0x2B) {
            result = (result << 20) | 0x3800AC0A;
        } else {
            result = (result << 20) | 0x3800000A;
        }
        CfRes::tryResolveByBits(state, result, 3);
    }
    return result;
}

// Drop the effect archive that createEffect creates effects from.
void cf::CfResPcImpl::releaseEffectRes() {
    ResInfoEntry* entry = mObject->mEffectResEntry;
    if (entry != nullptr) {
        entry->mInfo->cancelPendingRead(entry);
        if (mObject->mKindFlags & cf::CfObject::KIND_PC) {
            mObject->mEffectResEntry->releaseCachedBase(true);
        }
    }
    mObject->mEffectResEntry = nullptr;
    mObject->mEffectResToken = 0;
}

// Request a body part model (slot 1..5) and note it in the matching load flag.
int cf::CfResPcImpl::requestResourceByBits(u32 token, u32 part) {
    if (token == 0) {
        return 0;
    }
    if (mEntryIndex < 0) {
        return 0;
    }
    int ret = CfRes::tryResolveByBits(mEntryIndex, token, 3);
    bool ok = ret != 0;
    if (ok) {
        setResId(part, token);
        if ((int)part == 1) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_MODEL;
        } else if ((int)part == 2) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_MODEL_2;
        } else if ((int)part == 3) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_MODEL_3;
        } else if ((int)part == 4) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_MODEL_4;
        } else if ((int)part == 5) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_MODEL_5;
        }
        mState = STATE_LOAD_MODEL;
    }
    return ok;
}

// The low bits of a part token are its slot.
int cf::CfResPcImpl::requestModel(u32 id) {
    return requestResourceByBits(id, id & 0x3FF);
}

// Request the motion file, from the shared table for objects with bit 31.
int cf::CfResPcImpl::requestMotion(int id) {
    if (mEntryIndex < 0) {
        return 0;
    }
    int ret;
    if (mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) {
        ret = CfRes::tryResolveType0(mMotionEntryIndex, id, 5);
    } else {
        ret = CfRes::tryResolveByBits(mEntryIndex, id, 3);
    }
    bool ok = ret != 0;
    if (ok) {
        setResId(0, id);
        mObject->mLoadFlags |= cf::CfObject::LOAD_MOTION;
        mState = STATE_LOAD_MODEL;
    }
    return ok;
}

// Request the motion file of the weapon models.
int cf::CfResPcImpl::requestWeaponMotion(int id) {
    if (mEntryIndex < 0) {
        return 0;
    }
    int ret;
    if (mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) {
        ret = CfRes::tryResolveType0(mWeaponMotionEntryIndex, id, 5);
    } else {
        ret = CfRes::tryResolveByBits(mEntryIndex, id, 3);
    }
    bool ok = ret != 0;
    if (ok) {
        mObject->mLoadFlags |= cf::CfObject::LOAD_WEAPON_MOTION;
        if ((u32)mState > STATE_LOAD_MODEL) {
            mState = STATE_LOAD_WEAPON;
        }
    }
    return ok;
}

// Request the weapon model of a hand (0 or 1); no weapon (id 0) succeeds too.
int cf::CfResPcImpl::requestWeapon(u32 id, u32 hand) {
    if (hand > 1) {
        return 0;
    }
    s16 state = mEntryIndex;
    if (state < 0) {
        return 0;
    }
    mObject->releaseWeapon(hand);
    int ret = CfRes::tryResolveByBits(state, cf::CfBdat::resolveWpnTok(id), 3);
    bool ok = ret != 0;
    setResId(6, id);
    if (ok) {
        if ((int)hand == 1) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_WEAPON1;
        } else {
            mObject->mLoadFlags |= cf::CfObject::LOAD_WEAPON0;
        }
        if (mState > STATE_LOAD_MODEL) {
            mState = STATE_LOAD_WEAPON;
        }
    } else if (id == 0) {
        ok = 1;
    }
    return ok;
}

// The two weapon slots take an item id and hold its model token.
void cf::CfResPcImpl::setResId(int idx, u32 value)
{
    if (idx < 8) {
        if ((u32)(idx - 6) <= 1) {
            value = cf::CfBdat::resolveWpnTok(value);
        }
        mResIds[idx] = value;
    }
}

// Count the object in the shared table entries that still hold its motion; the
// second counter holds only the users that want it loaded.
void cf::CfResPcImpl::countEntryUsers() {
    if (!(mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC)) {
        return;
    }
    if (CfRes::getTable() == nullptr) {
        return;
    }
    for (int i = 0; i < 3; i++) {
        s16 state = (&mMotionEntryIndex)[i];
        if (state < 0) {
            continue;
        }
        if (mObject->mKindFlags & cf::CfObject::KIND_EVENT) {
            continue;
        }
        ResInfoEntry* obj = CfRes::tryGetEneNpcEntry(state);
        if (obj == nullptr) {
            continue;
        }
        if (obj->mResId != (u32)getResId(0)) {
            continue;
        }
        obj->mUseCount++;
        if (mObject->mLoadFlags & cf::CfObject::LOAD_REQUEST) {
            obj->mPlacedCount++;
        }
    }
}

// Suspend: drop everything and give up the shared slot. Resume: take the slot
// again and ask for a reload.
void cf::CfResPcImpl::setSuspended(int suspended) {
    if (suspended != 0) {
        mObject->releaseWeaponMotion();
        mObject->releaseMotion();
        mObject->detachEffects();
        mObject->releaseModel();
        mObject->mModelData = nullptr;
        mObject->mMotionData = nullptr;
        mObject->mWeaponMotionData = nullptr;
        mMotionEntryIndex = -1;
        field_3A = -1;
        mWeaponMotionEntryIndex = -1;
        mObject->mLoadFlags &= 0xFFD88C0C;
        mObject->mLoadFlags |= cf::CfObject::LOAD_RELEASED;
        mState = STATE_REQUEST;
        mReloadDelay = 3;
        if (mSharedSlot >= 0) {
            CfRes::decTblRefByIdx(mSharedSlot);
        }
    } else {
        s16 state = mSharedSlot;
        if (state >= 0) {
            int result = requestBattleMotion();
            CfRes::setTblHandle(state, result);
        }
        mObject->mLoadFlags &= ~cf::CfObject::LOAD_RELEASED;
        mObject->mLoadFlags |= cf::CfObject::LOAD_REQUEST;
        mReloadDelay = 3;
    }
}

// The weapon's effect archive (token type 15); not requested for shared (bit 31)
// objects.
inline void cf::CfResPcImpl::requestWeaponEffect(u32 token) {
    if (mEntryIndex >= 0 && !(mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC)) {
        if (CfRes::tryResolveByBits(mEntryIndex, token, 3) != 0) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_EFFECT;
        }
    }
}

// The weapon's sound archive (token type 20).
inline void cf::CfResPcImpl::requestWeaponSound(u32 token) {
    if (token != 0 && mEntryIndex >= 0) {
        if (CfRes::tryResolveByBits(mEntryIndex, token, 3) != 0) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_SOUND;
            mState = STATE_LOAD_MODEL;
        }
    }
}

inline void cf::CfResPcImpl::requestWeaponRes(u32 id) {
    u32 part = (id >> 20) & 0x7F;
    if (part != 0) {
        if (mObject->mDataIndex == 0xB) {
            requestWeaponEffect(0x7E300400);
            requestWeaponSound(0xA6300400);
        } else {
            requestWeaponEffect((part << 10) | ((u32)RES_KIND_EFFECT_PC << 27) | ((u32)mObject->mDataIndex << 20));
            requestWeaponSound((part << 10) | ((u32)RES_KIND_SOUND_PC << 27) | ((u32)mObject->mDataIndex << 20));
        }
    } else {
        mObject->mLoadFlags &= ~cf::CfObject::LOAD_EFFECT;
    }
}

// State 0: drop the old models, wait mReloadDelay frames and request all files.
void cf::CfResPcImpl::reload() {
    mObject->releaseWeaponMotion();
    mObject->releaseMotion();
    mObject->detachEffects();
    mObject->releaseModel();
    mObject->releaseWeapon(0);
    mObject->releaseWeapon(1);
    mObject->mModelData = nullptr;
    mObject->mMotionData = nullptr;
    mMotionEntryIndex = -1;
    field_3A = -1;
    mWeaponMotionEntryIndex = -1;
    mWeaponMotionEntry = nullptr;
    if (!cf::CfGameManager::isMapReady()) {
        return;
    }
    if (!(mObject->mObjectFlags & cf::CfObject::OBJ_VISIBLE)) {
        return;
    }
    if (mEntryIndex < 0) {
        return;
    }
    bool cond = gmTestGameFlags(GAME_MASK_REALTIME_EVENT) || gmTestGameFlags(GAME_FLAG_EVENT_STARTED);
    ResInfoTable* inst = CfRes::getTable();
    if (mObject->getLoadFlags(cf::CfObject::LOAD_UNLOAD)) {
        mObject->mLoadFlags &= ~(cf::CfObject::LOAD_REQUEST | cf::CfObject::LOAD_UNLOAD);
        return;
    }
    if (!mObject->getLoadFlags(cf::CfObject::LOAD_REQUEST)) {
        return;
    }
    if (mReloadDelay > 0) {
        mReloadDelay--;
        return;
    }
    int v034_0 = getResId(0);
    int v034_6 = getResId(6);
    int runSync = 1;
    if (mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) {
        int reloadReady = 0;
        if (inst != nullptr) {
            int ret;
            if (cond != 0) {
                ret = CfRes::tryDelegateLoad1(v034_0, 4);
            } else {
                ret = CfRes::tryDelegateLoad0(v034_0, 4);
            }
            runSync = 0;
            if (ret != 0) {
                u32 foundSerial;
                u32 foundIndex;
                ResInfoEntry* found = inst->findResEntry((u32)v034_0, &foundSerial, &foundIndex);
                if (found != nullptr) {
                    mMotionEntryIndex = (u16)foundIndex;
                    reloadReady = 1;
                    found->mFadingData = nullptr;
                }
                if (v034_6 != 0 &&
                    ((mObject->mLoadFlags & cf::CfObject::LOAD_PC_NPC_WEAPON0) ||
                        (mObject->mLoadFlags & cf::CfObject::LOAD_PC_NPC_WEAPON1))) {
                    reloadReady = 1;
                    runSync = 1;
                }
            }
        }
        if (reloadReady == 0) {
            return;
        }
    }
    if (mObject->mKindFlags & cf::CfObject::KIND_PC) {
        if (getResId(6) != 0) {
            requestWeaponRes(getResId(6));
        }
    }
    cf::CtrlObjectParamEntry* charData = CtrlObjectParamWork::getCharEntry(mObject->mDataIndex);
    u32 idx = 0;
    for (int i = 1; i <= 5; i++, idx++) {
        int v = getResId(i);
        u32 slotRes;
        if (mObject->mKindFlags & cf::CfObject::KIND_NPC) {
            slotRes = charData->getSlotRes((u16)(i - 1));
        } else if (mKeepPartIds != 0) {
            slotRes = (u32)v;
        } else {
            slotRes = CfBdat::getPcPartsRes(mObject->mDataIndex, (s16)(u16)charData->mItemRows[(u16)idx], (u16)(idx + 1), 0);
        }
        if ((u32)v != slotRes) {
            v = (int)slotRes;
            setResId(i, slotRes);
        }
        requestResourceByBits((u32)v, (u32)i);
    }
    if (mObject->mKindFlags & cf::CfObject::KIND_PC) {
        mObject->useBattleMotion(1);
    }
    requestMotion(v034_0);
    if (runSync != 0) {
        if (mObject->mLoadFlags & cf::CfObject::LOAD_PC_NPC_WEAPON1) {
            CfSpawnRecord buf;
            cf::CfGameManager::fillPcSpawnRecord(mObject->mDataIndex, &buf, mObject->mKindFlags >> 31, 0);
            mObject->mWeaponMounts[0] = buf.mRightMount;
            mObject->mWeaponMounts[1] = buf.mLeftMount;
        }
        for (int j = 0; j < 2; j++) {
            if ((j == 0 && mObject->mWeaponMounts[0] != 0) || (j == 1 && mObject->mWeaponMounts[1] != 0)) {
                int v = getResId(j + 6);
                if (v != 0) {
                    requestWeapon(v, j);
                    if (mObject->mWeaponMounts[j] == 0) {
                        mObject->mWeaponMounts[j] = 4;
                    }
                }
            }
        }
    }
    int token = 0;
    int effectId = getResId(6);
    if (effectId != 0) {
        token = (effectId & 0x07F00000) | 0x58000400;
    }
    if (mObject->mKindFlags & cf::CfObject::KIND_PC) {
        if (token != 0) {
            requestWeaponMotion(token);
        }
    } else if ((mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) && runSync != 0 &&
               (gmGameFlags & GAME_FLAG_EVENT_STARTED) && inst != nullptr && token != 0) {
        u32 midIndex = 0xFFFFFFFF;
        ResInfoEntry* res = nullptr;
        if (cf::CfGameManager::isActiveMember(mObject->mDataIndex)) {
            res = inst->findMidEntry((u32)token, &midIndex);
        }
        if (res != nullptr) {
            mWeaponMotionEntry = res;
            mWeaponMotionEntryIndex = -1;
            mObject->mLoadFlags |= cf::CfObject::LOAD_WEAPON_MOTION;
        } else if (CfRes::tryDelegateLoad1(token, 4) != 0) {
            u32 foundSerial;
            u32 foundIndex;
            ResInfoEntry* found = inst->findResEntry((u32)token, &foundSerial, &foundIndex);
            if (found != nullptr) {
                mWeaponMotionEntryIndex = (u16)foundIndex;
                mObject->mLoadFlags |= cf::CfObject::LOAD_WEAPON_MOTION;
                found->mFadingData = nullptr;
            }
        }
    }
}


// The model file the character model is built from.
inline nw4r::g3d::ResFileData* cf::CfResPcImpl::getBodyRes() {
    nw4r::g3d::ResFileData* res = nullptr;
    if (getResId(1) != 0) {
        if (mEntryIndex < 0) {
            res = nullptr;
        } else {
            u16 pcNo = mObject->mDataIndex;
            ResInfoEntry* parts = CfRes::tryGetPcEntry(mEntryIndex, 0);
            res = static_cast<nw4r::g3d::ResFileData*>(parts[1].mInfo->getResourceBase(&parts[1], pcNo));
        }
    }
    return res;
}

// State 1: when all files are in memory, build the character model with its parts,
// the motion files and the effect archive, then try to open the weapons.
void cf::CfResPcImpl::advance() {
    s16 state = mEntryIndex;
    if (state < 0) {
        return;
    }
    u16 slot = mObject->mDataIndex;
    ResInfoEntry* a = CfRes::tryGetPcEntry(state, 0);
    ResInfoEntry* b = CfRes::tryGetPcMotionEntry(state);
    ResInfoEntry* c = CfRes::tryGetPcEffectEntry(state);
    ResInfoEntry* f = CfRes::tryGetPcBattleMotionEntry(state);
    bool usesSharedEntry = mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC;
    if (usesSharedEntry) {
        b = CfRes::tryGetEneNpcEntry(mMotionEntryIndex);
        c = nullptr;
    }
    int ok = 1;
    int v = getResId(0);
    if (b->mResId != (u32)v) {
        mObject->mLoadFlags &= 0xFFD88C0F;
        mState = STATE_REQUEST;
        // Log the mismatching resource handle through the format string.
        ml::FixStr<128> msg(true);
        int resId = getResId(0);
        int token = getResId(0);
        msg.format("%s(%x)", formatResToken(token)->c_str(), resId);
        return;
    }
    if (mObject->getLoadFlags(cf::CfObject::LOAD_UNLOAD)) {
        mObject->mLoadFlags &= 0xFFD88C0E;
        mState = STATE_REQUEST;
        return;
    }
    int flag = 0;
    if (mObject == cf::CfGameManager::getPlayer(0) &&
        gmGameFlags.test(GAME_FLAG_LEADER_ON_VOLUME)) {
        // Position the player: add a fixed offset to its current position, corrected by the ground, and place it.
        ml::CVec3 pos = *mObject->getPosVector();
        ml::CVec3 work = pos + ml::CVec3(0.0f, 2.0f, 0.0f);
        ml::CVec3 scratch;
        if (ScnColi_GetGroundMotion(&work, &scratch, nullptr, 0, 0, -8.0f, 0.0f) != 0) {
            pos = work;
        }
        ScnColi_MoveOnGround(&pos, &ml::CVec3(0.0f, 0.0f, 0.0f), 0x44A05, 0, 0, 0, 0.7f,
                      1.4f, -0.1f, ScnColi_slopeCos45,
                      0.3f);
        mObject->warpToGround(&pos, 3.0f);
        flag = 1;
    }
    for (int i = 1; i <= 5; i++) {
        if (mObject->mLoadFlags & cf::CfObject::LOAD_MODEL) {
            if (getResId(i) != 0) {
                ResInfoEntry* e = &a[i];
                if (!e->mInfo->isLoaded(e)) {
                    ok = 0;
                    break;
                }
            }
        }
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_MOTION) {
        if (!b->mInfo->isLoaded(b)) {
            ok = 0;
        }
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION) {
        if (!f->mInfo->isLoaded(f)) {
            ok = 0;
        }
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_EFFECT) {
        if (!c->mInfo->isLoaded(c)) {
            ok = 0;
        }
    }
    u32 kindFlags = mObject->mKindFlags;
    if ((kindFlags & cf::CfObject::KIND_HUMAN_NPC) && !(kindFlags & cf::CfObject::KIND_EVENT) &&
        gmGameFlags.test(GAME_MASK_TALK)) {
        return;
    }
    if (ok == 0) {
        return;
    }
    if (!cf::CfGameManager::isMapReady()) {
        return;
    }
    mState++;
    mtl::MemManager::setMemInitFlag(false);
    if ((mObject->mLoadFlags & cf::CfObject::LOAD_MODEL) && mObject->mModel == nullptr) {
        mObject->mModelData = getBodyRes();
        CScnItemModel* hnd = CfRes::getScene()->loadModel(mObject->mModelData, -1, 1);
        CScnItemModelNw4r* d = dynamic_cast<CScnItemModelNw4r*>(hnd);
        mObject->setModel(d);
        mObject->mModel->setSubAnimNode("JUspA");
        mObject->mModel->mFlags.set(SCN_MODEL_NO_OCCLUSION);
        if (mObject->mModel != nullptr) {
            mObject->mModel->setEyeState(0);
        }
        for (int i = 2; i <= 5; i++) {
            if (getResId(i) != 0) {
                nw4r::g3d::ResFileData* res = static_cast<nw4r::g3d::ResFileData*>(a[i].mInfo->getResourceBase(&a[i], slot));
                if (res->fileHeader.signature != 0) {
                    mObject->mModel->attachModel(res);
                }
            }
        }
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_MOTION) {
        ml::FixStr<64> name(true);
        if (mObject->mMotion == nullptr) {
            formatToken(name, b->mResId, 1, 0);
            mObject->mMotionData = static_cast<ActParamStream*>(b->mInfo->getResourceBase(b, slot));
            mObject->mMotion = initMcaFile(CfRes::getScene(),
                                                         mObject->mMotionData,
                                                         name.c_str());
        }
        if (mObject->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION) {
            if (mObject->mBattleMotion == nullptr) {
                formatToken(name, f->mResId, 1, 0);
                mObject->mBattleMotionData = static_cast<ActParamStream*>(f->mInfo->getResourceBase(f, slot));
                mObject->mBattleMotion = initMcaFile(CfRes::getScene(),
                                                              mObject->mBattleMotionData,
                                                              name.c_str());
            }
        }
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_EFFECT) {
        mObject->mEffectResEntry = c;
        int effectId = getResId(6);
        mObject->mEffectResToken = ((u32)mObject->mDataIndex << 20) | ((u32)RES_KIND_EFFECT_PC << 27) |
                                   (((u32)effectId >> 20 & 0x7F) << 10);
    }
    mtl::MemManager::setMemInitFlag(true);
    bool visible = mObject->mObjectFlags & cf::CfObject::OBJ_VISIBLE;
    if (mObject->mObjectFlags & cf::CfObject::OBJ_VISIBLE) {
        mObject->showModel(0);
mObject->setTransparency(1.0f);
        if (!(mObject->mObjectFlags & cf::CfObject::OBJ_FADE_IN_LOCKED)) {
            mObject->fadeIn(20.0f);
        }
    }
    if (mObject != cf::CfGameManager::getPlayer(0)) {
        mObject->mShadowMono = 1;
    }
    mObject->setupModel();
    if (visible != 0) {
        mObject->mObjectFlags |= cf::CfObject::OBJ_VISIBLE;
    }
    mObject->setRunSpeed(gCharacterGravity);
    mObject->setWalkSpeed(0.5f * gCharacterGravity);
    if (mObject->mKindFlags & cf::CfObject::KIND_PC) {
        mObject->startAct(cf::ACTION_IDLE, 0, -1, 1);
        if (flag != 0) {
            if (mObject->mTarget[0] != nullptr) {
                mObject->mTarget[0]->startFall();
                mObject->mTarget[0]->mMoveFlags.set(cf::CActParamAnimGame::MOVE_SKIP_GROUND_PROBE);
            }
        }
    }
    open();
}

// Cancel the reads that the load flags name and clear the flags.
void cf::CfResPcImpl::cancelRequests() {
    s16 state = mEntryIndex;
    ResInfoEntry* motion = CfRes::tryGetPcMotionEntry(state);
    ResInfoEntry* effect = CfRes::tryGetPcEffectEntry(state);
    ResInfoEntry* sound = CfRes::tryGetPcSoundEntry(state);
    ResInfoEntry* weapon = CfRes::tryGetPcWeaponEntry(state);
    ResInfoEntry* weaponMotion = CfRes::tryGetPcWeaponMotionEntry(state);
    ResInfoEntry* battleMotion = CfRes::tryGetPcBattleMotionEntry(state);
    if (mObject->mLoadFlags & cf::CfObject::LOAD_EFFECT) {
        effect->mInfo->cancelPendingRead(effect);
        effect->releaseCachedBase(true);
    }
    if (mObject->mLoadFlags & (cf::CfObject::LOAD_WEAPON0 | cf::CfObject::LOAD_WEAPON1)) {
        weapon->mInfo->cancelPendingRead(weapon);
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_WEAPON_MOTION) {
        weaponMotion->mInfo->cancelPendingRead(weaponMotion);
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_SOUND) {
        sound->mInfo->cancelPendingRead(sound);
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION) {
        battleMotion->mInfo->cancelPendingRead(battleMotion);
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_MOTION) {
        motion->mInfo->cancelPendingRead(motion);
    }
    mObject->mLoadFlags &= 0xFFD88C0F;
    mState = STATE_REQUEST;
}

// State 2: build the weapon models and attach them to the character, then load
// the weapon motion.
void cf::CfResPcImpl::open() {
    u32 slot = mObject->mDataIndex;
    s16 state = mEntryIndex;
    ResInfoEntry* entry_c = CfRes::tryGetPcSoundEntry(state);
    ResInfoEntry* entry_d = CfRes::tryGetPcWeaponEntry(state);
    ResInfoEntry* entry_e = CfRes::tryGetPcWeaponMotionEntry(state);
    int ok = 1;
    if (mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) {
        if (mObject->getLoadFlags(cf::CfObject::LOAD_WEAPON_MOTION)) {
            s16 index = mWeaponMotionEntryIndex;
            if (mWeaponMotionEntry != nullptr) {
                entry_e = mWeaponMotionEntry;
            } else if (index >= 0) {
                entry_e = CfRes::tryGetEneNpcEntry(index);
            } else {
                mObject->mLoadFlags &= ~cf::CfObject::LOAD_WEAPON_MOTION;
            }
        }
    }
    // Weapon shadow size per character (1-based character number).
    f32 shadowSize[10][2] = {
        {0.1f, 0.9f},
        {0.04f, 0.9f},
        {0.19f, 0.9f},
        {0.07f, 0.9f},
        {0.1f, 0.9f},
        {0.19f, 0.9f},
        {0.1f, 0.9f},
        {0.19f, 0.9f},
        {0.1f, 0.9f},
        {0.1f, 0.9f},
    };
    if ((mObject->mLoadFlags & (cf::CfObject::LOAD_WEAPON0 | cf::CfObject::LOAD_WEAPON1)) &&
        !entry_d->mInfo->isLoaded(entry_d)) {
        ok = 0;
    }
    if ((mObject->mLoadFlags & cf::CfObject::LOAD_WEAPON_MOTION) &&
        !entry_e->mInfo->isLoaded(entry_e)) {
        ok = 0;
    }
    if ((mObject->mLoadFlags & cf::CfObject::LOAD_SOUND) &&
        !entry_c->mInfo->isLoaded(entry_c)) {
        ok = 0;
    }
    if (ok != 0) {
        mState++;
        mObject->clearStatusEffects();
        mtl::MemManager::setMemInitFlag(false);
        CScnItemModelNw4r* model = mObject->mModel;
        if ((mObject->mLoadFlags & cf::CfObject::LOAD_WEAPON0) && mObject->mWeaponModels[0] == nullptr) {
            mObject->mWeaponResFile = (nw4r::g3d::ResFileData*)(entry_d->mInfo)->getResourceBase(entry_d, slot);
            if (mObject->mWeaponResFile->fileHeader.signature != 0) {
                mObject->mWeaponModels[0] = createScnItemModelNw4r(gmScene, mObject->mWeaponResFile, -1, 0, 0, 0x70);
                if (mObject->mWeaponModels[0] != nullptr) {
                    mObject->mWeaponModels[0]->mFlags.set(SCN_MODEL_NO_OCCLUSION);
                }
                if (model != nullptr && mObject->mWeaponModels[0] != nullptr) {
                    if (!(mObject->mKindFlags & cf::CfObject::KIND_PC) ||
                        !(gmGameFlags & (GAME_MASK_REALTIME_EVENT | GAME_FLAG_EVENT_STARTED))) {
                        f32 rate = mObject->getTransparency();
                        mObject->mWeaponModels[0]->setTransparency(rate);
                    }
                    if (model->linkToNamedNode(mObject->mWeaponModels[0], cf::CfBdat::getBdatStringEntry(mObject->mWeaponMounts[0]), nullptr) == 0) {
                        mObject->releaseWeapon(0);
                    } else {
                        model->setSwingNode(cf::CfBdat::getBdatStringEntry(mObject->mWeaponMounts[0]), 1);
                        if (slot <= 10) {
                            model->setSwingRates(cf::CfBdat::getBdatStringEntry(mObject->mWeaponMounts[0]), shadowSize[slot - 1][0], shadowSize[slot - 1][1]);
                        }
                        mObject->mWeaponModels[0]->setFixedLight(2, 0);
                    }
                }
            }
        }
        if ((mObject->mLoadFlags & cf::CfObject::LOAD_WEAPON1) && mObject->mWeaponModels[1] == nullptr) {
            mObject->mWeaponResFile = (nw4r::g3d::ResFileData*)(entry_d->mInfo)->getResourceBase(entry_d, slot);
            if (mObject->mWeaponResFile->fileHeader.signature != 0) {
                mObject->mWeaponModels[1] = createScnItemModelNw4r(gmScene, mObject->mWeaponResFile, -1, 0, 0, 0x70);
                if (mObject->mWeaponModels[1] != nullptr) {
                    mObject->mWeaponModels[1]->mFlags.set(SCN_MODEL_NO_OCCLUSION);
                }
                if (model != nullptr && mObject->mWeaponModels[1] != nullptr) {
                    if ((mObject->mKindFlags & cf::CfObject::KIND_PC) &&
                        (gmGameFlags & (GAME_MASK_REALTIME_EVENT | GAME_FLAG_EVENT_STARTED))) {
                        mObject->mWeaponModels[1]->setTransparency(1.0f);
                    } else {
                        f32 rate = mObject->getTransparency();
                        mObject->mWeaponModels[1]->setTransparency(rate);
                    }
                    if (model->linkToNamedNode(mObject->mWeaponModels[1], cf::CfBdat::getBdatStringEntry(mObject->mWeaponMounts[1]), nullptr) == 0) {
                        mObject->releaseWeapon(1);
                    } else {
                        model->setSwingNode(cf::CfBdat::getBdatStringEntry(mObject->mWeaponMounts[1]), 1);
                        if (slot <= 10) {
                            model->setSwingRates(cf::CfBdat::getBdatStringEntry(mObject->mWeaponMounts[1]), shadowSize[slot - 1][0], shadowSize[slot - 1][1]);
                        }
                        mObject->mWeaponModels[1]->setFixedLight(2, 0);
                    }
                }
            }
        }
        if ((mObject->mLoadFlags & cf::CfObject::LOAD_WEAPON_MOTION) && mObject->mWeaponMotion == nullptr) {
            ml::FixStr<64> buf(true);
            formatToken(buf, entry_e->mResId, 1, 0);
            mObject->mWeaponMotionData = static_cast<ActParamStream*>(entry_e->mInfo->getResourceBase(entry_e, slot));
            CMcaFile mca(mObject->mWeaponMotionData);
            mObject->mWeaponMotion = CfRes::getScene()->createItemAnim(mca.mResFile, buf.c_str());
            mObject->setupWeaponActs();
        }
        if (!(mObject->mObjectFlags & cf::CfObject::OBJ_VISIBLE)) {
            for (int i = 0; i < 2; i++) {
                if (mObject->mWeaponModels[i] != nullptr) {
                    mObject->mWeaponModels[i]->setVisible(0);
                }
            }
        }
        mtl::MemManager::setMemInitFlag(true);
        if (mObject->mImpl != nullptr) {
            mObject->mImpl->addModelCallback();
        }
    }
}

// State 3: loaded. Clear the reload request while the character may not change,
// and drop the models when a release is requested.
void cf::CfResPcImpl::reloadStateMachine() {
    cf::CfObjectMove* parent = mObject;
    u32 loadFlags = parent->mLoadFlags;
    if (loadFlags & cf::CfObject::LOAD_REQUEST) {
        int ok = 1;
        if (parent->mKindFlags & cf::CfObject::KIND_PC) {
            if (static_cast<cf::CfObjectActor*>(parent)->isDead()) {
                ok = 0;
            }
        }
        if (ok == 0) {
            mObject->mLoadFlags &= ~(cf::CfObject::LOAD_REQUEST | cf::CfObject::LOAD_UNLOAD);
        }
    } else if (loadFlags & cf::CfObject::LOAD_UNLOAD) {
        mMotionEntryIndex = -1;
        field_3A = -1;
        mWeaponMotionEntryIndex = -1;
        parent->releaseModelAndMotion();
        mObject->mLoadFlags &= 0xFFD88C0D;
        mState = STATE_REQUEST;
    }
}

// Run the handler of the current state while the object has a table row.
void cf::CfResPcImpl::update()
{
    static void (cf::CfResPcImpl::*table[4])() = {
        &cf::CfResPcImpl::reload,
        &cf::CfResPcImpl::advance,
        &cf::CfResPcImpl::open,
        &cf::CfResPcImpl::reloadStateMachine,
    };
    if (mEntryIndex >= 0 && mState < STATE_COUNT) {
        (this->*table[mState])();
    }
}


