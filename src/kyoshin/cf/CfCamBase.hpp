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
    virtual ml::CVec3* getTargetPos() = 0;                       // 0x10
    virtual void setPos(const ml::CVec3* pos) = 0;               // 0x14
    virtual void updateFollowPos(const ml::CVec3* arg, float f) = 0;        // 0x18
    virtual ml::CVec3* getDir();                                 // 0x1C
    // Retail callers (CfCamEventManager::checkAimAngles) dispatch 0x20 with
    // no f1 set up; the follow body's float test reads a call result.
    virtual void frameDriver() = 0;                              // 0x20
    virtual void postUpdate() = 0;                               // 0x24
    virtual void resetCamConsts() = 0;                           // 0x28
    virtual void setLookatSrc(const ml::CVec3* src) = 0;         // 0x2C
    virtual ml::CVec3* getLookatSrc() { return &mLookatSrc; }    // 0x30
    virtual ml::CVec3* getFollowPos() = 0;                       // 0x34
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
    // +0x1D4 follow-state flag test.
    bool testFollowFlag(int mask) { return (unk1D4.mBits & mask) != 0; }
    // Save the active follow camera's state into dst (the shared backup when
    // null) / restore it from src; both act on CfCamEventManager's active cam.
    static void copySavedState(CfCamSaveState* dst);
    static void pushStateToActive(CfCamSaveState* src);
    bool isClassicPad();
    void updateHead(const ml::CVec3* arg2, float* out1, float* out2, int flag, float dist);
    void updateYaw(const ml::CVec3* arg2, float* out1, float* out2, int flag, float dist);

    // Vec3 block, laid out by the ctor (CVec3() or CVec3(0, 0, 0) per
    // slot, +0x10..+0x70 and +0x168..+0x1D4).
    ml::CVec3 mTarget; // 0x1C name-guess: point-at target fed to ScnCamPointAt
    ml::CVec3 mEye;    // 0x28 name-guess: camera (eye) position
    ml::CVec3 field_0x34;
    ml::CVec3 field_0x40; // state-block vector
    ml::CVec3 field_0x4C;
    ml::CVec3 field_0x58; // state-block vector
    ml::CVec3 field_0x64;
    CfCamHistory<ml::CVec3, 16> mHistory; // 0x70..0x130 position history
    ml::CMat34 unk130; // 0x130 copy of the scene camera's local matrix (mTransform.mLocalMat)
    CScnItemCamera* mScnCamera; // 0x160 scene camera item (ctor arg2)
    CfObject* unk164; // 0x164 follow-target handle (ctor arg1; CfObject vtable slots 0x74/0xAC/0xCC/0x128)
    ml::CVec3 mRotA;  // 0x168 name-guess: rotation angles fed to setRotZXY (quat A)
    ml::CVec3 mRotB;  // 0x174 name-guess: rotation angles fed to setRotZXY (quat B)
    ml::CVec3 field_0x180; // x: snapshot source for unk1F8, y: blended heading angle
    ml::CVec3 field_0x18C;
    ml::CVec3 field_0x198;
    ml::CVec3 field_0x1A4;
    ml::CVec3 field_0x1B0;
    ml::CVec3 field_0x1BC;
    ml::CVec3 field_0x1C8;
    ml::CFlags<u32> unk1D4; // 0x1D4
    ml::CFlags<u16> unk1D8; // 0x1D8
    u8 unk1DA[0x1DC - 0x1DA];
    f32 unk1DC;
    f32 unk1E0;
    f32 unk1E4;
    f32 unk1E8;
    f32 unk1EC;
    f32 unk1F0;
    f32 unk1F4;
    f32 unk1F8;
    f32 unk1FC;
    f32 unk200;
    f32 unk204;
    f32 unk208;
    f32 unk20C;
    f32 unk210;
    s32 unk214;
    f32 unk218;
    f32 unk21C;
    f32 unk220;
    f32 unk224;
    f32 unk228;
    f32 unk22C;
    f32 unk230;
    f32 unk234;
    f32 unk238;
    f32 unk23C;              // 0x23C follow/decay heading float
    f32 unk240;
    f32 unk244;
    f32 unk248;
    u32 unk24C;
    s16 unk250;
    u16 unk252;
    u16 unk254;
    s16 unk256;
    s16 unk258;
    u8 unk25A[0x25C - 0x25A];

    virtual ~CfCamFollow();                                      // 0x08
    virtual void resetCamEntry(int arg);                         // 0x0C
    virtual ml::CVec3* getTargetPos() { return &mTarget; }       // 0x10
    virtual void setPos(const ml::CVec3* pos) { mEye = *pos; }   // 0x14
    virtual void updateFollowPos(const ml::CVec3* arg, float f);            // 0x18
    virtual void frameDriver();                                  // 0x20
    virtual void postUpdate();                                   // 0x24
    virtual void resetCamConsts();                               // 0x28
    virtual void setLookatSrc(const ml::CVec3* src);             // 0x2C
    virtual ml::CVec3* getFollowPos() { return &field_0x40; }    // 0x34
    virtual void initFollowState(const ml::CVec3* src);          // 0x38
    virtual void setFov(float fov);                              // 0x3C
    virtual void copyCamState(CfCam* src);                       // 0x48
    virtual float getFov() { return unk1E0; }                    // 0x58
    virtual void setTarget(CfObject* target);                    // 0x5C
    virtual CfObject* getTarget() { return unk164; }             // 0x60
    virtual void setPosOfs(CfObject* src, ml::CVec3* pos, int sel); // 0x68
    virtual CPad* getActivePad();                                // 0x70
    virtual int runCamAction(int id);                            // 0x74

    // Non-virtual follow-camera helpers (CfCam.cpp; retail keeps them out of line).
    bool nop2194(ml::CVec3* target);
    int canAimFree();
    void frameUpdate(ml::CVec3* arg, int a, int b, int c, int d, int e);
    void resetHist(const ml::CVec3* src);
    int clampHeading(float* angle);
    int maintainFlg(float val);
    int selectCamTarget(ml::CVec3* arg, float* out1, float* out2);
    void advanceFollowCam(ml::CVec3* arg2);
    void andcUnk1D4(u32 mask) { unk1D4.mBits &= ~mask; }
    void blendCamHistory(float argF, ml::CVec3* outPos, ml::CVec3* target, int flag);
    void decayCamHeading(const ml::CVec3* dir, float input);
    void nopC1C8();
    void rampFollowY(int flag);
    void selectDistance(float* outA, float* outB);
    void setClear1D4(u32 mask, int flag) {
        if (flag != 0)
            unk1D4.mBits |= mask;
        else
            unk1D4.mBits &= ~mask;
    }
    void syncFollowSnapshot(ml::CVec3* arg, const ml::CVec3* srcPos);
    void syncSelFlags();
    void tuneZoomDist();
    void updateCamHeading(const ml::CVec3* arg, float input);
    void updateFollowCam(ml::CVec3* arg);
    void updateFrame();
    void zero1D4Word() { unk1D4.mBits = 0; }
    void zeroUnk04() { mFlags.mBits = 0; }
    ml::CVec3 localToWorld(const ml::CVec3& pos);
    void recomputeEyeTarget(const ml::CVec3* argA, const ml::CVec3* argB, f32 dist, int argC, int modeA, int modeB);
    void syncCamFlags(CfObjectMove* arg);
    int aimOnCollide(ml::CVec3* arg2, ml::CVec3* arg3);
    ml::CVec3 getFollowSrc();
    ml::CVec3 prepFollowVec(const ml::CVec3& dir, int sel);
    ml::CVec3 buildOffset(const ml::CVec3& dir, const ml::CVec3& angles, float f);
    ml::CVec3 offsetFromDir(const ml::CVec3& pos, const ml::CVec3& dir, float f);
    void nop07C0(ml::CVec3* a, const ml::CVec3& b);
    void applyRelPos(const ml::CVec3& src, const ml::CVec3& arg, int c, float f1, float f2);
    int groundReset(ml::CVec3* arg2, ml::CVec3* arg3, ml::CVec3* arg4);
    int correctCamGround(ml::CVec3* arg2, ml::CVec3* out, ml::CVec3* pos, int reset);
};

