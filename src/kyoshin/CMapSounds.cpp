#include "kyoshin/cf/CfCamBase.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/CMapSounds.hpp"
#include "kyoshin/cf/CfGeometry.hpp"
#include "kyoshin/cf/CfMapObjList.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfTime.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include <types.h>
#include <math.h>
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CTaskREvent.hpp"
#include <algorithm>
#include <functional>
#include "kyoshin/cf/CfCamEventManager.hpp"
#include "kyoshin/cf/CfRes.hpp"

CMapSounds* CMapSounds::spInstance;

CMapSound::CMapSound()
    : mWeight(1.0f), mPan(0.0f), mEventScale(1.0f), mSoundHandle(0xFFFF), mSeId(0), mRow(0), mFadeWait(0) {}

void CMapSound::clearHandle() {
    mSoundHandle = 0xFFFF;
}

// Volume and pan of a sound at a place. The volume is 1 within innerRadius and falls to 0 at outerRadius; the pan
// is how far the sound lies to the side.
void computeSoundAim(f32* outPan, f32* outWeight, CScnItemCamera* camera,
                   ml::CVec3* aimPoint, ml::CVec3* targetPos,
                   f32 innerRadius, f32 outerRadius) {
    // The listener is halfway between the camera and the aim point; during an event it is where the event puts it, or
    // at the camera.
    bool hasEventListener = false;
    bool eventScene = gmGameFlags & GAME_FLAG_EVENT_STARTED;
    ml::CVec3 listener;
    if (eventScene || CfCamEventManager::isResetPending()) {
        CMapSounds* sounds = CMapSounds::spInstance;
        if (sounds != nullptr && sounds->mHasListener != 0) {
            hasEventListener = true;
            listener = sounds->mPos;
        } else {
            listener = camera->mTransform.mPrevPos;
        }
    } else {
        listener = (camera->mTransform.mPrevPos + *aimPoint) * 0.5f;
    }

    f32 dist = PSVECMag(*targetPos - listener);

    *outWeight = 0.0f;
    if (dist < outerRadius) {
        if (dist < innerRadius) {
            *outWeight = 1.0f;
        } else {
            *outWeight = 1.0f - (dist - innerRadius) / (outerRadius - innerRadius);
        }
    }

    if (hasEventListener) {
        ml::CVec3 heading = CMapSounds::spInstance->mTarget - CMapSounds::spInstance->mPos;
        f32 headingAngle = ml::math::atan2Rad(heading.x, heading.z);
        ml::CVec3 toTarget = *targetPos - CMapSounds::spInstance->mTarget;
        f32 delta = ml::math::atan2Rad(toTarget.x, toTarget.z) - headingAngle;
        while (ml::pi <= delta) delta -= ml::tau;
        while (delta < -ml::pi) delta += ml::tau;
        *outPan = -ml::math::sin(delta);
    } else {
        ml::CVec3 dir;
        camera->mTransform.mLocalMatInv.mul(dir, *targetPos);
        dir.normalizeSub();
        *outPan = dir.x;
    }
}

#include <nw4r/snd/snd_BasicSound.h>
class CScn;

