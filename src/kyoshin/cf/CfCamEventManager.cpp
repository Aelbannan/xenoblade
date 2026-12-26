// Camera event manager: key tracks, battle and scripted camera events, and camera shake.
#include <nw4r/math/math_triangular.h>
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/ResToken.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "monolib/scn/CScn.hpp"
#include <nw4r/db/db_assert.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include <monolib/math/Random.hpp>
#include "monolib/util/FixStr.hpp"
#include <math.h>
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/scn/ScnColi.hpp"
#include "kyoshin/cf/CfCamUtil.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"
#include "kyoshin/cf/CfCamEvent.hpp"
#include "kyoshin/cf/CfGeometry.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
using nw4r::math::SinFIdx;
using nw4r::math::CosFIdx;
#include "monolib/math/FloatUtils.hpp"
#include "kyoshin/CamShake.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
using nw4r::math::Atan2FIdx;
using nw4r::db::Warning;
// The camera shakes of the events.
CamShakeParams cfCamEventShakes[12] = {
    {1.0f, ml::CVec3(0.01f, 0.01f, 0.0f), ml::CVec3(0.01f, 0.01f, 0.0f), 0.0f, 3.0f, 0.5f, 0.5f, 1.0f, 1.0f},
    {1.0f, ml::CVec3(0.02f, 0.02f, 0.0f), ml::CVec3(0.02f, 0.02f, 0.0f), 0.0f, 3.0f, 0.5f, 0.5f, 1.0f, 1.0f},
    {1.0f, ml::CVec3(0.03f, 0.03f, 0.0f), ml::CVec3(0.03f, 0.03f, 0.0f), 0.0f, 3.0f, 0.5f, 0.5f, 1.0f, 1.0f},
    {1.0f, ml::CVec3(0.05f, 0.05f, 0.03f), ml::CVec3(0.05f, 0.05f, 0.03f), 0.0f, 3.0f, 0.5f, 0.5f, 1.0f, 1.0f},
    {1.0f, ml::CVec3(0.1f, 0.1f, 0.08f), ml::CVec3(0.1f, 0.1f, 0.08f), 0.0f, 4.0f, 0.5f, 0.5f, 1.0f, 1.0f},
    {1.0f, ml::CVec3(0.1f, 0.1f, 0.08f), ml::CVec3(0.1f, 0.1f, 0.08f), 0.0f, 4.0f, 0.5f, 0.5f, 1.0f, 1.0f},
    {1.0f, ml::CVec3(0.0f, 0.01f, 0.0f), ml::CVec3(0.03f, 0.01f, 0.0f), 0.0f, 3.0f, 0.5f, 1.0f, 0.25f, 0.5f},
    {1.0f, ml::CVec3(0.01f, 0.02f, 0.01f), ml::CVec3(0.13f, 0.03f, 0.0f), 0.0f, 3.0f, 0.2f, 0.8f, 0.5f, 0.5f},
    {1.0f, ml::CVec3(0.03f, 0.01f, 0.01f), ml::CVec3(0.45f, 0.05f, 0.03f), 0.0f, 3.0f, 1.0f, 4.0f, 0.2f, 0.7f},
    {2.0f, ml::CVec3(0.0f, 0.01f, 0.0f), ml::CVec3(0.03f, 0.02f, 0.0f), 0.0f, 2.0f, 0.0f, 3.0f, 0.3f, 0.3f},
    {2.0f, ml::CVec3(0.03f, 0.02f, 0.01f), ml::CVec3(0.6f, 0.2f, 0.05f), 0.0f, 2.0f, 0.0f, 3.0f, 0.3f, 0.3f},
    {2.0f, ml::CVec3(0.02f, 0.1f, 0.01f), ml::CVec3(1.0f, 0.05f, 0.05f), 0.0f, 1.0f, 0.0f, 4.0f, 1.0f, 0.07f},
};
char cfCamNameColumn[] = "cam_name1";
char cfCamRateColumn[] = "rate1";
CfCamDataRow cfCamEventRow;

// Back to an empty track interpolated with `method`.
void CfCamEventTrack::reset(u16 method) {
    splineMethod = method;
    count = 0;
    index = 0;
    field_0x16C = 0.5f;
    time = 0.0f;
    end = 0.0f;
    active = 0;
    keyReached = 0;
}

// Append a key; the first one is also the value the track begins with.
void CfCamEventTrack::addKey(const ml::CVec3& pos, u16 time, u16 kind, u16 mark) {
    if (count < 16) {
        CfCamEventElem& key = getElem(count);
        key.pos = pos;
        key.time = time;
        key.kind = kind;
        key.mark = mark;
        if (count == 0) {
            value = pos;
        }
        count++;
        end = time;
    }
}

// Keep neighbouring yaw keys less than half a turn apart.
void CfCamEventTrack::unwrapYaw() {
    for (int i = 1; i < count; i++) {
        CfCamEventElem* key = &elems[i];
        float diff = key->pos.y - key[-1].pos.y;
        if (ml::math::abs(diff) >= ml::pi) {
            if (diff > 0.0f) {
                key->pos.y -= ml::tau;
            } else {
                key->pos.y += ml::tau;
            }
        }
    }
}

// Start the track; angle tracks get their yaw keys unwrapped first.
void CfCamEventTrack::start(bool isAngle) {
    active = 1;
    isAngleTrack = isAngle;
    if (isAngleTrack) {
        unwrapYaw();
    }
}

// Advance the track by one frame and interpolate `value` between the current key and its neighbours,
// shaped by the CamKeyWave of the key. An idle track only runs when `mode` is set, and then stays on its last key.
// Returns whether the track was active.
int CfCamEventTrack::advance(int mode) {
    keyReached = 0;
    int result = (active != 0) ? 1 : 0;

    if (active || (mode != 0 && count > 0)) {
        int after, prev, next;
        const CfCamEventElem* from;
        const CfCamEventElem* to;
        int isStart = 0;
        if (0.0f == time) {
            keyReached = 1;
            isStart = 1;
        }

        // Advance the running value by a frame step.
        f32 delta;
        if (cf::CfRes::getScene()) {
            delta = cf::CfRes::getScene()->getFrameDelta();
        } else {
            delta = 1.0f;
        }

        if (active)
            time += delta;

        // On to the next key once its time has come.
        int nextIndex = index + 1;
        if (nextIndex < count && time >= (f32)getElem(nextIndex).time) {
            keyReached = 1;
            index = (s16)nextIndex;
        }

        // The end of the last key.
        if (time >= end - 0.001f) {
            time = end;
            active = 0;
            if (isStart == 0)
                keyReached = 0;
        }

        // Finished: stay on the last key.
        if (active == 0) {
            int stillActive = active != 0;
            value = getElem(count - 1).pos;
            return stillActive;
        }

        int cur = index;
        prev = cur - 1;
        if (cur == 0) {
            prev = cur;
        }
        next = cur + 1;
        after = cur + 2;
        if (cur >= count - 2) {
            after = next;
        }
        from = &elems[cur];
        to = &elems[next];

        f32 t = 0.0f;
        f32 span = to->time - from->time;
        if (span > 0.0f)
            t = (time - from->time) / span;

        switch (getKind(cur)) {
        case WAVE_EASE_IN:
            t = 1.0f + ml::math::sin(t * ml::halfpi - ml::halfpi);
            break;
        case WAVE_EASE_IN_OUT:
            t = 0.5f * (1.0f + ml::math::sin(t * ml::pi - ml::halfpi));
            break;
        case WAVE_EASE_OUT:
            t = ml::math::sin(t * ml::halfpi);
            break;
        case WAVE_EASE_OUT_IN:
            if (t > 0.5f)
                t = 1.0f - 0.5f * ml::math::sin(t * ml::pi);
            else
                t = 0.5f * ml::math::sin(t * ml::pi);
            break;
        }

        if (splineMethod == 1) {
            catmullRom(&value, getElem(prev).pos,
                               from->pos, to->pos,
                               getElem(after).pos, t);
        } else if (splineMethod == 0 || splineMethod == 2) {
            lerpVec(&value, from->pos, to->pos, t);
        }
    }
    return result;
}

