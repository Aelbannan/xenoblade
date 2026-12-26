// Resources of the playable characters: body parts, motion, weapons, sound, effects.

#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfResTag.hpp"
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

// Whether it holds its weapon and is loaded: only then the sounds of the weapon can be played.
inline bool cf::CfResPcImpl::isArmedAndReady() const {
    return (mObject->mObjectFlags & cf::CfObject::OBJ_WEAPON_VISIBLE) != 0 && mObject->isReady();
}

// Close the sound record of the character.
cf::CfResPcImpl::~CfResPcImpl() {
    s16 sharedSlot = mSharedSlot;
    if (sharedSlot >= 0) {
        bool live = isArmedAndReady();
        if (live) {
            CfSoundMan::closeRecord(CfSoundMan::RECORD_PC + sharedSlot);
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

// NPCs with the parts of a player only: drops the motion first, so that it is read again (used when the voice language
// changes).
void cf::CfResPcImpl::forceReload() {
    if (mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) {
        int motionRes = getResId(0);
        if (motionRes != 0) {
            ResInfoTable* table = CfRes::getTable();
            s16 row = mMotionEntryIndex;
            if (table != nullptr && row > 0) {
                CfRes::tryDropEneNpcFile(row, motionRes);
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
    CfSpawnRecord record;
    release();
    cf::CfGameManager::fillPcSpawnRecord(mObject->mDataIndex, &record, 0, 1);
    mKeepPartIds = keepPartIds;
    if (keepPartIds == 0) {
        setResId(0, record.mMotionRes);
        setResId(ResInfoTable::PC_FILE_HEAD, record.mHeadRes);
        setResId(ResInfoTable::PC_FILE_BODY, record.mBodyRes);
        setResId(ResInfoTable::PC_FILE_WAIST, record.mWaistRes);
        setResId(ResInfoTable::PC_FILE_ARM, record.mArmRes);
        setResId(ResInfoTable::PC_FILE_LEG, record.mLegRes);
        setResId(6, record.mWeaponRes);
    }
    if (record.mLeftMount != 0) {
        setResId(7, record.mWeaponRes);
    }
    mObject->mWeaponMounts[0] = record.mRightMount;
    mObject->mWeaponMounts[1] = record.mLeftMount;
    mObject->mWeaponIds[0] = record.mRightWeapon;
    mObject->mWeaponIds[1] = record.mLeftWeapon;
    mObject->mLoadFlags |= cf::CfObject::LOAD_REQUEST;
    mState = STATE_REQUEST;
    mReloadDelay = 3;
    mObject->mLoadFlags |= cf::CfObject::LOAD_REQUEST;
}

// Play a sound of the character's record and give it the priority when one is
// given. relayId is never read.
void cf::CfResPcImpl::playSound(int soundId, int relayId, int priority, f32 volume, f32 maxVolume) {
    s16 sharedSlot = mSharedSlot;
    if (sharedSlot >= 0 && isArmedAndReady()) {
        cf::CfSoundSlot* slot =
            CfSoundMan::getSlotById((u16)CfSoundMan::playSoundAtObject(CfSoundMan::RECORD_PC + sharedSlot, soundId, mObject->mObjectId, volume, maxVolume));
        if (slot != nullptr && priority != 0 && slot->mHandle.IsAttachedSound()) {
            slot->mHandle.detail_GetAttachedSound()->SetPlayerPriority(priority);
        }
    }
}

void cf::CfResPcImpl::stopSound(int soundId, int fade) {
    s16 sharedSlot = mSharedSlot;
    if (sharedSlot >= 0 && isArmedAndReady()) {
        CfSoundMan::stopSound(CfSoundMan::RECORD_PC + sharedSlot, soundId, fade);
    }
}

void cf::CfResPcImpl::pauseSound(int soundId, bool pause, int fade) {
    s16 sharedSlot = mSharedSlot;
    if (sharedSlot >= 0 && isArmedAndReady()) {
        CfSoundMan::pauseSound(CfSoundMan::RECORD_PC + sharedSlot, soundId, pause, fade);
    }
}

int cf::CfResPcImpl::getSoundRecord() const {
    s16 sharedSlot = mSharedSlot;
    if (sharedSlot >= 0 && isArmedAndReady()) {
        return CfSoundMan::RECORD_PC + sharedSlot;
    }
    return -1;
}

// Requests the motions for battles of a party member; Dunban, 12 and 13 have others with weapon 43. Returns the token.
int cf::CfResPcImpl::requestBattleMotion() {
    int result = 0;
    if (mObject->mKindFlags & cf::CfObject::KIND_PC) {
        s16 row = mEntryIndex;
        result = mObject->mDataIndex;
        if (row < 0) {
            return 0;
        }
        u32 weaponType = (cf::CfBdat::toWeaponRes(CtrlObjectParamWork::getCharEntry(result)->mItemRows[5]) >> 20) & 0x7F;
        if ((result == CHARA_DUNBAN || (u32)(result - 12) <= 1) && weaponType == 43) {
            result = (result << 20) | (((u32)RES_KIND_MOTION_PC << 27) | (43 << 10) | 10);
        } else {
            result = (result << 20) | (((u32)RES_KIND_MOTION_PC << 27) | 10);
        }
        CfRes::tryLoadPcFile(row, result, CfRes::PRIORITY_HIGH);
    }
    return result;
}

// Drop the effect archive that createEffect creates effects from.
void cf::CfResPcImpl::releaseEffectRes() {
    ResInfoEntry* entry = mObject->mEffectResEntry;
    if (entry != nullptr) {
        entry->mInfo->cancelPendingRead(entry);
        if (mObject->mKindFlags & cf::CfObject::KIND_PC) {
            mObject->mEffectResEntry->releaseEffectData(true);
        }
    }
    mObject->mEffectResEntry = nullptr;
    mObject->mEffectResToken = 0;
}

// Requests the model of a body part (PC_FILE_HEAD to PC_FILE_LEG) and notes it in its load flag.
int cf::CfResPcImpl::requestBodyPart(u32 token, u32 part) {
    if (token == 0) {
        return 0;
    }
    if (mEntryIndex < 0) {
        return 0;
    }
    int ret = CfRes::tryLoadPcFile(mEntryIndex, token, CfRes::PRIORITY_HIGH);
    bool ok = ret != 0;
    if (ok) {
        setResId(part, token);
        if ((int)part == ResInfoTable::PC_FILE_HEAD) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_MODEL;
        } else if ((int)part == ResInfoTable::PC_FILE_BODY) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_MODEL_2;
        } else if ((int)part == ResInfoTable::PC_FILE_ARM) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_MODEL_3;
        } else if ((int)part == ResInfoTable::PC_FILE_WAIST) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_MODEL_4;
        } else if ((int)part == ResInfoTable::PC_FILE_LEG) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_MODEL_5;
        }
        mState = STATE_LOAD_MODEL;
    }
    return ok;
}

// The low bits of the token of a part say which one it is.
int cf::CfResPcImpl::requestModel(u32 id) {
    return requestBodyPart(id, id & 0x3FF);
}

// Requests the motion file; NPCs with the parts of a player have theirs among the enemies and NPCs.
int cf::CfResPcImpl::requestMotion(int id) {
    if (mEntryIndex < 0) {
        return 0;
    }
    int ret;
    if (mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) {
        ret = CfRes::tryLoadEneNpcFile(mMotionEntryIndex, id, CfRes::PRIORITY_LOW);
    } else {
        ret = CfRes::tryLoadPcFile(mEntryIndex, id, CfRes::PRIORITY_HIGH);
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
        ret = CfRes::tryLoadEneNpcFile(mWeaponMotionEntryIndex, id, CfRes::PRIORITY_LOW);
    } else {
        ret = CfRes::tryLoadPcFile(mEntryIndex, id, CfRes::PRIORITY_HIGH);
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
    s16 row = mEntryIndex;
    if (row < 0) {
        return 0;
    }
    mObject->releaseWeapon(hand);
    int ret = CfRes::tryLoadPcFile(row, cf::CfBdat::toWeaponRes(id), CfRes::PRIORITY_HIGH);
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
            value = cf::CfBdat::toWeaponRes(value);
        }
        mResIds[idx] = value;
    }
}

