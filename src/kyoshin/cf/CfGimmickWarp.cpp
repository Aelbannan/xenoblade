#include "kyoshin/cf/CfGimmickWarp.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectEffSymbols.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "monolib/scn/CScn.hpp"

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
void CfGimmick_ApplyPartyMoveSpeedGated(f32 value);
u32 getResourceFromTable__Q22cf13CfGameManagerFv(u32 resourceId);
void setChildB59__(void* obj, s8 val);
int ScnRes_VertRayForward_E398(ml::CVec3 vec, int a, int b, int c, f32 d, f32 e);
void ScnRes_CopyEntryHead(void* out, int a);
void InitRecord(cf::CfPartyInfo* out, ml::CVec3 pos, f32 yaw, int a, int index, f32 dist, f32 height);
int CPartsChange_ProcessPartyInfo(cf::CfPartyInfo* record, ml::CVec3* out);
void movePcResetAndSetPos(u8* record, const ml::CVec3* pos);
void cfCam_syncFollowD(void);
extern f32 lbl_eu_8066AF20;
}
void CfGimmick_SetGlobalFlagC0002();
void CfGimmick_SetGlobalFlagD0000();
void CfGimmick_SetGlobalFlag40000();
void CfGimmick_ApplyPartyMoveSpeed(f32 value);

// Motion-state handlers, indexed by mState.
static void (cf::CfGimmickWarp::*sStateFuncs[])() = {
    &cf::CfGimmickWarp::tryFire,
    &cf::CfGimmickWarp::checkTrigger,
    &cf::CfGimmickWarp::armWarp,
    &cf::CfGimmickWarp::checkLaunch,
    &cf::CfGimmickWarp::gatherParty,
    &cf::CfGimmickWarp::waitEffects,
    &cf::CfGimmickWarp::doWarp,
    &cf::CfGimmickWarp::finishWarp,
    &cf::CfGimmickWarp::checkReady,
    &cf::CfGimmickWarp::checkReadyBoth,
};

