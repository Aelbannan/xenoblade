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
// 0x80526390-0x80526418, .rodata 0x804FB098-0x804FB0C8, .sdata
// 0x806619C8-0x806619D8, .sbss 0x80663D58-0x80663D60). MWCC emits no data
// for this TU (the C++ vtable key functions are free-function entry
// points), so the vtables/base tables, RTTI names, typeinfo
// pairs and manager pointer are defined here explicitly in retail order.
// Unspeakable CTTask<> template slots are zero here and injected by
// UNIT_RULES["CTaskEnvironment.o"] inject_relocs (CTaskManager precedent).
// ---------------------------------------------------------------------------

CTaskEnvironment* spTaskEnvironmentManager = 0;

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
    mClockStopped = (u8)0;
    mYear = 2000;
    mMonth = 0;
    mDay = 0;
    mHour = 0x10;
    mMinute = 0;
    mSecond = 0.0f;
    mAxialTilt = 23.4f;
    mLatitude = 30.0f;
    mSunDir.set(0.0f, 0.0f, 1.0f);
    mSunRotY = 0.0f;
    mSunRotX = 0.0f;
    mMonochrome = (u8)0;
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
    mLightsFixed = 0;
    field_0xE9 = 0;
    field_0xEA = 0;

    spTaskEnvironmentManager = this;
    mFogColor = scene->getFogMan()->getBaseColor();
    mFogNear = scene->getFogMan()->getBaseStart();
    mFogFar = scene->getFogMan()->getBaseEnd();
}

CTaskEnvironment::~CTaskEnvironment() {
    spTaskEnvironmentManager = 0;
}

CTaskEnvironment* Env_GetInstance() { return spTaskEnvironmentManager; }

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
    mLgtDC = mScene->getVirtualLight()->createAmbient(&mScene->getVirtualLight()->mIndoorLights,
        ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f), 1.0f);
    mLgtDC->mTintLocked = 1;
    mLgtAC = mScene->getVirtualLight()->createAmbient(&mScene->getVirtualLight()->mModelLights,
        ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);
    mLgtB0 = mScene->getVirtualLight()->createDir(&mScene->getVirtualLight()->mModelLights,
        ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f), &ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);
    mLgtB8 =
        mScene->getVirtualLight()->createAmbient(&mScene->getVirtualLight()->mMapAmbientLights,
                      sAmbientColor, 1.0f);
    mLgtBC = mScene->getVirtualLight()->createAmbient(&mScene->getVirtualLight()->mMapLights,
        ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);

    // Sun colour/direction pair built from the sdata table scaled by 0.5.
    mLgtC0 = mScene->getVirtualLight()->createDir(&mScene->getVirtualLight()->mMapLights,
        sSunColor * 0.5f, &ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);
    mLgtC4 = mScene->getVirtualLight()->createAmbient(&mScene->getVirtualLight()->mModelLights,
        ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);
    mLgtC8 = mScene->getVirtualLight()->createDir(&mScene->getVirtualLight()->mModelLights,
        ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f), &ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);
    mLgtD4 = mScene->getVirtualLight()->createAmbient(&mScene->getVirtualLight()->mMapLights,
        ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);
    mLgtD8 = mScene->getVirtualLight()->createDir(&mScene->getVirtualLight()->mMapLights,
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
    mScene->getLgtCtrl()->enableFilters(1);
    mScene->getLgtCtrl()->mFlags.set(0x80);
}