CfCamEventManager::CfCamEventManager()
    : mShakeList(nullptr), mSlotIndex(0), mCamType(0), mKeyTimeOffset(0), mKeyLookatPos(0), mCamAttr(0), mColType(0),
      mFlags(0) {
    cfCamEventManagerPtr = this;
    memset(slots, 0, sizeof(slots));
    mPose.pos = ml::CVec3::zero;
    mPose.lookat = ml::CVec3::zero;
    mPose.dir = ml::CVec3::zero;
    mPose.fov = 40.0f;
    mEndCutChange = 0;
    mResetFrame = 0;
    mResetPending = 0;
    mShakeList = new (cf::CfRes::getAllocHandle()) CamShakeList;
}

template <typename T>
static inline void CamEvtDelete(T*& object) {
    if (object != nullptr) {
        delete object;
        object = nullptr;
    }
}

inline void CfCamEventManager::releaseSlot(int slot) {
    if (slots[slot] != nullptr) {
        CamEvtDelete(slots[slot]);
        slots[slot] = nullptr;
    }
}

CfCamEventManager::~CfCamEventManager() {
    releaseAllSlots();
    CamEvtDelete(mShakeList);
    cfCamEventManagerPtr = nullptr;
}

void CfCamEventManager::releaseAllSlots() {
    for (int i = 0; i < 3; i++) {
        releaseSlot(i);
    }
}

void CfCamEventManager::releaseSlotOfType(u32 type) {
    releaseSlot(getSlotOfType(type));
}

cf::CfCam* CfCamEventManager::getSlot(u32 slot) {
    return slots[slot];
}

#pragma dont_inline on  // noinline-ok: retail calls getSlotOfType from all three users and inlines functions of similar size next to it
// CamSlot of a camera type.
int CfCamEventManager::getSlotOfType(int type) {
    int slot = SLOT_FOLLOW;
    switch (type) {
    case cf::CfCam::TYPE_FOLLOW:
    case cf::CfCam::TYPE_FOLLOW_SMOOTH:
        slot = SLOT_FOLLOW;
        break;
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
    case 37:
    case 38:
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
        slot = SLOT_EVENT;
        break;
    case cf::CfCam::TYPE_LOOKAT:
    case cf::CfCam::TYPE_DIRECTION:
    case cf::CfCam::TYPE_TARGET:
        slot = SLOT_LOOKAT;
        break;
    case 11:
        slot = SLOT_LOOKAT;
        break;
    }
    return slot;
}
#pragma dont_inline reset  // noinline-ok: closes the block above

// Whether the current camera is one of the shots of a battle.
bool CfCamEventManager::isBattleType() {
    if (cfCamEventManagerPtr == nullptr) return false;
    s16 type = cfCamEventManagerPtr->mCamType;
    return cf::CfCam::TYPE_BATTLE_FIRST <= type && type <= cf::CfCam::TYPE_BATTLE_LAST;
}

// Whether the current camera is the one that follows the leader.
bool CfCamEventManager::isFollowType() {
    if (cfCamEventManagerPtr == nullptr) return false;
    s16 type = cfCamEventManagerPtr->mCamType;
    return cf::CfCam::TYPE_FOLLOW <= type && type <= cf::CfCam::TYPE_FOLLOW_SMOOTH;
}

// Take over the pose of the scene camera.
void CfCamEventManager::copyFrom(CScnItemCamera* src) {
    if (src == nullptr) return;
    mPose.pos = src->mTransform.mPrevPos;
    mPose.lookat = src->mTarget;
    mPose.dir = src->mTransform.mPrevRot;
    mPose.fov = src->mFovY;
}

// Point to aim at on `src`: its head bone, lowered a little, or 1.5 above its feet.
ml::CVec3 CamEvtCalcAimPoint(cf::CfObject* src) {
    ml::CVec3 out;
    if (src != nullptr) {
        ml::CMat34* head = src->getEffectPointMatrix(100);
        ml::CMat34* moveNode = src->getMoveNodeMatrix();
        if (head != nullptr) {
            ml::CVec3 pos = head->getTranslation();
            out = pos;
            if (moveNode != nullptr && (src->mKindFlags & cf::CfObject::KIND_ENE)) {
                u32 token = packEneToken(5, 4, 1);
                if (token == src->mResToken) {
                    ml::CVec3 nodePos = moveNode->getTranslation();
                    f32 lift = nodePos.y - src->getPosVector()->y;
                    if (lift > 0.0f) out.y += lift;
                }
            }

            if (out.y > src->getPosVector()->y) {
                if (src->mKindFlags & cf::CfObject::KIND_PC) {
                    out.y -= 0.25f;
                } else {
                    f32 feetY = src->getPosVector()->y;
                    f32 height = out.y - feetY;
                    if (height >= 1.5f) {
                        out.y = 0.8f * height + feetY;
                    } else {
                        out.y -= 0.25f;
                    }
                }
            } else {
                out = *src->getPosVector();
                out.y += 1.5f;
            }
        } else {
            out = *src->getPosVector();
            out.y += 1.5f;
        }
    } else {
        out = ml::CVec3::zero;
    }
    return out;
}

// `offset` adjusted by the event flags: pushed sideways out of the body (3), flattened (5)
// or lowered by a third of the height (8).
ml::CVec3 CfCamEventManager::adjustOffset(const ml::CVec3& offset, const ml::CVec3& extent) {
    ml::CVec3 result(offset);
    result = offset;
    if (mColType & 3) {
        if (ml::math::abs(offset.x) < extent.x) {
            if (offset.x >= 0.0f) {
                result.x += extent.x;
            } else {
                result.x -= extent.x;
            }
        }
    }
    u32 flags = mColType;
    if (flags & 5) result.y = 0.0f;
    if (flags & 8) result.y -= 0.3f * extent.y;
    return result;
}

// Point at `offset` from the aim point of `obj`, turned by `yaw`.
static inline ml::CVec3 CamEvtObjectPoint(cf::CfObject* obj, ml::CVec3& offset, f32 yaw) {
    if (obj != nullptr) {
        ml::CVec3 aim = CamEvtCalcAimPoint(obj);
        ml::CVec3 out = camAddRotated(aim, offset, yaw);
        return out;
    }
    return offset;
}

// Turn the offsets of the eye and of the look-at point into world points. The origins are CamOrigin.
void CamEvtSolveAimPair(ml::CVec3& eye, ml::CVec3& lookat, cf::CfObjectActor* src, cf::CfObjectActor* other,
                        const ml::CVec3& eyeOffset, const ml::CVec3& lookOffset, u16 eyeOrigin, u16 lookOrigin,
                        u8 sameHeight, u8 mirror) {
    f32 yaw = src->getRotY();
    if (eyeOrigin == CAM_ORIGIN_WORLD) {
        eye = eyeOffset;
        lookat = lookOffset;
        return;
    }

    ml::CVec3 otherSize;
    ml::CVec3 middle = CamEvtCalcAimPoint(src);
    if (other != nullptr) {
        // Look at the middle of the two actors, along the line between them.
        middle = (middle + CamEvtCalcAimPoint(other)) * 0.5f;

        ml::CVec3* srcPos = src->getPosVector();
        ml::CVec3* otherPos = other->getPosVector();
        ml::CVec3 toOther = *otherPos - *srcPos;
        yaw = toOther.getYaw();
        if (src == other) yaw = src->getRotY();
        if (eyeOrigin == CAM_ORIGIN_SOURCE && lookOrigin == CAM_ORIGIN_SOURCE) {
            yaw = src->getRotY();
        } else if (eyeOrigin == CAM_ORIGIN_OTHER && lookOrigin == CAM_ORIGIN_OTHER) {
            yaw = other->getRotY();
        }
        otherSize = other->mColi.mBodySize;
    }

    ml::CVec3 localEye(eyeOffset);
    ml::CVec3 localLook(lookOffset);
    if (mirror != 0) localEye.x = -localEye.x;

    // These offsets are computed and not used.
    if (eyeOrigin == CAM_ORIGIN_SOURCE) {
        cfCamEventManagerPtr->adjustOffset(localEye, src->mColi.mBodySize);
    } else if (lookOrigin == CAM_ORIGIN_SOURCE) {
        cfCamEventManagerPtr->adjustOffset(localLook, src->mColi.mBodySize);
    } else if (eyeOrigin == CAM_ORIGIN_OTHER) {
        cfCamEventManagerPtr->adjustOffset(localEye, otherSize);
    } else if (lookOrigin == CAM_ORIGIN_OTHER) {
        cfCamEventManagerPtr->adjustOffset(localLook, otherSize);
    }

    if (eyeOrigin == CAM_ORIGIN_SOURCE) {
        eye = CamEvtObjectPoint(src, localEye, yaw);
    } else if (eyeOrigin == CAM_ORIGIN_OTHER) {
        eye = CamEvtObjectPoint(other, localEye, yaw);
    } else if (eyeOrigin == CAM_ORIGIN_MIDDLE) {
        eye = camAddRotated(middle, localEye, yaw);
    }

    if (lookOrigin == CAM_ORIGIN_SOURCE) {
        lookat = CamEvtObjectPoint(src, localLook, yaw);
    } else if (lookOrigin == CAM_ORIGIN_OTHER) {
        lookat = CamEvtObjectPoint(other, localLook, yaw);
    } else if (lookOrigin == CAM_ORIGIN_MIDDLE) {
        lookat = camAddRotated(middle, localLook, yaw);
    }

    if (sameHeight != 0) lookat.y = eye.y;

    // With the target of the player at least 1 higher, look at a point 1 above the ground there, or 1 higher.
    if (eyeOrigin == CAM_ORIGIN_SOURCE && lookOrigin == CAM_ORIGIN_SOURCE &&
        cf::CfObjectSelectorData::getInstance() != nullptr) {
        cf::CfObject* target = findObjectById((int)cf::CfObjectSelectorData::getInstance()->mPrimary.mResult);
        if (target != nullptr) {
            f32 srcY = src->getPosVector()->y;
            ml::CVec3* targetPos = target->getPosVector();
            if (targetPos->y - srcY >= 1.0f) {
                if (ScnColi_QueryVertical(&lookat, 1.5f, 0.0f, SCN_COLI_SKIP_PC | SCN_COLI_WATER, 0, 0)) {
                    ml::CVec3 ground;
                    ScnColi_CopyHitPos(&ground, 0);
                    ground.y += 1.0f;
                    lookat.y = ground.y;
                } else {
                    lookat.y += 1.0f;
                }
            }
        }
    }
    bool blocked = ScnColi_QuerySegment(&lookat, &eye, SCN_COLI_SKIP_CAMERA | SCN_COLI_WATER, 0, 0) != 0;
    if (blocked) {
        eye.y += 1.0f;
    }
}


