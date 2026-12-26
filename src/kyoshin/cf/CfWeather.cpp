// The weather of the field. A map has a normal weather and up to two areas (A and B, the wa_* and wb_* columns of the
// field map list) where another weather can break out for a while; the wind and the BGM volume follow the area. A file
// of its own: it has its own constants, strings and static initializer.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CMapSounds.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"  // getScale on the owning actor
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/CfWeather.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "monolib/math/FloatUtils.hpp"
#include <cstring>

u16 sWeather;
u16 sWeatherMapId;
u16 sWeatherMapSub;
u16 sWeatherWind;
u16 sWeatherArea;        // WEATHER_AREA_*
float sWeatherTimer;     // frames until the weather changes
ml::CFlags<u16> sWeatherMapChanged;  // bit 0: another map than the last time

// name-guess: row of the current map in the field map list. As a u16 it changes isInWeatherArea.
static inline u32 getCurFldMapRow() { return gCurFldMapRow; }

u16 getWeather() { return sWeather; }

void setCurWeather(int weather)
{
    sWeather = weather;
    sWeatherTimer = 120.0f * gCfTFrameRate;
}

// BGM volume in the current weather: 0.7 while the sound of an area's weather (0x65 for A, 0x66 for B) runs,
// 1.0 otherwise and during events.
static inline float weatherBgmVolume() {
    float volume;
    if (gmTestGameFlags(GAME_FLAG_EVENT) || gmTestGameFlags(GAME_MASK_REALTIME_EVENT)) {
        volume = 1.0f;
    } else {
        int soundId = 0;
        if (sWeatherArea == WEATHER_AREA_A) {
            soundId = 0x65;
        } else if (sWeatherArea == WEATHER_AREA_B) {
            soundId = 0x66;
        }
        int ready = 0;
        if (soundId != 0) {
            if (CMapSounds::hasSound(soundId)) {
                ready = 1;
            }
        }
        if (ready != 0) {
            volume = 0.7f;
        } else {
            volume = 1.0f;
        }
    }
    return volume;
}

// Enter an area (0: leave it): take its weather, or the normal one, and fade the BGM.
void setCurWeatherArea(u32 area) {
    sWeatherArea = (u16)area;
    if ((area & 0xFFFF) == 0) {
        sWeather = 1;
        sWeatherTimer = 120.0f * gCfTFrameRate;
    } else {
        u16 seconds;
        rollWeatherArea(sWeatherArea, 100, (u16)getClockTimeOfDay(), &seconds, &sWeather);
        sWeatherTimer = (f32)seconds * gCfTFrameRate;
    }
    float volume = weatherBgmVolume();
    MenuSndManager::setVolume(MenuSndManager::SLOT_BGM, SoundSlot::FADE_ACTION_NONE, volume, 2.0f);
    MenuSndManager::setVolume(MenuSndManager::SLOT_SUB_BGM, SoundSlot::FADE_ACTION_NONE, volume, 2.0f);
}

u32 getWeatherArea() { return sWeatherArea; }

u32 getWeatherWind() { return sWeatherWind; }

// Fill in the weather block of the save file.
void saveWeather(cf::CfNandWeatherBlock* info) {
    memset(info, 0, sizeof(cf::CfNandWeatherBlock));
    info->timer = sWeatherTimer;
    info->weather = sWeather;
    info->wind = sWeatherWind;
    info->area = sWeatherArea;
    info->mapId = sWeatherMapId;
    info->mapSub = sWeatherMapSub;
}

// Take the weather back from the save file.
void loadWeather(const cf::CfNandWeatherBlock* info) {
    sWeatherTimer = info->timer;
    sWeather = info->weather;
    sWeatherWind = info->wind;
    sWeatherArea = info->area;
    sWeatherMapId = info->mapId;
    sWeatherMapSub = info->mapSub;
    sWeatherMapChanged = 0;
}

void clearWeather() {
    f32 f = 0.0f;
    sWeather = 0;
    sWeatherMapId = 0;
    sWeatherMapSub = 0;
    sWeatherWind = 0;
    sWeatherTimer = f;
    sWeatherArea = 0;
    sWeatherMapChanged = 0;
}

