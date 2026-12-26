#pragma once

#include <types.h>
#include <monolib/math/CVec3.hpp>
#include <monolib/math/CMat34.hpp>
#include <monolib/util/flagword.hpp>

// The base of the cameras, for files that can not include CfCam.hpp.

class CScnItemCamera;
struct CPad;
namespace nw4r { namespace math { struct VEC3; } }

namespace cf {

class CfObject;
class CfObjectMove;

// Flags of a camera. A class of its own, as its assignment is a function that is called.
struct CfCamFlags {
    CfCamFlags() : mBits(0) {}
    CfCamFlags& operator=(const CfCamFlags& other) {
        mBits = other.mBits;
        return *this;
    }

    u32 mBits;
};

// Base of the cameras.
class CfCam {
public:
    // name-guess: kinds of cameras. Those from BATTLE_FIRST to BATTLE_LAST are the shots of a battle, column "camType".
    enum CamType {
        TYPE_FOLLOW = 0, // jumps with its target
        TYPE_FOLLOW_SMOOTH = 1,
        TYPE_LOOKAT = 8, // see CfCamLookatIntf
        TYPE_DIRECTION = 9, // see CfCamDirectionIntf
        TYPE_TARGET = 10, // see CfCamTargetIntf
        TYPE_BATTLE_FIRST = 0x10,
        TYPE_BATTLE_LAST = 0x2B
    };

    CfCam(CScnItemCamera* camera) { mCamera = camera; }
    virtual ~CfCam() {}                                          // 0x08
    virtual void resetView(int toDefault) = 0;                     // 0x0C
    virtual ml::CVec3* getCamPos() = 0;                       // 0x10
    virtual void setPos(const ml::CVec3* pos) = 0;               // 0x14
    virtual void updateFollowPos(const ml::CVec3* angles, float f) = 0;        // 0x18
    virtual ml::CVec3* getDir();                                 // 0x1C
    // No argument: the callers set none (CfCamEventManager::update).
    virtual void update() = 0;                              // 0x20
    virtual void postUpdate() = 0;                               // 0x24
    virtual void resetConsts() = 0;                           // 0x28
    virtual void setLookatSrc(const ml::CVec3* src) = 0;         // 0x2C
    virtual ml::CVec3* getLookatSrc() { return &mLookatSrc; }    // 0x30
    virtual ml::CVec3* getCamLookat() = 0;                       // 0x34
    virtual void resetLookat(const ml::CVec3* src) = 0;      // 0x38
    virtual void setFov(float fov) = 0;                          // 0x3C
    virtual void setType(int type) { mType = type; }             // 0x40
    virtual bool isEventCam() { return false; }                  // 0x44
    virtual void copyCamState(CfCam* src) = 0;                   // 0x48
    virtual void setDir(const ml::CVec3* dir) {}                 // 0x4C
    virtual void setRotX(f32 rot) {}                             // 0x50
    virtual void setRotY(f32 rot) {}                             // 0x54
    virtual float getFov() = 0;                                  // 0x58
    virtual void setTarget(CfObject* target) = 0;                // 0x5C
    virtual CfObject* getTarget() = 0;                           // 0x60
    virtual void setLookat(const ml::CVec3* lookat) {}           // 0x64
    virtual void setPosOfs(CfObject* src, ml::CVec3* pos, int sel) {}    // 0x68
    virtual void setLookatOfs(CfObject* src, ml::CVec3* pos, int sel) {} // 0x6C

