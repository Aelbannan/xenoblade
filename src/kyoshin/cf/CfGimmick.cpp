#include "kyoshin/cf/CActParamAnimGame.hpp"
#include <cstdio>
#include <cstring>

#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CTaskGameImports.hpp"   // getInstance (CfObjectManager)
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include <nw4r/math.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfGameManager.hpp"   // cf::CfGameManager
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CSystemWindow.hpp"

// Defined in front of the functions: their order gives that of the constants.
f32 gGimmickFadeRate = 1.0f; // name-guess
float gGimmickMoveRateScale = 1.0f;
ml::CVec3 gGimmickPlayerPos; // name-guess
int gGimmickLodSeenBits[10]; // name-guess
char gGimmickMessageBuffer[128];
f32 gGimmickPlayerRotY; // name-guess
const cf::CfObjectPoint* gGimmickTouchedObject; // name-guess
u32 gGimmickRowOffset; // name-guess
u32 gGimmickPartyFlags; // name-guess
u16 gGimmickEnvSound; // name-guess

// Shared bdat column names. The area letter and digit are patched in place.
char* gGimmickBdatColumns[18] = {
    "A_posX", "A_posY", "A_posZ",
    "A_area_x", "A_area_py", "A_area_my",
    "A_area_z", "A_area_rx", "A_area_ry",
    "A_area_rz", "A_rectype",
    "gimID", "MSGID",
    "S_FLG_MIN", "S_FLG_MAX", "quest_FLG",
    "quest_STFLG", "name1",
};
const char* gGimmickFallbackName[2] = { "MESS ERR", nullptr };

using namespace cf;

CfGimmick::CfGimmick() {
    mRowId = 0;
    mSoundHandle = 0;
    mRectype = 0;
    mMapObjId = 0;
    mMsgId = 0;
    mStoryMin = 0;
    mStoryMax = 0;
    mEffectObj = nullptr;
    mMarker.mObject = nullptr;
    mLod[0] = mLod[1] = mLod[2] = mLod[3] = 0;
    mStateFlags = 0;
}

CfGimmick::~CfGimmick() {}

void CfGimmick::releaseEffect(CfObjectEff* eff) {
    if (mEffectObj != eff) return;
    mEffectObj->mListener = nullptr;
    mEffectObj = nullptr;
}

void CfGimmick::updateColliderMatrix() {
    mCollider.BuildColliderMtx(&mPos, &mRot);
}

// Hands `value` to the running effect.
void cf::CfGimmick::PushRefreshValue(float value) {
    if (mEffectObj == nullptr)
        return;
    mEffectObj->setActSpeed(value);
}

// Build a rotation/placement matrix for the gimmick's collider box from its
// axis-extents (extents[0..3]), its position and its rotation, then invert it
// in place.  kind records which placement shape was selected.
void CfGimmickCollider::BuildColliderMtx(const ml::CVec3* position, const ml::CVec3* rotation) {
    const ml::CVec3& pos = *position;

    if (extents[2] > 0.0f)
        extents[2] = -extents[2];

    if (0.0f == extents[0] && 0.0f == extents[1] &&
        0.0f == extents[3]) {
        kind = 0;
        return;
    }

    if (extents[3]) {
        // With depth: a box around the position.
        ml::CVec3 v(extents[0], extents[1], extents[3]);
        if (v.y < -extents[2])
            v.y = -extents[2];
        distance = v.lenSq();
        if (rotation->x || rotation->y || rotation->z) {
            kind = 4;
            matrix.setRotXYZ(*rotation);
            matrix.replaceTranslation(pos);
        } else {
            kind = 3;
            matrix.setTranslation(pos);
        }
    } else {
        // No depth: a cylinder; only its tilt needs the matrix.
        if (rotation->x || rotation->z) {
            ml::CVec3 v(extents[0], extents[1], extents[3]);
            if (v.y < -extents[2])
                v.y = -extents[2];
            distance = v.lenSq();
            kind = 2;
            matrix.setRotXYZ(*rotation);
            matrix.replaceTranslation(pos);
        } else {
            kind = 1;
            matrix.setTranslation(pos);
        }
    }

    matrix.invert(&matrix);
}

