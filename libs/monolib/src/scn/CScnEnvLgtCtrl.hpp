#pragma once

#include <types.h>
#include <revolution/gx/GXTypes.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CCol3.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/scn/CLight.hpp"
#include "monolib/util/CFlag.hpp"
#include "monolib/scn/code_804BD8E8.hpp"
#include "libs/monolib/src/scn/CVirtualLightObj.hpp"
#include "libs/monolib/src/scn/CScnLightMan.hpp"
#include "libs/monolib/src/scn/CScnBlend.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"
#include "libs/monolib/src/scn/IScnEnvCtl.hpp"

class CScnBloomBase;
class CScnVirtualLight;
class CScnCameraMan;
class CLightEnv;
class CScnEnvLgtData;
namespace nw4r { namespace g3d { class ScnRoot; } }

// ---------------------------------------------------------------------------
// 'STGL' resource. Offsets count from its first byte. The names of its records are ours (name-guess).
// ---------------------------------------------------------------------------

// The records are plain structs without constructors, so that `const` data counts as read-only.

// Three floats of a record, a position or a direction. (name-guess)
struct CScnEnvLgtVec {
    f32 x, y, z;
    operator const ml::CVec3&() const { return reinterpret_cast<const ml::CVec3&>(*this); }
};

// Three floats of a record, a colour. (name-guess)
struct CScnEnvLgtCol {
    f32 r, g, b;
    operator const ml::CCol3&() const { return reinterpret_cast<const ml::CCol3&>(*this); }
};

// One element of the resource: its type and the offset of its control block.
struct CScnEnvLgtElem {
    u32 mType;    // +0x00 (1 lights, 2 fog, 3 timeline, 5 filters, 6 flash rows)
    u32 mOffset;  // +0x04
};

struct CScnEnvLgtCtrlHeader {
    u32 mMagic;                // +0x00 'STGL'
    u32 _04;                   // +0x04
    u32 mElemCount;            // +0x08
    u32 mFlags;                // +0x0C (bit 0: no light slots, bit 1: exclusive)
    u32 _10[3];                // +0x10
    CScnEnvLgtElem mElems[1];  // +0x1C
};

// Common front of the light rows (ambient / directional / point / spot).
struct CScnEnvLgtLight {
    enum Flag {
        FLAG_LAYERS = 0xF,         // layers that the light belongs to
        FLAG_START_OFF = 0x4000,
        FLAG_ANIM = 0x8000,        // has tracks
        FLAG_KEYS = 0x10000,       // has keys
        FLAG_FLASH = 0x3C0000      // has colours for flash slots 0-3 (0x40000 << slot)
    };

    u16 mId;               // +0x00 light number, see scnLgtSetLightBit
    u16 _02;
    u32 mFlags;            // +0x04
    CScnEnvLgtCol mColor;  // +0x08 default colour
    f32 mIntensity;        // +0x14 default intensity
    u16 mKeyStart;         // +0x18 first key
    u16 mKeyNum;           // +0x1A key count
    u16 mTrackList;        // +0x1C track list
    u16 mAnimIndex;        // +0x1E animated light, with flag 0x8000
    u16 mStateIndex;       // +0x20 current state, with flag 0x10000
    u16 mPrevStateIndex;   // +0x22 state saved for a flash
    u32 mFlashRow;         // +0x24 first value in the flash rows
};

// Ambient light (0x30 bytes).
struct CScnEnvLgtAmbient {
    CScnEnvLgtLight mLight;  // +0x00
    u8 _28[0x08];
};

// Directional light (0x3C bytes).
struct CScnEnvLgtDirLight {
    CScnEnvLgtLight mLight;  // +0x00
    u8 _28[0x08];
    CScnEnvLgtVec mDir;      // +0x30
};

// Common front of the point and spot lights.
struct CScnEnvLgtPosLight {
    CScnEnvLgtLight mLight;  // +0x00
    u8 _28[0x08];
    CScnEnvLgtVec mPos;      // +0x30
    f32 mOuterRadius;        // +0x3C outer radius
    f32 mInnerRadius;        // +0x40 inner radius
};

