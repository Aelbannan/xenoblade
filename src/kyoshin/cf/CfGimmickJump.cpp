#include "kyoshin/cf/CfGimmickJump.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene, gmGameFlags
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "monolib/scn/CScn.hpp"
#include <nw4r/math.h>

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names).
// ---------------------------------------------------------------------------
extern "C" {
void CfGimmick_ClearManagerBinding(cf::CfGimmick* self);
void CfGimmick_UnregisterSpawnedObject(CfGimmickReg* reg);
void CfGimmick_BuildColliderMtx(cf::CfGimmickCollider* collider, const f32* basis, const ml::CVec3* point);
void CfGimmick_LoadBdatAreaPos(cf::CfGimmick* self, float* out, void* unused, void* holder);
void CfGimmick_LoadBdatAreaExtents(cf::CfGimmick* self, cf::CfGimmickCollider* out, void* unused, void* holder);
void CfGimmick_LoadBdatAreaRotation(cf::CfGimmick* self, f32* out, void* bdat, void* table);
void CfGimmick_LoadBdatClAreaExtents(cf::CfGimmick* self, cf::CfGimmickCollider* out, void* bdat, void* holder);
void CfGimmick_UpdateProximity(CfGimmickReg* reg, const ml::CVec3* point, u16 resourceId, f32 radius, s32 mod, s32 arg);
void CfGimmick_PostGimmickName(u16 resourceId);
unsigned int CfGimmick_IsMessageSystemBusy(void);
int CfGimmick_CheckPartyIdLoaded(cf::CfGimmick* self, CfGimmickObject* obj);
int CfGimmick_CheckStateFlag2CC8(u16 flag);
int CfGimmick_CheckTriggerGated(u32 mask, cf::CfGimmickCollider* collider, const ml::CVec3* point,
                                const f32* rotation, CfGimmickObject* obj);
u16 CfGimmick_PlaySoundAtPosScaled(u32 id, const ml::CVec3* pos, f32 distance);
void* CfSoundMan_TouchSlotById(u16 handle);
void CfSoundMan_WriteSlotParam(u16 handle, const ml::CVec3* pos);
void setAnimHeight(CActParamAnim* anim, f32 height);
}
void CfGimmick_SetGlobalFlagC0002();

// Motion-state handlers, indexed by mState.
static void (cf::CfGimmickJump::*sStateFuncs[])() = {
    &cf::CfGimmickJump::tryFire,
    &cf::CfGimmickJump::startLift,
    &cf::CfGimmickJump::waitLift,
    &cf::CfGimmickJump::runLift,
};