void CTaskEnvironment::Term() {
    mScene->getLgtCtrl()->enableFilters(0);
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
        u32 second = cf::CfGameManager::getClockSecond();
        SetClock(hour, minute, second & 0xFFFF);
    } else if (mClockStopped == 0) {
        AdvanceClock(2.0f * mScene->getFrameDelta());
    }

    mScene->getLgtCtrl()->showBlend(1);
    mScene->getLgtCtrl()->showSceneBloom(1);

    // Sun elevation: progress through the year.
    float yearAngle = ml::tau * (mMonth / 12.0f + mDay / 30.0f / 12.0f +
                                 mHour / 24.0f / 30.0f / 12.0f);
    ml::CMat33 mtx;
    mSunRotY = 360.0f * (mHour / 24.0f + mMinute / 60.0f / 24.0f +
                           mSecond / 60.0f / 60.0f / 24.0f);
    mSunRotX = 90.0f + mLatitude + mAxialTilt * ml::math::cos(yearAngle);

    mtx.setRotY(ml::math::degToRad(mSunRotY));
    mtx.addRotX(ml::math::degToRad(mSunRotX));
    mSunDir = mtx * ml::CVec3(0.0f, 0.0f, -1.0f);

    mScene->getLgtCtrl()->setTime((int)((mMinute + mHour * 60) * 60 + mSecond));

    if (mLightsFixed == 0 && !mScene->getLgtCtrl()->hasControllers()) {
        if (getHour() >= 6 && getHour() <= 16) {
            mLightGrp0->setColor(sDayColor);
            mLightGrp1->setColor(sBlackColor);
            mFogColor = mScene->getFogMan()->getBaseColor();
            mFogNear = mScene->getFogMan()->getBaseStart();
            mFogFar = mScene->getFogMan()->getBaseEnd();
            mScene->getVirtualLight()->setMapAmbient(&sAmbientColor, 1.0f);
            mLgtB8->setTint(sDayColor);
        } else if (getHour() >= 17 && getHour() <= 18) {
            if (getHour() == 17 && getHourFraction() < 0.5f) {
                float k = 2.0f * getHourFraction();
                mLightGrp0->setColor(sDayColor * (1.0f - k) + sDuskColor * k);
                mLightGrp1->setColor(sBlackColor);
                mFogColor = mScene->getFogMan()->getBaseColor() * (1.0f - k) + sDuskFogColor * k;
                mFogNear = 0.1f * k + (1.0f - k) * mScene->getFogMan()->getBaseStart();
                mFogFar = 20000.0f * k + (1.0f - k) * mScene->getFogMan()->getBaseEnd();
                mLgtB8->setColor(sAmbientColor * (1.0f - k) + sDuskColor * k);
                mLgtB8->setTint(sDayColor);
            } else if ((getHour() == 17 && getHourFraction() >= 0.5f) ||
                       (getHour() == 18 && getHourFraction() < 0.5f)) {
                mLightGrp0->setColor(sDuskColor);
                mLightGrp1->setColor(sBlackColor);
                mFogColor = sDuskFogColor;
                mFogNear = 0.1f;
                mFogFar = 20000.0f;
                mLgtB8->setColor(sDuskColor);
                mLgtB8->setTint(sDayColor);
            } else if (getHour() == 18 && getHourFraction() >= 0.5f) {
                float k = 2.0f * (getHourFraction() - 0.5f);
                mLightGrp0->setColor(sDuskColor * (1.0f - k) + sBlackColor * k);
                mLightGrp1->setColor(sBlackColor * (1.0f - k) + sNightColor * k);
                mFogColor = sDuskFogColor * (1.0f - k) + sNightFogColor * k;
                mFogNear = 0.1f * (1.0f - k) + 0.1f * k;
                mFogFar = 20000.0f * (1.0f - k) + 10000.0f * k;
                mLgtB8->setColor(sDuskColor * (1.0f - k) + sNightColor * k);
                mLgtB8->setTint(sDayColor);
            }
        } else if (getHour() >= 19 || getHour() <= 4) {
            mLightGrp0->setColor(sBlackColor);
            mLightGrp1->setColor(sNightColor);
            mFogColor = sNightFogColor;
            mFogNear = 0.1f;
            mFogFar = 10000.0f;
            mLgtB8->setColor(sNightColor);
            mLgtB8->setTint(sDayColor);
        } else if (getHour() == 5) {
            float k = getHourFraction();
            mLightGrp0->setColor(sBlackColor * (1.0f - k) + sDayColor * k);
            mLightGrp1->setColor(sNightColor * (1.0f - k) + sBlackColor * k);
            mFogColor = sNightFogColor * (1.0f - k) + mScene->getFogMan()->getBaseColor() * k;
            mFogNear = 0.1f * (1.0f - k) + k * mScene->getFogMan()->getBaseStart();
            mFogFar = 10000.0f * (1.0f - k) + k * mScene->getFogMan()->getBaseEnd();
            mLgtB8->setColor(sNightColor * (1.0f - k) + sAmbientColor * k);
            mLgtB8->setTint(sDayColor);
        }

        TimeLightApplyScaledColor(mLightGrp0);
        TimeLightApplyScaledColor(mLightGrp1);
        mScene->getFogMan()->setRange(mFogNear, mFogFar);
    }

    if (!mScene->getLgtCtrl()->hasControllers()) {
        if (mMonochrome != 0) {
            mScene->getFogMan()->setColor(&ml::CCol4(mFogColor.r, mFogColor.r, mFogColor.r, mFogColor.a));
        } else {
            mScene->getFogMan()->setColor(&mFogColor);
        }
    }
}

void CTaskEnvironment::Draw() {}

// Set clock time. Hour >= 24 and minute >= 60 reset to 0; seconds arrive as
// an int, get converted to float via the double trick, then clamp to FA0
// when they reach the FB0 limit.
void CTaskEnvironment::SetClock(int hour, int minute, int second) {
    mHour = hour;
    if (hour >= 0x18) {
        mHour = 0;
    }
    mMinute = minute;
    if (minute >= 0x3C) {
        mMinute = 0;
    }
    mSecond = (float)(u32)second;
    if (mSecond >= 60.0f) {
        mSecond = 0.0f;
    }
}

void CTaskEnvironment::AdvanceClock(float delta) {
    mSecond += delta;
    float fraction = mSecond - (int)mSecond;
    int second = (int)mSecond;

    int carry = second / 60;
    second %= 60;
    if (second < 0) second += 60;
    mSecond = fraction + second;

    int minute = mMinute + carry;
    carry = minute / 60;
    mMinute = minute % 60;
    if (mMinute < 0) mMinute += 60;

    int hour = mHour + carry;
    carry = hour / 24;
    mHour = hour % 24;
    if (mHour < 0) mHour += 24;

    int day = mDay + carry;
    carry = day / 30;
    mDay = day % 30;
    if (mDay < 0) mDay += 30;

    int month = mMonth + carry;
    carry = month / 12;
    mMonth = month % 12;
    if (mMonth < 0) mMonth += 12;

    mYear += carry;
}

u32 Env_GetDayPart() {
    u32 minutes = spTaskEnvironmentManager->mMinute + spTaskEnvironmentManager->mHour * 60;
    if ((minutes - 270) <= 779) {
        return 0;
    }
    return ((minutes - 1050) <= 59) ? 1 : 2;
}

// Allocate from the work-thread heap, construct (skipped when allocation
// fails) and register under 'parent'; the object is returned even when null.
CTaskEnvironment* Env_CreateTask(CProcess* parent, CProcess* arg) {
    CTaskEnvironment* obj = new (CWorkThreadSystem::getWorkMem()) CTaskEnvironment(arg);
    obj->Regist(parent, false);
    return obj;
}