// Play the sound at `pos`; it can be heard from 30 or `distance` away.
u32 cf::CfGimmick::playSoundAtPos(u16 id, const ml::CVec3* pos) {
    return CfSoundMan::playLinkedParam(1, id, pos,
                  1.0f, 30.0f);
}

u32 cf::CfGimmick::playSoundAtPosScaled(u16 id, const ml::CVec3* pos, f32 distance) {
    return CfSoundMan::playLinkedParam(1, id, pos,
                  1.0f, distance);
}

void cf::CfGimmick::StopManagedSound() {
    if (mSoundHandle != 0) {
        CfSoundMan::applySlotStop(1, mSoundHandle, 0xa);
        mSoundHandle = 0;
    }
}


// Reads the leading player, the screen fade and the game state once per frame, before the gimmicks run.
void cf::CfGimmick::updatePartyState(const cf::CfObjectPoint* touched, s32 skipPc1, s32 skipPc2) {
    gGimmickPartyFlags = 0;

    f32 rem = 1.0f - gmScene->getFadeColor()->a;
    if (rem < 1.0f) {
        gGimmickPartyFlags |= GIMMICK_PARTY_SCREEN_FADED;
        gGimmickFadeRate = 1.0f - gmScene->getFadeColor()->a;
    }

    if (cf::CfGameManager::getPlayer(0) != nullptr) {
        cf::CfObject* player = cf::CfGameManager::getPlayer(0);
        gGimmickPlayerPos = *player->getPosVector();
        gGimmickPlayerRotY = player->getRotY();
        gGimmickTouchedObject = touched;
        if (skipPc1) gGimmickPartyFlags |= GIMMICK_PARTY_SKIP_PC1;
        if (skipPc2) gGimmickPartyFlags |= GIMMICK_PARTY_SKIP_PC2;
        if (((cf::CfObjectMove*)player)->mTarget[0] != nullptr && player->isReady() && player->isVisible() &&
            (gmGameFlags & GAME_FLAG_FIELD_READY) != 0) {
            gGimmickPartyFlags |= GIMMICK_PARTY_PLAYER_READY;
        }
    } else {
        gGimmickPlayerPos.x = 30000.0f;
        gGimmickPlayerPos.y = 30000.0f;
        gGimmickPlayerPos.z = 30000.0f;
        gGimmickPlayerRotY = 0.0f;
        gGimmickTouchedObject = nullptr;
    }

    if (gmGameFlags & (GAME_FLAG_EVENT_STARTED | GAME_FLAG_REALTIME_EVENT | GAME_FLAG_BIT_29))
        gGimmickPartyFlags |= GIMMICK_PARTY_EVENT;
    if (!cf::CfGameManager::isInBattle())
        gGimmickPartyFlags |= GIMMICK_PARTY_NOT_IN_BATTLE;
}

void cf::CfGimmick::initPartyGlobals() {
    gGimmickMoveRateScale = 1.0f;
    gGimmickEnvSound = 0;
    for (int i = 0; i < 10; i++) gGimmickLodSeenBits[i] = -1;
}

void cf::CfGimmick::setRowOffset(u32 value) { gGimmickRowOffset = value; }

void CfGimmick::releaseEffectObj() {
    if (mEffectObj) {
        mEffectObj->mListener = nullptr;
        CfGameManager::releaseObject(mEffectObj);
        mEffectObj = nullptr;
    }
}

void CfGimmick::LoadBdatAreaPos(float* out, CBdat*, BdatHeader** holder) {
    // Read three adjacent bdat columns starting at each +2 prefix, converting
    // each integer cell to a scaled float written into the output vector.
    const char* const* col = gGimmickBdatColumns;
    out[0] = 0.01f * (f32)(s32)getBdatStringColumnValue(
        *holder, &col[0][2], mRowId).w;
    out[1] = 0.01f * (f32)(s32)getBdatStringColumnValue(
        *holder, &col[1][2], mRowId).w;
    out[2] = 0.01f * (f32)(s32)getBdatStringColumnValue(
        *holder, &col[2][2], mRowId).w;
}