void CMapSound::tick(ml::CVec3* playerPos, int fullVolume) {
    cf::CfCam* cam = cf::CfGameManager::getCamera();
    if (cam == nullptr) {
        return;
    }
    ml::CVec3 listener = cam->mCamera->mTransform.mPrevPos;

    if (mCaster != 0) {
        cf::CfObject* obj = cf::CfMapObjList::getEntry(mCaster);
        if (obj == nullptr) {
            return;
        }
        mPos = *obj->getModelPos();
    }

    // During an event the listener is where the event puts it.
    bool eventScene = gmGameFlags & GAME_FLAG_EVENT_STARTED;
    if (eventScene || CfCamEventManager::isResetPending()) {
        CMapSounds* sounds = CMapSounds::spInstance;
        if (sounds != nullptr && sounds->mHasListener != 0) {
            listener = sounds->mPos;
        }
    }

    mHeardPos = mPos;

    if (mFixed != FIXED_NOWHERE) {
        if (mFixed == FIXED_LINE) {
            // Nearest point of the row's PosX/Y/Z_L1..10 polyline, which starts
            // at mPos and ends at the first all-zero point.
            f32 best = 1e+07f;
            BdatHeader* tbl = cf::CfBdat::spCurMapSeListFileData;
            ml::CVec3 prev;
            prev = mPos;
            ml::FixStr<32> col;
            for (int i = 1; i <= 10; i++) {
                col.format("PosX_L%d", i);
                ml::CVec3 cur;
                cur.x = (f32)(s32)getBdatStringColumnValue(tbl, col.c_str(), mRow).w * 0.01f;
                col.format("PosY_L%d", i);
                cur.y = (f32)(s32)getBdatStringColumnValue(tbl, col.c_str(), mRow).w * 0.01f;
                col.format("PosZ_L%d", i);
                cur.z = (f32)(s32)getBdatStringColumnValue(tbl, col.c_str(), mRow).w * 0.01f;
                if (cur.isZero()) {
                    break;
                }
                f32 t;
                ml::CVec3 closest;
                f32 dist = closestPointOnSegment(prev, cur, listener, &t, &closest);
                if (dist < best) {
                    best = dist;
                    mHeardPos = closest;
                }
                prev = cur;
            }
        }

        // Out of the radius: stop the sound.
        ml::CVec3 diff = mHeardPos - listener;
        f32 dist = ml::math::sqrt(diff.x * diff.x + diff.z * diff.z);
        if (dist >= mRadius || ml::math::abs(diff.y) >= mRadius) {
            stop(0);
            return;
        }
    }

    // Start the sound if nothing is playing. One without a place fades in, the others start silent and are set below.
    if (mSoundHandle == 0xFFFF) {
        mPan = 0.0f;
        mWeight = mVolume;
        u32 fadeFrames = 0x78;
        if (mFixed != FIXED_NOWHERE) {
            mWeight = 0.0f;
            fadeFrames = 0;
        }
        u16 h = (u16)cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_MAP, mSeId, fadeFrames, 0,
                                                    mWeight);
        mSoundHandle = h;
        cf::CfSoundSlot* slot = cf::CfSoundMan::getSlotById(h);
        if (slot != nullptr && slot->mHandle.IsAttachedSound()) {
            slot->mHandle.detail_GetAttachedSound()->SetPlayerPriority(0x50);
        }
    }

    if (mSoundHandle == 0xFFFF) {
        return;
    }

    if (mFixed == FIXED_NOWHERE) {
        // A sound without a place: only its volume changes.
        f32 vol = mVolume;
        CScn* scene = cf::CfRes::getScene();
        if (scene != nullptr) {
            const ml::CCol4* fade = scene->getFadeColor();
            vol *= 1.0f - fade->a;
        }
        if ((gmGameFlags & GAME_FLAG_EVENT_STARTED) != 0) {
            if (mFadeWait != 0) {
                mFadeWait--;
                return;
            }
            vol *= mEventScale;
        } else {
            mEventScale = 1.0f;
            mFadeWait = 0;
        }
        if (mInOut != 0) {
            if (fullVolume == 0) {
                vol *= 0.5f;
            }
            cf::CfSoundMan::setSlotVolume(cf::CfSoundMan::RECORD_MAP, mSoundHandle, 0x1e, vol);
            return;
        }
        if ((mSeType & 1) != 0 && fullVolume == 0) {
            vol *= 0.5f;
        }
        cf::CfSoundMan::setSlotVolume(cf::CfSoundMan::RECORD_MAP, mSoundHandle, 0x1e, vol);
        return;
    }

    computeSoundAim(&mPan, &mWeight, gmScene->findCamera(-1),
                  &gmLeaderPos, &mHeardPos,
                  0.5f, 0.5f + mRadius);
    f32 vol = mWeight * mVolume;
    CScn* scene = cf::CfRes::getScene();
    if (scene != nullptr) {
        const ml::CCol4* fade = scene->getFadeColor();
        vol *= 1.0f - fade->a;
    }
    if ((gmGameFlags & GAME_FLAG_EVENT_STARTED) != 0) {
        if (mFadeWait != 0) {
            mFadeWait--;
        }
        vol *= mEventScale;
    } else {
        mEventScale = 1.0f;
        mFadeWait = 0;
    }
    if (mFadeWait == 0) {
        cf::CfSoundMan::setSlotVolume(cf::CfSoundMan::RECORD_MAP, mSoundHandle, 0, vol);
    }
    cf::CfSoundMan::setSlotPan(cf::CfSoundMan::RECORD_MAP, mSoundHandle, mPan);
}

// Starts at the first row again, without a listener of an event, and forgets every sound handle.
inline void CMapSounds::clear() {
    mCursor = 1;
    mHasListener = 0;
    std::for_each(mEntries.begin(), mEntries.end(), std::mem_fun_ref(&CMapSound::clearHandle));
}

