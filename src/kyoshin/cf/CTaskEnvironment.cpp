// Auto-scaffolded catalog TU for kyoshin/cf/CTaskEnvironment
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"
#include "monolib/scn/CScn.hpp"

#include "functions.hpp"

struct CScnEnvLgtCtrlResList;

float scaleByGlobal(float val);
extern "C" u32 checkBitFlag(CScnEnvLgtCtrlResList* list);

#include "kyoshin/cf/CTaskEnvironment.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"  // env-controller list owner (flags word)
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "nw4r/math/math_triangular.h"
#include <new>

// ---------------------------------------------------------------------------
// Retail data-slice definitions owned by this TU (splits.txt: .data
// 0x80526354-0x80526418, .rodata 0x804FB098-0x804FB0C8, .sdata
// 0x806619C8-0x806619D8, .sbss 0x80663D58-0x80663D60). MWCC emits no data
// for this TU (the C++ vtable key functions are free-function entry
// points), so the assert strings, vtables/base tables, RTTI names, typeinfo
// pairs and manager pointer are defined here explicitly in retail order.
// Unspeakable CTTask<> template slots are zero here and injected by
// UNIT_RULES["CTaskEnvironment.o"] inject_relocs (CTaskManager precedent).
// ---------------------------------------------------------------------------

// .data: NW4R assert strings.
__attribute__((aligned(8))) __attribute__((used))
char sNw4rAssertAlign32Msg[] = "NW4R:Failed assertion !((u32)p & 0x1f)";
__attribute__((used))
char sG3dResfileAcFileName[] = "g3d_resfile_ac.h";

// .sbss: global environment manager pointer (CTaskManager.cpp precedent:
// the zero initializer makes this the definition, zero-fill -> .sbss).
// Retail keeps an 8-byte object here (pointer + one trailing boot-zero word
// no code in this TU names); the tail word below reproduces the size
// (CBattleManager lbl_eu_80663F00 precedent).
CTaskEnvGlobal* spTaskEnvironmentManager = 0;
unsigned int lbl_eu_80663D5C_tail[1];

// Retail-symbol import: sdata2 s32->f32 conversion magic
// (0x4330000080000000); MWCC's inline int->float cast pulls its pool double
// from here (CREvtModelMap.cpp convention).
extern double lbl_eu_80665FB8;
// Retail constructs CTaskEnvironment through a C-linkage out-of-line ctor
// entry point taking (self, arg) and returning self (CSysWinSave /
// CREvtModelMap precedent). noinline keeps the create-site call a real bl.
CTaskEnvironment::CTaskEnvironment(CProcess* pArg) {
    CScn* scene = static_cast<CScn*>(pArg);
    mScene = scene;
    field_0x58 = (u8)0;
    field_0x5C = 2000;
    field_0x60 = 0;
    field_0x64 = 0;
    field_0x68 = 0x10;
    field_0x6C = 0;
    field_0x70 = 0.0f;
    field_0x74 = 23.4f;
    field_0x78 = 30.0f;
    field_0x7C = 0.0f;
    field_0x80 = 0.0f;
    field_0x84 = 1.0f;
    field_0x88 = 0.0f;
    field_0x8C = 0.0f;
    field_0xA8 = (u8)0;
    mLgtAC = 0;
    mLgtB0 = 0;
    mPadB4 = 0;
    mLgtB8 = 0;
    mLgtBC = 0;
    mLgtC0 = 0;
    mLgtC4 = 0;
    mLgtC8 = 0;
    mPadCC = 0;
    mPadD0 = 0;
    mLgtD4 = 0;
    mLgtD8 = 0;
    mLgtDC = 0;
    mLightGrp0 = 0;
    mLightGrp1 = 0;
    field_0xE8 = 0;
    field_0xE9 = 0;
    field_0xEA = 0;

    spTaskEnvironmentManager = reinterpret_cast<CTaskEnvGlobal*>(this);
    mFogColor = scene->mFogMan->mBaseColor;
    field_0xA0 = scene->mFogMan->field_0x54;
    field_0xA4 = scene->mFogMan->field_0x58;
}

// Colour copy (returns the destination; CScnVirtualLight chains it).
ml::CCol4* copyCol4(ml::CCol4* dst, const ml::CCol4* src) {
    *dst = *src;
    return dst;
}

ml::CCol4* Env_GetSub64(CScnFogMan* fog) { return &fog->mBaseColor; }
CScnFogMan* getSubField78(CScn* scene) { return scene->mFogMan; }