// Point light (0x50 bytes).
struct CScnEnvLgtPointLight {
    CScnEnvLgtPosLight mPoint;  // +0x00
    GXDistAttnFn mAttnFn;       // +0x44
    f32 mAttnRef;               // +0x48 ref distance
    f32 mAttnRefBright;         // +0x4C ref brightness
};

// Spot light (0x64 bytes).
struct CScnEnvLgtSpotLight {
    CScnEnvLgtPosLight mPoint;  // +0x00
    CScnEnvLgtVec mDir;         // +0x44
    GXDistAttnFn mAttnFn;       // +0x50
    f32 mAttnRef;               // +0x54
    f32 mAttnRefBright;         // +0x58
    GXSpotFn mSpotFn;           // +0x5C
    f32 mCutoff;                // +0x60
};

// Light control block (element type 1).
struct CScnEnvLgtLightCtl {
    u32 mFlags;           // +0x00 (bit 0: has saved states, bit 1: has animated lights)
    u32 mAmbientNum;      // +0x04 ambient lights
    u32 mAmbientOffset;   // +0x08
    u32 mDirNum;          // +0x0C directional lights
    u32 mDirOffset;       // +0x10
    u32 mPointNum;        // +0x14 point lights
    u32 mPointOffset;     // +0x18
    u32 mSpotNum;         // +0x1C spot lights
    u32 mSpotOffset;      // +0x20
    u8 _24[0x04];         // +0x24
    u32 mKeyOffset;       // +0x28 light keys
    u8 _2C[0x10];         // +0x2C
    u32 mSphereNum;       // +0x3C sphere count (0: no sphere tree)
    u32 mSphereOffset;    // +0x40 spheres
    u8 _44[0x04];         // +0x44
    u32 mSphereIdOffset;  // +0x48 light and child numbers
    u32 mStateNum;        // +0x4C current states
    u32 mPrevStateNum;    // +0x50 saved states
    u32 mAnimLightNum;    // +0x54 animated lights
};

// Key of a light's colour track (0x20 bytes); times are in minutes.
struct CScnEnvLgtLightKey {
    CScnEnvLgtCol mColor;  // +0x00
    f32 mIntensity;        // +0x0C
    u16 mTime;             // +0x10
    u16 mFade;             // +0x12 fade-in time
    u16 mFlags;            // +0x14 (bit 0: light off)
    u8 _16[0x0A];
};

// Bounding sphere over point / spot lights and child spheres (0x20 bytes).
struct CScnEnvLgtSphere {
    CScnEnvLgtVec mCenter;  // +0x00
    f32 mRadius;            // +0x0C
    u32 mChildStart;        // +0x10 first child sphere id (u16 index into the id table)
    s32 mChildCount;        // +0x14
    u32 mLightStart;        // +0x18 first light id pair (u16 index into the id table)
    s32 mLightCount;        // +0x1C
};

// Light reference of a sphere: the light type and its row.
struct CScnEnvLgtSphereLight {
    u16 mIsSpot;  // +0x00 (0 point light, else spot light)
    u16 mRow;     // +0x02
};

// Fog control block (element type 2).
struct CScnEnvLgtFogCtl {
    u16 mFlags;         // +0x00 (bit 0: the two view fogs are in use, bit 1: has saved states)
    u16 mFogId;         // +0x02 fog of view 0
    u32 mFogNum;        // +0x04 fog entries
    u32 mFogOffset;     // +0x08
    u8 _0C[0x04];       // +0x0C
    u32 mKeyOffset;     // +0x10 fog keys
    u32 mStateNum;      // +0x14 current states
    u32 mPrevStateNum;  // +0x18 saved states
};

// Fog entry (0x3C bytes).
struct CScnEnvLgtFog {
    enum Flag { FLAG_FLASH = 0x1E };  // has values for flash slots 0-3 (2 << slot)

