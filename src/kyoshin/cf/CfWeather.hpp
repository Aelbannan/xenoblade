#pragma once

#include <types.h>

namespace ml { struct CVec3; }

// The weather of the field: a map has a normal weather and up to two areas (A and B) with a weather
// of their own, described by the wa_* and wb_* columns of the field map list. Defined in
// code_8016F2E0.cpp. All function names are guesses, after the CfT_* functions of the clock.

namespace cf {

// Weather block of the save file.
struct CfNandWeatherBlock {
    f32 timer;      // 0x00: frames until the weather changes
    u16 weather;    // 0x04
    u16 wind;       // 0x06
    u16 mapId;      // 0x08
    u16 mapSub;     // 0x0A
    u16 area;       // 0x0C
    u16 landmarkId; // 0x0E: last landmark, filled in by CfNandManager
};

} // namespace cf

// Values of the weather area.
enum {
    WEATHER_AREA_NONE,
    WEATHER_AREA_A,
    WEATHER_AREA_B
};

u16 CfWeather_get();
void CfWeather_set(int weather);
void CfWeather_setArea(u32 area);
u32 CfWeather_getArea();
u32 CfWeather_getWind();

void CfWeather_save(cf::CfNandWeatherBlock* info);
void CfWeather_load(const cf::CfNandWeatherBlock* info);
void CfWeather_clear();
void CfWeather_setMap(u16 mapId, u16 mapSub);

int CfWeather_isInArea(const ml::CVec3* pos, u32 area, int shrink);
int CfWeather_checkStory(u32 area);
int CfWeather_isAreaTime(u32 area, int timeOfDay);
u16 CfWeather_rollArea(u32 area, u32 roll, int timeOfDay, u16* outSeconds, u16* outWeather);
u16 CfWeather_pickNext(const ml::CVec3* pos, u16* outSeconds, u16* area, u16* outRoll,
                       u16* outChance);
float CfWeather_getBgmVolume();
void CfWeather_updateWeather(const ml::CVec3* pos);
void CfWeather_update(const ml::CVec3* pos);