// Key pair of an eye and look-at pose: the pose itself, or for orbit tracks the look-at point and the angles and
// distance around it.
static inline void CamEvtCalcKeys(ml::CVec3* key0, ml::CVec3* key1, const ml::CVec3* eye,
                                  const ml::CVec3* at, bool isOrbit) {
    if (isOrbit) {
        ml::CVec3 dir = *eye - *at;
        *key0 = *at;
        key1->x = dir.getPitch();
        key1->y = dir.getYaw();
        key1->z = 0.0f;
        wrapAnglesPi(key1);
        key1->z = dir.isZero() ? 0.0f : dir.length();
    } else {
        *key0 = *eye;
        *key1 = *at;
    }
}

// Work out the start and end pose of the running battle camera again, as the actors may have moved, and set the keys
// made from them. Returns 0 while one of the two actors is missing.
int CfCamEventManager::updateBattleKeys() {
    if ((mCamAttr & (CAM_ATTR_TRACK_ACTORS | CAM_ATTR_TRACK_END)) == 0) return 1;

    ml::CVec3 startPos(cfCamEventRow.mStartPos);
    ml::CVec3 startLook(cfCamEventRow.mStartLook);
    ml::CVec3 endPos(cfCamEventRow.mEndPos);
    ml::CVec3 endLook(cfCamEventRow.mEndLook);
    u16 startPosOrigin = cfCamEventRow.mStartPosType;
    u16 startLookOrigin = cfCamEventRow.mStartLookType;
    u16 endPosOrigin = cfCamEventRow.mEndPosType;
    u16 endLookOrigin = cfCamEventRow.mEndLookType;

    // Find the first marked key.
    int idx;
    for (idx = 0; idx < getTrack(TRACK_POS)->getCount(); idx++) {
        if (getTrack(TRACK_POS)->getElem(idx).mark != 0) break;
    }

    cf::CfObject* sourceObj = findObjectById(mSource.mId);
    cf::CfObject* otherObj = findObjectById(mOther.mId);
    cf::CfObjectActor* source = getObjectActor(sourceObj);
    cf::CfObjectActor* other = getObjectActor(otherObj);
    if (sourceObj == nullptr || otherObj == nullptr) return 0;

    ml::CVec3 eye;
    ml::CVec3 at;
    if (idx == getTrack(TRACK_POS)->getCount()) {
        // No marked key: only the last one.
        idx--;
        if (idx >= 0) {
            ml::CVec3* key0 = getTrack(TRACK_POS)->getPos(idx);
            ml::CVec3* key1 = getTrack(TRACK_ROT)->getPos(idx);
            CamEvtSolveAimPair(eye, at, source, other, endPos, endLook, endPosOrigin, endLookOrigin,
                               testAttr(CAM_ATTR_LEVEL), testAttr(CAM_ATTR_MIRRORED));
            CamEvtCalcKeys(key0, key1, &eye, &at,
                           cfCamEventRow.mCamMove);
        }
        return 1;
    }

    if (testAttr(CAM_ATTR_TRACK_ACTORS)) {
        ml::CVec3* key0 = getTrack(TRACK_POS)->getPos(idx);
        ml::CVec3* key1 = getTrack(TRACK_ROT)->getPos(idx);
        CamEvtSolveAimPair(eye, at, source, other, startPos, startLook, startPosOrigin, startLookOrigin,
                           testAttr(CAM_ATTR_LEVEL), testAttr(CAM_ATTR_MIRRORED));
        CamEvtCalcKeys(key0, key1, &eye, &at,
                       cfCamEventRow.mCamMove);
        idx++;
    }
    ml::CVec3* key0 = getTrack(TRACK_POS)->getPos(idx);
    ml::CVec3* key1 = getTrack(TRACK_ROT)->getPos(idx);
    CamEvtSolveAimPair(eye, at, source, other, endPos, endLook, endPosOrigin, endLookOrigin,
                       testAttr(CAM_ATTR_LEVEL), testAttr(CAM_ATTR_MIRRORED));
    CamEvtCalcKeys(key0, key1, &eye, &at,
                   cfCamEventRow.mCamMove);
    idx++;
    if (testAttr(CAM_ATTR_TO_FOLLOW_CAM)) {
        // The event ends on the pose of the follow camera.
        cf::CfCam* cam = getSlot(SLOT_FOLLOW);
        ml::CVec3* key0 = getTrack(TRACK_POS)->getPos(idx);
        ml::CVec3* key1 = getTrack(TRACK_ROT)->getPos(idx);
        CamEvtCalcKeys(key0, key1, cam->getCamPos(),
                       cam->getCamLookat(), cfCamEventRow.mCamMove);
    }

    if (cfCamEventRow.mCamMove != 0 && tracks[TRACK_ROT].isAngleTrack != 0) {
        getTrack(TRACK_ROT)->unwrapYaw();
    }
    return 1;
}


// Vector held in three columns of the camera data table, in hundredths of a unit.
ml::CVec3 CamEvtReadVec(u32 row, const char* xCol, const char* yCol, const char* zCol) {
    BdatHeader* table = cf::CfBdat::spBtlCamDataListFileData;
    ml::CVec3 vec;
    vec.x = 0.01f * (s32)getBdatStringColumnValue(table, xCol, row).w;
    vec.y = 0.01f * (s32)getBdatStringColumnValue(table, yCol, row).w;
    vec.z = 0.01f * (s32)getBdatStringColumnValue(table, zCol, row).w;
    return vec;
}

// Whether an art of this range type is among those of `mask`, column "range" (0: all). name-guess
int CamEvtMatchRange(int rangeType, int isNear, int mask) {
    if (mask == 0) return 1;
    if ((mask & 1) && rangeType == 0 && isNear != 0) return 1;
    if ((mask & 2) && rangeType == 0 && isNear == 0) return 1;
    if ((mask & 4) && (rangeType & 1)) return 1;
    if ((mask & 8) && (rangeType & 2)) return 1;
    if ((mask & 16) && (rangeType & 3)) return 1;
    if ((mask & 32) && (rangeType == 4 || (rangeType == 6 || rangeType == 7))) return 1;
    if ((mask & 64) && rangeType == 5) return 1;
    return 0;
}