    u32 _00;
    u32 mFlags;            // +0x04
    u16 mKeyStart;         // +0x08 first key
    u16 mKeyNum;           // +0x0A
    u8 _0C[0x04];
    u16 mStateIndex;       // +0x10 current state
    u16 mPrevStateIndex;   // +0x12 state saved for a flash
    u32 mFlashRow;         // +0x14 first value in the flash rows
    u16 field_0x18;        // +0x18
    u16 _1A;
    u8 _1C[0x08];
    CScnEnvLgtCol mColor;  // +0x24 default colour
    f32 mStart;            // +0x30 default start
    f32 mEnd;              // +0x34 default end
    u16 mFogId;            // +0x38 scene fog id
    u16 _3A;
};

// Fog key (0x24 bytes).
struct CScnEnvLgtFogKey {
    CScnEnvLgtCol mColor;  // +0x00
    f32 mStart;            // +0x0C
    f32 mEnd;              // +0x10
    u16 mTime;             // +0x14
    u16 mFade;             // +0x16 fade-in time
    u8 _18[0x0C];
};

// Tracks of one light or filter.
struct CScnEnvLgtTrackList {
    u16 mTrackNum;     // +0x00
    u16 _02;           // +0x02
    u32 mTrackOffset;  // +0x04 CScnEnvLgtTrack records
    u32 _08;           // +0x08
};

// Animation control block (element type 3).
struct CScnEnvLgtAnimCtl {
    u8 _00[0x08];                        // +0x00
    f32 mLength;                         // +0x08 end of the animation
    u8 _0C[0x0C];                        // +0x0C
    CScnEnvLgtTrackList mTrackLists[1];  // +0x18
};

// Description of a filter; see CScnEnvLgtFilter for the fields.
struct CScnEnvLgtFilterDesc {
    u32 mFlags;           // +0x00
    u32 mKeyNum[2];       // +0x04
    u32 mCurveOffset[2];  // +0x0C
    u16 mType;            // +0x14
    u16 mBlendMode;       // +0x16
    u16 mBlendFormat;     // +0x18
    u16 mHalfSize;        // +0x1A
    u16 mBloomFormat;     // +0x1C
    u16 mBlurFormat;      // +0x1E
    u16 mFourTap;         // +0x20
    u16 mTileDivisor;     // +0x22
    u16 mValueNum;        // +0x24
    u16 mTrackList;       // +0x26
    f32 mValues[8];       // +0x28
    u8 _48[0x10];         // +0x48
    u32 mFlashRowOffset;  // +0x58
};

// Filter control block (element type 5).
struct CScnEnvLgtFilterCtl {
    u32 mFlags;                        // +0x00 flags (bits 0-2: blend, scene bloom and bloom filters in use, bit 4: animated)
    u32 mFilterNum;                    // +0x04
    u8 _08[0x08];                      // +0x08
    CScnEnvLgtFilterDesc mFilters[1];  // +0x10
};

// ---------------------------------------------------------------------------
// Runtime data
// ---------------------------------------------------------------------------

// Light slot set from outside through the scnLgt*Slot* members (0x30 bytes).
struct CScnEnvLgtSlot {
    enum Flag {
        FLAG_USED = 0x1,
        FLAG_POINT = 0x2,      // point light, else directional light
        FLAG_WINDOW = 0x4,     // used in a part of the day only
        FLAG_IN_WINDOW = 0x8   // the time is in that part
    };

    ml::CCol3 mColor;      // +0x00 current colour
    ml::CCol3 mBaseColor;  // +0x0C full colour
    ml::CVec3 mVec;        // +0x18 position / direction
    f32 mRadius;           // +0x24 radius
    u16 mFlags;            // +0x28
    u16 mStart;            // +0x2A start of the time window, in minutes
    u16 mEnd;              // +0x2C end of the time window
    u16 mFade;             // +0x2E fade time at both ends
};

// Current colour of a light (0x14 bytes).
struct CScnEnvLgtLightState {
    enum Flag {
        FLAG_OFF = 0x1,
        FLAG_CENTER = 0x2,        // the flash follows this light
        FLAG_FLASH_COLOR = 0x4    // the light sets the colour of the flash
    };

    f32 getF() const { return mIntensity; }

    ml::CCol3 mColor;  // +0x00
    f32 mIntensity;    // +0x0C
    CFlag32 mFlags;    // +0x10
};

