
#include "kyoshin/harness_catalog.hpp"
#include "monolib/scn/CScn.hpp"

#include "functions.hpp"

#include "kyoshin/cf/CTaskEnvironment.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "nw4r/math/math_triangular.h"
#include <new>

CTaskEnvironment* spTaskEnvironmentManager = nullptr;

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
    mDayModelAmbient = nullptr;
    mDayModelDir = nullptr;
    mPadB4 = 0;
    mMapAmbient = nullptr;
    mDayMapAmbient = nullptr;
    mDayMapDir = nullptr;
    mNightModelAmbient = nullptr;
    mNightModelDir = nullptr;
    mPadCC = 0;
    mPadD0 = 0;
    mNightMapAmbient = nullptr;
    mNightMapDir = nullptr;
    mIndoorAmbient = nullptr;
    mDayLights = nullptr;
    mNightLights = nullptr;
    mLightsFixed = 0;
    field_0xE9 = 0;
    field_0xEA = 0;

    spTaskEnvironmentManager = this;
    mFogColor = scene->getFogMan()->getBaseColor();
    mFogNear = scene->getFogMan()->getBaseStart();
    mFogFar = scene->getFogMan()->getBaseEnd();
}

CTaskEnvironment::~CTaskEnvironment() {
    spTaskEnvironmentManager = nullptr;
}

CTaskEnvironment* CTaskEnvironment::getInstance() { return spTaskEnvironmentManager; }

// The linker removed this function from the game; its body and its name are a guess. Evidence: the inline functions
// getLgtCtrl, getHourFraction and getVirtualLight come out at this place in this order, so a function here called them
// first, and the constant pool has 60.0f, 24.0f and the int conversion here.
// Gives the scene the time of the clock at once, without Move: the light controllers and the ambient light of the map,
// which is half as bright at midnight as at noon.
void CTaskEnvironment::ApplyClock() {
    mScene->getLgtCtrl()->setTime((int)((mMinute + mHour * 60) * 60 + mSecond));

    float hoursFromNoon = ml::math::abs(mHour - 12 + getHourFraction());
    mScene->getVirtualLight()->setMapAmbient(&sAmbientColor, 1.0f - hoursFromNoon / 24.0f);
}

// Creates the lights; all but the one of the indoor lights go into one of the two groups.
void CTaskEnvironment::BuildLights() {
    mScene->getVirtualLight()->reset(nullptr);

    mDayLights = new (mScene->getAllocHandle()) CTimeLightGrp(mScene);
    mNightLights = new (mScene->getAllocHandle()) CTimeLightGrp(mScene);

    mIndoorAmbient = mScene->getVirtualLight()->createAmbient(&mScene->getVirtualLight()->mIndoorLights,
        ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f), 1.0f);
    mIndoorAmbient->mTintLocked = 1;
    mDayModelAmbient = mScene->getVirtualLight()->createAmbient(&mScene->getVirtualLight()->mModelLights,
        ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);
    mDayModelDir = mScene->getVirtualLight()->createDir(&mScene->getVirtualLight()->mModelLights,
        ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f), &ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);
    mMapAmbient =
        mScene->getVirtualLight()->createAmbient(&mScene->getVirtualLight()->mMapAmbientLights,
                      sAmbientColor, 1.0f);
    mDayMapAmbient = mScene->getVirtualLight()->createAmbient(&mScene->getVirtualLight()->mMapLights,
        ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);

    // The sun, at half its colour.
    mDayMapDir = mScene->getVirtualLight()->createDir(&mScene->getVirtualLight()->mMapLights,
        sSunColor * 0.5f, &ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);
    mNightModelAmbient = mScene->getVirtualLight()->createAmbient(&mScene->getVirtualLight()->mModelLights,
        ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);
    mNightModelDir = mScene->getVirtualLight()->createDir(&mScene->getVirtualLight()->mModelLights,
        ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f), &ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);
    mNightMapAmbient = mScene->getVirtualLight()->createAmbient(&mScene->getVirtualLight()->mMapLights,
        ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);
    mNightMapDir = mScene->getVirtualLight()->createDir(&mScene->getVirtualLight()->mMapLights,
        sSunColor * 0.5f, &ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);

    mDayLights->pushBack(mDayModelAmbient);
    mDayLights->pushBack(mDayModelDir);
    mDayLights->pushBack(mMapAmbient);
    mDayLights->pushBack(mDayMapAmbient);
    mDayLights->pushBack(mDayMapDir);
    mNightLights->pushBack(mNightModelAmbient);
    mNightLights->pushBack(mNightModelDir);
    mNightLights->pushBack(mNightMapAmbient);
    mNightLights->pushBack(mNightMapDir);

    mFogColor = mScene->getFogMan()->getBaseColor();
}

