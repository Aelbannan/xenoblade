#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/math/CMat33.hpp"
#include "monolib/scn/CVirtualLightObj.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "libs/monolib/src/scn/CVirtualLightAmb.hpp"
#include "monolib/scn/CVirtualLightDir.hpp"
#include "monolib/math/CCol4.hpp"
#include "kyoshin/CTimeLightGrp.hpp"

// Env-controller list owner reached through the scene slot at +0x7C
// (monolib CScnEnvLgtCtrl.hpp; Init ORs 0x80 into its flag word).
struct CScnEnvLgtCtrlResList;

// Imports used only by CTaskEnvironment::Move.
class CVirtualLightObj2;

// Global null pointer-to-member-function constant (3 words).
extern u32 __ptmf_null[3];

#include "monolib/work/CTTask.hpp"

// Sky light and fog of the map, driven by a clock of its own. The member names are guesses from their use.
class CTaskEnvironment : public CTTask<CTaskEnvironment> {
public:
    // Retail keeps __ct__CTaskEnvironment out-of-line; declared/defined in
    // the cpp as the retail C-linkage entry point.
    CTaskEnvironment(CProcess* pArg);
    virtual ~CTaskEnvironment();
    void Init();
    void Term();
    void Move();
    void Draw();
    // Progress through the current hour, 0..1.
    float getHourFraction() const {
        return mMinute / 60.0f + mSecond / 60.0f / 60.0f;
    }
    int getHour() const { return mHour; }
    void SetClock(int hour, int minute, int second);
    void AdvanceClock(float delta);
    void BuildLights();

    static CTaskEnvironment* getInstance();
    // name-guess: part of the day, 0 from 4:30 to 17:30, 1 for the hour after that, 2 at night.
    static u32 getDayPart();
    // Allocate (0xEC bytes from the work-thread heap), construct and register a
    // CTaskEnvironment under 'parent'.
    static CTaskEnvironment* create(CProcess* parent, CProcess* arg);

    /* 0x54 */ CScn* mScene;
    /* 0x58 */ u8 mClockStopped;
    /* 0x5C */ s32 mYear;
    /* 0x60 */ s32 mMonth;
    /* 0x64 */ s32 mDay;
    /* 0x68 */ s32 mHour;
    /* 0x6C */ s32 mMinute;
    /* 0x70 */ f32 mSecond;
    /* 0x74 */ f32 mAxialTilt;  // degrees
    /* 0x78 */ f32 mLatitude;  // degrees
    /* 0x7C */ ml::CVec3 mSunDir;
    /* 0x88 */ f32 mSunRotY;
    /* 0x8C */ f32 mSunRotX;
    /* 0x90 */ ml::CCol4 mFogColor; // fog colour (CScnFogMan +0x64 copy)
    /* 0xA0 */ f32 mFogNear;      // fog near (CScnFogMan +0x54 copy)
    /* 0xA4 */ f32 mFogFar;      // fog far (CScnFogMan +0x58 copy)
    /* 0xA8 */ u8 mMonochrome;  // monochrome picture (visions, realtime events)
    /* 0xAC */ CVirtualLightObj* mLgtAC;  // sun colour light
    /* 0xB0 */ CVirtualLightObj* mLgtB0;  // ambient
    /* 0xB4 */ u32 mPadB4;
    /* 0xB8 */ CVirtualLightObj* mLgtB8;
    /* 0xBC */ CVirtualLightObj* mLgtBC;
    /* 0xC0 */ CVirtualLightObj* mLgtC0;
    /* 0xC4 */ CVirtualLightObj* mLgtC4;
    /* 0xC8 */ CVirtualLightObj* mLgtC8;
    /* 0xCC */ u32 mPadCC;
    /* 0xD0 */ u32 mPadD0;
    /* 0xD4 */ CVirtualLightObj* mLgtD4;
    /* 0xD8 */ CVirtualLightObj* mLgtD8;
    /* 0xDC */ CVirtualLightObj* mLgtDC;
    /* 0xE0 */ CTimeLightGrp* mLightGrp0;  // sun/ambient group
    /* 0xE4 */ CTimeLightGrp* mLightGrp1;  // second group
    /* 0xE8 */ u8 mLightsFixed;
    /* 0xE9 */ u8 field_0xE9;
    /* 0xEA */ u8 field_0xEA;
};

// The live task (null when there is none).
extern CTaskEnvironment* spTaskEnvironmentManager;
