// Round ("maru") ground shadows under the scene models.

#include "nw4r_g3d.mch"
#include <types.h>
#include "monolib/scn/CScn.hpp"
#include "monolib/lib/CLibStaticData.hpp"
#include "monolib/scn/ScnColi.hpp"
#include "libs/monolib/src/scn/CScnMaruShadowNw4r.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "monolib/math/CAttrTransform.hpp"
#include <nw4r/g3d/res/g3d_resuser.h>
#include <nw4r/g3d/res/g3d_resdict.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resnode.h>
#include <nw4r/g3d/res/g3d_restex.h>

#include <cmath>
#include <nw4r/math/math_arithmetic.h>
#include <nw4r/math/math_triangular.h>


// Set by drawQuad for its MaruShadowStreamVerts callback (name-guess):
// where the shadow is centred, and one over its width (texture units per world unit).
static ml::CVec3 sMaruShadowCenter;
static f32 sMaruShadowTexScale;

static const char* sMaruShadowTexName = "shadowTex_I4"; // in the "SHA" archive
// User data keys of the model's nodes: size and kind of the shadow.
static const char* sShadowSizeKey = "SHIF";
static const char* sShadowTypeKey = "SHTY";
static f32 sMaruShadowLift = 0.032f;

// Size of the shadow under each of sMaruShadowJointNames.
static const f32 MaruShadow_scaleTable[] = { 1.0f, 0.7f, 0.7f, 0.5f, 0.5f, 0.7f, 0.7f };

CScnMaruShadowNw4r::CScnMaruShadowNw4r() : mFlags(0) {
    mRadiusScale = 0.9f;
    mFade = 1.0f;
    mFadeStep = 0.0f;
    mHeightFade = 1.0f;
    mMinNormalY = 0.0f;
    mJointMode = 0;
    mEntryCount = 0;
    mPlanePos = nullptr;
    mPlaneNormal = nullptr;
    mColorB = 0;
    mColorG = 0;
    mColorR = 0;
    mColorA = 0x80;
    mFlags.set(FLAG_ENABLE);
}

CScnMaruShadowNw4r::~CScnMaruShadowNw4r() {}

// Returns 1 when the shadow can be drawn.
int MaruShadowSetupTexturePipe(CScn* scene) {
    u8 lodBias;
    u16 texH;
    u16 texW;
    StaticDataHandle handle;
    GXTexObj texObj;
    ml::CMat44 projMtx;

    if (CLibStaticData::getStaticFileData("SHA", &handle, nullptr)) {
        nw4r::g3d::ResFile resFile(handle.data);
        GXTexFmt texFmt;
        float maxLod;
        float minLod;
        void* imgPtr;
        resFile.Init();
        nw4r::g3d::ResTex resTex = resFile.GetResTex(sMaruShadowTexName);
        resTex.GetTexObjParam(&imgPtr, &texW, &texH, &texFmt, &minLod, &maxLod, &lodBias);

        GXInitTexObj(&texObj, imgPtr, texW, texH, texFmt, GX_CLAMP, GX_CLAMP, lodBias);
        GXInitTexObjLOD(&texObj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, (u8)0, (u8)0, GX_ANISO_1);

        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_U8, 0);
        GXSetCullMode(GX_CULL_NONE);
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_LEQUAL, 255);
        GXSetAlphaUpdate(GX_FALSE);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
        GXSetChanCtrl(GX_COLOR0A0, (u8)0, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetNumTevStages(1);
        GXSetNumIndStages(0);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_RASA, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        GXLoadTexObj(&texObj, GX_TEXMAP0);

        scene->copyProjMtx(projMtx, -1);
        GXSetProjection(projMtx.mtx, GX_PERSPECTIVE);
        GXSetCurrentMtx(GX_PNMTX0);
        return 1;
    }
    return 0;
}

