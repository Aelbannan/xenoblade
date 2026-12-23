// Auto-scaffolded catalog TU for kyoshin/cf/CTaskEnvironment
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"
#include "monolib/scn/CScn.hpp"

#include "functions.hpp"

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

// Light and fog colours for the times of day.
static ml::CCol4 sDuskColor(0.99607843f, 0.7607843f, 0.57254905f, 1.0f);
static ml::CCol4 sDuskColor2(0.99607843f, 0.7607843f, 0.57254905f, 1.0f);
static ml::CCol4 sDayColor(1.0f, 1.0f, 1.0f, 1.0f);
static ml::CCol4 sSunColor(0.8f, 0.68235296f, 0.5882353f, 1.0f);
static ml::CCol4 sNightColor(0.34509805f, 0.40784314f, 0.59607846f, 1.0f);
static ml::CCol4 sBlackColor(0.0f, 0.0f, 0.0f, 1.0f);
static ml::CCol4 sDuskFogColor(0.6f, 0.35686275f, 0.35686275f, 1.0f);
static ml::CCol4 sDuskFogColor2(0.6f, 0.35686275f, 0.35686275f, 1.0f);
static ml::CCol4 sNightFogColor(0.09803922f, 0.101960786f, 0.14901961f, 1.0f);
static ml::CCol4 sAmbientColor(0.5019608f, 0.5019608f, 0.5019608f, 1.0f);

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
    mSunDir.set(0.0f, 0.0f, 1.0f);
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
    mFogColor = scene->getFogMan()->getBaseColor();
    field_0xA0 = scene->getFogMan()->getNear();
    field_0xA4 = scene->getFogMan()->getFar();
}

// CTaskEnvironment::~CTaskEnvironment() - extern "C" free-function form
// (CCol6CheckBat/CCol6Invite precedent): outer null-check covers the delete;
// clears the global manager pointer; single inner null-guard (retail has one
// beq, unlike the double-nest in the CCol6 family) around the CProcess base
// dtor; default -O4,p (retail keeps separate stw r31/stw r30 saves).
CTaskEnvironment::~CTaskEnvironment() {
    spTaskEnvironmentManager = 0;
}

void* getGlobalSda() { return spTaskEnvironmentManager; }

// Build the environment lights: two CTimeLightGrp groups from the work heap
// (constructed with the scene as parent), then colour/ambient/directional
// lights registered into scene-manager slots, and finally copy the world clock
// into +0x90..+0xA4. (Retail keeps this as an unmangled C entry point taking
// the task.) No float is held live across a call here - every colour/direction
// vector is materialised on the stack by its ctor - so retail needs no FP
// callee-saves.
void CTaskEnvironment::BuildLights() {
    mScene->getVirtualLight()->reset(0);

    mLightGrp0 = new (mScene->getAllocHandle()) CTimeLightGrp(mScene);
    mLightGrp1 = new (mScene->getAllocHandle()) CTimeLightGrp(mScene);

    // Each colour/direction vector is an unnamed temporary at the call site:
    // MWCC materialises temporaries into caller-stack slots (best of the
    // shapes tried; ctor-arg load order still differs from retail by a swap).
    mLgtDC = scnVlCreateAmb(
        mScene->getVirtualLight(), &mScene->getVirtualLight()->res_6C,
        ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f), 1.0f);
    // Retail sets the +0x19 flag through the pointer scnVlCreateAmb returned.
    mLgtDC->mByte19 = 1;
    mLgtAC = scnVlCreateAmb(
        mScene->getVirtualLight(), &mScene->getVirtualLight()->res_0C,
        ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);
    mLgtB0 = scnVlDirFromVec(
        mScene->getVirtualLight(), &mScene->getVirtualLight()->res_0C,
        ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f), &ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);
    mLgtB8 =
        scnVlCreateAmb(mScene->getVirtualLight(), &mScene->getVirtualLight()->res_4C,
                      sAmbientColor, 1.0f);
    mLgtBC = scnVlCreateAmb(
        mScene->getVirtualLight(), &mScene->getVirtualLight()->res_2C,
        ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);

    // Sun colour/direction pair built from the sdata table scaled by 0.5.
    mLgtC0 = scnVlDirFromVec(
        mScene->getVirtualLight(), &mScene->getVirtualLight()->res_2C,
        sSunColor * 0.5f, &ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);
    mLgtC4 = scnVlCreateAmb(
        mScene->getVirtualLight(), &mScene->getVirtualLight()->res_0C,
        ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);
    mLgtC8 = scnVlDirFromVec(
        mScene->getVirtualLight(), &mScene->getVirtualLight()->res_0C,
        ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f), &ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);
    mLgtD4 = scnVlCreateAmb(
        mScene->getVirtualLight(), &mScene->getVirtualLight()->res_2C,
        ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);
    mLgtD8 = scnVlDirFromVec(
        mScene->getVirtualLight(), &mScene->getVirtualLight()->res_2C,
        sSunColor * 0.5f, &ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);

    TimeLightPushBack(mLightGrp0, mLgtAC);
    TimeLightPushBack(mLightGrp0, mLgtB0);
    TimeLightPushBack(mLightGrp0, mLgtB8);
    TimeLightPushBack(mLightGrp0, mLgtBC);
    TimeLightPushBack(mLightGrp0, mLgtC0);
    TimeLightPushBack(mLightGrp1, mLgtC4);
    TimeLightPushBack(mLightGrp1, mLgtC8);
    TimeLightPushBack(mLightGrp1, mLgtD4);
    TimeLightPushBack(mLightGrp1, mLgtD8);

    mFogColor = mScene->getFogMan()->getBaseColor();
}

