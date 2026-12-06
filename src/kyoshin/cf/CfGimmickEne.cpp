#include "kyoshin/cf/CfGimmickEne.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene
#include "kyoshin/cf/CfMapItemManager.hpp"   // testActorStatus
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/CfGimmickJump.hpp"      // CfGimmickWork
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnRootNw4r.hpp"
#include <nw4r/g3d/g3d_scnproc.h>
#include <revolution/GX.h>

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names).
// ---------------------------------------------------------------------------
extern "C" {
void CfGimmick_ClearManagerBinding(cf::CfGimmick* self);
void CfGimmick_LoadBdatAreaPos(cf::CfGimmick* self, float* out, void* bdat, void* holder);
void ScnData_FwdB7D9C(void* scn, u8 lod);
void ScnData_FwdB7DD4(void* scn, u8 lod);
int Scn_GetCurrentScene();
}
void* getScnHandle();
void* getScnRoot45C(CScn* self);
CScnRootNw4r* getScnRootPtr(CScn* self);
nw4r::g3d::ScnObj* getScnGroupChild(CScn* self, u32 idx);

// Motion states, indexed by mMode.
static void (cf::CfGimmickEne::*sStateFuncs[])() = {
    &cf::CfGimmickEne::waitArts,
    &cf::CfGimmickEne::waitHp,
    &cf::CfGimmickEne::waitDelay,
    &cf::CfGimmickEne::runPhases,
    &cf::CfGimmickEne::finish,
    &cf::CfGimmickEne::idle,
};


