// Round ("maru") ground shadows under the scene models.

#include "nw4r_g3d.mch"
#include <harness_catalog.h>
#include "monolib/scn/CScn.hpp"
#include "monolib/lib/CLibStaticData.hpp"
#include "monolib/scn/code_804BD8E8.hpp"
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

void MaruShadowDrawQuad(CScnMaruShadowNw4r* shadow, CScnItemModelNw4r* model, u32 nodeId, f32 radius, f32 depth);

// Set by MaruShadowDrawQuad for its MaruShadowStreamVerts callback (name-guess):
// where the shadow is centred, and one over its width (texture units per world unit).
static ml::CVec3 sMaruShadowCenter;
static f32 sMaruShadowDepthScale;

static const char* sMaruShadowTexName = "shadowTex_I4"; // in the "SHA" archive
// User data keys of the model's nodes: shadow size and flags.
static const char* sShadowUserDataKeyA = "SHIF";
static const char* sShadowUserDataKeyB = "SHTY";
// Height of the shadow over the ground.
static f32 sMaruShadowGlobalFloat = 0.032f;

// Size of the shadow under each of sMaruShadowJointNames.
static const f32 MaruShadow_scaleTable[] = { 1.0f, 0.7f, 0.7f, 0.5f, 0.5f, 0.7f, 0.7f };

// us-80491238
CScnMaruShadowNw4r::CScnMaruShadowNw4r() : mFlags(0) {
    mRadiusScale = 0.9f;
    field_0x18 = 1.0f;
    field_0x1c = 0.0f;
    field_0x20 = 1.0f;
    field_0x24 = 0.0f;
    mMono = 0;
    field_0x2b = 0;
    mPlanePos = NULL;
    mPlaneNormal = NULL;
    mColorB = 0;
    mColorG = 0;
    mColorR = 0;
    mColorA = 0x80;
    mFlags.set(FLAG_ENABLE);
}

// us-80491298: ~CScnMaruShadowNw4r (0x40 bytes; non-virtual, no vtable slot)
CScnMaruShadowNw4r::~CScnMaruShadowNw4r() {}

// us-804912d8: MaruShadowSetupTexturePipe (0x29C bytes)
// Shadow-texture GX pipeline setup: loads the shadow texture from static data,
// builds a GXTexObj, configures the fixed-function pipeline (1 TEV stage,
// alpha blend, texcoord gen), and returns 1 when the path is ready.
int MaruShadowSetupTexturePipe(CScn* scene) {
    // NOTE: MWCC allocates stack homes per size-class in REVERSE declaration
    // order; this order reproduces the retail frame layout
    // (bias@8, w@10, h@12, resTex@16, img@20, minLod@24, maxLod@28,
    //  fmt@32, resFile@36, handle@40, texObj@48, projMtx@80).
    u8 lodBias;
    u16 texH;
    u16 texW;
    StaticDataHandle handle;
    // The g3d wrappers are one-pointer handles, constructed in the guard.
    // Aggregate homes follow the retail frame layout.
    GXTexObj texObj;
    ml::CMat44 projMtx;

    if (CLibStaticData::getStaticFileData("SHA", &handle, NULL) != 0) {
        nw4r::g3d::ResFile resFile(handle.data);
        GXTexFmt texFmt;
        float maxLod;
        float minLod;
        void* imgPtr;
        resFile.Init();
        nw4r::g3d::ResTex resTex = resFile.GetResTex(sMaruShadowTexName);
        resTex.GetTexObjParam(
            &imgPtr, &texW, &texH, &texFmt, &minLod, &maxLod, &lodBias);

        GXInitTexObj(&texObj, imgPtr, texW, texH, texFmt,
                     (GXTexWrapMode)0, (GXTexWrapMode)0, lodBias);
        GXInitTexObjLOD(&texObj, (GXTexFilter)1, (GXTexFilter)1, 0.0f,
                        0.0f, 0.0f, (u8)0, (u8)0,
                        (GXAnisotropy)0);

        GXClearVtxDesc();
        GXSetVtxDesc((GXAttr)9, (GXAttrType)1);
        GXSetVtxDesc((GXAttr)13, (GXAttrType)1);
        GXSetVtxAttrFmt((GXVtxFmt)0, (GXAttr)9, (GXCompCnt)1, (GXCompType)4, 0);
        GXSetVtxAttrFmt((GXVtxFmt)0, (GXAttr)13, (GXCompCnt)1, (GXCompType)0, 0);
        GXSetCullMode((GXCullMode)0);
        GXSetZMode(1, (GXCompare)3, 0);
        GXSetAlphaCompare((GXCompare)4, 0, (GXAlphaOp)0, (GXCompare)3, 255);
        GXSetAlphaUpdate(0);
        GXSetBlendMode((GXBlendMode)1, (GXBlendFactor)4, (GXBlendFactor)5,
                       (GXLogicOp)0);
        GXSetChanCtrl((GXChannelID)4, (u8)0, (GXColorSrc)0, (GXColorSrc)0,
                      (GXLightID)0, (GXDiffuseFn)0, (GXAttnFn)2);
        GXSetNumTevStages(1);
        GXSetNumIndStages(0);
        GXSetTevOrder((GXTevStageID)0, (GXTexCoordID)0, (GXTexMapID)0,
                      (GXChannelID)4);
        GXSetTevColorIn((GXTevStageID)0, (GXTevColorArg)15, (GXTevColorArg)15,
                        (GXTevColorArg)15, (GXTevColorArg)10);
        GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0, 1,
                        (GXTevRegID)0);
        GXSetTevAlphaIn((GXTevStageID)0, (GXTevAlphaArg)5, (GXTevAlphaArg)7,
                        (GXTevAlphaArg)4, (GXTevAlphaArg)7);
        GXSetTevAlphaOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0, 1,
                        (GXTevRegID)0);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2((GXTexCoordID)0, (GXTexGenType)1, (GXTexGenSrc)4, 60, 0,
                          125);
        GXLoadTexObj(&texObj, (GXTexMapID)0);

        scene->copyProjMtx(projMtx, -1);
        GXSetProjection(projMtx.mtx, (GXProjectionType)0);
        GXSetCurrentMtx(0);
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
    color.a = mColorA * (field_0x18 * field_0x20);

    if (mFlags.test(FLAG_DIST_FADE)) {
        f32 dist = ::sqrt(ml::CVec3::distSq(model->getLeafActData()->mPrevPos,
                                            model->mParent->getCameraMtx(-1)->getTranslation()));
        if (dist >= field_0x0C) {
            if (dist > field_0x10) {
                return false;
            }
            color.a = color.a * (1.0f - (dist - field_0x0C) / (field_0x10 - field_0x0C));
        }
    }
    if (color.a == 0) {
        return false;
    }
    GXSetChanAmbColor(GX_COLOR0A0, color);
    GXSetChanMatColor(GX_COLOR0A0, color);
    return true;
}