namespace cf {

// Target object handed back by the player's move sub-object; its +0x8C
// block is the move-reset record.
struct WarpMoveTarget {
    u8 pad00[0x8C];
    u8 record[4];
};

static inline CfObjectEff*& warpEffect0(CfGimmickWarp* self) {
    return reinterpret_cast<CfObjectEff*&>(self->field_78);
}

CfGimmickWarp::CfGimmickWarp(int row) {
    field_82 = 4;

    void* bdat = Bdat_GetTable_AA34();
    void* holder = CfBdat::spCurWarpGmFileData;
    field_64 = row;

    BdatValue gimId;
    gimId.w = getBdatStringColumnValue(holder, (const char*)gGimmickBdatColumns[11], row);
    mEventFlag = gimId.h;
    BdatValue warpEF;
    warpEF.w = getBdatStringColumnValue(holder, "warpEF", row);
    mWarpEffect = warpEF.b;
    BdatValue warpSE;
    warpSE.w = getBdatStringColumnValue(holder, "warpSE", row);
    mWarpSe = warpSE.h;
    BdatValue msgId;
    msgId.w = getBdatStringColumnValue(holder, (const char*)gGimmickBdatColumns[12], row);
    field_6A = msgId.h;

    CfGimmick_LoadBdatAreaPosIndexed(this, &field_04.x, bdat, &holder, 0);
    CfGimmick_LoadBdatAreaRotationIndexed(this, &field_10.x, bdat, &holder, 0);
    CfGimmick_LoadBdatAreaExtentsIndexed(this, &mCollider, bdat, &holder, 0);
    CfGimmick_LoadBdatAreaPosIndexed(this, &mPosB.x, bdat, &holder, 1);
    CfGimmick_LoadBdatAreaRotationIndexed(this, &mRotB.x, bdat, &holder, 1);
    CfGimmick_LoadBdatAreaExtentsIndexed(this, &mColliderB, bdat, &holder, 1);

    // The rectype column name starts with the side letter.
    char** columns = (char**)gGimmickBdatColumns;
    columns[10][0] = 'A';
    BdatValue recTypeA;
    recTypeA.w = getBdatStringColumnValue(holder, columns[10], row);
    field_66 = recTypeA.b;
    columns[10][0]++;
    BdatValue recTypeB;
    recTypeB.w = getBdatStringColumnValue(holder, columns[10], row);
    mRectypeB = recTypeB.b;
    BdatValue rotYA;
    rotYA.w = getBdatStringColumnValue(holder, "A_roty", row);
    mRotYA = rotYA.s;
    BdatValue rotYB;
    rotYB.w = getBdatStringColumnValue(holder, "B_roty", row);
    mRotYB = rotYB.s;
    BdatValue itemId;
    itemId.w = getBdatStringColumnValue(holder, (const char*)gGimmickBdatColumns[15], row);
    mItemId = itemId.h;
    BdatValue itemCount;
    itemCount.w = getBdatStringColumnValue(holder, (const char*)gGimmickBdatColumns[16], row);
    mItemCount = itemCount.h;
    BdatValue countMin;
    countMin.w = getBdatStringColumnValue(holder, (const char*)gGimmickBdatColumns[13], row);
    field_6C = countMin.h;
    BdatValue countMax;
    countMax.w = getBdatStringColumnValue(holder, (const char*)gGimmickBdatColumns[14], row);
    field_6E = countMax.h;

    if ((field_66 & 8) == 0) {
        field_74 |= 0x40;
    }
    if ((mRectypeB & 8) == 0) {
        field_74 |= 0x80;
    }

    CfGimmick_UpdateColliderMatrix();

    mState = 0;
    mSide = 0;
    mTimer = 0.0f;
    mProximityB.field_00 = 0;
    mEffect2 = 0;
    mEffect1 = 0;
    field_74 |= 0x100;
}

CfGimmickWarp::~CfGimmickWarp() {
    CfGimmick_ClearManagerBinding(this);
    CfGimmick_UnregisterSpawnedObject(&field_7C);
    CfGimmick_UnregisterSpawnedObject(&mProximityB);
}

void CfGimmickWarp::CfGimmick_Update() {
    (this->*sStateFuncs[mState])();
    if ((field_74 & 0x10) != 0) {
        if ((field_66 & 1) != 0) {
            CfGimmick_UpdateProximity(&field_7C, &field_04, field_6A, 5.0f, 0, 0);
        }
        if ((mRectypeB & 1) != 0) {
            CfGimmick_UpdateProximity(&mProximityB, &mPosB, field_6A, 5.0f, 0, 0);
        }
        field_74 &= ~0x10;
    } else {
        CfGimmick_UnregisterSpawnedObject(&field_7C);
        CfGimmick_UnregisterSpawnedObject(&mProximityB);
    }
}

// An effect is being torn down: drop every effect binding.
void CfGimmickWarp::CfGimmick_DetachManager(CfGameManager* other) {
    mEffect2 = 0;
    mEffect1 = 0;
    field_78 = 0;
    field_74 &= ~1;
}

void CfGimmickWarp::CfGimmick_UpdateColliderMatrix() {
    CfGimmick_BuildColliderMtx(&mCollider, &field_04.x, &field_10);
    CfGimmick_BuildColliderMtx(&mColliderB, &mPosB.x, &mRotB);
}

inline void CfGimmickWarp::releaseEffects() {
    if (warpEffect0(this) != 0) {
        setChildB59__(warpEffect0(this), 1);
        warpEffect0(this)->mFieldB0 = 0;
        warpEffect0(this) = 0;
    }
    if (mEffect1 != 0) {
        setChildB59__(mEffect1, 1);
        mEffect1->mFieldB0 = 0;
        mEffect1 = 0;
    }
    if (mEffect2 != 0) {
        setChildB59__(mEffect2, 1);
        mEffect2->mFieldB0 = 0;
        mEffect2 = 0;
    }
}

// Restart the warp effect on every player, and the warp sound.
inline void CfGimmickWarp::spawnEffects() {
    if (mWarpEffect != 0) {
        releaseEffects();
        if (field_80 != 0) {
            CfSoundMan_ApplySlotStop(1, field_80, 0xa);
            field_80 = 0;
        }
        field_74 &= ~1;

        warpEffect0(this) = (CfObjectEff*)cf::CfGameManager::createBattleActor(mWarpEffect, 0);
        if (warpEffect0(this) != 0) {
            bindPartnerO_(warpEffect0(this), (u8*)CfGameManager::getPlayer(0), 0);
        }
        mEffect1 = (CfObjectEff*)cf::CfGameManager::createBattleActor(mWarpEffect, 0);
        if (mEffect1 != 0) {
            bindPartnerO_(mEffect1, (u8*)CfGameManager::getPlayer(1), 0);
        }
        mEffect2 = (CfObjectEff*)cf::CfGameManager::createBattleActor(mWarpEffect, 0);
        if (mEffect2 != 0) {
            bindPartnerO_(mEffect2, (u8*)CfGameManager::getPlayer(2), 0);
        }

        if (warpEffect0(this) != 0) {
            warpEffect0(this)->mFieldB0 = (u8*)this;
        }
        if (mEffect1 != 0) {
            mEffect1->mFieldB0 = (u8*)this;
        }
        if (mEffect2 != 0) {
            mEffect2->mFieldB0 = (u8*)this;
        }
        if (mWarpSe != 0) {
            field_80 = CfGimmick_PlaySoundAtPos(mWarpSe, &gGimmickAnchorPoint);
        }
        field_74 |= 1;
    }
}

// Start the warp: hold the party while the leader is still busy (state 4),
// otherwise play the warp effects (state 5).
inline void CfGimmickWarp::startWarp() {
    CfGimmick_SetGlobalFlagC0002();
    CfGimmick_SetGlobalFlagD0000();
    CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(0));
    if (actor != 0) {
        u32 id = *(u32*)reinterpret_cast<CObjectState*>(actor->CActorState::unk4)->getStateData();
        if (testActorStatus(actor, &id, 0x803) != 0) {
            if (!actor->checkStateFlags(0x200)) {
                actor->setStateBitMask(0x200);
            }
            mState = 4;
            mTimer = 0.0f;
            return;
        }
    }
    mState = 5;
    spawnEffects();
    CfGimmick_ApplyPartyMoveSpeed(10.0f);
}