f32 Env_GetFloat54(CScnFogMan* fog) { return fog->field_0x54; }

f32 Env_GetFloat58(CScnFogMan* fog) { return fog->field_0x58; }

// CTaskEnvironment::~CTaskEnvironment() - extern "C" free-function form
// (CCol6CheckBat/CCol6Invite precedent): outer null-check covers the delete;
// clears the global manager pointer; single inner null-guard (retail has one
// beq, unlike the double-nest in the CCol6 family) around the CProcess base
// dtor; default -O4,p (retail keeps separate stw r31/stw r30 saves).
CTaskEnvironment::~CTaskEnvironment() {
    spTaskEnvironmentManager = 0;
}

void* getGlobalSda() { return spTaskEnvironmentManager; }

u32 getField68(CTaskEnvironment* env) { return env->field_0x68; }

extern "C" CScnEnvLgtCtrlResList* getSubField7C(CScn* scene) { return scene->mLgtCtrl; }

// Clock helper: hours = minute/c + second/c/c (c = sdata2 rate constant,
// 60.0f; the int->float conversion uses the retail double trick).
// Clock helper: hours = minute/c + second/c/c (c = sdata2 rate constant,
// 60.0f). Two fixed-codegen residuals vs retail (do not re-grind):
// 1. The minute int->float cast must stay a plain builtin cast: retail
//    subtracts the pooled 0x43300000_80000000 magic with a SINGLE-rounded
//    fsubs (no frsp), which only MWCC's builtin conversion idiom emits -
//    a manual F64Conv union produces double fsub+frsp (+4 bytes) instead
//    (MWCC_CASES CActorParam UnkVirtualFunc11 precedent; cf. sibling
//    Env_SetClock). The builtin's literal-pool cookie (@4023) cannot be
//    named from source -> accepted EQUIVALENT_MATCH residual.
// 2. Retail interleaves the conversion setup between the two /c divisions;
//    our build clusters it early instead. Invariant across operand swaps,
//    named locals, statement splits and union/builtin forms (scheduler-
//    internal, wall-class "uncontrollable CSE/scheduling").
// Operand order matters: seconds chain as the RIGHT + operand gives retail's
// evaluation order AND its fadds operand placement (c lands in f1).
float CTaskEnvironment::DayFraction() {
    return (float)(s32)field_0x6C / 60.0f +
           field_0x70 / 60.0f / 60.0f;
}

extern "C" CScnVirtualLight* getField5C(CScn* scene) { return scene->mVirtualLight; }

