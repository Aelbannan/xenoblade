// Camera shakes (CfCamEventManager::mFxList): six swinging channels per entry
// that move and turn the camera.
#include "kyoshin/code_802405F4.hpp"
#include <types.h>
#include <monolib/math/MTRand.hpp>
#include <nw4r/math.h>
#include "monolib/math/FloatUtils.hpp"
#include "monolib/math/Utility.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfRes.hpp"

// Id of the last shake; 0 is skipped because it means "all" to the callers.
// name-guess: no retail name.
u32 sMapFxAllocCounter;

// Starts the channel; times are in seconds. A shake without a duration or a
// width leaves it finished.
inline void MapFxChannel::init(float amplitude, float width, float holdIn, float time,
                               float leadIn, float tail, float scale) {
    reset();
    if (time == 0.0f || width == 0.0f) return;

    swingWidth = width;
    swingAmplitude = amplitude;
    holdInTime = 30.0f * holdIn;
    leadInFadeLength = 30.0f * leadIn;
    tailFadeLength = 30.0f * tail;
    endScale = scale;
    duration = 30.0f * (holdIn + time);
    phaseBase = 0.5f * ml::MTRand::getInstance()->randFloat1();

    float random = swingAmplitude * ml::MTRand::getInstance()->randFloat1();
    wobbleLimit = 0.25f * random + swingAmplitude;
    wobbleAccumulator = wobbleLimit;
}

// Starts the six channels from one parameter block; the turning widths are
// given in degrees. Inlined into MenuFxList::alloc; the out-of-line copy is
// dead-stripped from retail, which still has its 30.0f, 0.5f and 0.25f ahead of
// the constants of MapFxChannel::update in .sdata2.
void MenuFxObj::start(const FxParams* params) {
    fx[0].init(params->swingAmplitude, params->posWidth.x, params->holdInTime, params->durationAfterHoldIn,
               params->leadInFadeTime, params->tailFadeTime, params->endScalePrimary);
    fx[1].init(params->swingAmplitude, params->posWidth.y, params->holdInTime, params->durationAfterHoldIn,
               params->leadInFadeTime, params->tailFadeTime, params->endScalePrimary);
    fx[2].init(params->swingAmplitude, params->posWidth.z, params->holdInTime, params->durationAfterHoldIn,
               params->leadInFadeTime, params->tailFadeTime, params->endScalePrimary);

    ml::CVec3 rotWidth;
    rotWidth.x = ml::math::degToRad(params->rotWidth.x);
    rotWidth.y = ml::math::degToRad(params->rotWidth.y);
    rotWidth.z = ml::math::degToRad(params->rotWidth.z);
    fx[3].init(params->swingAmplitude, rotWidth.x, params->holdInTime, params->durationAfterHoldIn,
               params->leadInFadeTime, params->tailFadeTime, params->endScaleSecondary);
    fx[4].init(params->swingAmplitude, rotWidth.y, params->holdInTime, params->durationAfterHoldIn,
               params->leadInFadeTime, params->tailFadeTime, params->endScaleSecondary);
    fx[5].init(params->swingAmplitude, rotWidth.z, params->holdInTime, params->durationAfterHoldIn,
               params->leadInFadeTime, params->tailFadeTime, params->endScaleSecondary);
}

