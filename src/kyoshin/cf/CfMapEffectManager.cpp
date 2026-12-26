
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"  // cf::CfObjectEff definition
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfMapMineManager.hpp"
#include "monolib/device/CDeviceSC.hpp"   // CDeviceSC::getLanguage
#include <string.h>

const float gMapEffectDefaultStepInterval = 10.0f;
// name-guess: written by setStepInterval; setStepIntervals passes it on in place of a positive first value.
float gMapEffectStepInterval = 10.0f;
// name-guess: the last character is replaced by 1 to 8.
char* gMapEffectColumnName = "signal1";

#include "kyoshin/cf/CfGameManagerData.hpp"

using namespace cf;

CfMapEffectManager* CfMapEffectManager::sInstance;

CfMapEffectManager::CfMapEffectManager()
    : mTimeOfDay(-1), mHour(-1), mMinute(-1), mWeather(0xF) {
    memset(mEffects, 0, sizeof(mEffects));
    memset(mPlayed, 0, sizeof(mPlayed));
    memset(mSignals, 0, sizeof(mSignals));
    mBannerTimeOfDay = -1;
    mBannerHour = -1;
    mBannerMinute = -1;
    mBanner = nullptr;
    mVisible = 1;
    sInstance = this;
}

CfMapEffectManager::~CfMapEffectManager() {
    resetSlots();
    mBannerTimeOfDay = -1;
    mBannerHour = -1;
    mBannerMinute = -1;
    if (mBanner != nullptr) {
        if (isLiveObject(mBanner)) {
            mBanner->mListener = nullptr;
            gmRemoveObject(mBanner);
            mBanner = nullptr;
        }
        mBanner = nullptr;
    }
    sInstance = nullptr;
}

void CfMapEffectManager::release() {
    resetSlots();
    mBannerTimeOfDay = -1;
    mBannerHour = -1;
    mBannerMinute = -1;
    if (mBanner != nullptr) {
        if (isLiveObject(mBanner)) {
            mBanner->mListener = nullptr;
            gmRemoveObject(mBanner);
            mBanner = nullptr;
        }
        mBanner = nullptr;
    }
}

// Removes all effects.
void CfMapEffectManager::resetSlots() {
    mTimeOfDay = -1;
    mHour = -1;
    mWeather = 0xF;
    for (int i = 0; i < EFFECT_NUM; i++) {
        if (mEffects[i] != nullptr) {
            if (isLiveObject(mEffects[i])) {
                mEffects[i]->mListener = nullptr;
                gmRemoveObject(mEffects[i]);
                mEffects[i] = nullptr;
            }
            mEffects[i] = nullptr;
        }
        mPlayed[i] = 0;
        mSignals[i] = 0;
    }
}

// Whether the effect of a row is there at this point of the game: the progress of its quest, if it has one, and that of
// the story must be in its ranges.
int CfMapEffectManager::checkRowProgress(int index) {
    BdatHeader* bdat = ::cf::CfBdat::spCurMapEffListFileData;
    BdatValue questId = getBdatStringColumnValue(bdat, "questID", index);
    if (questId.h != 0) {
        u16 cur = cf::CfGameManager::getQuestProgress(questId.h);
        BdatValue questStart = getBdatStringColumnValue(bdat, "qst_sflg", index);
        BdatValue questEnd = getBdatStringColumnValue(bdat, "qst_eflg", index);
        u16 first = questStart.b;
        u16 last = questEnd.b;
        if (cur < first || cur > last) {
            return 0;
        }
    }
    u16 story = cf::CfGameManager::getStoryProgress();
    BdatValue start1 = getBdatStringColumnValue(bdat, "sflg1", index);
    BdatValue end1 = getBdatStringColumnValue(bdat, "eflg1", index);
    BdatValue start2 = getBdatStringColumnValue(bdat, "sflg2", index);
    BdatValue end2 = getBdatStringColumnValue(bdat, "eflg2", index);
    if ((story >= start1.h && story <= end1.h && end1.h != 0) ||
        (story >= start2.h && story <= end2.h && end2.h != 0)) {
        return 1;
    }
    return 0;
}

void CfMapEffectManager::update() { updateRows(); }