    // name-guess: bits of mFlags, named by what CfCam.cpp does with them.
    enum CamFlag {
        CAM_NO_PAD_X = 0x1, // the pad does not turn it
        CAM_NO_PAD_Y = 0x2, // the pad does not tilt it
        CAM_INVERT_X = 0x4,
        CAM_INVERT_Y = 0x8,
        CAM_AIM = 0x10, // looks at mLookatSrc, the target of the player
        CAM_TURN_BEHIND = 0x20, // asks for a turn to the back of the character
        CAM_JUMP_TO_TARGET = 0x40, // takes the position of its target at once
        CAM_KEEP_DIRECTION = 0x100, // does not follow the back of the character, pad not read
        CAM_TURNING = 0x200,
        CAM_BLEND_DISTANCE = 0x400, // the distance changes during a turn
        CAM_TRANSITION = 0x800, // moves over from another view
        CAM_PITCH_FADING = 0x1000,
        CAM_CLIMB_STARTED = 0x2000,
        CAM_TARGET_LOCK = 0x4000,
        CAM_TURN_BY_BUTTON = 0x8000, // the camera button was used
        CAM_SLOPE_PITCH = 0x10000,
        CAM_SLOPE_OFF = 0x40000,
        CAM_EYE_COLLIDED = 0x80000, // the eye was moved off a wall or an object; never tested
        CAM_PAD_FREE_LATELY = 0x100000, // like CAM_PAD_FREE, but stays on until the target moves
        CAM_TALL_TARGET = 0x400000,
        CAM_PITCH_RETURNING = 0x800000, // back to mSavedPitch after a target lock, without zoom and tilt
        CAM_PAD_FREE = 0x1000000, // the pad may turn and tilt it
        CAM_EVENT_DRIVEN = 0x4000000, // CREvtCamera moves it
        CAM_REMOTE_PAD = 0x8000000, // reads CDeviceRemotePad
        CAM_RESET_VIEW = 0x10000000, // asks for the turn the camera button makes
        CAM_RESET_PITCH = 0x20000000, // asks for the default height and pitch
        CAM_ACTIVE_SLOT = 0x80000000 // its view goes to the scene camera
    };

    void setFlag(u32 mask, int on);
    void clearFlag(int mask);
    bool testFlag(int mask) { return (mFlags.mBits & mask) != 0; }
    int keepsDirection();
    bool isPadFree();
    void nopVirtFloat(float f);
    u32 getType() { return mType; }
    // name-guess: the next functions.
    bool isTurning() { return (mFlags.mBits & CAM_TURNING) != 0; }
    bool isPitchFading() { return (mFlags.mBits & CAM_PITCH_FADING) != 0; }
    bool isActiveSlot() { return (mFlags.mBits & CAM_ACTIVE_SLOT) != 0; } // its view goes to the scene camera
    void setTurning() { mFlags.mBits |= CAM_TURNING; }
    void endTurn() { mFlags.mBits &= ~(CAM_TURNING | CAM_PITCH_FADING); }

    static void reloadDefaults(int heightType, int resetAngles);
    static void loadTurnSpeeds();
    static void loadZoomSpeed();
    static void initCamConsts(int heightType, int resetAngles);
    static void getFollowDistance(ml::CVec3* angles, f32* distance);
    static void storeFollowDistance(const ml::CVec3* angles, f32 distance);
    static void seedFollowDistance();
    static void syncFollowDistance();

    CfCamFlags mFlags;        // 0x04
    u32 mType;                // 0x08 CamType
    CScnItemCamera* mCamera;  // 0x0C scene camera (ctor arg)
    ml::CVec3 mLookatSrc;     // 0x10
};

// Camera that follows an object.
struct CfCamSaveState;

// The last N positions.
template <typename T, int N> class CfCamHistory {
public:
    CfCamHistory() {}
    T& operator[](int index) { return mItems[index]; }
    int size() const { return N; }

private:
    T mItems[N];
};

class CfCamFollow : public CfCam {
public:
    // name-guess: bits of mFollowFlags, named by where updateFollowFlags and the others get them.
    enum FollowFlag {
        FOLLOW_JUMP_GIMMICK = 0x1,
        FOLLOW_FALLING = 0x2,
        FOLLOW_GROUNDED = 0x4,
        FOLLOW_ON_VOLUME = 0x8,
        FOLLOW_JUMPING = 0x10,
        FOLLOW_FLAGGED_FLOOR = 0x20, // MOVE_FLAGGED_FLOOR; never tested
        FOLLOW_IN_WATER = 0x40,
        FOLLOW_ON_GROUND = 0x80, // ANIM_ON_GROUND
        FOLLOW_STANDS_STILL = 0x100,
        FOLLOW_HIT_WALL = 0x200,
        FOLLOW_CLIMBING = 0x400,
        FOLLOW_CLIMBING_ON = 0x800,
        FOLLOW_CLIMBING_OFF = 0x1000,
        FOLLOW_MOTION_POS = 0x2000, // mMotionPos is followed
        FOLLOW_WATER_AT_EYE = 0x4000,
        FOLLOW_ENTERED_WATER = 0x8000, // never tested
        FOLLOW_SUBMERGED = 0x10000,
        FOLLOW_LOOKAT_RAISED = 0x20000, // above the water
        FOLLOW_NEAR_WATER = 0x40000,
        FOLLOW_MOVED_LATELY = 0x80000,
        FOLLOW_PUSHED = 0x100000,
        FOLLOW_STATE_SAVED = 0x200000,
        FOLLOW_CLIMB_NOTED = 0x400000, // until the climb is over
        FOLLOW_CLIMB_NO_START = 0x800000, // the climb began without the motion of climbing on
        FOLLOW_FACES_CAMERA = 0x4000000,
        FOLLOW_CROSSES_WATER = 0x8000000,
        FOLLOW_LIFTED = 0x20000000 // mLiftOffset is in use for a tall target
    };

