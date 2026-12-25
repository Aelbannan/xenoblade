#pragma once

#include <types.h>
#include <monolib/math/CVec3.hpp>
#include <monolib/math/CMat34.hpp>
#include <monolib/util/flagword.hpp>

// cf::CfCam - base camera object. Split out of CfCam.hpp so TUs that only
// dispatch through the camera vtable (CfCamEvent_1, pluginCam, the map
// windows) can see the real class without pulling in CfCam.hpp's import
// blocks.

class CScnItemCamera;
struct CPad;
namespace nw4r { namespace math { struct VEC3; } }

namespace cf {

class CfObject;
class CfObjectMove;

// Camera flag word. Retail calls the copy assignment out of line, so the word is a class of its own.
struct CfCamFlags {
    CfCamFlags() : mBits(0) {}
    CfCamFlags& operator=(const CfCamFlags& other) {
        mBits = other.mBits;
        return *this;
    }

    u32 mBits;
};

// Base camera object. Its virtuals are inline or pure, so the vtable is weak; the linker keeps
// CfCam.o's copy. The inline no-op setters are kept from pluginCam, their first caller.
class CfCam {
public:
    CfCam(CScnItemCamera* camera) { mCamera = camera; }
    virtual ~CfCam() {}                                          // 0x08
    virtual void resetCamEntry(int arg) = 0;                     // 0x0C
    virtual ml::CVec3* getCamPos() = 0;                       // 0x10
    virtual void setPos(const ml::CVec3* pos) = 0;               // 0x14
    virtual void updateFollowPos(const ml::CVec3* arg, float f) = 0;        // 0x18
    virtual ml::CVec3* getDir();                                 // 0x1C
    // Retail callers (CfCamEventManager::updateSlots) dispatch 0x20 with
    // no f1 set up; the follow body's float test reads a call result.
    virtual void frameDriver() = 0;                              // 0x20
    virtual void postUpdate() = 0;                               // 0x24
    virtual void resetCamConsts() = 0;                           // 0x28
    virtual void setLookatSrc(const ml::CVec3* src) = 0;         // 0x2C
    virtual ml::CVec3* getLookatSrc() { return &mLookatSrc; }    // 0x30
    virtual ml::CVec3* getCamLookat() = 0;                       // 0x34
    virtual void initFollowState(const ml::CVec3* src) = 0;      // 0x38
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

    // Flag tests: retail keeps setFlag, clearFlag and the two fixed tests as real functions, called
    // from other units, and inlines the rest.
    void setFlag(u32 mask, int on);
    void clearFlag(int mask);
    bool testFlag(int mask) { return (mFlags.mBits & mask) != 0; }
    int testFlag100();
    bool isModeOff();
    void nopVirtFloat(float f);
    u32 getType() { return mType; }
    int getFlagBit9() { return (mFlags.mBits >> 9) & 1; }
    int getFlagBit12() { return (mFlags.mBits >> 12) & 1; }
    int getFlagBit31() { return (mFlags.mBits >> 31) & 1; }
    void setFlagBit9() { mFlags.mBits |= 0x200; }
    void clearFlagBits1200() { mFlags.mBits &= ~0x1200; }

    static void reloadDefaults(int arg1, int arg2);
    static void loadTuneTable();
    static void loadZoomSpeed();
    static void initCamConsts(int arg1, int arg2);
    static void pullFollowDistance(ml::CVec3* pos, f32* out);
    static void storeFollowDistance(const ml::CVec3* v, f32 f);
    static void seedFollowDistance();
    static void syncFollowDistance();

    CfCamFlags mFlags;        // 0x04
    u32 mType;                // 0x08 camera type id
    CScnItemCamera* mCamera;  // 0x0C scene camera (ctor arg)
    ml::CVec3 mLookatSrc;     // 0x10
};

// Derived follow camera; base CfCam occupies +0x00..+0x1C, follow extends
// through 0x25C. Retail vtable __vt__Q22cf11CfCamFollow is emitted in
// CfCam.o (~CfCamFollow is the key function); the inline accessors are
// emitted weak in the first TU whose vtable references them.
struct CfCamSaveState;

// Fixed ring of position samples: retail calls its empty constructor, operator[] and size() out of line.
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
    CfCamFollow(CfObject* target, CScnItemCamera* camera);
    static CfCamFollow* create(CfObject* target, CScnItemCamera* camera);
    // Test of the state flags of the followed object.
    bool testFollowFlag(int mask) { return (mFollowFlags.mBits & mask) != 0; }
    // Save the active follow camera's state into dst (the shared backup when
    // null) / restore it from src; both act on CfCamEventManager's active cam.
    static void copySavedState(CfCamSaveState* dst);
    static void pushStateToActive(CfCamSaveState* src);
    bool isClassicPad();
    void updateHead(const ml::CVec3* arg2, float* out1, float* out2, int flag, float dist);
    void updateYaw(const ml::CVec3* arg2, float* out1, float* out2, int flag, float dist);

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
    ml::CFlags<u32> mFollowFlags; // 0x1D4 state of the target, see syncCamFlags
    ml::CFlags<u16> unk1D8; // 0x1D8 only copied
    u8 unk1DA[0x1DC - 0x1DA];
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
    u16 unk252;
    u16 mZoomWait; // 0x254 frames until the zoom buttons work again
    s16 mPitchReturnCount; // 0x256 steps back to mSavedPitch
    s16 mCliffCount; // 0x258 frames with a cliff edge ahead
    u8 unk25A[0x25C - 0x25A];