// Current state of a fog (0x1C bytes).
struct CScnEnvLgtFogState {
    ml::CCol3 mColor;    // +0x00
    f32 mStart;          // +0x0C
    f32 mEnd;            // +0x10
    GXFogType mFogType;  // +0x14 fog type of the scene, once saved
    u16 mFlags;          // +0x18 flags (bit 0: fog type saved)
};

// Animated light (0x40 bytes), rebuilt every frame by scnLgtAnimateLights.
struct CScnEnvLgtAnimLight {
    f32 getAttnRef() const { return mAttnRef; }
    f32 getAttnRefBright() const { return mAttnRefBright; }
    f32 getWeight() const { return mIntensity; }

    ml::CVec3 mPos;        // +0x00
    ml::CVec3 mDir;        // +0x0C
    ml::CCol3 mColor;      // +0x18
    f32 mIntensity;        // +0x24
    f32 mAttnRef;          // +0x28
    f32 mAttnRefBright;    // +0x2C
    f32 mCutoff;           // +0x30
    GXDistAttnFn mAttnFn;  // +0x34
    GXSpotFn mSpotFn;      // +0x38
    u32 mFlags;            // +0x3C (bit 0: off)
};

// Fog of the two views.
struct CScnEnvLgtViewFog {
    GXColor mColor[2];   // +0x00
    GXFogType mType[2];  // +0x08
    f32 mStart[2];       // +0x10
    f32 mEnd[2];         // +0x18
};

struct CScnEnvLgtFilter;
struct CScnEnvLgtTrack;

// Environment-light controller over one 'STGL' resource.
class CScnEnvLgtCtrl : public IScnEnvCtl {
public:
    CScnEnvLgtCtrl(CScnEnvLgtCtrlHeader* data, s32 lightCap);
    virtual ~CScnEnvLgtCtrl();

    virtual void scnLgtFrameStep(float step);
    virtual void scnLgtBlendCurveSlots(const ml::CVec3* src);
    virtual void scnLgtSetDelta(float val);
    virtual float scnLgtGetDelta();
    virtual float scnLgtGetTime();
    virtual void scnLgtSetTime(float val);
    virtual float scnLgtGetLimit();
    virtual void scnLgtSetBound(u32 val);
    virtual void scnLgtRebuildSlots(CLightEnv* env);
    virtual void scnLgtApplyAmbColor(CLightEnv* env, const ml::CVec3* pos);
    virtual void scnLgtRefreshFogList(nw4r::g3d::ScnRoot* root, u32 flag);
    virtual bool scnLgtReadLightDataWords(ml::CCol4* out) const;
    virtual bool scnLgtReadLightDataRaw(ml::CCol4* out) const;
    virtual void scnLgtCopyAmbBase(CScnEnvLgtData* data);
    virtual u32 scnLgtRefreshSlot(CScnEnvLgtData* data, const ml::CVec3* pos, u32 index, float radiusBias);
    virtual void scnLgtPushFogView0(nw4r::g3d::ScnRoot* root);
    virtual void scnLgtPushFogView1(nw4r::g3d::ScnRoot* root);
    virtual void scnLgtPushFogSlot0(nw4r::g3d::ScnRoot* root, float f);
    virtual int scnLgtBindType1Entry(CScnBlend* blend, int row);
    virtual int scnLgtBindType2Entry(CScnBloomView* view, int row);
    virtual int scnLgtBindType3Entry(CScnBloom* bloom, int row);
    virtual void scnLgtSetFlashSlot(int enable, int slot, float duration);
    virtual u32 scnLgtIsStepping();
    virtual void scnLgtSetFlag31(int flag);
    virtual void scnLgtSetFlag30(int flag);
    virtual void scnLgtSetLightBit(int bit, int clear);
    virtual void scnLgtStartFlash(int slot, int dir, float duration);
    virtual void scnLgtGetFogCount(u32* out);
    virtual int scnLgtGetFlag28();
    virtual u32 scnLgtGetFlag29();
    virtual void scnLgtSetSlotBits(int set, int bit);
    virtual void scnLgtWriteSlotVecs(int unit, int sub, const ml::CVec3* pos, const ml::CCol3* color);
    virtual void scnLgtWriteSlotScale(int unit, int sub, const ml::CCol3* color, float radius);
    virtual void scnLgtClearSlotEn(int unit, int sub);
    virtual void scnLgtSetSlotCurve(int unit, int sub, int base0, int idx0, int base1, int idx1, int raw);
    virtual void scnLgtClrSlotCurve(int unit, int sub);
    virtual void scnLgtToggleItemBit(int set);