void CTaskEnvironment::Init() {
    BuildLights();
    mScene->getLgtCtrl()->enableFilters(1);
    mScene->getLgtCtrl()->mFlags.set(0x80);
}

void CTaskEnvironment::Term() {
    mScene->getLgtCtrl()->enableFilters(0);
    if (mNightLights != nullptr) {
        delete mNightLights;
        mNightLights = nullptr;
    }
    if (mDayLights != nullptr) {
        delete mDayLights;
        mDayLights = nullptr;
    }
}

// Moves the sun and the moon with the time of day and blends the colours of the lights, the sky and the fog between the
// hours.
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
            mDayLights->setColor(sDayColor);
            mNightLights->setColor(sBlackColor);
            mFogColor = mScene->getFogMan()->getBaseColor();
            mFogNear = mScene->getFogMan()->getBaseStart();
            mFogFar = mScene->getFogMan()->getBaseEnd();
            mScene->getVirtualLight()->setMapAmbient(&sAmbientColor, 1.0f);
            mMapAmbient->setTint(sDayColor);
        } else if (getHour() >= 17 && getHour() <= 18) {
            if (getHour() == 17 && getHourFraction() < 0.5f) {
                float k = 2.0f * getHourFraction();
                mDayLights->setColor(sDayColor * (1.0f - k) + sDuskColor * k);
                mNightLights->setColor(sBlackColor);
                mFogColor = mScene->getFogMan()->getBaseColor() * (1.0f - k) + sDuskFogColor * k;
                mFogNear = 0.1f * k + (1.0f - k) * mScene->getFogMan()->getBaseStart();
                mFogFar = 20000.0f * k + (1.0f - k) * mScene->getFogMan()->getBaseEnd();
                mMapAmbient->setColor(sAmbientColor * (1.0f - k) + sDuskColor * k);
                mMapAmbient->setTint(sDayColor);
            } else if ((getHour() == 17 && getHourFraction() >= 0.5f) ||
                       (getHour() == 18 && getHourFraction() < 0.5f)) {
                mDayLights->setColor(sDuskColor);
                mNightLights->setColor(sBlackColor);
                mFogColor = sDuskFogColor;
                mFogNear = 0.1f;
                mFogFar = 20000.0f;
                mMapAmbient->setColor(sDuskColor);
                mMapAmbient->setTint(sDayColor);
            } else if (getHour() == 18 && getHourFraction() >= 0.5f) {
                float k = 2.0f * (getHourFraction() - 0.5f);
                mDayLights->setColor(sDuskColor * (1.0f - k) + sBlackColor * k);
                mNightLights->setColor(sBlackColor * (1.0f - k) + sNightColor * k);
                mFogColor = sDuskFogColor * (1.0f - k) + sNightFogColor * k;
                mFogNear = 0.1f * (1.0f - k) + 0.1f * k;
                mFogFar = 20000.0f * (1.0f - k) + 10000.0f * k;
                mMapAmbient->setColor(sDuskColor * (1.0f - k) + sNightColor * k);
                mMapAmbient->setTint(sDayColor);
            }
        } else if (getHour() >= 19 || getHour() <= 4) {
            mDayLights->setColor(sBlackColor);
            mNightLights->setColor(sNightColor);
            mFogColor = sNightFogColor;
            mFogNear = 0.1f;
            mFogFar = 10000.0f;
            mMapAmbient->setColor(sNightColor);
            mMapAmbient->setTint(sDayColor);
        } else if (getHour() == 5) {
            float k = getHourFraction();
            mDayLights->setColor(sBlackColor * (1.0f - k) + sDayColor * k);
            mNightLights->setColor(sNightColor * (1.0f - k) + sBlackColor * k);
            mFogColor = sNightFogColor * (1.0f - k) + mScene->getFogMan()->getBaseColor() * k;
            mFogNear = 0.1f * (1.0f - k) + k * mScene->getFogMan()->getBaseStart();
            mFogFar = 10000.0f * (1.0f - k) + k * mScene->getFogMan()->getBaseEnd();
            mMapAmbient->setColor(sNightColor * (1.0f - k) + sAmbientColor * k);
            mMapAmbient->setTint(sDayColor);
        }

        mDayLights->applyScaledColor();
        mNightLights->applyScaledColor();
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

u32 CTaskEnvironment::getDayPart() {
    u32 minutes = spTaskEnvironmentManager->mMinute + spTaskEnvironmentManager->mHour * 60;
    if ((minutes - 270) <= 779) {
        return 0;
    }
    return ((minutes - 1050) <= 59) ? 1 : 2;
}

CTaskEnvironment* CTaskEnvironment::create(CProcess* parent, CProcess* sceneParent) {
    CTaskEnvironment* obj = new (CWorkThreadSystem::getWorkMem()) CTaskEnvironment(sceneParent);
    obj->Regist(parent, false);
    return obj;
}