// Fills the draw colour for this frame and hands it to the GX colour channel.
// Returns false when the shadow is not visible at all: past the outer fade
// distance, or faded to nothing.
bool CScnMaruShadowNw4r::setupColor(CScnItemModelNw4r* model) {
    GXColor color;
    color.r = mColorR;
    color.g = mColorG;
    color.b = mColorB;
    color.a = mColorA * (mFade * mHeightFade);

    if (mFlags.test(FLAG_DIST_FADE)) {
        f32 dist = ::sqrt(ml::CVec3::distSq(model->getTransform()->mPrevPos,
                                            model->mParent->getCameraMtx(-1)->getTranslation()));
        if (dist >= mFadeStart) {
            if (dist > mFadeEnd) {
                return false;
            }
            color.a = color.a * (1.0f - (dist - mFadeStart) / (mFadeEnd - mFadeStart));
        }
    }
    if (color.a == 0) {
        return false;
    }
    GXSetChanAmbColor(GX_COLOR0A0, color);
    GXSetChanMatColor(GX_COLOR0A0, color);
    return true;
}

// Joints that get a shadow of their own.
static const char* sMaruShadowJointNames[] = {
    "move", "JUam_L", "JUam_R", "JLlg_L", "JLlg_R", "JLft_L", "JLft_R",
};

// Draws the shadow under a joint, if the model has it.
inline void CScnMaruShadowNw4r::drawJoint(CScnItemModelNw4r* model, const char* name, f32 radius, f32 depth) {
    nw4r::g3d::ResNode node = model->getResMdl().GetResNode(name);
    if (node.IsValid()) {
        drawQuad(model, node.GetMtxID(), radius, depth);
    }
}

void CScnMaruShadowNw4r::draw(CScnItemModelNw4r* model) {
    if (!mFlags.test(FLAG_ENABLE)) {
        return;
    }
    if (mFlags.test(FLAG_NO_DRAW)) {
        return;
    }
    if (!getScnHandle()->hasTriTree()) {
        return;
    }
    if (model == nullptr) {
        return;
    }
    bool drawn = model->isShown() && !model->mFlags.test(SCN_MODEL_CULLED);
    if (!drawn) {
        return;
    }

    f32 depth = 2.0f * model->mBound.mRadius;
    ml::CVec3 pos(model->mBound.mCenter.x, model->mBound.mCenter.y + 0.1f, model->mBound.mCenter.z);
    if (mFlags.test(FLAG_SCALE_TABLE)) {
        depth = 1.0f + model->mBound.mRadius;
    } else if (!model->mFlags.test(SCN_MODEL_ATTACHED) && !model->mFlags.test(SCN_MODEL_COUPLED)) {
        depth = 5.0f;
        if (model->mMoveNodeMtx != nullptr) {
            model->mMoveNodeMtx->getTranslation(pos);
        }
        pos.y += 0.1f;
    }

    f32 groundY;
    if (mFlags.test(FLAG_GROUND_SET)) {
        mFlags.reset(FLAG_GROUND_SET);
        groundY = mGroundY;
    } else {
        if (!ScnColi_QueryVertical(&pos, -depth, 0.0f, SCN_COLI_SKIP_PC | SCN_COLI_WATER, 0, 0)) {
            return;
        }
        groundY = ScnColi_GetHitPos(0)->y;
    }

    // The shadow fades with the height above the ground.
    f32 fade = 1.0f;
    mHeightFade = fade;
    f32 height = model->mBound.mCenter.y - groundY;
    if (height > 0.7f * depth) {
        mHeightFade = fade - (height - 0.7f * depth) / (0.3f * depth);
        if (mHeightFade < 0.0f) {
            mHeightFade = 0.0f;
        }
        if (mHeightFade > 1.0f) {
            mHeightFade = 1.0f;
        }
    }

    // Fade in or out by setFadeIn's step.
    if (mFadeStep > 0.0f) {
        mFade += mFadeStep;
        if (mFade >= 1.0) {
            mFade = 1.0f;
            mFadeStep = 0.0f;
        }
    } else if (mFadeStep < 0.0f) {
        mFade += mFadeStep;
        if (mFade <= 0.0) {
            mFade = 0.0f;
            mFadeStep = 0.0f;
        }
    }

    if (!setupColor(model)) {
        return;
    }

    f32 scale = model->mScale.x;
    f32 radius = mRadiusScale * scale;
    if (mFlags.test(FLAG_SCALE_TABLE)) {
        // One quad per entry of the model's own table.
        int count = mEntryCount;
        for (int i = 0; i < count; i++) {
            drawQuad(model, mEntries[i].mMtxId, 0.01f * (radius * mEntries[i].mPercent), depth);
        }
    } else if (mJointMode == 2) {
        // The feet only.
        drawJoint(model, sMaruShadowJointNames[5], radius, depth);
        drawJoint(model, sMaruShadowJointNames[6], radius, depth);
    } else if (mJointMode == 1 && mFlags.test(FLAG_FIXED_PLANE)) {
        drawFixedQuad(model, radius * MaruShadow_scaleTable[0]);
    } else {
        int count = mJointMode == 1 ? 1 : 7;
        for (int i = 0; i < count; i++) {
            drawJoint(model, sMaruShadowJointNames[i], radius * MaruShadow_scaleTable[i], depth);
        }
    }
}