    CfCamFollow(CfObject* target, CScnItemCamera* camera);
    static CfCamFollow* create(CfObject* target, CScnItemCamera* camera);
    // Test of the state flags of the followed object.
    bool testFollowFlag(int mask) { return (mFollowFlags.mBits & mask) != 0; }
    // Save the active follow camera's state into dst (the shared backup when
    // null) / restore it from src; both act on CfCamEventManager's active cam.
    static void saveFollowState(CfCamSaveState* dst);
    static void restoreFollowState(CfCamSaveState* src);
    bool isClassicPad();
    void getTallTargetAngles(const ml::CVec3* lookat, float* outPitch, float* outYaw, int isAbsolute, float distance);
    void getBattleAngles(const ml::CVec3* lookat, float* outPitch, float* outYaw, int isAbsolute, float distance);

    // name-guess: the members below are named by what the update functions of CfCam.cpp do with them.
    ml::CVec3 mCamPos; // 0x1C position given to the scene camera
    ml::CVec3 mEye; // 0x28 eye position
    ml::CVec3 mSmoothEye; // 0x34 eye position after smoothing and collision
    ml::CVec3 mCamLookat; // 0x40 look-at position of the last frame
    ml::CVec3 mBlendLookat; // 0x4C look-at position blended from the history
    ml::CVec3 mLastSource; // 0x58 position of the target in the last frame
    ml::CVec3 mLastAim; // 0x64 look-at position used for the last collision test
    CfCamHistory<ml::CVec3, 16> mHistory; // 0x70 last positions of the target
    ml::CMat34 mCameraMtx; // 0x130 copy of the scene camera's local matrix
    CScnItemCamera* mScnCamera; // 0x160 scene camera (ctor argument)
    CfObject* mTargetObj; // 0x164 object the camera follows (ctor argument)
    ml::CVec3 mStartRot; // 0x168 angles at the start of a turn or transition
    ml::CVec3 mEndRot; // 0x174 angles at its end
    ml::CVec3 mAngles; // 0x180 current pitch (x) and yaw (y)
    ml::CVec3 mSourceMove; // 0x18C movement of the target since the last frame
    ml::CVec3 mStartLookat; // 0x198 look-at position at the start of a transition
    ml::CVec3 mNodePos; // 0x1A4 position of the movement node
    ml::CVec3 mNodeOffset; // 0x1B0 from the target to its movement node
    ml::CVec3 mMotionPos; // 0x1BC position to follow while a motion moves the target
    ml::CVec3 mLiftOffset; // 0x1C8 offset toward a tall enemy
    ml::CFlags<u32> mFollowFlags; // 0x1D4 state of the target, see updateFollowFlags
    ml::CFlags<u16> unk1D8; // 0x1D8 only copied
    u8 pad_1DA[0x1DC - 0x1DA];
    f32 mHeightOfs; // 0x1DC raised while the target falls
    f32 mFov; // 0x1E0 field of view
    f32 mYawInput; // 0x1E4 smoothed input of the pad
    f32 mPitchInput; // 0x1E8 smoothed input of the pad
    f32 mNodeOffsetY; // 0x1EC height mNodeOffset.y goes to
    f32 mAimPitch; // 0x1F0 pitch the target lock turns to
    f32 mAimYaw; // 0x1F4 yaw still to turn
    f32 mSavedPitch; // 0x1F8 pitch before the target lock
    f32 mSavedDistance; // 0x1FC distance before the target lock
    f32 mProgress; // 0x200 0 to 1 over a turn or transition
    f32 mProgressStep; // 0x204 its step per frame
    f32 mStartDistance; // 0x208
    f32 mEndDistance; // 0x20C
    f32 mStartFov; // 0x210
    s32 mTrackCount; // 0x214 frames the camera is turned by hand, up to cfCamTrackFrames
    f32 mDistanceDiff; // 0x218
    f32 mPitchOffset; // 0x21C degrees added by the slope of the ground
    f32 mPitchOffsetRate; // 0x220
    f32 mShakeDelay; // 0x224 frames until the shake starts
    f32 mFollowRate; // 0x228 share of the way to mEye done per frame
    f32 mGroundNormalY; // 0x22C y of the ground normal below the target
    f32 mSmoothNormalY; // 0x230 the same, smoothed
    f32 mPitchReturnStep; // 0x234
    f32 mMoveTimer; // 0x238 positive while the target moved in the last frames
    f32 mDistance; // 0x23C distance chosen by the zoom
    f32 mDistanceLag; // 0x240 added while the target moves
    f32 mEyeDistance; // 0x244 sum of the two
    f32 mCollideTimer; // 0x248 frames after a collision in which the eye follows slowly
    u32 mShakeId; // 0x24C running shake
    s16 mHistoryIndex; // 0x250 newest entry of mHistory
    u16 mClimbTimer; // 0x252 name-guess: 15 when climbing on or off starts; never read
    u16 mZoomWait; // 0x254 frames until the zoom buttons work again
    s16 mPitchReturnCount; // 0x256 steps back to mSavedPitch
    s16 mCliffCount; // 0x258 frames with a cliff edge ahead
    u8 pad_25A[0x25C - 0x25A];