CMapSounds::CMapSounds()
    : mPos(0.0f, 1.0f, 0.0f), mTarget(0.0f, 0.0f, 0.0f), mHasListener(0), mMuted(0),
      mDisabled(0), mKeepWeather(0), mCursor(1) {
    clear();
    spInstance = this;
}

CMapSounds::~CMapSounds() {
    spInstance = nullptr;
}

void CMapSounds::reset() {
    clear();
}

// Reads the sounds from the table of the map. Positions and volumes are in hundredths.
void CMapSounds::fill() {
    BdatHeader* tbl = cf::CfBdat::spCurMapSeListFileData;
    s32 first = CBdat::getRowBase(tbl);
    s32 end = first + CBdat::getMaxRow(tbl);
    for (s32 i = first; i < end; i++) {
        ml::CVec3 pos;
        pos.x = (f32)(s32)getBdatStringColumnValue(tbl, "posX", i).w * 0.01f;
        pos.y = (f32)(s32)getBdatStringColumnValue(tbl, "posY", i).w * 0.01f;
        pos.z = (f32)(s32)getBdatStringColumnValue(tbl, "posZ", i).w * 0.01f;
        CMapSound& e = mEntries[i];
        e.mPos = pos;
        BdatValue radius = getBdatStringColumnValue(tbl, "Radius", i);
        mEntries[i].mRadius = (f32)radius.h;
        mEntries[i].mRow = i;
        BdatValue seId = getBdatStringColumnValue(tbl, "se_id", i);
        mEntries[i].mSeId = seId.h;
        BdatValue fixed = getBdatStringColumnValue(tbl, "fixed", i);
        mEntries[i].mFixed = fixed.b;
        BdatValue loop = getBdatStringColumnValue(tbl, "loop", i);
        mEntries[i].mLoop = loop.b;
        BdatValue volume = getBdatStringColumnValue(tbl, "volume", i);
        mEntries[i].mVolume = (f32)volume.b * 0.01f;
        BdatValue inOut = getBdatStringColumnValue(tbl, "in_out", i);
        mEntries[i].mInOut = inOut.b;
        BdatValue caster = getBdatStringColumnValue(tbl, "caster", i);
        mEntries[i].mCaster = caster.b;
        BdatValue seType = getBdatStringColumnValue(tbl, "se_TYPE", i);
        mEntries[i].mSeType = seType.b;
        mEntries[i].mSoundHandle = 0xFFFF;
    }
}