    enum Flag {
        FLAG_BLEND = 0x1,              // has a blend filter
        FLAG_SCENE_BLOOM = 0x2,        // has a scene bloom filter
        FLAG_BLOOM = 0x4,              // has a bloom filter
        FLAG_FLASH = 0x8,              // a flash slot is selected
        FLAG_FLASH_LIGHT = 0x10,       // the lights show a flash slot
        FLAG_FLASH_FOG = 0x20,         // the fogs show a flash slot
        FLAG_UPDATED = 0x40,           // the states are valid
        FLAG_ANIM = 0x80,              // has an animation
        FLAG_ANIM_HOLD = 0x100,        // the animation stops at its end
        FLAG_AMBIENT1 = 0x200,         // mAmbient1 is valid
        FLAG_AMBIENT3 = 0x400,         // mAmbient3 is valid
        FLAG_SLOTS0 = 0x800,           // light slots 0 and 1 are used
        FLAG_SLOTS1 = 0x1000,          // light slots 2 and 3 are used
        FLAG_FADE_IN = 0x2000,         // a light fades in
        FLAG_FADE_OUT = 0x4000,        // a light fades out
        FLAG_FLASH_COLOR = 0x8000,     // lights take mFlashColor
        FLAG_KEEP = 0x10000000,        // is not suspended by an exclusive controller
        FLAG_EXCLUSIVE = 0x20000000,   // suspends the other controllers
        FLAG_SUSPENDED = 0x40000000,
        FLAG_ACTIVE = 0x80000000
    };

    // Data at a byte offset of the resource.
    template <typename T>
    const T* getData(u32 offset) const { return reinterpret_cast<const T*>(mResource + offset); }
    const CScnEnvLgtPointLight* getPointLights() const {
        return reinterpret_cast<const CScnEnvLgtPointLight*>(mResource + mLightCtl->mPointOffset);
    }
    const CScnEnvLgtSpotLight* getSpotLights() const {
        return reinterpret_cast<const CScnEnvLgtSpotLight*>(mResource + mLightCtl->mSpotOffset);
    }
    // Array at a byte offset of mBuffer.
    template <typename T>
    T* getWork(u32 offset) const { return reinterpret_cast<T*>(mBuffer + offset); }

