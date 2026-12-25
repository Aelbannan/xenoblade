// Camera event manager: key tracks, battle and scripted camera events, and camera shake.
#include <nw4r/math/math_triangular.h>
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "monolib/scn/CScn.hpp"
#include <nw4r/db/db_assert.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include <monolib/math/Random.hpp>
#include "monolib/util/FixStr.hpp"
#include <math.h>
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfCamEvent_1.hpp"
#include "kyoshin/cf/CfCamEvent.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/CtrlPlayerObj.hpp"
using nw4r::math::SinFIdx;
using nw4r::math::CosFIdx;
#include "monolib/math/FloatUtils.hpp"
#include "kyoshin/code_802405F4.hpp"
#include "kyoshin/cf/CfRes.hpp"
using nw4r::math::Atan2FIdx;
using nw4r::db::Warning;
// Per-event camera shake parameters (12 x 0x34). The vec3 widths are built
// from ml::CVec3 temporaries, so the compiler's static initializer fills them
// (scalar members are static .data).
FxParams cfCamEventWeightTable[12] = {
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
// Last .data object of this TU (JP map: CfGameManager owns the next 0xF0).
char sCfCamEventCamName1[] = "cam_name1";
char cfCamEventSdaFloat[] = "rate1";
CfCamDataTable cfCamEventDataTable;

// Back to an empty track interpolated with `method`.
void CfCamEventTrack::reset(u16 method) {
    splineMethod = method;
    count = 0;
    index = 0;
    field_0x16C = 0.5f;
    val = 0.0f;
    end = 0.0f;
    flag_active = 0;
    flag_finish = 0;
}

// Append a key; the first one also seeds the anchor.
void CfCamEventTrack::addKey(const ml::CVec3& pos, u16 time, u16 kind, u16 mark) {
    if (count < 16) {
        CfCamEventElem& key = getElem(count);
        key.pos = pos;
        key.time = time;
        key.kind = kind;
        key.mark = mark;
        if (count == 0) {
            base = pos;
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
    flag_active = 1;
    flag_angle = isAngle;
    if (flag_angle) {
        unwrapYaw();
    }
}

// Advance the track by one frame and interpolate `base` between the current key and its neighbours,
// shaped by the key's waveform (1 bell, 2 bump, 3 clamped sine, 4 sine). An idle track only runs when
// `mode` is set. Returns whether the track was active.
int CfCamEventTrack::advance(int mode) {
    u8 active = flag_active;
    flag_finish = 0;
    int result = (active != 0) ? 1 : 0;

    // An idle track only runs when forced and with data.
    if (active || (mode != 0 && count > 0)) {
        int after, prev, next;
        const CfCamEventElem* from;
        const CfCamEventElem* to;
        int startedFinished = 0;
        if (0.0f == val) {
            flag_finish = 1;
            startedFinished = 1;
        }

        // Advance the running value by a frame step.
        f32 delta;
        if (cf::CfRes::getScene()) {
            delta = cf::CfRes::getScene()->getFrameDelta();
        } else {
            delta = 1.0f;
        }

        if (flag_active)
            val += delta;

        // Hand off to the next element once its id point is reached.
        int nxt = index + 1;
        if (nxt < count && val >= (f32)getElem(nxt).time) {
            flag_finish = 1;
            index = (s16)nxt;
        }

        // Snap to the end value and clear the run when it is exceeded.
        if (val >= end - 0.001f) {
            val = end;
            flag_active = 0;
            if (startedFinished == 0)
                flag_finish = 0;
        }

        // Finished: stay on the last key.
        u8 act = flag_active;
        if (act == 0) {
            int ret = act != 0;
            base = getElem(count - 1).pos;
            return ret;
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
            t = (val - from->time) / span;

        // Shape the interpolation parameter with the selected waveform.
        switch (getKind(cur)) {
        case 1:
            t = 1.0f + ml::math::sin(t * ml::halfpi - ml::halfpi);
            break;
        case 2:
            t = 0.5f * (1.0f + ml::math::sin(t * ml::pi - ml::halfpi));
            break;
        case 4:
            t = ml::math::sin(t * ml::halfpi);
            break;
        case 3:
            if (t > 0.5f)
                t = 1.0f - 0.5f * ml::math::sin(t * ml::pi);
            else
                t = 0.5f * ml::math::sin(t * ml::pi);
            break;
        }

        if (splineMethod == 1) {
            catmullRom(&base, getElem(prev).pos,
                               from->pos, to->pos,
                               getElem(after).pos, t);
        } else if (splineMethod == 0 || splineMethod == 2) {
            lerpVec(&base, from->pos, to->pos, t);
        }
    }
    return result;
}
CfCamEventManager::CfCamEventManager()
    : mFxList(0), mSlotIndex(0), mCamType(0), mKeyTimeOffset(0), mKeyLookatPos(0), mCamAttr(0), mColType(0),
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
    mFxList = new (cf::CfRes::getAllocHandle()) MenuFxList;
}

template <typename T>
static inline void CamEvtDelete(T*& object) {
    if (object != 0) {
        delete object;
        object = 0;
    }
}

inline void CfCamEventManager::releaseSlot(int slot) {
    if (slots[slot] != 0) {
        CamEvtDelete(slots[slot]);
        slots[slot] = 0;
    }
}

CfCamEventManager::~CfCamEventManager() {
    releaseAllSlots();
    CamEvtDelete(mFxList);
    cfCamEventManagerPtr = 0;
}

void CfCamEventManager::releaseAllSlots() {
    for (int i = 0; i < 3; i++) {
        releaseSlot(i);
    }
}

void CfCamEventManager::releaseMappedSlot(u32 idx) {
    releaseSlot(classId(idx));
}

cf::CfCam* CfCamEventManager::getSlot(u32 idx) {
    return slots[idx];
}

#pragma dont_inline on  // noinline-ok: retail calls classId from all three users and inlines functions of similar size next to it
// Slot of a camera type: 0 follow camera, 1 battle events, 2 lookat/direction/
// target cameras. Small enough to be auto-inlined, but retail calls it from all three users.
int CfCamEventManager::classId(int idx) {
    int slot = 0;
    switch (idx) {
    case 0:
    case 1:
        slot = 0;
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
        slot = 1;
        break;
    case 8:
    case 9:
    case 10:
        slot = 2;
        break;
    case 11:
        slot = 2;
        break;
    }
    return slot;
}
#pragma dont_inline reset  // noinline-ok: closes the block above

// True when the global cam state exists and is in a "busy" frame range.
int CfCamEventManager::isBattleType() {
    CfCamEventManager* g = cfCamEventManagerPtr;
    if (g == nullptr) return 0;
    s16 v = g->mCamType;
    int result = 0;
    if ((0x10 <= v) && (v <= 0x2b)) {
        result = 1;
    }
    return result;
}

// True when the global cam state exists and is in the "intro" frame range.
int CfCamEventManager::isFollowType() {
    CfCamEventManager* g = cfCamEventManagerPtr;
    if (g == nullptr) return 0;
    s16 v = g->mCamType;
    int result = 0;
    if ((0 <= v) && (v <= 1)) {
        result = 1;
    }
    return result;
}

// Take over the pose of the scene camera.
void CfCamEventManager::copyFrom(CScnItemCamera* src) {
    if (src == 0) return;
    mPose.pos = src->mTransform.mPrevPos;
    mPose.lookat = src->mTarget;
    mPose.dir = src->mTransform.mPrevRot;
    mPose.fov = src->mFovY;
}

// Point to aim at on `src`: its head bone, lowered a little, or 1.5 above its feet.
ml::CVec3 CamEvtCalcAimPoint(cf::CfObject* src) {
    ml::CVec3 out;
    if (src != nullptr) {
        ml::CMat34* body = src->getEffectPointMatrix(100);
        ml::CMat34* anchor = src->getMoveNodeMatrix();
        if (body != nullptr) {
            ml::CVec3 pos = body->getTranslation();
            out = pos;
            if (anchor != nullptr && (src->mKindFlags & cf::CfObject::KIND_ENE)) {
                u32 token = packToken20(5, 4, 1);
                if (token == src->mResToken) {
                    ml::CVec3 anchorPos = anchor->getTranslation();
                    f32 lift = anchorPos.y - src->getPosVector()->y;
                    if (lift > 0.0f) out.y += lift;
                }
            }

            if (out.y > src->getPosVector()->y) {
                if (src->mKindFlags & cf::CfObject::KIND_PC) {
                    out.y -= 0.25f;
                } else {
                    f32 base = src->getPosVector()->y;
                    f32 height = out.y - base;
                    if (height >= 1.5f) {
                        out.y = 0.8f * height + base;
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

// Point at `offset` from the aim point of `obj`, turned by `angle`.
static inline ml::CVec3 CamEvtObjectPoint(cf::CfObject* obj, ml::CVec3& offset, f32 angle) {
    if (obj != 0) {
        ml::CVec3 aim = CamEvtCalcAimPoint(obj);
        ml::CVec3 out = camApplyBasis(aim, offset, angle);
        return out;
    }
    return offset;
}

// Turn a pair of camera offsets into world points. The origin type of each offset is
// 1 actor a, 2 actor b, 3 the middle of both, 4 already a world point.
void CamEvtSolveAimPair(ml::CVec3& out1, ml::CVec3& out2, cf::CfObjectActor* a, cf::CfObjectActor* b,
                        const ml::CVec3& v1, const ml::CVec3& v2, u16 c1, u16 c2, u8 s0, u8 s1) {
    f32 scale = a->getRotY();
    if (c1 == 4) {
        out1 = v1;
        out2 = v2;
        return;
    }

    ml::CVec3 extentB;
    ml::CVec3 aim = CamEvtCalcAimPoint(a);
    if (b != 0) {
        // Look at the middle of the two actors, along the line between them.
        aim = (aim + CamEvtCalcAimPoint(b)) * 0.5f;

        ml::CVec3* posA = a->getPosVector();
        ml::CVec3* posB = b->getPosVector();
        ml::CVec3 diff = *posB - *posA;
        scale = 0.024543693f * Atan2FIdx(diff.x, diff.z);
        if (a == b) scale = a->getRotY();
        if (c1 == 1 && c2 == 1) {
            scale = a->getRotY();
        } else if (c1 == 2 && c2 == 2) {
            scale = b->getRotY();
        }
        extentB = b->mColi.mBodySize;
    }

    ml::CVec3 p1(v1);
    ml::CVec3 p2(v2);
    if (s1 != 0) p1.x = -p1.x;

    // Retail makes these adjusted offsets and drops them.
    if (c1 == 1) {
        cfCamEventManagerPtr->adjustOffset(p1, a->mColi.mBodySize);
    } else if (c2 == 1) {
        cfCamEventManagerPtr->adjustOffset(p2, a->mColi.mBodySize);
    } else if (c1 == 2) {
        cfCamEventManagerPtr->adjustOffset(p1, extentB);
    } else if (c2 == 2) {
        cfCamEventManagerPtr->adjustOffset(p2, extentB);
    }

    if (c1 == 1) {
        out1 = CamEvtObjectPoint(a, p1, scale);
    } else if (c1 == 2) {
        out1 = CamEvtObjectPoint(b, p1, scale);
    } else if (c1 == 3) {
        out1 = camApplyBasis(aim, p1, scale);
    }

    if (c2 == 1) {
        out2 = CamEvtObjectPoint(a, p2, scale);
    } else if (c2 == 2) {
        out2 = CamEvtObjectPoint(b, p2, scale);
    } else if (c2 == 3) {
        out2 = camApplyBasis(aim, p2, scale);
    }

    // s0 forces the second output's pitch onto the first.
    if (s0 != 0) out2.y = out1.y;

    // Demo-mode pitch correction between the two voices' current positions.
    if (c1 == 1 && c2 == 1 && cf::CfObjectSelectorData::getInstance() != 0) {
        cf::CfObject* handle = findObjectById((int)cf::CfObjectSelectorData::getInstance()->mPrimary.mResult);
        if (handle != 0) {
            f32 ya = a->getPosVector()->y;
            ml::CVec3* vb = handle->getPosVector();
            if (vb->y - ya >= 1.0f) {
                if (ScnColi_QueryVertical(&out2, 1.5f, 0.0f, 0x44a05, 0, 0)) {
                    ml::CVec3 ground;
                    ScnColi_CopyHitPos(&ground, 0);
                    ground.y += 1.0f;
                    out2.y = ground.y;
                } else {
                    out2.y += 1.0f;
                }
            }
        }
    }
    bool blocked = ScnColi_QuerySegment(&out2, &out1, 0x44a03, 0, 0) != 0;
    if (blocked) {
        out1.y += 1.0f;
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

// Per-frame camera-event advance: solve the start/end poses of the running
// event again (the actors may have moved) and refresh the keys built from
// them. Returns 0 while one of the two actors is missing.
int CfCamEventManager::advanceEvent() {
    if ((mCamAttr & 0x9) == 0) return 1;

    ml::CVec3 sPos(cfCamEventDataTable.sPos);
    ml::CVec3 sLook(cfCamEventDataTable.sLook);
    ml::CVec3 ePos(cfCamEventDataTable.ePos);
    ml::CVec3 eLook(cfCamEventDataTable.eLook);
    u16 sPosType = cfCamEventDataTable.mStartPosType;
    u16 sLookType = cfCamEventDataTable.mStartLookType;
    u16 ePosType = cfCamEventDataTable.mEndPosType;
    u16 eLookType = cfCamEventDataTable.mEndLookType;

    // Find the first marked key.
    int idx;
    for (idx = 0; idx < getTrack(TRACK_POS)->getCount(); idx++) {
        if (getTrack(TRACK_POS)->getElem(idx).mark != 0) break;
    }

    cf::CfObject* voiceObj = findObjectById(mVoice.mId);
    cf::CfObject* followObj = findObjectById(mFollow.mId);
    cf::CfObjectActor* voice = getObjectActor(voiceObj);
    cf::CfObjectActor* follow = getObjectActor(followObj);
    if (voiceObj == nullptr || followObj == nullptr) return 0;

    ml::CVec3 eye;
    ml::CVec3 at;
    if (idx == getTrack(TRACK_POS)->getCount()) {
        // No marked element: rework the last one.
        idx--;
        if (idx >= 0) {
            ml::CVec3* key0 = getTrack(TRACK_POS)->getPos(idx);
            ml::CVec3* key1 = getTrack(TRACK_ROT)->getPos(idx);
            CamEvtSolveAimPair(eye, at, voice, follow, ePos, eLook, ePosType, eLookType,
                               testEvent(0x2), testEvent(0x10000));
            CamEvtCalcKeys(key0, key1, &eye, &at,
                           cfCamEventDataTable.mCamMove);
        }
        return 1;
    }

    if (testEvent(0x1)) {
        ml::CVec3* key0 = getTrack(TRACK_POS)->getPos(idx);
        ml::CVec3* key1 = getTrack(TRACK_ROT)->getPos(idx);
        CamEvtSolveAimPair(eye, at, voice, follow, sPos, sLook, sPosType, sLookType,
                           testEvent(0x2), testEvent(0x10000));
        CamEvtCalcKeys(key0, key1, &eye, &at,
                       cfCamEventDataTable.mCamMove);
        idx++;
    }
    ml::CVec3* key0 = getTrack(TRACK_POS)->getPos(idx);
    ml::CVec3* key1 = getTrack(TRACK_ROT)->getPos(idx);
    CamEvtSolveAimPair(eye, at, voice, follow, ePos, eLook, ePosType, eLookType,
                       testEvent(0x2), testEvent(0x10000));
    CamEvtCalcKeys(key0, key1, &eye, &at,
                   cfCamEventDataTable.mCamMove);
    idx++;
    if (testEvent(0x40)) {
        // The event ends on the follow camera's pose.
        cf::CfCam* cam = getSlot(0);
        ml::CVec3* key0 = getTrack(TRACK_POS)->getPos(idx);
        ml::CVec3* key1 = getTrack(TRACK_ROT)->getPos(idx);
        CamEvtCalcKeys(key0, key1, cam->getCamPos(),
                       cam->getCamLookat(), cfCamEventDataTable.mCamMove);
    }

    if (cfCamEventDataTable.mCamMove != 0 && tracks[TRACK_ROT].flag_angle != 0) {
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

// Whether `flags` allows the given capability (0 allows everything).
int CamEvtCheckCapability(int type_, int state, int flags) {
    if (flags == 0) return 1;
    if ((flags & 1) && type_ == 0 && state != 0) return 1;
    if ((flags & 2) && type_ == 0 && state == 0) return 1;
    if ((flags & 4) && (type_ & 1)) return 1;
    if ((flags & 8) && (type_ & 2)) return 1;
    if ((flags & 16) && (type_ & 3)) return 1;
    if ((flags & 32) && (type_ == 4 || (type_ == 6 || type_ == 7))) return 1;
    if ((flags & 64) && type_ == 5) return 1;
    return 0;
}

// Returns 1 when 'flags' bit n pairs with 'type_' == n+1.
int CamEvtMatchTypeFlag(int type_, int flags) {
    if (flags == 0) return 1;
    if ((flags & 1) && type_ == 1) return 1;
    if ((flags & 2) && type_ == 2) return 1;
    if ((flags & 4) && type_ == 3) return 1;
    if ((flags & 8) && type_ == 4) return 1;
    if ((flags & 16) && type_ == 5) return 1;
    if ((flags & 32) && type_ == 6) return 1;
    return 0;
}

// Pick a random row of the camera table for a type: the row must fit the body and the state of the actor, and its
// rate columns 1 to 4 are weighed against each other. Returns 1 when one was found. The manager is unused.
int CfCamEventManager::pickWeightedRow(int type_, cf::CfObjectActor* src, cf::CfObjectActor* other,
                  u32* outRow, u32* outCol) {
    BdatHeader* g;
    int state;
    u16 typeB;
    u32 typeA;
    int rowEnd;
    int row;
    u8 c0, c1, c2, w, w2;                   // per-row column bytes

    CBdat::getInstance();
    g = cf::CfBdat::spBtlCamListFileData;
    *outRow = 0;
    *outCol = 0;
    if (type_ == 0x2b) return 0;

    cf::CAttackParam* arts = src->getMove()->mArts;
    state = 1;
    typeB = 0;
    typeA = 2;
    if (src != other) {
        if (arts == 0) return 0;
        state = arts->mRange <= 4.0f;
        typeB = arts->mRangeType;
        typeA = other->mSize;
    }

    row = (int)CBdat::getRowBase(g);
    rowEnd = row + (int)CBdat::getMaxRow(g);
    for (; row < rowEnd; row++) {
        c0 = getBdatStringColumnValue(g, "camType", row).b;
        if (type_ != c0) continue;
        c1 = getBdatStringColumnValue(g, "enemy_size", row).b;
        if (CamEvtMatchTypeFlag((int)typeA, c1) == 0) continue;
        c2 = getBdatStringColumnValue(g, "range", row).b;
        if (CamEvtCheckCapability((int)typeB, state, c2) == 0) continue;

        u32 rem = (u32)ml::math::mtRand(100);
        for (int i = 1; i <= 4; i++) {
            u8 digit = (u8)(i + 0x30);
            cfCamEventSdaFloat[4] = digit;
            sCfCamEventCamName1[8] = digit;
            w = getBdatStringColumnValue(g, cfCamEventSdaFloat, row).b;
            if (rem < w) {
                w2 = getBdatStringColumnValue(g, sCfCamEventCamName1, row).b;
                *outCol = w2;
                *outRow = row;
                return 1;
            }
            rem -= w;
        }
    }
    return 0;
}

cf::CActorMove* cf::CActorParam::getMove() {
    return &this->mMoves[this->mMoveIndex];
}

static inline void CamEvtReadPose(CamEventPose* pose, cf::CfCam* cam) {
    if (cam != 0) {
        pose->pos = *cam->getCamPos();
        pose->lookat = *cam->getCamLookat();
        pose->dir = *cam->getDir();
        pose->fov = cam->getFov();
    }
}

// What `obj` is targeting, or else the second player.
static inline cf::CfObject* CamEvtFindTarget(cf::CfObject* obj) {
    if (obj == 0) return 0;
    cf::CfObject* target = 0;
    int id = obj->CObjectParam_getTargetId();
    if (id != 0) target = findObjectById(id);
    if (target == 0) target = cf::CfGameManager::getPlayer(1);
    return target;
}

// Append the pose of the follow camera as a key.
inline void CfCamEventManager::pushCamPose(u16 frame, int kind) {
    CamEventPose pose;
    CamEvtReadPose(&pose, getActiveCam());
    pushPose(frame, kind, &pose, 0);
}

inline void CamEventActor::set(cf::CfObject* object) {
    if (object != 0) {
        mObject = object;
        mId = object->mObjectId;
        mAim = CamEvtCalcAimPoint(object);
    } else {
        mObject = 0;
        mId = 0;
    }
}

inline void CfCamEventManager::setActors(cf::CfObject* voice, cf::CfObject* follow) {
    mVoice.set(voice);
    mFollow.set(follow);
}

// Empty the three tracks for a camera of `type`.
inline void CfCamEventManager::resetTracks(int type, u16 method) {
    mKeyTimeOffset = 0;
    mFlags &= ~0x10000;
    getTrack(TRACK_POS)->reset(method);
    getTrack(TRACK_ROT)->reset(method);
    getTrack(TRACK_FOV)->reset(method);
    mCamType = type;
}

// Set up a battle camera event of type `camType` on `srcArg` from `cam`: find the second actor, store the
// two actors, and push the start and end poses as keys. Returns 0 when the event needs a second actor
// and there is none.
int CfCamEventManager::setupFollowCam(int camType, cf::CfObject* srcArg, CfCamDataTable* cam) {
    cf::CfObject* voice;
    cf::CfObjectActor* src = getObjectActor(srcArg);
    u32 id = src->getObjectId();
    u32 mainTarget = src->getMove()->getMainTargetId();
    cf::CfObject* followObj = src;
    if (mainTarget == 0) {
        followObj = getMoveObject(findObjectById((int)id));
    }
    cf::CfObjectActor* srcVoice = getObjectActor(static_cast<cf::CfObject*>(src));
    cf::CfObjectActor* otherVoice = getObjectActor(followObj);

    if (cam->mStartPosType == 2 || cam->mStartPosType == 3 || cam->mStartLookType == 2 || cam->mStartLookType == 3 || cam->mEndPosType == 2 || cam->mEndPosType == 3 ||
        cam->mEndLookType == 2 || cam->mEndLookType == 3) {
        // One of the points hangs on the second actor.
        if (mainTarget == 0) {
            followObj = getMoveObject(findObjectById(src->CObjectParam_getTargetId()));
            if (camType == 0x2B) {
                followObj = CamEvtFindTarget(cf::CfGameManager::getPlayer(0));
                mFollowTarget = followObj;
            }
            if (followObj == 0) return 0;
            otherVoice = getObjectActor(followObj);
        }
    }

    cfCamEventDataTable = *cam;

    voice = src;

    resetTracks(camType, 1);

    setActors(voice, followObj);

    // Push the follow state into the manager's follow-cam object.
    cf::CfCam* eventCam = getSlot(1);
    mFollowTarget = followObj;
    eventCam->setType(camType);
    eventCam->setTarget(voice);

    mCamAttr = cam->mCamAttr;
    mColType = cam->mColType;
    CScnItemCamera* blk = getSlot(0)->mCamera;
    ml::CVec3* va = followObj->getPosVector();
    ml::CVec3* vb = src->getPosVector();
    if (isTurnLeftXZ(blk->mTransform.mPrevPos, *vb, *va) != 0 &&
        !testEvent(0x10)) {
        mCamAttr |= 0x10000;
    }

    // The state picks what starts the pose: 0x4 the manager's own vectors, 0x20 those of the current camera.
    u16 stateArg = 0;
    if (testEvent(0x4)) {
        pushPose(0, 1, &mPose, 0);
        stateArg = 0x1E;
    } else if (testEvent(0x20)) {
        pushCamPose(0, 1);
        stateArg = 0x1E;
    }

    ml::CVec3 o1, o2;
    if (!testEvent(0x4)) {
        CamEvtSolveAimPair(o1, o2, srcVoice,
                      otherVoice,
                      cam->sPos, cam->sLook,
                      cam->mStartPosType, cam->mStartLookType,
                      testEvent(0x2),
                      testEvent(0x10000));
        pushCamEntry(stateArg, o1, o2, cam->mStartFov, cam->mPath, 0);
        stateArg += cam->mTime;
    }
    CamEvtSolveAimPair(o1, o2, srcVoice,
                  otherVoice,
                  cam->ePos, cam->eLook,
                  cam->mEndPosType, cam->mEndLookType,
                  testEvent(0x2),
                  testEvent(0x10000));
    pushCamEntry(stateArg, o1, o2, cam->mEndFov, 0, 0);
    pushCamEntry(stateArg, o1, o2, cam->mEndFov, 4, 0);
    if (testEvent(0x40)) {
        pushCamPose(stateArg + 0x1E, 0);
    }

    startTracks();
    return 1;
}

// Start screen shake `type` (from 1) at frame `start` for `time` frames.
static inline void CamEvtStartFx(u16 type, u16 start, u16 time) {
    if (type != 0 && time != 0) {
        u16 idx = type - 1;
        cfCamEventWeightTable[idx].holdInTime = start / 30.0f;
        cfCamEventWeightTable[idx].durationAfterHoldIn = time / 30.0f;
        cfCamEventWeightTable[idx].leadInFadeTime = 0.2f * cfCamEventWeightTable[idx].durationAfterHoldIn;
        cfCamEventWeightTable[idx].tailFadeTime = 0.2f * cfCamEventWeightTable[idx].durationAfterHoldIn;
        CfCamEventManager::forwardShake(&cfCamEventWeightTable[idx], false);
    }
}

// Set up a battle camera event from a row of the camera data table: `rowOverride`, or one picked at
// random for the camera type. Also starts the row's camera shake. Returns whether an event was set up.
int CfCamEventManager::buildFollowState(int camType, cf::CfObject* srcArg, u32 rowOverride) {
    u32 listRow;  // row of the camera list the pick came from (unused)
    u32 row;      // row of the camera data table
    CfCamDataTable tbl;
    cf::CfObjectActor* src = getObjectActor(srcArg);
    u32 field3F10 = src->getObjectId();
    u32 follow = src->getMove()->mTargetId;
    if (follow == 0)
        follow = field3F10;
    cf::CfObjectMove* other = getMoveObject(findObjectById((int)follow));
    if (other == 0)
        return 0;

    cf::CfObject* voice = src;
    cf::CfObjectActor* voiceSrc = getObjectActor(voice);
    cf::CfObjectActor* otherArg = getObjectActor(other);

    BdatHeader* bdat = cf::CfBdat::spBtlCamDataListFileData;
    int hit = pickWeightedRow(camType, voiceSrc, otherArg, &listRow, &row);
    if (rowOverride != 0) {
        row = rowOverride;
    } else if (hit == 0 || row == 0) {
        return 0;
    }

    // Fill the local cam table from the bdat row. Byte columns go into the
    // halfword flags; angle columns are converted to floats (unsigned for
    // f14/f18, signed for the four aim triplets).
    tbl.mCamMove = getBdatStringColumnValue(bdat, "cammove", row).b;
    tbl.mCamAttr = getBdatStringColumnValue(bdat, "camATR", row).b;
    tbl.mColType = getBdatStringColumnValue(bdat, "coltype", row).b;
    tbl.mTime = getBdatStringColumnValue(bdat, "time", row).h;
    tbl.mPath = getBdatStringColumnValue(bdat, "path", row).b;
    tbl.mStartPosType = getBdatStringColumnValue(bdat, "s_ofspostype", row).b;
    tbl.mStartLookType = getBdatStringColumnValue(bdat, "s_ofslooktype", row).b;
    tbl.mEndPosType = getBdatStringColumnValue(bdat, "e_ofspostype", row).b;
    tbl.mEndLookType = getBdatStringColumnValue(bdat, "e_ofslooktype", row).b;
    tbl.mStartFov = getBdatStringColumnValue(bdat, "s_fov", row).b;
    tbl.mEndFov = getBdatStringColumnValue(bdat, "e_fov", row).b;

    tbl.sPos = CamEvtReadVec(row, "s_posx", "s_posy", "s_posz");
    tbl.sLook = CamEvtReadVec(row, "s_lookx", "s_looky", "s_lookz");
    tbl.ePos = CamEvtReadVec(row, "e_posx", "e_posy", "e_posz");
    tbl.eLook = CamEvtReadVec(row, "e_lookx", "e_looky", "e_lookz");

    if (setupFollowCam(camType, srcArg, &tbl) == 0)
        return 0;

    // Patch the cam-table entry picked by this row's speed columns.
    int flag = getBdatStringColumnValue(bdat, "shakePOW", row).b;
    u16 hDF = getBdatStringColumnValue(bdat, "shakeStart", row).h;
    u16 hEA = getBdatStringColumnValue(bdat, "shakeTIME", row).h;
    CamEvtStartFx(flag, hDF, hEA);
    return 1;
}

// Express `in` in a frame anchored on the event sources: mode 1 = src's aim
// point and heading, mode 2 = other's attach matrix (or its aim point and
// heading), otherwise the midpoint of both aim points (or one of them, by
// `sel`) facing from src to other. No source or mode 4 copies `in` through.
ml::CVec3 CamEvtBlendSlotVecs(cf::CfObject* src, cf::CfObject* other, u16 mode, u16 sel, const ml::CVec3& in) {
    if (src == nullptr) return in;
    if (mode == 4) return in;

    ml::CMat34 frame;
    if (mode == 1) {
        ml::CVec3 pos = CamEvtCalcAimPoint(src);
        frame.setRotY(src->getRotY());
        frame.replaceTranslation(pos);
    } else if (mode == 2) {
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
        ml::CVec3 mid = (srcAim + otherAim) * 0.5f;
        ml::CVec3 diff = *other->getPosVector() - *src->getPosVector();
        frame.setRotY(diff.getYaw());
        if (sel == 1) {
            mid = srcAim;
        } else if (sel == 2) {
            mid = otherAim;
        }
        frame.replaceTranslation(mid);
    }
    frame.invertRigid();
    return frame * in;
}

// Maps an (action, parameter) pair to a campaign-state id; default 5.
int CamEvtMapActionToCampaign(int action, int param) {
    int result = 5;
    if (action == 1 && param == 1) {
        result = 1;
    } else if (action == 2 && param == 2) {
        result = 2;
    } else if (action == 3 && param == 3) {
        result = 3;
    } else if (action == 1 && param == 2) {
        result = 5;
    } else if (action == 2 && param == 1) {
        result = 6;
    } else if (action == 3) {
        result = 3;
    } else if (action == 4) {
        result = 4;
    }
    return result;
}

// Switch to a camera of type `first` following `second`: create the camera of its slot if the slot is
// empty, store the outgoing camera's pose, and mark only the new slot as current. A follow camera starts
// from the outgoing pose; a battle event is set up from `sixth`, or from table row `fifth`, and falls
// back to the follow camera when that fails.
cf::CfCam* CfCamEventManager::createSlotCam(u32 first, cf::CfObject* second, int third, int fourth,
                               u32 fifth, CfCamDataTable* sixth, int seventh) {
    CfCamEventManager* mgr = cfCamEventManagerPtr;
    if (mgr == 0) return 0;

    cf::CfCam* cur = mgr->slots[mgr->mSlotIndex];
    int idx = mgr->classId(first);
    s16 oldState = cfCamEventManagerPtr->getSlotIndex();

    // Keep the pose of the camera that ends.
    if (first == 0) {
        if (oldState != 0) CamEvtReadPose(&cfCamEventManagerPtr->mPose, cur);
    } else {
        CamEvtReadPose(&cfCamEventManagerPtr->mPose, cur);
    }

    // Make the slot's camera again unless the current one is already of this kind.
    CfCamEventManager* g = cfCamEventManagerPtr;
    if (!(g->mSlotIndex == idx && g->slots[idx] != 0)) {
        if (g->slots[idx] == 0) {
            g->stopTracks();
            CfCamEventManager* g2 = cfCamEventManagerPtr;
            if (g2->slots[idx] != 0) g2->releaseSlot(idx);
            g2->mKeyLookatPos = 0;
            CScnItemCamera* pose = cf::CfRes::getScene()->findCamera(0);
            switch (idx) {
            case 0:
                g2->slots[idx] = cf::CfCamFollow::create(second, pose);
                break;
            case 2:
                g2->slots[idx] = cf::CfCamEvent::create(second, pose);
                break;
            case 1:
                g2->slots[idx] = cf::CfCamEvent::create(second, pose);
                break;
            }
        }
        cfCamEventManagerPtr->mSlotIndex = (s16)idx;
    }

    // Deselect every slot, then select the new one.
    {
        cfCamEventManagerPtr->deselectSlots();
        cfCamEventManagerPtr->slots[idx]->setFlag(0x80000000, 1);
    }

    if (cur != 0) {
        cfCamEventManagerPtr->mResetPending = 0;
        if (idx == 0) {
            cf::CfCam* s0 =
                cfCamEventManagerPtr->slots[idx];
            if (s0 != 0) {
                s0->setTarget(second);
            }
            // Start the new camera from the pose of the old one, either blended or held.
            if (third != 0) {
                static_cast<cf::CfCamFollow*>(cfCamEventManagerPtr->slots[idx])->startTransition(
                    cur->getCamPos(), cur->getCamLookat(), cur->getFov(), 0, third, seventh);
            } else {
                static_cast<cf::CfCamFollow*>(cfCamEventManagerPtr->slots[idx])->startTransition(
                    cur->getCamPos(), cur->getCamLookat(), cur->getFov(), fourth, third, 0);
            }
        } else if (idx == 1) {
            int result;
            if (sixth != 0) {
                CfCamDataTable tbl;

                tbl = *sixth;

                cf::CfObject* player = CamEvtFindTarget(second);

                int c1 = CamEvtMapActionToCampaign(sixth->mStartPosType, sixth->mStartLookType);
                int c2 = CamEvtMapActionToCampaign(sixth->mEndPosType, sixth->mEndLookType);
                tbl.sPos = CamEvtBlendSlotVecs(second, player, c1, sixth->mStartPosType, sixth->sPos);
                tbl.sLook = CamEvtBlendSlotVecs(second, player, c1, sixth->mStartLookType, sixth->sLook);
                tbl.ePos = CamEvtBlendSlotVecs(second, player, c2, sixth->mEndPosType, sixth->ePos);
                tbl.eLook = CamEvtBlendSlotVecs(second, player, c2, sixth->mEndLookType, sixth->eLook);
                result = cfCamEventManagerPtr->setupFollowCam(first, second, &tbl);
            } else {
                result = cfCamEventManagerPtr->buildFollowState(first, second, fifth);
            }
            if (result == 0 && oldState != idx) {
                cfCamEventManagerPtr->slots[idx]->clearFlag(0x80000000);
                cfCamEventManagerPtr->slots[0]->setFlag(0x80000000, 1);
                cfCamEventManagerPtr->mSlotIndex = 0;
                idx = 0;
                first = 0;
            }
        }
    }

    cfCamEventManagerPtr->mCamType = (s16)first;
    return cfCamEventManagerPtr->slots[idx];
}

cf::CfCam* CfCamEventManager::releaseThenFire(u32 idx, cf::CfObject* target) {
    releaseMappedSlot(idx);
    return createSlotCam(idx, target, 0, 0, 0, 0, 0);
}

// Begin a camera of type `first` whose tracks use spline `second`; with `third` it blends in from the
// stored pose over that many frames.
void CfCamEventManager::start(u32 first, u32 second, u32 third, u32 fourth, cf::CfObject* target) {
    cf::CfGameManager::setCameraMode(first);
    resetTracks(first, second);
    mFollowTarget = target;
    cf::CfCam* gm = cf::CfGameManager::getCamera();
    if (third != 0 && gm != 0) {
        pushPose(0, fourth, &mPose, 0);
        mKeyTimeOffset = (u16)third;
    }
}

// Append a key to the three tracks, in the form the camera type stores: position and angles in degrees
// for the direction camera (9); target and position, or target and angles/distance, for the cameras
// relative to a target (8, 10); either form for battle events, by the event's move type.
void CfCamEventManager::pushCamEntry(u16 frame, const ml::CVec3& pos, const ml::CVec3& target, f32 fov, int kind,
                                     int mark) {
    u16 time = frame + mKeyTimeOffset;
    if (fov <= ml::epsilon)
        mFlags |= 0x10000;

    if (mCamType == 9) {
        // Direction camera: the second vector holds angles in degrees.
        ml::CVec3 angle;
        angle.x = ml::math::degToRad(target.x);
        angle.y = ml::math::degToRad(target.y);
        angle.z = ml::math::degToRad(target.z);
        wrapAnglesPi(&angle);
        addKey(TRACK_POS, pos, time, kind, mark);
        addKey(TRACK_ROT, angle, time, kind, mark);
        addKey(TRACK_FOV, ml::CVec3(fov, 0.0f, 0.0f), time, kind, 0);
    } else if (mCamType == 8) {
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
    } else if (mCamType == 10) {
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
        CamEvtCalcKeys(&key0, &key1, &pos, &target, cfCamEventDataTable.mCamMove);
        addKey(TRACK_POS, key0, time, kind, mark);
        addKey(TRACK_ROT, key1, time, kind, mark);
        addKey(TRACK_FOV, ml::CVec3(fov, 0.0f, 0.0f), time, kind, mark);
    }
}

// Append `pose` as a key, in the form the camera type stores: the direction in degrees (9), relative to
// the target's position (8) or frame (10), or the pose itself for battle events.
void CfCamEventManager::pushPose(u16 frame, int kind, CamEventPose* pose, int mark) {
    if (mCamType == 9) {
        ml::CVec3 angle;
        angle.x = ml::math::radToDeg(pose->dir.x);
        angle.y = ml::math::radToDeg(pose->dir.y);
        angle.z = ml::math::radToDeg(pose->dir.z);
        pushCamEntry(frame, pose->pos, angle, pose->fov, kind, 0);
    } else if (mCamType == 8) {
        ml::CVec3 pos(pose->pos);
        ml::CVec3 lookat(pose->lookat);
        if (mFollowTarget != 0) {
            ml::CVec3* origin = mFollowTarget->getPosVector();
            nw4r::math::VEC3Sub(pos, pos, *origin);
            nw4r::math::VEC3Sub(lookat, lookat, *origin);
        }
        pushCamEntry(frame, pos, lookat, pose->fov, kind, 0);
    } else if (mCamType == 10) {
        ml::CVec3 pos(pose->pos);
        ml::CVec3 lookat(pose->lookat);
        if (mFollowTarget != 0) {
            mFollowTarget->xformAimPairInv(&pos, &lookat);
        }
        pushCamEntry(frame, pos, lookat, pose->fov, kind, 0);
    } else if (isBattleType()) {
        pushCamEntry(frame, pose->pos, pose->lookat, pose->fov, kind, mark);
    }
}

// Start the three tracks. Only an orbit track's second key vector holds
// angles, so only that one has its yaw unwrapped.
void CfCamEventManager::startTracks() {
    getTrack(TRACK_POS)->start(false);
    if (isBattleType()) {
        getTrack(TRACK_ROT)->start(cfCamEventDataTable.mCamMove != 0);
    } else if (mKeyLookatPos != 0) {
        getTrack(TRACK_ROT)->start(false);
    } else {
        getTrack(TRACK_ROT)->start(true);
    }

    if (mFlags & 0x10000) {
        tracks[TRACK_FOV].flag_active = 0;
    } else {
        getTrack(TRACK_FOV)->start(false);
    }
}

bool CfCamEventManager::isTrackActive() {
    CfCamEventTrack* p = &tracks[TRACK_POS];
    for (int i = 0; i < 3; i++) {
        if (p->flag_active != 0) return true;
        p++;
    }
    return false;
}

// Per-frame cam-event update: advance the three tracks and hand the current
// keys to the event camera. Type 8 is the lookat camera, 9 the direction
// camera and 10 the target camera. Returns whether a track reached a key.
int CfCamEventManager::updateTracks() {
    bool hasFov;
    cf::CfCamEvent* cam = dynamic_cast<cf::CfCamEvent*>(cf::CfGameManager::getCamera());
    if (cam == nullptr) return 0;
    if (cam->testFlag(0x04000000)) return 0;
    if (cf::CfRes::getScene()->getFrameDelta() <= 0.0f) return 0;

    int result = 0;
    if (tracks[TRACK_POS].isActive()) {
        CfCamEventTrack& fov = tracks[TRACK_FOV];
        hasFov = fov.flag_active != 0;
        if (isBattleType()) {
            result = advanceBusy();
        } else {
            tracks[TRACK_POS].advance(0);
            CfCamEventTrack* rot = getTrack(TRACK_ROT);
            rot->advance(0);
            fov.advance(0);
            bool rotDone = rot->isFinished();
            bool posDone = tracks[TRACK_POS].isFinished();
            result = (posDone | rotDone) != 0;

            if (mCamType == 9) {
                ml::CVec3 angle(rot->base);
                wrapAnglesPi(&angle);
                cam->setPos(&tracks[TRACK_POS].base);
                cam->setDir(&angle);
            } else if (mCamType == 8) {
                if (mKeyLookatPos != 0) {
                    ml::CVec3 at(tracks[TRACK_POS].base);
                    ml::CVec3 eye(rot->base);
                    cam->setPos(&eye);
                    cam->setLookat(&at);
                } else {
                    ml::CVec3 at(tracks[TRACK_POS].base);
                    ml::CVec3 angle(rot->base);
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
                    if (mFollowTarget != nullptr) {
                        ml::CVec3* ofs = mFollowTarget->getPosVector();
                        nw4r::math::VEC3Add(eye, eye, *ofs);
                        nw4r::math::VEC3Add(at, at, *ofs);
                    }
                    cam->setPos(&eye);
                    cam->setLookat(&at);
                }
            } else if (mCamType == 10) {
                ml::CVec3 at(tracks[TRACK_POS].base);
                ml::CVec3 angle(rot->base);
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
                if (mFollowTarget != nullptr) {
                    cam->setPosOfs(mFollowTarget, &eye, 0);
                    cam->setLookatOfs(mFollowTarget, &at, 0);
                } else {
                    cam->setPos(&eye);
                    cam->setLookat(&at);
                }
            }

            if (hasFov) {
                cam->setFov(tracks[TRACK_FOV].base.x);
            }
        }
    } else if (isBattleType()) {
        if (mCamAttr & 1) {
            advanceBusy();
        }
    } else if (mResetPending) {
        cf::CfGameManager::createFollowCamera(0, 0, mResetFrame);
        mResetPending = false;
    }
    return result;
}


// Battle camera events: refresh the keys from the actors, advance the tracks
// and hand the pose to the event camera.
int CfCamEventManager::advanceBusy() {
    int follow = mCamAttr & 1;
    int ready = advanceEvent();
    if (follow != 0 && ready == 0) return 0;

    tracks[TRACK_POS].advance(follow);
    CfCamEventTrack& rot = tracks[TRACK_ROT];
    rot.advance(follow);
    CfCamEventTrack& fov = tracks[TRACK_FOV];
    fov.advance(follow);

    ml::CVec3 eye;
    ml::CVec3 ofs;
    ml::CVec3 at(tracks[TRACK_POS].base);
    ml::CVec3 angle(rot.base);
    if (cfCamEventDataTable.mCamMove != 0) {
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
        eye = tracks[TRACK_POS].base;
        at = rot.base;
    }

    cf::CfCamEvent* cam = dynamic_cast<cf::CfCamEvent*>(cf::CfGameManager::getCamera());
    cam->setPos(&eye);
    cam->setLookat(&at);
    cam->setFov(fov.base.x);
    return (tracks[TRACK_POS].isFinished() | rot.isFinished()) != 0;
}

// Stop all three shake tables (clear their active flags).
void CfCamEventManager::stopTracks() {
    tracks[TRACK_POS].flag_active = 0;
    tracks[TRACK_ROT].flag_active = 0;
    tracks[TRACK_FOV].flag_active = 0;
}

// Forward shake state to the shared handler if the global cam state is alive.
int CfCamEventManager::forwardShake(FxParams* params, bool flag) {
    CfCamEventManager* g = cfCamEventManagerPtr;
    if (g == 0 || g->mFxList == 0) return 0;
    return g->mFxList->alloc(params, flag);
}

void CfCamEventManager::lookupState(int val) {
    CfCamEventManager* g = cfCamEventManagerPtr;
    if (g == nullptr || g->mFxList == 0) {
        return;
    }
    g->mFxList->clearClampFlags(val);
}

void CfCamEventManager::searchState(int val) {
    CfCamEventManager* g = cfCamEventManagerPtr;
    if (g == nullptr || g->mFxList == 0) {
        return;
    }
    g->mFxList->reset(val);
}

// Start the scripted camera of row `idx` of the gimmick camera table: up to six poses, each with its own
// time and optional shake. A row without a first pose only shakes the camera.
void CfCamEventManager::programEventCam(int idx) {
    if (cfCamEventManagerPtr == 0) return;
    BdatHeader* mgr = ::cf::CfBdat::spCurFldGimCamListFileData;
    if (idx < 1 || idx > (int)CBdat::getMaxRow(mgr)) return;

    // A row with no position or look-at target only shakes the camera.
    bool shakeOnly = (s32)getBdatStringColumnValue(mgr, "pos1X", idx).w == 0 &&
                     (s32)getBdatStringColumnValue(mgr, "pos1Y", idx).w == 0 &&
                     (s32)getBdatStringColumnValue(mgr, "pos1Z", idx).w == 0 &&
                     (s32)getBdatStringColumnValue(mgr, "look1X", idx).w == 0 &&
                     (s32)getBdatStringColumnValue(mgr, "look1Y", idx).w == 0 &&
                     (s32)getBdatStringColumnValue(mgr, "look1Z", idx).w == 0;

    if (shakeOnly) {
        // Seed a single cam-table entry from the deep columns.
        int v = getBdatStringColumnValue(mgr, "shake1Type", idx).b;
        u16 h3c = getBdatStringColumnValue(mgr, "shake1Stime", idx).h;
        u16 h38 = getBdatStringColumnValue(mgr, "shake1Etime", idx).h;
        if (v != 0) CamEvtStartFx(v + 6, h3c, h38);
        return;
    }

    // Program the event-cam mode from column 0x19 (mode 2 forces the flag).
    u32 angle = 0;
    cf::CfGameManager::setCameraMode(8);
    u32 mode = getBdatStringColumnValue(mgr, "cammove", idx).b;
    cfCamEventManagerPtr->mKeyLookatPos = 0;
    if (mode == 2) cfCamEventManagerPtr->mKeyLookatPos = 1;
    cf::CfGameManager::beginCameraKeys(8, mode, 0, 0, 0);

    u8 dynFlag = (getBdatStringColumnValue(mgr, "collision", idx).b != 0);
    cf::CfCam* gm = cf::CfGameManager::getCamera();
    cf::CfCamEvent* casted = dynamic_cast<cf::CfCamEvent*>(gm);
    if (casted != 0)
        casted->mCollision = dynFlag;

    if (getBdatStringColumnValue(mgr, "startCutChange", idx).b == 1) {
        cfCamEventManagerPtr->pushCamPose(0, 1);
        angle = getBdatStringColumnValue(mgr, "startFrame", idx).h;
    }

    // Column names of the current row, built at run time.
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
    ml::FixStr<16> shakeEndCol;

    ml::CVec3 pos;
    ml::CVec3 lookat;
    f32 lift;

    // Walk the six per-frame rows. Loop exits early once row i (>1) has a
    // zero first-column value.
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
        shakeEndCol.format("shake%dEtime", i);

        u16 camTime = getBdatStringColumnValue(mgr, camTimeCol.mString, idx).h;
        int haveNext = 1;
        if (i < 6) {
            // Peek at row i+1's follow column to pick the blend mode.
            camTimeCol.format("cam%dTime", i + 1);
            u16 nextCamTime = getBdatStringColumnValue(mgr, camTimeCol.mString, idx).h;
            haveNext = (nextCamTime == 0);
        }
        if (i > 1 && camTime == 0) break;

        // Position and look-at columns hold hundredths of a unit.
        pos.x = 0.01f * (s32)getBdatStringColumnValue(mgr, posXCol.mString, idx).w;
        pos.y = 0.01f * (s32)getBdatStringColumnValue(mgr, posYCol.mString, idx).w;
        pos.z = 0.01f * (s32)getBdatStringColumnValue(mgr, posZCol.mString, idx).w;
        lookat.x = 0.01f * (s32)getBdatStringColumnValue(mgr, lookXCol.mString, idx).w;
        lookat.y = 0.01f * (s32)getBdatStringColumnValue(mgr, lookYCol.mString, idx).w;
        lookat.z = 0.01f * (s32)getBdatStringColumnValue(mgr, lookZCol.mString, idx).w;
        u8 fov = getBdatStringColumnValue(mgr, fovCol.mString, idx).b;
        lift = (f32)fov;
        int nextMode = 0;
        if (haveNext != 0) nextMode = 4;

        // First frame of mode-1 runs an extra blend at mode 0.
        if (mode == 1 && i == 1) {
            cf::CfGameManager::addCameraKey(angle, &pos, &lookat, lift, 0);
            angle += 1;
        }
        cf::CfGameManager::addCameraKey(angle, &pos, &lookat, lift, nextMode);

        // Optional camera shake: type, start frame inside this row, end time.
        u8 shakeType = getBdatStringColumnValue(mgr, shakeTypeCol.mString, idx).asU8();
        u16 shakeStart = getBdatStringColumnValue(mgr, shakeStartCol.mString, idx).h;
        u16 shakeEnd = getBdatStringColumnValue(mgr, shakeEndCol.mString, idx).h;
        u16 shakeFrame = angle + shakeStart;
        if (shakeType != 0) CamEvtStartFx(shakeType + 6, shakeFrame, shakeEnd);
        angle += camTime;
    }

    // Tail: program the final blend from the last row's values.
    u8 col1c5 = getBdatStringColumnValue(mgr, "endCutChange", idx).b;
    cfCamEventManagerPtr->mEndCutChange = (col1c5 != 0);
    cfCamEventManagerPtr->mResetFrame = getBdatStringColumnValue(mgr, "resetFrame", idx).h;
    cfCamEventManagerPtr->mResetPending = 1;
    if (cfCamEventManagerPtr->mEndCutChange != 0 && cfCamEventManagerPtr->mResetFrame != 0) {
        cf::CfGameManager::addCameraKey(angle, &pos, &lookat, lift, 4);
        angle += cfCamEventManagerPtr->mResetFrame;
        cfCamEventManagerPtr->pushCamPose(angle, 4);
    } else {
        cf::CfGameManager::addCameraKey(angle, &pos, &lookat, lift, 0);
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
void CfCamEventManager::updateSlots() {
    if (mSlotIndex == 1 && slots[0] != 0) {
        slots[0]->frameDriver();
    }

    if (slots[mSlotIndex] == 0) return;

    bool ending = isResetPending();
    int isCut = updateTracks();
    if (isCut != 0 && mSlotIndex == 2 && !ending) {
        const ml::CMat34& mat = slots[mSlotIndex]->mCamera->mTransform.mLocalMat;
        ml::CMat34 before = mat;
        slots[mSlotIndex]->frameDriver();
        ml::CMat34 after = mat;
        f32 cosX = ml::CVec3::dot(before.getRow(0), after.getRow(0));
        f32 cosY = ml::CVec3::dot(before.getRow(1), after.getRow(1));
        if (ml::math::acos(cosX) <= ml::math::degToRad(5.0f) &&
            ml::math::acos(cosY) <= ml::math::degToRad(5.0f)) {
            isCut = 0;
        }
    } else {
        slots[mSlotIndex]->frameDriver();
    }

    if (isCut != 0) {
        cf::CfGameManager::cleanupMapEffects();
        cf::CfMapEffectManager::setStepIntervals(10.0f, 1.0f);
    }

    if (mFxList != 0) {
        mFxList->update();
        mFxList->apply(slots[mSlotIndex]->mCamera);
    }
}