void CScnMaruShadowNw4r::setGroundPos(const ml::CVec3* pos) {
    mFlags.set(FLAG_GROUND_SET);
    mGroundY = pos->y;
}

// Collision callback: draws one ground polygon under the shadow, lifted along its normal. The
// texture is projected straight down.
void MaruShadowStreamVerts(const ml::CVec3* verts, const ml::CVec3* normal, int count) {
    ml::CVec3 offset = *normal * 0.005f;

    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, count);
    for (int i = 0; i < count; i++) {
        const ml::CVec3& vert = verts[i];
        GXPosition3f32(offset.x + vert.x, sMaruShadowLift + vert.y, offset.z + vert.z);
        f32 s = sMaruShadowTexScale * (vert.x - sMaruShadowCenter.x) + 0.5f;
        f32 t = sMaruShadowTexScale * (vert.z - sMaruShadowCenter.z) + 0.5f;
        GXTexCoord2f32(s, t);
    }
}

// Draws the shadow under one bone of the model: projected onto the ground polygons, or as one
// quad on the ground plane below the bone.
void CScnMaruShadowNw4r::drawQuad(CScnItemModelNw4r* model, u32 mtxId, f32 radius, f32 depth) {
    f32 lift = sMaruShadowLift;
    const ml::CMat34* nodeMtx = (const ml::CMat34*)&model->mScnMdl->GetWldMtxArray()[mtxId];

    if (mFlags.test(FLAG_PROJECT)) {
        ml::CVec3 center(nodeMtx->getTranslation().x, nodeMtx->getTranslation().y - 0.5f * depth,
                         nodeMtx->getTranslation().z);
        sMaruShadowCenter = center;
        sMaruShadowTexScale = 1.0f / (2.0f * radius);

        ml::CMat34 box;
        box.setTranslation(center);

        GXLoadPosMtxImm(model->mParent->getCameraMtxInv(-1)->mtx, GX_PNMTX0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        ScnColi_QueryBox(MaruShadowStreamVerts, box, SCN_COLI_SKIP_PC | SCN_COLI_WATER, 0, 0.5f * depth, radius, radius);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_U8, 0);
    } else {
        ml::CVec3 start(nodeMtx->getTranslation().x, nodeMtx->getTranslation().y + 0.1f,
                        nodeMtx->getTranslation().z);
        ml::CVec3 normal;
        ml::CVec3 hit;
        if (mFlags.test(FLAG_GROUND_FIXED)) {
            mFlags.reset(FLAG_GROUND_FIXED);
            hit.set(start.x, mGroundY, start.z);
            normal = ml::CVec3::unitY;
        } else {
            if (!ScnColi_QueryVertical(&start, -depth, 0.0f, SCN_COLI_SKIP_PC | SCN_COLI_WATER, 0, 0)) {
                return;
            }
            ScnColi_CopyHitNormal(&normal, 0);
            if (mFlags.test(FLAG_SLOPE_LIMIT) && normal.y < mMinNormalY) {
                return;
            }
            ScnColi_CopyHitPos(&hit, 0);
        }

        ml::CVec3 angle;
        angle.x = ml::math::atan2Rad(normal.y, normal.getLengthXZ());
        angle.y = normal.getYaw();
        angle.z = 0.0f;
        angle.x = -angle.x;
        ml::CMat34 mtx;
        mtx.setRotZXY(angle);
        normal *= lift;
        mtx.replaceTranslation(hit + normal);
        ml::CMat34 viewMtx = *model->mParent->getCameraMtxInv(-1) * mtx;
        GXLoadPosMtxImm(viewMtx.mtx, GX_PNMTX0);

        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(-radius, radius, 0.0f);
        GXTexCoord2u8(0, 0);
        GXPosition3f32(radius, radius, 0.0f);
        GXTexCoord2u8(1, 0);
        GXPosition3f32(radius, -radius, 0.0f);
        GXTexCoord2u8(1, 1);
        GXPosition3f32(-radius, -radius, 0.0f);
        GXTexCoord2u8(0, 1);
    }
}