// Decides for each sound whether it plays (weather, time of day, inside or outside, quests, story) and starts,
// updates or stops it. Small tables are visited a third per frame.
void CMapSounds::tick() {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == nullptr) {
        return;
    }
    if (!cf::CfSoundMan::isRecordActive(cf::CfSoundMan::RECORD_MAP)) {
        return;
    }
    BdatHeader* tbl = cf::CfBdat::spCurMapSeListFileData;
    if (tbl == nullptr) {
        return;
    }

    int timeOfDay = cf::CfGameManager::getTimeOfDay();
    u16 hour = cf::CfGameManager::getClockHour();
    cf::CfGameManager::getClockMinute(); // the result is not used

    s32 first = CBdat::getRowBase(tbl);
    s32 endRow = first + CBdat::getMaxRow(tbl);
    u16 weather = getWeather();
    u16 story = cf::CfGameManager::getStoryProgress();

    // Unless the table has sound 0x65 or 0x66, the sounds 1 to 3 play in any weather.
    bool hasRainSe = hasSound(0x65) || hasSound(0x66);

    u32 visited = 0;
    bool muted = false;
    if (gmTestGameFlags(GAME_FLAG_EVENT)) {
        muted = true;
        if (gmTestGameFlags(GAME_FLAG_EVENT_STARTED)) {
            muted = false;
        }
    }
    if (cf::CfGameManager::isFadeOutDone()) {
        muted = true;
    }
    if (muted != mMuted) {
        mMuted = muted;
    }

    const BdatColEntry* colWeather = CBdat::findColumnEntry(tbl, "weather");
    const BdatColEntry* colInOut = CBdat::findColumnEntry(tbl, "in_out");
    const BdatColEntry* colTime1 = CBdat::findColumnEntry(tbl, "playtime1");
    const BdatColEntry* colTime2 = CBdat::findColumnEntry(tbl, "playtime2");
    const BdatColEntry* colTime3 = CBdat::findColumnEntry(tbl, "playtime3");
    const BdatColEntry* colQuestId = CBdat::findColumnEntry(tbl, "pos_questID");
    const BdatColEntry* colQuestStart = CBdat::findColumnEntry(tbl, "pos_qst_sflg");
    const BdatColEntry* colQuestEnd = CBdat::findColumnEntry(tbl, "pos_qst_eflg");
    const BdatColEntry* colStart1 = CBdat::findColumnEntry(tbl, "pos_sflg1");
    const BdatColEntry* colEnd1 = CBdat::findColumnEntry(tbl, "pos_eflg1");
    const BdatColEntry* colStart2 = CBdat::findColumnEntry(tbl, "pos_sflg2");
    const BdatColEntry* colEnd2 = CBdat::findColumnEntry(tbl, "pos_eflg2");

    u32 limit;
    if (endRow > 15) {
        limit = endRow;
    } else {
        limit = endRow / 3;
    }

    for (s32 row = first; row < endRow; row++) {
        if (mCursor >= endRow) {
            mCursor = 1;
        }
        int idx = mCursor;
        int seId = mEntries[idx].mSeId;

        BdatValue weatherCell;
        weatherCell.w = CBdat::readCell(tbl, "weather", colWeather, idx);
        u32 rowWeather = weatherCell.b;
        bool weatherOk = false;
        if (rowWeather == 0 || rowWeather == weather) {
            weatherOk = true;
        }
        if (1 <= seId && seId <= 3 && !hasRainSe) {
            weatherOk = true;
        }

        bool inside = cf::CfGameManager::isLeaderInside();
        BdatValue inOutCell;
        inOutCell.w = CBdat::readCell(tbl, "in_out", colInOut, idx);
        u32 inOut = inOutCell.b;
        bool placeOk = true;
        int fullVolume = 1;
        if (inOut != 0) {
            if (inOut == 1 && !inside) {
                placeOk = false;
            } else if (inOut == 2 && inside) {
                placeOk = false;
            }
            if ((seId == 0x65 || seId == 0x66) && inside) {
                fullVolume = 0;
            }
        }

        bool timeOk = false;
        if (weatherOk && placeOk) {
            BdatValue time1;
            time1.w = CBdat::readCell(tbl, "playtime1", colTime1, idx);
            u16 times[3];
            times[0] = time1.b;
            BdatValue time2;
            time2.w = CBdat::readCell(tbl, "playtime2", colTime2, idx);
            times[1] = time2.b;
            BdatValue time3;
            time3.w = CBdat::readCell(tbl, "playtime3", colTime3, idx);
            times[2] = time3.b;
            for (int i = 0; i < 3; i++) {
                // An empty first column means "always"; the others are optional.
                if (i == 0 || times[i] != 0) {
                    int match;
                    if (times[i] == 0) {
                        match = 1;
                    } else {
                        match = isInPlayTime(timeOfDay, hour, times[i]);
                    }
                    timeOk |= match;
                }
            }
        }

        bool play = false;
        if (mDisabled) {
            play = false;
        } else if (timeOk) {
            BdatValue questId;
            questId.w = CBdat::readCell(tbl, "pos_questID", colQuestId, idx);
            BdatValue questStartCell;
            questStartCell.w = CBdat::readCell(tbl, "pos_qst_sflg", colQuestStart, idx);
            u32 questStart = questStartCell.b;
            BdatValue questEndCell;
            questEndCell.w = CBdat::readCell(tbl, "pos_qst_eflg", colQuestEnd, idx);
            u32 questEnd = questEndCell.b;
            bool questOk = true;
            if (questId.h != 0) {
                u32 progress = cf::CfGameManager::getQuestProgress(questId.h);
                questOk = questStart <= progress && progress <= questEnd;
            }
            if (questOk) {
                BdatValue start1;
                start1.w = CBdat::readCell(tbl, "pos_sflg1", colStart1, idx);
                BdatValue end1;
                end1.w = CBdat::readCell(tbl, "pos_eflg1", colEnd1, idx);
                BdatValue start2;
                start2.w = CBdat::readCell(tbl, "pos_sflg2", colStart2, idx);
                BdatValue end2;
                end2.w = CBdat::readCell(tbl, "pos_eflg2", colEnd2, idx);
                if ((story >= start1.h && story <= end1.h && end1.h != 0) ||
                    (story >= start2.h && story <= end2.h && end2.h != 0)) {
                    play = true;
                }
            }
        }
        if (mMuted) {
            if (!mKeepWeather || 1 > seId || seId > 6) {
                play = false;
            }
        }

        if (play) {
            mEntries[idx].tick(player->getPosVector(), fullVolume);
        } else {
            CMapSound& state = mEntries[idx];
            state.stop(60);
        }

        mCursor++;
        if (++visited >= limit) {
            break;
        }
    }
}