// State 0: wait for the warp to be armed (party flag, message, event counts).
void CfGimmickWarp::tryFire() {
    if ((gGimmickPartyFlags & 2) == 0) {
        return;
    }

    bool first = testFlag(0x100);
    field_74 &= ~0x100;
    if ((field_74 & 0x20) != 0) {
        if (CfGimmick_IsMessageSystemBusy() != 0) {
            return;
        }
        field_74 &= ~0x20;
    } else {
        int busy = 0;
        if ((field_66 & 1) != 0) {
            busy = (busy | CfGimmick_CheckPartyIdLoaded(this, field_7C.field_00)) != 0;
        }
        if ((mRectypeB & 1) != 0) {
            busy = (busy | CfGimmick_CheckPartyIdLoaded(this, mProximityB.field_00)) != 0;
        }
        if (busy != 0) {
            CfGimmick_PostGimmickName(field_6A);
            field_74 |= 0x20;
            return;
        }
    }

    field_74 |= 0x10;
    if (field_6E != 0) {
        u32 count = CfGameManager::getQueuedFileEventCount();
        if (field_6C > count || count > field_6E) {
            return;
        }
    }
    if (mItemId != 0 && getResourceFromTable__Q22cf13CfGameManagerFv(mItemId) < mItemCount) {
        return;
    }
    if (mEventFlag != 0 && CfGimmick_CheckStateFlag2CC8(mEventFlag) == 0) {
        return;
    }
    if (first) {
        mState = 9;
    } else {
        mState = 1;
    }
}

// State 1: wait for the party to step into either end.
void CfGimmickWarp::checkTrigger() {
    field_74 |= 0x10;
    if ((field_74 & 0x40) != 0 &&
        CfGimmick_CheckTriggerGated(field_66, &mCollider, &field_04, &field_10.x, field_7C.field_00) != 0) {
        mSide = 0;
        if ((field_66 & 1) != 0) {
            startWarp();
        } else {
            mState = 2;
            mTimer = 30.0f;
        }
    } else if ((field_74 & 0x80) != 0 &&
               CfGimmick_CheckTriggerGated(mRectypeB, &mColliderB, &mPosB, &mRotB.x, mProximityB.field_00) != 0) {
        mSide = 1;
        if ((mRectypeB & 1) != 0) {
            startWarp();
        } else {
            mState = 2;
            mTimer = 30.0f;
        }
    }
}