    u32 mFlags;                              // +0x04
    u8* mBuffer;                             // +0x08 owned buffer holding every array below that is not in the resource
    CScnEnvLgtLightState* mLightStates;      // +0x0C current light colours
    CScnEnvLgtFogState* mFogStates;          // +0x10 current fogs
    CScnEnvLgtFilter* mFilters;              // +0x14 blend / bloom filter entries
    CScnEnvLgtLightState* mPrevLightStates;  // +0x18 light colours saved when a flash starts
    CScnEnvLgtFogState* mPrevFogStates;      // +0x1C fogs saved when a flash starts
    CScnEnvLgtAnimLight* mAnimLights;        // +0x20 animated lights
    CScnEnvLgtSlot* mSlots;                  // +0x24 two pairs of light slots
    u32* mOffBits;                           // +0x28 0x140 bits: lights that are switched off
    const u8* mResource;                     // +0x2C
    const CScnEnvLgtLightCtl* mLightCtl;     // +0x30
    const CScnEnvLgtLightKey* mLightKeys;    // +0x34
    const CScnEnvLgtSphere* mSpheres;        // +0x38
    const u16* mSphereIds;                   // +0x3C
    const CScnEnvLgtFogCtl* mFogCtl;         // +0x40
    const CScnEnvLgtFogKey* mFogKeys;        // +0x44
    const CScnEnvLgtFilterCtl* mFilterCtl;   // +0x48
    const CScnEnvLgtAnimCtl* mAnimCtl;       // +0x4C
    const f32* mFlashRows;                   // +0x50 colours of the flash slots
    ml::CCol4 mAmbient1;                     // +0x54 ambient colour of layer 1
    ml::CCol4 mAmbient3;                     // +0x64 ambient colour of layer 3
    f32 mFlashWeights[7];                    // +0x74 always 1
    ml::CCol3 mFlashColor;                   // +0x90 colour of the light that the flash follows
    ml::CCol3 mPrevFlashColor;               // +0x9C colour of the light that the flash follows saved when a flash starts
    s32 mTime;                               // +0xA8 time of day, in seconds
    s32 mLightCap;                           // +0xAC highest number of lights
    f32 mFadeTime;                           // +0xB0 light fade: elapsed
    f32 mFadeLength;                         // +0xB4 light fade: length
    f32 mFadeWeight;                         // +0xB8 light fade: weight
    s16 mFadeLightId;                        // +0xBC light fade: light id, -1 when idle
    s16 mFlashSlot;                          // +0xBE flash slot
    f32 mFlashWeight;                        // +0xC0 flash weight
    f32 mFlashStep;                          // +0xC4 flash weight step
    f32 mAnimTime;                           // +0xC8 animation time
    f32 mSpeed;                              // +0xCC animation speed
    ml::CVec3 mPos;                          // +0xD0 lit position
    u32 mLayerBit;                           // +0xDC layer bit of the lights being gathered
    u32 mLightGroup;                         // +0xE0 light group being gathered
    s32 mLightNum;                           // +0xE4 gathered lights
    s32 mFirstSphereLight;                   // +0xE8 gathered lights before the sphere tree
    f32 mRadius;                             // +0xEC radius around mPos
    CScnEnvLgtViewFog mFog;                  // +0xF0
    f32 mLightDistSq[8];                     // +0x110 gathered lights: squared distance to mPos
    f32 mLightPriority[8];                   // +0x130 gathered lights: priority
    u16 mLightRow[8];                        // +0x150 gathered lights: row index
    u8 mLightIsSpot[8];                      // +0x160 gathered lights: 0 point light, else spot light
    bool isLightOff(int id) const { return (mOffBits[id >> 5] & (1 << (id & 31))) != 0; }
    void setLightOff(int id) { mOffBits[id >> 5] |= 1 << (id & 31); }
    void updateAnim(float f);
    void updateAmbient(CLightEnv* env);
    int setupDirLight(CLight* view, const CScnEnvLgtDirLight* ctl);
    int setupPointLight(CLight* view, const CScnEnvLgtPointLight* ctl, float intensity);
    int setupSpotLight(CLight* view, const CScnEnvLgtSpotLight* ctl, float intensity);
    void gatherSlotLights(CLight* lights, int flag);
    int getLightColor(ml::CCol4* out, const CScnEnvLgtLight* ctl, float intensity);
    void updateStates(float f);
    void updateFilters();
    void updateLightState(const CScnEnvLgtLight* item);
    void updateFogState(const CScnEnvLgtFog* ent);
    void blendFlashFog(f32* out4, f32* out5, f32* out6, f32 prevWeight, f32 scale, u32 col, u32 rowIdx);
    void saveStates();
    u32 gatherLights(CLight* light, u32 slot, u32 reset);
    void gatherSphereLights(const CScnEnvLgtSphere* gate);
};  // size = 0x168

// State shared by the animation handlers while one frame is applied.
struct CScnEnvLgtAnim {
    // Values that the tracks of the current light have set.
    enum Status {
        STATUS_ROT_X = 0x1,
        STATUS_ROT_Y = 0x2,
        STATUS_ROT_Z = 0x4,
        STATUS_ROT = STATUS_ROT_X | STATUS_ROT_Y | STATUS_ROT_Z,
        STATUS_COLOR = 0x8
    };