void CfGimmick::LoadBdatAreaExtents(CfGimmickCollider* out, CBdat*, BdatHeader** holder) {
    const char* const* col = gGimmickBdatColumns;
    BdatValue rawA = getBdatStringColumnValue(
        *holder, &col[3][2], mRowId);
    out->extents[0] = 0.01f * (f32)rawA.h;
    BdatValue rawB = getBdatStringColumnValue(
        *holder, &col[4][2], mRowId);
    out->extents[1] = 0.01f * (f32)rawB.h;
    BdatValue rawC = getBdatStringColumnValue(
        *holder, &col[5][2], mRowId);
    out->extents[2] = 0.01f * (f32)rawC.h;
    BdatValue rawD = getBdatStringColumnValue(
        *holder, &col[6][2], mRowId);
    out->extents[3] = 0.01f * (f32)rawD.h;
}

void CfGimmick::LoadBdatClAreaExtents(CfGimmickCollider* out, CBdat*, BdatHeader** holder) {
    BdatValue rawA = getBdatStringColumnValue(*holder, "cl_area_x", mRowId);
    out->extents[0] = 0.01f * (f32)rawA.h;
    BdatValue rawB = getBdatStringColumnValue(*holder, "cl_area_py", mRowId);
    out->extents[1] = 0.01f * (f32)rawB.h;
    BdatValue rawC = getBdatStringColumnValue(*holder, "cl_area_my", mRowId);
    out->extents[2] = 0.01f * (f32)rawC.h;
    BdatValue rawD = getBdatStringColumnValue(*holder, "cl_area_z", mRowId);
    out->extents[3] = 0.01f * (f32)rawD.h;
}

void CfGimmick::LoadBdatAreaRotation(f32* out, CBdat*, BdatHeader** table) {
    const char* const* col = gGimmickBdatColumns;
    BdatValue rawA = getBdatStringColumnValue(
        *table, &col[7][2], mRowId);
    out[0] = (f32)rawA.s * ml::deg2rad;
    BdatValue rawB = getBdatStringColumnValue(
        *table, &col[8][2], mRowId);
    out[1] = (f32)rawB.s * ml::deg2rad;
    BdatValue rawC = getBdatStringColumnValue(
        *table, &col[9][2], mRowId);
    out[2] = (f32)rawC.s * ml::deg2rad;
}

void CfGimmick::LoadBdatAreaPosIndexed(f32* out, CBdat*, BdatHeader** holder, int v) {
    // The letter of the area is written into the column names.
    int c = v + 0x41;
    char* patch2 = gGimmickBdatColumns[2];
    patch2[0] = (u8)c;
    char* patch1 = gGimmickBdatColumns[1];
    patch1[0] = (u8)c;
    char* patch0 = gGimmickBdatColumns[0];
    patch0[0] = (u8)c;
    out[0] = 0.01f * (f32)(s32)getBdatStringColumnValue(
        *holder, gGimmickBdatColumns[0], mRowId).w;
    out[1] = 0.01f * (f32)(s32)getBdatStringColumnValue(
        *holder, gGimmickBdatColumns[1], mRowId).w;
    out[2] = 0.01f * (f32)(s32)getBdatStringColumnValue(
        *holder, gGimmickBdatColumns[2], mRowId).w;
}