// Whether the size, from 1, is among those of `mask`, column "enemy_size" (0: all). name-guess
int CamEvtMatchEnemySize(int size, int mask) {
    if (mask == 0) return 1;
    if ((mask & 1) && size == 1) return 1;
    if ((mask & 2) && size == 2) return 1;
    if ((mask & 4) && size == 3) return 1;
    if ((mask & 8) && size == 4) return 1;
    if ((mask & 16) && size == 5) return 1;
    if ((mask & 32) && size == 6) return 1;
    return 0;
}

// Pick a camera for a type: the first row of the camera list that fits the art of `src` and the size of its target,
// and in it one of four cameras by chance, weighed by the columns "rate1" to "rate4". Returns 1 when one was found.
int CfCamEventManager::pickCameraRow(int camType, cf::CfObjectActor* src, cf::CfObjectActor* other,
                                     u32* outListRow, u32* outDataRow) {
    BdatHeader* table;
    int isNear;
    u16 rangeType;
    u32 targetSize;
    int rowEnd;

    CBdat::getInstance();
    table = cf::CfBdat::spBtlCamListFileData;
    *outListRow = 0;
    *outDataRow = 0;
    if (camType == cf::CfCam::TYPE_BATTLE_LAST) return 0;

    cf::CAttackParam* arts = src->getMove()->mArts;
    isNear = 1;
    rangeType = 0;
    targetSize = 2;
    if (src != other) {
        if (arts == nullptr) return 0;
        isNear = arts->mRange <= 4.0f;
        rangeType = arts->mRangeType;
        targetSize = other->mSize;
    }

    int row = (int)CBdat::getRowBase(table);
    rowEnd = row + (int)CBdat::getMaxRow(table);
    for (; row < rowEnd; row++) {
        u8 rowType = getBdatStringColumnValue(table, "camType", row).b;
        if (camType != rowType) continue;
        u8 enemySize = getBdatStringColumnValue(table, "enemy_size", row).b;
        if (CamEvtMatchEnemySize((int)targetSize, enemySize) == 0) continue;
        u8 range = getBdatStringColumnValue(table, "range", row).b;
        if (CamEvtMatchRange((int)rangeType, isNear, range) == 0) continue;

        u32 chance = (u32)ml::math::mtRand(100);
        for (int i = 1; i <= 4; i++) {
            u8 digit = (u8)(i + '0');
            cfCamRateColumn[4] = digit;
            cfCamNameColumn[8] = digit;
            u8 rate = getBdatStringColumnValue(table, cfCamRateColumn, row).b;
            if (chance < rate) {
                u8 camRow = getBdatStringColumnValue(table, cfCamNameColumn, row).b;
                *outDataRow = camRow;
                *outListRow = row;
                return 1;
            }
            chance -= rate;
        }
    }
    return 0;
}

cf::CActorMove* cf::CActorParam::getMove() {
    return &this->mMoves[this->mMoveIndex];
}

inline void CamEventPose::read(cf::CfCam* cam) {
    if (cam != nullptr) {
        pos = *cam->getCamPos();
        lookat = *cam->getCamLookat();
        dir = *cam->getDir();
        fov = cam->getFov();
    }
}

// What `obj` is targeting, or else the second player.
static inline cf::CfObject* CamEvtFindTarget(cf::CfObject* obj) {
    if (obj == nullptr) return nullptr;
    cf::CfObject* target = nullptr;
    int id = obj->getTargetId();
    if (id != 0) target = findObjectById(id);
    if (target == nullptr) target = cf::CfGameManager::getPlayer(1);
    return target;
}

// Append the pose of the follow camera as a key.
inline void CfCamEventManager::pushCamPose(u16 frame, int kind) {
    CamEventPose pose;
    pose.read(getFollowCam());
    pushPose(frame, kind, &pose, 0);
}

inline void CamEventActor::set(cf::CfObject* object) {
    if (object != nullptr) {
        mObject = object;
        mId = object->mObjectId;
        mAim = CamEvtCalcAimPoint(object);
    } else {
        mObject = nullptr;
        mId = 0;
    }
}

inline void CfCamEventManager::setActors(cf::CfObject* source, cf::CfObject* other) {
    mSource.set(source);
    mOther.set(other);
}

// Empty the three tracks for a camera of `type`.
inline void CfCamEventManager::resetTracks(int type, u16 method) {
    mKeyTimeOffset = 0;
    mFlags &= ~EVENT_NO_FOV;
    getTrack(TRACK_POS)->reset(method);
    getTrack(TRACK_ROT)->reset(method);
    getTrack(TRACK_FOV)->reset(method);
    mCamType = type;
}

// Set up a battle camera of type `camType` on `srcObject` from `cam`: find the target of the actor, store the
// two, and push the start and end poses as keys. Returns 0 when the camera needs a target and there is none.
int CfCamEventManager::setupBattleCam(int camType, cf::CfObject* srcObject, CfCamDataRow* cam) {
    cf::CfObject* source;
    cf::CfObjectActor* src = getObjectActor(srcObject);
    u32 id = src->getObjectId();
    u32 mainTarget = src->getMove()->getMainTargetId();
    cf::CfObject* otherObj = src;
    if (mainTarget == 0) {
        otherObj = getMoveObject(findObjectById((int)id));
    }
    cf::CfObjectActor* srcActor = getObjectActor(static_cast<cf::CfObject*>(src));
    cf::CfObjectActor* otherActor = getObjectActor(otherObj);

    if (cam->mStartPosType == CAM_ORIGIN_OTHER || cam->mStartPosType == CAM_ORIGIN_MIDDLE ||
        cam->mStartLookType == CAM_ORIGIN_OTHER || cam->mStartLookType == CAM_ORIGIN_MIDDLE ||
        cam->mEndPosType == CAM_ORIGIN_OTHER || cam->mEndPosType == CAM_ORIGIN_MIDDLE ||
        cam->mEndLookType == CAM_ORIGIN_OTHER || cam->mEndLookType == CAM_ORIGIN_MIDDLE) {
        // One of the points hangs on the target.
        if (mainTarget == 0) {
            otherObj = getMoveObject(findObjectById(src->getTargetId()));
            if (camType == cf::CfCam::TYPE_BATTLE_LAST) {
                otherObj = CamEvtFindTarget(cf::CfGameManager::getPlayer(0));
                mAnchor = otherObj;
            }
            if (otherObj == nullptr) return 0;
            otherActor = getObjectActor(otherObj);
        }
    }

    cfCamEventRow = *cam;

    source = src;

    resetTracks(camType, 1);

    setActors(source, otherObj);

    cf::CfCam* eventCam = getSlot(SLOT_EVENT);
    mAnchor = otherObj;
    eventCam->setType(camType);
    eventCam->setTarget(source);

    mCamAttr = cam->mCamAttr;
    mColType = cam->mColType;
    CScnItemCamera* sceneCamera = getSlot(SLOT_FOLLOW)->mCamera;
    ml::CVec3* otherPos = otherObj->getPosVector();
    ml::CVec3* srcPos = src->getPosVector();
    if (isTurnLeftXZ(sceneCamera->mTransform.mPrevPos, *srcPos, *otherPos) &&
        !testAttr(CAM_ATTR_NO_MIRROR)) {
        mCamAttr |= CAM_ATTR_MIRRORED;
    }

    // Blend in from the pose of the last camera or from that of the follow camera.
    u16 frame = 0;
    if (testAttr(CAM_ATTR_FROM_POSE)) {
        pushPose(0, WAVE_EASE_IN, &mPose, 0);
        frame = 30;
    } else if (testAttr(CAM_ATTR_FROM_FOLLOW_CAM)) {
        pushCamPose(0, WAVE_EASE_IN);
        frame = 30;
    }

    ml::CVec3 eyePos, lookPos;
    if (!testAttr(CAM_ATTR_FROM_POSE)) {
        CamEvtSolveAimPair(eyePos, lookPos, srcActor,
                      otherActor,
                      cam->mStartPos, cam->mStartLook,
                      cam->mStartPosType, cam->mStartLookType,
                      testAttr(CAM_ATTR_LEVEL),
                      testAttr(CAM_ATTR_MIRRORED));
        pushKey(frame, eyePos, lookPos, cam->mStartFov, cam->mPath, 0);
        frame += cam->mTime;
    }
    CamEvtSolveAimPair(eyePos, lookPos, srcActor,
                  otherActor,
                  cam->mEndPos, cam->mEndLook,
                  cam->mEndPosType, cam->mEndLookType,
                  testAttr(CAM_ATTR_LEVEL),
                  testAttr(CAM_ATTR_MIRRORED));
    pushKey(frame, eyePos, lookPos, cam->mEndFov, 0, 0);
    pushKey(frame, eyePos, lookPos, cam->mEndFov, WAVE_EASE_OUT, 0);
    if (testAttr(CAM_ATTR_TO_FOLLOW_CAM)) {
        pushCamPose(frame + 30, 0);
    }

    startTracks();
    return 1;
}