    const u8* mResource;                       // +0x00
    const CScnEnvLgtAnimCtl* mAnimCtl;         // +0x04
    const CScnEnvLgtTrackList* mTrackLists;    // +0x08
    ml::CVec3 mRot;                            // +0x0C rotation of the current light, in degrees
    const CScnEnvLgtLightState* mLightStates;  // +0x18
    f32 mTime;                                 // +0x1C
    u32 mStatus;                               // +0x20

    // Table at a byte offset of the resource.
    template <typename T>
    const T* getData(u32 offset) const { return reinterpret_cast<const T*>(mResource + offset); }
    void setRot(const ml::CVec3& rot) { mRot.set(rot.x, rot.y, rot.z); }

    // Setters of the tracks.
    void setColorR(CScnEnvLgtAnimLight* dst, float v);
    void setColorG(CScnEnvLgtAnimLight* dst, float v);
    void setColorB(CScnEnvLgtAnimLight* dst, float v);
    void setIntensity(CScnEnvLgtAnimLight* dst, float v);
    void setPosX(CScnEnvLgtAnimLight* dst, float v);
    void setPosY(CScnEnvLgtAnimLight* dst, float v);
    void setPosZ(CScnEnvLgtAnimLight* dst, float v);
    void setRotX(CScnEnvLgtAnimLight* dst, float v);
    void setRotY(CScnEnvLgtAnimLight* dst, float v);
    void setRotZ(CScnEnvLgtAnimLight* dst, float v);
    void setAttnRef(CScnEnvLgtAnimLight* dst, float v);
    void setAttnRefBright(CScnEnvLgtAnimLight* dst, float v);
    void setCutoff(CScnEnvLgtAnimLight* dst, float v);
    void setAttnFn(CScnEnvLgtAnimLight* dst, float v);
    void setSpotFn(CScnEnvLgtAnimLight* dst, float v);
    void setBlendMode(CScnEnvLgtFilter* entry, float v);
    void setFilterColorR(CScnEnvLgtFilter* entry, float v);
    void setFilterColorG(CScnEnvLgtFilter* entry, float v);
    void setFilterColorB(CScnEnvLgtFilter* entry, float v);
    void setFilterColorA(CScnEnvLgtFilter* entry, float v);
    void setTintR(CScnEnvLgtFilter* entry, float v);
    void setTintG(CScnEnvLgtFilter* entry, float v);
    void setTintB(CScnEnvLgtFilter* entry, float v);
    void setBlendFormat(CScnEnvLgtFilter* entry, float v);
    void setHalfSize(CScnEnvLgtFilter* entry, float v);
    void setBloomFormat(CScnEnvLgtFilter* entry, float v);
    void setBlurFormat(CScnEnvLgtFilter* entry, float v);
    void setFourTap(CScnEnvLgtFilter* entry, float v);
    void setTileDivisor(CScnEnvLgtFilter* entry, float v);
    void setBlurStep(CScnEnvLgtFilter* entry, float v);
    void setPassNum(CScnEnvLgtFilter* entry, float v);
    void setMaxLevel(CScnEnvLgtFilter* entry, float v);
    void setMinLevel(CScnEnvLgtFilter* entry, float v);
    float sampleHermite(const CScnEnvLgtTrack* track);
    float sampleStep(const CScnEnvLgtTrack* track);
};

void scnLgtAnimateLights(CScnEnvLgtAnim* anim, const CScnEnvLgtLightCtl* data,
                         CScnEnvLgtAnimLight* dst);
void scnLgtAnimateLight(CScnEnvLgtAnim* anim, CScnEnvLgtAnimLight* dst,
                             const CScnEnvLgtLight* item, float f);
void scnLgtInitAnim(CScnEnvLgtAnim* anim, const u8* resource, const CScnEnvLgtAnimCtl* animCtl,
                        float time, const CScnEnvLgtLightState* items);
void scnLgtAnimateFilter(CScnEnvLgtAnim* anim, CScnEnvLgtFilter* entry);

// Values of a filter from one time of day on; times are in minutes.
struct CScnEnvLgtFilterKey {
    u16 mTime;        // +0x00
    u16 mFade;        // +0x02
    u8 _04[4];
    f32 mValues[10];  // +0x08
};