namespace cf {

CfGimmickEne::CfGimmickEne(int row) {
    // Column names rewritten in place: the group letter (a / b) and the LOD
    // index digit, and the veil colour digit (cl1..cl3).
    static char* sGroupColumns[] = {"aLOD1", "aType", "aSpd", "aCL"};
    static char* sColorColumn = "cl1";
    field_82 = 7;

    void* bdat = Bdat_GetTable_AA34();
    void* holder = CfBdat::spCurGimEneFileData;
    field_64 = row;
    CfGimmick_LoadBdatAreaPos(this, &field_04.x, bdat, &holder);

    BdatValue eneId;
    eneId.w = getBdatStringColumnValue(holder, "eneID", row);
    mEneId = eneId.h;
    BdatValue artsId;
    artsId.w = getBdatStringColumnValue(holder, "artID", row);
    mArtsId = artsId.h;
    BdatValue state;
    state.w = getBdatStringColumnValue(holder, "state", row);
    mState = state.b;

    for (int i = 0; i < 2; i++) {
        u8* lods = i == 0 ? mLod : mLodB;
        char group = 'a' + i;
        sGroupColumns[3][0] = group;
        sGroupColumns[2][0] = group;
        sGroupColumns[1][0] = group;
        sGroupColumns[0][0] = group;
        for (int j = 0; j < 4; j++) {
            char* name = sGroupColumns[0];
            name[4] = '1' + j;
            BdatValue lod;
            lod.w = getBdatStringColumnValue(holder, name, row);
            lods[j] = lod.b;
        }
        BdatValue op;
        op.w = getBdatStringColumnValue(holder, sGroupColumns[1], row);
        mLodOp[i] = op.b;
        BdatValue rate;
        rate.w = getBdatStringColumnValue(holder, sGroupColumns[2], row);
        mRateTarget[i] = rate.b;
        BdatValue phase;
        phase.w = getBdatStringColumnValue(holder, sGroupColumns[3], row);
        mLodPhase[i] = phase.b;
    }

    BdatValue effect;
    effect.w = getBdatStringColumnValue(holder, "EFF", row);
    mEffect = effect.b;
    BdatValue se;
    se.w = getBdatStringColumnValue(holder, "SE", row);
    mSe = se.h;
    BdatValue envSe;
    envSe.w = getBdatStringColumnValue(holder, "envSE", row);
    mEnvSe = envSe.h;
    BdatValue gimId;
    gimId.w = getBdatStringColumnValue(holder, (const char*)gGimmickBdatColumns[11], row);
    mGimId = gimId.h;

    for (int i = 0; i < 3; i++) {
        sColorColumn[2] = '1' + i;
        BdatValue color;
        color.w = getBdatStringColumnValue(holder, sColorColumn, row);
        mColor[i] = color.b;
    }

    BdatValue weather;
    weather.w = getBdatStringColumnValue(holder, "wet", row);
    mWeather = weather.b;
    BdatValue hour;
    hour.w = getBdatStringColumnValue(holder, "hour", row);
    mHour = hour.b;
    BdatValue delay;
    delay.w = getBdatStringColumnValue(holder, "spWF", row);
    mDelay = delay.h;
    BdatValue startFrames;
    startFrames.w = getBdatStringColumnValue(holder, "startF", row);
    mPhaseFrames[0] = startFrames.h;
    BdatValue waitFrames;
    waitFrames.w = getBdatStringColumnValue(holder, "watiF", row);
    mPhaseFrames[1] = waitFrames.h;
    BdatValue endFrames;
    endFrames.w = getBdatStringColumnValue(holder, "endF", row);
    mPhaseFrames[2] = endFrames.h;

    if (mState & 4) {
        mMode = 1;
    } else {
        mMode = 0;
    }
    mRate = 1.0f;
    mProc = 0;
    mActor = 0;
}

inline void CfGimmickEne::releaseProc() {
    if (mProc != 0) {
        nw4r::g3d::ScnGroup* group = (nw4r::g3d::ScnGroup*)getScnGroupChild(gmScene, 8);
        if (!group->Empty()) {
            group->Remove(mProc);
            mProc->Destroy();
        }
        mProc = 0;
        field_74 &= ~1;
    }
}

CfGimmickEne::~CfGimmickEne() {
    CfGimmick_ClearManagerBinding(this);
    releaseProc();
}

void CfGimmickEne::CfGimmick_Update() {
    (this->*sStateFuncs[mMode])();
}

void CfGimmickEne::CfGimmick_UpdateColliderMatrix() {}

void CfGimmickEne::bindActor(CfObjectEne* actor) {
    if (mEneId == actor->unk8C_3) {
        mActor = actor;
        mArts = 0;
        if (!(mState & 4)) {
            for (int i = 0; i < 8; i++) {
                int arts = getArtsSlotByFlatIdx(mActor->CActorParam_getArtsSet(), (s16)i);
                if (arts != 0 && arts == mArtsId) {
                    mArts = mActor->CActorParam_getArtsSet()->getArtsParamByIdx(i);
                }
            }
        }
    }
}

void CfGimmickEne::unbindActor(CfObjectEne* actor) {
    if (actor == mActor) {
        mActor = 0;
        field_74 &= ~0x40;
        if (mEnvSe != 0 && gGimmickInitFlags != 0) {
            CfSoundMan_ApplySlotStop(1, gGimmickInitFlags, 10);
            gGimmickInitFlags = 0;
        }
    }
}

void CfGimmickEne::start() {
    if (mState & 1) {
        field_74 |= 1;
        if (mProc == 0) {
            CScn* scn = gmScene;
            u32 size;
            mProc = nw4r::g3d::ScnProc::Construct((MEMAllocator*)getScnRoot45C(scn), &size, drawProc, true,
                                                   true, 0);
            mProc->SetUserData(this);
            nw4r::g3d::ScnObj* proc = mProc;
            ((nw4r::g3d::ScnGroup*)getScnGroupChild(scn, 8))->PushBack(proc);
        }
    }
    if (mEffect != 0) {
        CfGimmick_ClearManagerBinding(this);
        CfGimmickWork* work = (CfGimmickWork*)cf::CfGameManager::createBattleActor(mEffect, 0);
        field_78 = (CfGameManager*)work;
        if (work != 0) {
            work->field_B0 = this;
        }
    }
    if (mSe != 0) {
        CfSoundMan::playActorSound(1, mSe, 0, 0, 1.0f);
    }
    mPhase = 0;
    mMode = 3;
    mTimer = 0.0f;
}

void CfGimmickEne::draw(bool opa) {
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(*ml::CMat34::identity, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_LEQUAL, 0xff);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetCullMode(GX_CULL_NONE);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);

