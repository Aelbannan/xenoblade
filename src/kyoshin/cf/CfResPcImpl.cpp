// Resources of the playable characters: body parts, motion, weapons, sound, effects.

#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfResTag.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfResPcImpl.hpp"
#include "kyoshin/cf/CfResBuffer.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfCamEventApi.hpp"
// NOTE:
// getBdatStringColumnValue declaration clashes with code_801862C0.hpp's
// `int` spelling (pulled in via harness_catalog.hpp). The two static members
// this TU needs are declared in CfResPcImpl.hpp instead.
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
#include "libs/monolib/src/scn/CScnItemModel.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

using namespace cf;

cf::CfResPcImpl::CfResPcImpl(CfObjectMove* parent)
    : mWeaponMotionEntry(0), mReloadDelay(3), mKeepPartIds(0) {
    mObject = parent;
    if (parent != 0) {
        parent->field_0x8E = 0;
    }
    memset(mResIds, 0, sizeof(mResIds));
    mMotionEntryIndex = -1;
    field_3A = -1;
    mWeaponMotionEntryIndex = -1;
}

// The object is sound-enabled (mObjectFlags bit 0x200000) and its move is active.
inline bool cf::CfResPcImpl::isParentLive() const {
    return (mObject->mObjectFlags & cf::CfObject::OBJ_WEAPON_VISIBLE) != 0 && mObject->isReady() != 0;
}

// Close the sound record of the character.
cf::CfResPcImpl::~CfResPcImpl() {
    s16 state = mSharedSlot;
    if (state >= 0) {
        bool live = isParentLive();
        if (live) {
            CfSoundMan_CloseRecord(state + 2);
        }
    }
}

int cf::CfResPcImpl::isReady() const
{
    return (unsigned int)mState >= 3;
}

// Playable characters.
int cf::CfResPcImpl::getObjectTypeMask() { return cf::CfObject::KIND_PC; }

// Drop the models and forget the shared table entries.
void cf::CfResPcImpl::release() {
    mObject->releaseWeaponMotion();
    mObject->releaseMotion();
    mObject->detachEffects();
    mObject->releaseModel();
    mObject->mModelData = 0;
    mObject->mMotionData = 0;
    mObject->mWeaponMotionData = 0;
    mObject->resetAct();
    mMotionEntryIndex = -1;
    field_3A = -1;
    mWeaponMotionEntryIndex = -1;
    mWeaponMotionEntry = 0;
}