// Build the environment lights: two CTimeLightGrp groups from the work heap
// (constructed with the scene as parent), then colour/ambient/directional
// lights registered into scene-manager slots, and finally copy the world clock
// into +0x90..+0xA4. (Retail keeps this as an unmangled C entry point taking
// the task.) No float is held live across a call here - every colour/direction
// vector is materialised on the stack by its ctor - so retail needs no FP
// callee-saves.
__declspec(noinline) void CTaskEnvironment::BuildLights() {
    mScene->mVirtualLight->reset(0);

    // Re-assign from the ctor's returned 'this' so the pointer lives only in
    // r3 across the call (retail stores the post-ctor r3 at the merge point).
    CTimeLightGrp* grpA = static_cast<CTimeLightGrp*>(::operator new(0x3C,
                                           mScene->getAllocHandle()));
    if (grpA != NULL) {
        grpA = __ct__CTimeLightGrp(grpA, mScene);
    }
    mLightGrp0 = grpA;

    CTimeLightGrp* grpB = static_cast<CTimeLightGrp*>(::operator new(0x3C,
                                           mScene->getAllocHandle()));
    if (grpB != NULL) {
        grpB = __ct__CTimeLightGrp(grpB, mScene);
    }
    mLightGrp1 = grpB;

    // Each colour/direction vector is an unnamed temporary at the call site:
    // MWCC materialises temporaries into caller-stack slots (best of the
    // shapes tried; ctor-arg load order still differs from retail by a swap).
    mLgtDC = scnVlCreateAmb(
        mScene->mVirtualLight, &mScene->mVirtualLight->res_6C,
        ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f), 1.0f);
    // Retail sets the +0x19 flag through the pointer scnVlCreateAmb returned.
    mLgtDC->mByte19 = 1;
    mLgtAC = scnVlCreateAmb(
        mScene->mVirtualLight, &mScene->mVirtualLight->res_0C,
        ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);
    mLgtB0 = scnVlDirFromVec(
        mScene->mVirtualLight, &mScene->mVirtualLight->res_0C,
        ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f), &ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);
    mLgtB8 =
        scnVlCreateAmb(mScene->mVirtualLight, &mScene->mVirtualLight->res_4C,
                      sCTaskEnvLightPresets[9], 1.0f);
    mLgtBC = scnVlCreateAmb(
        mScene->mVirtualLight, &mScene->mVirtualLight->res_2C,
        ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);

    // Sun colour/direction pair built from the sdata table scaled by 0.5.
    mLgtC0 = scnVlDirFromVec(
        mScene->mVirtualLight, &mScene->mVirtualLight->res_2C,
        sCTaskEnvLightPresets[3] * 0.5f, &ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);
    mLgtC4 = scnVlCreateAmb(
        mScene->mVirtualLight, &mScene->mVirtualLight->res_0C,
        ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);
    mLgtC8 = scnVlDirFromVec(
        mScene->mVirtualLight, &mScene->mVirtualLight->res_0C,
        ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f), &ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);
    mLgtD4 = scnVlCreateAmb(
        mScene->mVirtualLight, &mScene->mVirtualLight->res_2C,
        ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);
    mLgtD8 = scnVlDirFromVec(
        mScene->mVirtualLight, &mScene->mVirtualLight->res_2C,
        sCTaskEnvLightPresets[3] * 0.5f, &ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);

    TimeLightPushBack(mLightGrp0, mLgtAC);
    TimeLightPushBack(mLightGrp0, mLgtB0);
    TimeLightPushBack(mLightGrp0, mLgtB8);
    TimeLightPushBack(mLightGrp0, mLgtBC);
    TimeLightPushBack(mLightGrp0, mLgtC0);
    TimeLightPushBack(mLightGrp1, mLgtC4);
    TimeLightPushBack(mLightGrp1, mLgtC8);
    TimeLightPushBack(mLightGrp1, mLgtD4);
    TimeLightPushBack(mLightGrp1, mLgtD8);

    mFogColor = mScene->mFogMan->mBaseColor;
}

// Colour scale: rgb * s, alpha kept.
ml::CCol4 ml::CCol4::operator*(float s) const {
    CCol4 out;
    float bs = b * s;
    float gs = g * s;
    float rs = r * s;
    float as = a;
    out.b = bs;
    out.r = rs;
    out.g = gs;
    out.a = as;
    return out;
}

void CTaskEnvironment::Init() {
    BuildLights();
    mScene->mLgtCtrl->scnLgtSetBlendBloom(1);
    mScene->mLgtCtrl->flags |= 0x80;
}

void CTaskEnvironment::Term() {
    mScene->mLgtCtrl->scnLgtSetBlendBloom(0);
    if (mLightGrp1 != 0) {
        if (mLightGrp1 != 0) {
            reinterpret_cast<CTaskEnvUnk*>(mLightGrp1)->vfUnk1(1);
        }
        mLightGrp1 = 0;
    }
    if (mLightGrp0 != 0) {
        if (mLightGrp0 != 0) {
            reinterpret_cast<CTaskEnvUnk*>(mLightGrp0)->vfUnk1(1);
        }
        mLightGrp0 = 0;
    }
}