    GXColor color = {0xFF, 0xFF, 0xFF, 0xFF};
    GXSetChanMatColor(GX_COLOR0A0, color);
    color.r = mColor[0];
    color.g = mColor[1];
    color.b = mColor[2];
    color.a = mAlpha;
    GXSetChanAmbColor(GX_COLOR0A0, color);

    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 4);
    GXPosition3f32(-100.0f, 100.0f, -100.0f);
    GXPosition3f32(100.0f, 100.0f, -100.0f);
    GXPosition3f32(100.0f, -100.0f, -100.0f);
    GXPosition3f32(-100.0f, -100.0f, -100.0f);
}

void CfGimmickEne::waitArts() {
    if (mActor == 0) {
        return;
    }
    CfObjectEne* actor;
    bool waiting = true;
    if (CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
        return;
    }
    if (testFlag(0x40)) {
        actor = mActor;
        u32 id = *(u32*)reinterpret_cast<CObjectState*>(actor->CActorState::unk4)->getStateData();
        if (testActorStatus(actor, &id, 10)) {
            return;
        }
        field_74 &= ~0x40;
        if (mState & 2) {
            waiting = false;
        } else {
            return;
        }
    } else {
        actor = mActor;
        u32 id = *(u32*)reinterpret_cast<CObjectState*>(actor->CActorState::unk4)->getStateData();
        if (testActorStatus(actor, &id, 10)) {
            CArtsParam* arts = (CArtsParam*)mActor->CActorParam_getBattleStats()->unk50;
            if (arts != 0 && (arts->unk78 & 0x40000000) && mArts == arts) {
                field_74 |= 0x40;
                if (mState & 2) {
                    return;
                }
                waiting = false;
            }
        }
    }
    if (!waiting) {
        trigger();
    }
}

void CfGimmickEne::waitHp() {
    if (mActor == 0) {
        return;
    }
    field_74 &= ~0x40;
    f32 threshold = 0.01f * mArtsId * mActor->CActorParam_getDamageScale();
    if (mActor->CActorParam_getHp() > threshold) {
        return;
    }
    trigger();
}

void CfGimmickEne::waitDelay() {
    mTimer += Scn_GetFrameDelta(gmScene);
    if (mTimer >= mDelay) {
        start();
    }
}