void setWeatherMap(u16 mapId, u16 mapSub) {
    if (sWeatherMapId == mapId && sWeatherMapSub == mapSub) {
        sWeatherMapChanged.clear(1);
    } else {
        sWeatherMapChanged.set(1);
    }
    sWeatherTimer = 0.0f;
    sWeatherMapId = mapId;
    sWeatherMapSub = mapSub;
}

// name-guess, stripped. Evidence: the string pool starts with a "NONE" that nothing uses.
const char* CfWeather_debugName() { return "NONE"; }

// Whether `pos` lies inside a weather area: within the radius on the XZ plane and in height.
// An area with no radius covers the map; `shrink` narrows the radius by 10.
bool isInWeatherArea(const ml::CVec3* pos, u32 area, int shrink) {
    BdatHeader* bdat = ::cf::CfBdat::spFldMapListFileData;
    u16 row = (u16)getCurFldMapRow();
    ml::CVec3 center;
    f32 radius; // retail leaves it unset for any other area
    if (area == WEATHER_AREA_B) {
        center.x = getBdatStringColumnValue(bdat, "wb_size_X", row).s;
        center.y = getBdatStringColumnValue(bdat, "wb_size_Y", row).s;
        center.z = getBdatStringColumnValue(bdat, "wb_size_Z", row).s;
        radius = getBdatStringColumnValue(bdat, "wb_radius", row).h;
    } else if (area == WEATHER_AREA_A) {
        center.x = getBdatStringColumnValue(bdat, "wa_size_X", row).s;
        center.y = getBdatStringColumnValue(bdat, "wa_size_Y", row).s;
        center.z = getBdatStringColumnValue(bdat, "wa_size_Z", row).s;
        radius = getBdatStringColumnValue(bdat, "wa_radius", row).h;
    }
    if (radius <= ml::epsilon) {
        return true;
    }
    if (shrink != 0) {
        radius -= 10.0f;
    }
    ml::CVec3 diff = *pos - center;
    if (diff.x * diff.x + diff.z * diff.z < radius * radius &&
        (f32)__fabs(pos->y - center.y) < radius) {
        return true;
    }
    return false;
}

// What the story says about an area's weather. Inside the area's story window it is decided by the
// map attribute: 1 when the weather always holds, 0 when it never comes. 2 outside the window
// (or without one), where it is left to chance.
int checkWeatherStory(u32 area) {
    BdatHeader* bdat = ::cf::CfBdat::spFldMapListFileData;
    u16 row = (u16)getCurFldMapRow();
    u16 story = (u16)cf::CfGameManager::getStoryProgress();
    u16 min;
    u16 max;
    if (area == WEATHER_AREA_A) {
        min = getBdatStringColumnValue(bdat, "a_S_FLG_MIN", row).h;
        max = getBdatStringColumnValue(bdat, "a_S_FLG_MAX", row).h;
    } else if (area == WEATHER_AREA_B) {
        min = getBdatStringColumnValue(bdat, "b_S_FLG_MIN", row).h;
        max = getBdatStringColumnValue(bdat, "b_S_FLG_MAX", row).h;
    } else {
        max = 0;
        min = 0;
    }
    if (story < min) {
        return 2;
    }
    if (min == 0 && max == 0) {
        return 2;
    }
    if (min <= story && story <= max) {
        u8 atr = getBdatStringColumnValue(bdat, "mapATR", row).b;
        u32 mask = (area == WEATHER_AREA_A) ? 0x4 : 0x10;
        return (atr & mask) == 0;
    }
    return 2;
}

// Whether an area's weather may appear at this time of day (a TimeOfDay).
// Bit 0 of the time column is "always"; then two bits for each time.
bool isWeatherAreaTime(u32 area, int timeOfDay) {
    u16 row = (u16)getCurFldMapRow();
    BdatValue time = getBdatStringColumnValue(::cf::CfBdat::spFldMapListFileData, area == WEATHER_AREA_B ? "wb_time" : "wa_time", row);
    if (time.h & WEATHER_TIME_ALWAYS) {
        return true;
    }
    if ((time.h & (WEATHER_TIME_MORNING | WEATHER_TIME_MORNING_10)) && timeOfDay == TIME_OF_DAY_MORNING) {
        return true;
    }
    if ((time.h & (WEATHER_TIME_DAY | WEATHER_TIME_DAY_10)) && timeOfDay == TIME_OF_DAY_DAY) {
        return true;
    }
    if ((time.h & (WEATHER_TIME_EVENING | WEATHER_TIME_EVENING_10)) && timeOfDay == TIME_OF_DAY_EVENING) {
        return true;
    }
    if ((time.h & (WEATHER_TIME_NIGHT | WEATHER_TIME_NIGHT_10)) && timeOfDay == TIME_OF_DAY_NIGHT) {
        return true;
    }
    return false;
}