// State 2: the leader stands on the warp; count down unless a battle runs.
void CfGimmickWarp::armWarp() {
    if (CBattleManager::getInstance()->isChainActive() || CBattleManager::getInstance()->unk20C8.unk0 != 0) {
        mTimer = 30.0f;
        return;
    }

    bool inside = false;
    if (mSide != 0) {
        if (jumptable_eu_80535830[mColliderB.kind](&mColliderB, &gGimmickAnchorPoint, &mPosB) != 0) {
            inside = true;
        }
    } else if (jumptable_eu_80535830[mCollider.kind](&mCollider, &gGimmickAnchorPoint, &field_04) != 0) {
        inside = true;
    }
    if (inside) {
        CfGimmick_SetGlobalFlag40000();
        mTimer -= Scn_GetFrameDelta(gmScene);
        if (mTimer <= 0.0f) {
            startWarp();
        }
    } else {
        mState = 1;
    }
}

// State 3: wait for the effects to finish, or for the leader to step off.
void CfGimmickWarp::checkLaunch() {
    bool inside = false;
    if (mSide != 0) {
        if (jumptable_eu_80535830[mColliderB.kind](&mColliderB, &gGimmickAnchorPoint, &mPosB) != 0) {
            inside = true;
        }
    } else if (jumptable_eu_80535830[mCollider.kind](&mCollider, &gGimmickAnchorPoint, &field_04) != 0) {
        inside = true;
    }
    if (inside) {
        if ((field_74 & 1) == 0) {
            mState = 6;
        }
        return;
    }

    releaseEffects();
    if (field_80 != 0) {
        CfSoundMan_ApplySlotStop(1, field_80, 0xa);
        field_80 = 0;
    }
    u32 flags = field_74;
    mState = 1;
    field_74 = flags & ~1;
}

// State 4: wait for the party to be free (or time out), then start the warp.
void CfGimmickWarp::gatherParty() {
    bool ready = true;
    for (int i = 0; i < 3; i++) {
        CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(i));
        if (actor != 0) {
            u32 idA = *(u32*)reinterpret_cast<CObjectState*>(actor->CActorState::unk4)->getStateData();
            u32 idB;
            if (testActorStatus(actor, &idA, 8) != 0
                || (idB = *(u32*)reinterpret_cast<CObjectState*>(actor->CActorState::unk4)->getStateData(),
                    testActorStatus(actor, &idB, 7) != 0)) {
                ready = false;
                break;
            }
        }
    }

    mTimer += Scn_GetFrameDelta(gmScene);
    if (mTimer >= 120.0f || (ready && mTimer >= 10.0f)) {
        CfGimmick_SetGlobalFlagC0002();
        CfGimmick_SetGlobalFlagD0000();
        mState = 5;
        spawnEffects();
        CfGimmick_ApplyPartyMoveSpeed(10.0f);
    } else {
        CfGimmick_SetGlobalFlagC0002();
        CfGimmick_SetGlobalFlagD0000();
    }
}

// State 5: hold the party until the effects have played.
void CfGimmickWarp::waitEffects() {
    CfGimmick_SetGlobalFlagC0002();
    CfGimmick_SetGlobalFlagD0000();
    if ((field_74 & 1) == 0) {
        mState = 6;
    }
}