void CfGimmick::LoadBdatAreaExtentsIndexed(CfGimmickCollider* out, CBdat*, BdatHeader** holder, int v) {
    char** col = gGimmickBdatColumns;
    u8 c = (u8)(v + 0x41);
    col[3][0] = col[4][0] = col[5][0] = col[6][0] = c;
    BdatValue rawA = getBdatStringColumnValue(*holder, col[3], mRowId);
    out->extents[0] = 0.01f * (f32)rawA.h;
    BdatValue rawB = getBdatStringColumnValue(*holder, col[4], mRowId);
    out->extents[1] = 0.01f * (f32)rawB.h;
    BdatValue rawC = getBdatStringColumnValue(*holder, col[5], mRowId);
    out->extents[2] = 0.01f * (f32)rawC.h;
    BdatValue rawD = getBdatStringColumnValue(*holder, col[6], mRowId);
    out->extents[3] = 0.01f * (f32)rawD.h;
}

void CfGimmick::LoadBdatAreaRotationIndexed(f32* out, CBdat*, BdatHeader** holder, int v) {
    char** col = gGimmickBdatColumns;
    u8 c = (u8)(v + 0x41);
    col[9][0] = c;
    col[8][0] = c;
    col[7][0] = c;
    BdatValue rawA = getBdatStringColumnValue(
        *holder, col[7], mRowId);
    out[0] = (f32)rawA.s * ml::deg2rad;
    BdatValue rawB = getBdatStringColumnValue(
        *holder, col[8], mRowId);
    out[1] = (f32)rawB.s * ml::deg2rad;
    BdatValue rawC = getBdatStringColumnValue(
        *holder, col[9], mRowId);
    out[2] = (f32)rawC.s * ml::deg2rad;
}

int cf::CfGimmick::isNamedDefeated(u16 flag) {
    int v = getGameFlag(flag + FLAG_NAMED);
    return (v == 1) ? 1 : 0;
}

int cf::CfGimmick::isFlagSet(u16 flag) {
    int v = getGameFlag(flag + FLAG_GIMMICK);
    return (v == 1) ? 1 : 0;
}


// Save flag of the gimmick in row `id`.
void cf::CfGimmick::setFlag(u32 id, u32 value) { setGameFlag(id + FLAG_GIMMICK, value); }

// Whether the leading player triggers the gimmick. `mask` holds RectypeFlag bits: with
// RECT_TRIGGER_TOUCH the player must touch the marker `obj` outside of battle, with RECT_FACING face it; then
// the checker of the placement kind decides.
int cf::CfGimmick::checkTriggerGated(u32 mask, CfGimmickCollider* gimmick, const ml::CVec3* point,
                  const f32* ang, const cf::CfObjectPoint* partyId) {
    if (mask & RECT_TRIGGER_TOUCH) {
        if ((gGimmickPartyFlags & GIMMICK_PARTY_NOT_IN_BATTLE) == 0)
            return 0;
        if (gGimmickTouchedObject == nullptr || partyId != gGimmickTouchedObject)
            return 0;
    }

    if (mask & RECT_FACING) {
        // The angle is read in a statement of its own, before the scale; one expression changes the code.
        f32 sa;
        f32 ca;
        f32 sb;
        f32 cb;
        {
            f32 a = ang[1];
            sa = nw4r::math::SinFIdx(40.743664f * a);
        }
        {
            f32 a = ang[1];
            ca = nw4r::math::CosFIdx(40.743664f * a);
        }
        {
            f32 b = gGimmickPlayerRotY;
            sb = nw4r::math::SinFIdx(40.743664f * b);
        }
        {
            f32 b = gGimmickPlayerRotY;
            cb = nw4r::math::CosFIdx(40.743664f * b);
        }
        if (sa * sb + ca * cb <= 0.0f)
            return 0;
        if (sa * (gGimmickPlayerPos.x - point->x) +
                ca * (gGimmickPlayerPos.z - point->z) >= 0.0f)
            return 0;
    }

    if (gGimmickCheckers[gimmick->kind](gimmick, &gGimmickPlayerPos, point))
        return 1;
    return 0;
}