// Shows the banner for the new day at 4:59 and the one for the night at 18:59, in the language of the console, and
// counts the days for an award; the last one stands in the counter of AWARD_RANK_3_BOXES_50, which that award does not
// use. Not in area 1 of map 0x16.
void CfMapEffectManager::updateTimeBanner() {
    cf::CfGameManager::getTimeOfDay();
    u16 hour = (u16)cf::CfGameManager::getClockHour();
    u16 minute = (u16)cf::CfGameManager::getClockMinute();
    int type = 0;
    if (gmMapId != 0x16 || gmAreaId != 1) {
        cf::CfGameManager::getFldMapList();
        cf::CfGameManager::getMapId();
        if (mBannerHour != hour || mBannerMinute != minute) {
            if ((int)hour == 4 && (int)minute == 59) {
                type = 0xb6;
                if (CDeviceSC::getLanguage() >= SC_LANG_EN) {
                    type = (CDeviceSC::getLanguage() - SC_LANG_EN) * 2 + 0xcf;
                }
                u16 day = gCfTCalendarDay;
                if (day != cf::CfGameManager::getAwardCount(AWARD_RANK_3_BOXES_50)) {
                    u32 days = cf::CfGameManager::getAwardCount(AWARD_DAYS_366) + 1;
                    cf::CfGameManager::setAwardCount(AWARD_DAYS_366, days);
                    if (days == 366) {
                        cf::CfGameManager::queueAward(AWARD_DAYS_366);
                    }
                    cf::CfGameManager::setAwardCount(AWARD_RANK_3_BOXES_50, gCfTCalendarDay);
                }
            } else if ((int)hour == 18 && (int)minute == 59) {
                type = 0xb7;
                if (CDeviceSC::getLanguage() >= SC_LANG_EN) {
                    type = (CDeviceSC::getLanguage() - SC_LANG_EN) * 2 + 0xd0;
                }
            }
        }
        if (type != 0 && !cf::CfGameManager::isInBattle()) {
            mBannerTimeOfDay = -1;
            mBannerHour = -1;
            mBannerMinute = -1;
            if (mBanner != nullptr) {
                if (isLiveObject(mBanner)) {
                    mBanner->mListener = nullptr;
                    gmRemoveObject(mBanner);
                    mBanner = nullptr;
                }
                mBanner = nullptr;
            }
            CfObjectEff* effect = static_cast<CfObjectEff*>(cf::CfGameManager::createCommonEffect(type));
            mBanner = effect;
            effect->mListener = this;
        }
        mBannerHour = hour;
        mBannerMinute = minute;
    }
}