    virtual ~CfCamFollow();                                      // 0x08
    virtual void resetView(int toDefault);                         // 0x0C
    virtual ml::CVec3* getCamPos() { return &mCamPos; }       // 0x10
    virtual void setPos(const ml::CVec3* pos) { mEye = *pos; }   // 0x14
    virtual void updateFollowPos(const ml::CVec3* angles, float f);            // 0x18
    virtual void update();                                  // 0x20
    virtual void postUpdate();                                   // 0x24
    virtual void resetConsts();                               // 0x28
    virtual void setLookatSrc(const ml::CVec3* src);             // 0x2C
    virtual ml::CVec3* getCamLookat() { return &mCamLookat; }    // 0x34
    virtual void resetLookat(const ml::CVec3* src);          // 0x38
    virtual void setFov(float fov);                              // 0x3C
    virtual void copyCamState(CfCam* src);                       // 0x48
    virtual float getFov() { return mFov; }                    // 0x58
    virtual void setTarget(CfObject* target);                    // 0x5C
    virtual CfObject* getTarget() { return mTargetObj; }             // 0x60
    virtual void setPosOfs(CfObject* src, ml::CVec3* pos, int sel); // 0x68
    virtual CPad* getActivePad();                                // 0x70
    virtual int isCamButtonHeld(int button);                        // 0x74

    // name-guess: buttons that move the camera, for isCamButtonHeld.
    enum CamButton {
        CAM_BUTTON_LEFT = 0,
        CAM_BUTTON_RIGHT = 1,
        CAM_BUTTON_UP = 2,
        CAM_BUTTON_DOWN = 3,
        CAM_BUTTON_ZOOM_IN = 4,
        CAM_BUTTON_ZOOM_OUT = 5
    };