// Start screen shake `type` (from 1) at frame `start` for `time` frames.
static inline void CamEvtStartShake(u16 type, u16 start, u16 time) {
    if (type != 0 && time != 0) {
        u16 idx = type - 1;
        cfCamEventShakes[idx].holdInTime = start / 30.0f;
        cfCamEventShakes[idx].durationAfterHoldIn = time / 30.0f;
        cfCamEventShakes[idx].leadInFadeTime = 0.2f * cfCamEventShakes[idx].durationAfterHoldIn;
        cfCamEventShakes[idx].tailFadeTime = 0.2f * cfCamEventShakes[idx].durationAfterHoldIn;
        CfCamEventManager::startShake(&cfCamEventShakes[idx], false);
    }
}

// Set up a battle camera event from a row of the camera data table: `rowOverride`, or one picked at
// random for the camera type. Also starts the row's camera shake. Returns whether an event was set up.
int CfCamEventManager::startBattleCam(int camType, cf::CfObject* srcObject, u32 rowOverride) {
    u32 listRow;  // row of the camera list the pick came from (unused)
    u32 row;      // row of the camera data table
    CfCamDataRow cam;
    cf::CfObjectActor* src = getObjectActor(srcObject);
    u32 srcId = src->getObjectId();
    u32 targetId = src->getMove()->mTargetId;
    if (targetId == 0)
        targetId = srcId;
    cf::CfObjectMove* other = getMoveObject(findObjectById((int)targetId));
    if (other == nullptr)
        return 0;

    cf::CfObjectActor* srcActor = getObjectActor(src);
    cf::CfObjectActor* otherActor = getObjectActor(other);

    BdatHeader* table = cf::CfBdat::spBtlCamDataListFileData;
    int found = pickCameraRow(camType, srcActor, otherActor, &listRow, &row);
    if (rowOverride != 0) {
        row = rowOverride;
    } else if (found == 0 || row == 0) {
        return 0;
    }

    // The parameters of the camera from its row in the table.
    cam.mCamMove = getBdatStringColumnValue(table, "cammove", row).b;
    cam.mCamAttr = getBdatStringColumnValue(table, "camATR", row).b;
    cam.mColType = getBdatStringColumnValue(table, "coltype", row).b;
    cam.mTime = getBdatStringColumnValue(table, "time", row).h;
    cam.mPath = getBdatStringColumnValue(table, "path", row).b;
    cam.mStartPosType = getBdatStringColumnValue(table, "s_ofspostype", row).b;
    cam.mStartLookType = getBdatStringColumnValue(table, "s_ofslooktype", row).b;
    cam.mEndPosType = getBdatStringColumnValue(table, "e_ofspostype", row).b;
    cam.mEndLookType = getBdatStringColumnValue(table, "e_ofslooktype", row).b;
    cam.mStartFov = getBdatStringColumnValue(table, "s_fov", row).b;
    cam.mEndFov = getBdatStringColumnValue(table, "e_fov", row).b;

    cam.mStartPos = CamEvtReadVec(row, "s_posx", "s_posy", "s_posz");
    cam.mStartLook = CamEvtReadVec(row, "s_lookx", "s_looky", "s_lookz");
    cam.mEndPos = CamEvtReadVec(row, "e_posx", "e_posy", "e_posz");
    cam.mEndLook = CamEvtReadVec(row, "e_lookx", "e_looky", "e_lookz");

    if (setupBattleCam(camType, srcObject, &cam) == 0)
        return 0;

    int shakeType = getBdatStringColumnValue(table, "shakePOW", row).b;
    u16 shakeStart = getBdatStringColumnValue(table, "shakeStart", row).h;
    u16 shakeTime = getBdatStringColumnValue(table, "shakeTIME", row).h;
    CamEvtStartShake(shakeType, shakeStart, shakeTime);
    return 1;
}

// A world point as an offset from an origin, the reverse of CamEvtSolveAimPair. originPair comes from
// CamEvtGetOriginPair: both points at the source (its aim point and heading), both at the other actor (its movement
// node), a world point (stays as it is), or a mix. Then the axes run from the source to the other actor, and `origin`,
// a CamOrigin, says where they stand.
ml::CVec3 CamEvtToActorSpace(cf::CfObject* src, cf::CfObject* other, u16 originPair, u16 origin,
                             const ml::CVec3& point) {
    if (src == nullptr) return point;
    if (originPair == CAM_ORIGIN_WORLD) return point;

    ml::CMat34 frame;
    if (originPair == CAM_ORIGIN_SOURCE) {
        ml::CVec3 pos = CamEvtCalcAimPoint(src);
        frame.setRotY(src->getRotY());
        frame.replaceTranslation(pos);
    } else if (originPair == CAM_ORIGIN_OTHER) {
        if (other->getMoveNodeMatrix() != nullptr) {
            frame = *other->getMoveNodeMatrix();
        } else {
            ml::CVec3 pos = CamEvtCalcAimPoint(other);
            frame.setRotY(other->getRotY());
            frame.replaceTranslation(pos);
        }
    } else {
        ml::CVec3 srcAim = CamEvtCalcAimPoint(src);
        ml::CVec3 otherAim = CamEvtCalcAimPoint(other);
        ml::CVec3 middle = (srcAim + otherAim) * 0.5f;
        ml::CVec3 diff = *other->getPosVector() - *src->getPosVector();
        frame.setRotY(diff.getYaw());
        if (origin == CAM_ORIGIN_SOURCE) {
            middle = srcAim;
        } else if (origin == CAM_ORIGIN_OTHER) {
            middle = otherAim;
        }
        frame.replaceTranslation(middle);
    }
    frame.invertRigid();
    return frame * point;
}

// One number for the CamOrigin of a position and of its look-at point: the origin both have, 5 for the source and then
// the other actor, 6 for the reverse. name-guess
int CamEvtGetOriginPair(int posType, int lookType) {
    int result = 5;
    if (posType == 1 && lookType == 1) {
        result = 1;
    } else if (posType == 2 && lookType == 2) {
        result = 2;
    } else if (posType == 3 && lookType == 3) {
        result = 3;
    } else if (posType == 1 && lookType == 2) {
        result = 5;
    } else if (posType == 2 && lookType == 1) {
        result = 6;
    } else if (posType == 3) {
        result = 3;
    } else if (posType == 4) {
        result = 4;
    }
    return result;
}