// Weather of an area, its length in seconds and (returned) its chance in percent. The time column
// raises the chance by 5 or 10 at its times of day; with bit 9 or 10 set, a roll below 3 gives
// a certain weather of 6 or 12 minutes.
u16 rollWeatherArea(u32 area, u32 roll, int timeOfDay, u16* outSeconds, u16* outWeather) {
    BdatHeader* bdat = ::cf::CfBdat::spFldMapListFileData;
    u16 row = (u16)getCurFldMapRow();
    BdatValue popRateCell = getBdatStringColumnValue(bdat, area == WEATHER_AREA_B ? "wb_pop_rate" : "wa_pop_rate", row);
    u16 chance = popRateCell.b;
    BdatValue endTime = getBdatStringColumnValue(bdat, area == WEATHER_AREA_B ? "wb_end_time" : "wa_end_time", row);
    u16 seconds = endTime.b;
    BdatValue time = getBdatStringColumnValue(bdat, area == WEATHER_AREA_B ? "wb_time" : "wa_time", row);
    BdatValue weatherCell = getBdatStringColumnValue(bdat, area == WEATHER_AREA_B ? "wb_type" : "wa_type", row);

    seconds *= 10;
    *outWeather = weatherCell.b;
    *outSeconds = seconds;

    if ((time.h & (WEATHER_TIME_SPECIAL_360 | WEATHER_TIME_SPECIAL_720)) && roll < 3) {
        u16 special = 360;
        if (time.h & WEATHER_TIME_SPECIAL_720) {
            special = 720;
        }
        *outSeconds = special;
        return 100;
    }
    if ((time.h & (WEATHER_TIME_MORNING | WEATHER_TIME_MORNING_10)) && timeOfDay == TIME_OF_DAY_MORNING) {
        int bonus = 5;
        if (time.h & WEATHER_TIME_MORNING_10) {
            bonus = 10;
        }
        chance += bonus;
    } else if ((time.h & (WEATHER_TIME_DAY | WEATHER_TIME_DAY_10)) && timeOfDay == TIME_OF_DAY_DAY) {
        int bonus = 5;
        if (time.h & WEATHER_TIME_DAY_10) {
            bonus = 10;
        }
        chance += bonus;
    } else if ((time.h & (WEATHER_TIME_EVENING | WEATHER_TIME_EVENING_10)) && timeOfDay == TIME_OF_DAY_EVENING) {
        int bonus = 5;
        if (time.h & WEATHER_TIME_EVENING_10) {
            bonus = 10;
        }
        chance += bonus;
    } else if ((time.h & (WEATHER_TIME_NIGHT | WEATHER_TIME_NIGHT_10)) && timeOfDay == TIME_OF_DAY_NIGHT) {
        int bonus = 5;
        if (time.h & WEATHER_TIME_NIGHT_10) {
            bonus = 10;
        }
        chance += bonus;
    }
    *outSeconds = (u16)(seconds - ml::math::mtRand(seconds / 3));
    return chance;
}

