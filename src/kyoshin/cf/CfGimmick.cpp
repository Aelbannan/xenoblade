#include "kyoshin/cf/CActParamAnimGame.hpp"
#include <cstdio>
#include <cstring>

#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/UnkClass_805764CC.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CTaskGameImports.hpp"   // getInstance (UnkClass_805764CC)
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include <nw4r/math.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/CfGameManager.hpp"   // cf::CfGameManager
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CSystemWindow.hpp"

// typed retail data (replaces old byte blobs): declared up top so MWCC emits
// them before its own code-literal pool (else the int->double magics land at
// the sdata2 head and shift the pool). Order within each section matches retail.
f32 gGimmickFadeRate = 1.0f; // name-guess
float gGimmickMoveRateScale = 1.0f;
// Retail emits its numeric .sdata2 pool from plain source literals, in
// first-use order; no named duplicates are defined here.
// typed .bss/.sbss zero-fill (replaces old nobits blobs): sizes must total
// retail .bss 0xB8 / .sbss 0xC; nobits compare sizes only.
ml::CVec3 gGimmickPlayerPos; // name-guess
int gGimmickLodSeenBits[10]; // name-guess
char gGimmickMessageBuffer[128];
f32 gGimmickPlayerRotY; // name-guess
const cf::CfObjectPoint* gGimmickTouchedObject; // name-guess
u32 gGimmickRowOffset; // name-guess
u32 gGimmickPartyFlags; // name-guess
u16 gGimmickEnvSound; // name-guess

// Shared bdat column names. The area letter and digit are patched in place, so writers cast away const.
const char* gGimmickBdatColumns[18] = {
    "A_posX", "A_posY", "A_posZ",
    "A_area_x", "A_area_py", "A_area_my",
    "A_area_z", "A_area_rx", "A_area_ry",
    "A_area_rz", "A_rectype",
    "gimID", "MSGID",
    "S_FLG_MIN", "S_FLG_MAX", "quest_FLG",
    "quest_STFLG", "name1",
};
const void* gGimmickFallbackName[2] = { "MESS ERR", nullptr };

using namespace cf;

CfGimmick::CfGimmick() {
    mRowId = 0;
    mSoundHandle = 0;
    mRectype = 0;
    mMapObjId = 0;
    mMsgId = 0;
    mStoryMin = 0;
    mStoryMax = 0;
    mEffectObj = 0;
    mMarker.mObject = 0;
    mLod[0] = mLod[1] = mLod[2] = mLod[3] = 0;
    mStateFlags = 0;
}

CfGimmick::~CfGimmick() {}

void CfGimmick::releaseEffect(CfObjectEff* eff) {
    CfObjectEff* cur = mEffectObj;
    if (cur != eff) return;
    cur->mListener = 0;
    mEffectObj = 0;
}

void CfGimmick::CfGimmick_UpdateColliderMatrix() {
    mCollider.BuildColliderMtx(&mPos.x, &mRot);
}

// Hands `value` to the running effect.
void cf::CfGimmick::PushRefreshValue(float value) {
    if (mEffectObj == 0)
        return;
    mEffectObj->setActSpeed(value);
}

