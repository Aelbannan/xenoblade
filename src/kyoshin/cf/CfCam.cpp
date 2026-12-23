#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/math/MathCalls.hpp"
#include "kyoshin/cf/CfCam.hpp"
#include "kyoshin/cf/IResInfo.hpp"  // testResInfoFlag
#include "kyoshin/code_800A3B24.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/cf/CfCamEventApi.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"
#include "kyoshin/cf/ICamControl.hpp" // cam-control dispatch helpers (owning header)
#include "kyoshin/cf/CfTFile.hpp"
#include "monolib/coli/code_804B2FF0.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/scn/CScn.hpp" // CScn::getFrameDelta / Scn_SetTimeScale
#include "monolib/util/MemManager.hpp"  // canonical mtl::MemManager::allocate

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActInput.hpp"
#include "kyoshin/code_80296898.hpp"

#include <nw4r/math.h>
#include <math.h>
#include <string.h>
#include "monolib/math.hpp"
#include "kyoshin/cf/CfCam_ps.inl"
#include "monolib/math/FloatUtils.hpp"
#include "monolib/scn/CScnItemCamera.hpp"

#include "monolib/device/CDeviceRemotePad.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include <revolution/mtx/quat.h>
#include <revolution/mtx/mtxvec.h>
#include "kyoshin/menu/CMenuBattleCommu.hpp"

// Cross-TU imports (flat retail names).
// ScnRes_VertRayForward_E398's retail ABI passes two FP args after the four GPR args
// (same shape as CtrlMoveBase.hpp / CfCamEvent.hpp).
// In-TU definitions further down this file.
extern "C" void cfCam_copyBlock48(nw4r::math::MTX34* dst, const nw4r::math::MTX34* src);
// extern "C": retail symbol is flat cfCam_pickFollowAim (CfCamEvent.hpp declares
// it with C linkage; keep this TU's decl/def consistent so call relocs and
// the definition use the unmangled name).
// In-TU definitions further down this file.

// In-TU CVec3::zero copy; -inline noauto keeps the retail `bl cfCam_zeroVec3` sites.
extern "C" {
void* memset(void* dest, int val, u32 count);

/* (80663DEC moved to the retail-ordered .sbss block below) */

/* .sbss owned words missing from this TU's emission. */
/* (moved to the retail-ordered .sbss block below) */

/* (sdata/sdata2 labels now come from the typed pool structs below via
 * macros; the old extern decls are removed so no dormant symbols linger.) */

// NOTE: this declaration went missing from the include closure (concurrent
// edit); restored TU-locally so the TU keeps compiling. Definition is at the
// bottom of this file (CfCamFollow::isClassicPad).
}

/* Step-1 nobits, C++ linkage (match the hpp/cpp decls exactly). */
// .sdata scalar pool as a struct (Eve/Item recipe): individual scalars with
// duplicated values would merge, and the code writes several members, so the
// struct is volatile (loads/stores stay real pool accesses, Item-proven).
// Only this TU uses these names (verified), so retail names are macros.
// .sdata scalar pool as MUTABLE individuals (NOT a struct: struct-member
// accesses compile to base+offset (extra address insn per access), while
// direct globals use single SDA loads/stores like the retail shape.
// Mutable (never const): same-valued objects must keep distinct addresses
// (no merging) and visible values must not fold code loads. Only this TU
// uses these names (verified), and sdata holds no zeros (no exile risk).
__attribute__((used, aligned(4)))
float cfCamVar_1p25f = 1.25f;
__attribute__((used, aligned(4)))
float cfCamVar_0p07f = 0.07f;
__attribute__((used, aligned(4)))
float cfCamVar_0p3f = 0.3f;
__attribute__((used, aligned(4)))
float cfCamVar_0p3f_alt2 = 0.3f;
__attribute__((used, aligned(4)))
float cfCamVar_0p65f = 0.65f;
__attribute__((used, aligned(4)))
float cfCamVar_7p5f = 7.5f;
__attribute__((used, aligned(4)))
float cfCamVar_40p0f = 40.0f;
__attribute__((used, aligned(4)))
float cfCamVar_0p5f = 0.5f;
__attribute__((used, aligned(4)))
float sCamGroundProbeOffsetY = 0.5f;
__attribute__((used, aligned(4)))
float cfCamVar_1p0f = 1.0f;
__attribute__((used, aligned(4)))
float cfCamVar_8p0f = 8.0f;
__attribute__((used, aligned(4)))
float cfCamVar_2p0f = 2.0f;
__attribute__((used, aligned(4)))
float cfCamVar_20p0f = 20.0f;
__attribute__((used, aligned(4)))
float cfCamVar_20p0f_alt2 = 20.0f;
__attribute__((used, aligned(4)))
float cfCamVar_0p25f = 0.25f;
__attribute__((used, aligned(4)))
float cfCamVar_0p07f_alt2 = 0.07f;
__attribute__((used, aligned(4)))
float cfCamVar_24p0f = 24.0f;
__attribute__((used, aligned(4)))
u32 cfCamVar_4 = 4;
__attribute__((used, aligned(4)))
float cfCamVar_0p3f_alt3 = 0.3f;
__attribute__((used, aligned(4)))
float cfCamVar_0p25f_alt2 = 0.25f;
__attribute__((used, aligned(4)))
float cfCamVar_0p5f_alt3 = 0.5f;
__attribute__((used, aligned(4)))
float cfCamVar_12p0f = 12.0f;
__attribute__((used, aligned(4)))
float cfCamVar_18p0f = 18.0f;
__attribute__((used, aligned(4)))
float cfCamVar_30p0f = 30.0f;
__attribute__((used, aligned(4)))
float cfCamVar_20p0f_alt3 = 20.0f;
__attribute__((used, aligned(4)))
float cfCamVar_30p0f_alt2 = 30.0f;
__attribute__((used, aligned(4)))
float cfCamVar_45p0f = 45.0f;
__attribute__((used, aligned(4)))
u32 cfCamVar_1 = 1;
__attribute__((used, aligned(4)))
float cfCamVar_0p13f = 0.13f;
__attribute__((used, aligned(4)))
float cfCamVar_30p0f_alt3 = 30.0f;
__attribute__((used, aligned(4)))
u8 cfCamVar_1_alt2 = 1;
__attribute__((used, aligned(4)))
float cfCamVar_0p4f = 0.4f;
// Default camera state. The initialisers run in this order in the static initialiser.
ml::CVec3 sCameraDefaults(0.0f, 1.1f, 0.0f); // default look-at offset
float cfCamTuneScratch0 = -4.5f * ml::deg2rad;
float cfCamTuneScratch1 = 20.0f * ml::deg2rad;
float cfCamTuneScratch2 = 1.0f / cfCamVar_1p25f;
float cfCamTuneScratch3 = 70.0f * ml::deg2rad;
float cfCamTuneScratch4 = -80.0f * ml::deg2rad;
float cfCamTuneScratch5 = 0;
u8 cfCamInitGate = 0;
u8 cfCamTuneInitFlag = 0;
ml::CVec3 cfCamTuneScaledVec(0.0f, 1.1f, 0.0f);
float cfCamFollowDistance = cfCamVar_8p0f;
ml::CVec3 cfCamFollowRelativePos(cfCamVar_7p5f * ml::deg2rad, 0.0f, 0.0f);
float cfCamFollowDistanceMirror = cfCamVar_8p0f;
ml::CVec3 cfCamFollowRelativePosMirror(cfCamVar_7p5f * ml::deg2rad, 0.0f, 0.0f);
cf::CfCamFollow* cfCamActiveInstance = 0;
CfCamEventManager* cfCamEventManagerPtr = 0;
ml::CVec3 cfCamProbeVec(0.0f, 0.0f, 0.0f);
ml::CVec3 cfCamProbeNormal(0.0f, 1.0f, 0.0f);
ml::CVec3 cfCamUnusedVec(0.0f, 0.0f, 0.0f);
ml::CVec3 cfCamDebugVecA(0.0f, 0.0f, 0.0f);
ml::CVec3 cfCamDebugVecB(0.0f, 0.0f, 0.0f);
cf::CfCamSaveState cfCamStateBackupBuffer;

// Default camera shakes.
FxParams sCamDefaultTable[3] = {
    {1.0f, ml::CVec3(0.01f, 0.01f, 0.0f), ml::CVec3(0.05f, 0.05f, 0.0f), 0.0f, 1.5f, 1.0f, 0.2f, 1.0f, 1.0f},
    {2.0f, ml::CVec3(0.02f, 0.1f, 0.0f), ml::CVec3(0.0f, 1.0f, 0.0f), 0.0f, 1.5f, 0.0f, 1.0f, 0.5f, 0.5f},
    {2.0f, ml::CVec3(0.01f, 0.05f, 0.0f), ml::CVec3(0.0f, 0.5f, 0.0f), 0.0f, 1.0f, 0.0f, 0.5f, 0.5f, 0.5f},
};
// Camera-depth bdat table names (cfCam_reloadDefaults indexes it by camera id).
const char* sCamBdatTableNameTable[3] = {"High", "Normal", "Low"};

// .sdata2 storage (const cam_-named; unread by code so values never
// fold; code uses the added lbl_ symbols via extern decls, compiling to
// single SDA loads with CSE like retail). Zero words use const-float.
// f374 + f378 + pad word + dead double-zero as exact u32 words (float
// arrays pad starts/ends to 8; u32 arrays pack; the nonzero f374/f378 words
// keep the object in .sdata2; only f374 is code-read, via plain deref).

// Defined at the bottom of the file.
extern "C" void cfCam_setScnFovY(CScnItemCamera* cam, f32 fovY);

// In-TU forward declarations (definitions below, in retail .text order).
extern "C" void cfCam_extractTrans(float* dst, const float* src);



// Class_80296898 is owned by kyoshin/code_80296898.hpp (real singleton
// class); this TU uses it only through getInstance() with explicit byte
// casts, so no local struct is needed.

// cfCam_loadTuneTbl: refresh the shared camera tables from the Class_80296898
// instance's selection bytes. inst->mSlotFlags[3] picks the 0x80527208 table entry (copied
// cfCam_reloadDefaults: camera-default reload for camera id arg1. Builds two bdat
// column names from the message string table, resolves the active game-manager
// camera row (vtable slot 0x60 gate supplies the row override at +0x8C), reads
// both cells and scales them into cfCamTuneScaledVec.y / cfCamVar_7p5f. When
// arg2 is set, flags word +0x4 of the state object gets bit 0x20000000.
void cfCam_reloadDefaults(int arg1, int arg2) {
    cfCamVar_1 = arg1;
    int col = 1;
    // Two separate getter calls (retail emits both; no CSE).
    if (cf::CfGameManager::getActiveCameraObject() != 0) {
        cf::CfCam* cam = cf::CfGameManager::getActiveCameraObject();
        cf::CfObject* ret = cam->getTarget();
        if (ret != 0) {
            col = ret->unk8C_3;
        }
    }

    BdatHeader* table = getFP("opt_camlist");
    ml::FixStr<32> heightCol("at");
    ml::FixStr<32> pitchCol("pitch");
    const char** suffix = &sCamBdatTableNameTable[arg1];
    heightCol += *suffix;
    pitchCol += *suffix;

    f32 height = 0.01f * BdatValue::toS16(getBdatStringColumnValue(table, heightCol.c_str(), col));
    f32 pitch = 0.1f * BdatValue::toS16(getBdatStringColumnValue(table, pitchCol.c_str(), col));
    cfCamTuneScaledVec.y = height;
    cfCamVar_7p5f = pitch;

    if (arg2 != 0) {
        cf::CfCam* state = cf::CfGameManager::getCameraDataBlock();
        if (state != 0) {
            state->field_0x04 |= 0x20000000;
        }
    }
}

// into the .sdata float 0x80661B3C); inst->mSlotFlags[2] picks the 0x8052721C table entry
// and the +0x40/+0x44/+0x48/+0x74 .sdata floats. The two .sdata2 constants
// stay in FPRs (f1/f0).
void cfCam_loadTuneTbl() {
    const Class_80296898* inst = Class_80296898::getInstance();
    unsigned int idx3 = inst->mSlotFlags[3];
    cfCamVar_0p07f = cfCamTuneRatesA[idx3];
    unsigned int idx2 = inst->mSlotFlags[2];
    cfCamVar_0p07f_alt2 = cfCamTuneRatesB[idx2];
    cfCamVar_0p3f = 0.045f;
    cfCamVar_0p3f_alt2 = 0.045f;
    cfCamVar_0p65f = 0.65f;
}
// Retail cfCam_refreshBA8: refresh cfCamVar_0p13f from the 0x80527230 table
// using Class_80296898 selection byte 4.
void cfCam_refreshBA8() {
    const Class_80296898* inst = Class_80296898::getInstance();
    unsigned char idx = inst->mSlotFlags[4];
    cfCamVar_0p13f = cfCamTuneRatesC[idx];
}

// cfCam_initCamConsts: camera-constant init + selection-byte table refresh. Stores
// the initial .sdata camera globals (positions, follow distance, flag word,
// selection byte) from .sdata2 constants, then mirrors the three
// Class_80296898 selection bytes through the 0x80527208 / 0x8052721C /
// 0x80527230 tables (cfCam_loadTuneTbl plus the +0x4 entry) and hands both args
// to cfCam_reloadDefaults.
void cfCam_initCamConsts(int arg1, int arg2) {
    cfCamVar_8p0f = 8.0f;
    cfCamVar_20p0f_alt3 = 2e+01f;
    cfCamVar_30p0f_alt2 = 3e+01f;
    cfCamVar_4 = 4;
    cfCamVar_12p0f = 12.0f;
    cfCamVar_18p0f = 18.0f;
    cfCamTuneInitFlag = 0;
    cfCamVar_1p25f = 1.25f;
    cfCamTuneScratch2 = 1.0f / cfCamVar_1p25f;
    cfCamTuneScratch4 = ml::deg2rad * -40.0f;
    const Class_80296898* inst = Class_80296898::getInstance();
    cfCamVar_0p07f = cfCamTuneRatesA[inst->mSlotFlags[3]];
    unsigned int idx2 = inst->mSlotFlags[2];
    cfCamVar_0p07f_alt2 = cfCamTuneRatesB[idx2];
    cfCamVar_0p3f = 0.045f;
    cfCamVar_0p3f_alt2 = 0.045f;
    cfCamVar_0p65f = 0.65f;
    const Class_80296898* inst2 = Class_80296898::getInstance();
    cfCamVar_0p13f = cfCamTuneRatesC[inst2->mSlotFlags[4]];
    cfCam_reloadDefaults(arg1, arg2);
}
// .data float lookup tables, defined after their first users (retail
// addresses each table with its own lis/addi pair). C linkage
// comes from the CfCam.hpp declarations.
// name-guess: cfCamTuneRatesA/B/C (no JP symbol at these addresses)
float cfCamTuneRatesA[5] = { 0.1f, 0.08f, 0.06f, 0.045f, 0.03f };
float cfCamTuneRatesB[5] = { 0.07f, 0.05f, 0.03f, 0.02f, 0.01f };
float cfCamTuneRatesC[5] = { 0.27f, 0.2f, 0.13f, 0.1f, 0.07f };

// cfCam_isVecNear0: zero-vector test - true when every component magnitude is
// within the shared 0x8066A208 epsilon. Two-stage boolean structure mirrors
// retail (|x|,|y| checked first, then |z| behind a temp flag).
// -inline noauto keeps the retail `bl cfCam_isVecNear0` inside cfCam_pickFollowAim.
extern "C" int cfCam_isVecNear0(const ml::CVec3* v) {
    int result = 0;
    int temp = 0;
    if (ml::math::abs(v->x) <= ml::epsilon && ml::math::abs(v->y) <= ml::epsilon) {
        temp = 1;
    }
    if (temp != 0 && ml::math::abs(v->z) <= ml::epsilon) {
        result = 1;
    }
    return result;
}
// cfCam_absFloat: |*self| (single-precision abs of a float). Callers keep a real
// `bl` because the unit is built with -inline noauto (retail never auto-inlines).
float cfCam_absFloat(const f32* p) {
    double x = *p;
    x = __fabs(x);
    return (float)x;
}
extern "C" float cfCam_vecLength(const ml::CVec3* v) {
    return PSVECMag(*v);
}
// cfCam_sineBlend: ease-out blend factor. Past 0.75 the input is mapped to
// 1 - (x - 0.75) / 0.25, clamped into [0,1] and fed through sin(pi/2 * phase);
// below that the factor stays 1. With arg set, a factor above 0.1 is truncated
// to a multiple of 0.01.
float cfCam_sineBlend(int arg, float angle) {
    f32 x = angle - 0.75f;
    f32 v = 1.0f;
    if (x > 0.0f) {
        f32 t = 1.0f - x / 0.25f;
        t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
        v = ml::math::sin(t * ml::halfpi);
        if (arg != 0 && v > 0.1f) {
            f32 m = fmod(v, 0.01f);
            if (v >= 0.0f) {
                v -= m;
            } else {
                v += m;
            }
        }
    }
    return v;
}
// Retail cfCam_setClear04: set/clear the shared flag word at +4.
void cf::CfCam::setFlag(u32 mask, int on) {
    if (on != 0)
        field_0x04 |= mask;
    else
        field_0x04 &= ~mask;
}
// cfCam_andcUnk04: clear the flag word at +4 (retail: lwz/andc/stw +0x4(r3)).
void cf::CfCam::clearFlag(int mask) {
    field_0x04 &= ~static_cast<unsigned int>(mask);
}