struct CScnEnvLgtFilterCurve {
    u8 _00[0x08];
    f32 mDefaults[10];             // +0x08
    CScnEnvLgtFilterKey mKeys[1];  // +0x30
};

// A sampler reads the keys of a track, a setter stores the value in a light or filter.
typedef void (CScnEnvLgtAnim::*CScnEnvLgtSetter)(void*, float);
typedef float (CScnEnvLgtAnim::*CScnEnvLgtSampler)(const void*);
extern CScnEnvLgtSetter sLgtLightSetters[15];
extern CScnEnvLgtSetter sLgtFilterSetters[18];
extern CScnEnvLgtSampler sLgtTrackSamplers[2];

// Blend or bloom filter of the resource. The formats and the tile divisor are indices into the
// tables below.
struct CScnEnvLgtFilter {
    enum Type { TYPE_BLEND = 1, TYPE_SCENE_BLOOM = 2, TYPE_BLOOM = 3 };
    enum Flag {
        FLAG_OFF = 0x1,           // nothing to draw
        FLAG_CURVES = 0x6,        // has curve 0 or 1 (2 << curve)
        FLAG_ANIMATED = 0x8,
        FLAG_FLASH_ROWS = 0x10,   // has rows for flash slot 0 or 1 (0x10 << slot)
        FLAG_FLASH = 0x8000       // a flash blend runs
    };
    // Rows of mValues: the values of the two curves, their copies from before the flash, and the output.
    enum Row { ROW_CURVE = 0, ROW_SAVED = 2, ROW_OUT = 4, ROW_NUM = 5 };

    void init(const CScnEnvLgtFilterDesc* src, const u8* resource);
    int applyBlend(CScnBlend* blend, int row);
    int applyBloom(CScnBloomBase* bloom, int row);
    void updateValues(u32 time, int idx, float val);
    void saveValues();
    bool checkFlag(u32 mask) const { return (mFlags & mask) != 0; }

    u16 mSrcFlags;                            // +0x00 flags of the description
    u16 mType;                                // +0x02
    u16 mBlendMode;                           // +0x04
    u16 mBlendFormat;                         // +0x06 texture format of a blend filter
    u16 mHalfSize;                            // +0x08
    u16 mBloomFormat;                         // +0x0A texture format of a bloom filter
    u16 mBlurFormat;                          // +0x0C
    u16 mFourTap;                             // +0x0E
    u16 mTileDivisor;                         // +0x10
    u16 mValueNum;                            // +0x12 used values in a row
    u16 mFlags;                               // +0x14
    u16 mTrackList;                           // +0x16
    int mKeyNum[2];                           // +0x18 keys of the curves
    const CScnEnvLgtFilterCurve* mCurves[2];  // +0x20
    const f32* mFlashRows[2][2];              // +0x28 rows of each curve for the two flash slots
    f32 mValues[ROW_NUM][8];                  // +0x38 colour, then the tint or the bloom parameters
};

// Keys of one animated value.
struct CScnEnvLgtTrack {
    f32 mStartTime;  // +0x00
    f32 mEndTime;    // +0x04
    u16 mSetter;     // +0x08 index into sLgtLightSetters or sLgtFilterSetters
    u16 mKeyNum;     // +0x0A
    u16 mSampler;    // +0x0C index into sLgtTrackSamplers
    u16 _0E;         // +0x0E
    u32 mKeyOffset;  // +0x10 keys
};

// Key of sampleStep.
struct CScnEnvLgtStepKey {
    f32 time;   // +0x00
    f32 value;  // +0x04
};

// Key of sampleHermite.
struct CScnEnvLgtHermiteKey {
    f32 time;      // +0x00
    f32 value;     // +0x04
    f32 outSlope;  // +0x08
    f32 inSlope;   // +0x0C
};

// Returns NULL when `data` is not an 'STGL' resource.
CScnEnvLgtCtrl* scnLgtFactoryCreate(u32 handle, CScnEnvLgtCtrlHeader* data, s32 lightCap);


// Texture formats and tile divisors of the filters.
extern const u32 sLgtFilterFormats[4];
extern const u32 sLgtFilterTileDivisors[4];