// Switch to a camera of a type on a target: create the camera of its slot if the slot is
// empty, store the outgoing camera's pose, and mark only the new slot as current. A follow camera starts
// from the outgoing pose: with `blend` it moves over in `blendFrames` (0: as many as the turn needs), without it
// stands at its place at once, `behindTarget` or where it was. A battle camera is set up from `cam`, or from table
// row `row`, and falls back to the follow camera when that fails.
cf::CfCam* CfCamEventManager::switchCamera(u32 type, cf::CfObject* target, int blend, int behindTarget, u32 row,
                                           CfCamDataRow* cam, int blendFrames) {
    if (cfCamEventManagerPtr == nullptr) return nullptr;

    cf::CfCam* current = cfCamEventManagerPtr->slots[cfCamEventManagerPtr->mSlotIndex];
    int slot = cfCamEventManagerPtr->getSlotOfType(type);
    s16 oldSlot = cfCamEventManagerPtr->getSlotIndex();

    // Keep the pose of the camera that ends.
    if (type == cf::CfCam::TYPE_FOLLOW) {
        if (oldSlot != SLOT_FOLLOW) cfCamEventManagerPtr->mPose.read(current);
    } else {
        cfCamEventManagerPtr->mPose.read(current);
    }

    // Make the slot's camera again unless the current one is already of this kind.
    CfCamEventManager* eventManager = cfCamEventManagerPtr;
    if (!(eventManager->mSlotIndex == slot && eventManager->slots[slot] != nullptr)) {
        if (eventManager->slots[slot] == nullptr) {
            eventManager->stopTracks();
            CfCamEventManager* manager = cfCamEventManagerPtr;
            if (manager->slots[slot] != nullptr) manager->releaseSlot(slot);
            manager->mKeyLookatPos = 0;
            CScnItemCamera* sceneCamera = cf::CfRes::getScene()->findCamera(0);
            switch (slot) {
            case SLOT_FOLLOW:
                manager->slots[slot] = cf::CfCamFollow::create(target, sceneCamera);
                break;
            case SLOT_LOOKAT:
                manager->slots[slot] = cf::CfCamEvent::create(target, sceneCamera);
                break;
            case SLOT_EVENT:
                manager->slots[slot] = cf::CfCamEvent::create(target, sceneCamera);
                break;
            }
        }
        cfCamEventManagerPtr->mSlotIndex = (s16)slot;
    }

    // Deselect every slot, then select the new one.
    cfCamEventManagerPtr->deselectSlots();
    cfCamEventManagerPtr->slots[slot]->setFlag(cf::CfCam::CAM_ACTIVE_SLOT, 1);

    if (current != nullptr) {
        cfCamEventManagerPtr->mResetPending = 0;
        if (slot == SLOT_FOLLOW) {
            cf::CfCam* slotCam = cfCamEventManagerPtr->slots[slot];
            if (slotCam != nullptr) {
                slotCam->setTarget(target);
            }
            if (blend != 0) {
                static_cast<cf::CfCamFollow*>(cfCamEventManagerPtr->slots[slot])->startTransition(
                    current->getCamPos(), current->getCamLookat(), current->getFov(), 0, blend, blendFrames);
            } else {
                static_cast<cf::CfCamFollow*>(cfCamEventManagerPtr->slots[slot])->startTransition(
                    current->getCamPos(), current->getCamLookat(), current->getFov(), behindTarget, blend, 0);
            }
        } else if (slot == SLOT_EVENT) {
            int result;
            if (cam != nullptr) {
                CfCamDataRow localCam;
                localCam = *cam;
                cf::CfObject* aimedAt = CamEvtFindTarget(target);

                int startPair = CamEvtGetOriginPair(cam->mStartPosType, cam->mStartLookType);
                int endPair = CamEvtGetOriginPair(cam->mEndPosType, cam->mEndLookType);
                localCam.mStartPos = CamEvtToActorSpace(target, aimedAt, startPair, cam->mStartPosType, cam->mStartPos);
                localCam.mStartLook =
                    CamEvtToActorSpace(target, aimedAt, startPair, cam->mStartLookType, cam->mStartLook);
                localCam.mEndPos = CamEvtToActorSpace(target, aimedAt, endPair, cam->mEndPosType, cam->mEndPos);
                localCam.mEndLook = CamEvtToActorSpace(target, aimedAt, endPair, cam->mEndLookType, cam->mEndLook);
                result = cfCamEventManagerPtr->setupBattleCam(type, target, &localCam);
            } else {
                result = cfCamEventManagerPtr->startBattleCam(type, target, row);
            }
            if (result == 0 && oldSlot != slot) {
                cfCamEventManagerPtr->slots[slot]->clearFlag(cf::CfCam::CAM_ACTIVE_SLOT);
                cfCamEventManagerPtr->slots[SLOT_FOLLOW]->setFlag(cf::CfCam::CAM_ACTIVE_SLOT, 1);
                cfCamEventManagerPtr->mSlotIndex = SLOT_FOLLOW;
                slot = SLOT_FOLLOW;
                type = cf::CfCam::TYPE_FOLLOW;
            }
        }
    }

    cfCamEventManagerPtr->mCamType = (s16)type;
    return cfCamEventManagerPtr->slots[slot];
}

// Switch to a camera that is made anew.
cf::CfCam* CfCamEventManager::restartCamera(u32 type, cf::CfObject* target) {
    releaseSlotOfType(type);
    return switchCamera(type, target, 0, 0, 0, nullptr, 0);
}

// Begin a camera whose tracks are interpolated with `method`; with `blendFrames` it blends in from the
// stored pose over that many frames, the way `kind` (CamKeyWave) says.
void CfCamEventManager::start(u32 type, u32 method, u32 blendFrames, u32 kind, cf::CfObject* target) {
    cf::CfGameManager::setCameraMode(type);
    resetTracks(type, method);
    mAnchor = target;
    cf::CfCam* camera = cf::CfGameManager::getCamera();
    if (blendFrames != 0 && camera != nullptr) {
        pushPose(0, kind, &mPose, 0);
        mKeyTimeOffset = (u16)blendFrames;
    }
}

// Append a key to the three tracks, in the form the camera type stores: position and angles, given in degrees,
// for the direction camera; look-at point and position, or look-at point and angles with the distance, for the
// look-at and the target camera; either form for battle cameras, by their column "cammove".
void CfCamEventManager::pushKey(u16 frame, const ml::CVec3& pos, const ml::CVec3& target, f32 fov, int kind,
                                     int mark) {
    u16 time = frame + mKeyTimeOffset;
    if (fov <= ml::epsilon)
        mFlags |= EVENT_NO_FOV;

    if (mCamType == cf::CfCam::TYPE_DIRECTION) {
        ml::CVec3 angle;
        angle.x = ml::math::degToRad(target.x);
        angle.y = ml::math::degToRad(target.y);
        angle.z = ml::math::degToRad(target.z);
        wrapAnglesPi(&angle);
        addKey(TRACK_POS, pos, time, kind, mark);
        addKey(TRACK_ROT, angle, time, kind, mark);
        addKey(TRACK_FOV, ml::CVec3(fov, 0.0f, 0.0f), time, kind, 0);
    } else if (mCamType == cf::CfCam::TYPE_LOOKAT) {
        if (mKeyLookatPos != 0) {
            addKey(TRACK_POS, target, time, kind, 0);
            addKey(TRACK_ROT, pos, time, kind, 0);
            addKey(TRACK_FOV, ml::CVec3(fov, 0.0f, 0.0f), time, kind, 0);
        } else {
            ml::CVec3 angle;
            ml::CVec3 dir = pos - target;
            angle.x = dir.getPitch();
            angle.y = dir.getYaw();
            angle.z = 0.0f;
            wrapAnglesPi(&angle);
            angle.z = dir.isZero() ? 0.0f : dir.length();
            addKey(TRACK_POS, target, time, kind, 0);
            addKey(TRACK_ROT, angle, time, kind, 0);
            addKey(TRACK_FOV, ml::CVec3(fov, 0.0f, 0.0f), time, kind, 0);
        }
    } else if (mCamType == cf::CfCam::TYPE_TARGET) {
        ml::CVec3 angle;
        ml::CVec3 dir = pos - target;
        angle.x = dir.getPitch();
        angle.y = dir.getYaw();
        angle.z = 0.0f;
        wrapAnglesPi(&angle);
        angle.z = dir.isZero() ? 0.0f : dir.length();
        addKey(TRACK_POS, target, time, kind, 0);
        addKey(TRACK_ROT, angle, time, kind, 0);
        addKey(TRACK_FOV, ml::CVec3(fov, 0.0f, 0.0f), time, kind, 0);
    } else if (isBattleType()) {
        ml::CVec3 key0;
        ml::CVec3 key1;
        CamEvtCalcKeys(&key0, &key1, &pos, &target, cfCamEventRow.mCamMove);
        addKey(TRACK_POS, key0, time, kind, mark);
        addKey(TRACK_ROT, key1, time, kind, mark);
        addKey(TRACK_FOV, ml::CVec3(fov, 0.0f, 0.0f), time, kind, mark);
    }
}

// Append `pose` as a key: the direction camera takes its angles in degrees, the look-at camera a pose relative to the
// position of mAnchor, the target camera one in its axes, and a battle camera the pose itself.
void CfCamEventManager::pushPose(u16 frame, int kind, CamEventPose* pose, int mark) {
    if (mCamType == cf::CfCam::TYPE_DIRECTION) {
        ml::CVec3 angle;
        angle.x = ml::math::radToDeg(pose->dir.x);
        angle.y = ml::math::radToDeg(pose->dir.y);
        angle.z = ml::math::radToDeg(pose->dir.z);
        pushKey(frame, pose->pos, angle, pose->fov, kind, 0);
    } else if (mCamType == cf::CfCam::TYPE_LOOKAT) {
        ml::CVec3 pos(pose->pos);
        ml::CVec3 lookat(pose->lookat);
        if (mAnchor != nullptr) {
            ml::CVec3* origin = mAnchor->getPosVector();
            nw4r::math::VEC3Sub(pos, pos, *origin);
            nw4r::math::VEC3Sub(lookat, lookat, *origin);
        }
        pushKey(frame, pos, lookat, pose->fov, kind, 0);
    } else if (mCamType == cf::CfCam::TYPE_TARGET) {
        ml::CVec3 pos(pose->pos);
        ml::CVec3 lookat(pose->lookat);
        if (mAnchor != nullptr) {
            mAnchor->toLocalPoints(&pos, &lookat);
        }
        pushKey(frame, pos, lookat, pose->fov, kind, 0);
    } else if (isBattleType()) {
        pushKey(frame, pose->pos, pose->lookat, pose->fov, kind, mark);
    }
}