// Advances the channel by `delta` frames and computes verticalOffset. Returns
// false once it has finished.
bool MapFxChannel::update(float delta) {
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
    wobbleAccumulator += delta;
    if (wobbleAccumulator >= wobbleLimit) {
        previousAmplitude = currentAmplitude;
        wobbleLimit = swingAmplitude * ml::MTRand::getInstance()->randFloat1();
        wobbleAccumulator = 0.0f;
        wobbleLimit = 0.25f * wobbleLimit + swingAmplitude;
        float side = 1.0f;
        if (currentAmplitude > 0.0f) {
            side = -1.0f;
        }
        float width = swingWidth * (2.0f * ml::MTRand::getInstance()->randFloat1() - 1.0f);
        currentAmplitude = endScale * width + swingWidth;
        currentAmplitude *= side;
    }

    float phase = wobbleLimit > ml::epsilon ? wobbleAccumulator / wobbleLimit : 1.0f;
    phase += phaseBase;
    verticalOffset =
        (currentAmplitude - previousAmplitude) * nw4r::math::SinRad(phase * ml::halfpi) + previousAmplitude;

    if (playbackTime >= duration) {
        verticalOffset = 0.0f;
    } else if (leadInFadeLength > ml::epsilon && playbackTime < holdInTime + leadInFadeLength) {
        verticalOffset *=
            1.0f - ((holdInTime + leadInFadeLength) - playbackTime) / leadInFadeLength;
    } else if (tailFadeLength > ml::epsilon && playbackTime > duration - tailFadeLength) {
        verticalOffset *= 1.0f - (tailFadeLength - (duration - playbackTime)) / tailFadeLength;
    }
    return true;
}

// Constructed eight at a time by the CfCamEventManager ctor.
MenuFxObj::MenuFxObj() : flag(0), id(0) {}

// Advances the channels and collects their offsets: 0-2 move the camera, 3-5
// turn it. Clears the entry once every channel has finished.
void MenuFxObj::update() {
    float delta = cf::CfRes::getScene()->getFrameDelta();

    getShift() = ml::CVec3::zero;
    getTurn() = ml::CVec3::zero;

    bool moving = false;
    for (int i = 0; i <= 2; i++) {
        MapFxChannel* channel = &fx[i];
        if (!channel->isFinished()) {
            channel->update(delta);
            offsets[i] = channel->verticalOffset;
            moving = true;
        }
    }

    bool turning = false;
    for (int i = 3; i <= 5; i++) {
        MapFxChannel* channel = &fx[i];
        if (!channel->isFinished()) {
            channel->update(delta);
            offsets[i] = channel->verticalOffset;
            turning = true;
        }
    }

    if (!moving && !turning) {
        getShift() = ml::CVec3::zero;
        getTurn() = ml::CVec3::zero;
        clear();
    }
}

void MenuFxList::clear() {
    for (int i = 0; i < 8; i++) {
        getEntry(i).clear();
    }
}

// Advances every active entry.
void MenuFxList::update() {
    for (u32 i = 0; i < 8; i++) {
        if (getEntry(i).flag != 0) {
            getEntry(i).update();
        }
    }
}

// Adds up the active entries and shakes the camera with the sum.
void MenuFxList::apply(CScnItemCamera* camera) {
    if (cf::CfGameManager::isSceneLoading()) {
        return;
    }

    ml::CVec3 shift;
    ml::CVec3 aim;
    shift.setZero();
    aim.setZero();
    bool active = false;
    for (int i = 0; i < 8; i++) {
        if (getEntry(i).flag != 0) {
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
s32 MenuFxList::alloc(const FxParams* params, bool clampEnable) {
    for (int i = 0; i < 8; i++) {
        MenuFxObj* entry = &getEntry(i);
        if (entry->flag != 0) continue;

        entry->start(params);

        entry->flag = 1;
        entry->setClamp(clampEnable);

        if (++sMapFxAllocCounter == 0) {
            ++sMapFxAllocCounter;
        }
        entry->id = sMapFxAllocCounter;
        return entry->id;
    }
    return 0;
}

// Lets the shakes with this id (0 means all) run out: their channels stop
// holding before the tail fade.
void MenuFxList::clearClampFlags(u32 id) {
    for (int i = 0; i < 8; i++) {
        MenuFxObj& entry = getEntry(i);
        if (entry.flag != 0 && (id == entry.id || id == 0)) {
            entry.setClamp(false);
        }
    }
}

// Ends the shakes with this id (0 means all) at once.
void MenuFxList::reset(u32 id) {
    for (int i = 0; i < 8; i++) {
        MenuFxObj& entry = getEntry(i);
        if (entry.flag != 0 && (id == entry.id || id == 0)) {
            entry.setClamp(false);
            entry.getShift() = ml::CVec3::zero;
            entry.getTurn() = ml::CVec3::zero;
            entry.clear();
        }
    }
}