// Retail Move is a no-inline region: every helper it uses (getField68, the
// colour helpers, the CMat33 ctor, setColor/setTint, ...) is called out of
// line while the rest of the TU expands the same inlines (CfGameManager
// precedent, docs/orchestrator_followups.md).
#pragma dont_inline on
// Day-cycle light update. Reads the world clock (or CfGameManager time when
// available), advances the sun-angle/colour factors and blends the per-hour
// light presets from the sdata table into the two CTimeLightGrp groups.
void CTaskEnvironment::Move() {
    ml::CCol4* tbl = sCTaskEnvLightPresets;
    u16 hourArg, minuteArg;
    if (cf::CfGameManager::isManagerInitialized() != 0) {
        // Live clock from the game manager: (hour, minute) out-params plus a
        // truncated seconds word.
        cf::CfGameManager::getClockTime(&hourArg, &minuteArg);
        u32 secArg = cf::CfGameManager::getControllerWordA3BC();
        SetClock(hourArg, minuteArg, secArg & 0xFFFF);
    } else if (field_0x58 == 0) {
        float delta = 2.0f * mScene->getFrameDelta();
        AdvanceClock(delta);
    }

    getSubField7C(mScene)->scnLgtSetSinkBit1(1);
    getSubField7C(mScene)->scnLgtSetParamIdle(1);

    // Sun elevation factor: month/day/hour progress through the year scaled
    // by the .data rate constant. Integer fields are converted to float via
    // the 0x43300000 bit-pattern trick so the pool reloc names the retail
    // sdata2 magic lbl_eu_80665FB8.
    float c1 = 24.0f;
    float c2 = 30.0f;
    float c3 = 12.0f;
    F64Conv conv;
    conv.w[0] = 0x43300000;
    conv.w[1] = (u32)(int)this->field_0x68 ^ 0x80000000;
    float fh = (float)(conv.d - lbl_eu_80665FB8);
    conv.w[1] = (u32)(int)this->field_0x64 ^ 0x80000000;
    float fd = (float)(conv.d - lbl_eu_80665FB8);
    conv.w[1] = (u32)(int)this->field_0x60 ^ 0x80000000;
    float fm = (float)(conv.d - lbl_eu_80665FB8);
    float t1 = fm / c3 + fd / c1 / c2 / c3 + fh / c1 / c2 / c3;
    f32 sunAngle = ml::tau * t1;
    ml::CMat33 mtx;

    // Time-of-day factor: second/minute/hour progress through the day.
    conv.w[1] = (u32)(int)this->field_0x6C ^ 0x80000000;
    float fmin = (float)(conv.d - lbl_eu_80665FB8);
    conv.w[1] = (u32)(int)this->field_0x68 ^ 0x80000000;
    float fhour = (float)(conv.d - lbl_eu_80665FB8);
    float dayFactor =
        360.0f *
        (fhour / 24.0f + fmin / 60.0f / 24.0f +
         (field_0x70 / 60.0f) / 60.0f /
             24.0f);
    field_0x88 = dayFactor;
    field_0x8C =
        90.0f + field_0x78 + field_0x74 * cosAnimFIdx(sunAngle);

    Env_BuildRotY(&mtx, scaleByGlobal(field_0x88));
    Env_ApplyRotX(&mtx, scaleByGlobal(field_0x8C));

    // Sun direction vector: unit X/Z basis rotated by the matrix above.
    float dirSrc[3];   // sp+0x230 in retail
    float dirOut[3];   // sp+0x23C
    ml::CVec3* v = reinterpret_cast<ml::CVec3*>(
        writeVec3f((ml::CVec3*)dirSrc, 0.0f, 0.0f,
                      -1.0f));
    Env_MtxMulVec(reinterpret_cast<ml::CVec3*>(dirOut), &mtx, v);
    copyVec3Words(reinterpret_cast<void*>(&field_0x7C),
                  reinterpret_cast<void*>(dirOut));

    // Push the total seconds-of-day into the env-light controller.
    int secsOfDay =
        ((int)this->field_0x6C + (int)this->field_0x68 * 60) * 60;
    conv.w[1] = (u32)secsOfDay ^ 0x80000000;
    float fsod = (float)(conv.d - lbl_eu_80665FB8);
    getSubField7C(mScene)->scnLgtBindLightArg((int)(fsod + field_0x70));

    if (field_0xE8 != 0 ||
        checkBitFlag(getSubField7C(mScene)) !=
        0) {
        goto postUpdate;
    }

    {
        u32 hr = getField68(this);
        if (hr >= 6 && getField68(this) <= 0x10) {
            // Full daytime: copy preset rows directly.
            mLightGrp0->setColor(tbl[2]);
            mLightGrp1->setColor(tbl[5]);
            copyCol4(&mFogColor, Env_GetSub64(getSubField78(mScene)));
            field_0xA0 = Env_GetFloat54(getSubField78(mScene));
            field_0xA4 = Env_GetFloat58(getSubField78(mScene));
            getField5C(mScene)->applyDir4C(
                &tbl[9], 1.0f);
            mLgtB8->setTint(tbl[2]);
            goto postUpdate;
        }
        if (getField68(this) < 0x11 ||
            getField68(this) > 0x12) {
            goto nightBlock;
        }
        if (getField68(this) == 0x11 &&
            !(DayFraction() >= 0.5f)) {
            // Hour 17 before the threshold: dusk blend begins.
            // Reuse the sun-angle slot so MWCC pins k to f31 like retail.
            float& k = sunAngle;
            k = 2.0f * DayFraction();
            ml::CCol4 v220 = tbl[2] * (1.0f - k) + tbl[0] * k;
            mLightGrp0->setColor(v220);
            mLightGrp1->setColor(tbl[5]);
            ml::CCol4 v1f0 = *Env_GetSub64(getSubField78(mScene)) * (1.0f - k) + tbl[6] * k;
            copyCol4(&mFogColor, &v1f0);
            field_0xA0 = 0.1f * k +
                         (1.0f - k) * Env_GetFloat54(getSubField78(mScene));
            field_0xA4 = 20000.0f * k +
                         (1.0f - k) * Env_GetFloat58(getSubField78(mScene));
            ml::CCol4 vc = tbl[9] * (1.0f - k) + tbl[0] * k;
            mLgtB8->setColor(vc);
            mLgtB8->setTint(tbl[2]);
            goto postUpdate;
        }
        // L_597D0: noon hold / evening transition selection for hours 17-18.
        if (getField68(this) == 0x11 &&
            DayFraction() >= 0.5f) {
            goto noonBlock;
        }
        if (getField68(this) == 0x12 &&
            !(DayFraction() >= 0.5f)) {
        noonBlock:
            mLightGrp0->setColor(tbl[0]);
            mLightGrp1->setColor(tbl[5]);
            copyCol4(&mFogColor, &tbl[6]);
            field_0xA0 = 0.1f;
            field_0xA4 = 20000.0f;
            mLgtB8->setColor(tbl[0]);
            mLgtB8->setTint(tbl[2]);
            goto postUpdate;
        }
        if (getField68(this) != 0x12 ||
            !(DayFraction() >= 0.5f)) {
            goto postUpdate;
        }
        // Evening: fade the day presets out toward the night rows.
        {
        // Reuse the sun-angle slot so MWCC pins k to f31 like retail.
        float& k = sunAngle;
        k = 2.0f * (DayFraction() - 0.5f);
        ml::CCol4 v190 = tbl[0] * (1.0f - k) + tbl[5] * k;
            mLightGrp0->setColor(v190);
        ml::CCol4 v160 = tbl[5] * (1.0f - k) + tbl[4] * k;
            mLightGrp1->setColor(v160);
        ml::CCol4 v130 = tbl[6] * (1.0f - k) + tbl[8] * k;
            copyCol4(&mFogColor, &v130);
        field_0xA0 = 0.1f * k + 0.1f * (1.0f - k);
        field_0xA4 = 10000.0f * k + 20000.0f * (1.0f - k);
        ml::CCol4 v100 = tbl[0] * (1.0f - k) + tbl[4] * k;
            mLgtB8->setColor(v100);
        mLgtB8->setTint(tbl[2]);
        }
        goto postUpdate;

    nightBlock:
        if (getField68(this) >= 0x13 ||
            getField68(this) <= 4) {
            // Night: direct night rows.
            mLightGrp0->setColor(tbl[5]);
            mLightGrp1->setColor(tbl[4]);
            copyCol4(&mFogColor, &tbl[8]);
            field_0xA0 = 0.1f;
            field_0xA4 = 10000.0f;
            mLgtB8->setColor(tbl[4]);
            mLgtB8->setTint(tbl[2]);
        } else if (getField68(this) == 5) {
            // Dawn blend at hour 5 (no FCC scaling on the factor).
            float& k = sunAngle;
            k = DayFraction();
            ml::CCol4 vd0 = tbl[5] * (1.0f - k) + tbl[2] * k;
            mLightGrp0->setColor(vd0);
            ml::CCol4 va0 = tbl[4] * (1.0f - k) + tbl[5] * k;
            mLightGrp1->setColor(va0);
            ml::CCol4 v70 = tbl[8] * (1.0f - k) + *Env_GetSub64(getSubField78(mScene)) * k;
            copyCol4(&mFogColor, &v70);
            field_0xA0 = 0.1f * (1.0f - k) +
                         k * Env_GetFloat54(getSubField78(mScene));
            field_0xA4 = 10000.0f * (1.0f - k) +
                         k * Env_GetFloat58(getSubField78(mScene));
            ml::CCol4 v40b = tbl[4] * (1.0f - k) + tbl[9] * k;
            mLgtB8->setColor(v40b);
            mLgtB8->setTint(tbl[2]);
        }
    }

postUpdate:
    TimeLightApplyScaledColor(mLightGrp0);
    TimeLightApplyScaledColor(mLightGrp1);
    FogManSetNearFar(getSubField78(mScene),
                  field_0xA0, field_0xA4);

    if (checkBitFlag(getSubField7C(mScene)) == 0) {
        if (field_0xA8 != 0) {
            ml::CCol4 fogColour(mFogColor.r, mFogColor.r, mFogColor.r, mFogColor.a);
            FogManCopyFogWords(getSubField78(mScene),
                          &fogColour);
        } else {
            FogManCopyFogWords(getSubField78(mScene),
                          &mFogColor);
        }
    }
}
#pragma dont_inline reset