    bool trackSlope(ml::CVec3* target);
    bool canTrackSlope();
    void startTurn(ml::CVec3* lookat, int turnIn, int clearPitch, int resetDistance, int behindTarget, int useSaved);
    void resetHistory(const ml::CVec3* src);
    int clampHeading(float* yaw);
    int updateTargetLock(float pitch);
    int readPadInput(ml::CVec3* lookat, float* outYaw, float* outPitch);
    void runTurn(ml::CVec3* lookat);
    void clearFollowFlag(u32 mask) { mFollowFlags.mBits &= ~mask; }
    void blendLookat(float normalY, ml::CVec3* outLookat, ml::CVec3* target, int isJumping);
    void updateCamPitch(const ml::CVec3* lookat, float input);
    void updateMotionPos();
    void updateHeightOfs(int isFalling);
    void getPitchRange(float* outMin, float* outMax);
    void setFollowFlag(u32 mask, int flag) {
        if (flag != 0)
            mFollowFlags.mBits |= mask;
        else
            mFollowFlags.mBits &= ~mask;
    }
    void handleRequests(ml::CVec3* lookat, const ml::CVec3* srcPos);
    void readOptions();
    void updateZoom();
    void updateCamYaw(const ml::CVec3* lookat, float input);
    void updateLiftOffset(ml::CVec3* lookat);
    void runTransition();
    void clearFollowFlags() { mFollowFlags.mBits = 0; }
    void clearFlags() { mFlags.mBits = 0; }
    ml::CVec3 localToWorld(const ml::CVec3& pos);
    void startTransition(const ml::CVec3* eye, const ml::CVec3* lookat, f32 fov, int behindTarget, int blend,
                         int blendFrames);
    void updateFollowFlags(CfObjectMove* object);
    int stopAimAtWall(ml::CVec3* lastAim, ml::CVec3* aim);
    ml::CVec3 getFollowSrc();
    ml::CVec3 getEyeBehindTarget(const ml::CVec3& lookat, int useDefaultPitch);
    ml::CVec3 buildOffset(const ml::CVec3& lookat, const ml::CVec3& angles, float distance);
    ml::CVec3 offsetFromDir(const ml::CVec3& lookat, const ml::CVec3& angles, float distance);
    void smoothEye(ml::CVec3* newEye, const ml::CVec3& lookat);
    void applyToCamera(const ml::CVec3& pos, const ml::CVec3& lookat, int unused, float fov, float roll);
    int liftOverWater(ml::CVec3* eye, ml::CVec3* lastEye, ml::CVec3* newEye);
    int avoidWalls(ml::CVec3* aim, ml::CVec3* newEye, ml::CVec3* lastEye, int inWater);
};

// Saved state of a follow camera: the members of CfCamFollow without the scene camera and the target.
// Filled by CfCamFollow::saveFollowState, replayed by restoreFollowState.
struct CfCamSaveState {
    ml::CVec3  mLookatSrc; // 0x000
    ml::CVec3  mCamPos; // 0x00C
    ml::CVec3  mEye; // 0x018
    ml::CVec3  mSmoothEye; // 0x024
    ml::CVec3  mCamLookat; // 0x030
    ml::CVec3  mBlendLookat; // 0x03C
    ml::CVec3  mLastSource; // 0x048
    CfCamHistory<ml::CVec3, 16> mHistory; // 0x054
    ml::CVec3  mStartRot; // 0x114
    ml::CVec3  mEndRot; // 0x120
    ml::CVec3  mAngles; // 0x12C
    ml::CVec3  mSourceMove; // 0x138
    ml::CVec3  mStartLookat; // 0x144
    ml::CVec3  mNodePos; // 0x150
    ml::CVec3  mNodeOffset; // 0x15C
    ml::CVec3  mMotionPos; // 0x168
    ml::CVec3  mLiftOffset; // 0x174
    CfCamFlags mFlags; // 0x180
    ml::CFlags<u32> mFollowFlags; // 0x184
    ml::CFlags<u16> unk1D8; // 0x188
    u8         pad18A[2]; // 0x18A
    f32        mHeightOfs; // 0x18C
    f32        mFov; // 0x190
    f32        mYawInput; // 0x194
    f32        mPitchInput; // 0x198
    f32        mNodeOffsetY; // 0x19C
    f32        mAimPitch; // 0x1A0
    f32        mAimYaw; // 0x1A4
    f32        mSavedPitch; // 0x1A8
    f32        mSavedDistance; // 0x1AC
    f32        mProgress; // 0x1B0
    f32        mProgressStep; // 0x1B4
    f32        mStartDistance; // 0x1B8
    f32        mEndDistance; // 0x1BC
    f32        mStartFov; // 0x1C0
    s32        mTrackCount; // 0x1C4
    f32        mDistanceDiff; // 0x1C8
    f32        mPitchOffset; // 0x1CC
    f32        mPitchOffsetRate; // 0x1D0
    f32        mShakeDelay; // 0x1D4
    f32        mFollowRate; // 0x1D8
    f32        mGroundNormalY; // 0x1DC
    f32        mSmoothNormalY; // 0x1E0
    f32        mPitchReturnStep; // 0x1E4
    f32        mMoveTimer; // 0x1E8
    f32        mDistance; // 0x1EC
    f32        mDistanceLag; // 0x1F0
    f32        mEyeDistance; // 0x1F4
    f32        mCollideTimer; // 0x1F8
    s16        mHistoryIndex; // 0x1FC
    u16        mZoomWait; // 0x1FE
    s16        mPitchReturnCount; // 0x200
    s16        mCliffCount; // 0x202
};

} // namespace cf