cf::CfCamFollow::CfCamFollow(cf::CfObject* arg1, CScnItemCamera* arg2) : CfCam(arg2) {
    __ct__Q22ml5CVec3Fv(&mTarget);
    __ct__Q22ml5CVec3Ffff(&mEye, 0.0f, 0.0f, 0.0f);
    __ct__Q22ml5CVec3Ffff(&field_0x34, 0.0f, 0.0f, 0.0f);
    __ct__Q22ml5CVec3Fv(&field_0x40);
    __ct__Q22ml5CVec3Fv(&field_0x4C);
    __ct__Q22ml5CVec3Fv(&field_0x58);
    __ct__Q22ml5CVec3Ffff(&field_0x64, 0.0f, 0.0f, 0.0f);
    cfCam_nopBef8(mHistory);
    cfCam_nopCtorSlot(unk130);

    unk164 = arg1;

    __ct__Q22ml5CVec3Fv(&mRotA);
    __ct__Q22ml5CVec3Fv(&mRotB);
    __ct__Q22ml5CVec3Ffff(&field_0x180, 0.0f, 0.0f, 0.0f);
    __ct__Q22ml5CVec3Ffff(&field_0x18C, 0.0f, 0.0f, 0.0f);
    __ct__Q22ml5CVec3Fv(&field_0x198);
    __ct__Q22ml5CVec3Fv(&field_0x1A4);
    __ct__Q22ml5CVec3Fv(&field_0x1B0);
    __ct__Q22ml5CVec3Fv(&field_0x1BC);
    __ct__Q22ml5CVec3Ffff(&field_0x1C8, 0.0f, 0.0f, 0.0f);
    cfCam_storeZeroU32(&unk1D4);
    cfCam_storeZeroU16(&unk1D8);

    unk1DC = 0.0f;
    unk1E0 = cfCamVar_40p0f;
    unk1E4 = 0.0f;
    unk1E8 = 0.0f;
    unk1EC = 0.0f;
    unk1F0 = 0.0f;
    unk1F4 = 0.0f;
    unk1F8 = 0.0f;
    unk1FC = 8.0f;
    unk200 = 0.0f;
    unk204 = 0.1f;
    unk21C = 0.0f;
    unk220 = 0.0f;
    unk224 = 0.0f;
    unk228 = 0.4f;
    unk234 = 0.0f;
    unk238 = 0.0f;
    unk24C = 0;
    unk252 = 0;
    unk254 = 0;
    unk256 = 0;
    unk258 = 0;

    cfCamActiveInstance = this;
    mScnCamera = arg2;

    cfCam_zeroVec3(&mLookatSrc);
    cfCam_zeroVec3(&field_0x1A4);
    cfCam_zeroVec3(&field_0x1B0);
    cfCam_zeroVec3(&field_0x1BC);
    zeroUnk04();
    memset(cfCam_vec3AtIndex(mHistory, 0), 0, 0xC0);

    unk250 = 0;
    unk22C = 1.0f;
    unk230 = 1.0f;

    // Real virtual calls: MWCC loads the vtable into r12 (lwz r12, 0(r29);
    // lwz r12, slot(r12)) right before each bctrl, matching retail's epilogue.
    setType(1);
    resetCamConsts();

}
// cf::CfCam base ctor: zeroes the flag word and keeps the scene camera.
cf::CfCam::CfCam(CScnItemCamera* camera) {
    field_0x04 = 0;
    mCamera = camera;
}
// cf::CfCam dtor: empty body - MWCC still emits the null-check + delete-flag
// machinery (cmpwi r3,0 / cmpwi r4,0; ble / bl __dl__FPv).
// -inline noauto keeps the dtor a real symbol so CfCamFollow's dtor emits the
// retail `bl __dt__Q22cf5CfCamFv` instead of inlining the empty body.
cf::CfCam::~CfCam() {}
extern "C" void cfCam_nopCtorSlot(nw4r::math::MTX34* mtx) {}
// Copy ml::CVec3::zero into a caller-provided CVec3 (retail: lwzu+lwz/stw
// struct-copy triple from the static zero vector). -inline noauto keeps the bl.
extern "C" void cfCam_zeroVec3(ml::CVec3* vec) {
    *vec = ml::CVec3::zero;
}
void cf::CfCamFollow::zeroUnk04() {
    field_0x04 = 0;
}
void cf::CfCam::setType(int type) { mType = type; }
void cfCam_nopBef8(Vec* hist) {}
void cfCam_storeZeroU32(u32* p) { *p = 0; }
void cfCam_storeZeroU16(u16* p) { *p = 0; }
// Return a pointer to element `index` of a stride-12 (Vec3) array at `self`.
// -inline noauto keeps the retail `bl cfCam_vec3AtIndex` at call sites.
Vec* cfCam_vec3AtIndex(Vec* hist, int index) {
    return hist + index;
}
// cf::CfCamFollow dtor: restores the follow-camera vtable, saves the last
// follow distance into the shared vec3 when a pad is still attached, clears
// the global active-camera pointer; base dtor + delete machinery follows.
cf::CfCamFollow::~CfCamFollow() {
    if (this->getType() == 1 && this->testFlag(0x4000) != 0) {
        cfCamFollowRelativePos.x = unk1F8;
    }
    cfCamActiveInstance = 0;
}
u32 cf::CfCam::getType() { return mType; }
// Retail cfCam_testUnk04M: boolean-test the +4 flag word against a mask.
int cf::CfCam::testFlag(int mask) {
    return (field_0x04 & static_cast<u32>(mask)) != 0 ? 1 : 0;
}
// resetCamConsts: reset the camera constants block - refreshes the shared
// direction vec3 (0x80570A20 -> 0x80570A2C), stores the tuning constants into
// the .sdata globals, claims the 0x4 / 0x8 / 0x2000000 flags, reinitializes the
// selection tables (cfCam_initCamConsts) and resets the object through vtable slot
// 0xC.
void cf::CfCamFollow::resetCamConsts() {
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&cfCamTuneScaledVec, &sCameraDefaults);
    cfCamVar_0p07f = 0.07f;
    cfCamVar_0p07f_alt2 = 0.07f;
    cfCamVar_0p3f = 0.3f;
    cfCamVar_0p3f_alt2 = 0.3f;
    cfCamVar_0p65f = 0.65f;
    cfCamVar_7p5f = 7.5f;
    cfCamVar_40p0f = 40.0f;
    cfCamTuneScratch5 = 0.0f;
    cfCamVar_0p5f = 0.5f;
    sCamGroundProbeOffsetY = 0.5f;
    cfCamVar_1p0f = 1.0f;
    cfCamVar_8p0f = 8.0f;
    cfCamVar_2p0f = 2.0f;
    cfCamVar_20p0f = 20.0f;
    cfCamVar_20p0f_alt2 = 20.0f;
    cfCamVar_0p25f = 0.25f;
    cfCamVar_24p0f = 24.0f;
    cfCamVar_0p5f_alt3 = 0.5f;
    cfCamVar_4 = 4;
    cfCamVar_0p3f_alt3 = 0.3f;
    cfCamVar_0p25f_alt2 = 0.25f;
    cfCamVar_12p0f = 12.0f;
    cfCamVar_18p0f = 18.0f;
    cfCamVar_30p0f = 30.0f;
    cfCamVar_20p0f_alt3 = 20.0f;
    cfCamVar_30p0f_alt2 = 30.0f;
    cfCamVar_45p0f = 45.0f;
    cfCamVar_0p13f = 0.13f;
    cfCamVar_30p0f_alt3 = 30.0f;
    this->setFlag(0x4, 1);
    this->setFlag(0x8, 1);
    cfCam_initCamConsts(cfCamVar_1, 0);
    this->setFlag(0x2000000, 1);
    resetCamEntry(0);
}
// setTarget: stash the parent handle at +0x164, then - when a handle is
// present and the sibling check cfCam_bit1At0x64 accepts it - run the global
// 0x80661BA4 state routine.
void cf::CfCamFollow::setTarget(cf::CfObject* arg) {
    unk164 = arg;
    if (arg != 0 && arg->getBit1_64() != 0) {
        cfCam_reloadDefaults(cfCamVar_1, 0);
    }
}
// Retail cfCam_bit1At0x64: return bit 1 of the word at +100.
int cf::CfObject::getBit1_64() {
    return (unk64 >> 1) & 1;
}
// Store the follow distance into both the shared global and the object field.
void cf::CfCamFollow::setFov(f32 value) {
    cfCamVar_40p0f = value;
    unk1E0 = value;
}
void cf::CfCamFollow::nopC1C8() {
    setClear1D4(0x800, 0);
    setClear1D4(0x1000, 0);
    if (unk164 == 0) {
        return;
    }
    ml::CVec3 pos;
    ml::CVec3 prev;
    ml::CVec3 cur;
    ml::CVec3 delta;
    __ct__Q22ml5CVec3FRCQ22ml5CVec3(&pos, unk164->CfObject_getPosVector());
    const ml::CMat34* mtx = unk164->CfObject_getSubPosWord();
    cf::CActParamAnimGame* child = static_cast<cf::CfObjectMove*>(unk164)->getAnimTarget();
    int flag = 0;
    if (child != 0 && child->testBit0530() != 0) {
        flag = 1;
    }
    setClear1D4(0x400, flag);
    if (child != 0) {
        int busy = 0;
        if (child->testBitsC530() != 0 || child->testBits30530() != 0) {
            busy = 1;
        }
        if (busy == 0 && this->testFollowFlag(0xC00000) == 0 &&
            child->testBit0530() != 0) {
            setClear1D4(0x800000, 1);
            this->setFlag(0x2000, 1);
            unk252 = 15;
            ml::CVec3 trans1;
            ml::CVec3 trans2;
            __ct__Q22ml5CVec3FRCQ22ml5CVec3(&prev, mtx != 0 ? (cfCam_mtxGetTrans(&trans1.x, mtx->m[0]), &trans1)
                                      : &field_0x1A4);
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x1A4,
                          mtx != 0 ? (cfCam_mtxGetTrans(&trans2.x, mtx->m[0]), &trans2) : &pos);
            field_0x1B0.x = field_0x1A4.x - pos.x;
            field_0x1B0.z = field_0x1A4.z - pos.z;
            field_0x1B0.y = field_0x1A4.y - pos.y;
            unk1EC = field_0x1B0.y;
        }
    }
    if (child != 0 && (child->testBitsC530() != 0 || child->testBits30530() != 0)) {
        ml::CVec3 trans3;
        __ct__Q22ml5CVec3FRCQ22ml5CVec3(&cur, mtx != 0 ? (cfCam_mtxGetTrans(&trans3.x, mtx->m[0]), &trans3)
                                 : &field_0x1A4);
        __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&delta.x, &cur.x, &field_0x1A4.x);
        if (child->testBits30530() != 0) {
            ml::CVec3 sum1;
            ml::CVec3 diff1;
            field_0x1B0.x *= 0.8f;
            field_0x1B0.z *= 0.8f;
            field_0x1B0.y += 0.1f * (unk1EC - field_0x1B0.y);
            __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&diff1.x, &field_0x1A4.x, &field_0x1B0.x);
            cfCam_psAddVec3(&sum1,
                            &diff1,
                            &delta);
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x1BC, &sum1);
        } else {
            ml::CVec3 sum2;
            ml::CVec3 diff2;
            __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&diff2.x, &field_0x1A4.x, &field_0x1B0.x);
            cfCam_psAddVec3(&sum2,
                            &diff2,
                            &delta);
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x1BC, &sum2);
        }
        if (this->testFollowFlag(0x2000) == 0 &&
            child->testBitsC530() != 0) {
            this->setFlag(0x2000, 1);
            setClear1D4(0x400000, 1);
            unk252 = 15;
        } else if (this->testFollowFlag(0x1000) == 0 &&
                   child->testBits30530() != 0) {
            this->setFlag(0x1000, 1);
        }
        setClear1D4(0x2000, 1);
        setClear1D4(0x800, child->testBitsC530());
        setClear1D4(0x1000, child->testBits30530());
    } else {
        ml::CVec3 trans4;
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x1A4,
                      mtx != 0 ? (cfCam_mtxGetTrans(&trans4.x, mtx->m[0]), &trans4) : &pos);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x1BC, &pos);
        if (this->testFollowFlag(0x400) != 0) {
            field_0x1B0.x = field_0x1A4.x - pos.x;
            field_0x1B0.z = field_0x1A4.z - pos.z;
            field_0x1B0.y = field_0x1A4.y - pos.y;
            setClear1D4(0x400000, 1);
        } else {
            ml::CVec3 diff3;
            __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&diff3.x, &field_0x1A4.x, &pos.x);
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x1B0, &diff3);
            unk1EC = field_0x1B0.y;
            andcUnk1D4(0x800000);
            andcUnk1D4(0x400000);
        }
        andcUnk1D4(0x2000);
    }
}
// Retail CfCamFollow::setClear1D4: set/clear the 0x1D4 flag word by flag argument.
void cf::CfCamFollow::setClear1D4(u32 mask, int flag) {
    if (flag != 0)
        unk1D4 |= mask;
    else
        unk1D4 &= ~mask;
}
cf::CActParamAnimGame* cf::CfObjectMove::getAnimTarget() { return mTarget[0]; }
int cf::CActParamAnimGame::testBit0530() { return field530 & 1; }
int cf::CActParamAnimGame::testBitsC530() {
    unsigned short v = field530;
    return (v & 0xC) != 0;
}
int cf::CActParamAnimGame::testBits30530() {
    unsigned short v = field530;
    return (v & 0x30) != 0;
}
// Retail cfCam_maskUnk1D4: test the 0x1D4 flag word against a mask.
int cf::CfCamFollow::testFollowFlag(int mask) {
    return (unk1D4 & static_cast<u32>(mask)) != 0 ? 1 : 0;
}
// cfCam_mtxGetTrans: copy the translation column of a 3x4 matrix (row-major) into a vec3.
// Declare x/y/z first (FPR coloring x->f0, y->f1, z->f2), assign in reverse
// (loads descend), store forward (stores ascend) - MWCC_CASES §10158 shape.
void cfCam_mtxGetTrans(float* dst, const float* src) {
    float x, y, z;
    z = src[11];
    y = src[7];
    x = src[3];
    dst[0] = x;
    dst[1] = y;
    dst[2] = z;
}
// Retail CfCamFollow::andcUnk1D4: clear bits of the 0x1D4 flag word.
void cf::CfCamFollow::andcUnk1D4(u32 mask) {
    unk1D4 &= ~mask;
}
// cfCam_getFollowSrc: follow-camera source-vector derivation. When the follow
// target handle at +0x164 is present (and passes the lookupWorkAtAddr /
// func_800BBC0C liveness probes) the vtable-slot-0xAC aim vector is copied
// into local_2c (overridden by self+0x1BC when the 0x2000 flag is set and
// cfCam_loadUnkC4 reports a child), then offset by cfCamTuneScaledVec. A probe
// point is built 0x806662F8 ahead and collision-tested (mask 0x4); on a hit
// a height clamp (lbl_eu_8066631C) lifts the camera and the 0x800 flag is
// set, else a second probe at +0x80666320 runs when the child exists. The
// 0x2 flag is set with the hit bit and the result vector is copied out.
void cfCam_getFollowSrc(ml::CVec3* out, cf::CfCamFollow* cam) {
    if (cam->unk164 != 0) {
        if (lookupWorkAtAddr(cam->unk164) == 0) {
            cam->unk164 = 0;
            __ct__Q22ml5CVec3FRCQ22ml5CVec3(out, &cam->mLookatSrc);
            return;
        }
        if (func_800BBC0C(cam->unk164) == 0) {
            cam->unk164 = 0;
            __ct__Q22ml5CVec3FRCQ22ml5CVec3(out, &cam->mLookatSrc);
            return;
        }
        ml::CVec3 local_2c;
    ml::CVec3 local_20;
    ml::CVec3 local_14;
    ml::CVec3 local_8;
    __ct__Q22ml5CVec3FRCQ22ml5CVec3(&local_2c, cam->unk164->CfObject_getPosVector());
    cf::CActParamAnimGame* f = static_cast<cf::CfObjectMove*>(cam->unk164)->getAnimTarget();
    if (f != 0 && cam->testFollowFlag(0x2000) != 0) {
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&local_2c, &cam->field_0x1BC);
    }
    __apl__Q22ml5CVec3FRCQ22ml5CVec3(&local_2c.x, &cfCamTuneScaledVec.x);
    int flag = 0;
    __ct__Q22ml5CVec3Fv(&local_20);
    __ct__Q22ml5CVec3Fv(&local_14);
    __ct__Q22ml5CVec3FRCQ22ml5CVec3(&local_8, &local_2c);
    local_8.y += 0.3f;
    if (ScnRes_SegQueryForward_E348(cam->unk164->CfObject_getPosVector(), &local_8, 0,
                      0x40000, 0) != 0) {
        ScnRes_CopyEntryHead(&local_20, 0);
        f32 h = 0.52f + local_20.y;
        if (local_2c.y < h) {
            local_2c.y = h;
            if (cf::CfGameManager::getNullPtrC(8) != 0) {
                CmText_VariadicNoop(0x140, 0x70, "CROSS WATER");
            }
            cam->setClear1D4(0x8000000, 1);
            flag = 1;
        }
    } else if (f != 0) {
        if (f->getBit1_4EC() != 0 || cam->testFollowFlag(0x40000) != 0) {
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&local_8, cam->unk164->CfObject_getPosVector());
            local_8.y += 6.0f;
            if (ScnRes_SegQueryForward_E348(cam->unk164->CfObject_getPosVector(), &local_8,
                              0, 0x40000, 0) != 0) {
                ScnRes_CopyEntryHead(&local_20, 0);
                f32 h = 0.52f + local_20.y;
                if (local_2c.y <= h) {
                    local_2c.y = h;
                    if (cf::CfGameManager::getNullPtrC(8) != 0) {
                        CmText_VariadicNoop(0x140, 0x70, "WATER AT");
                    }
                    flag = 1;
                }
            }
        }
    }
        cam->setClear1D4(0x20000, flag);
        __ct__Q22ml5CVec3FRCQ22ml5CVec3(out, &local_2c);
    } else {
        __ct__Q22ml5CVec3FRCQ22ml5CVec3(out, &cam->mLookatSrc);
    }
}
// Bit 1 of the 0x4EC flag word (same raw-offset form as its getBit2x_4EC siblings).
unsigned int cf::CActParamAnimGame::getBit1_4EC() const {
    return (field4EC >> 1) & 1;
}
// updateFollowPos: follow-cam position update. When the follow target handle
// (+0x164) reports 0 from its vtable slot 0x74, re-arm the 0x40 camera flag.
// cfCam_getFollowSrc derives a source vector, cfCam_offsetFromDir transforms it, the
// result is fanned out to the +0x28/+0x34/+0x1C vec3 slots (CVec3::operator=
// returns its dst, feeding the next copy), and the +0x20 heading float
// accumulates the +0x1DC follow distance.
void cf::CfCamFollow::updateFollowPos(const ml::CVec3* arg2, float f1) {
    if (unk164 != 0) {
        if (unk164->CfObject_isMoveActiveNow() == 0) {
            this->setFlag(0x40, 1);
        }
    }
    ml::CVec3 local2;
    ml::CVec3 local1;
    cfCam_getFollowSrc(&local1, this);
    cfCam_offsetFromDir(&local2, this, &local1, arg2, f1);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&mTarget,
                  __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x34, __as__Q22ml5CVec3FRCQ22ml5CVec3(&mEye, &local2)));
    mTarget.y += unk1DC;
}
// cfCam_prepFollowVec: follow-cam vector prep. Reads the follow target handle at
// +0x164; when present, its vtable slot 0xCC supplies a float (else 0). arg4
// selects ml::math::degToRad(cfCamVar_7p5f) vs the shared camera-relative vec3's
// x; the CVec3(x, y, z) ctor packs (s, f, 0) into a temp vec3 passed to cfCam_offsetFromDir
// along with the first three args.
void cfCam_prepFollowVec(ml::CVec3* arg1, cf::CfCamFollow* cam, ml::CVec3* arg3, int arg4) {
    // Both arms leave the scale in f1, then one fmr into the callee-saved
    // slot (retail: call/lfs → fmr f31,f1). Assigning inside each arm lets
    // MWCC fmr on the call path and lfs-f31 on the null path.
    f32 headAngle;
    if (cam->unk164 != 0) {
        headAngle = cam->unk164->CfObject_getMoveHeadAngle();
    } else {
        headAngle = 0.0f;
    }
    f32 f = headAngle;
    f32 s;
    if (arg4 != 0) {
        s = degToRad__Q22ml4mathFf(cfCamVar_7p5f);
    } else {
        s = cfCamFollowRelativePos.x;
    }
    ml::CVec3 local;
    __ct__Q22ml5CVec3Ffff(&local, s, f, 0.0f);
    cfCam_offsetFromDir(arg1, cam, arg3, &local, cfCamVar_8p0f);
}
// Store the shared follow-distance float into *out, then re-init the global
// camera-relative position vec3.
void cfCam_pullFollowD(ml::CVec3* pos, f32* out) {
    *out = cfCamFollowDistance;
    __as__Q22ml5CVec3FRCQ22ml5CVec3(pos, &cfCamFollowRelativePos);
}
// cfCam_storeFollowD: store the follow distance into both .sbss mirrors and the
// first component of the shared camera-relative position into both .bss vec3s.
void cfCam_storeFollowD(const ml::CVec3* v, f32 f) {
    float x = v->x;
    cfCamFollowDistanceMirror = f;
    cfCamFollowDistance = f;
    cfCamFollowRelativePosMirror.x = x;
    cfCamFollowRelativePos.x = x;
}
void cfCam_seedFollowD() {
    cfCamFollowDistanceMirror = cfCamVar_8p0f;
    cfCamFollowDistance = cfCamVar_8p0f;
    f32 s = degToRad__Q22ml4mathFf(cfCamVar_7p5f);
    cfCamFollowRelativePosMirror.x = s;
    cfCamFollowRelativePos.x = s;
}
// cfCam_syncFollowD: copy the shared follow-distance float into the .sbss mirror,
// then re-init the first component of the global camera-relative vec3.
void cfCam_syncFollowD() {
    cfCamFollowDistanceMirror = cfCamFollowDistance;
    cfCamFollowRelativePosMirror.x = cfCamFollowRelativePos.x;
}
void cf::CfCamFollow::resetCamEntry(int flag) {
    unk1F0 = 0.0f;
    unk1F4 = 0.0f;
    cfCam_zeroVec3(&field_0x1C8);
    unk254 = 0xF;
    unk248 = 0.0f;
    unk238 = 0.0f;
    unk256 = 0;
    unk220 = 0.0f;
    unk228 = 0.4f;
    unk258 = 0;
    cfCam_zeroVec3(&field_0x1B0);
    ml::CVec3 src;
    cfCam_getFollowSrc(&src, this);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x1A4,
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x1BC,
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x40,
                __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x4C,
                    __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x64, __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x58, &src))))));
    initFollowState(&field_0x1BC);
    if (flag != 0) {
        field_0x180.x = degToRad__Q22ml4mathFf(cfCamVar_7p5f);
    } else {
        field_0x180.x = cfCamFollowRelativePos.x;
    }
    unk1F8 = field_0x180.x;
    ml::CVec3 pos;
    cfCam_prepFollowVec(&pos, this, &field_0x4C, flag);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&mTarget, __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x34, __as__Q22ml5CVec3FRCQ22ml5CVec3(&mEye, &pos)));
    mTarget.y += unk1DC;
    f32 dist;
    if (flag != 0) {
        dist = cfCamVar_8p0f;
    } else {
        dist = cfCamFollowDistance;
    }
    unk23C = unk244 = dist;
    unk1FC = unk23C;
    unk240 = 0.0f;
    unk218 = 0.0f;
    unk214 = 0;
    unk252 = 0;
    zero1D4Word();
    this->clearFlag(0x30F88020);
}
// Retail CfCamFollow::zero1D4Word: zero the 0x1D4 flag word.
void cf::CfCamFollow::zero1D4Word() {
    unk1D4 = 0;
}
// CfCamFollow::frameUpdate: follow-camera per-frame update (retail 0x8006CE24). Picks a
// desired camera position based on the mode flags (cutscene source / stick
// aim / follow-target heading), then recomputes yaw/pitch state, blend speed
// and the decay/zoom flags from the resulting vectors.
void cf::CfCamFollow::frameUpdate(ml::CVec3* arg, int a, int b, int c, int d, int e) {
    if (this->getFlagBit31() == 0) {
        return;
    }
    if (this->testFlag(0x800) != 0) {
        return;
    }
    ml::CVec3 pos;
    ml::CVec3 oldAim;
    ml::CVec3 newEye;
    ml::CVec3 eventAngles;
    ml::CVec3 headAngles;
    ml::CVec3 yawAngles;
    ml::CVec3 moveAngles;
    ml::CVec3 newAim;
    ml::CVec3 eventEye;
    ml::CVec3 followEye;
    ml::CVec3 headEye;
    ml::CVec3 yawEye;
    ml::CVec3 targetEye;
    ml::CVec3 moveEye;
    f32 headPitch;
    f32 headYaw;
    f32 yawPitch;
    f32 yawYaw;
    f32 pitchDiff;
    f32 distDiff;
    __ct__Q22ml5CVec3FRCQ22ml5CVec3(&pos,
                  arg);
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&oldAim.x, &mEye.x,
                  &pos.x);
    f32 scale = cfCamVar_8p0f;
    int keepEye = 0;
    __ct__Q22ml5CVec3Fv(&newEye);
    if (e != 0) {
        // Scripted/cutscene camera: derive the position from the blended
        // heading pair snapshot and override the zoom scale with unk1FC.
        scale = this->unk1FC;
        c = 1;
        __ct__Q22ml5CVec3Ffff(&eventAngles, unk1F8, field_0x180.y, 0.0f);
        cfCam_offsetFromDir(&eventEye, this, arg, &eventAngles, scale);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&newEye, &eventEye);
        newEye.x = mEye.x;
        newEye.z = mEye.z;
    } else if (a != 0 && d != 0) {
        // Stick-aim + follow-target: full heading update path.
        cfCam_prepFollowVec(&followEye, this, arg, 1);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&newEye, &followEye);
        if (this->testFlag(0x4000) != 0 && this->testFollowFlag(0x20000000) != 0) {
            this->updateHead(arg, &headPitch, &headYaw, 1, cfCamVar_8p0f);
            unk1F0 = headPitch;
            unk1F4 = wrapAnglePi(headYaw);
            __ct__Q22ml5CVec3Ffff(&headAngles, headPitch, headYaw, 0.0f);
            cfCam_offsetFromDir(&headEye, this, arg, &headAngles, unk23C);
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&newEye, &headEye);
        } else if (this->testFlag(0x4000) != 0) {
            this->updateYaw(arg, &yawPitch, &yawYaw, 1, cfCamVar_8p0f);
            unk1F0 = yawPitch;
            unk1F4 = wrapAnglePi(yawYaw);
            __ct__Q22ml5CVec3Ffff(&yawAngles, yawPitch, yawYaw, 0.0f);
            cfCam_offsetFromDir(&yawEye, this, arg, &yawAngles, unk23C);
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&newEye, &yawEye);
        }
    } else if (a != 0) {
        cfCam_prepFollowVec(&targetEye, this, arg, 1);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&newEye, &targetEye);
        newEye.x = mEye.x;
        newEye.z = mEye.z;
        keepEye = 1;
    } else if (d != 0) {
        // Follow-target only: aim vector comes from the target's vtable
        // slot 0xCC scale accessor; fall back to zero when absent.
        __ct__Q22ml5CVec3Ffff(
            &moveAngles.x, field_0x180.x,
            unk164 != 0
                ? unk164->CfObject_getMoveHeadAngle()
                : 0.0f,
            0.0f);
        cfCam_offsetFromDir(&moveEye, this, arg, &moveAngles, unk244);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&newEye, &moveEye);
    }
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&newAim.x, &newEye.x, &pos.x);
    mRotA.x =
        cfCam_pitchFromVec((const ml::CVec3*)(&oldAim));
    mRotA.y =
        cfCam_yawFromVec((const ml::CVec3*)&oldAim);
    mRotA.z = 0.0f;
    mRotB.x =
        cfCam_pitchFromVec((const ml::CVec3*)(&newAim));
    mRotB.y =
        cfCam_yawFromVec((const ml::CVec3*)&newAim);
    mRotB.z = 0.0f;
    CScnItemCamera* camera = cfCam_getScnParent(mScnCamera)->findCamera(0);
    unk210 = camera != 0 ? cfCam_getScnFovY(camera) : cfCamVar_40p0f;
    VecMath_NormalizeInPlace(&oldAim);
    VecMath_NormalizeInPlace(&newAim);
    f32 dot = dot__Q22ml5CVec3FRCQ22ml5CVec3RCQ22ml5CVec3(&oldAim.x, &newAim.x);
    f32 t = cfCam_acosF32(
        static_cast<double>((1.0f + dot) * 0.5f));
    t = cfCam_mulSda2Const(t);
    if (t != t) {
        t = 0.0f; // NaN guard
    }
    f32 blend =
        cfCamVar_12p0f + t * (cfCamVar_18p0f - cfCamVar_12p0f) / 90.0f;
    if (blend < 1.0f) {
        blend = cfCamVar_12p0f / 2.0f;
    }
    if (keepEye) {
        blend = 4.0f;
    } else if (this->testFlag(0x4000) != 0) {
        f32 range = 12.0f;
        blend = 4.0f + t * range / 90.0f;
        if (blend < 1.0f) {
            blend = 4.0f;
        }
    } else if (e != 0) {
        pitchDiff = unk1F8 - field_0x180.x;
        t = cfCam_absFloat(&pitchDiff);
        f32 ratio = t / degToRad__Q22ml4mathFf(4.0f);
        blend = ratio < 4.0f ? 4.0f : (ratio > 20.0f ? 20.0f : ratio);
    }
    unk204 = 1.0f / blend;
    if (t <= ml::epsilon) {
        unk204 = 0.5f;
    }
    if (b != 0) {
        if (cfCam_absFloat(&unk21C) > ml::epsilon) {
            this->setFlag(0x1000, 1);
        }
    }
    unk218 = 0.0f;
    if (c != 0) {
        unk208 = unk23C;
        unk20C = scale;
        distDiff = unk23C - scale;
        if (cfCam_absFloat(&distDiff) > ml::epsilon) {
            this->setFlag(0x400, 1);
            unk218 = unk23C - scale;
        }
    }
    unk200 = 0.0f;
    unk238 = 0.0f;
    this->setFlagBit9();
}
int cf::CfCam::getFlagBit31() {
    return (field_0x04 >> 31) & 1;
}
// cfCam_pitchFromVec: spherical azimuth - atan2(y, sqrt(x^2+z^2)) scaled by the
// same fixed FIdx factor as cfCam_yawFromVec. MWCC computes the fmadds addend
// (z*z) first, so the sum is written x*x + z*z to get the retail load order
// (z at +8 before x at +0).
float cfCam_pitchFromVec(const ml::CVec3* v) {
    return nw4r::math::Atan2FIdx(v->y, (float)sqrt((double)(v->x * v->x + v->z * v->z))) *
           0.024543693f;
}
// cfCam_yawFromVec: yaw from the x/z components of a vector, scaled by a fixed
// lookup-index factor (nw4r Atan2FIdx returns FIdx units). z is read first so
// MWCC colors it to f2 and loads it before f1 (retail load order).
float cfCam_yawFromVec(const ml::CVec3* v) {
    float z = v->z;
    float x = v->x;
    return nw4r::math::Atan2FIdx(x, z) * 0.024543693f;
}
// More tiny accessors (retail thunks).
CScn* cfCam_getScnParent(CScnItem* item) { return item->mParent; }
f32 cfCam_getScnFovY(CScnItemCamera* cam) { return cam->mFovY; }
// Retail cfCam_mulSda2Const: multiply by the .sda2 constant at ml::rad2deg.
f32 cfCam_mulSda2Const(f32 x) { return x * ml::rad2deg; }
// cfCam_acosF32: acos wrapper; retail converts the double result back to f32.
float cfCam_acosF32(float x) {
    return (float)acos(x);
}
// Retail cfCam_setBit9_04: set bit 0x200 in the +4 word.
void cf::CfCam::setFlagBit9() {
    field_0x04 |= 0x200;
}
// cfCam_recomputeEyeTarget: follow-camera state recompute from a new eye/target pair.
// Builds two direction vectors (target-eye through the normalized mid vector
// and the follow-cam source), stores the yaw/pitch/magnitude fields, then
// derives the angular speed (unk204) and resets the 0x800 flag.
void cf::CfCamFollow::recomputeEyeTarget(const ml::CVec3* argA, const ml::CVec3* argB, f32 dist, int argC, int modeA, int modeB) {
    if (this->getFlagBit31() == 0) {
        return;
    }
    // Declared so MWCC's reverse-order stack slot assignment yields the
    // retail layout l8 < l14 < l20 < l2c < l38 < l44.
    ml::CVec3 l44;
    ml::CVec3 l38;
    ml::CVec3 l2c;
    ml::CVec3 l20;
    ml::CVec3 l14;
    ml::CVec3 l8;
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&l44.x, &argA->x,
                  &argB->x);
    cfCamFollowRelativePos.x = field_0x180.x;
    cfCam_getFollowSrc(&l38, this);
    const ml::CVec3* mid;
    if (argC != 0) {
        cfCam_prepFollowVec(&l14, this, &l38, 0);
        mid = &l14;
    } else {
        cfCam_buildOffset(&l8, this, &l38,
                      &field_0x180,
                      unk244);
        mid = &l8;
    }
    __ct__Q22ml5CVec3FRCQ22ml5CVec3(&l2c, mid);
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&l20.x, &l2c.x, &l38.x);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x198, argB);
    if (modeA == 0) {
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&l44, &l20);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x198, &l38);
    }
    // Store each result immediately: retail keeps no float live across these
    // calls except dist (f31), so batching temporaries would force extra
    // callee-saved fpr saves.
    mRotA.x = cfCam_pitchFromVec((const ml::CVec3*)(&l44));
    mRotA.y = cfCam_yawFromVec((&l44));
    mRotA.z = 0.0f;
    mRotB.x = cfCam_pitchFromVec((const ml::CVec3*)(&l20));
    mRotB.y = cfCam_yawFromVec((&l20));
    mRotB.z = 0.0f;
    unk208 = cfCam_vecLength(&l44);
    unk20C = cfCam_vecLength(&l20);
    unk210 = dist;
    VecMath_NormalizeInPlace(&l44);
    VecMath_NormalizeInPlace(&l20);
    f32 dot = dot__Q22ml5CVec3FRCQ22ml5CVec3RCQ22ml5CVec3(&l44.x, &l20.x);
    f32 t = cfCam_acosF32(static_cast<double>((1.0f + dot) * 0.5f));
    t = cfCam_mulSda2Const(t);
    if (t != t) {
        t = 0.0f; // NaN guard
    }
    f32 blend =
        cfCamVar_12p0f + t * (cfCamVar_18p0f - cfCamVar_12p0f) / 90.0f;
    if (blend < 1.0f) {
        blend = cfCamVar_12p0f;
    }
    f32 denom = blend;
    if (modeB != 0) {
        denom = static_cast<f32>(modeB); // s32->f32 idiom emits retail xoris path
    }
    if (modeA == 0) {
        denom = 1.0f;
    }
    unk204 = 1.0f / denom;
    if (modeA == 0) {
        unk204 = 1.0f;
    } else if (t <= ml::epsilon) {
        unk204 = 0.5f;
    }
    unk200 = 0.0f;
    unk238 = 0.0f;
    this->setFlag(0x800, 1);
}
// cfCam_multMtxVec: transform src by mtx into a stack temp, then copy the result
// out component-wise (lfs/stfs triple, f0 reused).
extern "C" void cfCam_multMtxVec(ml::CVec3* dst, const Mtx mtx, const ml::CVec3* src) {
    Vec tmp;
    PSMTXMultVec(mtx, *src, &tmp);
    dst->x = tmp.x;
    dst->y = tmp.y;
    dst->z = tmp.z;
}
ml::CMat34* cfCam_getScnLocalMat(CScnItemCamera* cam) { return &cam->mTransform.mLocalMat; }
// cfCam_padAbsent: remote-pad availability query; forwards the controller id to
// the pad-state check and returns whether it reported "not present" (== 0).
bool cf::CfCam::isModeOff() {
    return testFlag(3) == 0;
}
// Retail cfCam_testPad100: tail-call the pad gate with mask 0x100.
int cf::CfCam::testFlag100() { return testFlag(0x100); }
// CfCamFollow::resetHist: reset the follow-cam slots - zero the +0x250 halfword, copy
// src into all 16 stride-12 vec3 slots at +0x70 (element base via
// cfCam_vec3AtIndex, which is only declared here so the loop keeps its bl), and
// set the +0x22C/+0x230 distances to 1.0.
void cf::CfCamFollow::resetHist(const ml::CVec3* src) {
    unk250 = 0;
    for (unsigned int i = 0; i < 16; i++) {
        __as__Q22ml5CVec3FRCQ22ml5CVec3(cfCam_vec3AtIndex(mHistory, i), src);
    }
    unk22C = 1.0f;
    unk230 = 1.0f;
}
// initFollowState: init the follow-cam defaults (CfCamFollow::resetHist), then fan the
// source vec3 out to the +0x40 / +0x4C / +0x58 slots. CfCamFollow::resetHist itself is
// declared extern (no in-TU body) so MWCC keeps the bl instead of inlining.
void cf::CfCamFollow::initFollowState(const ml::CVec3* src) {
    resetHist(src);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x4C, src);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x40, src);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x58, src);
}
// CfCamFollow::syncSelFlags: follow-cam flag sync from the Class_80296898 selection
// bytes. Bytes 0/1 toggle the 0x8/0x4 flags; byte 6 clears the 0x40000 flag
// and zeroes the +0x21C/+0x220 distances. When the 0x80663DE0 gate is clear,
// refresh the shared tables (cfCam_loadTuneTbl) and - if selection byte 5 differs
// from the 0x80661BA4 state - run the state routine with flag 1.
void cf::CfCamFollow::syncSelFlags() {
    const Class_80296898* inst = Class_80296898::getInstance();
    this->setFlag(8, inst->mSlotFlags[0] != 0);
    this->setFlag(4, inst->mSlotFlags[1] != 0);
    this->setFlag(0x40000, inst->mSlotFlags[6] == 0);
    if (inst->mSlotFlags[6] == 0) {
        unk21C = 0.0f;
        unk220 = 0.0f;
    }
    if (cfCamInitGate == 0) {
        cfCam_loadTuneTbl();
        cfCam_refreshBA8();
        if ((unsigned int)inst->mSlotFlags[5] != (unsigned int)cfCamVar_1) {
            cfCam_reloadDefaults(inst->mSlotFlags[5], 1);
        }
    }
}
// cfCam_syncCamFlags: follow-camera flag sync from the target object at `arg`.
// func_800BBC0C(arg) yields the object; when cfCam_loadUnkC4 reports a child,
// a battery of func_8006DC*/probe results is fanned into the 0x8 / 0x1 / 0x2
// / 0x4 / 0x80 / 0x40 / 0x200 / 0x20 / 0x8000 / 0x10000 flag bits. The
// +0x18C vec3 magnitude below lbl_eu_8066629C decays +0x238 (toward 0) or
// resets it to 5.0f; the +0x80000 flag tracks +0x238 > 0. The
// cfCam_getFloat4FC/DC84/DC8C probes decide the 0x40000 flag and the
// cfCam_getBit13_4EC probe feeds the 0x100000 bit.
void cf::CfCamFollow::syncCamFlags(cf::CfObjectMove* arg) {
    // CfT_PlayRateGet is declared with its real float return in CfTFile.hpp.
    cf::CfObjectMove* obj = func_800BBC0C(arg);
    int flag;
    int magFlag;
    cf::CActParamAnimGame* x;
    cf::CfObjectActor* a = MapFx_ResolveOwner(obj);
    if (a != 0) {
        flag = (a)->queryVoxArts(4);
    } else {
        flag = 0;
    }
    setClear1D4(0x10, flag);
    if (obj != 0 && obj->getAnimTarget() != 0) {
        x = obj->getAnimTarget();
        if (x->getBit26_4EC() != 0) {
            if (this->testFollowFlag(1) == 0) {
                unk224 = 1e+01f;
            }
        }
        this->testFollowFlag(0x10000);
        setClear1D4(8, x->getBit24_4EC());
        setClear1D4(1, x->getBit26_4EC());
        setClear1D4(2, x->testMask4EC(0x40000));
        setClear1D4(4, x->testMask4EC(0x20000));
        setClear1D4(0x80, testAnimMoveBit(x));
        setClear1D4(0x40, x->getBit1_4EC());
        setClear1D4(0x200, x->getBit25_4EC());
        setClear1D4(0x20, x->getBit23_4EC());
        setClear1D4(0x8000, x->testMask4EC(0x400000));
        setClear1D4(0x10000, x->testMask4EC(0x40000000));
        magFlag = cfCam_vecLength(&field_0x18C) < 0.01f;
        setClear1D4(0x100, magFlag);
        if (magFlag != 0) {
            unk238 -= CfT_PlayRateGet();
            if (unk238 <= 0.0f) {
                unk238 = 0.0f;
            }
        } else {
            unk238 = 5.0f;
        }
        setClear1D4(0x80000, unk238 > 0.0f);
        int stickActive = 0;
        f32 c = x->getFloat4FC();
        if (cfCam_absFloat(&c) > ml::epsilon) {
            f32 b = x->getFloat4F8();
            if (cfCam_absFloat(&b) > ml::epsilon) {
                stickActive = 1;
            }
        }
        int nearEdge = 0;
        if (stickActive != 0) {
            f32 d8c = x->getFloat508();
            if (x->getFloat4F8() - d8c >= -0.6f) {
                nearEdge = 1;
            }
        }
        setClear1D4(0x40000, nearEdge);
        setClear1D4(0x100000, x->getBit13_4EC());
    }
}
// cfCam_queryVoxArts: read the actor's state word (CActorState's owner state,
// getStateData) and feed it to the testActorStatus arts-state gate. -inline noauto keeps the retail `bl cfCam_queryVoxArts` at call sites.
int cf::CfObjectActor::queryVoxArts(int flags) {
    u32 val = *CActorState::unk4->getStateData();
    return testActorStatus(this, &val, flags);
}
// func_8006DC* probe series: flag bits of the word at +0x4EC / floats at +0x4F8..+0x508.
int cf::CActParamAnimGame::getBit26_4EC() { return (field4EC >> 26) & 1; }
int cf::CActParamAnimGame::getBit24_4EC() { return (field4EC >> 24) & 1; }
// Retail cfCam_testMask4EC: boolean-test the +0x4EC flag word against a mask.
int cf::CActParamAnimGame::testMask4EC(u32 mask) {
    return (field4EC & mask) != 0 ? 1 : 0;
}
int cf::CActParamAnimGame::getBit25_4EC() { return (field4EC >> 25) & 1; }
int cf::CActParamAnimGame::getBit23_4EC() { return (field4EC >> 23) & 1; }
f32 cf::CActParamAnimGame::getFloat4FC() { return field4FC; }
f32 cf::CActParamAnimGame::getFloat4F8() { return field4F8; }
f32 cf::CActParamAnimGame::getFloat508() { return field508; }
int cf::CActParamAnimGame::getBit13_4EC() { return (field4EC >> 13) & 1; }
// cfCam_artsGateClr: follow-target arts-state gate. Resolves the actor state via
// MapFx_ResolveOwner, requires the CfGameManager gate, and returns true only when
// NONE of the 3/4/1 state flags and ALL... i.e. the 8 flag probe reports clear.
int cfCam_artsGateClr(cf::CfObject* obj) {
    cf::CfObjectActor* a = MapFx_ResolveOwner(obj);
    if (a == 0) {
        return 0;
    }
    if (cf::CfGameManager::isTimerActive() == 0) {
        return 0;
    }
    if ((a)->queryVoxArts(3) != 0) {
        return 0;
    }
    if ((a)->queryVoxArts(4) != 0) {
        return 0;
    }
    if ((a)->queryVoxArts(1) != 0) {
        return 0;
    }
    return (a)->queryVoxArts(8) == 0;
}
// CfCamFollow::updateFollowCam: follow-cam per-frame update driver. Resolves the follow
// target handle (+0x164) into its manager block (base = target - 0x3E9C) when
// the gate probes pass, then runs the actor-param heading selection and
// refreshes the +0x1C8 camera vector toward the selected angle. Finally
// applies the 0x40-flag magnitude decay/clear and clears the 0x1000 flag.
void cf::CfCamFollow::updateFollowCam(ml::CVec3* arg) {
    (void)arg;
    cf::CfObjectActor* target = 0;
    // Retail re-reads the +0x164 handle from memory at each probe.
    if (unk164 != 0) {
        if (unk164->getBit1_64() || unk164->getBit2_64()) {
            target = static_cast<cf::CfObjectActor*>(static_cast<cf::CfObjectMove*>(unk164));
        }
    }
    setClear1D4(0x20000000, 0);
    const Class_80296898* inst = Class_80296898::getInstance();
    if (inst->mSlotFlags[7] != 0) {
        // game-manager probe via vtable slot 0x60; its result is the
        // follow-target handle fed to the arts-state gate
        if (cfCam_artsGateClr(getTarget()) != 0 &&
            target != 0 &&
            testResInfoFlag(0x80000) == 0 &&
            this->testFlag(0x20000) == 0 &&
            Selector_GetInstance() != 0) {
            cf::CfObject* sel = findObjectById(Selector_GetInstance()->getPrimaryResult());
            if (sel != 0) {
                ml::CVec3 offset;
                __ct__Q22ml5CVec3Fv(&offset);
                cfCam_zeroVec3(&offset);
                cf::CfObjectActor* actor = MapFx_ResolveOwner(sel);
                if (actor != 0) {
                    // Lift the camera with the target's size class.
                    int flag = 1;
                    int size = actor->CActorParam::CActorParam_UnkVirtualFunc22();
                    if (size == 3) {
                        offset.y = 0.25f;
                        flag = 0;
                    } else if (size == 4) {
                        offset.y = 0.75f;
                    } else if (size == 5) {
                        offset.y = 0.75f;
                    } else if (size == 6) {
                        offset.y = 1.0f;
                    } else {
                        flag = 0;
                    }
                    if (actor->getBit27_64()) {
                        offset.y += 0.5f;
                    }
                    setClear1D4(0x20000000, flag);
                }
                ml::CVec3 next;
                ml::CVec3 step;
                ml::CVec3 diff;
                __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&diff.x, &offset.x, &field_0x1C8.x);
                __ml__Q22ml5CVec3CFf(&step.x, &diff.x, 0.3f);
                cfCam_psAddVec3(&next, &field_0x1C8, &step);
                __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x1C8, &next);
            }
        }
    }
    if (this->testFlag(0x400000) == 0) {
        cfCam_psScaleVec(&field_0x1C8, 0.8f);
        f32 lenSq = cfCam_vecLenSq(&field_0x1C8);
        if (lenSq < 0.0001f) {
            cfCam_zeroVec3(&field_0x1C8);
        }
        setClear1D4(0x10000000, 0);
    }
}
// Bit 2 of the 0x64 flag word. (void* ABI to match CfCam.hpp's decl.)
int cf::CfObject::getBit2_64() {
    return (unk64 >> 2) & 1;
}
u32 cf::CfObjectSelectorData::getPrimaryResult() { return mPrimary.mResult; }
int cf::CActorParam::CActorParam_UnkVirtualFunc22() { return unk15E4; }
int cf::CfObject::getBit27_64() { return (unk64 >> 27) & 1; }
extern "C" f32 cfCam_vecLenSq(const ml::CVec3* vector) {
    return nw4r::math::VEC3LenSq(*vector);
}
// cfCam_updateHead: follow-camera heading/distance update. Two direction vectors
// are derived (arg2 - (self+0x28), arg2 - (self+0x10)); out1 gets the
// sin-dist product (ml::math::atan2Rad of 8.0 * SinFIdx(cfCamTuneScratch0) with the
// distance float); out2 gets pi + yaw(tmp2) - or pi + yaw(tmp2) - yaw(tmp1)
// when flag == 0 - offset by cfCamTuneScratch1 and wrapped by wrapAnglePi.
void cf::CfCamFollow::updateHead(const ml::CVec3* arg2, float* out1,
                   float* out2, int flag, float dist) {
    ml::CVec3 tmp1;
    ml::CVec3 tmp2;
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&tmp1.x, &arg2->x, &mEye.x);
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&tmp2.x, &arg2->x, &mLookatSrc.x);
    *out1 = atan2Rad__Q22ml4mathFff(8.0f * sin__Q22ml4mathFf(cfCamTuneScratch0), dist);
    if (flag != 0) {
        *out2 = ml::pi + cfCam_yawFromVec((&tmp2));
    } else {
        f32 yaw1 = cfCam_yawFromVec((&tmp1));
        *out2 = ml::pi + (cfCam_yawFromVec((&tmp2)) - yaw1);
    }
    *out2 += cfCamTuneScratch1;
    *out2 = wrapAnglePi(*out2);
}
// cfCam_updateYaw: follow-camera heading update. Two direction vectors are
// derived (arg2 minus the +0x28 / +0x10 positions); out1 gets the +0x1F8
// distance; out2 gets pi plus the yaw of v1 (or pi + yaw(v1) - yaw(v2) when
// flag == 0), wrapped into [-pi, pi) by wrapAnglePi. dist is unused; both callers
// pass one, as they do to updateHead.
void cf::CfCamFollow::updateYaw(const ml::CVec3* arg2, float* out1,
                   float* out2, int flag, float dist) {
    ml::CVec3 v2;
    ml::CVec3 v1;
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&v2.x, &arg2->x, &mEye.x);
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&v1.x, &arg2->x, &mLookatSrc.x);
    *out1 = unk1F8;
    if (flag != 0) {
        *out2 = ml::pi + cfCam_yawFromVec((&v1));
    } else {
        *out2 = ml::pi + (cfCam_yawFromVec((&v1)) -
                                   cfCam_yawFromVec((&v2)));
    }
    *out2 = wrapAnglePi(*out2);
}
// CfCamFollow::maintainFlg: follow-flag maintenance driven by the config singleton run
// byte (+7). While running: claims the 0x4000 flag when absent (clearing stale
// 0x800000 / 0x8000 bits and snapshotting +0x180/+0x23C into +0x1F8/+0x1FC on
// first entry), and syncs the 0x400000 bit against the 0x20000000 follow flag,
// storing the float arg into +0x1F0 while engaged. Returns whether the
// manager is running.
int cf::CfCamFollow::maintainFlg(float val) {
    const Class_80296898* inst = Class_80296898::getInstance();
    if (inst->mSlotFlags[7] != 0) {
        if (this->testFlag(0x4000) == 0) {
            this->setFlag(0x4000, 1);
            if (this->testFlag(0x800000) != 0) {
                this->clearFlag(0x800000);
            }
            // result deliberately discarded in retail
            this->testFollowFlag(0x200000);
            if (this->testFlag(0x8000) != 0) {
                this->clearFlag(0x8000);
            }
            if (unk256 == 0) {
                unk1F8 = field_0x180.x;
                unk1FC = unk23C;
            }
            unk256 = 8;
        }
        if (this->testFlag(0x400000) == 0) {
            if (this->testFollowFlag(0x20000000) != 0) {
                this->setFlag(0x400000, 1);
                unk1F0 = val;
                unk256 = 8;
            }
        } else if (this->testFollowFlag(0x20000000) == 0) {
            this->clearFlag(0x400000);
        }
    }
    return inst->mSlotFlags[7] != 0 ? 1 : 0;
}
// cfCam_copySavedState: copy a saved camera-state block (or id's object) into the
// active camera-state buffer. Gates on the manager and the active object,
// then fans the vec3 slots, the 9-word +0x114 block, the sub-object copies
// and the scalar tail across, finally setting the source's 0x200000 flag.
void cf::CfCamFollow::copySavedState(CfCamSaveState* state) {
    CfCamSaveState* dst = state;
    if (state == 0) {
        dst = &cfCamStateBackupBuffer;
    }
    CfCamEventManager* mgr = CfCamEventManager::getInstance();
    if (mgr == 0) {
        return;
    }
    cf::CfCamFollow* src = static_cast<cf::CfCamFollow*>(mgr->getActiveCam());
    if (src == 0) {
        return;
    }
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->mLookatSrc, &src->mLookatSrc);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->mTarget, &src->mTarget);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->mEye, &src->mEye);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x34, &src->field_0x34);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x40, &src->field_0x40);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x4C, &src->field_0x4C);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x58, &src->field_0x58);
    for (int i = 0; i < cfCam_histCount(src->mHistory); i++) {
        __as__Q22ml5CVec3FRCQ22ml5CVec3(cfCam_vec3AtIndex(dst->mHistory, i), cfCam_vec3AtIndex(src->mHistory, i));
    }
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->mRotA, &src->mRotA);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->mRotB, &src->mRotB);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x180, &src->field_0x180);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x18C, &src->field_0x18C);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x198, &src->field_0x198);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x1A4, &src->field_0x1A4);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x1B0, &src->field_0x1B0);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x1BC, &src->field_0x1BC);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x1C8, &src->field_0x1C8);
    cfCam_copyWordA(&dst->mFlags, &src->field_0x04);
    cfCam_copyWordB(&dst->unk1D4, &src->unk1D4);
    cfCam_copyHalf(&dst->unk1D8, &src->unk1D8);
    dst->unk1DC = src->unk1DC;
    dst->unk1E0 = src->unk1E0;
    dst->unk1E4 = src->unk1E4;
    dst->unk1E8 = src->unk1E8;
    dst->unk1EC = src->unk1EC;
    dst->unk1F0 = src->unk1F0;
    dst->unk1F4 = src->unk1F4;
    dst->unk1F8 = src->unk1F8;
    dst->unk1FC = src->unk1FC;
    dst->unk200 = src->unk200;
    dst->unk204 = src->unk204;
    dst->unk208 = src->unk208;
    dst->unk20C = src->unk20C;
    dst->unk210 = src->unk210;
    dst->unk214 = src->unk214;
    dst->unk218 = src->unk218;
    dst->unk21C = src->unk21C;
    dst->unk220 = src->unk220;
    dst->unk224 = src->unk224;
    dst->unk228 = src->unk228;
    dst->unk22C = src->unk22C;
    dst->unk230 = src->unk230;
    dst->unk234 = src->unk234;
    dst->unk238 = src->unk238;
    dst->unk23C = src->unk23C;
    dst->unk240 = src->unk240;
    dst->unk244 = src->unk244;
    dst->unk248 = src->unk248;
    dst->unk250 = src->unk250;
    dst->unk254 = src->unk254;
    dst->unk256 = src->unk256;
    dst->unk258 = src->unk258;
    src->setClear1D4(0x200000, 1);
}
// More tiny accessors (retail thunks, second batch).
CfCamEventManager* CfCamEventManager::getInstance() { return cfCamEventManagerPtr; }
// Retail cfCam_copyBlock16: copy a CCol4 (the scene fade colour).
// Slot 0 holds the follow camera.
cf::CfCam* CfCamEventManager::getActiveCam() {
    return getSlot(0);
}
void cfCam_copyWordA(u32* dst, const u32* src) { *dst = *src; }
int cfCam_histCount(const Vec* hist) { return 0x10; }
void cfCam_copyWordB(u32* dst, const u32* src) { *dst = *src; }
void cfCam_copyHalf(u16* dst, const u16* src) { *dst = *src; }
// cfCam_pushStateToActive: copy the follow-camera state from `self` (or the shared
// fallback buffer cfCamStateBackupBuffer when self == 0) into the active camera
// object. Gates: the camera manager must exist (cfCam_getEventMgr), the active
// object must come back non-null from cfCam_getActiveObj and carry the 0x20 flag.
// Copies the 16 stride-12 vec3 slots at +0x70, the +0x114..0x178 block, then
// the float/word/halfword tail through cfCam_copyWordA/C0/CC.
void cf::CfCamFollow::pushStateToActive(CfCamSaveState* state) {
    CfCamSaveState* src = state;
    if (state == 0) {
        src = &cfCamStateBackupBuffer;
    }
    CfCamEventManager* mgr = CfCamEventManager::getInstance();
    if (mgr == 0) {
        return;
    }
    cf::CfCamFollow* dst = static_cast<cf::CfCamFollow*>(mgr->getActiveCam());
    if (dst == 0) {
        return;
    }
    if (dst->testFollowFlag(0x200000) == 0) {
        return;
    }
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->mLookatSrc, &src->mLookatSrc);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->mTarget, &src->mTarget);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->mEye, &src->mEye);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x34, &src->field_0x34);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x40, &src->field_0x40);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x4C, &src->field_0x4C);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x58, &src->field_0x58);
    for (int i = 0; i < cfCam_histCount(src->mHistory); i++) {
        __as__Q22ml5CVec3FRCQ22ml5CVec3(cfCam_vec3AtIndex(dst->mHistory, i), cfCam_vec3AtIndex(src->mHistory, i));
    }
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->mRotA, &src->mRotA);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->mRotB, &src->mRotB);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x180, &src->field_0x180);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x18C, &src->field_0x18C);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x198, &src->field_0x198);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x1A4, &src->field_0x1A4);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x1B0, &src->field_0x1B0);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x1BC, &src->field_0x1BC);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dst->field_0x1C8, &src->field_0x1C8);
    cfCam_copyWordA(&dst->field_0x04, &src->mFlags);
    cfCam_copyWordB(&dst->unk1D4, &src->unk1D4);
    cfCam_copyHalf(&dst->unk1D8, &src->unk1D8);
    dst->unk1DC = src->unk1DC;
    dst->unk1E0 = src->unk1E0;
    dst->unk1E4 = src->unk1E4;
    dst->unk1E8 = src->unk1E8;
    dst->unk1EC = src->unk1EC;
    dst->unk1F0 = src->unk1F0;
    dst->unk1F4 = src->unk1F4;
    dst->unk1F8 = src->unk1F8;
    dst->unk1FC = src->unk1FC;
    dst->unk200 = src->unk200;
    dst->unk204 = src->unk204;
    dst->unk208 = src->unk208;
    dst->unk20C = src->unk20C;
    dst->unk210 = src->unk210;
    dst->unk214 = src->unk214;
    dst->unk218 = src->unk218;
    dst->unk21C = src->unk21C;
    dst->unk220 = src->unk220;
    dst->unk224 = src->unk224;
    dst->unk228 = src->unk228;
    dst->unk22C = src->unk22C;
    dst->unk230 = src->unk230;
    dst->unk234 = src->unk234;
    dst->unk238 = src->unk238;
    dst->unk23C = src->unk23C;
    dst->unk240 = src->unk240;
    dst->unk244 = src->unk244;
    dst->unk248 = src->unk248;
    dst->unk250 = src->unk250;
    dst->unk254 = src->unk254;
    dst->unk256 = src->unk256;
    dst->unk258 = src->unk258;
    dst->andcUnk1D4(0x200000);
}
// frameDriver: follow-camera per-frame driver. Early-outs when the 0x400
// pad gate is set (refreshing the +0x1e0 blend), handles the D80-flag snap
// path, then runs the full update chain: flag sync, talk-source resolve,
// history/position blend (CfCamFollow::blendCamHistory), target selection, heading updates
// and the shared-global mirror block.
void cf::CfCamFollow::frameDriver() {
    ml::CVec3 pos;
    ml::CVec3 source;
    ml::CVec3 toSource;
    ml::CVec3 eye;
    ml::CVec3 pausedTarget;
    ml::CVec3 velocity;
    ml::CVec3 newEye;
    ml::CVec3 sourceTarget;
    ml::CVec3 target;
    f32 yawInput;
    f32 pitchInput;
    f32 yawStep;
    f32 headingStep;
    f32 minAng;
    f32 maxAng;

    if (this->testFlag(0x4000000) != 0) {
        if (CamEvtBusyChk() == 0) {
            this->nopVirtFloat(unk1E0);
        }
        return;
    }
    CScn* scene = CfRes_getScene();
    if (scene != 0 && scene->getFrameDelta() == 0.0f) {
        // Snap: blend straight from the +0x40 vector into the +0x34 slot.
        cfCam_psAddVec3(&pausedTarget, &field_0x40,
                      &field_0x1C8);
        applyRelPos(&field_0x34, &pausedTarget, 1, cfCamVar_40p0f,
                      0.0f);
        return;
    }
    if (cfCam_getE28Bit24() != 0) {
        return;
    }
    andcUnk1D4(0x8000000);
    syncSelFlags();
    nopC1C8();
    if (unk164 != 0 && unk164->getBit1_64() == 0) {
        unk164->getBit2_64();
    }

    __ct__Q22ml5CVec3Fv(&pos);
    cfCam_getFollowSrc(&source, this);
    // Both subtractions use the same operands (retail recomputes them).
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&toSource.x, &source.x,
                  &field_0x58.x);
    f32 histDist = unk22C;
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&velocity.x, &source.x,
                  &field_0x58.x);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x18C, &velocity);
    if (field_0x18C.isErr()) {
        cfCam_zeroVec3(&field_0x18C);
    }

    cf::CfObjectMove* talkSrc = func_800BBC0C(unk164);
    syncCamFlags(talkSrc);
    int falling = this->testFollowFlag(0x10) != 0 ? toSource.y < -0.17f : 0;
    if (this->testFlag(0x800) != 0) {
        updateFrame();
        return;
    }
    if (talkSrc != 0 && talkSrc->getAnimTarget() != 0) {
        cf::CActParamAnimGame* anim = talkSrc->getAnimTarget();
        histDist = testAnimMoveBit(anim) != 0 ? cfCam_absFloat(&anim->getPos3D8()->y) : unk22C;
    }

    blendCamHistory(histDist, &pos, &source, this->testFollowFlag(0x10));
    selectCamTarget(&pos, &yawInput, &pitchInput);
    unk244 = unk23C + unk240;
    cfCam_buildOffset(&newEye, this, &pos,
                  &field_0x180, unk244);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&mEye, &newEye);
    syncFollowSnapshot(&pos, &source);
    updateFollowCam(&pos);

    if (cfCam_artsGateClr(getTarget()) != 0 || this->testFlag(0x10) != 0 ||
        this->testFlag(0x400000) != 0 || this->testFollowFlag(0x20000000) != 0) {
        // Heading driven by the target.
        if (this->getFlagBit9() == 0) {
            if (this->testFollowFlag(0x20000000) != 0) {
                this->updateHead(&pos, &yawStep, &headingStep, 0, unk23C);
            } else {
                this->updateYaw(&pos, &yawStep, &headingStep, 0, unk23C);
            }
            maintainFlg(yawStep);
            if (this->testFlag(0x10) != 0) {
                unk1F4 = headingStep;
            }
        }
    } else {
        // Back to free control once the target no longer holds the camera.
        int release = 1;
        if (this->testFlag(0x404000) != 0 && cfCam_artsGateClr(getTarget()) != 0) {
            release = 0;
        }
        if (release) {
            if (this->testFlag(0x404000) != 0) {
                if (this->testFlag(0x800000) == 0 && this->testFollowFlag(0x200000) != 0) {
                    andcUnk1D4(0x200000);
                }
                this->setFlag(0x800000, 1);
            }
            this->clearFlag(0x404000);
        }
    }

    if (this->testFlag(0x10) == 0) {
        unk1F4 = 0.0f;
    }
    advanceFollowCam(&pos);
    nop2194(&pos);
    cf::CfGameManager::isGlobalCamFlagSet(0x200);
    if (this->testFlag(0x1000000) != 0) {
        this->isClassicPad();
        if (camPadLngHld11(this) != 0 && this->testFollowFlag(0x200000) == 0) {
            // Fold the pending offset into the pitch and keep it in range.
            field_0x180.x += degToRad__Q22ml4mathFf(unk21C);
            unk21C = 0.0f;
            selectDistance(&minAng, &maxAng);
            field_0x180.x = field_0x180.x < minAng ? minAng
                                                   : (field_0x180.x > maxAng ? maxAng : field_0x180.x);
        }
    }
    updateCamHeading(&pos, yawInput);
    decayCamHeading(&pos, pitchInput);
    rampFollowY(falling);

    __ct__Q22ml5CVec3FRCQ22ml5CVec3(&eye, &mEye);
    cfCam_psAddVec3(&sourceTarget,
                  &source,
                  &field_0x1C8);
    nop07C0(&eye, &sourceTarget);
    cfCam_psAddVec3(&target, &pos,
                  &field_0x1C8);
    applyRelPos(&field_0x34, &target, 1,
                  cfCamVar_40p0f, 0.0f);
    unk1E0 = cfCamVar_40p0f;
    cfCam_copyBlock48(unk130, *cfCam_getScnLocalMat(mScnCamera));
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x40, &pos);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x58, &source);

    if (this->testFlag(0x404000) == 0) {
        // Mirror state into the shared globals for other cameras.
        cfCamFollowRelativePos.x = unk256 != 0 ? unk1F8 : field_0x180.x;
        cfCamFollowDistance = unk23C;
        cfCamFollowRelativePos.y = field_0x180.y;
    }

    // Next history slot of the 16-entry ring.
    unk250++;
    unk250 = unk250 < 0 ? 15 : (unk250 > 15 ? 0 : unk250);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(cfCam_vec3AtIndex(mHistory, unk250), &source);
    unk22C = histDist;
}
int cfCam_getE28Bit24() { return (gmPauseFlags >> 24) & 1; }
ml::CVec3* CActParamAnim::getPos3D8() { return &mVec3D8; }
int cf::CfCam::getFlagBit9() { return (field_0x04 >> 9) & 1; }

