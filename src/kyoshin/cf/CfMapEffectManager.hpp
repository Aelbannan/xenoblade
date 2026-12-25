#pragma once

#include <types.h>
#include "kyoshin/cf/object/IObjectInfo.hpp"

struct BdatHeader;

namespace cf {

class CfObject;
class CfObjectEff; // effect object array elements

// Map-effect manager. The game manager owns the single instance
// (CfGameManager +0xA0); the static accessors work on sInstance. It owns the
// effects it spawns (CfObjectEff::mListener), which call releaseEffect when they
// go away. The base is private: retail's destructor record destroys an
// IObjectInfo at +0 while the class's RTTI lists no base, and MWCC leaves only
// non-public bases out of that list.
class CfMapEffectManager : IObjectInfo {
public:
    CfMapEffectManager();
    virtual ~CfMapEffectManager();
    virtual void releaseEffect(CfObjectEff* target);

    void release();
    void resetSlots();
    int checkRowProgress(int index);
    void update();
    void updateSceneEffect();
    void updateRow(int index, BdatHeader* bdat);
    void updateRows();
    int isPlayTime(int b, int c, int d);
    void setMono(int flag);
    static void setVisible(int enable);
    static void setStepIntervals(float first, float second);
    static void setStepInterval(float val);

    static CfMapEffectManager* sInstance;

    // Time and weather at the last updateRows (-1: update again).
    s16 mTimeOfDay;               // 0x04
    s16 mHour;                    // 0x06
    s16 mMinute;                  // 0x08
    s16 mWeather;                 // 0x0A
    // One entry for each row of the map's effect list.
    CfObjectEff* mEffects[0x24];  // 0x0C
    u16 mPlayed[0x24];            // 0x9C name-guess: an effect that does not loop was started
    u16 mSignals[0x24];           // 0xE4 name-guess: the signal the effect was given last
    s16 mSceneTimeOfDay;          // 0x12C
    s16 mSceneHour;               // 0x12E time of the last updateSceneEffect
    s16 mSceneMinute;             // 0x130
    CfObjectEff* mSceneEffect;    // 0x134 effect of the whole scene (released via gmRemoveObject)
    u8 mVisible;                  // 0x138
};

class CfObjectActor;

} // namespace cf

// name-guess: step interval that leaving battle restores with setStepInterval.
extern const float gMapEffectDefaultStepInterval;

// Retail C-ABI battle/map owner resolver defined in CfMapEffectManager.cpp:
// the object's actor (CfObjectMove at actor +0x3E9C) when its flags mark it
// as a PC/enemy (bit 1 / bit 2), else null. Single canonical declaration;
// other TUs include this owning header.
cf::CfObjectActor* MapFx_ResolveOwner(cf::CfObject* obj);
