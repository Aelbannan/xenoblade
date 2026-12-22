#include "kyoshin/cf/CfHikariItemManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "monolib/lib/CLibStaticData.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/util/MemManager.hpp"
#include "nw4r/g3d/g3d_state.h"
#include "nw4r/g3d/res/g3d_resfile.h"
#include "nw4r/math/math_types.h"
#include "revolution/GX.h"
#include "revolution/MTX.h"

class CView;
extern CView* gmCurrentView;

// nw4r assert strings (file + message) for the ResFile alignment check.
extern char sNw4rAssertAlign32Msg[];
extern char sG3dResfileAcFileName[];

static cf::CfHikariItemManager* spCfHikariItemManagerInstance;

cf::CfHikariItemManager* ClearMenu_GetGlobal10() {
    return spCfHikariItemManagerInstance;
}

cf::CfHikariItemManager::CfHikariItemManager() {
    mFlags = 0;
    mRecordCount = 0;
    gmScene->addRenderCB(this, 1, 0);

    StaticDataHandle handle;
    if (CLibStaticData::getStaticFileData("HIKARI", &handle, 0)) {
        nw4r::g3d::ResFile resFile(handle.data);
        if ((u32)handle.data & 0x1F) {
            nw4r::db::Panic(sG3dResfileAcFileName, 0x3c, sNw4rAssertAlign32Msg);
        }
        resFile.Init();
        // off is the byte offset into the +0x1114 tex-object region.  The two
        // GX calls deliberately index differently (i*0x20 vs off) so MWCC does
        // NOT CSE the texobj address across GXInitTexObj - retail recomputes
        // it (add;addi) per call.
        int off;
        int i;
        for (i = 0, off = 0; i < 4; i++, off += 0x20) {
            // Declaration order drives the stack slots (4-byte locals top-down):
            // img 0x20, minLod 0x1c, maxLod 0x18, fmt 0x14, tex 0x10,
            // w 0xc, h 0xa, mipmap 0x8 - retail's exact layout.
            void* img;
            f32 minLod, maxLod;
            GXTexFmt fmt;
            u16 w, h;
            u8 mipmap;
            nw4r::g3d::ResTex tex = resFile.GetResTex(i);
            tex.GetTexObjParam(&img, &w, &h, &fmt, &minLod, &maxLod, &mipmap);
            GXInitTexObj(&mTexObjs[i], img, w, h, fmt,
                         GX_CLAMP, GX_CLAMP, mipmap);
            // Non-const sdata2 float: the load must sit after GXInitTexObj
            // (a call could modify it), so MWCC schedules it at first use and
            // fmr's the other two LOD args - exactly the retail lfs/fmr run.
            GXInitTexObjLOD(&mTexObjs[i], GX_LINEAR,
                            GX_LINEAR, 0.0f, 0.0f,
                            0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        }
    }

    memset(records, 0, sizeof(records));
    spCfHikariItemManagerInstance = this;
    memset(mParticles, 0, sizeof(mParticles));
    memset(mActiveSlotBits, 0, sizeof(mActiveSlotBits));
    mParticleHead = 0;
    mParticleTail = 0;
}

cf::CfHikariItemManager::~CfHikariItemManager() {
    hikariResetManagerRecords(this);
    gmScene->removeRenderCB(this);
}

// Add a record at src; NULL when the table is full.
extern "C" CfHikariItemRecord* hikariAddRecord(cf::CfHikariItemManager* manager, const ml::CVec3* src,
                                               u16 value) {
    if (manager->mRecordCount < 0x40) {
        CfHikariItemRecord* record = new (CfRes_getAllocHandle()) CfHikariItemRecord(value);
        record->mPos = *src;
        manager->records[manager->mRecordCount++] = record;
        return record;
    }
    return NULL;
}

// Delete one record and close the gap it leaves.
void hikariRemoveRecordTarget(cf::CfHikariItemManager* manager, CfHikariItemRecord* target) {
    if (manager->mRecordCount == 0) {
        return;
    }
    if (target == NULL) {
        return;
    }

    int i;
    for (i = 0; i < manager->mRecordCount; i++) {
        if (manager->records[i] == target) {
            if (target != NULL) {
                delete target;
            }
            manager->records[i] = NULL;
            break;
        }
    }

    manager->mRecordCount--;
    for (; i < manager->mRecordCount; i++) {
        manager->records[i] = manager->records[i + 1];
    }
    manager->records[manager->mRecordCount] = NULL;
}

void hikariSetFlagBit1(cf::CfHikariItemManager* manager) {
    manager->mFlags |= 0x2;
}

void hikariResetManagerRecords(cf::CfHikariItemManager* manager) {
    for (int i = 0; i < 0x40; i++) {
        if (manager->records[i] != NULL) {
            if (manager->records[i] != NULL) {
                delete manager->records[i];
                manager->records[i] = NULL;
            }
            manager->records[i] = NULL;
        }
    }

    memset(manager->mActiveSlotBits, 0, sizeof(manager->mActiveSlotBits));
    manager->mRecordCount = 0;
    manager->mParticleHead = 0;
    manager->mParticleTail = 0;
    manager->mFlags = 0;
}

void cf::CfHikariItemManager::SetEnableBit0(u32 enable) {
    if (enable != 0) {
        mFlags &= ~0x1;
    } else {
        mFlags |= 0x1;
    }
}

// Advance the glints when a new frame was requested, then draw them in four
// passes, one texture each.
void cf::CfHikariItemManager::cbRenderBefore(CScn* scene) {
    if (cf::CfGameManager::getPlayer(0) == NULL) {
        return;
    }
    bool eventActive = gmGameFlags & 0x02000400;
    if (eventActive) {
        return;
    }
    if (mFlags & 0x1) {
        return;
    }

    CView* view = gmCurrentView;
    CScnItemCamera* camera = gmScene->findViewCamera(view);
    GXSetProjection(camera->mProjMtx2, GX_PERSPECTIVE);
    GXSetCurrentMtx(0);

    ml::CMat34 viewMtx = camera->mTransform.mLocalMat;
    PSMTXInverse(viewMtx.mtx, viewMtx.mtx);
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(viewMtx.mtx, 0);

    // The camera's right and up axes span the quads.
    ml::CMat34 rotMtx = camera->mTransform.mLocalMat;
    rotMtx.m[0][3] = 0.0f;
    rotMtx.m[1][3] = 0.0f;
    rotMtx.m[2][3] = 0.0f;

    // Four quad corners, then the up offset they share.
    ml::CVec3 corners[5];
    ml::CVec3 right(1.0f, 0.0f, 0.0f);
    ml::CVec3 up(0.0f, 1.0f, 0.0f);
    PSMTXMultVec(rotMtx.mtx, right, right);
    PSMTXMultVec(rotMtx.mtx, up, up);
    right.normalizeSub();
    up.normalizeSub();

    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetZCompLoc(GX_FALSE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_LEQUAL, 0xff);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_NONE, GX_AF_NONE);
    GXSetCullMode(GX_CULL_NONE);
    GXSetNumTevStages(1);
    GXSetNumIndStages(0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    const GXColor white = {0xFF, 0xFF, 0xFF, 0xFF};
    GXSetChanMatColor(GX_COLOR0A0, white);
    GXSetChanAmbColor(GX_COLOR0A0, white);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_U8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXLoadTexObj(&mTexObjs[0], GX_TEXMAP0);
    GXLoadTexObj(&mTexObjs[1], GX_TEXMAP1);
    GXLoadTexObj(&mTexObjs[2], GX_TEXMAP2);
    GXLoadTexObj(&mTexObjs[3], GX_TEXMAP3);
    nw4r::g3d::G3DState::LoadFog(gmScene->mFogMan->mActiveFog);

    f32 delta = gmScene->getFrameDelta();
    if (cf::CfGameManager::isSceneLoading()) {
        delta = 0.0f;
    }
    if (mFlags & 0x2) {
        mFlags &= ~0x2;
    } else {
        delta = 0.0f;
    }
    hikariResetQuadCountsAndPublishAnchor(&camera->mTransform.mPrevPos);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);

    if (delta == 0.0f) {
        for (int i = 0; i < mRecordCount; i++) {
            hikariUpdateRecord(records[i]);
        }
        int slot = mParticleTail;
        for (int i = 0; i < 0x80; i++) {
            if (mParticleHead == slot) {
                break;
            }
            if (mActiveSlotBits[slot >> 5] & (1 << (slot & 0x1F))) {
                hikariUpdateFadeRecord(&mParticles[slot]);
            }
            slot++;
            if (slot >= 0x80) {
                slot = 0;
            }
        }
    } else {
        for (int i = 0; i < mRecordCount; i++) {
            if (hikariTickRecord(records[i], delta)) {
                if (records[i] != NULL) {
                    delete records[i];
                    records[i] = NULL;
                }
                mRecordCount--;
                for (int j = i; j < mRecordCount; j++) {
                    records[j] = records[j + 1];
                }
                records[mRecordCount] = NULL;
                i--;
            }
        }
        int slot = mParticleTail;
        for (int i = 0; i < 0x80; i++) {
            if (mParticleHead == slot) {
                break;
            }
            if (mActiveSlotBits[slot >> 5] & (1 << (slot & 0x1F))) {
                if (hikariUpdateSlotRecord(&mParticles[slot], delta)) {
                    mActiveSlotBits[slot >> 5] &= ~(1 << (slot & 0x1F));
                    mParticleTail++;
                    if (mParticleTail >= 0x80) {
                        mParticleTail = 0;
                    }
                }
            }
            slot++;
            if (slot >= 0x80) {
                slot = 0;
            }
        }
    }

    if (sHikariQuadCount0 != 0) {
        hikariScale(corners[0], right, 0.4f);
        hikariScale(corners[3], right, -0.4f);
        hikariScale(corners[4], up, 0.5f);
        hikariScale(corners[1], up, -0.5f);
        hikariAdd(corners[2], corners[1], corners[3]);
        hikariAdd(corners[1], corners[1], corners[0]);
        hikariAdd(corners[0], corners[0], corners[4]);
        hikariAdd(corners[3], corners[3], corners[4]);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP1, GX_COLOR0A0);
        GXBegin(GX_QUADS, GX_VTXFMT0, sHikariQuadCount0 * 4);
        for (int i = 0; i < mRecordCount; i++) {
            hikariEmitQuad0(records[i], corners);
        }
    }
    if (sHikariQuadCount1 != 0) {
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP3, GX_COLOR0A0);
        hikariScale(corners[0], right, 0.125f);
        hikariScale(corners[3], right, -0.125f);
        hikariScale(corners[4], up, 0.125f);
        hikariScale(corners[1], up, -0.125f);
        hikariAdd(corners[2], corners[1], corners[3]);
        hikariAdd(corners[1], corners[1], corners[0]);
        hikariAdd(corners[0], corners[0], corners[4]);
        hikariAdd(corners[3], corners[3], corners[4]);
        GXBegin(GX_QUADS, GX_VTXFMT0, sHikariQuadCount1 * 4);
        for (int i = 0; i < mRecordCount; i++) {
            hikariEmitQuad1(records[i], corners);
        }
    }

    nw4r::g3d::G3DState::LoadFog(0x40);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
    if (sHikariSparkleCount != 0) {
        hikariScale(corners[0], right, 0.5f);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXBegin(GX_QUADS, GX_VTXFMT0, sHikariSparkleCount * 4);
        for (int i = 0; i < mRecordCount; i++) {
            hikariEmitSparkle(records[i], corners);
        }
    }
    if (sHikariGradQuadCount != 0) {
        hikariScale(corners[0], right, 0.5f);
        hikariScale(corners[3], right, -0.5f);
        hikariScale(corners[4], up, 0.5f);
        hikariScale(corners[1], up, -0.5f);
        hikariAdd(corners[2], corners[1], corners[3]);
        hikariAdd(corners[1], corners[1], corners[0]);
        hikariAdd(corners[0], corners[0], corners[4]);
        hikariAdd(corners[3], corners[3], corners[4]);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP2, GX_COLOR0A0);
        GXBegin(GX_QUADS, GX_VTXFMT0, sHikariGradQuadCount * 4);
        int slot = mParticleTail;
        for (int i = 0; i < 0x80; i++) {
            if (mParticleHead == slot) {
                break;
            }
            if (mActiveSlotBits[slot >> 5] & (1 << (slot & 0x1F))) {
                hikariEmitGradQuad(&mParticles[slot], corners);
            }
            slot++;
            if (slot >= 0x80) {
                slot = 0;
            }
        }
    }
}

// Launch a particle from around pos.
void hikariSpawnSlot(cf::CfHikariItemManager* manager, const ml::CVec3* pos, f32 spread, f32 rise, s16 type) {
    int slot = manager->mParticleHead;
    if (manager->mActiveSlotBits[slot >> 5] & (1 << (slot & 0x1F))) {
        return;
    }
    manager->mActiveSlotBits[slot >> 5] |= 1 << (slot & 0x1F);

    ml::CVec3 start = *pos;
    ml::CVec3 offset;
    offset.x = 0.01f * ml::math::mtRand(-100, 100);
    offset.y = 0.01f * ml::math::mtRand(-100, 100);
    offset.z = 0.01f * ml::math::mtRand(-100, 100);
    nw4r::math::VEC3Scale(offset, offset, spread);
    nw4r::math::VEC3Add(start, start, offset);

    hikariInitRandomEntry(&manager->mParticles[manager->mParticleHead], &start, rise, type);
    manager->mParticleHead++;
    if (manager->mParticleHead >= 0x80) {
        manager->mParticleHead = 0;
    }
}