void CfGimmickEne::runPhases() {
    bool done;
    int phase = mPhase;
    f32 duration = mPhaseFrames[phase];
    if (!duration) {
        duration = 1.0f;
    }
    mTimer += Scn_GetFrameDelta(gmScene);
    done = false;
    if (mTimer >= duration) {
        mTimer = duration;
        done = true;
    }

    if (testFlag(1)) {
        if (mPhase == 1) {
            mAlpha = 0xFF;
        } else {
            f32 alpha;
            if (mPhase == 0) {
                alpha = 255.0f * (mTimer / duration);
            } else {
                alpha = 255.0f * ((duration - mTimer) / duration);
            }
            if (alpha < 0.0f) {
                alpha = 0.0f;
            }
            if (alpha > 255.0f) {
                alpha = 255.0f;
            }
            mAlpha = alpha;
        }
    }

    u32 phaseBit = 8 << phase;
    for (int i = 0; i < 2; i++) {
        if (field_74 & (8 << i)) {
            continue;
        }
        u8 fade = mLodPhase[i];
        if (!(fade & phaseBit)) {
            continue;
        }
        u8* lods = i == 0 ? mLod : mLodB;
        if (!(field_74 & 0x20)) {
            bool settle = true;
            if ((fade & 1) && mTimer < duration) {
                settle = false;
                if (!(field_74 & (2 << i)) && (fade & 2)) {
                    for (int j = 0; j < 4; j++) {
                        if (lods[j] != 0) {
                            CTaskLOD::setLODEnable(lods[j], 1);
                            ScnData_FwdB7D9C(getScnHandle(), lods[j]);
                        }
                    }
                }
                f32 t = mTimer / duration;
                if (fade & 4) {
                    t = 1.0f - t;
                }
                for (int j = 0; j < 4; j++) {
                    if (lods[j] != 0) {
                        CTaskLOD::refreshLOD(lods[j], t);
                        ScnData_FwdB7D9C(getScnHandle(), lods[j]);
                    }
                }
            }
            if (settle) {
                if (fade & 2) {
                    for (int j = 0; j < 4; j++) {
                        if (lods[j] != 0) {
                            CTaskLOD::setLODEnable(lods[j], 1);
                            CTaskLOD::refreshLOD(lods[j], 1.0f);
                            ScnData_FwdB7D9C(getScnHandle(), lods[j]);
                        }
                    }
                } else if (fade & 4) {
                    for (int j = 0; j < 4; j++) {
                        if (lods[j] != 0) {
                            CTaskLOD::setLODEnable(lods[j], 0);
                            CTaskLOD::refreshLOD(lods[j], 1.0f);
                            ScnData_FwdB7DD4(getScnHandle(), lods[j]);
                        }
                    }
                }
                field_74 |= 0x20;
            }
        }

        if (mRateTarget[i] != 0) {
            if (!(field_74 & (2 << i))) {
                mRate = gGimmickMoveRateScale;
            }
            f32 t = mTimer / duration;
            gGimmickMoveRateScale = t * (0.1f * mRateTarget[i]) + mRate * (1.0f - t);
        }

        u32 started = 2 << i;
        if (!(field_74 & started) && mLodOp[i] != 0) {
            u8 op = mLodOp[i];
            for (int j = 0; j < 4; j++) {
                u8 lod = lods[j];
                if (op & 4) {
                    if (op & 2) {
                        CTaskLOD::removeLODEntry(lod, 0.0f);
                    } else {
                        CTaskLOD::clearLODEntry(lod);
                    }
                    CTaskLOD::attachLODObject(lod, 0);
                } else if (op & 1) {
                    CTaskLOD::detachLODObject(lod, 0);
                    CTaskLOD::attachLODObject(lod, 1);
                } else if (op & 2) {
                    CTaskLOD::detachLODObject(lod, 1);
                    CTaskLOD::attachLODObject(lod, 1);
                }
                if (op & 8) {
                    CTaskLOD::addLODEntry(lod, 0);
                } else {
                    CTaskLOD::addLODEntry(lod, 1);
                }
            }
        }
        field_74 |= started;
    }

    if (done) {
        phase++;
        if (phase >= 3) {
            mMode = 4;
            phase = 0;
        } else {
            if (testFlag(2)) {
                field_74 |= 8;
            }
            if (testFlag(4)) {
                field_74 |= 0x10;
            }
        }
        field_74 &= ~0x20;
        if (phase == 2) {
            if (mWeather != 0) {
                setGlobalFlag80AndValue(1, mWeather - 1);
            }
            if (mEnvSe != 0) {
                if (gGimmickInitFlags != 0) {
                    CfSoundMan_ApplySlotStop(1, gGimmickInitFlags, 10);
                }
                gGimmickInitFlags = CfSoundMan::playActorSound(1, mEnvSe, 0, 0, 1.0f);
            }
        }
        mPhase = phase;
        mTimer = 0.0f;
        mRate = 1.0f;
    }
}

void CfGimmickEne::finish() {
    releaseProc();
    u16 gimId = mGimId;
    if (gimId != 0) {
        GimDispatch18ByRow(getUnk80664658(), gimId);
    }
    if (mState & 4) {
        mMode = 5;
    } else {
        mMode = 0;
    }
    field_74 &= ~0x1E;
}

void CfGimmickEne::idle() {}

void CfGimmickEne::drawProc(nw4r::g3d::ScnProc* proc, bool opa) {
    if (getScnRootPtr((CScn*)Scn_GetCurrentScene())->mInBloomPass == 0 && !opa) {
        ((CfGimmickEne*)proc->GetUserData())->draw(opa);
    }
}

} // namespace cf