// Whether it is a time of the columns playtime1 to playtime3: up to 4 a TimeOfDay, 5 to 12 are the
// eight spans of three hours from midnight on.
int CMapSounds::isInPlayTime(int timeOfDay, int hour, int playTime) {
    int result = 0;
    if (playTime == TIME_OF_DAY_MORNING && timeOfDay == TIME_OF_DAY_MORNING) result = 1;
    else if (playTime == TIME_OF_DAY_DAY && timeOfDay == TIME_OF_DAY_DAY) result = 1;
    else if (playTime == TIME_OF_DAY_EVENING && timeOfDay == TIME_OF_DAY_EVENING) result = 1;
    else if (playTime == TIME_OF_DAY_NIGHT && timeOfDay == TIME_OF_DAY_NIGHT) result = 1;
    else if (playTime == 5 && (unsigned int)hour <= 2) result = 1;
    else if (playTime == 6 && (unsigned int)(hour - 3) <= 2) result = 1;
    else if (playTime == 7 && (unsigned int)(hour - 6) <= 2) result = 1;
    else if (playTime == 8 && (unsigned int)(hour - 9) <= 2) result = 1;
    else if (playTime == 9 && (unsigned int)(hour - 12) <= 2) result = 1;
    else if (playTime == 10 && (unsigned int)(hour - 15) <= 2) result = 1;
    else if (playTime == 11 && (unsigned int)(hour - 18) <= 2) result = 1;
    else if (playTime == 12 && (unsigned int)(hour - 21) <= 2) result = 1;
    return result;
}

// Whether the table of the map has this sound (se_id).
bool CMapSounds::hasSound(u32 seId) {
    if (!cf::CfGameManager::isMapReady()) {
        return false;
    }
    BdatHeader* table = cf::CfBdat::spCurMapSeListFileData;
    if (spInstance == nullptr || table == nullptr) {
        return false;
    }
    s32 row = CBdat::getRowBase(table);
    s32 endRow = row + CBdat::getMaxRow(table);
    CMapSound* entries = spInstance->mEntries.begin();
    for (; row < endRow; row++) {
        if (entries[row].mSeId == seId) {
            return true;
        }
    }
    return false;
}

// Changes the volume of the sound in this row of the table, or of all for 0. forEvent keeps it until the event is over.
void CMapSounds::setVolume(u32 row, u32 fadeFrames, int forEvent, float scale) {
    if (!cf::CfGameManager::isMapReady()) {
        return;
    }
    BdatHeader* table = cf::CfBdat::spCurMapSeListFileData;
    if (spInstance == nullptr || table == nullptr) {
        return;
    }
    s32 first = CBdat::getRowBase(table);
    s32 endRow = first + CBdat::getMaxRow(table);
    for (s32 i = first; i < endRow; i++) {
        if (row != 0 &&
            (s32)spInstance->mEntries[i].mRow != (s32)row) {
            continue;
        }
        CMapSound& state = spInstance->mEntries[i];
        if (state.isPlaying()) {
            cf::CfSoundMan::setSlotVolume(cf::CfSoundMan::RECORD_MAP, state.mSoundHandle, fadeFrames, scale * state.mVolume);
        }
        if (forEvent != 0) {
            spInstance->mEntries[i].mEventScale = scale;
            spInstance->mEntries[i].mFadeWait = fadeFrames;
        }
    }
}

void CMapSounds::setEventVolume(u32 row, u32 fadeFrames, float scale) {
    setVolume(row, fadeFrames, 1, scale);
}

void CMapSounds::setDisabled(u8 disabled) {
    if (spInstance == nullptr) return;
    spInstance->mDisabled = disabled;
    if (disabled == 0) return;
    setVolume(0, 0, 0, 0.0f);
}

void CMapSounds::setKeepWeather(u8 keep) {
    if (spInstance) spInstance->mKeepWeather = keep;
}

// An event puts the listener somewhere else.
void CMapSounds::setListener(const ml::CVec3& pos, const ml::CVec3& target) {
    if (spInstance == nullptr) return;
    spInstance->mPos = pos;
    spInstance->mTarget = target;
    spInstance->mHasListener = 1;
}

void CMapSounds::clearListener() {
    if (spInstance) spInstance->mHasListener = 0;
}
