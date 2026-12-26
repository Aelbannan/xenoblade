#pragma once

#include <types.h>
#include "kyoshin/cf/object/IObjectInfo.hpp"

struct BdatHeader;

namespace cf {

class CfObject;
class CfObjectEff; // effect object array elements

// The effects of the map. It owns the effects it starts, and they call releaseEffect when they end. IObjectInfo is a
// private base: it is not in the RTTI base list.
class CfMapEffectManager : IObjectInfo {
public:
    CfMapEffectManager();
    virtual ~CfMapEffectManager();
    virtual void releaseEffect(CfObjectEff* target);

    void release();
    void resetSlots();
    int checkRowProgress(int index);
    void update();
    void updateTimeBanner();
    void updateRow(int index, BdatHeader* bdat);
    void updateRows();
    bool isPlayTime(int timeOfDay, int hour, int playTime);
    void setMono(int isMono);
    static void setVisible(int isVisible);
    static void setStepIntervals(float first, float second);
    static void setStepInterval(float val);

    static CfMapEffectManager* sInstance;

    // Time and weather at the last updateRows (-1: update again).
    s16 mTimeOfDay;               // 0x04
    s16 mHour;                    // 0x06
    s16 mMinute;                  // 0x08
    s16 mWeather;                 // 0x0A
    // One entry for each row of the map's effect list.
    enum { EFFECT_NUM = 0x24 };

    CfObjectEff* mEffects[EFFECT_NUM];  // 0x0C
    u16 mPlayed[EFFECT_NUM];      // 0x9C name-guess: an effect that does not loop was started: 1 or the hour
    u16 mSignals[EFFECT_NUM];          // 0xE4 name-guess: the signal the effect was given last
    s16 mBannerTimeOfDay;          // 0x12C
    s16 mBannerHour;               // 0x12E time of the last updateTimeBanner
    s16 mBannerMinute;             // 0x130
    CfObjectEff* mBanner;    // 0x134 the banner for the new day or the night
    u8 mVisible;                  // 0x138
};

class CfObjectActor;

} // namespace cf

// name-guess: step interval that leaving battle restores with setStepInterval.
extern const float gMapEffectDefaultStepInterval;

// The actor that a PC or enemy is, null for all other objects.
cf::CfObjectActor* getObjectActor(cf::CfObject* obj);