// Retail 0x80059C74 is the out-of-line ml::CMat33 default ctor: Move's
// `ml::CMat33 mtx;` emits it weak right after Move, at this address. CfCam
// still calls it by this name (its CMat33 locals inline the ctor in our build),
// so the stand-in stays until CfCam reproduces the out-of-line call.
void nopFunc(ml::CMat33* mtx) {}

// Y-axis rotation matrix: [cos,0,sin; 0,1.0f,0; -sin,0,cos]. Angles are
// scaled into fidx units by FEC before SinFIdx/CosFIdx.
ml::CMat33* Env_BuildRotY(ml::CMat33* mtx, float angle) {
    float s = nw4r::math::SinFIdx(lbl_eu_80665FEC * angle);
    float c = nw4r::math::CosFIdx(lbl_eu_80665FEC * angle);
    mtx->m[0][0] = c;
    mtx->m[0][1] = 0.0f;
    mtx->m[0][2] = s;
    mtx->m[1][0] = 0.0f;
    mtx->m[1][1] = 1.0f;
    mtx->m[1][2] = 0.0f;
    mtx->m[2][0] = -s;
    mtx->m[2][1] = 0.0f;
    mtx->m[2][2] = c;
    return mtx;
}

float scaleByGlobal(float val) { return val * ml::deg2rad; }

