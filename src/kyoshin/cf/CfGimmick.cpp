#include "kyoshin/cf/CActParamAnimGame.hpp"
#include <cstdio>
#include <cstring>

#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/CfBdat.hpp"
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
#include "kyoshin/cf/CfGameFlag.hpp"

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

void cf::CfGimmick::setEffectSpeed(float speed) {
    if (mEffectObj == nullptr)
        return;
    mEffectObj->setActSpeed(speed);
}

// Picks the kind of the area from its extents and its rotation and builds the matrix into it.
void CfGimmickCollider::BuildColliderMtx(const ml::CVec3* position, const ml::CVec3* rotation) {
    const ml::CVec3& pos = *position;

    if (extents[2] > 0.0f)
        extents[2] = -extents[2];

    if (0.0f == extents[0] && 0.0f == extents[1] &&
        0.0f == extents[3]) {
        kind = KIND_EVERYWHERE;
        return;
    }

    if (extents[3]) {
        // With depth: a box around the position.
        ml::CVec3 v(extents[0], extents[1], extents[3]);
        if (v.y < -extents[2])
            v.y = -extents[2];
        distance = v.lenSq();
        if (rotation->x || rotation->y || rotation->z) {
            kind = KIND_ROTATED_BOX;
            matrix.setRotXYZ(*rotation);
            matrix.replaceTranslation(pos);
        } else {
            kind = KIND_BOX;
            matrix.setTranslation(pos);
        }
    } else {
        // No depth: a cylinder; only its tilt needs the matrix.
        if (rotation->x || rotation->z) {
            ml::CVec3 v(extents[0], extents[1], extents[3]);
            if (v.y < -extents[2])
                v.y = -extents[2];
            distance = v.lenSq();
            kind = KIND_TILTED_CYLINDER;
            matrix.setRotXYZ(*rotation);
            matrix.replaceTranslation(pos);
        } else {
            kind = KIND_CYLINDER;
            matrix.setTranslation(pos);
        }
    }

    matrix.invert(&matrix);
}

// Play the sound at `pos`; it can be heard from 30 or `range` away.
u32 cf::CfGimmick::playSoundAtPos(u16 id, const ml::CVec3* pos) {
    return CfSoundMan::playSoundAt(CfSoundMan::RECORD_MAP, id, pos,
                  1.0f, 30.0f);
}

u32 cf::CfGimmick::playSoundAtPosInRange(u16 id, const ml::CVec3* pos, f32 range) {
    return CfSoundMan::playSoundAt(CfSoundMan::RECORD_MAP, id, pos,
                  1.0f, range);
}

void cf::CfGimmick::StopManagedSound() {
    if (mSoundHandle != 0) {
        CfSoundMan::stopSlot(CfSoundMan::RECORD_MAP, mSoundHandle, 0xa);
        mSoundHandle = 0;
    }
}