// A party member counts for trigger queries while alive and not flagged 0x100000.
static inline bool cfIsPlayerActive(cf::CfObjectActor* base) {
    if (base != nullptr) {
        if (base->getHp() <= 0.0f)
            return false;
        cf::CActParamAnimGame* anim = base->mTarget[0];
        if (anim != nullptr && (anim->mMoveFlags & cf::CActParamAnimGame::MOVE_FALLING_DEEP)) {
            // The same flag is tested twice.
            int flag = anim->mMoveFlags & cf::CActParamAnimGame::MOVE_FALLING_DEEP;
            if (flag != 0)
                return false;
        }
        return true;
    }
    return false;
}

// Gimmick trigger query.
// `mask` holds RectypeFlag bits. With RECT_ENEMIES the enemies are scanned, with RECT_ENEMIES_AND_PARTY the party after
// them; without both the enemies during an event, else the party. Party members with a GIMMICK_PARTY_SKIP_ bit do not
// count.
int cf::CfGimmick::queryTrigger(u32 mask, CfGimmickCollider* gimmick, const ml::CVec3* point,
                  const f32* ang, const cf::CfObjectPoint* partyId) {
    int i;
    int partyValid = 0;
    if (mask & RECT_TRIGGER_TOUCH) {
        if ((gGimmickPartyFlags & GIMMICK_PARTY_NOT_IN_BATTLE) == 0)
            return 0;
        if (gGimmickTouchedObject == nullptr || partyId != gGimmickTouchedObject)
            return 0;
        partyValid = 1;
    }

    if (mask & RECT_FACING) {
        // Second variant: direction to the target and side test. The scaled angle is computed again for each call, with
        // a statement of its own to read it.
        f32 sa;
        f32 ca;
        f32 sb;
        f32 cb;
        {
            f32 a = ang[1];
            sa = nw4r::math::SinFIdx(40.743664f * a);
        }
        {
            f32 a = ang[1];
            ca = nw4r::math::CosFIdx(40.743664f * a);
        }
        {
            f32 b = gGimmickPlayerRotY;
            sb = nw4r::math::SinFIdx(40.743664f * b);
        }
        {
            f32 b = gGimmickPlayerRotY;
            cb = nw4r::math::CosFIdx(40.743664f * b);
        }
        if (sa * sb + ca * cb <= 0.0f)
            return 0;
        if (sa * (gGimmickPlayerPos.x - point->x) +
                ca * (gGimmickPlayerPos.z - point->z) >= 0.0f)
            return 0;
    }

    if (partyValid) {
        if (gGimmickCheckers[gimmick->kind](gimmick, &gGimmickPlayerPos, point))
            return 1;
    } else if (mask & (RECT_ENEMIES | RECT_ENEMIES_AND_PARTY)) {
        // Fight-list scan, then optionally the player scan.
        reslist<cf::CfObject*>* list = getEneObjList();
        for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
            if (gGimmickCheckers[gimmick->kind](gimmick, (*it)->getPosVector(), point))
                return 1;
        }
        if (mask & RECT_ENEMIES_AND_PARTY) {
            if (mask & RECT_LEADER) {
                cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
                if (cfIsPlayerActive(base)) {
                    if (gGimmickCheckers[gimmick->kind](gimmick, base->getPosVector(), point))
                        return 1;
                }
            } else {
                for (i = 0; i < 3; ++i) {
                    if (gGimmickPartyFlags & (0x10 << i))
                        continue;
                    cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
                    if (cfIsPlayerActive(base)) {
                        if (gGimmickCheckers[gimmick->kind](gimmick, base->getPosVector(), point))
                            return 1;
                    }
                }
            }
        }
    } else if (gGimmickPartyFlags & GIMMICK_PARTY_EVENT) {
        // Enemy list.
        reslist<cf::CfObject*>* list = getNpcObjList();
        for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
            if (gGimmickCheckers[gimmick->kind](gimmick, (*it)->getPosVector(), point))
                return 1;
        }
    } else if (mask & RECT_LEADER) {
        cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (cfIsPlayerActive(base)) {
            if (gGimmickCheckers[gimmick->kind](gimmick, base->getPosVector(), point))
                return 1;
        }
    } else {
        for (i = 0; i < 3; ++i) {
            if (gGimmickPartyFlags & (0x10 << i))
                continue;
            cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
            if (cfIsPlayerActive(base)) {
                if (gGimmickCheckers[gimmick->kind](gimmick, base->getPosVector(), point))
                    return 1;
            }
        }
    }
    return 0;
}