// Rotate the row vectors of 'mtx' about the X axis. The rotation matrix is
// built by an inlined helper that takes the matrix by pointer: the escaped
// address keeps its member stores alive, and MWCC sinks them to just before
// the '*mtx = out' write (which may alias 'rot').
static void BuildRotX(ml::CMat33* m, float angle) {
    float s = nw4r::math::SinFIdx(40.743664f * angle);
    float c = nw4r::math::CosFIdx(40.743664f * angle);
    m->m[0][0] = 1.0f;
    m->m[0][1] = 0.0f;
    m->m[0][2] = 0.0f;
    m->m[1][0] = 0.0f;
    m->m[1][1] = c;
    m->m[1][2] = -s;
    m->m[2][0] = 0.0f;
    m->m[2][1] = s;
    m->m[2][2] = c;
}

static void MulRotX(ml::CMat33* out, const ml::CMat33* a,
                    const ml::CMat33* b) {
    out->m[0][0] = a->m[0][0] * b->m[0][0] + a->m[0][1] * b->m[1][0] + a->m[0][2] * b->m[2][0];
    out->m[0][1] = a->m[0][0] * b->m[0][1] + a->m[0][1] * b->m[1][1] + a->m[0][2] * b->m[2][1];
    out->m[0][2] = a->m[0][0] * b->m[0][2] + a->m[0][1] * b->m[1][2] + a->m[0][2] * b->m[2][2];
    out->m[1][0] = a->m[1][0] * b->m[0][0] + a->m[1][1] * b->m[1][0] + a->m[1][2] * b->m[2][0];
    out->m[1][1] = a->m[1][0] * b->m[0][1] + a->m[1][1] * b->m[1][1] + a->m[1][2] * b->m[2][1];
    out->m[1][2] = a->m[1][0] * b->m[0][2] + a->m[1][1] * b->m[1][2] + a->m[1][2] * b->m[2][2];
    out->m[2][0] = a->m[2][0] * b->m[0][0] + a->m[2][1] * b->m[1][0] + a->m[2][2] * b->m[2][0];
    out->m[2][1] = a->m[2][0] * b->m[0][1] + a->m[2][1] * b->m[1][1] + a->m[2][2] * b->m[2][1];
    out->m[2][2] = a->m[2][0] * b->m[0][2] + a->m[2][1] * b->m[1][2] + a->m[2][2] * b->m[2][2];
}