namespace cf {

static inline f32 wrapRad(f32 angle) {
    while (ml::pi <= angle) {
        angle -= ml::tau;
    }
    while (angle < -ml::pi) {
        angle += ml::tau;
    }
    return angle;
}

static inline CfGimmickWork* jumpWork(CfGimmickJump* self) {
    return (CfGimmickWork*)self->field_78;
}

// Lift sound position: the pad's position, at the leading player's height
// clamped to the lift's travel.
static inline void calcLiftSoundPos(CfGimmickJump* self, ml::CVec3* pos) {
    CfObjectMove* player = CfGameManager::getPlayer(0);
    if (player != 0) {
        pos->y = player->CfObject_getPosVector()->y;
    }
    if (pos->y > self->mTop + self->field_04.y) {
        pos->y = self->mTop + self->field_04.y;
    } else if (pos->y < self->field_04.y) {
        pos->y = self->field_04.y;
    }
}

static inline void updateLiftSound(CfGimmickJump* self) {
    if (self->field_80 != 0) {
        if (CfSoundMan_TouchSlotById(self->field_80) != 0) {
            ml::CVec3 pos;
            pos.set(self->field_04);
            calcLiftSoundPos(self, &pos);
            CfSoundMan_WriteSlotParam(self->field_80, &pos);
        } else {
            self->field_80 = 0;
        }
    }
}

CfGimmickJump::CfGimmickJump(int row) {
    field_82 = 5;

    void* bdat = Bdat_GetTable_AA34();
    void* holder = CfBdat::spCurJumpGmFileData;
    field_64 = row;

    CfGimmick_LoadBdatAreaPos(this, &field_04.x, bdat, &holder);
    CfGimmick_LoadBdatAreaExtents(this, &mCollider, bdat, &holder);
    CfGimmick_LoadBdatAreaRotation(this, &field_10.x, bdat, &holder);
    CfGimmick_LoadBdatClAreaExtents(this, &mClCollider, bdat, &holder);

    // Landing point (centimetres) and facing (degrees).
    mLandPos.x = 0.01f * (f32)(s32)getBdatStringColumnValue(holder, "lnPosX", row);
    mLandPos.y = 0.01f * (f32)(s32)getBdatStringColumnValue(holder, "lnPosY", row);
    mLandPos.z = 0.01f * (f32)(s32)getBdatStringColumnValue(holder, "lnPosZ", row);
    u32 rotY = getBdatStringColumnValue(holder, "lnRotY", row);
    mLandYaw = (f32)*(s16*)&rotY * ml::deg2rad;
    if (mLandPos.x || mLandPos.y || mLandPos.z) {
        field_74 |= 0x1000;
    } else {
        mLandPos = field_04;
    }

    BdatValue recType;
    recType.w = getBdatStringColumnValue(holder, "rectype", row);
    field_66 = recType.b;
    BdatValue msgId;
    msgId.w = getBdatStringColumnValue(holder, (const char*)gGimmickBdatColumns[12], row);
    field_6A = msgId.h;
    BdatValue gimId;
    gimId.w = getBdatStringColumnValue(holder, (const char*)gGimmickBdatColumns[11], row);
    mEventFlag = gimId.h;
    BdatValue jpEF;
    jpEF.w = getBdatStringColumnValue(holder, "jpEF", row);
    mJumpEffect = jpEF.b;
    BdatValue jpSE;
    jpSE.w = getBdatStringColumnValue(holder, "jpSE", row);
    mJumpSe = jpSE.h;
    BdatValue jumpS;
    jumpS.w = getBdatStringColumnValue(holder, "jumpS", row);
    mJumpS = jumpS.b;
    BdatValue wait;
    wait.w = getBdatStringColumnValue(holder, "wait", row);
    mWait = wait.b;
    BdatValue efAttr;
    efAttr.w = getBdatStringColumnValue(holder, "EFATR", row);
    mEffectAttr = efAttr.b;
    BdatValue rkWait;
    rkWait.w = getBdatStringColumnValue(holder, "rkWait", row);
    mRiseWait = 30.0f * rkWait.b;
    BdatValue top;
    top.w = getBdatStringColumnValue(holder, "top", row);
    mTop = top.h;
    BdatValue time;
    time.w = getBdatStringColumnValue(holder, "time", row);
    mRiseFrames = 30.0f * time.b;
    if (mRiseFrames) {
        mRiseSpeed = mTop / mRiseFrames;
    } else {
        mRiseSpeed = 0.0f;
    }
    BdatValue exTime;
    exTime.w = getBdatStringColumnValue(holder, "exTime", row);
    f32 extra = 30.0f * exTime.b;
    if (mRiseFrames < extra) {
        mRiseFrames = extra;
    } else {
        mRiseFrames += 1.0f;
    }

    mTimer = 0.0f;
    mState = 0;
    CfGimmick_UpdateColliderMatrix();
}

CfGimmickJump::~CfGimmickJump() {
    CfGimmick_ClearManagerBinding(this);
    CfGimmick_UnregisterSpawnedObject(&field_7C);
}

void CfGimmickJump::CfGimmick_UpdateColliderMatrix() {
    mLiftCollider = mCollider;
    CfGimmick_BuildColliderMtx(&mCollider, &field_04.x, &field_10);
    // The lift collider spans the whole rise.
    mLiftCollider.extents[1] = mTop;
    CfGimmick_BuildColliderMtx(&mLiftCollider, &field_04.x, &field_10);
    CfGimmick_BuildColliderMtx(&mClCollider, &field_04.x, &field_10);
}

void CfGimmickJump::CfGimmick_Update() {
    if ((gmGameFlags & 0x4000000) == 0) {
        mTimer += Scn_GetFrameDelta(gmScene);
        (this->*sStateFuncs[mState])();
        moveRiders();
    }

    if ((field_74 & 0x400) != 0) {
        if ((field_66 & 1) != 0) {
            CfGimmick_UpdateProximity(&field_7C, &field_04, field_6A, 5.0f, 0, 0);
        }
        field_74 &= ~0x400;
    } else {
        CfGimmick_UnregisterSpawnedObject(&field_7C);
    }
}

// Pull landed players towards the landing point and turn them to face it.
void CfGimmickJump::moveRiders() {
    if ((field_74 & 0x380) != 0) {
        for (int i = 0; i < 3; i++) {
            if ((field_74 & (0x80 << i)) != 0) {
                bool done = true;
                if (i == 0) {
                    CfGimmick_SetGlobalFlagC0002();
                }
                CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(i));
                if (actor != 0) {
                    CActParamAnimGame* anim = (CActParamAnimGame*)actor->mTarget[0];
                    if (anim != 0 && (anim->field0C & 2) == 0 && (anim->getFlags4EC() & 2) == 0) {
                        anim->field4EC = (anim->field4EC & ~0xA0000) | 0x40000;
                        f32 step = 0.3f * Scn_GetFrameDelta(gmScene);
                        f32 dx = step * mPullX[i];
                        f32 dz = step * mPullZ[i];
                        ml::CVec3 pos(dx + actor->CfObject_getPosVector()->x,
                                      actor->CfObject_getPosVector()->y,
                                      dz + actor->CfObject_getPosVector()->z);
                        f32 ex = pos.x - mLandPos.x;
                        f32 ez = pos.z - mLandPos.z;
                        if (ex * ex + ez * ez >= 1.0f) {
                            done = false;
                            actor->CfObject_setMoveTargetVec(&pos);
                            if (mLandYaw != actor->CfObject_getMoveHeadAngle()) {
                                f32 diff = wrapRad(mLandYaw - actor->CfObject_getMoveHeadAngle());
                                f32 yaw;
                                if (diff > 0.1f) {
                                    yaw = wrapRad(0.1f + actor->CfObject_getMoveHeadAngle());
                                } else if (diff < -0.1f) {
                                    yaw = wrapRad(actor->CfObject_getMoveHeadAngle() - 0.1f);
                                } else {
                                    yaw = wrapRad(mLandYaw);
                                }
                                actor->CfObject_setMoveYaw(yaw);
                            }
                        }
                    }
                }
                if (done) {
                    field_74 &= ~(0x80 << i);
                }
            }
        }
    }
}