// CfGameManager::isGlobalCamFlagSet: flag-bit probe.  Retail codegen is the branchless idiom
// r0 = flag; r3 = r0 & mask; r3 = -r3; r0 = r0 | r3; return r0 & 1.
bool cf::CfGameManager::isGlobalCamFlagSet(int mask) {
    return (gmGameFlags & mask) != 0;
}


// cfCam_copyBlock48: out-of-line MTX34 copy (12 words), shared with monolib scene code.
extern "C" void cfCam_copyBlock48(nw4r::math::MTX34* dst, const nw4r::math::MTX34* src) {
    *dst = *src;
}
// CfCamFollow::blendCamHistory: follow-camera per-frame position update. Blends the camera
// position (+0x4c vec) toward the target using the averaged history samples at
// +0x70, with per-axis smoothing gains derived from the +0x18c vector
// magnitude and the smoothed heading distance at +0x230.
void cf::CfCamFollow::blendCamHistory(float argF, ml::CVec3* outPos, ml::CVec3* target, int flag) {
    // diff between target and the +0x58 vector, stored into +0x18c.
    ml::CVec3 diff64;
    ml::CVec3 dirA;
    ml::CVec3 dirB;
    ml::CVec3 histV;
    ml::CVec3 dirC;
    ml::CVec3 sum;
    ml::CVec3 work;
    ml::CVec3 toTarget;
    f32 d;
    f32 delta;

    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&toTarget.x, &target->x, &field_0x58.x);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x18C, &toTarget);
    if (field_0x18C.isErr()) {
        cfCam_zeroVec3(&field_0x18C);
    }

    u32 mode = mType;
    if (mode == 0 || (mode == 1 && cfCamVar_4 == 0)) {
        // Snap: copy the target out and straight into the camera position.
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x4C, __as__Q22ml5CVec3FRCQ22ml5CVec3(outPos, target));
        resetHist(target);
        return;
    }
    if (mode != 1) {
        return;
    }

    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&diff64.x, &target->x, &field_0x4C.x);
    bool warped = cfCam_vecLenSq(&diff64) > cfCamVar_20p0f_alt2 * cfCamVar_20p0f_alt2;
    if (warped && flag == 0) {
        // The target jumped: snap to it and reset the history ring.
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x4C, target);
        resetHist(target);
    } else {
        // Remote-pad active or gate set -> ramp the step counter up, else decay it.
        if (this->isModeOff() || this->testFlag100() ||
            this->testFollowFlag(0x100000)) {
            if (unk214 < (int)cfCamVar_30p0f) {
                unk214++;
            }
        } else {
            if (unk214 > 0) {
                unk214--;
            }
        }
        // (retail recomputes the counter and the cap constant at every use)

        f32 scaleDist = 1.0f; // 1.0f
        if (cfCamVar_1_alt2 != 0 && this->testFollowFlag(0x80)) {
            // Horizontal aim check: compare the normalized camera->target
            // direction against both the camera forward (+0x34) and the last
            // history sample; when they diverge past the threshold, flatten
            // the whole history ring onto the target x/z.
            __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&dirA.x, &field_0x4C.x, &field_0x34.x);
            __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&dirB.x, &target->x, &field_0x34.x);
            dirA.y = 0.0f;
            dirB.y = 0.0f;
            VecMath_NormalizeInPlace(&dirA);
            VecMath_NormalizeInPlace(&dirB);
            Vec* hist = cfCam_vec3AtIndex(mHistory, unk250);
            __ct__Q22ml5CVec3FRCQ22ml5CVec3(&histV, reinterpret_cast<const ml::CVec3*>(hist));
            __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&dirC.x, &histV.x, &field_0x34.x);
            dirC.y = 0.0f;
            VecMath_NormalizeInPlace(&dirC);
            f32 dotA = dot__Q22ml5CVec3FRCQ22ml5CVec3RCQ22ml5CVec3(&dirA.x, &dirB.x);
            f32 dotB = dot__Q22ml5CVec3FRCQ22ml5CVec3RCQ22ml5CVec3(&dirA.x, &dirC.x);
            delta = dotA - dotB;
            f32 turn = cfCam_absFloat(&delta);
            if (dotA > dotB && turn >= 0.0001f) {
                for (unsigned int i = 0; i < 16; i++) {
                    cfCam_vec3AtIndex(mHistory, i)->x = target->x;
                    cfCam_vec3AtIndex(mHistory, i)->z = target->z;
                }
            }
        }

        // Average the newest `count` history samples around the current
        // camera position to get a blended follow offset.
        int shortBlend = this->testFollowFlag(0x40);
        int count = 2;
        if (shortBlend == 0) {
            count = cfCamVar_4;
        }
        f32 mag18c = cfCam_vecLenSq(&field_0x18C);
        __ct__Q22ml5CVec3Fv(&sum);
        sum.x = target->x - field_0x4C.x;
        sum.z = target->z - field_0x4C.z;
        sum.y = 0.0f;
        for (int i = 0; i < count; i++) {
            int idx = unk250 - i;
            if (idx < 0) {
                idx += 16;
            }
            Vec* slotA = cfCam_vec3AtIndex(mHistory, idx);
            sum.x += slotA->x - field_0x4C.x;
            Vec* slotB = cfCam_vec3AtIndex(mHistory, idx);
            sum.z += slotB->z - field_0x4C.z;
        }
        float inv = 1.0f / (count + 1);
        // Averages overwrite the x/z slots of diff64 (y keeps target-cam).
        diff64.x = sum.x * inv;
        diff64.z = sum.z * inv;

        if (unk164 != 0 && mag18c < 0.001f && flag == 0) {
            scaleDist = scaleDist * cfCamVar_0p25f_alt2;
        } else {
            // Smoothly approach the requested heading-distance in +0x230.
            d = argF - unk230;
            if (cfCam_absFloat(&d) < 0.95f) {
                unk230 += 0.1f * (argF - unk230);
            } else {
                unk230 += 0.2f * (argF - unk230);
            }
            f32 gain = cfCamVar_0p3f_alt3;
            if (mag18c > 0.5f) {
                gain = 0.6f * (mag18c - 0.5f) + gain;
                if (gain > 1.0f) {
                    gain = 1.0f;
                }
            }
            scaleDist *= gain;
        }

        // Final blend weight: max of scaleDist and the floor constant,
        // overridden by flag probes on this camera.
        f32 w = scaleDist < 0.7f ? 0.7f : scaleDist;
        if (this->testFollowFlag(0x8000000)) {
            w = 0.7f;
        }
        if (this->testFollowFlag(8)) {
            w = 1.0f;
        }

        if (unk214 > 0 && unk214 < (int)cfCamVar_30p0f) {
            // Transition window: lerp from the raw target toward the blended
            // position over the remaining step count.
            float t = (float)((int)cfCamVar_30p0f - unk214) / cfCamVar_30p0f;
            __ct__Q22ml5CVec3Fv(&work);
            work.x = diff64.x * scaleDist + field_0x4C.x;
            work.z = diff64.z * scaleDist + field_0x4C.z;
            work.y = diff64.y * w + field_0x4C.y;
            field_0x4C.x = target->x * (1.0f - t) + work.x * t;
            field_0x4C.z = target->z * (1.0f - t) + work.z * t;
            field_0x4C.y = diff64.y * w + field_0x4C.y;
        } else if (this->isModeOff() || this->testFlag100() ||
                   this->testFollowFlag(0x100000)) {
            // Remote pad active: track the target directly on x/z.
            field_0x4C.x = target->x;
            field_0x4C.z = target->z;
            field_0x4C.y = diff64.y * w + field_0x4C.y;
        } else {
            field_0x4C.x = diff64.x * scaleDist + field_0x4C.x;
            field_0x4C.z = diff64.z * scaleDist + field_0x4C.z;
            field_0x4C.y = diff64.y * w + field_0x4C.y;
        }
    }

    // Hand the updated camera position back to the caller.
    __as__Q22ml5CVec3FRCQ22ml5CVec3(outPos, &field_0x4C);
}
// CfCamFollow::selectCamTarget: follow-camera per-frame target/heading selection. Zeroes the
// two output floats, then (unless both the 0x20000 flag probe and the
// CamEvtIsIntro gate reject) runs the +0x70 vtable sub-object path: clears
// the 0x10000 flag, reads the remote-pad availability (its result becomes the
// return value), and - when the cfCam_testPad100 gate is clear - picks out1 from
// the 0x1/0x4 flag + camera-register matrix (scaled by |sub+0x68| on a classic
// pad) and out2 from the 0x2/0x8 flag + move-register matrix (scaled by
// |sub+0x6C|). The flag-word OR of CfGameManager::getE24Bit22/cfCam_testGlobalE24/
// cfCam_getE28Bit24 drives a delayed reset path (0x254 countdown, isSceneActive /
// CfCamFollow::tuneZoomDist) and finally zeroes both outputs when set.
int cf::CfCamFollow::selectCamTarget(ml::CVec3* arg, float* out1, float* out2) {
    *out1 = 0.0f;
    *out2 = 0.0f;
    int result = 0;
    if (this->testFlag(0x20000) == 0 &&
        CamEvtIsIntro() == 0) {
        return 0;
    }
    CPad* sub = getActivePad();
    this->clearFlag(0x1000000);
    if (sub->mConnected != 0) {
        result = this->isModeOff();
        if (result != 0) {
            this->setFlag(0x1000000, 1);
        } else {
            this->clearFlag(0x1000000);
        }
        if (this->testFlag100() == 0) {
            if (this->testFlag(1) == 0) {
                if (camPadIsHeld1(this) != 0) {
                    *out1 = this->testFlag(4) != 0
                                ? -1.0f
                                : 1.0f;
                } else if (camPadIsHeld0(this) != 0) {
                    *out1 = this->testFlag(4) != 0
                                ? 1.0f
                                : -1.0f;
                }
                if (this->isClassicPad() != 0) {
                    *out1 *= cfCam_absFloat(&sub->mRStickXRaw);
                }
            }
            if (this->testFlag(2) == 0) {
                if (camPadIsHeld2(this) != 0) {
                    *out2 = this->testFlag(8) != 0
                                ? 1.0f
                                : -1.0f;
                } else if (camPadIsHeld3(this) != 0) {
                    *out2 = this->testFlag(8) != 0
                                ? -1.0f
                                : 1.0f;
                }
                if (this->isClassicPad() != 0) {
                    *out2 *= cfCam_absFloat(&sub->mRStickYRaw);
                }
            }
        }
        bool busy = ((int)cfCam_testGlobalE24() | cf::CfGameManager::getE24Bit22() |
                     cfCam_getE28Bit24()) != 0;
        int uiBusy = 1;
        if (battleCommuIsActive() == 0 && GetZealObjPtr() == 0) {
            uiBusy = 0;
        }
        if (this->testFlag(0x400) == 0 && !busy &&
            uiBusy == 0) {
            if (camPadPress12(this) != 0 && this->getFlagBit9() == 0 &&
                this->testFlag(0x800) == 0) {
                unk254 = 15;
                unk248 = 0.0f;
                this->setFlag(0x8000, 1);
                int dca0 = cfCam_artsGateClr(getTarget());
                if (dca0 != 0) {
                    if (this->testFlag(0x10) == 0) {
                        this->setFlag(0x10, 1);
                    }
                }
                frameUpdate(arg, 1, 1, 1, 1, 0);
                if (dca0 != 0 &&
                    this->testFlag(0x10) != 0) {
                    this->clearFlag(0x10);
                }
            }
        }
        busy = ((int)cf::CfGameManager::isGlobalCamFlagSet(0xABA40000) | cf::CfGameManager::getE24Bit22() |
                cfCam_getE28Bit24()) != 0;
        if (this->testFlag(0xC10) == 0 && uiBusy == 0) {
            if (unk254 != 0) {
                unk254 -= 1;
            } else if (!busy) {
                if (cf::CfGameManager::isSceneActive() == 0) {
                    tuneZoomDist();
                }
            }
        }
        if (busy) {
            *out2 = 0.0f;
            *out1 = 0.0f;
        }
    }
    return result;
}
// cfCam_testGlobalE24: flag-bit probe on gmGameFlags with a fixed mask.
// Branchless idiom: r0 = flag; r3 = r0 & mask; r3 = -r3; r0 = r0 | r3; return r0 & 1.
bool cfCam_testGlobalE24() {
    return (gmGameFlags & 0xAFA40000) != 0;
}
// CfCamFollow::syncFollowSnapshot: follow-cam state snapshot/restore driver. With the 0x40
// flag: claim 0x20, clear 0x40, chain-copy the position vec3 slots from
// srcPos through +0x58/+0x64/+0x4C/+0x40 into arg, then feed the source's
// scale and the shared vec3 into the slot-0x18 virtual. The 0x2000 path
// clears the follow state; the 0x30000020 path re-runs the pad-action selection.
void cf::CfCamFollow::syncFollowSnapshot(ml::CVec3* arg, const ml::CVec3* srcPos) {
    int bit1000;
    int bit2000;
    if (this->testFlag(0x40) != 0 &&
        unk164 != 0) {
        this->setFlag(0x20, 1);
        this->clearFlag(0x40);
        void* p = __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x58, srcPos);
        p = __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x64, p);
        p = __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x4C, p);
        p = __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x40, p);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(arg, p);
        f32 scale = unk164->CfObject_getMoveHeadAngle();
        ml::CVec3 v;
        __ct__Q22ml5CVec3Ffff(&v, cfCamFollowRelativePos.x, scale, 0.0f);
        updateFollowPos(&v, cfCamVar_8p0f);
    }
    if (this->testFlag(0x2000) != 0) {
        this->setFlag(0x20, 1);
        this->clearFlag(0x2000);
        unk252 = 0;
    }
    if (this->testFlag(0x20) != 0 &&
        this->testFlag(0x404000) == 0 &&
        unk256 > 0) {
        this->clearFlag(0x20);
    }
    if (this->testFlag(0x30000020) != 0) {
        bit1000 = this->testFlag(0x10000000);
        bit2000 = this->testFlag(0x20000000);
        this->clearFlag(0x30000020);
        unk248 = 0.0f;
        if (this->getFlagBit9() == 0 &&
            this->testFlag(0x800) == 0) {
            if (bit1000 != 0) {
                frameUpdate(arg, 1, 1, 1, 1, 0);
            } else if (bit2000 != 0) {
                frameUpdate(arg, 1, 0, 0, 0, 0);
            } else {
                frameUpdate(arg, 0, 0, 0, 1, 0);
            }
        }
    }
}
// CfCamFollow::clampHeading: clamp a heading angle toward the follow-cam's current facing.
// When the 0x400 flag is set and the +0x164 source object exists, the source's
// vtable slot 0xCC facing is wrapped into [-pi, pi) (wrapAnglePi); the
// +/-span window around it (span = lbl_eu_8066635C * pi/2 / lbl_eu_80666324)
// is snapped by ml::tau steps and finally clamped into [lo, hi].
// Constants are inlined (not named locals) so MWCC picks retail's FPR set.
// Returns whether the clamp changed *angle.
int cf::CfCamFollow::clampHeading(float* angle) {
    int result = 0;
    if (this->testFollowFlag(0x400) != 0 && unk164 != 0) {
        f32 w = wrapAnglePi(ml::pi +
                              unk164->CfObject_getMoveHeadAngle());
        f32 lo = w - 65.0f * ml::halfpi / 90.0f;
        f32 hi = w + 65.0f * ml::halfpi / 90.0f;
        if (*angle < lo - ml::halfpi) {
            *angle += ml::tau;
        } else if (*angle > hi + ml::halfpi) {
            *angle -= ml::tau;
        }
        if (*angle > hi) {
            *angle = hi;
            result = 1;
        } else if (*angle < lo) {
            *angle = lo;
            result = 1;
        }
    }
    return result;
}
// CfCamFollow::updateCamHeading: follow-camera heading update from a stick input value.
// Nonzero input ramps unk1E4 by input*scale (clamped to +/-|input| when the
// classic-pad gate is set); zero input decays unk1E4 toward 0. When either
// decay float is still live, rotates the +0x28/+0x30 camera position around
// the target by the blended heading angle.
void cf::CfCamFollow::updateCamHeading(const ml::CVec3* arg, float input) {
    f32 lim;
    if (input) {
        f32 scale;
        if (this->testFollowFlag(0x100) != 0) {
            scale = 1.3f * cfCamVar_0p3f;
        } else {
            scale = cfCamVar_0p3f;
        }
        // assigned here (not before the branch) so MWCC keeps the load inside
        // the branch like retail instead of hoisting it to the prologue
        lim = 1.0f;
        this->unk1E4 = input * scale + this->unk1E4;
        if (this->isClassicPad()) {
            lim = cfCam_absFloat(&input);
        }
        // clamp unk1E4 into [-lim, lim]
        unk1E4 = unk1E4 < -lim ? -lim : (unk1E4 > lim ? lim : unk1E4);
    } else {
        this->unk1E4 *= cfCamVar_0p65f;
        f32 mag = cfCam_absFloat(&this->unk1E4);
        if (mag <= ml::epsilon) {
            this->unk1E4 = 0.0f;
        }
    }
    if (cfCam_absFloat(&unk1F4) > ml::epsilon ||
        cfCam_absFloat(&this->unk1E4) > ml::epsilon) {
        ml::CVec3 l10;
        __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&l10.x, &mEye.x,
                      &arg->x);
        f32 pitch;
        f32 mag0 = unk244;
        f32 camY = field_0x180.x;
        f32 yaw = cfCam_yawFromVec(&l10);
        f32 angle = yaw;
        if (cfCam_absFloat(&unk1F4) > ml::epsilon) {
            f32 step = 0.2f * unk1F4;
            // limit is the scaled constant; step is clamped to +/-limit
            f32 limit = degToRad__Q22ml4mathFf(cfCamVar_24p0f);
            if (unk1F4 >= 0.0f) {
                if (step > limit) {
                    step = limit;
                }
            } else {
                if (step < -limit) {
                    step = -limit;
                }
            }
            angle = yaw + step;
            unk1F4 -= step;
        } else {
            angle = this->unk1E4 * cfCamVar_0p07f + yaw;
            clampHeading(&angle);
        }
        pitch = wrapAnglePi(camY);
        angle = wrapAnglePi(angle);
        f32 mag = mag0 * cos__Q22ml4mathFf(pitch);
        f32 sn = sin__Q22ml4mathFf(angle);
        mEye.x = mag * sn + arg->x;
        mEye.z = mag * cos__Q22ml4mathFf(angle) + arg->z;
        field_0x180.y = angle;
    }
}
// CfCamFollow::selectDistance: follow-distance output selector. Defaults two output floats,
// then overrides outA from the 0x1D4 flag word: masks 0x40 / 0x20000 / 0x40000
// all map to ml::math::degToRad(-d); 0x400 maps to ml::math::degToRad(-4e+01f).
// d is a named local so MWCC keeps 1e+01f in a saved FPR (f31)
// across the ml::math::degToRad calls, like retail.
void cf::CfCamFollow::selectDistance(float* outA, float* outB) {
    *outB = cfCamTuneScratch3;
    *outA = cfCamTuneScratch4;
    f32 d = 1e+01f;
    if (this->testFollowFlag(0x40) != 0) {
        *outA = degToRad__Q22ml4mathFf(-d);
    } else if (this->testFollowFlag(0x20000) != 0) {
        *outA = degToRad__Q22ml4mathFf(-d);
    } else if (this->testFollowFlag(0x40000) != 0) {
        *outA = degToRad__Q22ml4mathFf(-d);
    } else if (this->testFollowFlag(0x400) != 0) {
        *outA = degToRad__Q22ml4mathFf(-4e+01f);
    }
}
// CfCamFollow::decayCamHeading: follow-heading update. Decays unk1E8 from the stick input,
// nudges unk21C toward 0, then blends field_0x180 (heading) toward the target
// with event/pad-flag overrides and writes the blended vec via cfCam_buildOffset.
void cf::CfCamFollow::decayCamHeading(const ml::CVec3* dir, float input) {
    if (this->testFlag(0x800000) != 0) {
        input = 0.0f;
    }
    if (input) {
        // decay rate, doubled under the 0x100 state flag
        f32 rate;
        if (this->testFollowFlag(0x100) != 0) {
            rate = 1.3f * cfCamVar_0p3f_alt2;
        } else {
            rate = cfCamVar_0p3f_alt2;
        }
        unk1E8 -= input * rate;
        f32 clampLim = 1.0f;
        if (this->isClassicPad()) {
            clampLim = cfCam_absFloat(&input);
        }
        unk1E8 = unk1E8 < -clampLim ? -clampLim : (unk1E8 > clampLim ? clampLim : unk1E8);

        if (cfCam_absFloat(&unk1E8) > ml::epsilon) {
            f32 step = 1.0f;
            if (this->testFlag(0x10000) != 0 || this->unk21C >= 2e+01f) {
                step *= 2.0f;
            }
            // pull unk21C back toward zero by `step`, clamping at 0
            if (unk21C > 0.0f) {
                unk21C -= step;
                if (unk21C < 0.0f) unk21C = 0.0f;
            } else if (unk21C < 0.0f) {
                unk21C += step;
                if (unk21C > 0.0f) unk21C = 0.0f;
            }
        }
    } else {
        unk1E8 *= cfCamVar_0p65f;
    }

    f32 minAng;
    f32 maxAng;
    selectDistance(&minAng, &maxAng);
    if (field_0x180.x > maxAng) {
        field_0x180.x = maxAng;
    }
    if (field_0x180.x < minAng) {
        field_0x180.x += 0.01f;
        if (field_0x180.x > minAng) {
            field_0x180.x = minAng;
        }
        minAng = field_0x180.x;
    }

    f32 pitch = field_0x180.x;
    int snap = 0;
    if (this->testFlag(0x400000) != 0 && this->testFollowFlag(0x200000) == 0) {
        snap = 1;
    }

    if (cfCam_absFloat(&unk1E8) > ml::epsilon) {
        pitch = wrapAnglePi(pitch);
        f32 delta = unk1E8 * cfCamVar_0p07f_alt2;
        if (this->testFollowFlag(0x4000) != 0 && this->testFollowFlag(0x40) != 0) {
            delta *= 0.2f;
        }
        f32 turned = field_0x180.x + delta;
        turned = wrapAnglePi(turned < minAng ? minAng : (turned > maxAng ? maxAng : turned));
        field_0x180.x = turned;
        if (snap) {
            unk1F0 += turned - pitch;
        }
    } else {
        unk1E8 = 0.0f;
    }

    if (this->testFollowFlag(0x200000) == 0) {
        if (snap) {
            unk256 = 8;
            field_0x180.x += 0.3f * (unk1F0 - field_0x180.x);
        } else if (this->testFlag(0x4000) != 0) {
            unk256 = 8;
        } else if (unk256 > 0) {
            unk256--;
            field_0x180.x += 0.15f * (unk1F8 - field_0x180.x);
            if (unk256 <= 0) {
                // countdown finished: snap to unk1F8 once both error terms are tiny
                f32 mag23C = unk23C - unk23C;
                snap = 1;
                if (cfCam_absFloat(&mag23C) > 0.1f) {
                    snap = 0;
                }
                f32 err = this->unk1F8 - field_0x180.x;
                if (cfCam_absFloat(&err) > 0.1f) {
                    snap = 0;
                }
                if (snap) {
                    field_0x180.x = this->unk1F8;
                    this->clearFlag(0x800000);
                } else {
                    unk256 = unk256 + 1;
                }
            }
        }
    }

    f32 ang = field_0x180.x;
    if (ang > cfCamTuneScratch3) {
        ang = cfCamTuneScratch3;
    } else if (ang < minAng) {
        ang = minAng;
    }
    f32 heading = wrapAnglePi(ang);

    ml::CVec3 angles;
    ml::CVec3 out;
    __ct__Q22ml5CVec3FRCQ22ml5CVec3(&angles, &field_0x180);
    ang = heading + degToRad__Q22ml4mathFf(this->unk21C);
    if (ang > cfCamTuneScratch3) {
        ang = cfCamTuneScratch3;
    } else if (ang < minAng) {
        ang = minAng;
    }
    angles.x = wrapAnglePi(ang);

    cfCam_buildOffset(&out, this, dir, &angles, unk244);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&mEye, &out);
}
// CfCamFollow::rampFollowY: follow-distance ramp. flag != 0 ramps unk1DC up by
// lbl_eu_80666368 toward the lbl_eu_806662F8 cap; flag == 0 decays toward 0
// (snap to 0 when |unk1DC| < epsilon, else step lbl_eu_8066636C toward zero,
// clamped at 0 - >= tests so MWCC emits the cror eq,gt,eq + bne shape).
void cf::CfCamFollow::rampFollowY(int flag) {
    if (flag != 0) {
        f32 cap;
        f32 inc;
        f32 d;
        f32 sum;
        d = unk1DC;
        inc = 0.007f;
        cap = 0.3f;
        sum = d + inc;
        unk1DC = sum;
        if (sum > cap) {
            unk1DC = cap;
        }
    } else if (cfCam_absFloat(&unk1DC) < ml::epsilon) {
        unk1DC = 0.0f;
    } else {
        if (unk1DC >= 0.0f) {
            unk1DC -= 0.05f;
            if (unk1DC < 0.0f) {
                unk1DC = 0.0f;
            }
        } else {
            unk1DC += 0.05f;
            if (unk1DC >= 0.0f) {
                unk1DC = 0.0f;
            }
        }
    }
}
// cfCam_accumOffset: builds a scaled offset from (src - dst) and accumulates it
// back into dst via the PS add kernel; when flag is set, src[1] is copied
// straight into dst[1] afterwards.
void cfCam_accumOffset(ml::CVec3* dst, const ml::CVec3* src, int flag, f32 scale) {
    ml::CVec3 tmp20;
    ml::CVec3 tmp14;
    ml::CVec3 tmp8;
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&tmp14.x, &src->x, &dst->x);
    __ml__Q22ml5CVec3CFf(&tmp20.x, &tmp14.x, scale);
    cfCam_psAddVec3(&tmp8, &tmp20, dst);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(dst, &tmp8);
    if (flag != 0) {
        dst->y = src->y;
    }
}
// cfCam_aimOnCollide: distance-gated aim adjustment. Computes arg3 - arg2; when its
// squared length is inside (c70, c74] a collision probe (ScnRes_SegQueryForward_E348, mask
// 0x4a03) runs, and on a hit arg3 is replaced: cfCam_seedProbeVec seeds two temp
// vectors, the normalized difference is scaled by 0.1 and accumulated into v1,
// then arg3 is overwritten with v1. Returns whether the probe hit.
int cf::CfCamFollow::aimOnCollide(float* arg2, float* arg3) {
    ml::CVec3 tmp;
    int hit;
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&tmp.x, arg3, arg2);
    f32 lenSq = cfCam_vecLenSq(&tmp);
    if (lenSq > 9.0f || lenSq < 1e-5f) {
        return 0;
    }
    hit = ScnRes_SegQueryForward_E348(arg3, arg2, 0x4a03, 0, 0) != 0;
    if (hit != 0) {
        ml::CVec3 v1;
        ml::CVec3 v2;
        ml::CVec3 v3;
        __ct__Q22ml5CVec3Fv(&v1);
        __ct__Q22ml5CVec3Fv(&v2);
        cfCam_seedProbeVec(&v1, &v2);
        normalizeSub__Q22ml5CVec3Fv(&tmp);
        __ml__Q22ml5CVec3CFf(&v3.x, &v2.x, 0.1f);
        __apl__Q22ml5CVec3FRCQ22ml5CVec3(&v1.x, &v3.x);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(arg3, &v1);
    }
    return hit;
}
void cfCam_seedProbeVec(ml::CVec3* a, ml::CVec3* b) {
    ScnRes_CopyEntryHead(a, 0);
    ScnRes_CopyEntryMid(b, 0);
}
// cfCam_nop07C0: per-frame follow-camera position update. Clamps the aim (b)
// against collision, applies the ground reset/correction to the eye (+0x34),
// then blends the +0x228 follow rate toward a mode-dependent target and
// accumulates +0x28 into +0x34 (cfCam_accumOffset).
void cf::CfCamFollow::nop07C0(ml::CVec3* a, ml::CVec3* b) {
    ml::CVec3 aim;
    ml::CVec3 eye;
    ml::CVec3 diff;

    __ct__Q22ml5CVec3FRCQ22ml5CVec3(&aim, b);
    andcUnk1D4(0x2000000);
    if (this->testFollowFlag(1) == 0 && unk24C != 0 &&
        this->testFollowFlag(2) == 0) {
        CamEvtLookupStateVal(unk24C);
        unk24C = 0;
    }
    int nearMode = 0;
    if (this->getType() >= 0 && this->getType() <= 1) {
        nearMode = 1;
    }
    int farMode = 0;
    if (this->getType() >= 0x10 && this->getType() <= 0x2B) {
        farMode = 1;
    }
    if (nearMode != 0 || farMode != 0) {
        aimOnCollide(&field_0x64.x, &aim.x);
    }
    __ct__Q22ml5CVec3FRCQ22ml5CVec3(&eye, &mEye);
    int moved = 0;
    int reset = groundReset(&mEye, &field_0x34, &eye);
    if (reset != 0) {
        ml::CVec3 sum;
        ml::CVec3 scaled;
        ml::CVec3 delta;
        cfCamVar_0p4f = 0.5f;
        __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&delta.x, &eye.x, &field_0x34.x);
        __ml__Q22ml5CVec3CFf(&scaled.x, &delta.x, cfCamVar_0p4f);
        cfCam_psAddVec3(&sum, &field_0x34, &scaled);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&eye, &sum);
        moved = 1;
    }
    if (correctCamGround(&aim, a, &field_0x34, reset) != 0) {
        f32 rate;
        unk248 = 30.0f;
        rate = 0.4f;
        if (reset != 0) {
            ml::CVec3 toAim;
            ml::CVec3 eyeToAim;
            f32 aimLenSq;
            f32 eyeLenSq;
            __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&toAim.x, &a->x, &aim.x);
            aimLenSq = cfCam_vecLenSq(&toAim);
            __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&eyeToAim.x, &eye.x, &aim.x);
            eyeLenSq = cfCam_vecLenSq(&eyeToAim);
            if ((this->testFollowFlag(0x40) != 0 ||
                 this->testFollowFlag(0x4000) != 0) &&
                a->y < eye.y) {
                if (cf::CfGameManager::getNullPtrC(8) != 0) {
                    CmText_VariadicNoop(0x80, 0x104, "water high wa:%.3f map:%.3f %.2f %.2f\n", eyeLenSq, aimLenSq,
                                        a->y, eye.y);
                }
                a->y = eye.y;
            }
        }
        __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&diff.x, &a->x, &field_0x34.x);
        if (cfCam_isVecNear0(&diff) == 0) {
            f32 len = cfCam_vecLength(&diff);
            f32 excess = len - 16.0f;
            f32 target;
            if (excess > 0.0 && this->testFollowFlag(0x2000000) == 0) {
                target = excess / 16.0f + rate;
                if (target >= 0.9f) {
                    target = 0.9f;
                }
                unk248 = 0.0f;
            } else if (this->testFollowFlag(0x100) != 0) {
                if (len >= 5.0f) {
                    target = 0.4f;
                } else {
                    if ((this->testFollowFlag(0x40) != 0 &&
                         this->testFollowFlag(0x8000000) != 0) ||
                        this->testFollowFlag(0x4000) != 0) {
                        target = 0.1f;
                    } else if (mType >= 0x10 && mType <= 0x2B) {
                        target = 0.3f;
                        unk228 += (target - unk228) * 0.3f;
                        unk248 = 0.0f;
                    } else {
                        target = 0.2f;
                    }
                    unk228 += (target - unk228) * 0.3f;
                }
            } else {
                this->testFollowFlag(0x4000000);
                target = 0.4f;
                unk228 += (target - unk228) * 0.5f;
            }
            unk228 += (target - unk228) * 0.2f;
            if (cf::CfGameManager::getNullPtrC(8) != 0) {
                CmText_VariadicNoop(0x10, 0x198, "blend:%.2f l:%.2f", unk228, len);
            }
            rate = unk228;
        }
        if (this->testFollowFlag(8) != 0) {
            field_0x34.x += diff.x * rate;
            field_0x34.z += diff.z * rate;
            field_0x34.y = a->y;
        } else {
            ml::CVec3 sum;
            ml::CVec3 scaled;
            __ml__Q22ml5CVec3CFf(&scaled.x, &diff.x, rate);
            cfCam_psAddVec3(&sum, &field_0x34, &scaled);
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x34, &sum);
        }
        cfCamVar_0p4f = 0.4f;
        __as__Q22ml5CVec3FRCQ22ml5CVec3(a, &field_0x34);
        moved = 1;
    } else if (reset != 0) {
        ml::CVec3 sum;
        ml::CVec3 scaled;
        ml::CVec3 delta;
        if (cf::CfGameManager::getNullPtrC(8) != 0) {
            CmText_VariadicNoop(0x10, 0x198, "water:%.2f y:%.3f", cfCamVar_0p4f,
                                eye.y - field_0x34.y);
        }
        __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&delta.x, &eye.x, &field_0x34.x);
        __ml__Q22ml5CVec3CFf(&scaled.x, &delta.x, cfCamVar_0p4f);
        cfCam_psAddVec3(&sum, &field_0x34, &scaled);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x34, &sum);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(a, &field_0x34);
    }
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x64, &aim);
    if (moved == 0) {
        f32 target = 0.4f;
        f32 step = 0.05f;
        if (this->testFollowFlag(0x100) == 0) {
            unk248 = 0.0f;
            step = 0.1f;
        }
        if (unk248 >= 30.0f) {
            unk228 = 0.1f;
        }
        if (this->testFollowFlag(1) != 0) {
            f32 frameRate = CfT_PlayRateGet();
            if (unk224 > 0.0f) {
                unk224 -= CfT_PlayRateGet();
                unk228 = 0.0f;
                if (unk224 <= 0.0f) {
                    unk24C = CamEvtForwardShakeFlag(sCamDefaultTable, 1);
                }
                return;
            }
            unk224 = 0.0f;
            target = 0.4f;
        } else if (unk24C != 0 && this->testFollowFlag(2) != 0) {
            target = 0.4f;
        } else if (this->testFollowFlag(0x10) != 0) {
            unk248 = 0.0f;
            target = 1.0f;
            step = 0.5f;
        }
        if (unk248 <= 0.0f) {
            unk248 = 0.0f;
            unk228 += (target - unk228) * step;
        } else {
            unk248 -= CfT_PlayRateGet();
        }
        cfCam_accumOffset(&field_0x34, &mEye, this->testFollowFlag(8),
                          unk228);
        if (cf::CfGameManager::getNullPtrC(8) != 0) {
            CmText_VariadicNoop(0x10, 0x198, "blend:%.2f %.1f", unk228, unk248);
        }
    }
}
// CfCamFollow::tuneZoomDist: decay/accumulate the camera's +0x23C heading value. When the
// remote pad is absent (cfCam_testUnk04M 0x800000 == 0): the camera-control
// register (camPadBit4Reg) decays +0x23C by cfCamVar_0p13f clamped at
// lbl_eu_80666308; the movement register (camPadBit5Reg) then derives a
// normalized direction (self+0x34 minus self+0x4C), probes it against
// self+0x34 (ScnRes_SegQueryForward_E348, mask 0x4004a03) and - when clear - accumulates
// +0x23C by cfCamVar_0p13f clamped at lbl_eu_80666390. The +0x23C value is
// cached in a local so the clamp compares the register value (retail shape).
void cf::CfCamFollow::tuneZoomDist() {
    if (this->testFlag(0x800000) != 0) {
        return;
    }
    if (camPadBit4Reg(this) != 0) {
        f32 v = unk23C;
        f32 r = v - cfCamVar_0p13f;
        unk23C = r;
        if (r < 2.0f) {
            unk23C = 2.0f;
        }
    }
    if (camPadBit5Reg(this) != 0) {
        ml::CVec3 tmp1;
        ml::CVec3 tmp3;
        ml::CVec3 tmp2;
        __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&tmp1.x, &field_0x34.x,
                      &field_0x4C.x);
        VecMath_NormalizeInPlace(&tmp1);
        __ml__Q22ml5CVec3CFf(&tmp2.x, &tmp1.x, 1.0f);
        cfCam_psAddVec3(&tmp3,
                      &field_0x34,
                      &tmp2);
        int hit = ScnRes_SegQueryForward_E348(&tmp3, &field_0x34, 0x44a03, 0, 0) != 0;
        if (hit != 0) {
            return;
        }
        f32 v = unk23C;
        f32 r = v + cfCamVar_0p13f;
        unk23C = r;
        if (r > 15.0f) {
            unk23C = 15.0f;
        }
    }
}
// CfCamFollow::updateFrame: follow-camera per-frame update (main body). Ramps +0x200 by
// +0x204 toward 1.0 (clearing the 0x800 flag at the cap), slerps between the
// +0x168/+0x174 rotation quats by +0x200, derives the follow-vector set
// (cfCam_getFollowSrc -> subtract/scale/add), drives the +0x244 heading through
// cfCam_dirToAngles / CfCamFollow::selectDistance / cfCam_buildOffset, fans the +0x90 vector out to
// the +0x4C/+0x40/+0x58/+0x64 slots, and mirrors the +0x23C/+0x180/+0x184
// values into the shared 0x80663DE4 / 0x80570A38 globals.
void cf::CfCamFollow::updateFrame() {
    unk200 += unk204;
    if (unk200 >= 1.0f) {
        unk200 = 1.0f;
        this->clearFlag(0x800);
    }
    f32 t = unk200;

    // Written by cfCam_quatToMat33, read as a matrix by CMat33::operator* - retail
    // allocates the full CMat33 (36B), which sets the caller's frame size.
    ml::CMat33 stackD8;
    ml::CQuat stackC8;
    ml::CQuat stackB8;
    __ct__Q22ml6CMat33Fv(&stackD8);
    __ct__Q22ml5CQuatFv(&stackC8);
    __ct__Q22ml5CQuatFv(&stackB8);
    stackC8.setRotZXY(&mRotA);
    cfCam_normQuat(&stackC8);
    stackB8.setRotZXY(&mRotB);
    cfCam_normQuat(&stackB8);
    ml::CQuat stackA8 = cfCam_quatSlerp(stackC8, stackB8, t);
    cfCam_normQuat(&stackA8);
    cfCam_quatToMat33(&stackD8, &stackA8);

    ml::CVec3 stack9C;
    ml::CVec3 stack90;
    ml::CVec3 stack84;
    ml::CVec3 stack78;
    ml::CCol4 stack68;
    ml::CVec3 stack5C;
    ml::CVec3 stack50;
    ml::CVec3 stack44;
    ml::CVec3 stack38;
    ml::CVec3 stack2C;
    ml::CVec3 stack20;
    ml::CVec3 stack14;
    f32 outA;
    f32 outB;
    f32 stack8;

    f32 blendDist = unk200 * (unk20C - unk208) + unk208;
    cfCam_getFollowSrc(&stack9C, this);
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&stack44.x, &stack9C.x, &field_0x198.x);
    __ml__Q22ml5CVec3CFf(&stack50.x, &stack44.x, unk200);
    cfCam_psAddVec3(&stack90,
                  &stack50,
                  &field_0x198);
    setFov(
        unk200 * (4e1f - unk210) + unk210);

    __ct__Q22ml5CVec3Fv(&stack84);
    __ml__Q22ml6CMat33CFRCQ22ml5CVec3(&stack38, &stackD8,
                  __ct__Q22ml5CVec3Ffff(&stack2C, 0.0f, 0.0f, -blendDist));
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&stack84, &stack38);

    mEye.x = stack90.x - stack84.x;
    mEye.z = stack90.z - stack84.z;
    mEye.y = stack90.y + stack84.y;
    unk1F4 = 0.0f;
    unk1DC = 0.0f;
    this->testFlag(0x800);

    unk244 = unk23C + unk240;
    stack8 = mRotA.x - mRotB.x;
    int big = cfCam_absFloat(&stack8) > 0.01f;
    cfCam_dirToAngles(&stack90, &mEye,
                  &field_0x180, big, 0, unk244);

    __ct__Q22ml5CVec3FRCQ22ml5CVec3(&stack78, &field_0x180);
    selectDistance(&outA, &outB);
    f32 sum = stack78.x + degToRad__Q22ml4mathFf(unk21C);
    stack78.x = sum;
    if (sum > cfCamTuneScratch3) {
        stack78.x = cfCamTuneScratch3;
    } else if (sum < outA) {
        stack78.x = outA;
    }
    stack78.x = wrapAnglePi(stack78.x);

    cfCam_buildOffset(&stack20, this, &stack90, &stack78,
                  unk244);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&mTarget, __as__Q22ml5CVec3FRCQ22ml5CVec3(&mEye, &stack20));
    resetHist(&stack90);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x4C, &stack90);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x40, &stack90);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x58, &stack90);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x64, &stack90);
    unk228 = 0.1f;
    int hasUnk80 = 0;
    CScn* scene = CfRes_getScene();
    if (scene != NULL) {
        cfCam_copyBlock16(&stack68, scene->getFadeColor());
        if (stack68.a >= 0.9f) {
            hasUnk80 = 1;
        }
    }
    if (hasUnk80 == 0) {
        __ct__Q22ml5CVec3FRCQ22ml5CVec3(&stack5C, &mEye);
        nop07C0(&stack5C, &stack90);
    } else {
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x34, &mEye);
    }
    cfCam_psAddVec3(&stack14,
                  &stack90,
                  &field_0x1C8);
    applyRelPos(&field_0x34, &stack14, 0, cfCamVar_40p0f,
                  0.0f);
    cfCamFollowDistance = unk23C;
    cfCamFollowRelativePos.x = field_0x180.x;
    cfCamFollowRelativePos.y = field_0x180.y;
}
// cfCam_normQuat
// Out of line (unit flag -inline noauto): retail callers keep the `bl cfCam_normQuat` instead of an inlined
// PSQUATNormalize.
ml::CQuat* cfCam_normQuat(ml::CQuat* q) {
    PSQUATNormalize(*q, *q);
    return q;
}
// Spherical interpolation from `a` (t = 0) to `b` (t = 1) along the shorter arc.
ml::CQuat cfCam_quatSlerp(const ml::CQuat& a, const ml::CQuat& b, float t) {
    float dot = PSQUATDotProduct(a, b);
    ml::CQuat target;
    if (dot < 0.0f) {
        dot = -dot;
        target = -b;
    } else {
        target = b;
    }
    if (dot >= 1.0f) {
        dot = 1.0f;
    }
    float angle = ml::math::acos(dot);
    if (ml::math::abs(angle) < ml::epsilon) {
        return target;
    }
    float invSin = 1.0f / ml::math::sin(angle);
    float weightA = invSin * ml::math::sin((1.0f - t) * angle);
    float weightB = invSin * ml::math::sin(t * angle);
    return a * weightA + target * weightB;
}
// cfCam_quatToMat33: quaternion -> 3x3 rotation matrix.
void cfCam_quatToMat33(ml::CMat33* out, const ml::CQuat* q) {
    f32 x2 = q->x + q->x;
    f32 y2 = q->y + q->y;
    f32 z2 = q->z + q->z;
    f32 xx = q->x * x2;
    f32 xy = q->x * y2;
    f32 xz = q->x * z2;
    f32 yy = q->y * y2;
    f32 yz = q->y * z2;
    f32 zz = q->z * z2;
    f32 wx = q->w * x2;
    f32 wy = q->w * y2;
    f32 wz = q->w * z2;
    out->m[0][0] = 1.0f - (yy + zz);
    out->m[0][1] = xy - wz;
    out->m[0][2] = xz + wy;
    out->m[1][0] = xy + wz;
    out->m[1][1] = 1.0f - (xx + zz);
    out->m[1][2] = yz - wx;
    out->m[2][0] = xz - wy;
    out->m[2][1] = yz + wx;
    out->m[2][2] = 1.0f - (xx + yy);
}
void cfCam_copyBlock16(ml::CCol4* dst, const ml::CCol4* src) {
    *dst = *src;
}
// CfCamFollow::advanceFollowCam: follow-camera per-frame update. The cfCam_getBit9_04 gate ramps
// +0x200 by +0x204 and - once it hits 1.0 - clears the 0x8000 pad flag
// (cfCam_andcUnk04). The 0x400 pad flag drives +0x23C toward the
// (1.0 - +0x200) * +0x218 + +0x20C blend, reset to +0x20C at the cap. The
// cfCam_getBit12_04 gate decays +0x21C (multipliers chosen by the 0x1000 flag
// and the |+0x21C| magnitude) and snaps it to 0 when small. With the gate
// again, the +0x168/+0x174 rotation vectors build two quats (setRotZXY +
// normalize), slerped by +0x200 (cfCam_quatSlerp) and applied to +0x70 via
// cfCam_quatToMat33; the +0x23C + +0x240 offset is then written into +0x28,
// +0x244 and +0x1F4, and the result is pushed through cfCam_dirToAngles /
// cfCam_buildOffset before the vtable-slot-0x3C blend update.
void cf::CfCamFollow::advanceFollowCam(ml::CVec3* arg2) {
    if (this->getFlagBit9() != 0) {
        unk200 += unk204;
        if (unk200 >= 1.0f) {
            unk200 = 1.0f;
            if (this->testFlag(0x8000) != 0) {
                this->clearFlag(0x8000);
            }
        }
    }
    if (this->testFlag(0x400) != 0) {
        unk23C = (1.0f - unk200) * unk218 + unk20C;
        if (unk200 >= 1.0f) {
            this->clearFlag(0x400);
            unk23C = unk20C;
        }
    }
    if (this->getFlagBit12() != 0) {
        if (this->testFollowFlag(0x1000) != 0) {
            unk21C *= 0.8f;
        } else if (cfCam_absFloat(&unk21C) > 0.05f) {
            unk21C *= 0.75f;
        } else {
            unk21C *= 0.4f;
        }
        if (cfCam_absFloat(&unk21C) < ml::epsilon) {
            unk21C = 0.0f;
            this->clearFlag(0x1000);
        }
    }
    if (this->getFlagBit9() != 0) {
        if (unk200 >= 1.0f) {
            this->clearFlagBits1200();
        }
        ml::CMat33 stack70; // written by cfCam_quatToMat33, read as a matrix by CMat33::operator*
        ml::CQuat stack60;
        ml::CQuat stack50;
        // Only the x lane is live when cfCam_absFloat reads this temp; retail
        // allocates a single float at sp+0x8 (the dead y/z lanes alias the
        // already-consumed stackC above it).
        f32 stack8;
        f32 t = unk200;
        f32 relSpan = unk23C + unk240;
        __ct__Q22ml6CMat33Fv(&stack70);
        __ct__Q22ml5CQuatFv(&stack60);
        __ct__Q22ml5CQuatFv(&stack50);
        stack60.setRotZXY(&mRotA);
        cfCam_normQuat(&stack60);
        stack50.setRotZXY(&mRotB);
        cfCam_normQuat(&stack50);
        ml::CQuat stack40 = cfCam_quatSlerp(stack60, stack50, t);
        ml::CVec3 stack30;
        ml::CVec3 stack24;
        ml::CVec3 stack18;
        ml::CVec3 stackC;
        cfCam_normQuat(&stack40);
        cfCam_quatToMat33(&stack70, &stack40);
        __ct__Q22ml5CVec3Fv(&stack30);
        __ml__Q22ml6CMat33CFRCQ22ml5CVec3(&stack24, &stack70,
                      __ct__Q22ml5CVec3Ffff(&stack18, 0.0f, 0.0f, -relSpan));
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&stack30, &stack24);
        mEye.x = arg2->x - stack30.x;
        mEye.z = arg2->z - stack30.z;
        mEye.y = arg2->y + stack30.y;
        unk1F4 = 0.0f;
        unk244 = relSpan;
        stack8 = mRotA.x - mRotB.x;
        int flag = cfCam_absFloat(&stack8) > 0.01f;
        // Retail loads unk244 into f1 for the trailing (unused) float
        // param of cfCam_dirToAngles, then reloads it for cfCam_buildOffset after the
        // call clobbers f1 - the double lfs at sp+... in retail comes from this.
        cfCam_dirToAngles(arg2, &mEye,
                      &field_0x180, flag, 0,
                      unk244);
        cfCam_buildOffset(&stackC, this, arg2, &field_0x180,
                      unk244);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&mEye, &stackC);
        f32 v = unk200 * (40.0f - unk210) + unk210;
        setFov(v);
    }
}
// Retail cfCam_getBit12_04: flag bit of the +4 word.
int cf::CfCam::getFlagBit12() {
    return (field_0x04 >> 12) & 1;
}
// Retail cfCam_clearBits1200: clear the 0x1200-bit pair in the +4 word.
void cf::CfCam::clearFlagBits1200() {
    field_0x04 &= 0xFFFFEDFFu;
}
// cfCam_applyRelPos: camera-relative position update. Copies src into the +0x1C
// vec3, accumulates the +0x1DC follow distance into its y (offset 0x20),
// mirrors the +0x180/+0x184 floats into the shared cfCamFollowRelativePos vec3, then
// - when the sibling gate cfCam_getSignBit04 passes - applies f2 through
// ScnCamPointAt on the scene camera (+0x160) and stores f1 into the
// scene camera's FOV via cfCam_setScnFovY.
// Out of line (unit flag -inline noauto): retail CfCamFollow::updateFrame keeps a `bl cfCam_applyRelPos` instead of the
// inlined body (which would also drag its tail globals into the caller).
void cf::CfCamFollow::applyRelPos(const ml::CVec3* src, const ml::CVec3* arg, int c, float f1, float f2) {
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&mTarget, src);
    mTarget.y += unk1DC;
    cfCamFollowRelativePos.x = field_0x180.x;
    cfCamFollowRelativePos.y = field_0x180.y;
    if (this->getFlagBit31() != 0) {
        ScnCamPointAt(mScnCamera, &mTarget, arg, f2);
        cfCam_setScnFovY(mScnCamera, f1);
    }
}
void cfCam_setScnFovY(CScnItemCamera* cam, f32 fovY) {
    cam->mFovY = fovY;
    cam->depthUp();
}
void cf::CfCamFollow::postUpdate() {}
// Retail cfCam_nopVirtFloat: empty body.
void cf::CfCam::nopVirtFloat(float f) { (void)f; }
// cfCam_probeCamPos: camera-position update. Probes arg1 against arg2
// (ScnRes_SegQueryForward_E348, mask arg3); on a hit the shared 0x80570A50 / 0x80570A5C
// vec3s are seeded by cfCam_seedProbeVec. Then the per-frame object
// (cfCam_getColiManager) is enumerated with ColiQuerySegment(obj, arg1, arg2, 5, 0);
// when it returns non-null, v1/v2 snapshot the object's position/camera
// slots (cfCam_getColiAabbMin / cfCam_getColiAabbMax) and - if the probe hit and the new
// distance (cfCam_distSqVec3 squared length) is closer than the stored one -
// the shared vec3s are updated. Returns whether the probe hit or the
// enumeration produced a result.
int cfCam_probeCamPos(ml::CVec3* arg1, ml::CVec3* arg2, int arg3) {
    int ret = ScnRes_SegQueryForward_E348(arg1, arg2, arg3, 0, 0);
    int probe = (int)(((unsigned int)(-ret) | (unsigned int)ret) >> 31);
    if (probe != 0) {
        cfCam_seedProbeVec(&cfCamProbeVec,
                      &cfCamProbeNormal);
    }
    CTaskColiManager* coli = cfCam_getColiManager();
    int r = ColiQuerySegment(coli, arg1, arg2, 5, 0);
    if (r != 0) {
        ml::CVec3 v1;
        ml::CVec3 v2;
        __ct__Q22ml5CVec3Fv(&v1);
        __ct__Q22ml5CVec3Fv(&v2);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&v1, cfCam_getColiAabbMin(cfCam_getColiManager()));
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&v2, cfCam_getColiAabbMax(cfCam_getColiManager()));
        if (probe != 0) {
            f32 f = cfCam_distSqVec3(arg1,
                                  &cfCamProbeVec);
            if (cfCam_distSqVec3(arg1,
                              &v1) < f) {
                __as__Q22ml5CVec3FRCQ22ml5CVec3(&cfCamProbeVec, &v1);
                __as__Q22ml5CVec3FRCQ22ml5CVec3(&cfCamProbeNormal, &v2);
            }
        } else {
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&cfCamProbeVec, &v1);
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&cfCamProbeNormal, &v2);
        }
    }
    int result = 0;
    if (probe != 0 || r != 0) {
        result = 1;
    }
    return result;
}
CTaskColiManager* cfCam_getColiManager() { return sEneColiProbe; }
ml::CVec3* cfCam_getColiAabbMin(CTaskColiManager* coli) { return &coli->mHitPos; }
ml::CVec3* cfCam_getColiAabbMax(CTaskColiManager* coli) { return &coli->mHitNormal; }
int cfCam_probeKeepClosest(ml::CVec3* out, u32 probeArg, f32 lift, f32 rayArg) {
    bool probe = ScnRes_VertRayForward_E398(out, probeArg, 0, 0, lift, rayArg) != 0;
    if (probe != 0) {
        cfCam_seedProbeVec(&cfCamProbeVec,
                      &cfCamProbeNormal);
    }
    ml::CVec3 tmp;
    __ct__Q22ml5CVec3FRCQ22ml5CVec3(&tmp, out);
    tmp.y += lift;
    CTaskColiManager* coli = cfCam_getColiManager();
    int hit = ColiQuerySegment(coli, out, &tmp, 5, 0);
    if (hit != 0) {
        ml::CVec3 posA;
        ml::CVec3 posB;
        __ct__Q22ml5CVec3Fv(&posA);
        __ct__Q22ml5CVec3Fv(&posB);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&posA, cfCam_getColiAabbMin(cfCam_getColiManager()));
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&posB, cfCam_getColiAabbMax(cfCam_getColiManager()));
        if (probe != 0) {
            // keep the shared globals only when the new camera is closer
            f32 best = cfCam_distSqVec3(out,
                                     &cfCamProbeVec);
            f32 d = cfCam_distSqVec3(out,
                                  &posA);
            if (d < best) {
                __as__Q22ml5CVec3FRCQ22ml5CVec3(&cfCamProbeVec, &posA);
                __as__Q22ml5CVec3FRCQ22ml5CVec3(&cfCamProbeNormal, &posB);
            }
        } else {
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&cfCamProbeVec, &posA);
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&cfCamProbeNormal, &posB);
        }
    }
    return probe != 0 || hit != 0 ? 1 : 0;
}
// cfCam_copyProbeHit: copy the two shared camera-relative position globals
// (cfCamProbeVec / &cfCamProbeNormal) into the caller's vectors.
void cfCam_copyProbeHit(ml::CVec3* a, ml::CVec3* b) {
    __as__Q22ml5CVec3FRCQ22ml5CVec3(a, &cfCamProbeVec);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(b, &cfCamProbeNormal);
}
// CfCamFollow::canAimFree: usable when neither the 0x40000 pad-state bit nor the
// 0x10000000 follow-cam flag bit is set.
int cf::CfCamFollow::canAimFree() {
    int result = 0;
    if (this->testFlag(0x40000) == 0 && this->testFollowFlag(0x10000000) == 0) {
        result = 1;
    }
    return result;
}
// cfCam_scaleClamp: scale-and-clamp of *out driven by a*c. Small steps just
// apply the lbl_eu_806662F8 gain; larger steps pick a division ratio from
// distance bands, then blend *out toward that ratio while keeping its sign
// relative to b and clamping magnitude to |b|.
// `a` arrives as a double and is narrowed (frsp) before the single-precision
// multiply. Residual: retail places b's spill slot at sp+0xC and t at sp+0x8
// (ours swaps them).
void cfCam_scaleClamp(f32* out, double a, f32 b, f32 c) {
    f32 ratio;
    if (c > 2.0f) {
        c = 2.0f;
    }
    f32 t = a;
    t *= c;
    if (cfCam_absFloat(&t) <= 0.1f) {
        *out = 0.3f * t;
    } else {
        f32 g = 0.3f;
        f32 mag = cfCam_absFloat(&t);
        int overCap = mag >= 18.0f;
        if (overCap) {
            g = 0.7f;
            ratio = t / 15.0f;
        } else if (mag >= 1e+01f) {
            g = 0.5f;
            ratio = t / 2e+01f;
        } else if (mag >= 5.0f) {
            g = 0.5f;
            ratio = t / 3e+01f;
        } else {
            ratio = t / 40.0f;
        }
        f32 magRatio = cfCam_absFloat(&ratio);
        f32 magOut = cfCam_absFloat(out);
        if (b * *out < 0.0f) {
            ratio = t / 3e+01f;
            magRatio = cfCam_absFloat(&ratio);
            *out = -*out;
            if (g < 0.5f) {
                g = 0.5f;
            }
        }
        if (magOut < 0.01f) {
            *out = ratio;
        } else if (magRatio > magOut) {
            *out += g * (ratio - *out);
        }
    }
    if (b * *out < 0.0f) {
        *out = -*out;
    }
    if (cfCam_absFloat(out) > cfCam_absFloat(&b)) {
        *out = b;
    }
}
// CfCamFollow::nop2194: follow-camera distance / pitch tracking. Pulls the eye (+0x28)
// toward the follow distance, tracks the target velocity (+0x18C) into the
// +0x240 lag, probes the ground slope ahead of the target actor (cfCamProbeVec
// samples) and cliff edges in front of it, then steers the pitch offset +0x21C
// (rate +0x220/+0x234) from the slope. Returns whether the eye distance error
// exceeded the tolerance.
bool cf::CfCamFollow::nop2194(ml::CVec3* target) {
    ml::CVec3 dir;
    ml::CVec3 rel;
    ml::CVec3 vel;
    ml::CVec3 probe;
    ml::CVec3 slope;
    ml::CVec3 base;
    ml::CVec3 fwd;
    ml::CVec3 unused;
    ml::CVec3 hitPos;
    ml::CVec3 hitAux;
    ml::CVec3 from;
    ml::CVec3 up;
    ml::CVec3 toEye;
    int fallMode;
    int probeMode;
    bool far;
    cf::CfObjectActor* owner;
    int missCount;
    int dropCount;
    int lowIdx;
    int low2Idx;
    int aiming;
    f32 speed;
    f32 blend;
    f32 slopeRate;
    __ct__Q22ml5CVec3Fv(&dir);
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&toEye.x, &mEye.x, &target->x);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&dir, &toEye);
    dir.y = 0.0f;
    f32 dist = VecMath_NormalizeRetMag(&dir);
    if (this->testFollowFlag(0x200000) != 0) {
        return false;
    }
    f32 horiz = unk244 * cos__Q22ml4mathFf(field_0x180.x);
    f32 distErr = dist - horiz;
    far = cfCam_absFloat(&distErr) > 0.01f;
    andcUnk1D4(0x4000000);
    if (cf::CfGameManager::isGlobalCamFlagSet(0x200)) {
        return far;
    }

    int manual = 0;
    if (this->isModeOff() || this->testFlag100() ||
        this->testFollowFlag(0x100000) != 0) {
        manual = 1;
    }
    if (manual != 0) {
        if (unk164 != 0) {
            ml::CVec3 offset;
            mEye.x += field_0x18C.x;
            mEye.z += field_0x18C.z;
            cfCam_buildOffset(&offset, this, target, &field_0x180, unk244);
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&mEye, &offset);
        }
    } else {
        if (far) {
            f32 step;
            if (cfCam_absFloat(&distErr) > 0.05f) {
                step = distErr;
            } else {
                step = 0.5f * distErr;
            }
            mEye.x -= dir.x * step;
            mEye.z -= dir.z * step;
        }
        if (this->testFollowFlag(0x400) != 0 && this->testFollowFlag(0x800) == 0) {
            __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&rel.x, &mEye.x, &target->x);
            f32 radius = unk244;
            f32 pitch = field_0x180.x;
            f32 yaw = cfCam_yawFromVec(&rel);
            if (clampHeading(&yaw) != 0) {
                pitch = wrapAnglePi(pitch);
                yaw = wrapAnglePi(yaw);
                f32 horiz = radius * cos__Q22ml4mathFf(pitch);
                mEye.x = horiz * sin__Q22ml4mathFf(yaw) + target->x;
                mEye.z = horiz * cos__Q22ml4mathFf(yaw) + target->z;
                field_0x180.y = yaw;
            }
        }
    }

    if (unk164 != 0) {
        __ct__Q22ml5CVec3FRCQ22ml5CVec3(&vel, &field_0x18C);
        VecMath_NormalizeRetMag(&vel);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&vel, &field_0x18C);
        vel.y = 0.0f;
        f32 hspeed = VecMath_NormalizeRetMag(&vel);
        f32 facing = dot__Q22ml5CVec3FRCQ22ml5CVec3RCQ22ml5CVec3(&vel.x, &dir.x);

        cf::CActParamAnimGame* child = static_cast<cf::CfObjectMove*>(unk164)->getAnimTarget();
        fallMode = 0;
        int falling = 0;
        if (child != 0 && child->getBit19_0C() != 0 && field_0x18C.y < 0.0f) {
            falling = 1;
        }
        if (falling != 0 && cf::CfGameManager::isSceneReadyForInput() != 0) {
            fallMode = 1;
        }

        blend = 0.09f;
        if (hspeed > 0.06f) {
            if (cfCam_absFloat(&facing) > 0.1f) {
                if (hspeed > 0.1f) {
                    unk240 += 0.05f;
                } else {
                    unk240 += 0.01f;
                }
                if (unk240 > cfCamVar_0p5f_alt3) {
                    unk240 = cfCamVar_0p5f_alt3;
                }
            }
        } else if (hspeed < 0.01f) {
            unk240 -= 0.1f * unk240;
            if (cfCam_absFloat(&unk240) < 0.01f) {
                unk240 = 0.0f;
            }
        }

        __as__Q22ml5CVec3FRCQ22ml5CVec3(&vel, &field_0x18C);
        speed = VecMath_NormalizeRetMag(&vel);
        owner = MapFx_ResolveOwner(unk164);
        cf::CfObjectActor* actor = owner;
        int canProbe = 0;
        probeMode = 0;
        if (owner != 0 && fallMode == 0 &&
            (owner)->queryVoxArts(4) == 0 &&
            canAimFree() != 0 && this->testFollowFlag(8) == 0 &&
            this->testFollowFlag(0x400) == 0 &&
            this->testFlag(0x1000000) == 0) {
            canProbe = 1;
        }
        if (canProbe != 0 && cf::CfGameManager::isSceneReadyForInput() != 0) {
            probeMode = 1;
        }
        bool timer = cf::CfGameManager::isTimerActive();
        if (this->isModeOff()) {
            this->setFlag(0x100000, 1);
        } else if (speed >= 0.01f) {
            this->clearFlag(0x100000);
        }

        f32 slopeY = vel.y;
        missCount = 0;
        dropCount = 0;
        slopeRate = unk230;
        if (this->testFollowFlag(0x40) == 0 && this->testFollowFlag(0x80) != 0 &&
            cf::CfGameManager::getEffectFlagState() != 0 && this->testFollowFlag(1) == 0 &&
            speed > 0.01f) {
            f32 low = 1.0f;
            f32 low2 = low;
            lowIdx = 0;
            low2Idx = 0;
            ml::CVec3 lift;
            ml::CVec3 pts[4];
            cfCam_psAddVec3(&probe, actor->CfObject_getPosVector(),
                            (ml::CVec3*)__ct__Q22ml5CVec3Ffff(&lift, 0.0f, 1.1f, 0.0f));
            __ct__Q22ml5CVec3Fv(&pts[0]);
            __ct__Q22ml5CVec3Fv(&pts[1]);
            __ct__Q22ml5CVec3Fv(&pts[2]);
            __ct__Q22ml5CVec3Fv(&pts[3]);
            int count = 0;
            ml::CVec3* pt = pts;
            for (int i = 0; i < 4; i++) {
                probe.x += 0.8f * vel.x;
                probe.z += 0.8f * vel.z;
                if (cfCam_probeKeepClosest(&probe, 0x44A05, -5.0f, 0.0f) == 0) {
                    break;
                }
                __as__Q22ml5CVec3FRCQ22ml5CVec3(pt, &cfCamProbeVec);
                f32 w = cfCamProbeNormal.y;
                if (w <= low) {
                    low2 = low;
                    low2Idx = lowIdx;
                    low = w;
                    lowIdx = i;
                } else if (w < low2) {
                    low2 = w;
                    low2Idx = i;
                }
                probe.y = 1.1f + cfCamProbeVec.y;
                count++;
                pt++;
            }
            if (count >= 2) {
                __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&slope.x, &pts[count - 1].x, &pts[0].x);
                if (lowIdx > low2Idx) {
                    ml::CVec3 d;
                    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&d.x, &pts[lowIdx].x, &pts[low2Idx].x);
                    __as__Q22ml5CVec3FRCQ22ml5CVec3(&slope, &d);
                } else if (lowIdx == 0 && low2Idx == 0) {
                    ml::CVec3 d;
                    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&d.x, &pts[1].x, &pts[0].x);
                    __as__Q22ml5CVec3FRCQ22ml5CVec3(&slope, &d);
                }
                VecMath_NormalizeRetMag(&slope);
                f32 w = 0.7f * low + 0.3f * low2;
                if (w < 0.96f) {
                    slopeRate = 0.8f * w + 0.2f * unk230;
                } else {
                    slopeRate = 0.4f * w + 0.6f * unk230;
                }
                slopeY = slope.y;
            }
        }

        if (this->testFollowFlag(0x40) == 0 && probeMode != 0 && !timer &&
            this->testFlag(0x100000) == 0 &&
            cf::CfGameManager::getEffectFlagState() != 0 && cfCam_getE24Bit6() == 0 &&
            !cf::CfGameManager::isSceneActive() && this->testFollowFlag(1) == 0 &&
            speed > 0.01f) {
            __ct__Q22ml5CVec3FRCQ22ml5CVec3(&base, actor->CfObject_getPosVector());
            if (this->testFollowFlag(0x40000) != 0) {
                base.y += 1.8f;
            } else {
                base.y += 1.1f;
            }
            __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&fwd.x, &base.x, &field_0x34.x);
            if (cfCam_isVecNear0(&fwd) != 0) {
                f32 heading = actor->cf::CfObject::CfObject_getMoveHeadAngle();
                fwd.x = sin__Q22ml4mathFf(heading);
                fwd.z = cos__Q22ml4mathFf(heading);
            } else {
                fwd.y = 0.0f;
                VecMath_NormalizeInPlace(&fwd);
            }
            __ct__Q22ml5CVec3Fv(&unused);
            __ct__Q22ml5CVec3Fv(&hitPos);
            __ct__Q22ml5CVec3Fv(&hitAux);
            __ct__Q22ml5CVec3Fv(&from);
            ml::CVec3 start;
            ml::CVec3 back;
            __ml__Q22ml5CVec3CFf(&back.x, &fwd.x, 7.0f);
            cfCam_psAddVec3(&start, actor->CfObject_getPosVector(), &back);
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&from, &start);
            bool blocked = false;
            f32 h = 0.4f;
            for (int i = 0; i < 8; i++) {
                ml::CVec3 b;
                ml::CVec3 a;
                __ct__Q22ml5CVec3Ffff(&up, 0.0f, h, 0.0f);
                cfCam_psAddVec3(&a, &from, &up);
                cfCam_psAddVec3(&b, actor->CfObject_getPosVector(), &up);
                blocked |= cfCam_probeCamPos(&b, &a, 0x44A05);
                h += 0.1f;
            }
            if (!blocked) {
                f32 dropLimit = ScnRes_slopeCos45;
                for (int i = 0; i < 8; i++) {
                    __as__Q22ml5CVec3FRCQ22ml5CVec3(&from, &base);
                    ml::CVec3 step;
                    __ml__Q22ml5CVec3CFf(&step.x, &fwd.x, 1.0f);
                    __apl__Q22ml5CVec3FRCQ22ml5CVec3(&base.x, &step.x);
                    ml::CVec3 ahead;
                    cfCam_psAddVec3(&ahead, &base, &fwd);
                    if (cfCam_probeCamPos(&ahead, &from, 0x4A05) != 0) {
                        break;
                    }
                    if (cfCam_probeKeepClosest(&base, 0x4A05, -5.0f, 0.0f) == 0) {
                        missCount++;
                        if (missCount >= 2) {
                            break;
                        }
                        continue;
                    }
                    cfCam_copyProbeHit(&hitPos, &hitAux);
                    if (hitAux.y < dropLimit) {
                        ml::CVec3 edge;
                        ml::CVec3 far10;
                        __ml__Q22ml5CVec3CFf(&far10.x, &fwd.x, 10.0f);
                        cfCam_psAddVec3(&edge, &base, &far10);
                        if (cfCam_probeCamPos(&edge, &from, 0x4A05) != 0) {
                            break;
                        }
                    }
                    if (hitAux.y < dropLimit) {
                        dropCount++;
                    } else {
                        missCount = 0;
                        dropCount = 0;
                        hitPos.y += 1.1f;
                        base.y = hitPos.y;
                    }
                }
                if (dot__Q22ml5CVec3FRCQ22ml5CVec3RCQ22ml5CVec3(&fwd.x, &vel.x) < 0.0f) {
                    missCount = 0;
                }
            }
        }

        if (this->testFollowFlag(0x40000) != 0) {
            missCount = 0;
        }
        aiming = this->testFollowFlag(0x400);
        f32 pitchOfs = cfCam_mulSda2Const(field_0x180.x) - cfCamVar_7p5f;
        f32 pitch = pitchOfs + unk21C;
        setClear1D4(0x4000000, facing > 0.0f);
        f32 scale = 1.0f;
        if (unk164 != 0 && unk164->CfObject_getCurrentTarget() != 0) {
            f32 v = static_cast<CActInput*>(unk164->CfObject_getCurrentTarget())->getField14();
            scale = v;
            if (v > 3.0f) {
                scale = 3.0f;
            } else if (v < 0.1f) {
                scale = 0.1f;
            }
        }
        if (missCount < 2) {
            unk258 = 0;
        }

        if (probeMode != 0 && (missCount >= 2 || dropCount >= 4)) {
            if (cf::CfGameManager::getNullPtrC(8) != 0) {
                CmText_VariadicNoop(0xC0, 0x70, "cliff adj:%d",
                                    missCount > dropCount ? missCount : dropCount);
            }
            if (missCount >= 2) {
                unk258 += 2;
            } else {
                unk258 += 1;
            }
            s16 n = unk258;
            s16 c;
            if (n < 0) {
                c = 0;
            } else {
                c = 0x1000;
                if (n <= 0x1000) {
                    c = n;
                }
            }
            unk258 = c;
            if (unk258 >= 2) {
                this->setFlag(0x10000, 1);
                if (pitch < 35.0f) {
                    unk21C += 1.0f;
                }
            }
        } else if (speed > 0.01f && (probeMode != 0 || aiming != 0)) {
            f32 decay = 0.25f;
            if (this->testFlag(0x10000) != 0) {
                decay *= 8.0f;
            }
            if (aiming != 0) {
                blend = 0.8f;
            } else {
                blend = cfCam_sineBlend(1, slopeRate);
            }
            if (!(this->testFollowFlag(0x200) != 0 && speed < 0.25f)) {
                if (cfCam_absFloat(&slopeY) < 0.06f && aiming == 0) {
                    if (unk234 <= 0.01f) {
                        unk234 = cfCam_absFloat(&unk21C) / 30.0f;
                    } else {
                        f32 r = cfCam_absFloat(&unk21C) / 30.0f;
                        if (r > unk234) {
                            unk234 = r;
                        }
                    }
                    if (0.0f == unk21C) {
                        unk21C = 0.0f;
                    } else if (unk21C > 0.0f) {
                        unk21C -= unk234 * scale;
                        if (unk21C < 0.0f) {
                            unk21C = 0.0f;
                            unk234 = 0.0f;
                        }
                    } else if (unk21C < 0.0f) {
                        unk21C += unk234 * scale;
                        if (unk21C > 0.0f) {
                            unk21C = 0.0f;
                            unk234 = 0.0f;
                        }
                    }
                    if (this->testFlag(0x10000) != 0 &&
                        cfCam_absFloat(&unk21C) <= ml::epsilon) {
                        this->clearFlag(0x10000);
                    }
                } else {
                    f32 gain = 2.0f / cfCamVar_30p0f_alt3;
                    if (aiming != 0) {
                        if (cfCam_absFloat(&field_0x18C.y) > cfCam_absFloat(&field_0x18C.x) &&
                            cfCam_absFloat(&field_0x18C.y) > cfCam_absFloat(&field_0x18C.z)) {
                            slopeY = 10.0f * field_0x18C.y;
                            if (slopeY > 0.3f) {
                                slopeY = 0.3f;
                            } else if (slopeY < -0.3f) {
                                slopeY = -0.3f;
                            } else if (cfCam_absFloat(&field_0x18C.y) < 0.005f) {
                                slopeY = 0.0f;
                            }
                        } else {
                            slopeY = 0.0f;
                        }
                    } else if (facing > 0.0f) {
                        slopeY = -slopeY;
                    }
                    int settling = 0;
                    if (this->testFlag(0x10000) != 0 && unk21C > cfCamVar_30p0f_alt2) {
                        settling = 1;
                    }
                    int canMove = 1;
                    if (!(blend >= 0.05f) && this->testFlag(0x10000) == 0) {
                        canMove = 0;
                    }
                    if (settling != 0) {
                        if (unk21C > 0.0f) {
                            unk21C -= decay;
                            if (unk21C <= cfCamVar_30p0f_alt2) {
                                this->clearFlag(0x10000);
                            }
                        }
                    } else if (slopeY > 0.0f) {
                        f32 limit = cfCamVar_20p0f_alt3 * blend;
                        cfCam_scaleClamp(&unk220, -limit - pitch,
                                         scale * (cfCamVar_20p0f_alt3 * (-slopeY * gain)), scale);
                        f32 d = unk220;
                        if (pitch > -limit && canMove != 0) {
                            pitch += d;
                            unk21C += d;
                            if (pitch < -limit) {
                                unk21C = -limit - pitchOfs;
                                this->clearFlag(0x10000);
                            }
                        } else if (pitch < -limit && canMove != 0 && pitchOfs > -limit) {
                            pitch -= d;
                            unk21C -= d;
                            if (pitch > -limit) {
                                unk21C = -limit - pitchOfs;
                                this->clearFlag(0x10000);
                            }
                        }
                    } else if (slopeY < 0.0f) {
                        f32 limit = 1.2f * (cfCamVar_30p0f_alt2 * blend);
                        cfCam_scaleClamp(&unk220, limit - pitch,
                                         scale * (cfCamVar_30p0f_alt2 * (-slopeY * gain)), scale);
                        f32 d = unk220;
                        if (pitch < limit && canMove != 0) {
                            pitch += d;
                            unk21C += d;
                            if (pitch > limit) {
                                unk21C = limit - pitchOfs;
                            }
                        } else if (pitch > limit && canMove != 0 && pitchOfs < limit) {
                            pitch -= d;
                            unk21C -= d;
                            if (pitch < limit) {
                                unk21C = limit - pitchOfs;
                                this->clearFlag(0x10000);
                            }
                        }
                    } else if (0.0f == unk21C) {
                        unk21C = 0.0f;
                    } else if (unk21C > 0.0f) {
                        unk21C -= 0.5f;
                        if (unk21C < 0.0f) {
                            unk21C = 0.0f;
                            unk234 = 0.0f;
                        }
                    } else if (unk21C < 0.0f) {
                        unk21C += 0.5f;
                        if (unk21C > 0.0f) {
                            unk21C = 0.0f;
                            unk234 = 0.0f;
                        }
                    }
                }
            }
        } else if (fallMode != 0) {
            if (canAimFree() != 0) {
                if (ScnRes_VertRayForward_E398(unk164->CfObject_getPosVector(), 0x44A03, 0, 0,
                                               -2.0f, 0.0f) > 0) {
                    blend = 0.02f;
                }
                f32 maxPitch = cfCamVar_45p0f;
                f32 d = blend * (-vel.y * maxPitch);
                pitch += d;
                unk21C += d;
                if (pitch > maxPitch) {
                    unk21C = maxPitch - pitchOfs;
                }
            }
            this->setFlag(0x10000, 1);
        }
    }
    return far;
}
int CActParamAnim::getBit19_0C() {
    return (field0C >> 19) & 1;
}
int cfCam_getE24Bit6() {
    return (gmGameFlags >> 6) & 1;
}
f32 CActInput::getField14() { return mField14; }
// cfCam_buildOffset: follow-camera offset vector builder. With the 0x200 script
// gate set (nonzero), out just copies the +0x34 position. Otherwise dir is blended
// toward self+0x28 by a yaw-scaled normalized XZ direction, lifted by the
// pitch sine term clamped by the sign-gated constants.
void cfCam_buildOffset(ml::CVec3* out, cf::CfCamFollow* cam,
                                        const ml::CVec3* dir, const ml::CVec3* angles,
                                        float f) {
    if (cf::CfGameManager::isGlobalCamFlagSet(0x200) != 0) {
        __ct__Q22ml5CVec3FRCQ22ml5CVec3(out, &cam->field_0x34);
        return;
    }
    f32 lift = f * sin__Q22ml4mathFf(angles->x);
    f32 push = f * cos__Q22ml4mathFf(angles->x);
    if (cfCamTuneInitFlag != 0) {
        if (angles->x < 0.0f) {
            lift = 0.8f * sin__Q22ml4mathFf(angles->x);
        } else {
            lift *= 1.25f;
        }
    } else {
        if (angles->x < 0.0f) {
            lift *= cfCamVar_1p25f;
        } else {
            lift *= 1.25f;
        }
    }
    ml::CVec3 blend;
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&blend.x, &cam->mEye.x,
                  &dir->x);
    blend.y = 0.0f;
    VecMath_NormalizeInPlace(&blend);
    ml::CVec3 res;
    __ct__Q22ml5CVec3Fv(&res);
    res.x = blend.x * push + dir->x;
    res.z = blend.z * push + dir->z;
    res.y = dir->y + lift;
    __ct__Q22ml5CVec3FRCQ22ml5CVec3(out, &res);
}
// cfCam_groundReset: collision-adjusted camera reset helper. Probes arg3 against
// a copy of itself lowered by sCamGroundProbeOffsetY (ScnRes_SegQueryForward_E348, mask
// 0x40000). On a hit: v1/v2 are seeded by cfCam_seedProbeVec, arg4 takes v1 and
// its y bumps by sCamGroundProbeOffsetY, the 0x80570A74 / 0x80570A80 globals are
// refreshed, and when the CfGameManager state gate (8) is set the 0x90/0x120
// "water" message is emitted. Otherwise arg4 just copies
// arg2. The 0x4000 flag is set on arg1 via CfCamFollow::setClear1D4 with the hit bit.
int cf::CfCamFollow::groundReset(ml::CVec3* arg2, ml::CVec3* arg3, ml::CVec3* arg4) {
    int result = 0;
    ml::CVec3 tmp;
    __ct__Q22ml5CVec3FRCQ22ml5CVec3(&tmp, arg2);
    tmp.y = tmp.y - sCamGroundProbeOffsetY;
    if (ScnRes_SegQueryForward_E348(arg3, &tmp, 0, 0x40000, 0) != 0) {
        ml::CVec3 v1;
        ml::CVec3 v2;
        __ct__Q22ml5CVec3Fv(&v1);
        __ct__Q22ml5CVec3Fv(&v2);
        cfCam_seedProbeVec(&v1, &v2);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(arg4, &v1);
        arg4->y = arg4->y + sCamGroundProbeOffsetY;
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&cfCamDebugVecA, arg4);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&cfCamDebugVecB, &v2);
        result = 1;
        if (cf::CfGameManager::getNullPtrC(8) != 0) {
            CmText_VariadicNoop(0x90, 0x120, "water");
        }
    } else {
        __as__Q22ml5CVec3FRCQ22ml5CVec3(arg4, arg2);
    }
    setClear1D4(0x4000, result);
    return result;
}
// cfCam_correctCamGround: follow-camera ground correction. Probes arg2 against the
// copied target (ScnRes_SegQueryForward_E348, mask 0x4a03); on a hit it scans the probe
// result list (ScnRes_GetEntryPtr_E50C/520), picks blended positions, and rewrites the
// out vector via CVec3::operator=. Later blocks handle the 0x40-flag snap and
// the final downward ground clamp (ScnRes_VertRayForward_E398).
int cf::CfCamFollow::correctCamGround(ml::CVec3* arg2, ml::CVec3* out, ml::CVec3* pos, int reset) {
    ml::CVec3 copyE0;   // 0xE0: verbatim copy of out
    ml::CVec3 vD4;      // 0xD4: seeded by cfCam_seedProbeVec / follow-source pos
    ml::CVec3 vC8;      // 0xC8: seeded by cfCam_seedProbeVec / follow-source aim
    ml::CVec3 vBC;      // 0xBC: working blend result fed to ColiQuerySegment
    ml::CVec3 dirB0;    // 0xB0
    ml::CVec3 snapA4;   // 0xA4: 0x40-flag snap source
    ml::CVec3 snap98;   // 0x98: 0x40-flag snap ground point
    ml::CVec3 clamp8C;  // 0x8C
    ml::CVec3 clamp80;  // 0x80: final downward-clamp ground point
    ml::CVec3 diff74;   // 0x74
    ml::CVec3 diff68;   // 0x68
    ml::CVec3 tmp5C;    // 0x5C
    ml::CVec3 tmp50;    // 0x50
    ml::CVec3 tmp44;    // 0x44
    ml::CVec3 tmp38;    // 0x38
    ml::CVec3 tmp2C;    // 0x2C
    ml::CVec3 tmp20;    // 0x20
    ml::CVec3 tmp14;    // 0x14
    ml::CVec3 tmp8;     // 0x08

    int row; // debug text line
    this->clearFlag(0x80000);
    int result = 0;
    __ct__Q22ml5CVec3FRCQ22ml5CVec3(&copyE0, out);
    __ct__Q22ml5CVec3Fv(&vD4);
    __ct__Q22ml5CVec3Fv(&vC8);
    __ct__Q22ml5CVec3FRCQ22ml5CVec3(&vBC, out);
    int useBlend = 1;
    bool above = out->y - arg2->y > 0.0f;
    int allowSnap = 0;
    bool hit = ScnRes_SegQueryForward_E348(arg2, &copyE0, 0x4a03, 0, 0) != 0;

    if (hit) {
        cfCam_seedProbeVec(&vD4, &vC8);
        ScnRes_SegQueryForward_E348(arg2, &copyE0, 0x4a03, 0, 1);
        ScnRes_GetEntryCount_E4AC(); // retail calls it once here and drops the result
        int i;
        for (i = 0, row = 0x80; i < ScnRes_GetEntryCount_E4AC(); row += 0x10, i++) {
            ml::CVec3* pos = ScnRes_GetEntryPtr_E50C(i);
            ml::CVec3* info = ScnRes_GetEntryHead2_E520(i);
            if (above && info->y < -0.9f) {
                useBlend = 0;
            }
            __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&diff74.x, &pos->x, &arg2->x);
            f32 distA = cfCam_vecLength(&diff74);
            __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&diff68.x, &pos->x, &copyE0.x);
            f32 distB = cfCam_vecLength(&diff68);
            if (cf::CfGameManager::getNullPtrC(8) != 0) {
                CmText_VariadicNoop(0x30, row, "[%.2f %.2f %.2f] [%.2f %.2f %.2f] l:%.3f %.3f", pos->x,
                              pos->y, pos->z, info->x, info->y, info->z, distA,
                              distB);
            }
        }
    }

    if (hit && this->testFollowFlag(0x4040) != 0) {
        bool blocked = ScnRes_SegQueryForward_E348(arg2, &copyE0, 0x44a03, 0, 0) != 0;
        if (!blocked && field_0x180.x >= 0.0f) {
            cf::CfObjectMove* actor = func_800BBC0C(unk164);
            if (actor != 0 && actor->getAnimTarget() != 0) {
                actor->getAnimTarget()->getFloat4F8();
            }
            if (out->y > vD4.y + cfCamVar_0p5f || this->testFollowFlag(0x10002) == 0) {
                hit = false;
            }
        }
    }

    if (hit) {
        __ml__Q22ml5CVec3CFf(&tmp50.x, &vC8.x, cfCamVar_0p5f);
        cfCam_psAddVec3(&tmp5C,
                      &vD4,
                      &tmp50);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&vBC, &tmp5C);
    }

    CTaskColiManager* coli = cfCam_getColiManager();
    int enumRet = ColiQuerySegment(coli, arg2, &vBC, 5, 0);
    f32 scale = cfCamVar_0p5f;
    if (hit || enumRet != 0) {
        if (enumRet != 0) {
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&vD4, cfCam_getColiAabbMin(cfCam_getColiManager()));
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&vC8, cfCam_getColiAabbMax(cfCam_getColiManager()));
            useBlend = 1;
        }
        if (useBlend != 0) {
            __ml__Q22ml5CVec3CFf(&tmp38.x, &vC8.x, cfCamVar_0p5f);
            cfCam_psAddVec3(&tmp44,
                          &vD4,
                          &tmp38);
            __as__Q22ml5CVec3FRCQ22ml5CVec3(out, &tmp44);
        } else {
            // No usable blend source: fall back to the normalized
            // arg2 - copy direction scaled by cfCamVar_0p5f.
            __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&dirB0.x, &arg2->x, &copyE0.x);
            VecMath_NormalizeInPlace(&dirB0);
            __ml__Q22ml5CVec3CFf(&tmp20.x, &dirB0.x, cfCamVar_0p5f);
            cfCam_psAddVec3(&tmp2C,
                          &vD4,
                          &tmp20);
            __as__Q22ml5CVec3FRCQ22ml5CVec3(out, &tmp2C);
        }
        result = 1;
        this->setFlag(0x80000, 1);
        if (this->testFollowFlag(0x100) != 0
            && this->testFollowFlag(0x4000) != 0) {
            allowSnap = 1;
        }
    }

    if (!hit || allowSnap != 0) {
        if (ScnRes_RegPassSelect_E2E8(out, 0x4a03, 0, 1, cfCamVar_0p5f) != 0) {
            __ct__Q22ml5CVec3Fv(&snapA4);
            __ct__Q22ml5CVec3Fv(&snap98);
            ScnRes_CopyEntryHead(&snapA4, 0);
            ScnRes_CopyEntryMid(&snap98, 0);
            int ok = 1;
            if (this->testFollowFlag(0x40) == 0) {
                if (above && snap98.y < -0.999f) {
                    ok = 0;
                } else if (ScnRes_GetEntryCount_E4AC() >= 2
                           && cfCam_absFloat(&snap98.x) >= 0.999f) {
                    ok = 0;
                }
            }
            if (ok != 0) {
                __ml__Q22ml5CVec3CFf(&tmp8.x, &snap98.x, scale);
                cfCam_psAddVec3(&tmp14,
                              &snapA4,
                              &tmp8);
                __as__Q22ml5CVec3FRCQ22ml5CVec3(out, &tmp14);
                result = 1;
                if (cf::CfGameManager::getNullPtrC(8) != 0) {
                    CmText_VariadicNoop(0x10, 0x170, "WALL [%.2f %.2f %.2f]",
                                  snap98.x, snap98.y, snap98.z);
                }
            }
        }
    }

    // Final downward ground clamp: lower the out height when the probe
    // reports ground above it.
    f32 lift = cfCamVar_0p5f - 0.005f;
    if (ScnRes_VertRayForward_E398(out, 0x44a03, 0, 0, -lift, ScnRes_slopeCos45) != 0) {
        __ct__Q22ml5CVec3Fv(&clamp8C);
        __ct__Q22ml5CVec3Fv(&clamp80);
        ScnRes_CopyEntryHead(&clamp8C, 0);
        ScnRes_CopyEntryMid(&clamp80, 0);
        if (clamp80.y > 0.8f && clamp8C.y + lift > out->y) {
            out->y = clamp8C.y + lift;
        }
    }
    return result;
}
void cf::CfCamFollow::setLookatSrc(const ml::CVec3* src) {
    __as__Q22ml5CVec3FRCQ22ml5CVec3(&mLookatSrc, src);
}
// cfCam_offsetFromDir: build the follow-camera offset vector from a direction
// vec3 `d` and a distance `f`. The result temp starts zeroed, then:
//   tmp[0] = (f*cos(d[0])) * -sin(d[4]);  tmp[2] = (f*cos(d[0])) * -cos(d[4])
//   tmp[1] = f*sin(d[0]), clamped by sign: >= 0 scaled by 0x806662CC;
//   negative values scale by 0x80661B38, or by 0x80666318*sin(d[0]) when the
//   0x80663DE1 gate is set. `c` + tmp is summed into `a` (cfCam_psAddVec3).
void cfCam_offsetFromDir(ml::CVec3* a, cf::CfCamFollow* b, ml::CVec3* c, const ml::CVec3* d, float f) {
    ml::CVec3 tmp;
    __ct__Q22ml5CVec3Fv(&tmp);
    f32 s = f * cos__Q22ml4mathFf(d->x);
    tmp.x = s * -sin__Q22ml4mathFf(d->y);
    tmp.z = s * -cos__Q22ml4mathFf(d->y);
    tmp.y = f * sin__Q22ml4mathFf(d->x);
    if (tmp.y >= 0.0f) {
        tmp.y *= 1.25f;
    } else if (cfCamTuneInitFlag != 0) {
        tmp.y = sin__Q22ml4mathFf(d->x) * 0.8f;
    } else {
        tmp.y *= cfCamVar_1p25f;
    }
    cfCam_psAddVec3(a,
                  c,
                  &tmp);
}
// setPosOfs (vtable slot 0x68): with a source object, resolve its
// aim point (cfCam_pickFollowAim, same src/pos/sel arguments passed straight
// through - retail leaves r4-r6 untouched) into the +0x28 vec3 and mirror it
// into +0x34. CVec3::operator= returns its dst, feeding the second copy.
void cf::CfCamFollow::setPosOfs(cf::CfObject* src, ml::CVec3* pos, int sel) {
    if (src != 0) {
        ml::CVec3 aim;
        cfCam_pickFollowAim(&aim, src, pos, sel);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x34, __as__Q22ml5CVec3FRCQ22ml5CVec3(&mEye, &aim));
    }
}
// copyCamState: dynamic_cast the source object to the camera-state type and,
// on success, copy its state block (positions + the 0x1E0 float) into the
// follow camera. The final copy reuses the +0x40 vector as the source for
// self's +0x10 slot.
void cf::CfCamFollow::copyCamState(cf::CfCam* src) {
    cf::CfCamFollow* state = dynamic_cast<cf::CfCamFollow*>(src);
    if (state != NULL) {
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x34, &state->field_0x34);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&mEye, &state->mEye);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x58, &state->field_0x58);
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&field_0x40, &state->field_0x40);
        unk1E0 = state->unk1E0;
        __as__Q22ml5CVec3FRCQ22ml5CVec3(&mLookatSrc, &state->field_0x40);
    }
}
// cfCam_dirToAngles: direction/angle follow adjustment. tmp = arg2 - arg1 (XZ
// plane work), len = XZ length (cfCam_xzLength), out[1] = yaw(tmp). Then
// ml::math::atan2Rad fills out[0] = sin-scale with the scale/span chosen by the
// 0x80663DE1 gate, flag2 and flag3:
//   gate && flag2: tmp[1] >= 0 -> scale 0x80666318, span len; else scale
//   0x80663DD0, span 1.0
//   !gate && flag2: flag3 == 0 additionally scales tmp[1] by 0x80666318,
//   span is always len
void cfCam_dirToAngles(const ml::CVec3* arg1, const ml::CVec3* arg2, ml::CVec3* out, int flag2, int flag3,
                   f32 heading) {
    // heading is an unused 6th parameter: retail callers load self->unk244 into
    // f1 before calling, but the body never reads it.
    (void)heading;
    ml::CVec3 tmp;
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&tmp.x, &arg2->x, &arg1->x);
    f32 len = cfCam_xzLength(&tmp);
    out->y = cfCam_yawFromVec(&tmp);
    if (cfCamTuneInitFlag != 0) {
        if (flag2 != 0) {
            if (tmp.y >= 0.0f) {
                tmp.y *= 0.8f;
                out->x = atan2Rad__Q22ml4mathFff(tmp.y, len);
            } else {
                tmp.y *= cfCamTuneScratch2;
                out->x = atan2Rad__Q22ml4mathFff(tmp.y, 1.0f);
            }
        }
    } else if (flag2 != 0) {
        if (flag3 != 0) {
            out->x = atan2Rad__Q22ml4mathFff(tmp.y, len);
        } else {
            tmp.y *= 0.8f;
            out->x = atan2Rad__Q22ml4mathFff(tmp.y, len);
        }
    }
}
// cfCam_xzLength: XZ-plane length sqrt (len2 = x*x + z*z) with the nw4r FSqrt
// assert path (Warning on negative/NaN squared length) and 0 for non-positive
// len2. Written x*x + z*z so MWCC computes the fmadds addend (z*z) first and
// loads z (+8) before x (+0), matching retail.
float cfCam_xzLength(const ml::CVec3* v) {
    float len2 = v->x * v->x + v->z * v->z;
    return nw4r::math::FSqrt(len2);
}
// cfCam_applyBasis: build a follow-parameter vec3 - init a stack temp, scale it
// by the float arg via CMat33::setRotY, derive the follow offset with
// CMat33::operator*, then hand the result to cfCam_psAddVec3 (PS kernel in the .inl).
// -inline noauto keeps the retail `bl cfCam_applyBasis` inside cfCam_pickFollowAim.
void cfCam_applyBasis(ml::CVec3* a, const ml::CVec3* b, ml::CVec3* c, float f) {
    ml::CVec3 tmp2;
    ml::CMat33 tmp1; // larger stack slot - retail reserves extra frame space here
    __ct__Q22ml6CMat33Fv(&tmp1);
    setRotY__Q22ml6CMat33Ff(&tmp1, f);
    __ml__Q22ml6CMat33CFRCQ22ml5CVec3(&tmp2, &tmp1, c);
    cfCam_psAddVec3(a, b, &tmp2);
}
// Joint-name table (indexed by -sel in cfCam_pickFollowAim); the string
// literals land in .sdata2, the pointer table in .data.
const char* cfCamJointNamePtrTable[7] = {
    "", "JUhead", "JUhd_L", "JUhd_R", "JLhip", "JLft_L", "JLft_R",
};
// cfCam_pickFollowAim: pick a follow aim vector. src == 0 copies pos verbatim.
// Otherwise the source's aim body (slot 0xAC) seeds the working vector and
// sel picks a replacement: >0 uses the indexed position sample
// (CfObject_getPosSample, slot 0x12C); <0 indexes the cfCamJointNamePtrTable
// joint-name table into the named node matrix slot (CfObject_findNodeMatrix,
// slot 0x120); sel == 0 probes pos (cfCam_isVecNear0) and falls back to the
// sub-object position word (CfObject_getSubPosWord, slot 0x128). The chosen
// vector feeds the scaled camera basis transform (cfCam_applyBasis) using the
// slot-0xCC scale factor.
void cfCam_pickFollowAim(ml::CVec3* out, cf::CfObject* src, ml::CVec3* pos, int sel) {
    if (src != 0) {
        nw4r::math::MTX33 pad; // retail reserves this unused stack space
        __ct__Q22ml6CMat33Fv(&pad);
        ml::CVec3 cur;
        __ct__Q22ml5CVec3FRCQ22ml5CVec3(&cur, src->CfObject_getPosVector());
        if (sel > 0) {
            ml::CVec3 v;
            cfCam_extractTrans(&v.x, src->CfObject_getPosSample(sel)->m[0]);
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&cur, &v);
        } else if (sel < 0) {
            ml::CVec3 v;
            cfCam_extractTrans(&v.x, src->CfObject_findNodeMatrix(cfCamJointNamePtrTable[-sel])->a);
            __as__Q22ml5CVec3FRCQ22ml5CVec3(&cur, &v);
        } else {
            if (cfCam_isVecNear0(pos) != 0) {
                const ml::CMat34* p = src->CfObject_getSubPosWord();
                if (p != 0) {
                    ml::CVec3 v;
                    cfCam_extractTrans(&v.x, p->m[0]);
                    __as__Q22ml5CVec3FRCQ22ml5CVec3(&cur, &v);
                }
            }
        }
        cfCam_applyBasis(out, &cur, pos, src->CfObject_getMoveHeadAngle());
    } else {
        __ct__Q22ml5CVec3FRCQ22ml5CVec3(out, pos);
    }
}