// Rotate the row vectors of 'mtx' about the X axis: build the X-rotation
// matrix as a local (identity row plus cos/-sin and sin/cos of the
// fidx-scaled angle), multiply into a temporary, then store back.
void Env_ApplyRotX(ml::CMat33* mtx, float angle) {
    float s = nw4r::math::SinFIdx(40.743664f * angle);
    float c = nw4r::math::CosFIdx(40.743664f * angle);
    float ns = -s;
    ml::CMat33 rot;
    rot.m[0][0] = 1.0f;
    rot.m[0][1] = 0.0f;
    rot.m[0][2] = 0.0f;
    rot.m[1][0] = 0.0f;
    rot.m[1][1] = c;
    rot.m[1][2] = ns;
    rot.m[2][0] = 0.0f;
    rot.m[2][1] = s;
    rot.m[2][2] = c;
    ml::CMat33 out;
    out.m[2][2] = rot.m[2][0] * mtx->m[0][2] + rot.m[2][1] * mtx->m[1][2] + rot.m[2][2] * mtx->m[2][2];
    out.m[0][1] = rot.m[0][0] * mtx->m[0][1] + rot.m[0][1] * mtx->m[1][1] + rot.m[0][2] * mtx->m[2][1];
    out.m[0][0] = rot.m[0][0] * mtx->m[0][0] + rot.m[0][1] * mtx->m[1][0] + rot.m[0][2] * mtx->m[2][0];
    out.m[1][0] = rot.m[1][0] * mtx->m[0][0] + rot.m[1][1] * mtx->m[1][0] + rot.m[1][2] * mtx->m[2][0];
    out.m[0][2] = rot.m[0][0] * mtx->m[0][2] + rot.m[0][1] * mtx->m[1][2] + rot.m[0][2] * mtx->m[2][2];
    out.m[2][0] = rot.m[2][0] * mtx->m[0][0] + rot.m[2][1] * mtx->m[1][0] + rot.m[2][2] * mtx->m[2][0];
    out.m[1][1] = rot.m[1][0] * mtx->m[0][1] + rot.m[1][1] * mtx->m[1][1] + rot.m[1][2] * mtx->m[2][1];
    out.m[1][2] = rot.m[1][0] * mtx->m[0][2] + rot.m[1][1] * mtx->m[1][2] + rot.m[1][2] * mtx->m[2][2];
    out.m[2][1] = rot.m[2][0] * mtx->m[0][1] + rot.m[2][1] * mtx->m[1][1] + rot.m[2][2] * mtx->m[2][1];
    *mtx = out;
}

// Row-major 3x3 matrix * vector, sequenced for the retail codegen order.
void Env_MtxMulVec(ml::CVec3* out, const ml::CMat33* m,
                              const ml::CVec3* v) {
    // Compute all three lanes before storing; retail stores z, x, y.
    float zc = v->x * m->m[2][0] + v->y * m->m[2][1] + v->z * m->m[2][2];
    float yc = v->x * m->m[1][0] + v->y * m->m[1][1] + v->z * m->m[1][2];
    float xc = v->x * m->m[0][0] + v->y * m->m[0][1] + v->z * m->m[0][2];
    out->z = zc;
    out->x = xc;
    out->y = yc;
}

u32 checkBitFlag(CScnEnvLgtCtrlResList* list) { return (list->flags >> 1) & 0x1u; }

// Converted to inline member function in header

void CTimeLightGrp::setColor(const ml::CCol4& color) { mColor = color; }

// Locked lights (mByte19) keep their tint.
void CVirtualLightObj::setTint(const ml::CCol4& tint) {
    if (mByte19 != 0) return;
    mTint = tint;
}

// Colour add. The four sums are computed in a,b,g,r order but stored
// b,g,r,a; temps are declared b,a,g,r so MWCC allocates b to f4 and a to f5
// like retail.
ml::CCol4 ml::CCol4::operator+(const CCol4& o) const {
    CCol4 out;
    float bl, al, gl, rl;
    al = a + o.a;
    bl = b + o.b;
    gl = g + o.g;
    rl = r + o.r;
    out.b = bl;
    out.g = gl;
    out.r = rl;
    out.a = al;
    return out;
}

void CVirtualLightObj::setColor(const ml::CCol4& color) { mColor = color; }
void CTaskEnvironment::Draw() {}

// Set clock time. Hour >= 24 and minute >= 60 reset to 0; seconds arrive as
// an int, get converted to float via the double trick, then clamp to FA0
// when they reach the FB0 limit.
void CTaskEnvironment::SetClock(int hour, int minute, int second) {
    field_0x68 = hour;
    if (hour >= 0x18) {
        field_0x68 = 0;
    }
    field_0x6C = minute;
    if (minute >= 0x3C) {
        field_0x6C = 0;
    }
    field_0x70 = (float)(u32)second;
    if (field_0x70 >= 60.0f) {
        field_0x70 = 0.0f;
    }
}