// Start the three tracks. The second one holds angles or a point.
void CfCamEventManager::startTracks() {
    getTrack(TRACK_POS)->start(false);
    if (isBattleType()) {
        getTrack(TRACK_ROT)->start(cfCamEventRow.mCamMove != 0);
    } else if (mKeyLookatPos != 0) {
        getTrack(TRACK_ROT)->start(false);
    } else {
        getTrack(TRACK_ROT)->start(true);
    }

    if (mFlags & EVENT_NO_FOV) {
        tracks[TRACK_FOV].active = 0;
    } else {
        getTrack(TRACK_FOV)->start(false);
    }
}

bool CfCamEventManager::isTrackActive() {
    CfCamEventTrack* track = &tracks[TRACK_POS];
    for (int i = 0; i < 3; i++) {
        if (track->active != 0) return true;
        track++;
    }
    return false;
}

// Once per frame: advance the three tracks and hand their values to the camera. Returns whether a track reached a key.
int CfCamEventManager::updateTracks() {
    bool hasFov;
    cf::CfCamEvent* cam = dynamic_cast<cf::CfCamEvent*>(cf::CfGameManager::getCamera());
    if (cam == nullptr) return 0;
    if (cam->testFlag(cf::CfCam::CAM_EVENT_DRIVEN)) return 0;
    if (cf::CfRes::getScene()->getFrameDelta() <= 0.0f) return 0;

    int result = 0;
    if (tracks[TRACK_POS].isActive()) {
        CfCamEventTrack& fov = tracks[TRACK_FOV];
        hasFov = fov.active != 0;
        if (isBattleType()) {
            result = updateBattleTracks();
        } else {
            tracks[TRACK_POS].advance(0);
            CfCamEventTrack* rot = getTrack(TRACK_ROT);
            rot->advance(0);
            fov.advance(0);
            bool rotReached = rot->isKeyReached();
            bool posReached = tracks[TRACK_POS].isKeyReached();
            result = (posReached | rotReached) != 0;

            if (mCamType == cf::CfCam::TYPE_DIRECTION) {
                ml::CVec3 angle(rot->value);
                wrapAnglesPi(&angle);
                cam->setPos(&tracks[TRACK_POS].value);
                cam->setDir(&angle);
            } else if (mCamType == cf::CfCam::TYPE_LOOKAT) {
                if (mKeyLookatPos != 0) {
                    ml::CVec3 at(tracks[TRACK_POS].value);
                    ml::CVec3 eye(rot->value);
                    cam->setPos(&eye);
                    cam->setLookat(&at);
                } else {
                    ml::CVec3 at(tracks[TRACK_POS].value);
                    ml::CVec3 angle(rot->value);
                    ml::CVec3 eye;
                    float dist = ml::math::abs(angle.z);
                    angle.z = 0.0f;
                    ml::CMat33 rotation;
                    rotation.setRotZXY(angle);
                    ml::CVec3 ofs;
                    ofs = rotation * ml::CVec3(0.0f, 0.0f, -dist);
                    eye.x = at.x - ofs.x;
                    eye.z = at.z - ofs.z;
                    eye.y = at.y + ofs.y;
                    if (mAnchor != nullptr) {
                        ml::CVec3* ofs = mAnchor->getPosVector();
                        nw4r::math::VEC3Add(eye, eye, *ofs);
                        nw4r::math::VEC3Add(at, at, *ofs);
                    }
                    cam->setPos(&eye);
                    cam->setLookat(&at);
                }
            } else if (mCamType == cf::CfCam::TYPE_TARGET) {
                ml::CVec3 at(tracks[TRACK_POS].value);
                ml::CVec3 angle(rot->value);
                ml::CVec3 eye;
                float dist = ml::math::abs(angle.z);
                angle.z = 0.0f;
                ml::CMat33 rotation;
                rotation.setRotZXY(angle);
                ml::CVec3 ofs;
                ofs = rotation * ml::CVec3(0.0f, 0.0f, -dist);
                eye.x = at.x - ofs.x;
                eye.z = at.z - ofs.z;
                eye.y = at.y + ofs.y;
                if (mAnchor != nullptr) {
                    cam->setPosOfs(mAnchor, &eye, 0);
                    cam->setLookatOfs(mAnchor, &at, 0);
                } else {
                    cam->setPos(&eye);
                    cam->setLookat(&at);
                }
            }

            if (hasFov) {
                cam->setFov(tracks[TRACK_FOV].value.x);
            }
        }
    } else if (isBattleType()) {
        if (mCamAttr & CAM_ATTR_TRACK_ACTORS) {
            updateBattleTracks();
        }
    } else if (mResetPending) {
        cf::CfGameManager::createFollowCamera(0, 0, mResetFrame);
        mResetPending = false;
    }
    return result;
}


// Battle cameras: set the keys from the actors, advance the tracks and hand the pose to the camera.
int CfCamEventManager::updateBattleTracks() {
    int tracksActors = mCamAttr & CAM_ATTR_TRACK_ACTORS;
    int ready = updateBattleKeys();
    if (tracksActors != 0 && ready == 0) return 0;

    tracks[TRACK_POS].advance(tracksActors);
    CfCamEventTrack& rot = tracks[TRACK_ROT];
    rot.advance(tracksActors);
    CfCamEventTrack& fov = tracks[TRACK_FOV];
    fov.advance(tracksActors);

    ml::CVec3 eye;
    ml::CVec3 ofs;
    ml::CVec3 at(tracks[TRACK_POS].value);
    ml::CVec3 angle(rot.value);
    if (cfCamEventRow.mCamMove != 0) {
        // Orbit: the look-at point plus angles, with the distance in angle.z.
        float dist = ml::math::abs(angle.z);
        angle.z = 0.0f;
        ml::CMat33 rotation;
        rotation.setRotZXY(angle);
        ofs = rotation * ml::CVec3(0.0f, 0.0f, -dist);
        eye.x = at.x - ofs.x;
        eye.z = at.z - ofs.z;
        eye.y = at.y + ofs.y;
    } else {
        eye = tracks[TRACK_POS].value;
        at = rot.value;
    }

    cf::CfCamEvent* cam = dynamic_cast<cf::CfCamEvent*>(cf::CfGameManager::getCamera());
    cam->setPos(&eye);
    cam->setLookat(&at);
    cam->setFov(fov.value.x);
    return (tracks[TRACK_POS].isKeyReached() | rot.isKeyReached()) != 0;
}

void CfCamEventManager::stopTracks() {
    tracks[TRACK_POS].active = 0;
    tracks[TRACK_ROT].active = 0;
    tracks[TRACK_FOV].active = 0;
}

int CfCamEventManager::startShake(CamShakeParams* params, bool hold) {
    if (cfCamEventManagerPtr == nullptr || cfCamEventManagerPtr->mShakeList == nullptr) return 0;
    return cfCamEventManagerPtr->mShakeList->alloc(params, hold);
}

void CfCamEventManager::endShake(int shakeId) {
    if (cfCamEventManagerPtr == nullptr || cfCamEventManagerPtr->mShakeList == nullptr) {
        return;
    }
    cfCamEventManagerPtr->mShakeList->clearClampFlags(shakeId);
}

void CfCamEventManager::stopShake(int shakeId) {
    if (cfCamEventManagerPtr == nullptr || cfCamEventManagerPtr->mShakeList == nullptr) {
        return;
    }
    cfCamEventManagerPtr->mShakeList->reset(shakeId);
}