void CTaskEnvironment::Init() {
    BuildLights();
    mScene->getLgtCtrl()->scnLgtSetBlendBloom(1);
    mScene->getLgtCtrl()->flags |= 0x80;
}

void CTaskEnvironment::Term() {
    mScene->getLgtCtrl()->scnLgtSetBlendBloom(0);
    if (mLightGrp1 != 0) {
        delete mLightGrp1;
        mLightGrp1 = 0;
    }
    if (mLightGrp0 != 0) {
        delete mLightGrp0;
        mLightGrp0 = 0;
    }
}

// Day-cycle light update. Reads the world clock (or CfGameManager time when
// available), advances the sun-angle/colour factors and blends the per-hour
// light presets from the sdata table into the two CTimeLightGrp groups.
void CTaskEnvironment::Move() {
    if (cf::CfGameManager::isManagerInitialized() != 0) {
        u16 hour, minute;
        cf::CfGameManager::getClockTime(&hour, &minute);
        u32 second = cf::CfGameManager::getControllerWordA3BC();
        SetClock(hour, minute, second & 0xFFFF);
    } else if (field_0x58 == 0) {
        AdvanceClock(2.0f * mScene->getFrameDelta());
    }

    mScene->getLgtCtrl()->scnLgtSetSinkBit1(1);
    mScene->getLgtCtrl()->scnLgtSetParamIdle(1);

    // Sun elevation: progress through the year.
    float yearAngle = ml::tau * (field_0x60 / 12.0f + field_0x64 / 30.0f / 12.0f +
                                 field_0x68 / 24.0f / 30.0f / 12.0f);
    ml::CMat33 mtx;
    field_0x88 = 360.0f * (field_0x68 / 24.0f + field_0x6C / 60.0f / 24.0f +
                           field_0x70 / 60.0f / 60.0f / 24.0f);
    field_0x8C = 90.0f + field_0x78 + field_0x74 * ml::math::cos(yearAngle);

    mtx.setRotY(ml::math::degToRad(field_0x88));
    mtx.addRotX(ml::math::degToRad(field_0x8C));
    mSunDir = mtx * ml::CVec3(0.0f, 0.0f, -1.0f);

    mScene->getLgtCtrl()->scnLgtBindLightArg((int)((field_0x6C + field_0x68 * 60) * 60 + field_0x70));

    if (field_0xE8 == 0 && !mScene->getLgtCtrl()->isSinkBit1()) {
        if (getHour() >= 6 && getHour() <= 16) {
            mLightGrp0->setColor(sDayColor);
            mLightGrp1->setColor(sBlackColor);
            mFogColor = mScene->getFogMan()->getBaseColor();
            field_0xA0 = mScene->getFogMan()->getNear();
            field_0xA4 = mScene->getFogMan()->getFar();
            mScene->getVirtualLight()->applyDir4C(&sAmbientColor, 1.0f);
            mLgtB8->setTint(sDayColor);
        } else if (getHour() >= 17 && getHour() <= 18) {
            if (getHour() == 17 && getHourFraction() < 0.5f) {
                float k = 2.0f * getHourFraction();
                mLightGrp0->setColor(sDayColor * (1.0f - k) + sDuskColor * k);
                mLightGrp1->setColor(sBlackColor);
                mFogColor = mScene->getFogMan()->getBaseColor() * (1.0f - k) + sDuskFogColor * k;
                field_0xA0 = 0.1f * k + (1.0f - k) * mScene->getFogMan()->getNear();
                field_0xA4 = 20000.0f * k + (1.0f - k) * mScene->getFogMan()->getFar();
                mLgtB8->setColor(sAmbientColor * (1.0f - k) + sDuskColor * k);
                mLgtB8->setTint(sDayColor);
            } else if ((getHour() == 17 && getHourFraction() >= 0.5f) ||
                       (getHour() == 18 && getHourFraction() < 0.5f)) {
                mLightGrp0->setColor(sDuskColor);
                mLightGrp1->setColor(sBlackColor);
                mFogColor = sDuskFogColor;
                field_0xA0 = 0.1f;
                field_0xA4 = 20000.0f;
                mLgtB8->setColor(sDuskColor);
                mLgtB8->setTint(sDayColor);
            } else if (getHour() == 18 && getHourFraction() >= 0.5f) {
                float k = 2.0f * (getHourFraction() - 0.5f);
                mLightGrp0->setColor(sDuskColor * (1.0f - k) + sBlackColor * k);
                mLightGrp1->setColor(sBlackColor * (1.0f - k) + sNightColor * k);
                mFogColor = sDuskFogColor * (1.0f - k) + sNightFogColor * k;
                field_0xA0 = 0.1f * (1.0f - k) + 0.1f * k;
                field_0xA4 = 20000.0f * (1.0f - k) + 10000.0f * k;
                mLgtB8->setColor(sDuskColor * (1.0f - k) + sNightColor * k);
                mLgtB8->setTint(sDayColor);
            }
        } else if (getHour() >= 19 || getHour() <= 4) {
            mLightGrp0->setColor(sBlackColor);
            mLightGrp1->setColor(sNightColor);
            mFogColor = sNightFogColor;
            field_0xA0 = 0.1f;
            field_0xA4 = 10000.0f;
            mLgtB8->setColor(sNightColor);
            mLgtB8->setTint(sDayColor);
        } else if (getHour() == 5) {
            float k = getHourFraction();
            mLightGrp0->setColor(sBlackColor * (1.0f - k) + sDayColor * k);
            mLightGrp1->setColor(sNightColor * (1.0f - k) + sBlackColor * k);
            mFogColor = sNightFogColor * (1.0f - k) + mScene->getFogMan()->getBaseColor() * k;
            field_0xA0 = 0.1f * (1.0f - k) + k * mScene->getFogMan()->getNear();
            field_0xA4 = 10000.0f * (1.0f - k) + k * mScene->getFogMan()->getFar();
            mLgtB8->setColor(sNightColor * (1.0f - k) + sAmbientColor * k);
            mLgtB8->setTint(sDayColor);
        }

        TimeLightApplyScaledColor(mLightGrp0);
        TimeLightApplyScaledColor(mLightGrp1);
        FogManSetNearFar(mScene->getFogMan(), field_0xA0, field_0xA4);
    }

    if (!mScene->getLgtCtrl()->isSinkBit1()) {
        if (field_0xA8 != 0) {
            FogManCopyFogWords(mScene->getFogMan(), &ml::CCol4(mFogColor.r, mFogColor.r, mFogColor.r, mFogColor.a));
        } else {
            FogManCopyFogWords(mScene->getFogMan(), &mFogColor);
        }
    }
}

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
    field_0x70 += delta;
    float fraction = field_0x70 - (int)field_0x70;
    int second = (int)field_0x70;

    int carry = second / 60;
    second %= 60;
    if (second < 0) second += 60;
    field_0x70 = fraction + second;

    int minute = field_0x6C + carry;
    carry = minute / 60;
    field_0x6C = minute % 60;
    if (field_0x6C < 0) field_0x6C += 60;

    int hour = field_0x68 + carry;
    carry = hour / 24;
    field_0x68 = hour % 24;
    if (field_0x68 < 0) field_0x68 += 24;

    int day = field_0x64 + carry;
    carry = day / 30;
    field_0x64 = day % 30;
    if (field_0x64 < 0) field_0x64 += 30;

    int month = field_0x60 + carry;
    carry = month / 12;
    field_0x60 = month % 12;
    if (field_0x60 < 0) field_0x60 += 12;

    field_0x5C += carry;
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
