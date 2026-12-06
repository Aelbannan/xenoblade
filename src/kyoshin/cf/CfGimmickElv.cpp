#include "kyoshin/cf/CfGimmickElv.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/scn/CScn.hpp"
#include "nw4r/math/math_types.h"

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names).
// ---------------------------------------------------------------------------
extern "C" {
void CfGimmick_ClearManagerBinding(cf::CfGimmick* self);
void CfGimmick_UnregisterSpawnedObject(CfGimmickReg* reg);
void CfGimmick_BuildColliderMtx(cf::CfGimmickCollider* collider, const f32* basis, const ml::CVec3* point);
void CfGimmick_LoadBdatAreaPosIndexed(cf::CfGimmick* self, f32* out, void* bdat, void* holder, int index);
void CfGimmick_LoadBdatAreaRotationIndexed(cf::CfGimmick* self, f32* out, void* bdat, void* holder, int index);
void CfGimmick_LoadBdatAreaExtentsIndexed(cf::CfGimmick* self, cf::CfGimmickCollider* out, void* bdat, void* holder,
                                          int index);
void CfGimmick_UpdateProximity(CfGimmickReg* reg, const ml::CVec3* point, u16 resourceId, f32 radius, s32 mod, s32 arg);
void CfGimmick_PostGimmickName(u16 resourceId);
unsigned int CfGimmick_IsMessageSystemBusy(void);
int CfGimmick_CheckPartyIdLoaded(cf::CfGimmick* self, CfGimmickObject* obj);
int CfGimmick_CheckStateFlag2CC8(u16 flag);
int CfGimmick_CheckTriggerGated(u32 mask, cf::CfGimmickCollider* collider, const ml::CVec3* point,
                                const f32* rotation, CfGimmickObject* obj);
u16 CfGimmick_PlaySoundAtPos(u16 id, const ml::CVec3* pos);
u16 CfGimmick_PlaySoundAtPosScaled(u16 id, const ml::CVec3* pos, f32 distance);
CfGimmickObject* CfGimmick_SpawnNamedObject(const char* name, int kind, const ml::CVec3* pos);
const char* CfGimmick_LookupBdatGimmickName(int index, int mod);
void ScnData_FwdB7D9C(void* scn, u8 lod);
void ScnData_FwdB7DD4(void* scn, u8 lod);
u16 ScnData_FwdB80CC(void* scn, u8 lod);
void CfSoundMan_WriteSlotParam(u32 handle, const ml::CVec3* pos);
}
void* getScnHandle();
const ml::CMat34* ScnData_FwdB80A4(void* scn, int source);
void CfGimmick_SetGlobalFlagC0002();

// Motion-state handlers, indexed by mState.
static void (cf::CfGimmickElv::*sStateFuncs[])() = {
    &cf::CfGimmickElv::waitArmed,
    &cf::CfGimmickElv::waitCall,
    &cf::CfGimmickElv::setDestA,
    &cf::CfGimmickElv::setDestB,
    &cf::CfGimmickElv::openShutter,
    &cf::CfGimmickElv::closeShutters,
    &cf::CfGimmickElv::moveLift,
    &cf::CfGimmickElv::waitLeave,
};