// Draws one quad on the plane the owner has set (position and normal).
void CScnMaruShadowNw4r::drawFixedQuad(CScnItemModelNw4r* model, f32 radius) {
    f32 lift = sMaruShadowLift;
    const ml::CVec3* normal = mPlaneNormal;

    ml::CVec3 angle;
    angle.x = ml::math::atan2Rad(normal->y, normal->getLengthXZ());
    angle.y = normal->getYaw();
    angle.z = 0.0f;
    angle.x = -angle.x;
    ml::CMat34 mtx;
    mtx.setRotZXY(angle);
    mtx.replaceTranslation(ml::CVec3(mPlanePos->x, mPlanePos->y + lift, mPlanePos->z));
    ml::CMat34 viewMtx = *model->mParent->getCameraMtxInv(-1) * mtx;
    GXLoadPosMtxImm(viewMtx.mtx, GX_PNMTX0);

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(-radius, radius, 0.0f);
    GXTexCoord2u8(0, 0);
    GXPosition3f32(radius, radius, 0.0f);
    GXTexCoord2u8(1, 0);
    GXPosition3f32(radius, -radius, 0.0f);
    GXTexCoord2u8(1, 1);
    GXPosition3f32(-radius, -radius, 0.0f);
    GXTexCoord2u8(0, 1);
}

void CScnMaruShadowNw4r::setFadeIn(int enable) {
    if (enable != 0) {
        mFadeStep = 0.1f;
        return;
    }
    mFadeStep = -0.1f;
}

// Up to 8 nodes.
void CScnMaruShadowNw4r::buildScaleTable(u32* type, CScnItemModelNw4r* model) {
    int count = 0;
    *type = 0;
    int numNodes = nw4r::g3d::ResMdl(model->mResMdl).GetResNodeNumEntries();

    for (int i = 0; i < numNodes; i++) {
        nw4r::g3d::ResNode node = nw4r::g3d::ResMdl(model->mResMdl).GetResNode((u32)i);
        nw4r::g3d::ResUserData userData = node.GetResUserData();
        if (!userData.IsValid()) {
            continue;
        }

        nw4r::g3d::ResUserDataItem scale = userData.GetResUserDataItem(sShadowSizeKey);
        if (scale.IsValid()) {
            mEntries[count].mMtxId = node.GetMtxID();
            mEntries[count].mPercent = 100.0f * scale.GetValueF32Array()[0];
            if (++count >= 8) {
                break;
            }
        }

        nw4r::g3d::ResUserDataItem flags = userData.GetResUserDataItem(sShadowTypeKey);
        if (flags.IsValid()) {
            u32 v = flags.GetValueS32Array()[0];
            if ((v & SCN_NODE_NO_SHADOW) != 0) {
                mFlags.set(FLAG_NO_DRAW);
            }
            *type |= (v & ~3u);
        }
    }
    if (count != 0) {
        mEntryCount = (u8)count;
        mFlags.set(FLAG_SCALE_TABLE);
    }
}

void setMaruShadowLift(f32 lift) {
    sMaruShadowLift = lift;
}

f32 getMaruShadowLift() {
    return sMaruShadowLift;
}

void CScnMaruShadowNw4r::setSlopeLimit(u32 enable, float v) {
    mFlags.set(FLAG_SLOPE_LIMIT, enable);
    mMinNormalY = v;
}

void CScnMaruShadowNw4r::setLevelGround(u32 enable) {
    mFlags.set(FLAG_GROUND_FIXED, enable);
}