// cfCam_extractTrans: copy the translation column of a 3x4 matrix (row-major) into a vec3.
// Declare x/y/z first (FPR coloring x->f0, y->f1, z->f2), assign in reverse
// (loads descend), store forward (stores ascend) - MWCC_CASES §10158 shape.
// -inline noauto keeps the retail `bl cfCam_extractTrans` inside cfCam_pickFollowAim.
extern "C" void cfCam_extractTrans(float* dst, const float* src) {
    float x, y, z;
    z = src[11];
    y = src[7];
    x = src[3];
    dst[0] = x;
    dst[1] = y;
    dst[2] = z;
}
// cfCam_xformAimPairInv: transform two aim vectors by the inverse camera matrix of a
// camera-position source. Builds an MTX34 on the stack, scales it by the
// source's vtable-slot-0xCC factor (cfCam_makeYRotMtx), stamps the slot-0xAC aim
// vector into the translation column (cfCam_setTransCol), inverts in place
// (cfCam_invertRigid), then maps dst1/dst2 through it via cfCam_multMtxVec + copy
// back. The source pointer is a cf::CfObject (slots 0xCC/0xAC).
void cf::CfObject::xformAimPairInv(ml::CVec3* dst1, ml::CVec3* dst2) {
    if (this == 0) {
        return;
    }
    nw4r::math::MTX34 mtx;
    cfCam_nopCtorSlot(&mtx);
    cfCam_makeYRotMtx(mtx.a, CfObject_getMoveHeadAngle());
    cfCam_setTransCol(mtx.a, &CfObject_getPosVector()->x);
    cfCam_invertRigid(&mtx);
    ml::CVec3 tmp1;
    cfCam_multMtxVec(&tmp1, mtx.mtx, dst1);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(dst1, &tmp1);
    ml::CVec3 tmp2;
    cfCam_multMtxVec(&tmp2, mtx.mtx, dst2);
    __as__Q22ml5CVec3FRCQ22ml5CVec3(dst2, &tmp2);
}
// cfCam_makeYRotMtx: build a Y-rotation 3x4 matrix scaled by the angle argument.
// The lbl_eu_806662E4 factor converts the angle to the fixed-point index
// expected by the nw4r SinFIdx/CosFIdx kernels; translation column stays zero.
// Returns mtx like the other nw4r-style matrix builders.
float* cfCam_makeYRotMtx(float* mtx, float scale) {
    // Constant columns first: lets MWCC issue the SDA loads with the prologue
    // cluster and sink the stores after the trig calls like retail.
    float sinV = nw4r::math::SinFIdx(40.743664f * scale);
    float cosV = nw4r::math::CosFIdx(40.743664f * scale);
    mtx[0] = cosV;
    mtx[1] = 0.0f;
    mtx[2] = sinV;
    mtx[3] = 0.0f;
    mtx[4] = 0.0f;
    mtx[5] = 1.0f;
    mtx[6] = 0.0f;
    mtx[7] = 0.0f;
    mtx[8] = -sinV;
    mtx[9] = 0.0f;
    mtx[10] = cosV;
    mtx[11] = 0.0f;
    return mtx;
}
// Retail cfCam_setTransCol: fan a vec3 out to +0xC/+0x1C/+0x2C.
void cfCam_setTransCol(float* mtx, const float* v) {
    mtx[3] = v[0];
    mtx[7] = v[1];
    mtx[11] = v[2];
}
// cfCam_invertRigid: in-place inverse of a rigid 3x4 transform: transpose the
// rotation and replace the translation with R^T * -t.
void cfCam_invertRigid(nw4r::math::MTX34* m) {
    ml::CVec3 t(-m->_03, -m->_13, -m->_23);
    f32 tmp;
    tmp = m->_01; m->_01 = m->_10; m->_10 = tmp;
    tmp = m->_02; m->_02 = m->_20; m->_20 = tmp;
    tmp = m->_12; m->_12 = m->_21; m->_21 = tmp;
    m->_03 = m->_00 * t.x + m->_01 * t.y + m->_02 * t.z;
    m->_13 = m->_10 * t.x + m->_11 * t.y + m->_12 * t.z;
    m->_23 = m->_20 * t.x + m->_21 * t.y + m->_22 * t.z;
}
// cfCam_posFromLookat: compute the base camera position for a direction camera.
// Builds a direction frame from `dir` (cfCam_buildDirFrame), clamps the speed
// parameter against the .sdata threshold (floor: cfCamVar_8p0f), packs a
// (0, 0, speed) offset via the CVec3(x, y, z) ctor, transforms it into world space
// (CMat33::operator*) and adds it to the lookat point (cfCam_psAddVec3).
void cfCam_posFromLookat(ml::CVec3* out, ml::CVec3* lookat, const ml::CVec3* dir, f32 speed) {
    ml::CMat33 dirFrame;
    ml::CVec3 scaled;
    ml::CVec3 offset;

    __ct__Q22ml6CMat33Fv(&dirFrame);
    cfCam_buildDirFrame(&dirFrame, dir);

    // Clamp speed to its configured minimum.
    if (speed < cfCamVar_2p0f) {
        speed = cfCamVar_8p0f;
    }

    void* packed = __ct__Q22ml5CVec3Ffff(&offset, 0.0f, 0.0f, speed);
    __ml__Q22ml6CMat33CFRCQ22ml5CVec3(&scaled, &dirFrame, packed);
    cfCam_psAddVec3(out,
                  lookat,
                  &scaled);
}
// Rotation matrix of a camera angle (roll, then pitch, then yaw).
ml::CMat33* cfCam_buildDirFrame(ml::CMat33* out, const ml::CVec3* dir) {
    out->setRotZ(dir->z);
    out->addRotX(dir->x);
    out->addRotY(dir->y);
    return out;
}
// cfCam_posMinusOff: like cfCam_posFromLookat, but subtracts the transformed offset
// from `pos` (out = pos - R*offset) instead of adding it to a lookat point.
void cfCam_posMinusOff(ml::CVec3* out, ml::CVec3* pos, const ml::CVec3* dir, f32 speed) {
    ml::CMat33 dirFrame;
    ml::CVec3 scaled;
    ml::CVec3 offset;

    __ct__Q22ml6CMat33Fv(&dirFrame);
    cfCam_buildDirFrame(&dirFrame, dir);

    // Clamp speed to its configured minimum.
    if (speed < cfCamVar_2p0f) {
        speed = cfCamVar_8p0f;
    }

    void* packed = __ct__Q22ml5CVec3Ffff(&offset, 0.0f, 0.0f, speed);
    __ml__Q22ml6CMat33CFRCQ22ml5CVec3(&scaled, &dirFrame, packed);
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&out->x, &pos->x, &scaled.x);
}
// cfCam_vecToAngles: direction vector from `from` to `to` (tmp = to - from); the
// tmp length is returned, and the caller's vec gets a pitch/yaw pair via the
// sin-wrapper ml::math::atan2Rad (out[1] negated).
extern "C" float cfCam_vecToAngles(const ml::CVec3* from, const ml::CVec3* to, float* out) {
    ml::CVec3 tmp;
    __mi__Q22ml5CVec3CFRCQ22ml5CVec3(&tmp.x, &to->x, &from->x);
    float dist = cfCam_vecLength(&tmp);
    float r = VecMath_SafeSqrtF(tmp.x * tmp.x + tmp.z * tmp.z);
    out[0] = atan2Rad__Q22ml4mathFff(tmp.y, r);
    out[1] = -atan2Rad__Q22ml4mathFff(tmp.x, -tmp.z);
    return dist;
}
// getActivePad: pick the active pad source - the remote GC pad when the
// 0x8000000 availability bit is set, otherwise the CfGameManager pad.
CPad* cf::CfCamFollow::getActivePad() {
    if (this->testFlag(0x8000000) != 0) {
        return CDeviceRemotePad::getMainGCPad();
    }
    return cf::CfGameManager::getCurrentPad();
}
// cfCam_isClassicPad: whether the current pad is a classic controller (type 4).
// The self/input params are unused by the body but are part of the retail
// calling convention (call sites set up r3/f1 before the bl).
bool cf::CfCamFollow::isClassicPad() {
    return cf::CfGameManager::getCurrentPad()->mPadType == PAD_TYPE_CLASSIC;
}
// runCamAction: run camera action `id` (0..5) on the follow camera. First
// probes the 0x8000000 remote-pad availability bit: when set,
// each action dispatches cfCam_testWordMask with a <<16-shifted action mask;
// otherwise the plain 1<<id mask. Every action also fires the slot-0x70
// virtual (CfCamFollow::getActivePad); its returned object is forwarded to
// cfCam_testWordMask. Unknown ids yield 0.
int cf::CfCamFollow::runCamAction(int id) {
    if (this->testFlag(0x8000000) != 0) {
        switch (id) {
        case 0:
            return getActivePad()->testHeld(0x20000);
        case 1:
            return getActivePad()->testHeld(0x40000);
        case 2:
            return getActivePad()->testHeld(0x80000);
        case 3:
            return getActivePad()->testHeld(0x100000);
        case 4:
            return getActivePad()->testHeld(0x10);
        case 5:
            return getActivePad()->testHeld(0x20);
        }
    } else {
        switch (id) {
        case 0:
            return getActivePad()->testHeld(0x1);
        case 1:
            return getActivePad()->testHeld(0x2);
        case 2:
            return getActivePad()->testHeld(0x4);
        case 3:
            return getActivePad()->testHeld(0x8);
        case 4:
            return getActivePad()->testHeld(0x10);
        case 5:
            return getActivePad()->testHeld(0x20);
        }
    }
    return 0;
}
// Retail cfCam_testWordMask: test the word at +0 against a mask.
int CPad::testHeld(u32 mask) {
    return (mHeldButtonFlags & mask) != 0 ? 1 : 0;
}
// create: allocate a CfCamFollow on the cf heap and
// construct it with (self, arg2).
cf::CfCamFollow* cf::CfCamFollow::create(cf::CfObject* target, CScnItemCamera* camera) {
    return new (CfRes_getHeapHandle()) CfCamFollow(target, camera);
}