// Reads the leading player, the screen fade and the game state once per frame, before the gimmicks run.
void cf::CfGimmick::updatePartyState(const cf::CfObjectPoint* touched, s32 skipPc1, s32 skipPc2) {
    gGimmickPartyFlags = 0;

    f32 visible = 1.0f - gmScene->getFadeColor()->a;
    if (visible < 1.0f) {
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
    // Without the first two letters the names are those of a table with one area. The table holds centimetres.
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

void CfGimmick::LoadBdatAreaPosIndexed(f32* out, CBdat*, BdatHeader** holder, int index) {
    // The letter of the area is written into the column names.
    int letter = index + 'A';
    char* patch2 = gGimmickBdatColumns[2];
    patch2[0] = (u8)letter;
    char* patch1 = gGimmickBdatColumns[1];
    patch1[0] = (u8)letter;
    char* patch0 = gGimmickBdatColumns[0];
    patch0[0] = (u8)letter;
    out[0] = 0.01f * (f32)(s32)getBdatStringColumnValue(
        *holder, gGimmickBdatColumns[0], mRowId).w;
    out[1] = 0.01f * (f32)(s32)getBdatStringColumnValue(
        *holder, gGimmickBdatColumns[1], mRowId).w;
    out[2] = 0.01f * (f32)(s32)getBdatStringColumnValue(
        *holder, gGimmickBdatColumns[2], mRowId).w;
}

void CfGimmick::LoadBdatAreaExtentsIndexed(CfGimmickCollider* out, CBdat*, BdatHeader** holder, int index) {
    char** col = gGimmickBdatColumns;
    u8 letter = (u8)(index + 'A');
    col[3][0] = col[4][0] = col[5][0] = col[6][0] = letter;
    BdatValue rawA = getBdatStringColumnValue(*holder, col[3], mRowId);
    out->extents[0] = 0.01f * (f32)rawA.h;
    BdatValue rawB = getBdatStringColumnValue(*holder, col[4], mRowId);
    out->extents[1] = 0.01f * (f32)rawB.h;
    BdatValue rawC = getBdatStringColumnValue(*holder, col[5], mRowId);
    out->extents[2] = 0.01f * (f32)rawC.h;
    BdatValue rawD = getBdatStringColumnValue(*holder, col[6], mRowId);
    out->extents[3] = 0.01f * (f32)rawD.h;
}

void CfGimmick::LoadBdatAreaRotationIndexed(f32* out, CBdat*, BdatHeader** holder, int index) {
    char** col = gGimmickBdatColumns;
    u8 letter = (u8)(index + 'A');
    col[9][0] = letter;
    col[8][0] = letter;
    col[7][0] = letter;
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

bool cf::CfGimmick::isNamedDefeated(u16 flag) {
    int v = getGameFlag(flag + FLAG_NAMED);
    return v == 1;
}

bool cf::CfGimmick::isFlagSet(u16 flag) {
    int v = getGameFlag(flag + FLAG_GIMMICK);
    return v == 1;
}


// Save flag of the gimmick in row `id`.
void cf::CfGimmick::setFlag(u32 id, u32 value) { setGameFlag(id + FLAG_GIMMICK, value); }

// Whether the leading player triggers the gimmick. `mask` holds RectypeFlag bits: with RECT_TOUCH or RECT_TOGGLE the
// player must touch `marker` outside of battle, with RECT_FACING face the gimmick; then the area decides.
int cf::CfGimmick::checkTriggerGated(u32 mask, CfGimmickCollider* collider, const ml::CVec3* point,
                  const f32* rot, const cf::CfObjectPoint* marker) {
    if (mask & RECT_TRIGGER_TOUCH) {
        if ((gGimmickPartyFlags & GIMMICK_PARTY_NOT_IN_BATTLE) == 0)
            return 0;
        if (gGimmickTouchedObject == nullptr || marker != gGimmickTouchedObject)
            return 0;
    }

    if (mask & RECT_FACING) {
        f32 sa = nw4r::math::SinRad(rot[1]);
        f32 ca = nw4r::math::CosRad(rot[1]);
        f32 sb = nw4r::math::SinRad(gGimmickPlayerRotY);
        f32 cb = nw4r::math::CosRad(gGimmickPlayerRotY);
        if (sa * sb + ca * cb <= 0.0f)
            return 0;
        if (sa * (gGimmickPlayerPos.x - point->x) +
                ca * (gGimmickPlayerPos.z - point->z) >= 0.0f)
            return 0;
    }

    if (gGimmickCheckers[collider->kind](collider, &gGimmickPlayerPos, point))
        return 1;
    return 0;
}

// A party member counts while it is alive and does not fall into the deep.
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

// As checkTriggerGated, but others than the leader can trigger it too: with RECT_ENEMIES the enemies, with
// RECT_ENEMIES_AND_PARTY the enemies and the party, without both the party, or during an event the townspeople.
// With RECT_LEADER only the leader counts of the party.
int cf::CfGimmick::queryTrigger(u32 mask, CfGimmickCollider* collider, const ml::CVec3* point,
                  const f32* rot, const cf::CfObjectPoint* marker) {
    int i;
    int touched = 0;
    if (mask & RECT_TRIGGER_TOUCH) {
        if ((gGimmickPartyFlags & GIMMICK_PARTY_NOT_IN_BATTLE) == 0)
            return 0;
        if (gGimmickTouchedObject == nullptr || marker != gGimmickTouchedObject)
            return 0;
        touched = 1;
    }

    if (mask & RECT_FACING) {
        f32 sa = nw4r::math::SinRad(rot[1]);
        f32 ca = nw4r::math::CosRad(rot[1]);
        f32 sb = nw4r::math::SinRad(gGimmickPlayerRotY);
        f32 cb = nw4r::math::CosRad(gGimmickPlayerRotY);
        if (sa * sb + ca * cb <= 0.0f)
            return 0;
        if (sa * (gGimmickPlayerPos.x - point->x) +
                ca * (gGimmickPlayerPos.z - point->z) >= 0.0f)
            return 0;
    }

    if (touched) {
        if (gGimmickCheckers[collider->kind](collider, &gGimmickPlayerPos, point))
            return 1;
    } else if (mask & (RECT_ENEMIES | RECT_ENEMIES_AND_PARTY)) {
        reslist<cf::CfObject*>* list = getEneObjList();
        for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
            if (gGimmickCheckers[collider->kind](collider, (*it)->getPosVector(), point))
                return 1;
        }
        if (mask & RECT_ENEMIES_AND_PARTY) {
            if (mask & RECT_LEADER) {
                cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
                if (cfIsPlayerActive(base)) {
                    if (gGimmickCheckers[collider->kind](collider, base->getPosVector(), point))
                        return 1;
                }
            } else {
                for (i = 0; i < 3; ++i) {
                    if (gGimmickPartyFlags & (GIMMICK_PARTY_SKIP_LEADER << i))
                        continue;
                    cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
                    if (cfIsPlayerActive(base)) {
                        if (gGimmickCheckers[collider->kind](collider, base->getPosVector(), point))
                            return 1;
                    }
                }
            }
        }
    } else if (gGimmickPartyFlags & GIMMICK_PARTY_EVENT) {
        reslist<cf::CfObject*>* list = getNpcObjList();
        for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
            if (gGimmickCheckers[collider->kind](collider, (*it)->getPosVector(), point))
                return 1;
        }
    } else if (mask & RECT_LEADER) {
        cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (cfIsPlayerActive(base)) {
            if (gGimmickCheckers[collider->kind](collider, base->getPosVector(), point))
                return 1;
        }
    } else {
        for (i = 0; i < 3; ++i) {
            if (gGimmickPartyFlags & (GIMMICK_PARTY_SKIP_LEADER << i))
                continue;
            cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
            if (cfIsPlayerActive(base)) {
                if (gGimmickCheckers[collider->kind](collider, base->getPosVector(), point))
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

bool cf::CfGimmick::isEnemyGroupDead(u32 groupId) {
    reslist<cf::CfObject*>* list = getEneObjList();
    reslist<cf::CfObject*>::iterator it = list->begin();
    bool result = true;
    while (it != list->end()) {
        cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>(*it);
        if ((int)base->mGroupId >> 4 == groupId) {
            float hp = base->getHp();
            if (!(hp <= 0.0f))
                result = false;
        }
        ++it;
    }
    return result;
}

// Creates a marker 1.5 above `point`. Only the first 31 letters of the name are used.
cf::CfObjectPoint* cf::CfGimmick::spawnNamedObject(const char* name, int kind, const ml::CVec3* point) {
    char buf[0x40];
    cf::CfObjectPoint* obj = static_cast<cf::CfObjectPoint*>(getInstance()->createObject(cf::CfObject::KIND_POINT, nullptr, nullptr));
    if (obj != nullptr) {
        if (strlen(name) >= 0x20) {
            strcpy(buf, name);
            buf[0x1F] = 0;
            obj->setName(buf, kind);
        } else {
            obj->setName(name, kind);
        }

        obj->setVisible(1);
        ml::CVec3 pos(point->x, 1.5f + point->y, point->z);
        obj->setPos(&pos);
        obj->mIsGimmick = 1;
        return obj;
    }
    return nullptr;
}

void CfGimmickMarker::remove() {
    if (mObject) {
        getInstance()->removeObject(mObject);
        mObject = nullptr;
    }
}

// Opens a window with the text; returns 0 while another window is open.
static int postMessage(const char* name) {
    if (CUIWindowManager::getInstance() != nullptr && !cf::CfGimmick::isMessageSystemBusy()) {
        sprintf(gGimmickMessageBuffer, "%s", name);
        CUIWindowManager::createSystemWindow(gGimmickMessageBuffer, nullptr, 0);
        return 1;
    }
    return 0;
}

// The text of a window is in column "name3".
int cf::CfGimmick::postName(int msgId) {
    if (msgId != 0) {
        BdatHeader* bdat = cf::CfBdat::spCurGimMessFileData;
        if (bdat != nullptr) {
            CBdat::getInstance();
            s32 rowBase = CBdat::getRowBase(bdat);
            s32 rowCount = CBdat::getMaxRow(bdat);
            if (rowBase + rowCount > msgId) {
                char* col = gGimmickBdatColumns[0x11];
                col[4] = '3';
                BdatValue name = getBdatStringColumnValue(bdat, gGimmickBdatColumns[0x11], msgId);
                return postMessage(name.str);
            }
        }
    }
    return postMessage(gGimmickFallbackName[0]);
}

// Whether a system window is open.
bool cf::CfGimmick::isMessageSystemBusy() {
    return CSystemWindow::getInstance() != nullptr;
}

const char* cf::CfGimmick::lookupName(int msgId, int column) {
    if (msgId != 0) {
        BdatHeader* bdat = cf::CfBdat::spCurGimMessFileData;
        if (bdat != nullptr) {
            CBdat::getInstance();
            u32 rowBase = CBdat::getRowBase(bdat);
            u32 rowCount = CBdat::getMaxRow(bdat);
            // Written as `end > msgId`, the other way round changes the code.
            if ((int)(rowBase + rowCount) > msgId) {
                char* col = gGimmickBdatColumns[0x11];
                col[4] = (u8)(column + '1');
                return getBdatStringColumnValue(
                    bdat, gGimmickBdatColumns[0x11], msgId).str;
            }
        }
    }
    return gGimmickFallbackName[0];
}

static inline void subVec(ml::CVec3& out, const ml::CVec3& lhs, const ml::CVec3& rhs) {
    nw4r::math::VEC3Sub(out, lhs, rhs);
}

void CfGimmickMarker::updateNearPlayer(const ml::CVec3* point, s32 msgId, f32 radius,
                                       s32 column, s32 kind) {
    ml::CVec3 diff;
    subVec(diff, gGimmickPlayerPos, *point);
    f32 radiusSq = radius * radius;

    if (mObject != nullptr) {
        // Remove it once the player has left the radius. mObject is tested a second time.
        f32 lenSq = diff.lenSq();
        if (lenSq > radiusSq && mObject != nullptr) {
            getInstance()->removeObject(mObject);
            mObject = nullptr;
        }
        return;
    }

    if (diff.lenSq() <= radiusSq) {
        const char* name = cf::CfGimmick::lookupName(msgId, column);
        mObject = cf::CfGimmick::spawnNamedObject(name, kind, point);
    }
}

bool CfGimmick::isTouched(const cf::CfObjectPoint* obj) {
    if (gGimmickTouchedObject != nullptr && (gGimmickPartyFlags & GIMMICK_PARTY_NOT_IN_BATTLE) != 0) {
        return obj == gGimmickTouchedObject;
    }
    return false;
}

bool cf::CfGimmick::checkAlways(cf::CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center) {
    return true;
}

bool cf::CfGimmick::checkCylinderXZ(CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center) {
    float dx = center->x - point->x;
    float dz = center->z - point->z;
    if (dx * dx + dz * dz <= collider->extents[0] * collider->extents[0]) {
        if (center->y + collider->extents[1] >= point->y &&
            center->y + collider->extents[2] <= point->y) {
            return true;
        }
    }
    return false;
}

// Tilted cylinder: a quick test of the distance, then the test in the space of the area.
bool cf::CfGimmick::checkCylinderLocal(CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center) {
    ml::CVec3 diff;
    subVec(diff, *center, *point);
    if (diff.lenSq() <= collider->distance) {
        Vec local;
        PSMTXMultVec(collider->matrix.mtx, *point, &local);
        // Order as above.
        if (local.x * local.x + local.z * local.z <= collider->extents[0] * collider->extents[0]) {
            if (collider->extents[1] >= local.y && collider->extents[2] <= local.y)
                return true;
        }
    }
    return false;
}

bool cf::CfGimmick::checkBoxExtent(CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center) {
    if (center->x + collider->extents[0] >= point->x &&
        center->x - collider->extents[0] <= point->x &&
        center->z + collider->extents[3] >= point->z &&
        center->z - collider->extents[3] <= point->z &&
        center->y + collider->extents[1] >= point->y &&
        center->y + collider->extents[2] <= point->y) {
        return true;
    }
    return false;
}

// Rotated box, tested like the tilted cylinder.
bool cf::CfGimmick::checkBoxLocal(CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center) {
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
            return true;
    }
    return false;
}

CfGimmickChecker gGimmickCheckers[5] = {
    (CfGimmickChecker)cf::CfGimmick::checkAlways,
    (CfGimmickChecker)cf::CfGimmick::checkCylinderXZ,
    (CfGimmickChecker)cf::CfGimmick::checkCylinderLocal,
    (CfGimmickChecker)cf::CfGimmick::checkBoxExtent,
    (CfGimmickChecker)cf::CfGimmick::checkBoxLocal,
};