// Saved follow-camera state (0x204 bytes): the CfCamFollow fields from
// +0x10 onward packed without the vtable, scene camera and target links.
// Filled by CfCamFollow::copySavedState, replayed by pushStateToActive.
struct CfCamSaveState {
    ml::CVec3  mLookatSrc; // 0x000
    ml::CVec3  mTarget; // 0x00C
    ml::CVec3  mEye; // 0x018
    ml::CVec3  field_0x34; // 0x024
    ml::CVec3  field_0x40; // 0x030
    ml::CVec3  field_0x4C; // 0x03C
    ml::CVec3  field_0x58; // 0x048
    CfCamHistory<ml::CVec3, 16> mHistory; // 0x054
    ml::CVec3  mRotA; // 0x114
    ml::CVec3  mRotB; // 0x120
    ml::CVec3  field_0x180; // 0x12C
    ml::CVec3  field_0x18C; // 0x138
    ml::CVec3  field_0x198; // 0x144
    ml::CVec3  field_0x1A4; // 0x150
    ml::CVec3  field_0x1B0; // 0x15C
    ml::CVec3  field_0x1BC; // 0x168
    ml::CVec3  field_0x1C8; // 0x174
    CfCamFlags mFlags; // 0x180
    ml::CFlags<u32> unk1D4; // 0x184
    ml::CFlags<u16> unk1D8; // 0x188
    u8         pad18A[2]; // 0x18A
    f32        unk1DC; // 0x18C
    f32        unk1E0; // 0x190
    f32        unk1E4; // 0x194
    f32        unk1E8; // 0x198
    f32        unk1EC; // 0x19C
    f32        unk1F0; // 0x1A0
    f32        unk1F4; // 0x1A4
    f32        unk1F8; // 0x1A8
    f32        unk1FC; // 0x1AC
    f32        unk200; // 0x1B0
    f32        unk204; // 0x1B4
    f32        unk208; // 0x1B8
    f32        unk20C; // 0x1BC
    f32        unk210; // 0x1C0
    s32        unk214; // 0x1C4
    f32        unk218; // 0x1C8
    f32        unk21C; // 0x1CC
    f32        unk220; // 0x1D0
    f32        unk224; // 0x1D4
    f32        unk228; // 0x1D8
    f32        unk22C; // 0x1DC
    f32        unk230; // 0x1E0
    f32        unk234; // 0x1E4
    f32        unk238; // 0x1E8
    f32        unk23C; // 0x1EC
    f32        unk240; // 0x1F0
    f32        unk244; // 0x1F4
    f32        unk248; // 0x1F8
    s16        unk250; // 0x1FC
    u16        unk254; // 0x1FE
    s16        unk256; // 0x200
    s16        unk258; // 0x202
};

} // namespace cf
