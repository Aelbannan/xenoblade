// monolib/src/scn/CMdlAnmUV - UV-animation helper object.
#include <harness_catalog.h>
#include "monolib/math/MathConstants.hpp"
#include <nw4r/g3d/g3d_scnmdl.h>
#include <nw4r/g3d/res/g3d_resmat.h>
#include <nw4r/g3d/res/g3d_resanmchr.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resnode.h>
#include <nw4r/db/db_assert.h>
#include <string.h>
#include <monolib/util/FixStr.hpp>
#include "libs/monolib/src/scn/CMdlAnmUV.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
// Node / material name prefixes for UVAnm_RegisterPairs.
const char* lbl_eu_80663C70 = "JUview";
const char* lbl_eu_80663C74 = "mtIris";

extern "C" nw4r::g3d::ResMdl scnImN4AddFrameId(void* model, int flag);  // CScnItemModel.cpp: model -> ResMdl accessor


CMdlAnmUV::CMdlAnmUV() {
    field_04 = 0;
    field_38 = 0;
    field_3c = 0;
    field_3d = 0;
}

CMdlAnmUV::~CMdlAnmUV() {}

// Owner-model views for UVAnm_PushPairSRT: the ScnMdl pointer (+0x147C) and the
// two vtable slots it calls (0x60, 0x68; declared virtual N lands at 8+4*N).
struct CMdlAnmUVModelVt {
    virtual void v00() = 0;
    virtual void v01() = 0;
    virtual void v02() = 0;
    virtual void v03() = 0;
    virtual void v04() = 0;
    virtual void v05() = 0;
    virtual void v06() = 0;
    virtual void v07() = 0;
    virtual void v08() = 0;
    virtual void v09() = 0;
    virtual void v10() = 0;
    virtual void v11() = 0;
    virtual void v12() = 0;
    virtual void v13() = 0;
    virtual void v14() = 0;
    virtual void v15() = 0;
    virtual void v16() = 0;
    virtual void v17() = 0;
    virtual void v18() = 0;
    virtual void v19() = 0;
    virtual void v20() = 0;
    virtual void v21() = 0;
    virtual u32 v22() = 0;   // vtable 0x60
    virtual void v23() = 0;
    virtual int v24() = 0;   // vtable 0x68
};

struct CMdlAnmUVModel {
    u8 pad_00[0x147C];
    void* field_0x147C;      // g3d ScnMdl
};

// Per-frame UV SRT push. For every registered (node,material) pair whose node
// id matches, fetch the node translation and push a flip/scale effect matrix
// (diag lbl_eu_8066B350 / off-diag lbl_eu_8066B354, negated translation) into
// the material's texture SRT. Returns whether any pair was processed.
extern "C" bool UVAnm_PushPairSRT(CMdlAnmUV* self, u32 nodeId,
                              const nw4r::g3d::ChrAnmResult* result) {
    s32 count = 0;
    nw4r::g3d::ResTexSrt texSrt(NULL);
    for (u32 i = 0; i < self->field_38; i++) {
        if (self->field_08[i] != nodeId) {
            continue;
        }
        if (i == 2 && ((CMdlAnmUVModelVt*)self->field_04)->v22() != 0) {
            continue;
        }
        nw4r::math::VEC3 t;
        count++;
        result->GetTranslate(&t);
        if (i < 2) {
            s32 xySmall = 0;
            s32 allSmall = 0;
            if ((f32)__fabs(t.x) <= ml::epsilon) {
                if ((f32)__fabs(t.y) <= ml::epsilon) {
                    xySmall = 1;
                }
            }
            if (xySmall != 0) {
                if ((f32)__fabs(t.z) <= ml::epsilon) {
                    allSmall = 1;
                }
            }
            if (allSmall != 0 && ((CMdlAnmUVModelVt*)self->field_04)->v24() != 1) {
                continue;
            }
        }
        nw4r::g3d::ScnMdl::CopiedMatAccess cma(
            (nw4r::g3d::ScnMdl*)((CMdlAnmUVModel*)self->field_04)->field_0x147C,
            self->field_18[i]);
        texSrt = cma.GetResTexSrt(false);
        if (!texSrt.IsValid()) {
            continue;
        }
        nw4r::math::MTX34 mtx;
        if ((self->field_3c != 0 && i == 0) || self->field_3d != 0) {
            f32 ty = t.y;
            f32 tz = t.z;
            mtx._00 = 1.0f; mtx._01 = 0.0f; mtx._02 = 0.0f;
            mtx._03 = -tz;
            mtx._10 = 0.0f; mtx._11 = 1.0f; mtx._12 = 0.0f;
            mtx._13 = -ty;
            mtx._20 = 0.0f; mtx._21 = 0.0f; mtx._22 = 1.0f; mtx._23 = 0.0f;
        } else {
            f32 tz = t.z;
            f32 tx = t.x;
            mtx._00 = 1.0f; mtx._01 = 0.0f; mtx._02 = 0.0f;
            mtx._03 = -tx;
            mtx._10 = 0.0f; mtx._11 = 1.0f; mtx._12 = 0.0f;
            mtx._13 = -tz;
            mtx._20 = 0.0f; mtx._21 = 0.0f; mtx._22 = 1.0f; mtx._23 = 0.0f;
        }
        texSrt.SetEffectMtx(0, &mtx);
        texSrt.SetEffectMtx(1, &mtx);
        texSrt.SetEffectMtx(2, &mtx);
    }
    return count != 0;
}

