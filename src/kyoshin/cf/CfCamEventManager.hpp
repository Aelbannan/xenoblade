#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"

#include "kyoshin/cf/CfCamBase.hpp"
class CScnItemCamera;
namespace cf { class CfObjectActor; class CfObject; }

// name-guess: what an offset of a battle camera is measured from, columns "s_ofspostype" and the like.
enum CamOrigin {
    CAM_ORIGIN_SOURCE = 1, // the actor the event is about
    CAM_ORIGIN_OTHER = 2, // its target
    CAM_ORIGIN_MIDDLE = 3, // the middle of both
    CAM_ORIGIN_WORLD = 4 // it is a world point already
};

// One row of the camera table, with the columns named at the members.
struct CfCamDataRow {
    u16 mCamMove; // 0x00 cammove
    u16 mCamAttr; // 0x02 camATR
    u16 mColType; // 0x04 coltype
    u16 mTime; // 0x06 time
    u16 mPath; // 0x08 path: CamKeyWave from the start to the end pose
    u16 mStartPosType; // 0x0A s_ofspostype: CamOrigin
    u16 mStartLookType; // 0x0C s_ofslooktype
    u16 mEndPosType; // 0x0E e_ofspostype
    u16 mEndLookType; // 0x10 e_ofslooktype
    f32 mStartFov; // 0x14 - s_fov
    f32 mEndFov;   // 0x18 - e_fov
    ml::CVec3 mStartPos;    // 0x1C - s_posx/y/z columns (x0.01)
    ml::CVec3 mStartLook;   // 0x28 - s_lookx/y/z
    ml::CVec3 mEndPos;    // 0x34 - e_posx/y/z
    ml::CVec3 mEndLook;   // 0x40 - e_lookx/y/z
};

// Camera pose: what the event tracks are keyed with.
struct CamEventPose {
    // Takes over the pose of a camera.
    void read(cf::CfCam* cam);

    ml::CVec3 pos;     // +0x00
    ml::CVec3 lookat;  // +0x0C
    ml::CVec3 dir;     // +0x18 - angles
    f32 fov;           // +0x24
};

// Actor an event is about.
struct CamEventActor {
    void set(cf::CfObject* object);

    cf::CfObject* mObject;  // +0x00
    u32 mId;                // +0x04 - its actor id
    ml::CVec3 mAim;         // +0x08 - its aim point
};

// name-guess: kind of a camera key, how the way to the next key is spread over the time. Others: evenly.
enum CamKeyWave {
    WAVE_EASE_IN = 1,
    WAVE_EASE_IN_OUT = 2,
    WAVE_EASE_OUT_IN = 3,
    WAVE_EASE_OUT = 4
};

// Key of a track.
struct CfCamEventElem {
    ml::CVec3 pos; // +0x00 - key value; for angles y is the yaw
    u16 time;        // +0x0C - in frames
    u16 kind;         // +0x0E - CamKeyWave
    u16 mark;         // +0x10 - not 0: updateBattleKeys works this key and the next ones out anew
};

// One key track (0x178): up to 16 keys, and `value`, interpolated between them.
struct CfCamEventTrack {
    int advance(int mode);

    CfCamEventTrack() : active(0), keyReached(0), count(0), index(0) {}

    bool isActive() const { return active; }
    bool isKeyReached() const { return keyReached != 0; }

    void reset(u16 method);
    void addKey(const ml::CVec3& pos, u16 time, u16 kind, u16 mark);
    void unwrapYaw();
    CfCamEventElem& getElem(int idx) { return elems[idx]; }
    u16 getKind(u32 idx) const { return elems[idx].kind; }
    ml::CVec3* getPos(int idx) { return &elems[idx].pos; }
    int getCount() const { return count; }
    void start(bool isAngle);

    CfCamEventElem elems[16];    // +0x000
    u8  pad_140[0x154 - 0x140];  // +0x140
    ml::CVec3 value;              // +0x154 - interpolated
    s16 splineMethod;            // +0x160 - 0 / 2 = lerp, 1 = Catmull-Rom (read with lha)
    u8  active;             // +0x162
    u8  isAngleTrack;               // +0x163 - the keys are angles
    u8  keyReached;             // +0x164 - a key was reached in this frame
    u8  pad_165;                 // +0x165
    s16 count;                   // +0x166 - element count
    s16 index;                   // +0x168 - current element index
    f32 field_0x16C;             // +0x16C
    f32 time;                     // +0x170 - in frames, since the first key
    f32 end;                     // +0x174 - time of the last key
};

class CfCamEventManager;
extern CfCamEventManager* cfCamEventManagerPtr;

struct CamShakeList;
struct CamShakeParams;

// Runs the cameras of battle events: which camera is active, the key tracks it follows and the camera shakes.
// Owned by cf::CfGameManager. name-guess: members named by use.
class CfCamEventManager {
public:
    enum Track { TRACK_POS, TRACK_ROT, TRACK_FOV };

    // name-guess: index into slots, see getSlotOfType.
    enum CamSlot {
        SLOT_FOLLOW = 0,
        SLOT_EVENT = 1, // battle events
        SLOT_LOOKAT = 2 // lookat, direction and target cameras
    };