// Next weather and its length in seconds: tries area B, then area A, and falls back to the normal
// weather for three minutes. *area is the current area on entry and the chosen one on return; an
// area does not follow itself unless the map changed. outRoll and outChance are the numbers
// that decided it.
u16 pickNextWeather(const ml::CVec3* pos, u16* outSeconds, u16* area, u16* outRoll,
                       u16* outChance) {
    u16 mapChanged;
    u16 oldArea = *area;
    if (::cf::CfBdat::spFldMapListFileData != nullptr) {
        u16 timeOfDay = (u16)getClockTimeOfDay();
        mapChanged = sWeatherMapChanged.test(1);
        sWeatherMapChanged.clear(1);
        u16 roll = (u16)ml::math::mtRand(100);
        for (*area = WEATHER_AREA_B; *area >= WEATHER_AREA_A; (*area)--) {
            u16 seconds;
            u16 newWeather;
            if (!isInWeatherArea(pos, *area, 1)) {
                continue;
            }
            int story = checkWeatherStory(*area);
            if (story == 0) {
                continue;
            }
            u16 areaRoll = (u16)ml::math::mtRand(100);
            u16 areaChance = rollWeatherArea(*area, roll, timeOfDay, &seconds, &newWeather);
            if (newWeather == 0) {
                continue;
            }
            if (areaChance == 100) {
                areaRoll = roll;
            }
            u16 chance = areaChance;
            if (story == 1) {
                chance = 100;
            } else if (mapChanged != 0) {
                if (newWeather == sWeather) {
                    chance = 100;
                }
            } else if (*area == oldArea) {
                continue;
            }
            if (areaRoll >= chance) {
                continue;
            }
            *outSeconds = seconds;
            *outRoll = areaRoll;
            *outChance = chance;
            return newWeather;
        }
    }
    *area = WEATHER_AREA_NONE;
    *outRoll = 0;
    *outChance = 0;
    *outSeconds = 180;
    return 1;
}

float getWeatherBgmVolume() { return weatherBgmVolume(); }

// Count the current weather down and pick the next one when it is over, when `pos` leaves the
// area or when the area's time of day has passed. A weather the story fixes stays.
void updateWeatherState(const ml::CVec3* pos) {
    int story = checkWeatherStory(sWeatherArea);
    if (story == 1) {
        u16 row = (u16)getCurFldMapRow();
        sWeather = getBdatStringColumnValue(::cf::CfBdat::spFldMapListFileData, sWeatherArea == WEATHER_AREA_B ? "wb_type" : "wa_type", row).b;
        return;
    }
    sWeatherTimer -= getPlayClockStep();
    if (sWeatherTimer > 0.0f) {
        if (sWeatherArea == WEATHER_AREA_NONE) {
            return;
        }
        if ((sWeatherArea == WEATHER_AREA_A || sWeatherArea == WEATHER_AREA_B) && !isInWeatherArea(pos, sWeatherArea, 0)) {
            sWeatherTimer = 0.0f;
            return;
        }
        u16 timeOfDay = (u16)getClockTimeOfDay();
        u16 isTime = (u16)isWeatherAreaTime(sWeatherArea, timeOfDay);
        if (isTime != 0 && story != 0) {
            return;
        }
    }
    // Over (or out of place): pick the next one.
    u16 seconds;
    u16 chance;
    u16 roll;
    sWeather = pickNextWeather(pos, &seconds, &sWeatherArea, &roll, &chance);
    sWeatherTimer = (f32)seconds * gCfTFrameRate;
    float volume = weatherBgmVolume();
    MenuSndManager::setVolume(MenuSndManager::SLOT_BGM, SoundSlot::FADE_ACTION_NONE, volume, 2.0f);
    MenuSndManager::setVolume(MenuSndManager::SLOT_SUB_BGM, SoundSlot::FADE_ACTION_NONE, volume, 2.0f);
}

// Wind columns of the normal weather by time of day.
const char* sWindColumnNames[] = {"", "wind_M", "wind_D", "wind_E", "wind_N", nullptr};

// Take the wind of the current area, or of the time of day outside the areas.
static inline void updateWind(BdatHeader* bdat, u16 row) {
    if (bdat != nullptr) {
        if (sWeatherArea == WEATHER_AREA_NONE) {
            sWeatherWind = getBdatStringColumnValue(
                bdat, sWindColumnNames[(u16)getClockTimeOfDay()], row).b;
        } else if (sWeatherArea == WEATHER_AREA_A) {
            sWeatherWind = getBdatStringColumnValue(bdat, "wind_WA", row).b;
        } else if (sWeatherArea == WEATHER_AREA_B) {
            sWeatherWind = getBdatStringColumnValue(bdat, "wind_WB", row).b;
        }
    }
}

void tickWeather(const ml::CVec3* pos) {
    updateWind(::cf::CfBdat::spFldMapListFileData, getCurFldMapRow());
    updateWeatherState(pos);
}