    virtual ~CfCamFollow();                                      // 0x08
    virtual void resetCamEntry(int arg);                         // 0x0C
    virtual ml::CVec3* getCamPos() { return &mCamPos; }       // 0x10
    virtual void setPos(const ml::CVec3* pos) { mEye = *pos; }   // 0x14
    virtual void updateFollowPos(const ml::CVec3* arg, float f);            // 0x18
    virtual void frameDriver();                                  // 0x20
    virtual void postUpdate();                                   // 0x24
    virtual void resetCamConsts();                               // 0x28
    virtual void setLookatSrc(const ml::CVec3* src);             // 0x2C
    virtual ml::CVec3* getCamLookat() { return &mCamLookat; }    // 0x34
    virtual void initFollowState(const ml::CVec3* src);          // 0x38
    virtual void setFov(float fov);                              // 0x3C
    virtual void copyCamState(CfCam* src);                       // 0x48
    virtual float getFov() { return mFov; }                    // 0x58
    virtual void setTarget(CfObject* target);                    // 0x5C
    virtual CfObject* getTarget() { return mTargetObj; }             // 0x60
    virtual void setPosOfs(CfObject* src, ml::CVec3* pos, int sel); // 0x68
    virtual CPad* getActivePad();                                // 0x70
    virtual int runCamAction(int id);                            // 0x74

    // Non-virtual follow-camera helpers (CfCam.cpp; retail keeps them out of line).
    bool trackSlope(ml::CVec3* target);
    int canAimFree();
    void startTurn(ml::CVec3* arg, int a, int b, int c, int d, int e);
    void resetHistory(const ml::CVec3* src);
    int clampHeading(float* angle);
    int updateTargetLock(float val);
    int readPadInput(ml::CVec3* arg, float* out1, float* out2);
    void runTurn(ml::CVec3* arg2);
    void clearFollowFlag(u32 mask) { mFollowFlags.mBits &= ~mask; }
    void blendCamHistory(float argF, ml::CVec3* outPos, ml::CVec3* target, int flag);
    void updateCamPitch(const ml::CVec3* dir, float input);
    void updateMotionPos();
    void updateHeightOfs(int flag);
    void getPitchRange(float* outA, float* outB);
    void setFollowFlag(u32 mask, int flag) {
        if (flag != 0)
            mFollowFlags.mBits |= mask;
        else
            mFollowFlags.mBits &= ~mask;
    }
    void syncFollowSnapshot(ml::CVec3* arg, const ml::CVec3* srcPos);
    void syncSelFlags();
    void updateZoom();
    void updateCamYaw(const ml::CVec3* arg, float input);
    void updateLiftOffset(ml::CVec3* arg);
    void runTransition();
    void clearFollowFlags() { mFollowFlags.mBits = 0; }
    void clearFlags() { mFlags.mBits = 0; }
    ml::CVec3 localToWorld(const ml::CVec3& pos);
    void startTransition(const ml::CVec3* argA, const ml::CVec3* argB, f32 dist, int argC, int modeA, int modeB);
    void syncCamFlags(CfObjectMove* arg);
    int aimOnCollide(ml::CVec3* arg2, ml::CVec3* arg3);
    ml::CVec3 getFollowSrc();
    ml::CVec3 prepFollowVec(const ml::CVec3& dir, int sel);
    ml::CVec3 buildOffset(const ml::CVec3& dir, const ml::CVec3& angles, float f);
    ml::CVec3 offsetFromDir(const ml::CVec3& pos, const ml::CVec3& dir, float f);
    void smoothEye(ml::CVec3* a, const ml::CVec3& b);
    void applyToCamera(const ml::CVec3& src, const ml::CVec3& arg, int c, float f1, float f2);
    int groundReset(ml::CVec3* arg2, ml::CVec3* arg3, ml::CVec3* arg4);
    int correctCamGround(ml::CVec3* arg2, ml::CVec3* out, ml::CVec3* pos, int reset);
};

// Saved state of a follow camera: the members of CfCamFollow without the scene camera and the target.
// Filled by CfCamFollow::copySavedState, replayed by pushStateToActive.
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
