// Camera shakes (CfCamEventManager::mShakeList): six swinging channels per entry
// that move and turn the camera.
#include "kyoshin/CamShake.hpp"
#include <types.h>
#include <monolib/math/MTRand.hpp>
#include <nw4r/math.h>
#include "monolib/math/FloatUtils.hpp"
#include "monolib/math/Utility.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfRes.hpp"

// Id of the last shake; 0 is skipped because it means "all" to the callers. name-guess
u32 sCamShakeId;

// Starts the channel; times are in seconds. A shake without a duration or a
// width leaves it finished.
inline void CamShakeChannel::init(float length, float width, float holdIn, float time,
                                  float leadIn, float tail, float scale) {
    reset();
    if (time == 0.0f || width == 0.0f) return;

    swingWidth = width;
    swingLength = length;
    holdInTime = 30.0f * holdIn;
    leadInFadeLength = 30.0f * leadIn;
    tailFadeLength = 30.0f * tail;
    endScale = scale;
    duration = 30.0f * (holdIn + time);
    phaseBase = 0.5f * ml::MTRand::getInstance()->randFloat1();

    float random = swingLength * ml::MTRand::getInstance()->randFloat1();
    swingEnd = 0.25f * random + swingLength;
    swingTime = swingEnd;
}

// Starts the six channels. Only the copy inlined into CamShakeList::alloc is left; the constants of the other one are
// still before those of CamShakeChannel::update.
void CamShake::start(const CamShakeParams* params) {
    channels[0].init(params->swingLength, params->posWidth.x, params->holdInTime, params->durationAfterHoldIn,
               params->leadInFadeTime, params->tailFadeTime, params->endScalePrimary);
    channels[1].init(params->swingLength, params->posWidth.y, params->holdInTime, params->durationAfterHoldIn,
               params->leadInFadeTime, params->tailFadeTime, params->endScalePrimary);
    channels[2].init(params->swingLength, params->posWidth.z, params->holdInTime, params->durationAfterHoldIn,
               params->leadInFadeTime, params->tailFadeTime, params->endScalePrimary);

    ml::CVec3 rotWidth;
    rotWidth.x = ml::math::degToRad(params->rotWidth.x);
    rotWidth.y = ml::math::degToRad(params->rotWidth.y);
    rotWidth.z = ml::math::degToRad(params->rotWidth.z);
    channels[3].init(params->swingLength, rotWidth.x, params->holdInTime, params->durationAfterHoldIn,
               params->leadInFadeTime, params->tailFadeTime, params->endScaleSecondary);
    channels[4].init(params->swingLength, rotWidth.y, params->holdInTime, params->durationAfterHoldIn,
               params->leadInFadeTime, params->tailFadeTime, params->endScaleSecondary);
    channels[5].init(params->swingLength, rotWidth.z, params->holdInTime, params->durationAfterHoldIn,
               params->leadInFadeTime, params->tailFadeTime, params->endScaleSecondary);
}

// Advances the channel by `delta` frames and computes offset. Returns false
// once it has finished.
bool CamShakeChannel::update(float delta) {
    if (duration <= ml::epsilon) return false;
    if (delta <= ml::epsilon) return true;

    float time = playbackTime + delta;
    if (!clampEnable || time < duration - tailFadeLength) {
        playbackTime = time;
    }
    if (playbackTime >= duration) {
        reset();
        return false;
    }
    if (playbackTime < holdInTime) return true;

    // Every swing gets a new random length and width, on the other side.
    swingTime += delta;
    if (swingTime >= swingEnd) {
        swingStart = swingGoal;
        swingEnd = swingLength * ml::MTRand::getInstance()->randFloat1();
        swingTime = 0.0f;
        swingEnd = 0.25f * swingEnd + swingLength;
        float side = 1.0f;
        if (swingGoal > 0.0f) {
            side = -1.0f;
        }
        float width = swingWidth * (2.0f * ml::MTRand::getInstance()->randFloat1() - 1.0f);
        swingGoal = endScale * width + swingWidth;
        swingGoal *= side;
    }

    float phase = swingEnd > ml::epsilon ? swingTime / swingEnd : 1.0f;
    phase += phaseBase;
    offset =
        (swingGoal - swingStart) * nw4r::math::SinRad(phase * ml::halfpi) + swingStart;

    if (playbackTime >= duration) {
        offset = 0.0f;
    } else if (leadInFadeLength > ml::epsilon && playbackTime < holdInTime + leadInFadeLength) {
        offset *=
            1.0f - ((holdInTime + leadInFadeLength) - playbackTime) / leadInFadeLength;
    } else if (tailFadeLength > ml::epsilon && playbackTime > duration - tailFadeLength) {
        offset *= 1.0f - (tailFadeLength - (duration - playbackTime)) / tailFadeLength;
    }
    return true;
}