// name-guess: joint names for the per-limb shadow quads (unnamed in the JP
// map); the literals land in .sdata2 after the texture-pipe constants.
static const char* sMaruShadowJointNames[] = {
    "move", "JUam_L", "JUam_R", "JLlg_L", "JLlg_R", "JLft_L", "JLft_R",
};

// Draws the shadow under a joint, if the model has it.
inline void CScnMaruShadowNw4r::drawJoint(CScnItemModelNw4r* model, const char* name, f32 radius, f32 depth) {
    nw4r::g3d::ResNode node = model->getResMdl().GetResNode(name);
    if (node.IsValid()) {
        MaruShadowDrawQuad(this, model, node.GetMtxID(), radius, depth);
    }
}

// us-80491574: per-frame shadow update and draw.
void CScnMaruShadowNw4r::update(CScnItemModelNw4r* model) {
    if (!mFlags.test(FLAG_ENABLE)) {
        return;
    }
    if (mFlags.test(FLAG_NO_DRAW)) {
        return;
    }
    if (!getScnHandle()->hasTriTree()) {
        return;
    }
    if (model == NULL) {
        return;
    }
    bool drawn = model->isShown() && !model->flags7A4.test(0x10000);
    if (!drawn) {
        return;
    }

    f32 depth = 2.0f * model->mBoundRadius;
    ml::CVec3 pos(model->mBoundCenter.x, model->mBoundCenter.y + 0.1f, model->mBoundCenter.z);
    if (mFlags.test(FLAG_SCALE_TABLE)) {
        depth = 1.0f + model->mBoundRadius;
    } else if (!model->flags7A4.test(0x20) && !model->flags7A4.test(0x100)) {
        depth = 5.0f;
        if (model->field_0x14AC != NULL) {
            model->field_0x14AC->getTranslation(pos);
        }
        pos.y += 0.1f;
    }

    f32 groundY;
    if (mFlags.test(FLAG_GROUND_SET)) {
        mFlags.reset(FLAG_GROUND_SET);
        groundY = field_0x14;
    } else {
        if (!ScnRes_VertRayForward_E398(&pos, -depth, 0.0f, 0x44A05, 0, 0)) {
            return;
        }
        groundY = ScnRes_GetEntryPtr_E50C(0)->y;
    }

    // The shadow fades with the height above the ground.
    f32 fade = 1.0f;
    field_0x20 = fade;
    f32 height = model->mBoundCenter.y - groundY;
    if (height > 0.7f * depth) {
        field_0x20 = fade - (height - 0.7f * depth) / (0.3f * depth);
        if (field_0x20 < 0.0f) {
            field_0x20 = 0.0f;
        }
        if (field_0x20 > 1.0f) {
            field_0x20 = 1.0f;
        }
    }

    // Fade in or out by pickScale's step.
    if (field_0x1c > 0.0f) {
        field_0x18 += field_0x1c;
        if (field_0x18 >= 1.0) {
            field_0x18 = 1.0f;
            field_0x1c = 0.0f;
        }
    } else if (field_0x1c < 0.0f) {
        field_0x18 += field_0x1c;
        if (field_0x18 <= 0.0) {
            field_0x18 = 0.0f;
            field_0x1c = 0.0f;
        }
    }

    if (!setupColor(model)) {
        return;
    }

    f32 scale = model->mScale.x;
    f32 radius = mRadiusScale * scale;
    if (mFlags.test(FLAG_SCALE_TABLE)) {
        // One quad per entry of the model's own table.
        int count = field_0x2b;
        for (int i = 0; i < count; i++) {
            MaruShadowDrawQuad(this, model, entries[i].nodeId, 0.01f * (radius * entries[i].scaleQ), depth);
        }
    } else if (mMono == 2) {
        // The feet only.
        drawJoint(model, sMaruShadowJointNames[5], radius, depth);
        drawJoint(model, sMaruShadowJointNames[6], radius, depth);
    } else if (mMono == 1 && mFlags.test(FLAG_FIXED_PLANE)) {
        MaruShadowDrawBillboard(this, model, radius * MaruShadow_scaleTable[0]);
    } else {
        int count = mMono == 1 ? 1 : 7;
        for (int i = 0; i < count; i++) {
            drawJoint(model, sMaruShadowJointNames[i], radius * MaruShadow_scaleTable[i], depth);
        }
    }
}