// State 0: wait until the pad is armed.
void CfGimmickJump::tryFire() {
    mTimer = 0.0f;
    if ((field_66 & 1) != 0) {
        if ((field_74 & 0x800) != 0) {
            if (CfGimmick_IsMessageSystemBusy() != 0) {
                return;
            }
            field_74 &= ~0x800;
        } else if (CfGimmick_CheckPartyIdLoaded(this, field_7C.field_00) != 0) {
            CfGimmick_PostGimmickName(field_6A);
            field_74 |= 0x800;
            return;
        }
    }

    field_74 |= 0x400;
    if (mEventFlag == 0 || CfGimmick_CheckStateFlag2CC8(mEventFlag) != 0) {
        mState = 1;
        mTimer = 0.0f;
    }
}

// State 1: the leading player stands on the pad; charge, then launch.
void CfGimmickJump::startLift() {
    CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(0));
    if (actor == 0) {
        return;
    }

    if (jumptable_eu_80535830[mClCollider.kind](&mClCollider, actor->CfObject_getPosVector(), &field_04) == 0) {
        mTimer = 0.0f;
        field_74 &= ~0x2000;
        return;
    }

    if (!testFlag(0x2000)) {
        if (mTimer >= mRiseWait) {
            mTimer = 0.0f;
            field_74 |= 0x2000;
        } else {
            return;
        }
    }

    if (!testFlag(1)) {
        field_74 |= 0x400;
        if ((field_66 & 8) == 0 &&
            CfGimmick_CheckTriggerGated(field_66, &mCollider, &field_04, &field_10.x, field_7C.field_00) == 0) {
            mTimer = 0.0f;
            return;
        }
        field_74 |= 1;
    }

    if (mTimer >= (f32)(mWait * 30)) {
        mTimer = mWait * 30;
        field_78 = (CfGameManager*)cf::CfGameManager::createBattleActor(mJumpEffect, 0);
        if (field_78 != 0) {
            jumpWork(this)->field_B0 = this;
            if ((mEffectAttr & 0x10) != 0) {
                jumpWork(this)->CfObject_setMoveTargetVec(&field_04);
                jumpWork(this)->CfObject_setMoveHeadAngle(field_10.y);
            }
        } else {
            return;
        }

        if (field_80 != 0) {
            CfSoundMan_ApplySlotStop(1, field_80, 10);
        }
        if (mJumpSe != 0) {
            ml::CVec3 pos;
            pos.set(field_04);
            calcLiftSoundPos(this, &pos);
            field_80 = CfGimmick_PlaySoundAtPosScaled(mJumpSe, &pos, 150.0f);
        }
        field_74 &= ~1;
        mState = 2;
    }
}