// Starts, signals or ends the effect of a row by weather, time, quest and story.
void CfMapEffectManager::updateRow(int index, BdatHeader* bdat) {
    // During a realtime event the effects with `erase` are hidden and stay as they are.
    if (gmGameFlags & GAME_MASK_REALTIME_EVENT) {
        BdatValue erase = getBdatStringColumnValue(bdat, "erase", index);
        if (erase.b != 0) {
            CfObjectEff* obj = mEffects[index];
            if (obj != nullptr) {
                obj->setVisible(0);
                return;
            }
        }
    }

    int isWeatherOk;
    u32 timeOfDay = cf::CfGameManager::getTimeOfDay();
    u16 hour = (u16)cf::CfGameManager::getClockHour();
    cf::CfGameManager::getClockMinute(); // result discarded (retail calls it)
    u16 curWeather = getWeather();

    BdatValue packNo = getBdatStringColumnValue(bdat, "pack_no", index);
    BdatValue weatherCell = getBdatStringColumnValue(bdat, "weather", index);
    u32 weather = weatherCell.b;
    BdatValue loopCell = getBdatStringColumnValue(bdat, "loop", index);
    u32 loop = loopCell.b;

    CfObjectEff** slot = &mEffects[index];
    if (*slot != nullptr && !isLiveObject(*slot)) {
        *slot = nullptr;
        mSignals[index] = 0;
        mPlayed[index] = 0;
    }

    BdatValue flag = getBdatStringColumnValue(bdat, "flg_eff", index);
    if (flag.h == 0 ? false : getGameFlag(flag.h + FLAG_MAP_EFFECT) == 0) {
        // Not before its flag is set.
        if (*slot != nullptr && mSignals[index] != 1) {
            (*slot)->setSignal(1);
            mSignals[index] = 1;
            mPlayed[index] = 0;
        }
        return;
    }

    int isProgressOk = checkRowProgress(index);
    isWeatherOk = 1;
    if (weather != 0 && weather != curWeather) {
        isWeatherOk = 0;
    }

    bool isTimeOk = false;
    u16 playTimes[3];
    BdatValue time1 = getBdatStringColumnValue(bdat, "playtime1", index);
    playTimes[0] = time1.b;
    BdatValue time2 = getBdatStringColumnValue(bdat, "playtime2", index);
    playTimes[1] = time2.b;
    BdatValue time3 = getBdatStringColumnValue(bdat, "playtime3", index);
    playTimes[2] = time3.b;
    getClockTimeOfDay();
    for (int i = 0; i < 3; i++) {
        if (i != 0 && playTimes[i] == 0) {
            continue;
        }
        isTimeOk |= playTimes[i] == 0 ? true : isPlayTime(timeOfDay, hour, playTimes[i]);
    }

    int isActive = 0;
    if (isProgressOk != 0 && isWeatherOk != 0 && isTimeOk) {
        isActive = 1;
    }
    if (isActive == 0) {
        if (*slot != nullptr && mSignals[index] != 1) {
            (*slot)->setSignal(1);
            mSignals[index] = 1;
            mPlayed[index] = 0;
        }
        if (loop == 0) {
            mPlayed[index] = 0;
        }
        return;
    }

    if (*slot != nullptr && mSignals[index] == 1) {
        (*slot)->setSignal(2);
        mSignals[index] = 2;
    }
    if (loop == 0 && mPlayed[index] != 0) {
        isActive = 0;
    }

    if (*slot == nullptr && isActive != 0) {
        BdatValue progFrame = getBdatStringColumnValue(bdat, "progframe", index);
        u8 caster = getBdatStringColumnValue(bdat, "caster", index).b;
        CfObject* casterObj = nullptr;
        if (caster != 0) {
            casterObj = cf::CfMapObjList::getEntry(caster);
            if (casterObj == nullptr) {
                return;
            }
        }
        float skipInterval = 1.0f;
        CfObjectEff* newObj =
            static_cast<CfObjectEff*>(cf::CfGameManager::createMapEffect(packNo.h, 0));
        if (newObj != nullptr) {
            *slot = newObj;
            if (loop != 0) {
                mPlayed[index] = hour;
            } else {
                mPlayed[index] = 1;
            }
            newObj->mListener = this;

            ml::CVec3 pos;
            pos.x = 0.0001f * (s32)getBdatStringColumnValue(bdat, "posX", index).w;
            pos.y = 0.0001f * (s32)getBdatStringColumnValue(bdat, "posY", index).w;
            pos.z = 0.0001f * (s32)getBdatStringColumnValue(bdat, "posZ", index).w;

            // Rotation in hundredths of a degree.
            ml::CVec3 degrees;
            degrees.x = 0.01f * getBdatStringColumnValue(bdat, "rotX", index).s;
            degrees.y = 0.01f * getBdatStringColumnValue(bdat, "rotY", index).s;
            degrees.z = 0.01f * getBdatStringColumnValue(bdat, "rotZ", index).s;
            ml::CVec3 rot;
            rot.x = ml::math::degToRad(degrees.x);
            rot.y = ml::math::degToRad(degrees.y);
            rot.z = ml::math::degToRad(degrees.z);
            newObj->setPos(&pos);
            newObj->setRot(&rot);
            if (casterObj != nullptr) {
                newObj->setCaster(static_cast<cf::CfObjectModel*>(casterObj), nullptr);
            }
            int isMono = cf::CfGameManager::getMap()->isMono();
            newObj->setMono(isMono);
            newObj->setVisible(mVisible);

            if (progFrame.h != 0) {
                if (getBdatStringColumnValue(bdat, "skip", index).b != 0) {
                    skipInterval = (float)getBdatStringColumnValue(bdat, "calc_frame", index).h;
                }
                newObj->setStepIntervals((float)progFrame.h, skipInterval);
            }
        }
    }

    // Signals of the effect: column n (1 to 8) tells when signal n is due.
    if (*slot != nullptr) {
        for (int i = 1; i <= 8; i++) {
            char* column = gMapEffectColumnName;
            column[6] = '0' + i;
            u8 playTime = getBdatStringColumnValue(bdat, column, index).b;
            int isTime;
            if (playTime == 0) {
                isTime = 0;
            } else {
                isTime = isPlayTime((int)timeOfDay, (int)hour, playTime);
            }
            if (isTime != 0 && i != mSignals[index]) {
                mEffects[index]->setSignal(i);
                mSignals[index] = i;
            }
        }
    }
}