// Counts an NPC with the parts of a player in the entry of its motion; the second counter holds only the users that
// want it loaded.
void cf::CfResPcImpl::countEntryUsers() {
    if (!(mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC)) {
        return;
    }
    if (CfRes::getTable() == nullptr) {
        return;
    }
    for (int i = 0; i < 3; i++) {
        s16 row = (&mMotionEntryIndex)[i];
        if (row < 0) {
            continue;
        }
        if (mObject->mKindFlags & cf::CfObject::KIND_EVENT) {
            continue;
        }
        ResInfoEntry* entry = CfRes::tryGetEneNpcEntry(row);
        if (entry == nullptr) {
            continue;
        }
        if (entry->mResId != (u32)getResId(0)) {
            continue;
        }
        entry->mUseCount++;
        if (mObject->mLoadFlags & cf::CfObject::LOAD_REQUEST) {
            entry->mPlacedCount++;
        }
    }
}

// Suspend: drop everything and give up the shared slot. Resume: take the slot
// again and ask for the files.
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
        mObject->mLoadFlags &= ~(LOAD_MASK_PARTS | cf::CfObject::LOAD_REQUEST | cf::CfObject::LOAD_UNLOAD);
        mObject->mLoadFlags |= cf::CfObject::LOAD_RELEASED;
        mState = STATE_REQUEST;
        mReloadDelay = 3;
        if (mSharedSlot >= 0) {
            CfRes::releaseBattleMotion(mSharedSlot);
        }
    } else {
        s16 sharedSlot = mSharedSlot;
        if (sharedSlot >= 0) {
            int motion = requestBattleMotion();
            CfRes::setBattleMotion(sharedSlot, motion);
        }
        mObject->mLoadFlags &= ~cf::CfObject::LOAD_RELEASED;
        mObject->mLoadFlags |= cf::CfObject::LOAD_REQUEST;
        mReloadDelay = 3;
    }
}