// Build a rotation/placement matrix for the gimmick's collider box from its
// axis-extents (extents[0..3]), its position and its rotation, then invert it
// in place.  kind records which placement shape was selected.
void CfGimmickCollider::BuildColliderMtx(const f32* position, const ml::CVec3* rotation) {
    const ml::CVec3& pos = *(const ml::CVec3*)position;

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
        gGimmickPartyFlags |= 0x8;
        gGimmickFadeRate = 1.0f - gmScene->getFadeColor()->a;
    }

    if (cf::CfGameManager::getPlayer(0) != 0) {
        cf::CfObject* player = (cf::CfObject*)cf::CfGameManager::getPlayer(0);
        // Integer-copy the target position (retail lwz/stw, no f32 path):
        // loads are hoisted x,y then stored y,x, then z - mirror with temps.
        CfGimmickVec3u* target = (CfGimmickVec3u*)player->getPosVector();
        u32 tx = target->x;
        u32 ty = target->y;
        CfGimmickVec3u& dst = (CfGimmickVec3u&)gGimmickPlayerPos;
        dst.y = ty;
        dst.x = tx;
        dst.z = target->z;
        gGimmickPlayerRotY = player->getRotY();
        gGimmickTouchedObject = touched;
        if (skipPc1) gGimmickPartyFlags |= 0x20;
        if (skipPc2) gGimmickPartyFlags |= 0x40;
        if (((cf::CfObjectMove*)player)->mTarget[0] != 0 && player->isReady() && player->isVisible() &&
            (gmGameFlags & 0x80) != 0) {
            gGimmickPartyFlags |= 0x2;
        }
    } else {
        gGimmickPlayerPos.x = 30000.0f;
        gGimmickPlayerPos.y = 30000.0f;
        gGimmickPlayerPos.z = 30000.0f;
        gGimmickPlayerRotY = 0.0f;
        gGimmickTouchedObject = 0;
    }

    if (gmGameFlags & 0x22040000u)
        gGimmickPartyFlags |= 0x4;
    if (!cf::CfGameManager::isInBattle())
        gGimmickPartyFlags |= 0x1;
}

void cf::CfGimmick::initPartyGlobals() {
    gGimmickMoveRateScale = 1.0f;
    gGimmickEnvSound = 0;
    for (int i = 0; i < 10; i++) gGimmickLodSeenBits[i] = -1;
}

void cf::CfGimmick::setRowOffset(u32 value) { gGimmickRowOffset = value; }

void CfGimmick::releaseEffectObj() {
    if (mEffectObj) {
        mEffectObj->mListener = 0;
        CfGameManager::releaseObject(mEffectObj);
        mEffectObj = 0;
    }
}

void CfGimmick::LoadBdatAreaPos(float* out, CBdat*, BdatHeader** holder) {
    // Read three adjacent bdat columns starting at each +2 prefix, converting
    // each integer cell to a scaled float written into the output vector.
    const char** col = gGimmickBdatColumns;
    out[0] = 0.01f * (f32)(s32)getBdatStringColumnValue(
        *holder, &col[0][2], mRowId).w;
    out[1] = 0.01f * (f32)(s32)getBdatStringColumnValue(
        *holder, &col[1][2], mRowId).w;
    out[2] = 0.01f * (f32)(s32)getBdatStringColumnValue(
        *holder, &col[2][2], mRowId).w;
}

void CfGimmick::LoadBdatAreaExtents(CfGimmickCollider* out, CBdat*, BdatHeader** holder) {
    const char** col = gGimmickBdatColumns;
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
    // Retail truncates through memory (stw + lhz, not rlwinm): each cell
    // word is read back through the BdatValue union.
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
    // The BdatValue union spills the call result; the s16 member read emits
    // retail's stw + lha memory truncation idiom.
    const char** col = gGimmickBdatColumns;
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
    // The column names are string literals; patching the area letter casts
    // away const at the write (a char** view of the table spilled its base
    // into r30 vs retail's r5).
    const char** col = gGimmickBdatColumns;
    int c = v + 0x41;
    char* patch2 = (char*)col[2];
    patch2[0] = (u8)c;
    char* patch1 = (char*)col[1];
    patch1[0] = (u8)c;
    char* patch0 = (char*)col[0];
    patch0[0] = (u8)c;
    out[0] = 0.01f * (f32)(s32)getBdatStringColumnValue(
        *holder, col[0], mRowId).w;
    out[1] = 0.01f * (f32)(s32)getBdatStringColumnValue(
        *holder, col[1], mRowId).w;
    out[2] = 0.01f * (f32)(s32)getBdatStringColumnValue(
        *holder, col[2], mRowId).w;
}