void cf::CfGimmick::freezeActors() {
    getGimmickGlobal()->mFlags |= CGimmickGlobal::FLAG_NO_CONTROL | CGimmickGlobal::FLAG_STOP_ACTORS | CGimmickGlobal::FLAG_NO_MAP_JUMP | CGimmickGlobal::FLAG_NO_MENU;
}

void cf::CfGimmick::forbidControl() {
    CGimmickGlobal* p = getGimmickGlobal();
    p->mFlags |= CGimmickGlobal::FLAG_NO_CONTROL | CGimmickGlobal::FLAG_NO_MAP_JUMP | CGimmickGlobal::FLAG_NO_MENU;
}

void cf::CfGimmick::setLockActive() {
    getGimmickGlobal()->mFlags |= CGimmickGlobal::FLAG_NO_SAVING | CGimmickGlobal::FLAG_LOCK_ACTIVE;
}

void cf::CfGimmick::forbidArtsAndMenu() {
    getGimmickGlobal()->mFlags |= CGimmickGlobal::FLAG_NO_ARTS | CGimmickGlobal::FLAG_NO_MAP_JUMP | CGimmickGlobal::FLAG_NO_MENU;
}

void cf::CfGimmick::forbidMapJump() {
    getGimmickGlobal()->mFlags |= CGimmickGlobal::FLAG_NO_MAP_JUMP;
}

void cf::CfGimmick::forbidMenu() {
    getGimmickGlobal()->mFlags |= CGimmickGlobal::FLAG_NO_MENU;
}

void cf::CfGimmick::setNaviOff() {
    getGimmickGlobal()->mFlags |= CGimmickGlobal::FLAG_NAVI_OFF;
}

void cf::CfGimmick::setWeatherArea(int enable, u32 area) {
    CGimmickGlobal* p = getGimmickGlobal();
    if (enable != 0) {
        p->mFlags |= CGimmickGlobal::FLAG_AREA_WEATHER;
    } else {
        p->mFlags &= ~CGimmickGlobal::FLAG_AREA_WEATHER;
    }
    getGimmickGlobal()->mWeatherArea = area;
}

void cf::CfGimmick::forbidSave() {
    getGimmickGlobal()->mFlags |= CGimmickGlobal::FLAG_NO_SAVING;
}

void cf::CfGimmick::hidePartyInCamEvent() {
    getGimmickGlobal()->mFlags |= CGimmickGlobal::FLAG_HIDE_PARTY;
}

void cf::CfGimmick::fadeOutParty(float frames) {
    float zero = 0.0f;
    for (s32 i = 0; i < 3; ++i) {
        CfObjectMove* player = CfGameManager::getPlayer(i);
        if (player != nullptr) {
            if (frames != zero) {
                player->setTransparency(zero);
                player->fadeOut(frames);
            } else {
                player->setTransparency(1.0f);
            }
        }
    }
}

void cf::CfGimmick::fadeInParty(float frames) {
    float zero = 0.0f;
    for (s32 i = 0; i < 3; ++i) {
        CfObjectMove* player = CfGameManager::getPlayer(i);
        if (player != nullptr) {
            if (frames != zero) {
                player->setTransparency(1.0f);
                player->fadeIn(frames);
            } else {
                player->setTransparency(zero);
            }
        }
    }
}

int cf::CfGimmick::isEnemyGroupDead(u32 groupId) {
    reslist<cf::CfObject*>* list = getEneObjList();
    reslist<cf::CfObject*>::iterator it = list->begin();
    int result = 1;
    while (it != list->end()) {
        cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>(*it);
        if ((int)base->mGroupId >> 4 == groupId) {
            float hp = base->getHp();
            if (!(hp <= 0.0f))
                result = 0;
        }
        ++it;
    }
    return result;
}