// The effects of the weapon; not for NPCs.
inline void cf::CfResPcImpl::requestWeaponEffect(u32 token) {
    if (mEntryIndex >= 0 && !(mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC)) {
        if (CfRes::tryLoadPcFile(mEntryIndex, token, CfRes::PRIORITY_HIGH) != 0) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_EFFECT;
        }
    }
}

// The sounds of the weapon.
inline void cf::CfResPcImpl::requestWeaponSound(u32 token) {
    if (token != 0 && mEntryIndex >= 0) {
        if (CfRes::tryLoadPcFile(mEntryIndex, token, CfRes::PRIORITY_HIGH) != 0) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_SOUND;
            mState = STATE_LOAD_MODEL;
        }
    }
}

// Effects and sounds for a weapon (token of its model). Character 11 has files of its own number, 99.
inline void cf::CfResPcImpl::requestWeaponRes(u32 weaponRes) {
    u32 weaponType = (weaponRes >> 20) & 0x7F;
    if (weaponType != 0) {
        if (mObject->mDataIndex == 0xB) {
            requestWeaponEffect(((u32)RES_KIND_EFFECT_PC << 27) | (99 << 20) | (1 << 10));
            requestWeaponSound(((u32)RES_KIND_SOUND_PC << 27) | (99 << 20) | (1 << 10));
        } else {
            requestWeaponEffect((weaponType << 10) | ((u32)RES_KIND_EFFECT_PC << 27) | ((u32)mObject->mDataIndex << 20));
            requestWeaponSound((weaponType << 10) | ((u32)RES_KIND_SOUND_PC << 27) | ((u32)mObject->mDataIndex << 20));
        }
    } else {
        mObject->mLoadFlags &= ~cf::CfObject::LOAD_EFFECT;
    }
}