// us-80491bcc: takes the ground height for the next update from a position.
void CScnMaruShadowNw4r::setOffsetFrom(const void* other) {
    mFlags.set(FLAG_GROUND_SET);
    field_0x14 = ((const ml::CVec3*)other)->y;
}

// us-80491be4: collision callback: draws one ground polygon under the shadow,
// lifted along its normal. The texture is projected straight down.
void MaruShadowStreamVerts(const ml::CVec3* verts, const ml::CVec3* normal, int count) {
    ml::CVec3 offset = *normal * 0.005f;

    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, count);
    for (int i = 0; i < count; i++) {
        const ml::CVec3& vert = verts[i];
        GXPosition3f32(offset.x + vert.x, sMaruShadowGlobalFloat + vert.y, offset.z + vert.z);
        f32 s = sMaruShadowDepthScale * (vert.x - sMaruShadowCenter.x) + 0.5f;
        f32 t = sMaruShadowDepthScale * (vert.z - sMaruShadowCenter.z) + 0.5f;
        GXTexCoord2f32(s, t);
    }
}

// us-80491d8c: draws the shadow under one node of the model: projected onto the
// ground polygons, or as one quad on the ground plane below the node.
void MaruShadowDrawQuad(CScnMaruShadowNw4r* shadow, CScnItemModelNw4r* model, u32 nodeId, f32 radius, f32 depth) {
    f32 lift = sMaruShadowGlobalFloat;
    const ml::CMat34* nodeMtx = (const ml::CMat34*)&model->field_0x147C->GetWldMtxArray()[nodeId];

    if (shadow->mFlags.test(CScnMaruShadowNw4r::FLAG_PROJECT)) {
        ml::CVec3 center(nodeMtx->getTranslation().x, nodeMtx->getTranslation().y - 0.5f * depth,
                         nodeMtx->getTranslation().z);
        sMaruShadowCenter = center;
        sMaruShadowDepthScale = 1.0f / (2.0f * radius);

        ml::CMat34 box;
        box.setTranslation(center);

        GXLoadPosMtxImm(model->mParent->getCameraMtxInv(-1)->mtx, GX_PNMTX0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        ScnRes_ObbQueryForward_E3E0(MaruShadowStreamVerts, box, 0x44A05, 0, 0.5f * depth, radius, radius);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_U8, 0);
    } else {
        ml::CVec3 start(nodeMtx->getTranslation().x, nodeMtx->getTranslation().y + 0.1f,
                        nodeMtx->getTranslation().z);
        ml::CVec3 normal;
        ml::CVec3 hit;
        if (shadow->mFlags.test(CScnMaruShadowNw4r::FLAG_GROUND_FIXED)) {
            shadow->mFlags.reset(CScnMaruShadowNw4r::FLAG_GROUND_FIXED);
            hit.set(start.x, shadow->field_0x14, start.z);
            normal = ml::CVec3::unitY;
        } else {
            if (!ScnRes_VertRayForward_E398(&start, -depth, 0.0f, 0x44A05, 0, 0)) {
                return;
            }
            ScnRes_CopyEntryMid(&normal, 0);
            if (shadow->mFlags.test(CScnMaruShadowNw4r::FLAG_SLOPE_LIMIT) && normal.y < shadow->field_0x24) {
                return;
            }
            ScnRes_CopyEntryHead(&hit, 0);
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

// us-8049236c: draws one quad on the plane the owner has set (position and normal).
extern "C" void MaruShadowDrawBillboard(CScnMaruShadowNw4r* shadow, CScnItemModelNw4r* model, f32 radius) {
    f32 lift = sMaruShadowGlobalFloat;
    const ml::CVec3* normal = shadow->mPlaneNormal;

    ml::CVec3 angle;
    angle.x = ml::math::atan2Rad(normal->y, normal->getLengthXZ());
    angle.y = normal->getYaw();
    angle.z = 0.0f;
    angle.x = -angle.x;
    ml::CMat34 mtx;
    mtx.setRotZXY(angle);
    mtx.replaceTranslation(ml::CVec3(shadow->mPlanePos->x, shadow->mPlanePos->y + lift, shadow->mPlanePos->z));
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

// us-804926f0: MaruShadowPickScale (0x20 bytes)
void CScnMaruShadowNw4r::pickScale(int condition) {
    if (condition != 0) {
        field_0x1c = 0.1f;
        return;
    }
    field_0x1c = -0.1f;
}

// us-80492710: MaruShadowBuildScaleTable (0x39C bytes)
// Walks every ResNode of the model, reads each node's user-data dictionary
// and fills the per-node shadow scale table (up to 8 entries) plus the
// shadow flag accumulator.
extern "C" void MaruShadowBuildScaleTable(CScnMaruShadowNw4r* shadow, u32* flagAcc, CScnItemModelNw4r* ctx) {
    int count = 0;
    *flagAcc = 0;
    int numNodes = nw4r::g3d::ResMdl(ctx->field_0x146C).GetResNodeNumEntries();

    for (int i = 0; i < numNodes; i++) {
        nw4r::g3d::ResNode node = nw4r::g3d::ResMdl(ctx->field_0x146C).GetResNode((u32)i);
        nw4r::g3d::ResUserData userData = node.GetResUserData();
        if (!userData.IsValid()) {
            continue;
        }

        // Per-node shadow scale (F32), up to eight entries.
        nw4r::g3d::ResUserDataItem scale = userData.GetResUserDataItem(sShadowUserDataKeyA);
        if (scale.IsValid()) {
            shadow->entries[count].nodeId = node.GetMtxID();
            shadow->entries[count].scaleQ = 100.0f * scale.GetValueF32Array()[0];
            if (++count >= 8) {
                goto done;
            }
        }

        // Per-node flag bits (S32).
        nw4r::g3d::ResUserDataItem flags = userData.GetResUserDataItem(sShadowUserDataKeyB);
        if (flags.IsValid()) {
            u32 v = flags.GetValueS32Array()[0];
            if ((v & 1) != 0) {
                shadow->mFlags.set(CScnMaruShadowNw4r::FLAG_NO_DRAW);
            }
            *flagAcc |= (v & ~3u);
        }
    }
done:
    if (count != 0) {
        shadow->field_0x2b = (u8)count;
        shadow->mFlags.set(CScnMaruShadowNw4r::FLAG_SCALE_TABLE);
    }
}

// us-80492aac: MaruShadowStoreGlobalFloat (0x8 bytes) -- stores float to sda21 global
void MaruShadowStoreGlobalFloat(float v){
    sMaruShadowGlobalFloat = v;
}

// us-80492ab4: MaruShadowLoadGlobalFloat (0x8 bytes) -- loads float from sda21 global
float MaruShadowLoadGlobalFloat()
{
    return sMaruShadowGlobalFloat;
}

// us-80492abc: MaruShadowSetFlag80Store (0x2C bytes) -- sets/clears flag 0x80 in halfword + stores float
void CScnMaruShadowNw4r::setFlag80(u32 enable, float v) {
    mFlags.set(FLAG_SLOPE_LIMIT, enable);
    field_0x24 = v;
}

// us-80492ae8: MaruShadowSetFlag100 (0x28 bytes) -- sets/clears flag 0x100 in halfword
void CScnMaruShadowNw4r::setFlag100(u32 enable) {
    mFlags.set(FLAG_GROUND_FIXED, enable);
}