// Spawn a gimmick object, name it (truncating over-long names into a fixed
// 0x20 buffer), activate it, reposition it above the given point, and return
// it.  Returns 0 if allocation fails.
cf::CfObjectPoint* cf::CfGimmick::spawnNamedObject(const char* name, int other, const ml::CVec3* point) {
    char buf[0x40];
    cf::CfObjectPoint* obj = static_cast<cf::CfObjectPoint*>(getInstance()->createObject(cf::CfObject::KIND_POINT, nullptr, nullptr));
    if (obj != nullptr) {
        if (strlen(name) >= 0x20) {
            strcpy(buf, name);
            buf[0x1F] = 0;
            obj->setName(buf, other);
        } else {
            obj->setName(name, other);
        }

        // Activate, then reposition the object above the requested point.
        obj->setVisible(1);
        ml::CVec3 pos(point->x, 1.5f + point->y, point->z);
        obj->setPos(&pos);
        obj->mIsGimmick = 1;
        return obj;
    }
    return nullptr;
}

void CfGimmickReg::UnregisterSpawnedObject() {
    if (mObject) {
        getInstance()->removeObject(mObject);
        mObject = nullptr;
    }
}

// Post a message window with the given text; returns 0 while the message system
// is not loaded or is already showing a window.
static int postMessage(const char* name) {
    if (CUIWindowManager::getInstance() != nullptr && cf::CfGimmick::isMessageSystemBusy() == 0) {
        sprintf(gGimmickMessageBuffer, "%s", name);
        CUIWindowManager::createSystemWindow(gGimmickMessageBuffer, nullptr, 0);
        return 1;
    }
    return 0;
}

// Look up a gimmick name from the bdat table and post it: column 0x11 (name1)
// with its digit patched to '3'.  When the row is out of range (or the bdat
// file isn't loaded), the fallback name gGimmickFallbackName is used.
int cf::CfGimmick::postName(int index) {
    if (index != 0) {
        BdatHeader* bdat = cf::CfBdat::spCurGimMessFileData;
        if (bdat != nullptr) {
            CBdat::getInstance();
            s32 cap = CBdat::getRowBase(bdat);
            s32 cnt = CBdat::getMaxRow(bdat);
            if (cap + cnt > index) {
                char* col = gGimmickBdatColumns[0x11];
                col[4] = '3';
                BdatValue name = getBdatStringColumnValue(bdat, gGimmickBdatColumns[0x11], index);
                return postMessage(name.str);
            }
        }
    }
    return postMessage(gGimmickFallbackName[0]);
}

// Whether a system window is open.
unsigned int cf::CfGimmick::isMessageSystemBusy() {
    return CSystemWindow::getInstance() != nullptr;
}

const char* cf::CfGimmick::lookupName(int index, int mod) {
    if (index != 0) {
        BdatHeader* bdat = cf::CfBdat::spCurGimMessFileData;
        if (bdat != nullptr) {
            CBdat::getInstance();
            u32 cap = CBdat::getRowBase(bdat);
            u32 cnt = CBdat::getMaxRow(bdat);
            // Written as `end > index`, the other way round changes the code.
            if ((int)(cap + cnt) > index) {
                // Patch the column-name prefix, then read the requested row.
                char* col = gGimmickBdatColumns[0x11];
                col[4] = (u8)(mod + 0x31);
                return getBdatStringColumnValue(
                    bdat, gGimmickBdatColumns[0x11], index).str;
            }
        }
    }
    return gGimmickFallbackName[0];
}

static inline void subVec(ml::CVec3& out, const ml::CVec3& lhs, const ml::CVec3& rhs) {
    nw4r::math::VEC3Sub(out, lhs, rhs);
}