void CfGimmick::LoadBdatAreaExtentsIndexed(CfGimmickCollider* out, CBdat*, BdatHeader** holder, int v) {
    char** col = (char**)gGimmickBdatColumns;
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
    char** col = (char**)gGimmickBdatColumns;
    u8 c = (u8)(v + 0x41);
    col[9][0] = c;
    col[8][0] = c;
    col[7][0] = c;
    // Same BdatValue stw + lha truncation as LoadBdatAreaRotation.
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
void cf::CfGimmick::setGimmickFlag(u32 id, u32 value) { setGameFlag(id + FLAG_GIMMICK, value); }

// Whether the leading player triggers the gimmick. Mask bits (rectype): 0x21 the player must touch the marker `obj`
// outside of battle, 0x4 the player must face it; then the checker of the placement kind decides.
int cf::CfGimmick::checkTriggerGated(u32 mask, CfGimmickCollider* gimmick, const ml::CVec3* point,
                  const f32* ang, const cf::CfObjectPoint* partyId) {
    if (mask & 0x21) {
        if ((gGimmickPartyFlags & 1) == 0)
            return 0;
        if (gGimmickTouchedObject == 0 || partyId != gGimmickTouchedObject)
            return 0;
    }

    if (mask & 0x4) {
        // Scoped angle temporaries force retail's load schedule: the raw
        // angle is fetched by its own statement first, then the fixed scale
        // inside each product (lfs var; lfs K; fmuls fD, f0(K), fX(var)).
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

// A party member counts for trigger queries while alive and not flagged
// 0x100000 in its +0x3F60 sub-object.
static inline bool cfIsPlayerActive(cf::CfObjectActor* base) {
    if (base != 0) {
        if (base->getHp() <= 0.0f)
            return false;
        cf::CActParamAnimGame* anim = base->mTarget[0];
        if (anim != 0 && (anim->mMoveFlags & 0x100000)) {
            // Retail tests the same bit a second time (beq/beq on one rlwinm.).
            int flag = anim->mMoveFlags & 0x100000;
            if (flag != 0)
                return false;
        }
        return true;
    }
    return false;
}

// Gimmick trigger query.
// Mask bits: 0x21 marker touched outside of battle, 0x4 facing, 0xC0 fight-list scan,
// 0x80 player scan after it, 0x10 player 0 only (otherwise all players minus
// the 0x10<<i presence bits). Without 0xC0 the enemy list (party flag 4) or
// the players are scanned.
int cf::CfGimmick::queryTrigger(u32 mask, CfGimmickCollider* gimmick, const ml::CVec3* point,
                  const f32* ang, const cf::CfObjectPoint* partyId) {
    int i;
    int partyValid = 0;
    if (mask & 0x21) {
        if ((gGimmickPartyFlags & 1) == 0)
            return 0;
        if (gGimmickTouchedObject == 0 || partyId != gGimmickTouchedObject)
            return 0;
        partyValid = 1;
    }

    if (mask & 0x4) {
        // Rotation-gated test: relative bearing dot product plus side test.
        // The scaled angle is recomputed for each call (no shared local).
        // Scoped angle temporaries force retail's load schedule: raw angle
        // fetched first, then the fixed scale inside each product.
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
    } else if (mask & 0xC0) {
        // Fight-list scan, then optionally the player scan.
        reslist<cf::CfObject*>* list = getEneObjList();
        for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
            if (gGimmickCheckers[gimmick->kind](gimmick, (*it)->getPosVector(), point))
                return 1;
        }
        if (mask & 0x80) {
            if (mask & 0x10) {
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
    } else if (gGimmickPartyFlags & 4) {
        // Enemy list.
        reslist<cf::CfObject*>* list = getNpcObjList();
        for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
            if (gGimmickCheckers[gimmick->kind](gimmick, (*it)->getPosVector(), point))
                return 1;
        }
    } else if (mask & 0x10) {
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

void cf::CfGimmick::setGlobalFlagC0042() {
    getGimmickGlobal()->mFlags |= 0x000C0042;
}

void cf::CfGimmick::setGlobalFlagC0002() {
    CGimmickGlobal* p = getGimmickGlobal();
    p->mFlags |= 0x000C0002;
}

void cf::CfGimmick::setLockActive() {
    getGimmickGlobal()->mFlags |= 0x8008;
}

void cf::CfGimmick::setGlobalFlagD0000() {
    getGimmickGlobal()->mFlags |= 0xD0000;
}

void cf::CfGimmick::setGlobalFlag40000() {
    getGimmickGlobal()->mFlags |= 0x40000;
}

void cf::CfGimmick::forbidMenu() {
    getGimmickGlobal()->mFlags |= 0x80000;
}

void cf::CfGimmick::setNaviOff() {
    getGimmickGlobal()->mFlags |= 0x200000;
}

void cf::CfGimmick::setWeatherArea(int enable, u32 area) {
    CGimmickGlobal* p = getGimmickGlobal();
    if (enable != 0) {
        p->mFlags |= 0x80;
    } else {
        p->mFlags &= ~0x80;
    }
    getGimmickGlobal()->mWeatherArea = area;
}

void cf::CfGimmick::forbidSave() {
    getGimmickGlobal()->mFlags |= 0x8;
}

void cf::CfGimmick::hidePartyInCamEvent() {
    getGimmickGlobal()->mFlags |= 0x400000;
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
    float zero = 0.0f;
    while (it != list->end()) {
        cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>(*it);
        if ((int)base->mGroupId >> 4 == groupId) {
            float hp = base->getHp();
            // Retail materializes the le-test through cror/mfcr/extrwi.
            int lowHP = hp <= zero;
            if (!lowHP)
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
    cf::CfObjectPoint* obj = static_cast<cf::CfObjectPoint*>(getInstance()->createObject(0x4000, 0, 0));
    if (obj != 0) {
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
        obj->mFlag90 = 1;
        return obj;
    }
    return 0;
}

void CfGimmickReg::UnregisterSpawnedObject() {
    if (mObject) {
        getInstance()->removeObject(mObject);
        mObject = 0;
    }
}

// Post a message window with the given text; returns 0 while the message system
// is not loaded or is already showing a window.
static int postMessage(const char* name) {
    if (CUIWindowManager::getInstance() != 0 && cf::CfGimmick::isMessageSystemBusy() == 0) {
        sprintf(gGimmickMessageBuffer, "%s", name);
        CUIWindowManager::createSystemWindow(gGimmickMessageBuffer, 0, 0);
        return 1;
    }
    return 0;
}

// Look up a gimmick name from the bdat table and post it: column 0x11 (name1)
// with its digit patched to '3'.  When the row is out of range (or the bdat
// file isn't loaded), the fallback name gGimmickFallbackName is used.
int cf::CfGimmick::postGimmickName(int index) {
    if (index != 0) {
        BdatHeader* bdat = cf::CfBdat::spCurGimMessFileData;
        if (bdat != 0) {
            CBdat::getInstance();
            s32 cap = CBdat::getRowBase(bdat);
            s32 cnt = CBdat::getMaxRow(bdat);
            if (cap + cnt > index) {
                char* col = (char*)gGimmickBdatColumns[0x11];
                col[4] = '3';
                BdatValue name = getBdatStringColumnValue(bdat, gGimmickBdatColumns[0x11], index);
                return postMessage(name.str);
            }
        }
    }
    return postMessage((const char*)gGimmickFallbackName[0]);
}

// Whether a system window is open.
unsigned int cf::CfGimmick::isMessageSystemBusy() {
    return CSystemWindow::getInstance() != NULL;
}

const char* cf::CfGimmick::lookupGimmickName(int index, int mod) {
    if (index != 0) {
        BdatHeader* bdat = cf::CfBdat::spCurGimMessFileData;
        if (bdat != 0) {
            CBdat::getInstance();
            // Sequence the two row-capacity calls so the first (B41C) result is
            // kept in a callee-saved register across the second call, matching
            // the retail add r0, r31(b41c), r3(b1ec).
            u32 cap = CBdat::getRowBase(bdat);
            u32 cnt = CBdat::getMaxRow(bdat);
            // bound > index keeps the retail cmp r0(bound), r28(index) / ble form.
            if ((int)(cap + cnt) > index) {
                // Patch the column-name prefix, then read the requested row.
                char* col = (char*)gGimmickBdatColumns[0x11];
                col[4] = (u8)(mod + 0x31);
                return getBdatStringColumnValue(
                    bdat, gGimmickBdatColumns[0x11], index).str;
            }
        }
    }
    return (const char*)gGimmickFallbackName[0];
}

static inline void subVec(ml::CVec3& out, const ml::CVec3& lhs, const ml::CVec3& rhs) {
    nw4r::math::VEC3Sub(out, lhs, rhs);
}

void CfGimmickReg::UpdateProximity(const ml::CVec3* point, s32 index, f32 radius,
                   s32 mod, s32 arg7) {
    ml::CVec3 diff;
    subVec(diff, gGimmickPlayerPos, *point);
    f32 radiusSq = radius * radius;

    if (mObject != 0) {
        // Registered object: unregister once the target leaves the radius.
        // Retail re-tests the entry-time null compare (cr1) after the length
        // check, keeping one shared return path for both guard fails.
        f32 lenSq = diff.lenSq();
        if (lenSq > radiusSq && mObject != 0) {
            getInstance()->removeObject(mObject);
            mObject = 0;
        }
        return;
    }

    // No object yet: spawn one only when the target is within range.  Both
    // paths recompute the length (retail duplicates the PS block per branch).
    if (diff.lenSq() <= radiusSq) {
        const char* name = cf::CfGimmick::lookupGimmickName(index, mod);

mObject = cf::CfGimmick::spawnNamedObject(name, arg7, point);
    }
}

int CfGimmick::isTouched(const cf::CfObjectPoint* obj) {
    const cf::CfObjectPoint* a = gGimmickTouchedObject;
    if (a != 0 && (gGimmickPartyFlags & 1u) != 0) {
        return obj == a;
    }
    return 0;
}

// Checker for placement kind 0: always passes.
int cf::CfGimmick::checkAlways(cf::CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center) {
    return 1;
}

int cf::CfGimmick::checkCylinderXZ(CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center) {
    float dz = center->z - point->z;
    float dx = center->x - point->x;
    // MWCC evaluates the right addend first: keep the dz diff declared first
    // and give the x-product as the left addend to force the retail
    // z-load-first schedule.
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
        Vec tmp;
        PSMTXMultVec((const f32 (*)[4])collider, (const Vec*)point, &tmp);
        // Right addend first keeps retail's z-load-first schedule.
        if (tmp.x * tmp.x + tmp.z * tmp.z <= collider->extents[0] * collider->extents[0]) {
            if (collider->extents[1] >= tmp.y && collider->extents[2] <= tmp.y)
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

// PS-optimized collider test: squared distance from the reference vector must
// be within distance, and after transforming the point into the gimmick's
// local space it must lie inside the horizontal/vertical extent box.  The
// distance math goes through the nw4r VEC3Sub/VEC3LenSq helpers, whose
// inlined paired-single kernels reproduce retail's psq_l/ps_sub/ps_mul/
// ps_madd/ps_sum0 sequence.
int cf::CfGimmick::checkBoxLocal(CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center) {
    ml::CVec3 diff;
    subVec(diff, *center, *point);
    // Success path nested inside the radius test keeps one shared fail-exit
    // like retail (.L_8020C9BC).
    if (diff.lenSq() <= collider->distance) {
        Vec tmp;
        PSMTXMultVec((const f32 (*)[4])collider, (const Vec*)point, &tmp);
        // Retail tests the local-space extents in x, z, y order, fneg-ing each
        // half-extent for the lower bound.
        if (collider->extents[0] >= tmp.x && -collider->extents[0] <= tmp.x &&
            collider->extents[3] >= tmp.z && -collider->extents[3] <= tmp.z &&
            collider->extents[1] >= tmp.y && collider->extents[2] <= tmp.y)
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