// Constructed eight at a time by the CfCamEventManager ctor.
CamShake::CamShake() : isActive(0), id(0) {}

// Advances the channels and collects their offsets: 0-2 move the camera, 3-5
// turn it. Clears the entry once every channel has finished.
void CamShake::update() {
    float delta = cf::CfRes::getScene()->getFrameDelta();

    getShift() = ml::CVec3::zero;
    getTurn() = ml::CVec3::zero;

    bool moving = false;
    for (int i = 0; i <= 2; i++) {
        CamShakeChannel* channel = &channels[i];
        if (!channel->isFinished()) {
            channel->update(delta);
            offsets[i] = channel->offset;
            moving = true;
        }
    }

    bool turning = false;
    for (int i = 3; i <= 5; i++) {
        CamShakeChannel* channel = &channels[i];
        if (!channel->isFinished()) {
            channel->update(delta);
            offsets[i] = channel->offset;
            turning = true;
        }
    }

    if (!moving && !turning) {
        getShift() = ml::CVec3::zero;
        getTurn() = ml::CVec3::zero;
        clear();
    }
}

void CamShakeList::clear() {
    for (int i = 0; i < 8; i++) {
        getEntry(i).clear();
    }
}

// Advances every active entry.
void CamShakeList::update() {
    for (u32 i = 0; i < 8; i++) {
        if (getEntry(i).isActive != 0) {
            getEntry(i).update();
        }
    }
}

// Adds up the active entries and shakes the camera with the sum.
void CamShakeList::apply(CScnItemCamera* camera) {
    if (cf::CfGameManager::isSceneStopped()) {
        return;
    }

    ml::CVec3 shift;
    shift.setZero();
    ml::CVec3 aim;
    aim.setZero();
    bool active = false;
    for (int i = 0; i < 8; i++) {
        if (getEntry(i).isActive != 0) {
            shift += getEntry(i).getShift();
            aim += getEntry(i).getTurn();
            active = true;
        }
    }

    if (active) {
        camera->shiftBy(&shift);
        camera->turnAim(&aim);
    }
}

// Starts a shake in the first free entry. Returns its id, 0 when all entries
// are in use.
s32 CamShakeList::alloc(const CamShakeParams* params, bool clampEnable) {
    for (int i = 0; i < 8; i++) {
        CamShake* entry = &getEntry(i);
        if (entry->isActive != 0) continue;

        entry->start(params);

        entry->isActive = 1;
        entry->setClamp(clampEnable);

        if (++sCamShakeId == 0) {
            ++sCamShakeId;
        }
        entry->id = sCamShakeId;
        return entry->id;
    }
    return 0;
}

// Lets the shakes with this id (0 means all) run out: their channels stop
// holding before the tail fade.
void CamShakeList::clearClampFlags(u32 id) {
    for (int i = 0; i < 8; i++) {
        CamShake& entry = getEntry(i);
        if (entry.isActive != 0 && (id == entry.id || id == 0)) {
            entry.setClamp(false);
        }
    }
}

// Ends the shakes with this id (0 means all) at once.
void CamShakeList::reset(u32 id) {
    for (int i = 0; i < 8; i++) {
        CamShake& entry = getEntry(i);
        if (entry.isActive != 0 && (id == entry.id || id == 0)) {
            entry.setClamp(false);
            entry.getShift() = ml::CVec3::zero;
            entry.getTurn() = ml::CVec3::zero;
            entry.clear();
        }
    }
}