// State 0: drop the old models, wait mReloadDelay frames and request all files.
void cf::CfResPcImpl::requestFiles() {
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
    bool inEvent = gmTestGameFlags(GAME_MASK_REALTIME_EVENT) || gmTestGameFlags(GAME_FLAG_EVENT_STARTED);
    ResInfoTable* table = CfRes::getTable();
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
    int motionRes = getResId(0);
    int weaponRes = getResId(6);
    int needsWeapons = 1;
    if (mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) {
        int isRequested = 0;
        if (table != nullptr) {
            int ret;
            if (inEvent != 0) {
                ret = CfRes::tryPreload(motionRes, CfRes::PRIORITY_NORMAL);
            } else {
                ret = CfRes::tryLoad(motionRes, CfRes::PRIORITY_NORMAL);
            }
            needsWeapons = 0;
            if (ret != 0) {
                u32 entryNo;
                u32 row;
                ResInfoEntry* found = table->findFieldOrPreload((u32)motionRes, &entryNo, &row);
                if (found != nullptr) {
                    mMotionEntryIndex = (u16)row;
                    isRequested = 1;
                    found->mDataToFree = nullptr;
                }
                if (weaponRes != 0 &&
                    ((mObject->mLoadFlags & cf::CfObject::LOAD_PC_NPC_WEAPON0) ||
                        (mObject->mLoadFlags & cf::CfObject::LOAD_PC_NPC_WEAPON1))) {
                    isRequested = 1;
                    needsWeapons = 1;
                }
            }
        }
        if (isRequested == 0) {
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
        requestBodyPart((u32)v, (u32)i);
    }
    if (mObject->mKindFlags & cf::CfObject::KIND_PC) {
        mObject->useBattleMotion(1);
    }
    requestMotion(motionRes);
    if (needsWeapons != 0) {
        if (mObject->mLoadFlags & cf::CfObject::LOAD_PC_NPC_WEAPON1) {
            CfSpawnRecord record;
            cf::CfGameManager::fillPcSpawnRecord(mObject->mDataIndex, &record, mObject->mKindFlags >> 31, 0);
            mObject->mWeaponMounts[0] = record.mRightMount;
            mObject->mWeaponMounts[1] = record.mLeftMount;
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
    int weaponMotion = 0;
    int weaponToken = getResId(6);
    if (weaponToken != 0) {
        weaponMotion = (weaponToken & 0x07F00000) | (((u32)RES_KIND_MOTION_WEAPON << 27) | (1 << 10));
    }
    if (mObject->mKindFlags & cf::CfObject::KIND_PC) {
        if (weaponMotion != 0) {
            requestWeaponMotion(weaponMotion);
        }
    } else if ((mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) && needsWeapons != 0 &&
               (gmGameFlags & GAME_FLAG_EVENT_STARTED) && table != nullptr && weaponMotion != 0) {
        u32 pcEntryNo = 0xFFFFFFFF;
        ResInfoEntry* res = nullptr;
        if (cf::CfGameManager::isActiveMember(mObject->mDataIndex)) {
            res = table->findPcEntry((u32)weaponMotion, &pcEntryNo);
        }
        if (res != nullptr) {
            mWeaponMotionEntry = res;
            mWeaponMotionEntryIndex = -1;
            mObject->mLoadFlags |= cf::CfObject::LOAD_WEAPON_MOTION;
        } else if (CfRes::tryPreload(weaponMotion, CfRes::PRIORITY_NORMAL) != 0) {
            u32 entryNo;
            u32 row;
            ResInfoEntry* found = table->findFieldOrPreload((u32)weaponMotion, &entryNo, &row);
            if (found != nullptr) {
                mWeaponMotionEntryIndex = (u16)row;
                mObject->mLoadFlags |= cf::CfObject::LOAD_WEAPON_MOTION;
                found->mDataToFree = nullptr;
            }
        }
    }
}


// The head: the model the other parts are attached to.
inline nw4r::g3d::ResFileData* cf::CfResPcImpl::getHeadModel() {
    nw4r::g3d::ResFileData* res = nullptr;
    if (getResId(ResInfoTable::PC_FILE_HEAD) != 0) {
        if (mEntryIndex < 0) {
            res = nullptr;
        } else {
            u16 charaId = mObject->mDataIndex;
            ResInfoEntry* files = CfRes::tryGetPcEntry(mEntryIndex, 0);
            res = static_cast<nw4r::g3d::ResFileData*>(files[ResInfoTable::PC_FILE_HEAD].mInfo->getResourceBase(
                &files[ResInfoTable::PC_FILE_HEAD], charaId));
        }
    }
    return res;
}

// State 1: when all files are in memory, build the character model with its parts,
// the motion files and the effect archive, then the weapons if they are there too.
void cf::CfResPcImpl::buildModel() {
    s16 row = mEntryIndex;
    if (row < 0) {
        return;
    }
    u16 charaId = mObject->mDataIndex;
    ResInfoEntry* files = CfRes::tryGetPcEntry(row, 0);
    ResInfoEntry* motion = CfRes::tryGetPcMotionEntry(row);
    ResInfoEntry* effect = CfRes::tryGetPcEffectEntry(row);
    ResInfoEntry* battleMotion = CfRes::tryGetPcBattleMotionEntry(row);
    bool isHumanNpc = mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC;
    if (isHumanNpc) {
        motion = CfRes::tryGetEneNpcEntry(mMotionEntryIndex);
        effect = nullptr;
    }
    int allLoaded = 1;
    int v = getResId(0);
    if (motion->mResId != (u32)v) {
        mObject->mLoadFlags &= ~LOAD_MASK_PARTS;
        mState = STATE_REQUEST;
        // A message for nobody: only the text is left.
        ml::FixStr<128> msg(true);
        int resId = getResId(0);
        int token = getResId(0);
        msg.format("%s(%x)", formatResToken(token)->c_str(), resId);
        return;
    }
    if (mObject->getLoadFlags(cf::CfObject::LOAD_UNLOAD)) {
        mObject->mLoadFlags &= ~(LOAD_MASK_PARTS | cf::CfObject::LOAD_REQUEST);
        mState = STATE_REQUEST;
        return;
    }
    int isMoved = 0;
    if (mObject == cf::CfGameManager::getPlayer(0) &&
        gmGameFlags.test(GAME_FLAG_LEADER_ON_VOLUME)) {
        // Puts the player on the ground below him, from two metres above to six below.
        ml::CVec3 pos = *mObject->getPosVector();
        ml::CVec3 ground = pos + ml::CVec3(0.0f, 2.0f, 0.0f);
        ml::CVec3 scratch;
        if (ScnColi_GetGroundMotion(&ground, &scratch, nullptr, 0, 0, -8.0f, 0.0f) != 0) {
            pos = ground;
        }
        ScnColi_MoveOnGround(&pos, &ml::CVec3(0.0f, 0.0f, 0.0f), SCN_COLI_SKIP_PC | SCN_COLI_WATER, 0, 0, 0,
                             0.7f, 1.4f, -0.1f, ScnColi_slopeCos45, 0.3f);
        mObject->warpToGround(&pos, 3.0f);
        isMoved = 1;
    }
    for (int i = 1; i <= 5; i++) {
        if (mObject->mLoadFlags & cf::CfObject::LOAD_MODEL) {
            if (getResId(i) != 0) {
                ResInfoEntry* e = &files[i];
                if (!e->mInfo->isLoaded(e)) {
                    allLoaded = 0;
                    break;
                }
            }
        }
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_MOTION) {
        if (!motion->mInfo->isLoaded(motion)) {
            allLoaded = 0;
        }
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION) {
        if (!battleMotion->mInfo->isLoaded(battleMotion)) {
            allLoaded = 0;
        }
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_EFFECT) {
        if (!effect->mInfo->isLoaded(effect)) {
            allLoaded = 0;
        }
    }
    u32 kindFlags = mObject->mKindFlags;
    if ((kindFlags & cf::CfObject::KIND_HUMAN_NPC) && !(kindFlags & cf::CfObject::KIND_EVENT) &&
        gmGameFlags.test(GAME_MASK_TALK)) {
        return;
    }
    if (allLoaded == 0) {
        return;
    }
    if (!cf::CfGameManager::isMapReady()) {
        return;
    }
    mState++;
    mtl::MemManager::setMemInitFlag(false);
    if ((mObject->mLoadFlags & cf::CfObject::LOAD_MODEL) && mObject->mModel == nullptr) {
        mObject->mModelData = getHeadModel();
        CScnItemModel* item = CfRes::getScene()->loadModel(mObject->mModelData, -1, 1);
        CScnItemModelNw4r* model = dynamic_cast<CScnItemModelNw4r*>(item);
        mObject->setModel(model);
        mObject->mModel->setSubAnimNode("JUspA");
        mObject->mModel->mFlags.set(SCN_MODEL_NO_OCCLUSION);
        if (mObject->mModel != nullptr) {
            mObject->mModel->setEyeState(CMdlAnmEye::EYE_BLINK);
        }
        for (int i = 2; i <= 5; i++) {
            if (getResId(i) != 0) {
                nw4r::g3d::ResFileData* res = static_cast<nw4r::g3d::ResFileData*>(files[i].mInfo->getResourceBase(&files[i], charaId));
                if (res->fileHeader.signature != 0) {
                    mObject->mModel->attachModel(res);
                }
            }
        }
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_MOTION) {
        ml::FixStr<64> name(true);
        if (mObject->mMotion == nullptr) {
            formatToken(name, motion->mResId, 1, 0);
            mObject->mMotionData = static_cast<ActParamStream*>(motion->mInfo->getResourceBase(motion, charaId));
            mObject->mMotion = initMcaFile(CfRes::getScene(),
                                                         mObject->mMotionData,
                                                         name.c_str());
        }
        if (mObject->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION) {
            if (mObject->mBattleMotion == nullptr) {
                formatToken(name, battleMotion->mResId, 1, 0);
                mObject->mBattleMotionData = static_cast<ActParamStream*>(battleMotion->mInfo->getResourceBase(battleMotion, charaId));
                mObject->mBattleMotion = initMcaFile(CfRes::getScene(),
                                                              mObject->mBattleMotionData,
                                                              name.c_str());
            }
        }
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_EFFECT) {
        mObject->mEffectResEntry = effect;
        int weaponRes = getResId(6);
        mObject->mEffectResToken = ((u32)mObject->mDataIndex << 20) | ((u32)RES_KIND_EFFECT_PC << 27) |
                                   (((u32)weaponRes >> 20 & 0x7F) << 10);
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
        mObject->mShadowJointMode = 1;
    }
    mObject->setupModel();
    if (visible != 0) {
        mObject->mObjectFlags |= cf::CfObject::OBJ_VISIBLE;
    }
    mObject->setRunSpeed(gCharacterGravity);
    mObject->setWalkSpeed(0.5f * gCharacterGravity);
    if (mObject->mKindFlags & cf::CfObject::KIND_PC) {
        mObject->startAct(cf::ACTION_IDLE, 0, -1, 1);
        if (isMoved != 0) {
            if (mObject->mTarget[0] != nullptr) {
                mObject->mTarget[0]->startFall();
                mObject->mTarget[0]->mMoveFlags.set(cf::CActParamAnimGame::MOVE_SKIP_GROUND_PROBE);
            }
        }
    }
    buildWeapons();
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
        effect->releaseEffectData(true);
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
    mObject->mLoadFlags &= ~LOAD_MASK_PARTS;
    mState = STATE_REQUEST;
}

// State 2: build the weapon models and attach them to the character, then load
// the weapon motion.
void cf::CfResPcImpl::buildWeapons() {
    u32 charaId = mObject->mDataIndex;
    s16 row = mEntryIndex;
    ResInfoEntry* sound = CfRes::tryGetPcSoundEntry(row);
    ResInfoEntry* weapon = CfRes::tryGetPcWeaponEntry(row);
    ResInfoEntry* weaponMotion = CfRes::tryGetPcWeaponMotionEntry(row);
    int allLoaded = 1;
    if (mObject->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) {
        if (mObject->getLoadFlags(cf::CfObject::LOAD_WEAPON_MOTION)) {
            s16 index = mWeaponMotionEntryIndex;
            if (mWeaponMotionEntry != nullptr) {
                weaponMotion = mWeaponMotionEntry;
            } else if (index >= 0) {
                weaponMotion = CfRes::tryGetEneNpcEntry(index);
            } else {
                mObject->mLoadFlags &= ~cf::CfObject::LOAD_WEAPON_MOTION;
            }
        }
    }
    // Spring and damping of the node that holds the weapon, per character.
    f32 swingRates[10][2] = {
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
        !weapon->mInfo->isLoaded(weapon)) {
        allLoaded = 0;
    }
    if ((mObject->mLoadFlags & cf::CfObject::LOAD_WEAPON_MOTION) &&
        !weaponMotion->mInfo->isLoaded(weaponMotion)) {
        allLoaded = 0;
    }
    if ((mObject->mLoadFlags & cf::CfObject::LOAD_SOUND) &&
        !sound->mInfo->isLoaded(sound)) {
        allLoaded = 0;
    }
    if (allLoaded != 0) {
        mState++;
        mObject->clearWeaponEffects();
        mtl::MemManager::setMemInitFlag(false);
        CScnItemModelNw4r* model = mObject->mModel;
        if ((mObject->mLoadFlags & cf::CfObject::LOAD_WEAPON0) && mObject->mWeaponModels[0] == nullptr) {
            mObject->mWeaponResFile = (nw4r::g3d::ResFileData*)(weapon->mInfo)->getResourceBase(weapon, charaId);
            if (mObject->mWeaponResFile->fileHeader.signature != 0) {
                mObject->mWeaponModels[0] = createScnItemModelNw4r(gmScene, mObject->mWeaponResFile, -1, 0, 0, 0x70);
                if (mObject->mWeaponModels[0] != nullptr) {
                    mObject->mWeaponModels[0]->mFlags.set(SCN_MODEL_NO_OCCLUSION);
                }
                if (model != nullptr && mObject->mWeaponModels[0] != nullptr) {
                    if (!(mObject->mKindFlags & cf::CfObject::KIND_PC) ||
                        !(gmGameFlags & (GAME_MASK_REALTIME_EVENT | GAME_FLAG_EVENT_STARTED))) {
                        f32 transparency = mObject->getTransparency();
                        mObject->mWeaponModels[0]->setTransparency(transparency);
                    }
                    if (model->linkToNamedNode(mObject->mWeaponModels[0], cf::CfBdat::getExwpTag(mObject->mWeaponMounts[0]), nullptr) == 0) {
                        mObject->releaseWeapon(0);
                    } else {
                        model->setSwingNode(cf::CfBdat::getExwpTag(mObject->mWeaponMounts[0]), 1);
                        if (charaId <= 10) {
                            model->setSwingRates(cf::CfBdat::getExwpTag(mObject->mWeaponMounts[0]), swingRates[charaId - 1][0], swingRates[charaId - 1][1]);
                        }
                        mObject->mWeaponModels[0]->setFixedLight(2, 0);
                    }
                }
            }
        }
        if ((mObject->mLoadFlags & cf::CfObject::LOAD_WEAPON1) && mObject->mWeaponModels[1] == nullptr) {
            mObject->mWeaponResFile = (nw4r::g3d::ResFileData*)(weapon->mInfo)->getResourceBase(weapon, charaId);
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
                        f32 transparency = mObject->getTransparency();
                        mObject->mWeaponModels[1]->setTransparency(transparency);
                    }
                    if (model->linkToNamedNode(mObject->mWeaponModels[1], cf::CfBdat::getExwpTag(mObject->mWeaponMounts[1]), nullptr) == 0) {
                        mObject->releaseWeapon(1);
                    } else {
                        model->setSwingNode(cf::CfBdat::getExwpTag(mObject->mWeaponMounts[1]), 1);
                        if (charaId <= 10) {
                            model->setSwingRates(cf::CfBdat::getExwpTag(mObject->mWeaponMounts[1]), swingRates[charaId - 1][0], swingRates[charaId - 1][1]);
                        }
                        mObject->mWeaponModels[1]->setFixedLight(2, 0);
                    }
                }
            }
        }
        if ((mObject->mLoadFlags & cf::CfObject::LOAD_WEAPON_MOTION) && mObject->mWeaponMotion == nullptr) {
            ml::FixStr<64> name(true);
            formatToken(name, weaponMotion->mResId, 1, 0);
            mObject->mWeaponMotionData = static_cast<ActParamStream*>(weaponMotion->mInfo->getResourceBase(weaponMotion, charaId));
            CMcaFile mca(mObject->mWeaponMotionData);
            mObject->mWeaponMotion = CfRes::getScene()->createItemAnim(mca.mResFile, name.c_str());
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

// State 3: loaded. Clear the request while the character may not change,
// and drop the models when a release is requested.
void cf::CfResPcImpl::checkUnload() {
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
        mObject->mLoadFlags &= ~(LOAD_MASK_PARTS | cf::CfObject::LOAD_UNLOAD);
        mState = STATE_REQUEST;
    }
}

// Run the handler of the current state while the object has a table row.
void cf::CfResPcImpl::update()
{
    static void (cf::CfResPcImpl::*table[4])() = {
        &cf::CfResPcImpl::requestFiles,
        &cf::CfResPcImpl::buildModel,
        &cf::CfResPcImpl::buildWeapons,
        &cf::CfResPcImpl::checkUnload,
    };
    if (mEntryIndex >= 0 && mState < STATE_COUNT) {
        (this->*table[mState])();
    }
}


