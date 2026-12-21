// monolib/src/scn/CMdlAnmEye - eye-blink animation state machine for a
// material pair (two eyes). EyeAnm_RegisterMats registers the eye materials by
// name prefix; EyeAnm_TickBlink advances the blink state machine and pushes a
// texture-SRT effect matrix per registered eye every frame.
#include <harness_catalog.h>
#include "monolib/scn/CScn.hpp"
#include <string.h>
#include <monolib/math.hpp>
#include <monolib/core/code_804E36DC.hpp>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resmat.h>
#include <nw4r/g3d/g3d_scnmdl.h>
#include <nw4r/db/db_assert.h>
#include "libs/monolib/src/scn/CMdlAnmEye.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

static const f32 sLeftEyeBlinkAngles[3] = { 0.0f, 0.335999995470047f, 0.671999990940094f }; // name-guess: CMdlAnmEye.hpp calls the first table the left-eye angles
static const f32 sRightEyeBlinkAngles[3] = { 0.0f, -0.125f, -0.25f }; // name-guess: CMdlAnmEye.hpp calls the second table the negated right-eye angles

// Foreign .sdata2 string owned outside this unit (retail "mtEye" material-name prefix).
extern const char lbl_eu_8066B358[];
// name-guess: .sdata pointer targets the "mtEye" material-name prefix used as the left-eye strstr needle.
const char* sLeftEyeMaterialPrefix = lbl_eu_8066B358;

CMdlAnmEye::CMdlAnmEye() {
    field_04 = 0;
    field_1C = 0;
    field_20 = 0;
    field_24 = 0;
    field_28 = 0.0f;
    value2C = 1;
}

CMdlAnmEye::~CMdlAnmEye() {}

// Register the left- and right-eye materials. Each scan stops at the first
// material whose name starts with the eye prefix (strstr == name).
void CMdlAnmEye::RegisterMats(CScnItemModelNw4r* model) {
    this->field_04 = model;
    u32 num = nw4r::g3d::ResMdl(model->field_0x146C)
                  .GetResMatNumEntries();
    u32 j;
    u32 flag;
    u32 i;
    for (i = 0; i < num; i++) {
        const nw4r::g3d::ResMat mat =
            nw4r::g3d::ResMdl(model->field_0x146C)
                .GetResMat(i);
        const char* nm = mat.ofs_to_ptr<char>(mat.ref().name);
        if (nm == strstr(nm, sLeftEyeMaterialPrefix)) {
            this->field_08[this->field_1C] = mat.GetID();
            s32 n = this->field_1C + 1;
            this->field_18[this->field_1C] = 0;
            this->field_1C = n;
            break;
        }
    }
    flag = 1;
    for (j = 0; j < num; j++) {
        const nw4r::g3d::ResMat mat =
            nw4r::g3d::ResMdl(model->field_0x146C)
                .GetResMat(j);
        const char* nm = mat.ofs_to_ptr<char>(mat.ref().name);
        if (nm == strstr(nm, mdlAnmUVGetGlobal74())) {
            this->field_08[this->field_1C] = mat.GetID();
            s32 n = this->field_1C + 1;
            this->field_18[this->field_1C] = flag;
            this->field_1C = n;
            if (n == 2) break;
        }
    }
}

// Eye-anim state setter (called from CScnItemModelNw4r.cpp).
void CMdlAnmEye::SetState(u32 val) {
    this->value2C = val;
}

// Per-frame blink update: integrate the owner model's scale*delta into the
// anim offset, run the blink state machine, then push the resulting eye
// offset (per-eye angle table indexed by field_20) into each registered
// eye's texture SRT effect matrix.
void CMdlAnmEye::TickBlink() {
    if (this->value2C == 4) return;
    if (this->field_1C == 0) return;
    f32 scale = simGetLeafDist7B0(this->field_04);
    if (this->field_04->flags7A8 & 4) {
        scale = 1.0f;
    }
    f32 dt = this->field_04->mParent->getFrameDelta();
    f32 v = this->field_28 + scale * dt;
    this->field_28 = v;
    switch (this->field_20) {
    case 0:
        if (this->value2C == 1) return;
        if (v >= 10.0f || this->value2C == 2 || this->value2C == 3) {
            this->field_28 = 0.0f;
            if (ml::math::mtRand(10) != 4 && this->value2C == 0) {
                s32 r = ml::math::mtRand(7) + 12;
                this->field_24 = this->field_24 + 1;
                if (this->field_24 < r) return;
            }
            this->field_24 = 0;
            this->field_20 = this->field_20 + 1;
        }
        break;
    case 1:
        if (this->value2C != 3 && v >= 0.2f) {
            this->field_28 = 0.0f;
            this->field_20 = this->field_20 + 1;
        }
        break;
    case 2:
        if (v > 0.2f && this->value2C != 2) {
            this->field_28 = 0.0f;
            this->field_20 = 0;
        }
        break;
    }
    for (s32 i = 0; i < this->field_1C; i++) {
        nw4r::g3d::ScnMdl::CopiedMatAccess cma(
            this->field_04->field_0x147C,
            this->field_08[i]);
        nw4r::g3d::ResTexSrt texSrt = cma.GetResTexSrt(false);
        if (!texSrt.IsValid()) continue;
        nw4r::math::MTX34 mtx;
        if (this->field_18[i] == 0) {
            f32 ang = sLeftEyeBlinkAngles[this->field_20];
            mtx._00 = 1.0f; mtx._01 = 0.0f; mtx._02 = 0.0f;
            mtx._03 = 0.0f;
            mtx._10 = 0.0f; mtx._11 = 1.0f; mtx._12 = 0.0f;
            mtx._13 = ang;
            mtx._20 = 0.0f; mtx._21 = 0.0f; mtx._22 = 1.0f;
            mtx._23 = 0.0f;
        } else {
            f32 ang = sRightEyeBlinkAngles[this->field_20];
            mtx._00 = 1.0f; mtx._01 = 0.0f; mtx._02 = 0.0f;
            mtx._03 = -ang;
            mtx._10 = 0.0f; mtx._11 = 1.0f; mtx._12 = 0.0f;
            mtx._13 = 0.0f;
            mtx._20 = 0.0f; mtx._21 = 0.0f; mtx._22 = 1.0f;
            mtx._23 = 0.0f;
        }
        texSrt.SetEffectMtx(0, &mtx);
        texSrt.SetEffectMtx(1, &mtx);
        texSrt.SetEffectMtx(2, &mtx);
    }
}