// State 2: hold before the rise.
void CfGimmickJump::waitLift() {
    updateLiftSound(this);
    if (mTimer >= (f32)(mJumpS + mWait * 30)) {
        mState = 3;
        mTimer = 0.0f;
        mLiftOffset = 0.0f;
    }
}

// State 3: raise the players on the pad to the top, then release them.
void CfGimmickJump::runLift() {
    CActParamAnimGame* anim;
    bool finished = false;
    updateLiftSound(this);

    f32 step = mRiseSpeed * Scn_GetFrameDelta(gmScene);
    if (mTimer <= mRiseFrames) {
        mLiftOffset += step;
        if (mLiftOffset > mTop) {
            mLiftOffset = mTop;
        }

        // Pick up players inside the rising collider.
        for (int i = 0; i < 3; i++) {
            if ((field_74 & (2 << i)) == 0) {
                CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(i));
                if (actor != 0 && actor->mTarget[0] != 0 &&
                    jumptable_eu_80535830[mLiftCollider.kind](&mLiftCollider, actor->CfObject_getPosVector(),
                                                              &field_04) != 0 &&
                    actor->CfObject_getPosVector()->y <= mLiftOffset + field_04.y) {
                    field_74 |= 2 << i;
                    mRiderY[i] = actor->CfObject_getPosVector()->y;
                }
            }
        }
    } else if (field_78 == 0) {
        finished = true;
    }

    // Carry the riders up.
    for (int i = 0; i < 3; i++) {
        if ((field_74 & (2 << i)) != 0 && (field_74 & (0x10 << i)) == 0) {
            finished = false;
            CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(i));
            if (actor != 0) {
                mRiderY[i] += step;
                anim = (CActParamAnimGame*)actor->mTarget[0];
                if (anim != 0) {
                    ml::CVec3 pos(actor->CfObject_getPosVector()->x, mRiderY[i],
                                  actor->CfObject_getPosVector()->z);
                    actor->CfObject_setMoveTargetVec(&pos);
                    setAnimHeight(anim, 0.0f);
                    anim->field4EC |= 0x4000000;
                    if (i == 0) {
                        CfGimmick_SetGlobalFlagC0002();
                    }

                    if (mRiderY[i] >= mTop + field_04.y) {
                        field_74 |= 0x10 << i;
                        anim->field4EC &= ~0x4000000;
                        if (testFlag(0x1000)) {
                            // Head for the landing point.
                            field_74 |= 0x80 << i;
                            mPullX[i] = mLandPos.x - actor->CfObject_getPosVector()->x;
                            mPullZ[i] = mLandPos.z - actor->CfObject_getPosVector()->z;
                            f32 len = nw4r::math::FSqrt(mPullX[i] * mPullX[i] + mPullZ[i] * mPullZ[i]);
                            if (len) {
                                f32 inv = 1.0f / len;
                                mPullX[i] *= inv;
                                mPullZ[i] *= inv;
                            } else {
                                mPullX[i] = mPullZ[i] = 0.0f;
                            }
                        }
                    } else {
                        anim->field4EC |= 0x4000000;
                    }
                }
            }
        }
    }

    if (finished) {
        mState = 1;
        mTimer = 0.0f;
        if (field_80 != 0) {
            CfSoundMan_ApplySlotStop(1, field_80, 10);
            field_80 = 0;
        }
        for (int i = 0; i < 3; i++) {
            if ((field_74 & (2 << i)) != 0 && (field_74 & (0x10 << i)) == 0) {
                CfObjectMove* player = CfGameManager::getPlayer(i);
                if (player != 0) {
                    CActParamAnimGame* anim = (CActParamAnimGame*)player->mTarget[0];
                    if (anim != 0) {
                        anim->field4EC &= ~0x4000000;
                    }
                }
            }
        }
        field_74 &= ~0x7E;
    }
}

} // namespace cf