void CfMapEffectManager::updateRows() {
    BdatHeader* bdat = ::cf::CfBdat::spCurMapEffListFileData;
    u32 timeOfDay = cf::CfGameManager::getTimeOfDay();
    u16 hour = (u16)cf::CfGameManager::getClockHour();
    u16 minute = (u16)cf::CfGameManager::getClockMinute();
    u16 weather = getWeather();
    int end;
    int i = (int)CBdat::getRowBase(bdat);
    end = i + (int)CBdat::getMaxRow(bdat);
    for (; i < end; i++) {
        updateRow(i, bdat);
    }
    mTimeOfDay = timeOfDay;
    mHour = hour;
    mMinute = minute;
    mWeather = weather;
}

// Whether it is the play time of a table row: up to 4 a TimeOfDay, 5 to 12 stand for three hours each.
bool CfMapEffectManager::isPlayTime(int timeOfDay, int hour, int playTime) {
    bool ret = false;
    if (playTime == TIME_OF_DAY_MORNING && timeOfDay == TIME_OF_DAY_MORNING) {
        ret = true;
    } else if (playTime == TIME_OF_DAY_DAY && timeOfDay == TIME_OF_DAY_DAY) {
        ret = true;
    } else if (playTime == TIME_OF_DAY_EVENING && timeOfDay == TIME_OF_DAY_EVENING) {
        ret = true;
    } else if (playTime == TIME_OF_DAY_NIGHT && timeOfDay == TIME_OF_DAY_NIGHT) {
        ret = true;
    } else if (playTime == 5 && (hour == 0 || hour == 1 || hour == 2)) {
        ret = true;
    } else if (playTime == 6 && (hour == 3 || hour == 4 || hour == 5)) {
        ret = true;
    } else if (playTime == 7 && (hour == 6 || hour == 7 || hour == 8)) {
        ret = true;
    } else if (playTime == 8 && (hour == 9 || hour == 10 || hour == 11)) {
        ret = true;
    } else if (playTime == 9 && (hour == 12 || hour == 13 || hour == 14)) {
        ret = true;
    } else if (playTime == 10 && (hour == 15 || hour == 16 || hour == 17)) {
        ret = true;
    } else if (playTime == 11 && (hour == 18 || hour == 19 || hour == 20)) {
        ret = true;
    } else if (playTime == 12 && (hour == 21 || hour == 22 || hour == 23)) {
        ret = true;
    }
    return ret;
}

void CfMapEffectManager::setMono(int isMono) {
    for (int i = 0; i < EFFECT_NUM; i++) {
        CfObjectEff* obj = mEffects[i];
        if (obj != nullptr) {
            obj->setMono(isMono);
        }
    }
}

void CfMapEffectManager::setVisible(int isVisible) {
    if (sInstance == nullptr) return;
    for (int i = 0; i < EFFECT_NUM; i++) {
        CfObjectEff* obj = sInstance->mEffects[i];
        if (obj != nullptr) {
            obj->setVisible(isVisible);
        }
    }
    sInstance->mVisible = isVisible;
}

// Forgets an effect that ends.
void CfMapEffectManager::releaseEffect(CfObjectEff* target) {
    if (target == mBanner) {
        mBanner->mListener = nullptr;
        mBanner = nullptr;
    }
    for (int i = 0; i < EFFECT_NUM; i++) {
        if (mEffects[i] == target) {
            mEffects[i]->mListener = nullptr;
            mEffects[i] = nullptr;
        }
    }
}

// Passes the step intervals on to every effect.
void CfMapEffectManager::setStepIntervals(float first, float second) {
    if (sInstance != nullptr) {
        float step = first > 0.0f ? gMapEffectStepInterval : first;
        for (int i = 0; i < EFFECT_NUM; i++) {
            CfObjectEff* obj = sInstance->mEffects[i];
            if (obj != nullptr) {
                obj->setStepIntervals(step, second);
            }
        }
    }
}
void CfMapEffectManager::setStepInterval(float val) { gMapEffectStepInterval = val; }

cf::CfObjectActor* getObjectActor(cf::CfObject* obj) {
    cf::CfObjectMove* move = static_cast<cf::CfObjectMove*>(obj);
    if (move != nullptr) {
        u32 flags = move->mKindFlags;
        if ((flags & cf::CfObject::KIND_PC) != 0 || (flags & cf::CfObject::KIND_ENE) != 0) {
            return static_cast<cf::CfObjectActor*>(move);
        }
    }
    return nullptr;
}