void CTaskEnvironment::AdvanceClock(float delta) {
    // Single shared conversion slot; both int->float conversions reference
    // the named sdata2 magic lbl_eu_80665FB8 so the pool relocs match retail.
    F64Conv conv;
    conv.w[0] = 0x43300000;
    float s = field_0x70 + delta;

    // First conversion scheduled before the +0x70 store (retail order).
    int secs = (int)s;
    conv.w[1] = (u32)(int)s ^ 0x80000000;
    float frac = s - (float)(conv.d - lbl_eu_80665FB8);
    field_0x70 = s;

    int addMin = secs / 60;
    int rem = secs % 60;

    if (rem < 0) {
        rem += 60;
    }

    int minute = (s32)field_0x6C + addMin;

    conv.w[1] = (u32)rem ^ 0x80000000;

    int addHour = minute / 60;

    field_0x70 = frac + (float)(conv.d - lbl_eu_80665FB8);

    field_0x6C = minute % 60;
    if ((s32)field_0x6C < 0) {
        field_0x6C += 60;
    }
    int hour = (s32)field_0x68 + addHour;
    int addDay = hour / 24;
    field_0x68 = hour % 24;
    if ((s32)field_0x68 < 0) {
        field_0x68 += 24;
    }
    int day = field_0x64 + addDay;
    int addMonth = day / 30;
    field_0x64 = day % 30;
    if ((s32)field_0x64 < 0) {
        field_0x64 += 30;
    }
    int month = field_0x60 + addMonth;
    int addTotal = month / 12;
    field_0x60 = month % 12;
    if ((s32)field_0x60 < 0) {
        field_0x60 += 12;
    }
    field_0x5C += addTotal;
}

// Returns a 0/1/2 region code for the record at (global->field_6C +
// global->field_68 * 60): 0 for records inside [0x10E, 0x41A), otherwise
// 1 (within 60 of the 0x41A boundary) or 2.
u32 Env_RegionCode() {
    u32 x = (u32)(spTaskEnvironmentManager->field_0x6C + spTaskEnvironmentManager->field_0x68 * 60);
    if ((x - 270) <= 779) {
        return 0;
    }
    return ((x - 1050) <= 59) ? 1 : 2;
}

// Allocate from the work-thread heap, construct (skipped when allocation
// fails) and register under 'parent'; the object is returned even when null.
CTaskEnvironment* Env_CreateTask(CProcess* parent, CProcess* arg) {
    CTaskEnvironment* obj = new (CWorkThreadSystem::getWorkMem()) CTaskEnvironment(arg);
    obj->Regist(parent, false);
    return obj;
}

// --- hard-symbol stubs (scaffold_hard_symbols) ---
// CTTask<T> is declared in kyoshin/CTaskGameEff.hpp (pulled in via
// harness_catalog.hpp); the out-of-line specializations below emit the retail
// Move/Draw/dtor symbols. Do not define a local CTTask here - it would clash
// with the template from CTaskGameEff.hpp.
template<> CTTask<CTaskEnvironment>::~CTTask() {}
template<> void CTTask<CTaskEnvironment>::Move() {
    if (mMoveFunc) {
        (static_cast<CTaskEnvironment*>(this)->*mMoveFunc)();
    }
}

template<> void CTTask<CTaskEnvironment>::Draw() {
    if (mDrawFunc) {
        (static_cast<CTaskEnvironment*>(this)->*mDrawFunc)();
    }
}
// Retail .bss light-preset table (dynamic init: each element runs the
// ml::CCol4 ctor in the TU's __sinit). Rows 3 (sun colour) and 9 (ambient
// colour) are read directly by BuildLights.
ml::CCol4 sCTaskEnvLightPresets[10] = {
    ml::CCol4(0.99607843f, 0.7607843f, 0.57254905f, 1.0f),
    ml::CCol4(0.99607843f, 0.7607843f, 0.57254905f, 1.0f),
    ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f),
    ml::CCol4(0.8f, 0.68235296f, 0.5882353f, 1.0f),
    ml::CCol4(0.34509805f, 0.40784314f, 0.59607846f, 1.0f),
    ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f),
    ml::CCol4(0.6f, 0.35686275f, 0.35686275f, 1.0f),
    ml::CCol4(0.6f, 0.35686275f, 0.35686275f, 1.0f),
    ml::CCol4(0.09803922f, 0.101960786f, 0.14901961f, 1.0f),
    ml::CCol4(0.5019608f, 0.5019608f, 0.5019608f, 1.0f),
};