namespace cf {

CfGimmickElv::CfGimmickElv(int row) {
    field_82 = 3;

    void* bdat = Bdat_GetTable_AA34();
    void* holder = CfBdat::spCurElvGmFileData;
    field_64 = row;

    BdatValue gimId;
    gimId.w = getBdatStringColumnValue(holder, (const char*)gGimmickBdatColumns[11], row);
    mEventFlag = gimId.h;
    BdatValue msgId;
    msgId.w = getBdatStringColumnValue(holder, (const char*)gGimmickBdatColumns[12], row);
    field_6A = msgId.h;

    // The rectype column name starts with the area letter.
    char** columns = (char**)gGimmickBdatColumns;
    columns[10][0] = 'A';
    BdatValue recTypeA;
    recTypeA.w = getBdatStringColumnValue(holder, columns[10], row);
    field_66 = recTypeA.b;
    columns[10][0]++;
    BdatValue recTypeB;
    recTypeB.w = getBdatStringColumnValue(holder, columns[10], row);
    mRectypeB = recTypeB.b;
    columns[10][0]++;
    BdatValue recTypeC;
    recTypeC.w = getBdatStringColumnValue(holder, columns[10], row);
    mRectypeC = recTypeC.b;
    columns[10][0]++;
    BdatValue recTypeD;
    recTypeD.w = getBdatStringColumnValue(holder, columns[10], row);
    mRectypeD = recTypeD.b;

    CfGimmick_LoadBdatAreaPosIndexed(this, &field_04.x, bdat, &holder, 0);
    CfGimmick_LoadBdatAreaRotationIndexed(this, &field_10.x, bdat, &holder, 0);
    CfGimmick_LoadBdatAreaExtentsIndexed(this, &mCollider, bdat, &holder, 0);
    CfGimmick_LoadBdatAreaPosIndexed(this, &mPosB.x, bdat, &holder, 1);
    CfGimmick_LoadBdatAreaRotationIndexed(this, &mRotB.x, bdat, &holder, 1);
    CfGimmick_LoadBdatAreaExtentsIndexed(this, &mColliderB, bdat, &holder, 1);
    CfGimmick_LoadBdatAreaPosIndexed(this, &mPosC.x, bdat, &holder, 2);
    CfGimmick_LoadBdatAreaRotationIndexed(this, &mRotC.x, bdat, &holder, 2);
    CfGimmick_LoadBdatAreaExtentsIndexed(this, &mColliderC, bdat, &holder, 2);
    CfGimmick_LoadBdatAreaPosIndexed(this, &mPosD.x, bdat, &holder, 3);
    CfGimmick_LoadBdatAreaRotationIndexed(this, &mRotD.x, bdat, &holder, 3);
    CfGimmick_LoadBdatAreaExtentsIndexed(this, &mColliderD, bdat, &holder, 3);

    CfGimmick_UpdateColliderMatrix();

    BdatValue mapObj;
    mapObj.w = getBdatStringColumnValue(holder, "mapObj", row);
    field_68 = mapObj.h;
    BdatValue liftLod;
    liftLod.w = getBdatStringColumnValue(holder, "LIFTLOD", row);
    mLod[0] = liftLod.b;
    BdatValue shutterALod;
    shutterALod.w = getBdatStringColumnValue(holder, "shtALOD", row);
    mLod[1] = shutterALod.b;
    BdatValue shutterBLod;
    shutterBLod.w = getBdatStringColumnValue(holder, "shtBLOD", row);
    mLod[2] = shutterBLod.b;
    BdatValue switchLod;
    switchLod.w = getBdatStringColumnValue(holder, "swtLOD", row);
    mLod[3] = switchLod.b;
    if (mLod[0] != 0) {
        gGimmickPartySlotState[mLod[0] >> 5] &= ~(1 << (mLod[0] & 31));
    }

    BdatValue switchEf;
    switchEf.w = getBdatStringColumnValue(holder, "switchEF", row);
    mSwitchEffect = switchEf.b;
    BdatValue switchSe;
    switchSe.w = getBdatStringColumnValue(holder, "switchSE", row);
    mSwitchSe = switchSe.h;
    BdatValue shutterSe;
    shutterSe.w = getBdatStringColumnValue(holder, "shtSE", row);
    mShutterSe = shutterSe.h;
    BdatValue startSe;
    startSe.w = getBdatStringColumnValue(holder, "LSSE", row);
    mLiftStartSe = startSe.h;
    BdatValue loopSe;
    loopSe.w = getBdatStringColumnValue(holder, "LLSE", row);
    mLiftLoopSe = loopSe.h;
    BdatValue endSe;
    endSe.w = getBdatStringColumnValue(holder, "LESE", row);
    mLiftEndSe = endSe.h;
    BdatValue lodStop;
    lodStop.w = getBdatStringColumnValue(holder, "LODSTOP", row);
    u16 stop = lodStop.h;
    if (stop != 0 && mLod[0] != 0) {
        CTaskLOD::updateLODObject(mLod[0], stop);
    }

    for (int i = 0; i < 3; i++) {
        if (mLod[i] != 0) {
            CTaskLOD::removeLODEntry(mLod[i], 0.0f);
        }
    }
    if (mLod[0] != 0) {
        CTaskLOD::attachLODObject(mLod[0], 0);
        CTaskLOD::addLODEntry(mLod[0], 0);
    }

    // Shutters start closed unless their rectype opens them.
    u8 shutterA = mLod[1];
    if (shutterA != 0) {
        int open = 0;
        if (mRectypeC & 0x10) {
            open = 1;
            ScnData_FwdB7D9C(getScnHandle(), shutterA);
            CTaskLOD::refreshLOD(mLod[1], 1.0f);
            CTaskLOD::activateLOD(mLod[1]);
        }
        CTaskLOD::attachLODObject(mLod[1], open);
        CTaskLOD::addLODEntry(mLod[1], open);
    }
    u8 shutterB = mLod[2];
    if (shutterB != 0) {
        int open = 0;
        if (mRectypeD & 0x10) {
            open = 1;
            ScnData_FwdB7D9C(getScnHandle(), shutterB);
            CTaskLOD::refreshLOD(mLod[2], 1.0f);
            CTaskLOD::activateLOD(mLod[2]);
        }
        CTaskLOD::attachLODObject(mLod[2], open);
        CTaskLOD::addLODEntry(mLod[2], open);
    }

    if (field_66 & 8) {
        if (mLod[0] != 0) {
            CTaskLOD::clearLODEntry(mLod[0]);
        }
        field_74 |= 0x40;
    } else {
        field_74 |= 0x20;
    }
    if (field_66 & 0x80) {
        field_74 |= 0x2000;
    }
    if (field_66 & 0x40) {
        field_74 |= 0x4000;
    }
    if (mLod[1] == 0) {
        field_74 |= 2;
    }
    if (mLod[2] == 0) {
        field_74 |= 4;
    }

    mState = 0;
    mTimer = 0.0f;
    mMarkerD.field_00 = 0;
    mMarkerC.field_00 = 0;
    mMarkerB.field_00 = 0;
    mSwitchLod = 0;
}

CfGimmickElv::~CfGimmickElv() {
    CfGimmick_ClearManagerBinding(this);
    CfGimmick_UnregisterSpawnedObject(&field_7C);
    CfGimmick_UnregisterSpawnedObject(&mMarkerB);
    CfGimmick_UnregisterSpawnedObject(&mMarkerC);
    CfGimmick_UnregisterSpawnedObject(&mMarkerD);
}

void CfGimmickElv::CfGimmick_Update() {
    if (gGimmickPartyFlags & 2) {
        (this->*sStateFuncs[mState])();
        updateMarkers();
    }
}

// Show (lift at call point B) or hide the lift model.
void CfGimmickElv::setLodVisible(int show) {
    u8 lod = mLod[0];
    if (lod != 0) {
        field_74 &= ~0x1000E0;
        if (show != 0) {
            field_74 |= 0x40;
            CTaskLOD::clearLODEntry(lod);
        } else {
            field_74 |= 0x20;
            CTaskLOD::removeLODEntry(lod, 0.0f);
        }
        CTaskLOD::getLODOrSelf(mLod[0]);
    }
}

void CfGimmickElv::CfGimmick_UpdateColliderMatrix() {
    CfGimmick_BuildColliderMtx(&mCollider, &field_04.x, &field_10);
    CfGimmick_BuildColliderMtx(&mColliderB, &mPosB.x, &mRotB);
    CfGimmick_BuildColliderMtx(&mColliderC, &mPosC.x, &mRotC);
    CfGimmick_BuildColliderMtx(&mColliderD, &mPosD.x, &mRotD);
}

// Keep the call-point markers spawned, and the shutter markers while the
// lift is waiting for a call.
void CfGimmickElv::updateMarkers() {
    if ((field_66 & 1) && field_7C.field_00 == 0) {
        field_7C.field_00 = CfGimmick_SpawnNamedObject(CfGimmick_LookupBdatGimmickName(field_6A, 0), 0xF, &field_04);
    }
    if ((mRectypeB & 1) && mMarkerB.field_00 == 0) {
        mMarkerB.field_00 = CfGimmick_SpawnNamedObject(CfGimmick_LookupBdatGimmickName(field_6A, 0), 0xF, &mPosB);
    }
    if (field_74 & 0x100) {
        if ((mRectypeC & 1) && (field_74 & 0x800000)) {
            CfGimmick_UpdateProximity(&mMarkerC, &mPosC, field_6A, 5.0f, 1, 0);
        }
        if ((mRectypeD & 1) && (field_74 & 0x1000000)) {
            CfGimmick_UpdateProximity(&mMarkerD, &mPosD, field_6A, 5.0f, 1, 0);
        }
    } else {
        CfGimmick_UnregisterSpawnedObject(&mMarkerC);
        CfGimmick_UnregisterSpawnedObject(&mMarkerD);
    }
    field_74 &= ~0x1E00100;
}

// State 0: wait for the lift to be armed (message, markers, event flag).
void CfGimmickElv::waitArmed() {
    if (!testFlag(0x2000)) {
        field_74 |= 0x1E00100;
        if (field_74 & 0x200) {
            if (CfGimmick_IsMessageSystemBusy() != 0) {
                return;
            }
            field_74 &= ~0x200;
        } else {
            int busy = 0;
            if (field_66 & 1) {
                busy = (busy | CfGimmick_CheckPartyIdLoaded(this, field_7C.field_00)) != 0;
            }
            if (mRectypeB & 1) {
                busy = (busy | CfGimmick_CheckPartyIdLoaded(this, mMarkerB.field_00)) != 0;
            }
            if (mRectypeC & 1) {
                busy = (busy | CfGimmick_CheckPartyIdLoaded(this, mMarkerC.field_00)) != 0;
            }
            if (mRectypeD & 1) {
                busy = (busy | CfGimmick_CheckPartyIdLoaded(this, mMarkerD.field_00)) != 0;
            }
            if (busy != 0) {
                CfGimmick_PostGimmickName(field_6A);
                field_74 |= 0x200;
                return;
            }
        }
    }
    if (mEventFlag == 0 || CfGimmick_CheckStateFlag2CC8(mEventFlag) != 0) {
        mState = 1;
    }
}

inline void CfGimmickElv::spawnSwitchEffect(const ml::CVec3* pos, f32 angle) {
    if (mSwitchEffect != 0) {
        CfGimmick_ClearManagerBinding(this);
        switchEffect() = (CfObjectEff*)cf::CfGameManager::createBattleActor(mSwitchEffect, 0);
        if (switchEffect() != 0) {
            switchEffect()->mFieldB0 = (u8*)this;
            switchEffect()->CfObject_setMoveTargetVec(pos);
            switchEffect()->CfObject_setMoveHeadAngle(angle);
        }
    }
}

// State 1: wait for someone to call the lift at a call point or a shutter.
void CfGimmickElv::waitCall() {
    field_74 |= 0x100;
    if (field_74 & 2) {
        if (field_74 & 0x20) {
            field_74 |= 0x800000;
            if (CfGimmick_CheckTriggerGated(mRectypeC, &mColliderC, &mPosC, &mRotC.x, mMarkerC.field_00) != 0) {
                mState = 3;
                field_74 &= ~0x1000;
                if (mSwitchSe != 0) {
                    CfGimmick_PlaySoundAtPos(mSwitchSe, &mPosC);
                }
            }
        }
    } else {
        field_74 |= 0x200000;
        if (CfGimmick_CheckTriggerGated(field_66, &mCollider, &field_04, &field_10.x, field_7C.field_00) != 0) {
            mState = 2;
            field_74 |= 0x1000;
            if (mSwitchSe != 0) {
                CfGimmick_PlaySoundAtPos(mSwitchSe, &field_04);
            }
            spawnSwitchEffect(&field_04, field_10.y);
        }
    }

    if (testFlag(4)) {
        if (testFlag(0x40)) {
            field_74 |= 0x1000000;
            if (CfGimmick_CheckTriggerGated(mRectypeD, &mColliderD, &mPosD, &mRotD.x, mMarkerD.field_00) != 0) {
                mState = 2;
                field_74 &= ~0x1000;
                if (mSwitchSe != 0) {
                    CfGimmick_PlaySoundAtPos(mSwitchSe, &mPosD);
                }
            }
        }
    } else {
        field_74 |= 0x400000;
        if (CfGimmick_CheckTriggerGated(mRectypeB, &mColliderB, &mPosB, &mRotB.x, mMarkerB.field_00) != 0) {
            mState = 3;
            field_74 |= 0x1000;
            if (mSwitchSe != 0) {
                CfGimmick_PlaySoundAtPos(mSwitchSe, &mPosB);
            }
            spawnSwitchEffect(&mPosB, mRotB.y);
        }
    }
}

// State 2: send the lift to call point A.
void CfGimmickElv::setDestA() {
    mDest = 0;
    if (field_74 & 0x20) {
        mState = 4;
    } else {
        mState = 5;
    }
}

// State 3: send the lift to call point B.
void CfGimmickElv::setDestB() {
    mDest = 1;
    if (field_74 & 0x40) {
        mState = 4;
    } else {
        mState = 5;
    }
}

// State 4: open the shutter at the lift's current call point.
void CfGimmickElv::openShutter() {
    mTimer += Scn_GetFrameDelta(gmScene);
    bool done = true;
    u32 closed = 2 << mDest;
    if (!testFlag(closed)) {
        u8 lod = mLod[mDest + 1];
        if (lod != 0) {
            done = false;
            u8 rectype = mDest != 0 ? mRectypeD : mRectypeC;
            if (testFlag(8 << mDest)) {
                if (rectype & 0x10) {
                    if (mTimer >= 30.0f) {
                        CTaskLOD::deactivateLOD(lod);
                        ScnData_FwdB7DD4(getScnHandle(), lod);
                        field_74 &= ~(8 << mDest);
                        field_74 |= 2 << mDest;
                    } else {
                        CTaskLOD::refreshLOD(lod, 1.0f - mTimer / 30.0f);
                    }
                } else if (CTaskLOD::getLODDistance(lod) >= mTopLevel) {
                    CTaskLOD::attachLODObject(lod, 0);
                    field_74 &= ~(8 << mDest);
                    field_74 |= 2 << mDest;
                }
            } else {
                if (rectype & 0x10) {
                    CTaskLOD::refreshLOD(lod, 1.0f);
                } else {
                    CTaskLOD::attachLODObject(lod, 1);
                    CTaskLOD::detachLODObject(lod, 0);
                }
                mTopLevel = CTaskLOD::getLODLevel(lod);
                field_74 |= 8 << mDest;
                mTimer = 0.0f;
                if (mShutterSe != 0) {
                    CfGimmick_PlaySoundAtPos(mShutterSe, mDest != 0 ? &mPosB : &field_04);
                }
            }
        } else {
            field_74 &= ~closed;
        }
    }
    if (done) {
        mState = 7;
    }
}

// State 5: close both shutters before the lift moves.
void CfGimmickElv::closeShutters() {
    mTimer += Scn_GetFrameDelta(gmScene);
    bool done = true;
    for (int i = 0; i < 2; i++) {
        u32 closed = 2 << i;
        u32 fading;
        if (testFlag(closed)) {
            done = false;
            u8 lod = mLod[i + 1];
            if (lod != 0) {
                u8 rectype = i != 0 ? mRectypeD : mRectypeC;
                fading = 8 << i;
                if (testFlag(fading)) {
                    if (rectype & 0x10) {
                        if (mTimer >= 30.0f) {
                            ScnData_FwdB7D9C(getScnHandle(), lod);
                            CTaskLOD::refreshLOD(lod, 1.0f);
                            field_74 &= ~fading;
                        field_74 &= ~closed;
                        } else {
                            CTaskLOD::refreshLOD(lod, mTimer / 30.0f);
                        }
                    } else if (CTaskLOD::getLODDistance(lod) <= 0.0f) {
                        field_74 &= ~fading;
                        field_74 &= ~closed;
                        CTaskLOD::attachLODObject(lod, 0);
                    }
                } else {
                    if (rectype & 0x10) {
                        CTaskLOD::activateLOD(lod);
                        CTaskLOD::refreshLOD(lod, 0.0f);
                    } else {
                        CTaskLOD::attachLODObject(lod, 1);
                        CTaskLOD::detachLODObject(lod, 1);
                    }
                    field_74 |= fading;
                    if (mShutterSe != 0) {
                        CfGimmick_PlaySoundAtPos(mShutterSe, i != 0 ? &mPosB : &field_04);
                    }
                    mTimer = 0.0f;
                }
            } else {
                field_74 &= ~closed;
            }
        }
    }
    if (!testFlag(0x1000)) {
        CfGimmick_SetGlobalFlagC0002();
    }
    if (done) {
        mState = 6;
        if (!testFlag(0x1000)) {
            mTimer = 30.0f;
        } else {
            mTimer = 0.0f;
        }
    }
}

// State 6: move the lift to mDest, with its sounds and the switch model.
void CfGimmickElv::moveLift() {
    bool done = true;
    if ((field_74 & (0x20 << mDest)) == 0) {
        mTimer -= Scn_GetFrameDelta(gmScene);
        if (mTimer > 0.0f) {
            CfGimmick_SetGlobalFlagC0002();
        } else {
            mTimer = 0.0f;
        }

        u8 lod = mLod[0];
        if (lod != 0) {
            done = false;
            if (field_74 & 0x80) {
                bool arrived = false;
                f32 level = CTaskLOD::getLODDistance(lod);
                if (mDest != 0) {
                    if (level >= mTopLevel) {
                        arrived = true;
                    }
                    if (field_74 & 0x2000000) {
                        f32 next;
                        if (field_74 & 0x4000) {
                            next = level + 4.0f * Scn_GetFrameDelta(gmScene);
                        } else {
                            next = level + Scn_GetFrameDelta(gmScene);
                        }
                        if (next > mTopLevel) {
                            next = mTopLevel;
                        }
                        CTaskLOD::removeLODEntry(lod, next);
                    }
                } else {
                    if (level <= 0.0f) {
                        arrived = true;
                    }
                    if (field_74 & 0x2000000) {
                        f32 next;
                        if (field_74 & 0x4000) {
                            next = level - 4.0f * Scn_GetFrameDelta(gmScene);
                        } else {
                            next = level - Scn_GetFrameDelta(gmScene);
                        }
                        if (next < 0.0f) {
                            next = 0.0f;
                        }
                        CTaskLOD::removeLODEntry(lod, next);
                    }
                }

                if (arrived) {
                    if (field_74 & 0x400) {
                        CTaskLOD::setLODObject(mLod[3], mSwitchLod);
                    }
                    field_74 = (field_74 & ~0x2100CE0) | (0x20 << mDest);
                    CTaskLOD::attachLODObject(lod, 0);
                    if (mLiftEndSe != 0) {
                        CfGimmick_PlaySoundAtPos(mLiftEndSe, mDest != 0 ? &mPosB : &field_04);
                    }
                    if (field_80 != 0) {
                        CfSoundMan_ApplySlotStop(1, field_80, 10);
                        field_80 = 0;
                    }
                } else {
                    if ((field_74 & 0x100000) && CfSoundMan_IsRecordActive(1) != 0) {
                        field_74 &= ~0x100000;
                        const ml::CMat34* mtx = ScnData_FwdB80A4(getScnHandle(), mSoundSource);
                        if (mtx != 0) {
                            ml::CVec3 pos(mtx->m[0][3], mtx->m[1][3], mtx->m[2][3]);
                            field_80 = CfGimmick_PlaySoundAtPosScaled(mLiftLoopSe, &pos, 200.0f);
                            if (field_80 != 0) {
                                CfSoundMan_WriteSlotGain(1, field_80, 0x10);
                            }
                        } else {
                            field_80 = CfSoundMan::playActorSound(1, mLiftLoopSe, 0, 0, 1.0f);
                            mSoundSource = 0xFFFF;
                        }
                    }
                    if (field_80 != 0 && mSoundSource != -1) {
                        const ml::CMat34* mtx = ScnData_FwdB80A4(getScnHandle(), mSoundSource);
                        if (mtx != 0) {
                            ml::CVec3 pos(mtx->m[0][3], mtx->m[1][3], mtx->m[2][3]);
                            CfSoundMan_WriteSlotParam(field_80, &pos);
                        }
                    }
                    if (field_74 & 0x400) {
                        mSwitchTimer += Scn_GetFrameDelta(gmScene);
                        if (mSwitchTimer >= 30.0f) {
                            mSwitchTimer = 0.0f;
                            if (field_74 & 0x800) {
                                CTaskLOD::setLODObject(mLod[3], mSwitchLod);
                                field_74 &= ~0x800;
                                if (mSwitchSe != 0) {
                                    ml::CVec3 toA = gGimmickAnchorPoint - field_04;
                                    ml::CVec3 toB = gGimmickAnchorPoint - mPosB;
                                    f32 distA = nw4r::math::VEC3LenSq(toA);
                                    f32 distB = nw4r::math::VEC3LenSq(toB);
                                    if (distA >= distB) {
                                        if (distB <= 900.0f) {
                                            CfGimmick_PlaySoundAtPos(mSwitchSe, &mPosB);
                                        }
                                    } else if (distA <= 900.0f) {
                                        CfGimmick_PlaySoundAtPos(mSwitchSe, &field_04);
                                    }
                                }
                            } else {
                                CTaskLOD::setLODObject(mLod[3], 5);
                                field_74 |= 0x800;
                            }
                        }
                    }
                }
            } else {
                CTaskLOD::attachLODObject(lod, 1);
                if (mDest != 0) {
                    CTaskLOD::detachLODObject(lod, 0);
                    mTopLevel = CTaskLOD::getLODLevel(lod);
                } else {
                    CTaskLOD::detachLODObject(lod, 1);
                }
                field_74 |= 0x80;
                if (mLiftStartSe != 0) {
                    CfGimmick_PlaySoundAtPos(mLiftStartSe, mDest == 0 ? &mPosB : &field_04);
                }
                if (mLiftLoopSe != 0) {
                    if (field_80 != 0) {
                        CfSoundMan_ApplySlotStop(1, field_80, 10);
                        field_80 = 0;
                    }
                    mSoundSource = ScnData_FwdB80CC(getScnHandle(), lod);
                    field_74 |= 0x100000;
                }
                if (field_74 & 0x1000) {
                    if (mLod[3] != 0) {
                        mSwitchLod = CTaskLOD::getLODObject(mLod[3]);
                        mSwitchTimer = 30.0f;
                        field_74 |= 0x400;
                    }
                    field_74 = (field_74 & ~0x1000) | 0x2000000;
                }
            }
        } else {
            field_74 &= ~(0x20 << mDest);
        }
    }
    if (done) {
        mTimer = 0.0f;
        mState = 4;
    }
}

// State 7: wait for the party to leave the arrival shutter area.
void CfGimmickElv::waitLeave() {
    if (field_74 & 0x20) {
        if (!(mRectypeC & 5) && jumptable_eu_80535830[mColliderC.kind](&mColliderC, &gGimmickAnchorPoint, &mPosC) != 0) {
            return;
        }
    } else if (!(mRectypeD & 5) &&
               jumptable_eu_80535830[mColliderD.kind](&mColliderD, &gGimmickAnchorPoint, &mPosD) != 0) {
        return;
    }
    mState = 1;
}

} // namespace cf