// Objects on shared table entries (bit 31) only: invalidate the motion entry
// first, so that it is read again (used when the voice language changes).
void cf::CfResPcImpl::forceReload() {
    if (mObject->mKindFlags & 0x80000000) {
        int res = getResId(0);
        if (res != 0) {
            ResInfoTable* inst = CfRes_getInstanceField();
            s16 state = mMotionEntryIndex;
            if (inst != 0 && state > 0) {
                CfRes_tryReregisterSlot(state, res);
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
        setResId(0, buf.w00);
        setResId(1, buf.w04);
        setResId(2, buf.w08);
        setResId(4, buf.w0C);
        setResId(3, buf.w10);
        setResId(5, buf.w14);
        setResId(6, buf.w18);
    }
    if (buf.h1E != 0) {
        setResId(7, buf.w18);
    }
    mObject->mWeaponMounts[0] = buf.h1C;
    mObject->mWeaponMounts[1] = buf.h1E;
    mObject->mWeaponIds[0] = buf.h20;
    mObject->mWeaponIds[1] = buf.h22;
    mObject->mLoadFlags |= cf::CfObject::LOAD_REQUEST;
    mState = 0;
    mReloadDelay = 3;
    mObject->mLoadFlags |= cf::CfObject::LOAD_REQUEST;
}

// Play a sound of the character's record and give it the priority when one is
// given. arg3 is never read.
void cf::CfResPcImpl::playSound(int soundId, int arg3, int priority, f32 volume, f32 maxVolume) {
    s16 state = mSharedSlot;
    if (state >= 0 && isParentLive()) {
        cf::CfSoundSlot* slot = CfSoundMan_TouchSlotById((u16)CfSoundMan_PlayActorParam(state + 2, soundId, mObject->mObjectId, volume, maxVolume));
        if (slot != 0 && priority != 0 && slot->mHandle.IsAttachedSound()) {
            slot->mHandle.detail_GetAttachedSound()->SetPlayerPriority(priority);
        }
    }
}

void cf::CfResPcImpl::stopSound(int soundId, int fade) {
    s16 state = mSharedSlot;
    if (state >= 0 && isParentLive()) {
        CfSoundMan_StopSlotByMode(state + 2, soundId, fade);
    }
}

void cf::CfResPcImpl::pauseSound(int soundId, bool pause, int fade) {
    s16 state = mSharedSlot;
    if (state >= 0 && isParentLive()) {
        CfSoundMan_PauseSlotByMode(state + 2, soundId, pause, fade);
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
    cf::CfObjectMove* parent = mObject;
    if (parent->mKindFlags & cf::CfObject::KIND_PC) {
        s16 state = mEntryIndex;
        result = parent->mDataIndex;
        if (state < 0) {
            return 0;
        }
        u32 token = (cf::CfBdat::resolveWpnTok(CtrlObjectParam_GetCharEntry(result)->field_0E[5]) >> 20) & 0x7F;
        if ((result == 4 || (u32)(result - 0xC) <= 1) && token == 0x2B) {
            result = (result << 20) | 0x3800AC0A;
        } else {
            result = (result << 20) | 0x3800000A;
        }
        CfRes_tryResolveByBits(state, result, 3);
    }
    return result;
}

// Drop the effect archive that createEffect creates effects from.
void cf::CfResPcImpl::releaseEffectRes() {
    ResInfoEntry* entry = mObject->mEffectResEntry;
    if (entry != 0) {
        entry->field_0x2C->cancelPendingRead(entry);
        if (mObject->mKindFlags & cf::CfObject::KIND_PC) {
            CfRes_releaseCachedBase(mObject->mEffectResEntry, true);
        }
    }
    mObject->mEffectResEntry = 0;
    mObject->mEffectResToken = 0;
}

// Request a body part model (slot 1..5) and note it in the matching load flag.
int cf::CfResPcImpl::requestResourceByBits(u32 token, u32 part) {
    if (token == 0) {
        return 0;
    }
    s16 state = mEntryIndex;
    if (state < 0) {
        return 0;
    }
    int ret = CfRes_tryResolveByBits(state, token, 3);
    bool ok = ret != 0;
    if (ok) {
        setResId(part, token);
        if ((int)part == 1) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_MODEL;
        } else if ((int)part == 2) {
            mObject->mLoadFlags |= 0x40;
        } else if ((int)part == 3) {
            mObject->mLoadFlags |= 0x80;
        } else if ((int)part == 4) {
            mObject->mLoadFlags |= 0x100;
        } else if ((int)part == 5) {
            mObject->mLoadFlags |= 0x200;
        }
        mState = 1;
    }
    return ok;
}

// The low bits of a part token are its slot.
int cf::CfResPcImpl::requestModel(u32 id) {
    return requestResourceByBits(id, id & 0x3FF);
}

// Request the motion file, from the shared table for objects with bit 31.
int cf::CfResPcImpl::requestMotion(int id) {
    s16 v = mEntryIndex;
    if (v < 0) {
        return 0;
    }
    int ret;
    if (mObject->mKindFlags & 0x80000000) {
        ret = CfRes_tryResolveType0(mMotionEntryIndex, id, 5);
    } else {
        ret = CfRes_tryResolveByBits(v, id, 3);
    }
    bool ok = ret != 0;
    if (ok) {
        setResId(0, id);
        mObject->mLoadFlags |= cf::CfObject::LOAD_MOTION;
        mState = 1;
    }
    return ok;
}

// Request the motion file of the weapon models.
int cf::CfResPcImpl::requestWeaponMotion(int id) {
    s16 v = mEntryIndex;
    if (v < 0) {
        return 0;
    }
    int ret;
    if (mObject->mKindFlags & 0x80000000) {
        ret = CfRes_tryResolveType0(mWeaponMotionEntryIndex, id, 5);
    } else {
        ret = CfRes_tryResolveByBits(v, id, 3);
    }
    bool ok = ret != 0;
    if (ok) {
        mObject->mLoadFlags |= cf::CfObject::LOAD_WEAPON_MOTION;
        if ((u32)mState > 1) {
            mState = 2;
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
    int ret = CfRes_tryResolveByBits(state, cf::CfBdat::resolveWpnTok(id), 3);
    bool ok = ret != 0;
    setResId(6, id);
    if (ok) {
        if ((int)hand == 1) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_WEAPON1;
        } else {
            mObject->mLoadFlags |= cf::CfObject::LOAD_WEAPON0;
        }
        if (mState > 1) {
            mState = 2;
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
    if (!(mObject->mKindFlags & 0x80000000)) {
        return;
    }
    if (CfRes_getInstanceField() == 0) {
        return;
    }
    for (int i = 0; i < 3; i++) {
        s16 state = (&mMotionEntryIndex)[i];
        if (state < 0) {
            continue;
        }
        if (mObject->mKindFlags & 0x10000) {
            continue;
        }
        ResInfoEntry* obj = CfRes_getEneNpcEntry(state);
        if (obj == 0) {
            continue;
        }
        if (obj->field_0x04 != (u32)getResId(0)) {
            continue;
        }
        obj->field_0x38++;
        if (mObject->mLoadFlags & cf::CfObject::LOAD_REQUEST) {
            obj->field_0x3A++;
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
        mObject->mModelData = 0;
        mObject->mMotionData = 0;
        mObject->mWeaponMotionData = 0;
        mMotionEntryIndex = -1;
        field_3A = -1;
        mWeaponMotionEntryIndex = -1;
        mObject->mLoadFlags &= 0xFFD88C0C;
        mObject->mLoadFlags |= 0x4;
        s16 state = mSharedSlot;
        mState = 0;
        mReloadDelay = 3;
        if (state >= 0) {
            CfRes_decTblRefByIdx(state);
        }
    } else {
        s16 state = mSharedSlot;
        if (state >= 0) {
            int result = requestBattleMotion();
            CfRes_setTblHandle(state, result);
        }
        mObject->mLoadFlags &= ~0x4;
        mObject->mLoadFlags |= cf::CfObject::LOAD_REQUEST;
        mReloadDelay = 3;
    }
}

// The weapon's effect archive (token type 15); not requested for shared (bit 31)
// objects.
inline void cf::CfResPcImpl::requestWeaponEffect(u32 token) {
    if (mEntryIndex >= 0 && !(mObject->mKindFlags & 0x80000000)) {
        if (CfRes_tryResolveByBits(mEntryIndex, token, 3) != 0) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_EFFECT;
        }
    }
}

// The weapon's sound archive (token type 20).
inline void cf::CfResPcImpl::requestWeaponSound(u32 token) {
    if (token != 0 && mEntryIndex >= 0) {
        if (CfRes_tryResolveByBits(mEntryIndex, token, 3) != 0) {
            mObject->mLoadFlags |= cf::CfObject::LOAD_SOUND;
            mState = 1;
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
            requestWeaponEffect((part << 10) | 0x78000000 | ((u32)mObject->mDataIndex << 20));
            requestWeaponSound((part << 10) | 0xA0000000 | ((u32)mObject->mDataIndex << 20));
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
    mObject->mModelData = 0;
    mObject->mMotionData = 0;
    mMotionEntryIndex = -1;
    field_3A = -1;
    mWeaponMotionEntryIndex = -1;
    mWeaponMotionEntry = 0;
    if (cf::CfGameManager::isMapReady() == 0) {
        return;
    }
    if (!(mObject->mObjectFlags & cf::CfObject::OBJ_VISIBLE)) {
        return;
    }
    if (mEntryIndex < 0) {
        return;
    }
    bool cond = gmTestGameFlags(0x2000400) || gmTestGameFlags(0x40000);
    ResInfoTable* inst = CfRes_getInstanceField();
    if (mObject->testFlags6C(0x2)) {
        mObject->mLoadFlags &= ~(cf::CfObject::LOAD_REQUEST | cf::CfObject::LOAD_UNLOAD);
        return;
    }
    if (!mObject->testFlags6C(0x1)) {
        return;
    }
    if (mReloadDelay > 0) {
        mReloadDelay--;
        return;
    }
    int v034_0 = getResId(0);
    int v034_6 = getResId(6);
    int runSync = 1;
    if (mObject->mKindFlags & 0x80000000) {
        int reloadReady = 0;
        if (inst != 0) {
            int ret;
            if (cond != 0) {
                ret = CfRes_tryDelegateLoad1(v034_0, 4);
            } else {
                ret = CfRes_tryDelegateLoad0(v034_0, 4);
            }
            runSync = 0;
            if (ret != 0) {
                u32 sp18;
                u32 sp14;
                ResInfoEntry* found = inst->findResEntry((u32)v034_0, &sp18, &sp14);
                if (found != 0) {
                    mMotionEntryIndex = (u16)sp14;
                    reloadReady = 1;
                    found->field_0x0C = 0;
                }
                if (v034_6 != 0 &&
                    ((mObject->mLoadFlags & 0x80000) || (mObject->mLoadFlags & 0x100000))) {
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
    cf::CtrlObjectParamEntry* charData = CtrlObjectParam_GetCharEntry(mObject->mDataIndex);
    u32 idx = 0;
    for (int i = 1; i <= 5; i++, idx++) {
        int v = getResId(i);
        u32 slotRes;
        if (mObject->mKindFlags & cf::CfObject::KIND_NPC) {
            slotRes = charData->getSlotRes((u16)(i - 1));
        } else if (mKeepPartIds != 0) {
            slotRes = (u32)v;
        } else {
            slotRes = bdatPcPartsRes(mObject->mDataIndex, (s16)(u16)charData->field_0E[(u16)idx], (u16)(idx + 1), 0);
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
        if (mObject->mLoadFlags & 0x100000) {
            CfSpawnRecord buf;
            cf::CfGameManager::fillPcSpawnRecord(mObject->mDataIndex, &buf, mObject->mKindFlags >> 31, 0);
            mObject->mWeaponMounts[0] = buf.h1C;
            mObject->mWeaponMounts[1] = buf.h1E;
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
    int v6 = getResId(6);
    if (v6 != 0) {
        token = (v6 & 0x07F00000) | 0x58000400;
    }
    if (mObject->mKindFlags & cf::CfObject::KIND_PC) {
        if (token != 0) {
            requestWeaponMotion(token);
        }
    } else if ((mObject->mKindFlags & 0x80000000) && runSync != 0 &&
               (gmGameFlags & 0x40000) && inst != 0 && token != 0) {
        u32 sp10 = 0xFFFFFFFF;
        ResInfoEntry* res = 0;
        if (cf::CfGameManager::isActiveMember(mObject->mDataIndex) != 0) {
            res = (ResInfoEntry*)inst->findMidEntry((u32)token, &sp10);
        }
        if (res != 0) {
            mWeaponMotionEntry = res;
            mWeaponMotionEntryIndex = -1;
            mObject->mLoadFlags |= cf::CfObject::LOAD_WEAPON_MOTION;
        } else if (CfRes_tryDelegateLoad1(token, 4) != 0) {
            u32 spC;
            u32 sp8;
            ResInfoEntry* found = inst->findResEntry((u32)token, &spC, &sp8);
            if (found != 0) {
                mWeaponMotionEntryIndex = (u16)sp8;
                mObject->mLoadFlags |= cf::CfObject::LOAD_WEAPON_MOTION;
                found->field_0x0C = 0;
            }
        }
    }
}


// The model file the character model is built from.
inline u8* cf::CfResPcImpl::getBodyRes() {
    u8* res = 0;
    if (getResId(1) != 0) {
        if (mEntryIndex < 0) {
            res = 0;
        } else {
            u16 pcNo = mObject->mDataIndex;
            ResInfoEntry* parts = CfRes_getPcEntry(mEntryIndex, 0);
            res = (u8*)parts[1].field_0x2C->getResourceBase(&parts[1], pcNo);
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
    ResInfoEntry* a = CfRes_getPcEntry(state, 0);
    ResInfoEntry* b = CfRes_getPcMotionEntry(state);
    ResInfoEntry* c = CfRes_getPcEffectEntry(state);
    ResInfoEntry* f = CfRes_getPcBattleMotionEntry(state);
    bool usesSharedEntry = mObject->mKindFlags & 0x80000000;
    if (usesSharedEntry) {
        b = CfRes_getEneNpcEntry(mMotionEntryIndex);
        c = 0;
    }
    int ok = 1;
    int v = getResId(0);
    if (b->field_0x04 != (u32)v) {
        mObject->mLoadFlags &= 0xFFD88C0F;
        mState = 0;
        // Log the mismatching resource handle through the format string.
        ml::FixStr<128> msg(true);
        int v1 = getResId(0);
        int v2 = getResId(0);
        msg.format("%s(%x)", Tok_FormatRes(v2)->c_str(), v1);
        return;
    }
    if (mObject->testFlags6C(0x2)) {
        mObject->mLoadFlags &= 0xFFD88C0E;
        mState = 0;
        return;
    }
    int flag = 0;
    if (mObject == cf::CfGameManager::getPlayer(0) &&
        gmGameFlags.test(0x4000)) {
        // Position the player: add a fixed offset to its current position,
        // optionally corrected by ScnColi_GetGroundMotion, then place it (slot +0xB8).
        ml::CVec3 pos = *mObject->getPosVector();
        ml::CVec3 work = pos + ml::CVec3(0.0f, 2.0f, 0.0f);
        ml::CVec3 scratch;
        if (ScnColi_GetGroundMotion(&work, &scratch, 0, 0, 0, -8.0f, 0.0f) != 0) {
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
            int v2 = getResId(i);
            if (v2 != 0) {
                ResInfoEntry* e = &a[i];
                if ((e->field_0x2C)->isInUse(e) == 0) {
                    ok = 0;
                    break;
                }
            }
        }
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_MOTION) {
        if ((b->field_0x2C)->isInUse(b) == 0) {
            ok = 0;
        }
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION) {
        if ((f->field_0x2C)->isInUse(f) == 0) {
            ok = 0;
        }
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_EFFECT) {
        if ((c->field_0x2C)->isInUse(c) == 0) {
            ok = 0;
        }
    }
    u32 f64 = mObject->mKindFlags;
    if ((f64 & 0x80000000) && !(f64 & 0x10000) && gmGameFlags.test(0x09800000)) {
        return;
    }
    if (ok == 0) {
        return;
    }
    if (cf::CfGameManager::isMapReady() == 0) {
        return;
    }
    mState++;
    mtl::MemManager::setMemInitFlag(false);
    if ((mObject->mLoadFlags & cf::CfObject::LOAD_MODEL) && mObject->mModel == 0) {
        mObject->mModelData = getBodyRes();
        CScnItemModel* hnd = CfRes_getScene()->loadModel((nw4r::g3d::ResFileData*)mObject->mModelData, -1, 1);
        CScnItemModelNw4r* d = dynamic_cast<CScnItemModelNw4r*>(hnd);
        mObject->setModel(d);
        mObject->mModel->resetAnimAtC("JUspA");
        mObject->mModel->flags7A4.set(0x400000);
        if (mObject->mModel != 0) {
            reinterpret_cast<CScnItemModel*>(mObject->mModel)->vfunc64(0);
        }
        for (int i = 2; i <= 5; i++) {
            int v2 = getResId(i);
            if (v2 != 0) {
                u8* res = (u8*)(a[i].field_0x2C)->getResourceBase(&a[i], slot);
                if (*(u32*)res != 0) {
                    ((CScnItemModel*)mObject->mModel)->attachModel((nw4r::g3d::ResFileData*)res);
                }
            }
        }
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_MOTION) {
        ml::FixStr<64> name(true);
        if (mObject->mMotion == 0) {
            Tok_FormatStr(name, b->field_0x04, 1, 0);
            mObject->mMotionData = (u8*)(b->field_0x2C)->getResourceBase(b, slot);
            mObject->mMotion = initMcaFile(CfRes_getScene(),
                                                         mObject->mMotionData,
                                                         name.c_str());
        }
        if (mObject->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION) {
            if (mObject->mBattleMotion == 0) {
                Tok_FormatStr(name, f->field_0x04, 1, 0);
                mObject->mBattleMotionData = (u8*)(f->field_0x2C)->getResourceBase(f, slot);
                mObject->mBattleMotion = initMcaFile(CfRes_getScene(),
                                                              mObject->mBattleMotionData,
                                                              name.c_str());
            }
        }
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_EFFECT) {
        mObject->mEffectResEntry = c;
        int v6 = getResId(6);
        mObject->mEffectResToken = ((u32)mObject->mDataIndex << 20) | 0x78000000 | (((u32)v6 >> 20 & 0x7F) << 10);
    }
    mtl::MemManager::setMemInitFlag(true);
    bool b20 = mObject->mObjectFlags & cf::CfObject::OBJ_VISIBLE;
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
    if (b20 != 0) {
        mObject->mObjectFlags |= cf::CfObject::OBJ_VISIBLE;
    }
    mObject->setRunSpeed(gCharacterGravity);
    mObject->setWalkSpeed(0.5f * gCharacterGravity);
    if (mObject->mKindFlags & cf::CfObject::KIND_PC) {
        mObject->startAct(1, 0, -1, 1);
        if (flag != 0) {
            if (mObject->mTarget[0] != 0) {
                mObject->mTarget[0]->startFall();
                mObject->mTarget[0]->field4EC.set(0x40);
            }
        }
    }
    open();
}

// Cancel the reads that the load flags name and clear the flags.
void cf::CfResPcImpl::cancelRequests() {
    s16 state = mEntryIndex;
    ResInfoEntry* motion = CfRes_getPcMotionEntry(state);
    ResInfoEntry* effect = CfRes_getPcEffectEntry(state);
    ResInfoEntry* sound = CfRes_getPcSoundEntry(state);
    ResInfoEntry* weapon = CfRes_getPcWeaponEntry(state);
    ResInfoEntry* weaponMotion = CfRes_getPcWeaponMotionEntry(state);
    ResInfoEntry* battleMotion = CfRes_getPcBattleMotionEntry(state);
    if (mObject->mLoadFlags & cf::CfObject::LOAD_EFFECT) {
        effect->field_0x2C->cancelPendingRead(effect);
        CfRes_releaseCachedBase(effect, true);
    }
    if (mObject->mLoadFlags & (cf::CfObject::LOAD_WEAPON0 | cf::CfObject::LOAD_WEAPON1)) {
        weapon->field_0x2C->cancelPendingRead(weapon);
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_WEAPON_MOTION) {
        weaponMotion->field_0x2C->cancelPendingRead(weaponMotion);
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_SOUND) {
        sound->field_0x2C->cancelPendingRead(sound);
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION) {
        battleMotion->field_0x2C->cancelPendingRead(battleMotion);
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_MOTION) {
        motion->field_0x2C->cancelPendingRead(motion);
    }
    mObject->mLoadFlags &= 0xFFD88C0F;
    mState = 0;
}

// State 2: build the weapon models and attach them to the character, then load
// the weapon motion.
void cf::CfResPcImpl::open() {
    u32 slot = mObject->mDataIndex;
    s16 state = mEntryIndex;
    ResInfoEntry* entry_c = CfRes_getPcSoundEntry(state);
    ResInfoEntry* entry_d = CfRes_getPcWeaponEntry(state);
    ResInfoEntry* entry_e = CfRes_getPcWeaponMotionEntry(state);
    int ok = 1;
    if (mObject->mKindFlags & 0x80000000) {
        if (mObject->testFlags6C(0x20000)) {
            ResInfoEntry* installed = mWeaponMotionEntry;
            s16 index = mWeaponMotionEntryIndex;
            if (installed != 0) {
                entry_e = installed;
            } else if (index >= 0) {
                entry_e = CfRes_getEneNpcEntry(index);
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
        (entry_d->field_0x2C)->isInUse(entry_d) == 0) {
        ok = 0;
    }
    if ((mObject->mLoadFlags & cf::CfObject::LOAD_WEAPON_MOTION) &&
        (entry_e->field_0x2C)->isInUse(entry_e) == 0) {
        ok = 0;
    }
    if ((mObject->mLoadFlags & cf::CfObject::LOAD_SOUND) &&
        (entry_c->field_0x2C)->isInUse(entry_c) == 0) {
        ok = 0;
    }
    if (ok != 0) {
        mState++;
        mObject->clearStatusEffects();
        mtl::MemManager::setMemInitFlag(false);
        CScnItemModelNw4r* obj98 = mObject->mModel;
        if ((mObject->mLoadFlags & cf::CfObject::LOAD_WEAPON0) && mObject->mWeaponModels[0] == 0) {
            mObject->mWeaponResFile = (nw4r::g3d::ResFileData*)(entry_d->field_0x2C)->getResourceBase(entry_d, slot);
            if (((cf::CfResPc700Obj*)mObject->mWeaponResFile)->field_00 != 0) {
                mObject->mWeaponModels[0] = (CScnItemModel*)scnImN4BuildByIdx(gmScene, mObject->mWeaponResFile, -1, 0, 0, 0x70);
                if (mObject->mWeaponModels[0] != 0) {
                    mObject->mWeaponModels[0]->flags7A4.set(0x400000);
                }
                if (obj98 != 0 && mObject->mWeaponModels[0] != 0) {
                    if (!(mObject->mKindFlags & cf::CfObject::KIND_PC) || !(gmGameFlags & 0x2040400)) {
                        f32 rate = mObject->getTransparency();
                        mObject->mWeaponModels[0]->vfunc48(rate);
                    }
                    if (obj98->vfuncC4((CScnItemModel*)mObject->mWeaponModels[0], cf::CfBdat::getBdatStringEntry(mObject->mWeaponMounts[0]), 0) == 0) {
                        mObject->releaseWeapon(0);
                    } else {
                        scnImN4SetShadowNd(obj98, cf::CfBdat::getBdatStringEntry(mObject->mWeaponMounts[0]), 1);
                        if (slot <= 10) {
                            scnImN4StampShadNd(obj98, cf::CfBdat::getBdatStringEntry(mObject->mWeaponMounts[0]), shadowSize[slot - 1][0], shadowSize[slot - 1][1]);
                        }
                        mObject->mWeaponModels[0]->vfunc9C(2, 0);
                    }
                }
            }
        }
        if ((mObject->mLoadFlags & cf::CfObject::LOAD_WEAPON1) && mObject->mWeaponModels[1] == 0) {
            mObject->mWeaponResFile = (nw4r::g3d::ResFileData*)(entry_d->field_0x2C)->getResourceBase(entry_d, slot);
            if (((cf::CfResPc700Obj*)mObject->mWeaponResFile)->field_00 != 0) {
                mObject->mWeaponModels[1] = (CScnItemModel*)scnImN4BuildByIdx(gmScene, mObject->mWeaponResFile, -1, 0, 0, 0x70);
                if (mObject->mWeaponModels[1] != 0) {
                    mObject->mWeaponModels[1]->flags7A4.set(0x400000);
                }
                if (obj98 != 0 && mObject->mWeaponModels[1] != 0) {
                    if ((mObject->mKindFlags & cf::CfObject::KIND_PC) && (gmGameFlags & 0x2040400)) {
                        mObject->mWeaponModels[1]->vfunc48(1.0f);
                    } else {
                        f32 rate = mObject->getTransparency();
                        mObject->mWeaponModels[1]->vfunc48(rate);
                    }
                    if (obj98->vfuncC4((CScnItemModel*)mObject->mWeaponModels[1], cf::CfBdat::getBdatStringEntry(mObject->mWeaponMounts[1]), 0) == 0) {
                        mObject->releaseWeapon(1);
                    } else {
                        scnImN4SetShadowNd(obj98, cf::CfBdat::getBdatStringEntry(mObject->mWeaponMounts[1]), 1);
                        if (slot <= 10) {
                            scnImN4StampShadNd(obj98, cf::CfBdat::getBdatStringEntry(mObject->mWeaponMounts[1]), shadowSize[slot - 1][0], shadowSize[slot - 1][1]);
                        }
                        mObject->mWeaponModels[1]->vfunc9C(2, 0);
                    }
                }
            }
        }
        if ((mObject->mLoadFlags & cf::CfObject::LOAD_WEAPON_MOTION) && mObject->mWeaponMotion == 0) {
            ml::FixStr<64> buf(true);
            Tok_FormatStr(buf, entry_e->field_0x04, 1, 0);
            mObject->mWeaponMotionData = (u8*)(entry_e->field_0x2C)->getResourceBase(entry_e, slot);
            CMcaFile mca(mObject->mWeaponMotionData);
            mObject->mWeaponMotion = CfRes_getScene()->createItemAnim((nw4r::g3d::ResFileData*)mca.mDataAdj, buf.c_str());
            mObject->setupWeaponActs();
        }
        if (!(mObject->mObjectFlags & cf::CfObject::OBJ_VISIBLE)) {
            for (int i = 0; i < 2; i++) {
                if (mObject->mWeaponModels[i] != 0) {
                    ((CScnItemModel*)mObject->mWeaponModels[i])->setFlag2OnTree(0);
                }
            }
        }
        mtl::MemManager::setMemInitFlag(true);
        if (mObject->mImpl != 0) {
            mObject->mImpl->pushEventId();
        }
    }
}

// State 3: loaded. Clear the reload request while the character may not change,
// and drop the models when a release is requested.
void cf::CfResPcImpl::reloadStateMachine() {
    cf::CfObjectMove* parent = mObject;
    u32 flags6C = parent->mLoadFlags;
    if (flags6C & cf::CfObject::LOAD_REQUEST) {
        int ok = 1;
        if (parent->mKindFlags & cf::CfObject::KIND_PC) {
            // The parent is the CfObjectMove subobject of an actor; the
            // downcast carries the retail null-guarded subi.
            if (static_cast<cf::CfObjectActor*>(parent)->isDead() != 0) {
                ok = 0;
            }
        }
        if (ok == 0) {
            mObject->mLoadFlags &= ~(cf::CfObject::LOAD_REQUEST | cf::CfObject::LOAD_UNLOAD);
        }
    } else if (flags6C & cf::CfObject::LOAD_UNLOAD) {
        mMotionEntryIndex = -1;
        field_3A = -1;
        mWeaponMotionEntryIndex = -1;
        parent->releaseModelAndMotion();
        mObject->mLoadFlags &= 0xFFD88C0D;
        mState = 0;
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
    if (mEntryIndex >= 0 && mState < 4) {
        (this->*table[mState])();
    }
}