void CfGimmickReg::UpdateProximity(const ml::CVec3* point, s32 index, f32 radius,
                   s32 mod, s32 other) {
    ml::CVec3 diff;
    subVec(diff, gGimmickPlayerPos, *point);
    f32 radiusSq = radius * radius;

    if (mObject != nullptr) {
        // An object exists: remove it once the target has left the radius. mObject is tested a second time.
        f32 lenSq = diff.lenSq();
        if (lenSq > radiusSq && mObject != nullptr) {
            getInstance()->removeObject(mObject);
            mObject = nullptr;
        }
        return;
    }

    // No object yet: create one when the target is near enough.
    if (diff.lenSq() <= radiusSq) {
        const char* name = cf::CfGimmick::lookupName(index, mod);

mObject = cf::CfGimmick::spawnNamedObject(name, other, point);
    }
}

int CfGimmick::isTouched(const cf::CfObjectPoint* obj) {
    if (gGimmickTouchedObject != nullptr && (gGimmickPartyFlags & GIMMICK_PARTY_NOT_IN_BATTLE) != 0) {
        return obj == gGimmickTouchedObject;
    }
    return 0;
}

// Checker for placement kind 0: always passes.
int cf::CfGimmick::checkAlways(cf::CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center) {
    return 1;
}

int cf::CfGimmick::checkCylinderXZ(CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center) {
    float dx = center->x - point->x;
    float dz = center->z - point->z;
    if (dx * dx + dz * dz <= collider->extents[0] * collider->extents[0]) {
        if (center->y + collider->extents[1] >= point->y &&
            center->y + collider->extents[2] <= point->y) {
            return 1;
        }
    }
    return 0;
}

// Collider hit test: the point must be within distance (squared) of
// the reference vector, and after transforming it into the gimmick's local
// space it must lie inside the horizontal radius (extents[0]) and vertical
// band [extents[2], extents[1]].
int cf::CfGimmick::checkCylinderLocal(CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center) {
    ml::CVec3 diff;
    subVec(diff, *center, *point);
    if (diff.lenSq() <= collider->distance) {
        Vec local;
        PSMTXMultVec(collider->matrix.mtx, *point, &local);
        // Order as above.
        if (local.x * local.x + local.z * local.z <= collider->extents[0] * collider->extents[0]) {
            if (collider->extents[1] >= local.y && collider->extents[2] <= local.y)
                return 1;
        }
    }
    return 0;
}

int cf::CfGimmick::checkBoxExtent(CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center) {
    if (center->x + collider->extents[0] >= point->x &&
        center->x - collider->extents[0] <= point->x &&
        center->z + collider->extents[3] >= point->z &&
        center->z - collider->extents[3] <= point->z &&
        center->y + collider->extents[1] >= point->y &&
        center->y + collider->extents[2] <= point->y) {
        return 1;
    }
    return 0;
}

// Whether the reference point is within the distance and the point inside the box of the gimmick.
int cf::CfGimmick::checkBoxLocal(CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center) {
    ml::CVec3 diff;
    subVec(diff, *center, *point);
    // Nested, an early return changes the code.
    if (diff.lenSq() <= collider->distance) {
        Vec local;
        PSMTXMultVec(collider->matrix.mtx, *point, &local);
        // Tested in the order x, z, y.
        if (collider->extents[0] >= local.x && -collider->extents[0] <= local.x &&
            collider->extents[3] >= local.z && -collider->extents[3] <= local.z &&
            collider->extents[1] >= local.y && collider->extents[2] <= local.y)
            return 1;
    }
    return 0;
}

CfGimmickChecker gGimmickCheckers[5] = {
    (CfGimmickChecker)cf::CfGimmick::checkAlways,
    (CfGimmickChecker)cf::CfGimmick::checkCylinderXZ,
    (CfGimmickChecker)cf::CfGimmick::checkCylinderLocal,
    (CfGimmickChecker)cf::CfGimmick::checkBoxExtent,
    (CfGimmickChecker)cf::CfGimmick::checkBoxLocal,
};
