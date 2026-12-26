#pragma once

#include <types.h>

namespace ml { struct CVec3; }

// The weather of the field: a map has a normal weather and up to two areas (A and B) with a weather
// of their own, described by the wa_* and wb_* columns of the field map list. Defined in
// CfWeather.cpp. All function names are guesses, after the CfT_* functions of the clock.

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

// name-guess: bits of the columns "wa_time" and "wb_time". Every time of day has a bit for 5 percent more chance and
// one for 10; SPECIAL are the rare spells of so many seconds.
enum WeatherTime {
    WEATHER_TIME_ALWAYS = 0x1,
    WEATHER_TIME_MORNING = 0x2,
    WEATHER_TIME_MORNING_10 = 0x4,
    WEATHER_TIME_DAY = 0x8,
    WEATHER_TIME_DAY_10 = 0x10,
    WEATHER_TIME_EVENING = 0x20,
    WEATHER_TIME_EVENING_10 = 0x40,
    WEATHER_TIME_NIGHT = 0x80,
    WEATHER_TIME_NIGHT_10 = 0x100,
    WEATHER_TIME_SPECIAL_360 = 0x200,
    WEATHER_TIME_SPECIAL_720 = 0x400
};

u16 getWeather();
void setCurWeather(int weather);
void setCurWeatherArea(u32 area);
u32 getWeatherArea();
u32 getWeatherWind();

void saveWeather(cf::CfNandWeatherBlock* info);
void loadWeather(const cf::CfNandWeatherBlock* info);
void clearWeather();
void setWeatherMap(u16 mapId, u16 mapSub);

bool isInWeatherArea(const ml::CVec3* pos, u32 area, int shrink);
int checkWeatherStory(u32 area);
bool isWeatherAreaTime(u32 area, int timeOfDay);
u16 rollWeatherArea(u32 area, u32 roll, int timeOfDay, u16* outSeconds, u16* outWeather);
u16 pickNextWeather(const ml::CVec3* pos, u16* outSeconds, u16* area, u16* outRoll,
                       u16* outChance);
float getWeatherBgmVolume();
void updateWeatherState(const ml::CVec3* pos);
void tickWeather(const ml::CVec3* pos);
