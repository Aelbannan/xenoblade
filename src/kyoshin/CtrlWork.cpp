#include "kyoshin/cf/CfCamBase.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/CtrlWork.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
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

// Global runtime-flag word

CtrlWork* CtrlWork::spInstance;

// name-guess: CtrlState::clearHandle.
CtrlState::CtrlState()
    : mWeight(1.0f), mPan(0.0f), mEventScale(1.0f), mSoundHandle(0xFFFF), mSeId(0), mRow(0), mFadeWait(0) {}

void CtrlState::clearHandle() {
    mSoundHandle = 0xFFFF;
}

// Volume and pan of a sound at a place. The volume is 1 within innerRadius and falls to 0 at outerRadius; the pan
// is how far the sound lies to the side.
void computeSoundAim(f32* outPan, f32* outWeight, CScnItemCamera* camera,
                   ml::CVec3* aimPoint, ml::CVec3* targetPos,
                   f32 innerRadius, f32 outerRadius) {
    // Listener: halfway between the camera and the aim point; during an event the
    // override pair's position, or the camera itself.
    bool useOverride = false;
    bool eventScene = gmGameFlags & GAME_FLAG_EVENT_STARTED;
    ml::CVec3 aim;
    if (eventScene || CfCamEventManager::isResetPending()) {
        CtrlWork* work = CtrlWork::spInstance;
        if (work != nullptr && work->mPairValid != 0) {
            useOverride = true;
            aim = work->mPos;
        } else {
            aim = camera->mTransform.mPrevPos;
        }
    } else {
        aim = (camera->mTransform.mPrevPos + *aimPoint) * 0.5f;
    }

    f32 dist = PSVECMag(*targetPos - aim);

    *outWeight = 0.0f;
    if (dist < outerRadius) {
        if (dist < innerRadius) {
            *outWeight = 1.0f;
        } else {
            *outWeight = 1.0f - (dist - innerRadius) / (outerRadius - innerRadius);
        }
    }

    if (useOverride) {
        ml::CVec3 heading = CtrlWork::spInstance->mTarget - CtrlWork::spInstance->mPos;
        f32 headingAngle = ml::math::atan2Rad(heading.x, heading.z);
        ml::CVec3 toTarget = *targetPos - CtrlWork::spInstance->mTarget;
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

// Updates the place, the volume and the pan of a sound.

#include <nw4r/snd/snd_BasicSound.h>
class CScn;

void CtrlState::tick(ml::CVec3* listenerPos, int fullVolume) {
    cf::CfCam* cam = cf::CfGameManager::getCamera();
    if (cam == nullptr) {
        return;
    }
    ml::CVec3 aim = cam->mCamera->mTransform.mPrevPos;

    if (mCaster != 0) {
        cf::CfObject* obj = cf::CfMapObjList::getEntry(mCaster);
        if (obj == nullptr) {
            return;
        }
        mPos = *obj->getModelPos();
    }

    // Presentation bit 13 or the camera gate enables the shared-singleton
    // aim override.
    bool eventScene = gmGameFlags & GAME_FLAG_EVENT_STARTED;
    if (eventScene || CfCamEventManager::isResetPending()) {
        CtrlWork* tgt = CtrlWork::spInstance;
        if (tgt != nullptr && tgt->mPairValid != 0) {
            aim = tgt->mPos;
        }
    }

    mPrevPos = mPos;

    if (mFixed != 0) {
        if (mFixed == 2) {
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
                f32 dist = closestPointOnSegment(prev, cur, aim, &t, &closest);
                if (dist < best) {
                    best = dist;
                    mPrevPos = closest;
                }
                prev = cur;
            }
        }

        // Out of the radius: stop the sound.
        ml::CVec3 diff = mPrevPos - aim;
        f32 dist = ml::math::sqrt(diff.x * diff.x + diff.z * diff.z);
        if (dist >= mRadius || ml::math::abs(diff.y) >= mRadius) {
            stop(0);
            return;
        }
    }

    // Start the sound if nothing is playing (priority depends on the mode).
    if (mSoundHandle == 0xFFFF) {
        mPan = 0.0f;
        mWeight = mVolume;
        u32 prio = 0x78;
        if (mFixed != 0) {
            mWeight = 0.0f;
            prio = 0;
        }
        u16 h = (u16)cf::CfSoundMan::playActorSound(1, mSeId, prio, 0,
                                                    mWeight);
        mSoundHandle = h;
        cf::CfSoundSlot* slot = cf::CfSoundMan::touchSlotById(h);
        if (slot != nullptr && slot->mHandle.IsAttachedSound()) {
            slot->mHandle.detail_GetAttachedSound()->SetPlayerPriority(0x50);
        }
    }

    if (mSoundHandle == 0xFFFF) {
        return;
    }

    if (mFixed == 0) {
        // Looping path: plain distance-attenuated volume updates.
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
            cf::CfSoundMan::setSlotVolume(1, mSoundHandle, 0x1e, vol);
            return;
        }
        if ((mSeType & 1) != 0 && fullVolume == 0) {
            vol *= 0.5f;
        }
        cf::CfSoundMan::setSlotVolume(1, mSoundHandle, 0x1e, vol);
        return;
    }

    computeSoundAim(&mPan, &mWeight, gmScene->findCamera(-1),
                  &gmLeaderPos, &mPrevPos,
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
        cf::CfSoundMan::setSlotVolume(1, mSoundHandle, 0, vol);
    }
    cf::CfSoundMan::setSlotPan(1, mSoundHandle, mPan);
}