// Start the scripted camera of a row of the gimmick camera table: up to six poses, each with its own
// time and optional shake. A row without a first pose only shakes the camera.
void CfCamEventManager::playGimmickCam(int row) {
    if (cfCamEventManagerPtr == nullptr) return;
    BdatHeader* table = ::cf::CfBdat::spCurFldGimCamListFileData;
    if (row < 1 || row > (int)CBdat::getMaxRow(table)) return;

    // A row with no position or look-at target only shakes the camera.
    bool shakeOnly = (s32)getBdatStringColumnValue(table, "pos1X", row).w == 0 &&
                     (s32)getBdatStringColumnValue(table, "pos1Y", row).w == 0 &&
                     (s32)getBdatStringColumnValue(table, "pos1Z", row).w == 0 &&
                     (s32)getBdatStringColumnValue(table, "look1X", row).w == 0 &&
                     (s32)getBdatStringColumnValue(table, "look1Y", row).w == 0 &&
                     (s32)getBdatStringColumnValue(table, "look1Z", row).w == 0;

    if (shakeOnly) {
        int shakeType = getBdatStringColumnValue(table, "shake1Type", row).b;
        u16 shakeStart = getBdatStringColumnValue(table, "shake1Stime", row).h;
        u16 shakeTime = getBdatStringColumnValue(table, "shake1Etime", row).h;
        if (shakeType != 0) CamEvtStartShake(shakeType + 6, shakeStart, shakeTime);
        return;
    }

    u32 frame = 0;
    cf::CfGameManager::setCameraMode(cf::CfCam::TYPE_LOOKAT);
    u32 camMove = getBdatStringColumnValue(table, "cammove", row).b;
    cfCamEventManagerPtr->mKeyLookatPos = 0;
    if (camMove == 2) cfCamEventManagerPtr->mKeyLookatPos = 1;
    cf::CfGameManager::beginCameraKeys(cf::CfCam::TYPE_LOOKAT, camMove, 0, 0, nullptr);

    u8 collides = (getBdatStringColumnValue(table, "collision", row).b != 0);
    cf::CfCam* camera = cf::CfGameManager::getCamera();
    cf::CfCamEvent* eventCam = dynamic_cast<cf::CfCamEvent*>(camera);
    if (eventCam != nullptr)
        eventCam->mCollision = collides;

    if (getBdatStringColumnValue(table, "startCutChange", row).b == 1) {
        cfCamEventManagerPtr->pushCamPose(0, WAVE_EASE_IN);
        frame = getBdatStringColumnValue(table, "startFrame", row).h;
    }

    // Names of the columns of a pose.
    ml::FixStr<16> posXCol;
    ml::FixStr<16> posYCol;
    ml::FixStr<16> posZCol;
    ml::FixStr<16> lookXCol;
    ml::FixStr<16> lookYCol;
    ml::FixStr<16> lookZCol;
    ml::FixStr<16> fovCol;
    ml::FixStr<16> camTimeCol;
    ml::FixStr<16> shakeTypeCol;
    ml::FixStr<16> shakeStartCol;
    ml::FixStr<16> shakeTimeCol;

    ml::CVec3 pos;
    ml::CVec3 lookat;
    f32 fov;

    // Up to six poses; the first one after pose 1 without a time ends the row.
    for (int i = 1; i <= 6; i++) {
        posXCol.format("pos%dX", i);
        posYCol.format("pos%dY", i);
        posZCol.format("pos%dZ", i);
        lookXCol.format("look%dX", i);
        lookYCol.format("look%dY", i);
        lookZCol.format("look%dZ", i);
        fovCol.format("fov%d", i);
        camTimeCol.format("cam%dTime", i);
        shakeTypeCol.format("shake%dType", i);
        shakeStartCol.format("shake%dStime", i);
        shakeTimeCol.format("shake%dEtime", i);

        u16 camTime = getBdatStringColumnValue(table, camTimeCol.mString, row).h;
        int isLast = 1;
        if (i < 6) {
            camTimeCol.format("cam%dTime", i + 1);
            u16 nextCamTime = getBdatStringColumnValue(table, camTimeCol.mString, row).h;
            isLast = (nextCamTime == 0);
        }
        if (i > 1 && camTime == 0) break;

        // Position and look-at columns hold hundredths of a unit.
        pos.x = 0.01f * (s32)getBdatStringColumnValue(table, posXCol.mString, row).w;
        pos.y = 0.01f * (s32)getBdatStringColumnValue(table, posYCol.mString, row).w;
        pos.z = 0.01f * (s32)getBdatStringColumnValue(table, posZCol.mString, row).w;
        lookat.x = 0.01f * (s32)getBdatStringColumnValue(table, lookXCol.mString, row).w;
        lookat.y = 0.01f * (s32)getBdatStringColumnValue(table, lookYCol.mString, row).w;
        lookat.z = 0.01f * (s32)getBdatStringColumnValue(table, lookZCol.mString, row).w;
        u8 fovDegrees = getBdatStringColumnValue(table, fovCol.mString, row).b;
        fov = (f32)fovDegrees;
        int kind = 0;
        if (isLast != 0) kind = WAVE_EASE_OUT;

        // On a spline the first key stands twice.
        if (camMove == 1 && i == 1) {
            cf::CfGameManager::addCameraKey(frame, &pos, &lookat, fov, 0);
            frame += 1;
        }
        cf::CfGameManager::addCameraKey(frame, &pos, &lookat, fov, kind);

        u8 shakeType = getBdatStringColumnValue(table, shakeTypeCol.mString, row).asU8();
        u16 shakeStart = getBdatStringColumnValue(table, shakeStartCol.mString, row).h;
        u16 shakeTime = getBdatStringColumnValue(table, shakeTimeCol.mString, row).h;
        u16 shakeFrame = frame + shakeStart;
        if (shakeType != 0) CamEvtStartShake(shakeType + 6, shakeFrame, shakeTime);
        frame += camTime;
    }

    // Back to the follow camera: over some frames, or with a cut.
    u8 endCutChange = getBdatStringColumnValue(table, "endCutChange", row).b;
    cfCamEventManagerPtr->mEndCutChange = (endCutChange != 0);
    cfCamEventManagerPtr->mResetFrame = getBdatStringColumnValue(table, "resetFrame", row).h;
    cfCamEventManagerPtr->mResetPending = 1;
    if (cfCamEventManagerPtr->mEndCutChange != 0 && cfCamEventManagerPtr->mResetFrame != 0) {
        cf::CfGameManager::addCameraKey(frame, &pos, &lookat, fov, WAVE_EASE_OUT);
        frame += cfCamEventManagerPtr->mResetFrame;
        cfCamEventManagerPtr->pushCamPose(frame, WAVE_EASE_OUT);
    } else {
        cf::CfGameManager::addCameraKey(frame, &pos, &lookat, fov, 0);
    }
    cf::CfGameManager::endCameraKeys();
}


bool CfCamEventManager::isResetPending() {
    bool result = false;
    if (cfCamEventManagerPtr) {
        result = cfCamEventManagerPtr->mResetPending;
    }
    return result;
}

// Per-frame update. When a key of a non-battle camera turns the view by more than 5 degrees at once
// it counts as a cut, which clears the map effects.
void CfCamEventManager::update() {
    if (mSlotIndex == SLOT_EVENT && slots[SLOT_FOLLOW] != nullptr) {
        slots[SLOT_FOLLOW]->update();
    }

    if (slots[mSlotIndex] == nullptr) return;

    bool ending = isResetPending();
    int isCut = updateTracks();
    if (isCut != 0 && mSlotIndex == SLOT_LOOKAT && !ending) {
        const ml::CMat34& mat = slots[mSlotIndex]->mCamera->mTransform.mLocalMat;
        ml::CMat34 before = mat;
        slots[mSlotIndex]->update();
        ml::CMat34 after = mat;
        f32 cosX = ml::CVec3::dot(before.getRow(0), after.getRow(0));
        f32 cosY = ml::CVec3::dot(before.getRow(1), after.getRow(1));
        if (ml::math::acos(cosX) <= ml::math::degToRad(5.0f) &&
            ml::math::acos(cosY) <= ml::math::degToRad(5.0f)) {
            isCut = 0;
        }
    } else {
        slots[mSlotIndex]->update();
    }

    if (isCut != 0) {
        cf::CfGameManager::markMapDirty();
        cf::CfMapEffectManager::setStepIntervals(10.0f, 1.0f);
    }

    if (mShakeList != nullptr) {
        mShakeList->update();
        mShakeList->apply(slots[mSlotIndex]->mCamera);
    }
}