// State 6: fade out, then move the party to the far end.
void CfGimmickWarp::doWarp() {
    CfGimmick_SetGlobalFlagC0002();
    CfGimmick_SetGlobalFlagD0000();
    if (testFlag(2)) {
        mTimer -= Scn_GetFrameDelta(gmScene);
        if (mTimer <= 0.0f) {
            field_74 &= ~2;
            cfCam_syncFollowD();

            CfObjectMove* leader = CfGameManager::getPlayer(0);
            ml::CVec3 pos;
            f32 yaw;
            if (mSide != 0) {
                pos = field_04;
                yaw = mRotYA * ml::deg2rad;
            } else {
                pos = mPosB;
                yaw = mRotYB * ml::deg2rad;
            }

            ml::CVec3 top = pos + ml::CVec3(0.0f, 2.0f, 0.0f);
            if (ScnRes_VertRayForward_E398(top, 0, 0, 0, -4.0f, lbl_eu_8066AF20)) {
                ScnRes_CopyEntryHead(&pos, 0);
            }
            leader->CfObject_syncMoveTarget(&pos);
            leader->CfObject_setMoveYaw(yaw);

            for (int i = 1; i < 3; i++) {
                CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(i));
                if (actor != 0) {
                    CfPartyInfo record;
                    ml::CVec3 dest;
                    InitRecord(&record, pos, yaw, 6, i, 2.0f, 0.0f);
                    if (CPartsChange_ProcessPartyInfo(&record, &dest) != 0) {
                        actor->CfObject_syncMoveTarget(&dest);
                        actor->CfObject_setMoveYaw(yaw);
                        WarpMoveTarget* target = (WarpMoveTarget*)actor->CfObject_getCurrentTarget();
                        if (target != 0) {
                            movePcResetAndSetPos(target->record, &pos);
                        }
                    }
                }
            }

            CObjectState* camera = reinterpret_cast<CObjectState*>(CfGameManager::getCameraDataBlock());
            if (camera != 0) {
                camera->checkStateFlags(0);
            }
            mState = 7;
            mTimer = 10.0f;
        }
    } else {
        mTimer = 20.0f;
        field_74 |= 2;
        ml::CCol4 fade(0.0f, 0.0f, 0.0f, 1.0f);
        CfGameManager::func_8008566C(0x14, &fade, 1);
    }
}

// State 7: fade back in, replaying the effects at the far end.
void CfGimmickWarp::finishWarp() {
    CfGimmick_SetGlobalFlagC0002();
    CfGimmick_SetGlobalFlagD0000();
    if ((field_74 & 2) != 0) {
        mTimer -= Scn_GetFrameDelta(gmScene);
        if (!testFlag(4)) {
            if (mTimer <= 5.0f) {
                field_74 |= 4;
                CfGimmick_ApplyPartyMoveSpeedGated(5.0f);
            } else {
                if (mTimer <= 30.0f && !testFlag(8)) {
                    spawnEffects();
                    field_74 |= 8;
                }
                for (int i = 0; i < 3; i++) {
                    CfObjectMove* player = CfGameManager::getPlayer(i);
                    if (player != 0) {
                        player->CfObject_syncModelRate(1.0f);
                    }
                }
            }
        }
        if (mTimer <= 0.0f) {
            mTimer = 0.0f;
            if (!testFlag(1)) {
                mState = 8;
                field_74 &= ~0xE;
            }
        }
    } else {
        mTimer -= Scn_GetFrameDelta(gmScene);
        if (mTimer <= 0.0f) {
            field_74 |= 2;
            mTimer = 35.0f;
            ml::CCol4 fade(0.0f, 0.0f, 0.0f, 0.0f);
            CfGameManager::func_8008566C(0x14, &fade, 1);
        }
    }
}

// State 8: wait until the party has left the arrival end.
void CfGimmickWarp::checkReady() {
    bool clear = false;
    if (mSide != 0) {
        if ((field_66 & 1) != 0) {
            clear = true;
        } else if (jumptable_eu_80535830[mCollider.kind](&mCollider, &gGimmickAnchorPoint, &field_04) == 0) {
            clear = true;
        }
    } else if ((mRectypeB & 1) != 0) {
        clear = true;
    } else if (jumptable_eu_80535830[mColliderB.kind](&mColliderB, &gGimmickAnchorPoint, &mPosB) == 0) {
        clear = true;
    }
    if (clear) {
        mState = 1;
    }
}

// State 9: first frame after load; wait until the party is clear of both ends.
void CfGimmickWarp::checkReadyBoth() {
    bool clearA = false;
    bool clearB = false;
    if ((field_66 & 1) != 0) {
        clearA = true;
    } else if (jumptable_eu_80535830[mCollider.kind](&mCollider, &gGimmickAnchorPoint, &field_04) == 0) {
        clearA = true;
    }
    if ((mRectypeB & 1) != 0) {
        clearB = true;
    } else if (jumptable_eu_80535830[mColliderB.kind](&mColliderB, &gGimmickAnchorPoint, &mPosB) == 0) {
        clearB = true;
    }
    if (clearA && clearB) {
        mState = 1;
    }
}

} // namespace cf