// Rewind the cursor, drop the listener override and clear every sound handle.
inline void CtrlWork::clear() {
    mCursor = 1;
    mPairValid = 0;
    std::for_each(mEntries.begin(), mEntries.end(), std::mem_fun_ref(&CtrlState::clearHandle));
}

CtrlWork::CtrlWork()
    : mPos(0.0f, 1.0f, 0.0f), mTarget(0.0f, 0.0f, 0.0f), mPairValid(0), mGate(0),
      mDisabled(0), mRestrict(0), mCursor(1) {
    clear();
    spInstance = this;
}

CtrlWork::~CtrlWork() {
    spInstance = nullptr;
}

void CtrlWork::reset() {
    clear();
}

// Reads the sounds from the table of the map. Positions and volumes are in hundredths.

void CtrlWork::fill() {
    BdatHeader* tbl = cf::CfBdat::spCurMapSeListFileData;
    s32 first = CBdat::getRowBase(tbl);
    s32 end = first + CBdat::getMaxRow(tbl);
    for (s32 i = first; i < end; i++) {
        ml::CVec3 pos;
        pos.x = (f32)(s32)getBdatStringColumnValue(tbl, "posX", i).w * 0.01f;
        pos.y = (f32)(s32)getBdatStringColumnValue(tbl, "posY", i).w * 0.01f;
        pos.z = (f32)(s32)getBdatStringColumnValue(tbl, "posZ", i).w * 0.01f;
        CtrlState& e = mEntries[i];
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
void CtrlWork::tick() {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == nullptr) {
        return;
    }
    if (!cf::CfSoundMan::isRecordActive(1)) {
        return;
    }
    BdatHeader* tbl = cf::CfBdat::spCurMapSeListFileData;
    if (tbl == nullptr) {
        return;
    }

    int phase = cf::CfGameManager::getTimeOfDay();
    u16 area = cf::CfGameManager::getClockHour();
    cf::CfGameManager::getClockMinute(); // the result is not used

    s32 first = CBdat::getRowBase(tbl);
    s32 endRow = first + CBdat::getMaxRow(tbl);
    u16 weather = getWeather();
    u16 story = cf::CfGameManager::getStoryProgress();

    // The rain sounds 1-3 are kept on while the table has sound 0x65 or 0x66.
    bool hasRainSe = checkEffectTableReady(0x65) || checkEffectTableReady(0x66);

    u32 visited = 0;
    bool gate = false;
    if (gmTestGameFlags(GAME_FLAG_EVENT)) {
        gate = true;
        if (gmTestGameFlags(GAME_FLAG_EVENT_STARTED)) {
            gate = false;
        }
    }
    if (cf::CfGameManager::isFadeOutDone()) {
        gate = true;
    }
    if (gate != mGate) {
        mGate = gate;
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
                        match = testModePhase(phase, area, times[i]);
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
        if (mGate) {
            if (!mRestrict || 1 > seId || seId > 6) {
                play = false;
            }
        }

        if (play) {
            mEntries[idx].tick(player->getPosVector(), fullVolume);
        } else {
            CtrlState& state = mEntries[idx];
            state.stop(60);
        }

        mCursor++;
        if (++visited >= limit) {
            break;
        }
    }
}

int CtrlWork::testModePhase(int phase, int area, int mode) {
    int result = 0;
    if (mode == 1 && phase == 1) result = 1;
    else if (mode == 2 && phase == 2) result = 1;
    else if (mode == 3 && phase == 3) result = 1;
    else if (mode == 4 && phase == 4) result = 1;
    else if (mode == 5 && (unsigned int)area <= 2) result = 1;
    else if (mode == 6 && (unsigned int)(area - 3) <= 2) result = 1;
    else if (mode == 7 && (unsigned int)(area - 6) <= 2) result = 1;
    else if (mode == 8 && (unsigned int)(area - 9) <= 2) result = 1;
    else if (mode == 9 && (unsigned int)(area - 0xc) <= 2) result = 1;
    else if (mode == 0xa && (unsigned int)(area - 0xf) <= 2) result = 1;
    else if (mode == 0xb && (unsigned int)(area - 0x12) <= 2) result = 1;
    else if (mode == 0xc && (unsigned int)(area - 0x15) <= 2) result = 1;
    return result;
}

// Whether one of the sounds has this id.
bool CtrlWork::checkEffectTableReady(u32 id) {
    if (cf::CfGameManager::isMapReady() == 0) {
        return false;
    }
    BdatHeader* table = cf::CfBdat::spCurMapSeListFileData;
    if (spInstance == nullptr || table == nullptr) {
        return false;
    }
    s32 row = CBdat::getRowBase(table);
    s32 endRow = row + CBdat::getMaxRow(table);
    CtrlState* entries = spInstance->mEntries.begin();
    for (; row < endRow; row++) {
        if (entries[row].mSeId == id) {
            return true;
        }
    }
    return false;
}

// Changes the volume of the sounds with this id, or of all for 0.
void CtrlWork::applyVolume(u32 id, u32 fadeFrames, int store, float scale) {
    if (cf::CfGameManager::isMapReady() == 0) {
        return;
    }
    BdatHeader* table = cf::CfBdat::spCurMapSeListFileData;
    if (spInstance == nullptr || table == nullptr) {
        return;
    }
    s32 first = CBdat::getRowBase(table);
    s32 endRow = first + CBdat::getMaxRow(table);
    for (s32 row = first; row < endRow; row++) {
        if (id != 0 &&
            (s32)spInstance->mEntries[row].mRow != (s32)id) {
            continue;
        }
        CtrlState& state = spInstance->mEntries[row];
        if (state.isPlaying()) {
            cf::CfSoundMan::setSlotVolume(1, state.mSoundHandle, fadeFrames, scale * state.mVolume);
        }
        if (store != 0) {
            spInstance->mEntries[row].mEventScale = scale;
            spInstance->mEntries[row].mFadeWait = fadeFrames;
        }
    }
}

void CtrlWork::applyVolumeStore(u32 id, u32 fadeFrames, float scale) {
    applyVolume(id, fadeFrames, 1, scale);
}

void CtrlWork::setDisabled(u8 v) {
    if (spInstance == nullptr) return;
    spInstance->mDisabled = v;
    if (v == 0) return;
    applyVolume(0, 0, 0, 0.0f);
}

void CtrlWork::setRestrict(u8 v) {
    if (spInstance) spInstance->mRestrict = v;
}

// An event puts the listener somewhere else.
void CtrlWork::setPair(const ml::CVec3& pos, const ml::CVec3& target) {
    if (spInstance == nullptr) return;
    spInstance->mPos = pos;
    spInstance->mTarget = target;
    spInstance->mPairValid = 1;
}

void CtrlWork::clearPair() {
    if (spInstance) spInstance->mPairValid = 0;
}