// Name-driven node/material registration (draft from asm packet; iterate
// against hexdiff). "pc06"-prefixed models flag name-mode and bail;
// "np705011" models flag name-mode and register the base pair plus every
// node/mat pair sharing the prefix and trailing two-digit index.
struct CMdlAnmUVRegVt {
    virtual void v00() = 0;
    virtual void v01() = 0;
    virtual void v02() = 0;
    virtual void v03() = 0;
    virtual const char* v06() = 0;   // vtable 0x18: model name query
};

struct CMdlAnmUVResModel {
    u8 pad_00[0x146C];
    nw4r::g3d::ResMdlData* field_0x146C;
};

extern "C" void UVAnm_RegisterPairs(CMdlAnmUV* self, CMdlAnmUVResModel* model) {
    self->field_04 = model;
    // Two model families animate UVs by name: "pc06xxxx" and "np705011".
    CMdlAnmUVRegVt* vt = (CMdlAnmUVRegVt*)model;
    if (strlen(vt->v06()) == 8) {
        if (vt->v06()[0] == 'p' && vt->v06()[1] == 'c' && vt->v06()[2] == '0' &&
            vt->v06()[3] == '6') {
            self->field_3d = 1;
        } else if (vt->v06()[0] == 'n' && vt->v06()[1] == 'p' && vt->v06()[2] == '7' &&
                   vt->v06()[3] == '5' && vt->v06()[4] == '0' && vt->v06()[5] == '1' &&
                   vt->v06()[6] == '0' && vt->v06()[7] == '1') {
            self->field_3d = 1;
        }
    }

    // Base pair, stage -1: the prefix node and the base material.
    nw4r::g3d::ResNode baseNode =
        nw4r::g3d::ResMdl(model->field_0x146C).GetResNode(lbl_eu_80663C70);
    if (baseNode.IsValid()) {
        nw4r::g3d::ResMat baseMat =
            nw4r::g3d::ResMdl(model->field_0x146C).GetResMat(lbl_eu_80663C74);
        if (baseMat.IsValid()) {
            self->field_08[self->field_38] = baseNode.GetID();
            self->field_18[self->field_38] = baseMat.GetID();
            self->field_28[self->field_38] = -1;
            self->field_3c = 1;
            self->field_38++;
            scnImN4AddFrameId(model, baseNode.GetID());
        }
    }

    // Every node "<prefix>NN" pairs with the material "<base>NN" (same two
    // trailing digits); NN becomes the stage.
    const u32 sfxOfs = strlen(lbl_eu_80663C70) + 2;
    const u32 matLen = strlen(lbl_eu_80663C74) + 2;
    ml::FixStr<16> expect;
    const u32 nNodes = nw4r::g3d::ResMdl(model->field_0x146C).GetResNodeNumEntries();
    for (u32 i = 0; i < nNodes; i++) {
        nw4r::g3d::ResNode node = nw4r::g3d::ResMdl(model->field_0x146C).GetResNode(i);
        const char* nodeName = node.GetName();
        if (nodeName != strstr(nodeName, lbl_eu_80663C70)) {
            continue;
        }
        if (strlen(nodeName) < sfxOfs) {
            continue;
        }
        const char* np = nodeName + sfxOfs;
        u8 hi = np[-2] - '0';
        if (hi > 9) {
            continue;
        }
        u8 lo = np[-1] - '0';
        if (lo > 9) {
            continue;
        }
        expect.format("%s%d%d", lbl_eu_80663C74, np[-2] - '0', np[-1] - '0');

        const u32 nMats = nw4r::g3d::ResMdl(model->field_0x146C).GetResMatNumEntries();
        for (u32 j = 0; j < nMats; j++) {
            const nw4r::g3d::ResMat mat = nw4r::g3d::ResMdl(model->field_0x146C).GetResMat(j);
            const char* matName = mat.ofs_to_ptr<char>(mat.ref().name);
            if (matName != strstr(matName, lbl_eu_80663C74)) {
                continue;
            }
            if (strlen(matName) < matLen) {
                continue;
            }
            // Retail indexes the material name with the node suffix offset.
            const char* mp = matName + sfxOfs;
            u8 mhi = mp[-2] - '0';
            if (mhi > 9) {
                continue;
            }
            u8 mlo = mp[-1] - '0';
            if (mlo > 9) {
                continue;
            }
            if (np[-2] != mp[-2] || np[-1] != mp[-1]) {
                continue;
            }
            self->field_08[self->field_38] = node.GetID();
            self->field_18[self->field_38] = mat.GetID();
            self->field_28[self->field_38] = (np[-2] - '0') * 10 + (np[-1] - '0');
            self->field_38++;
            scnImN4AddFrameId(model, node.GetID());
        }
    }

    if (self->field_3d != 0 && self->field_38 == 3) {
        u16 tmp = self->field_18[0];
        self->field_18[0] = self->field_18[1];
        self->field_18[1] = tmp;
    }
}

// retail: lwz r3, lbl_eu_80663C74; blr
const char* mdlAnmUVGetGlobal74() { return lbl_eu_80663C74; }