    CfCamEventManager();
    ~CfCamEventManager();

    static CfCamEventManager* getInstance() { return cfCamEventManagerPtr; }
    s16 getSlotIndex() { return mSlotIndex; }
    cf::CfCam* getSlot(u32 slot);
    cf::CfCam* getFollowCam() { return getSlot(SLOT_FOLLOW); }
    void stopTracks();
    void releaseAllSlots();
    void resetTracks(int type, u16 method);
    void setActors(cf::CfObject* source, cf::CfObject* other);
    void addKey(Track track, const ml::CVec3& pos, u16 time, u16 kind, u16 mark) {
        getTrack(track)->addKey(pos, time, kind, mark);
    }
    void pushCamPose(u16 frame, int kind);
    void releaseSlot(int slot);
    void releaseSlotOfType(u32 type);
    CfCamEventTrack* getTrack(int track) { return &tracks[track]; }
    // Clear the flag of the current camera in every slot.
    void deselectSlots() {
        for (int i = 0; i < 3; i++) {
            if (slots[i] != nullptr) slots[i]->clearFlag(cf::CfCam::CAM_ACTIVE_SLOT);
        }
    }
    // name-guess: bits of mCamAttr, column camATR.
    enum CamAttr {
        CAM_ATTR_TRACK_ACTORS = 0x1, // the poses are worked out anew in every frame, also after the last key
        CAM_ATTR_LEVEL = 0x2, // looks at a point of its own height
        CAM_ATTR_FROM_POSE = 0x4, // starts from mPose
        CAM_ATTR_TRACK_END = 0x8, // the end pose is worked out anew while the event runs
        CAM_ATTR_NO_MIRROR = 0x10,
        CAM_ATTR_FROM_FOLLOW_CAM = 0x20, // starts from the pose of the follow camera
        CAM_ATTR_TO_FOLLOW_CAM = 0x40, // ends on the pose of the follow camera
        CAM_ATTR_MIRRORED = 0x10000 // not in the table: the start pose lies on the other side of the actors
    };

    // name-guess: bits of mFlags.
    enum EventFlag {
        EVENT_NO_FOV = 0x10000 // a key without field of view: that track does not run
    };

    bool testAttr(u32 flag) const { return (mCamAttr & flag) != 0; }
    int getSlotOfType(int type);
    void copyFrom(CScnItemCamera* src);
    int updateBattleKeys();
    int pickCameraRow(int camType, cf::CfObjectActor* src, cf::CfObjectActor* other, u32* outListRow, u32* outDataRow);
    int setupBattleCam(int camType, cf::CfObject* srcObject, CfCamDataRow* cam);
    int startBattleCam(int camType, cf::CfObject* srcObject, u32 rowOverride);
    cf::CfCam* restartCamera(u32 type, cf::CfObject* target);
    void start(u32 type, u32 method, u32 blendFrames, u32 kind, cf::CfObject* target);
    void pushPose(u16 frame, int kind, CamEventPose* pose, int mark);
    void pushKey(u16 frame, const ml::CVec3& pos, const ml::CVec3& target, f32 fov, int kind, int mark);
    void startTracks();
    bool isTrackActive();
    ml::CVec3 adjustOffset(const ml::CVec3& offset, const ml::CVec3& extent);
    int updateTracks();
    int updateBattleTracks();
    void update();

    static bool isBattleType();
    static bool isFollowType();
    static cf::CfCam* switchCamera(u32 type, cf::CfObject* target, int blend, int behindTarget, u32 row,
                                   CfCamDataRow* cam, int blendFrames);
    // Returns the id of the shake. hold: it goes on until endShake.
    static int startShake(CamShakeParams* params, bool hold);
    static void endShake(int shakeId); // lets it fade out
    static void stopShake(int shakeId); // at once
    static void playGimmickCam(int row);
    static bool isResetPending();

    cf::CfCam* slots[3];  // 0x00 - by CamSlot
    CamEventActor mSource;        // 0x0C - actor the event is about
    CamEventActor mOther;       // 0x20 - its target
    cf::CfObject* mAnchor; // 0x34 - the keys are relative to it
    CamShakeList* mShakeList; // 0x38 camera shake entries
    s16 mSlotIndex; // 0x3C CamSlot of the current camera
    s16 mCamType; // 0x3E type of the current camera
    u16 mKeyTimeOffset; // 0x40 added to the time of every new key
    u8  mEndCutChange; // 0x42 column endCutChange
    u8  pad_43;         // 0x43
    u16 mResetFrame; // 0x44 column resetFrame: frames of the blend back
    bool mResetPending; // 0x46 go back to the follow camera after the event
    u8  mKeyLookatPos; // 0x47 keys hold the look-at position instead of angles
    u32 mCamAttr; // 0x48 CamAttr, column camATR of the camera table
    u32 mColType; // 0x4C column coltype of the camera table
    u32 mFlags; // 0x50 EventFlag
    CamEventPose mPose;       // 0x54 - outgoing pose, start of a blend
    CfCamEventTrack tracks[3];  // 0x7C - position, rotation (or look-at point) and field of view
};
