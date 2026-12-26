#pragma once

#include <types.h>
#include <revolution/gx/GXTypes.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CCol3.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/scn/CLight.hpp"
#include "monolib/util/CFlag.hpp"
#include "monolib/scn/ScnColi.hpp"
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

// 'STGL' resource. Offsets count from its first byte. The names of its records are ours (name-guess).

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
    enum Type {
        TYPE_LIGHTS = 1,
        TYPE_FOGS = 2,
        TYPE_ANIM = 3,
        TYPE_FILTERS = 5,
        TYPE_WEATHER_ROWS = 6
    };

    u32 mType;    // +0x00
    u32 mOffset;  // +0x04
};

struct CScnEnvLgtCtrlHeader {
    enum Flag {
        FLAG_KEEP = 0x1,      // is not suspended by an exclusive one, has no light slots
        FLAG_EXCLUSIVE = 0x2
    };

    u32 mMagic;                // +0x00 'STGL'
    u32 pad_04;                // +0x04
    u32 mElemCount;            // +0x08
    u32 mFlags;                // +0x0C
    u32 pad_10[3];             // +0x10
    CScnEnvLgtElem mElems[1];  // +0x1C
};

// Common front of the light rows (ambient / directional / point / spot).
struct CScnEnvLgtLight {
    enum Flag {
        FLAG_LAYERS = 0xF,         // layers that the light belongs to
        FLAG_START_OFF = 0x4000,
        FLAG_ANIM = 0x8000,        // has tracks
        FLAG_KEYS = 0x10000,       // has keys
        FLAG_WEATHER = 0x3C0000      // has colours for weather areas 0-3 (0x40000 << area)
    };

    u16 mId;               // +0x00 light number, see enableLight
    u16 pad_02;
    u32 mFlags;            // +0x04
    CScnEnvLgtCol mColor;  // +0x08 default colour
    f32 mIntensity;        // +0x14 default intensity
    u16 mKeyStart;         // +0x18 first key
    u16 mKeyNum;           // +0x1A key count
    u16 mTrackList;        // +0x1C track list
    u16 mAnimIndex;        // +0x1E animated light, with FLAG_ANIM
    u16 mStateIndex;       // +0x20 current state, with FLAG_KEYS
    u16 mPrevStateIndex;   // +0x22 state saved for a change of the weather
    u32 mWeatherRow;       // +0x24 first value in the weather rows
};

// Ambient light (0x30 bytes).
struct CScnEnvLgtAmbient {
    CScnEnvLgtLight mLight;  // +0x00
    u8 pad_28[0x08];
};

// Directional light (0x3C bytes).
struct CScnEnvLgtDirLight {
    CScnEnvLgtLight mLight;  // +0x00
    u8 pad_28[0x08];
    CScnEnvLgtVec mDir;      // +0x30
};

// Common front of the point and spot lights.
struct CScnEnvLgtPosLight {
    CScnEnvLgtLight mLight;  // +0x00
    u8 pad_28[0x08];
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
    enum Flag {
        FLAG_PREV_STATES = 0x1,
        FLAG_ANIM_LIGHTS = 0x2
    };

    u32 mFlags;           // +0x00
    u32 mAmbientNum;      // +0x04 ambient lights
    u32 mAmbientOffset;   // +0x08
    u32 mDirNum;          // +0x0C directional lights
    u32 mDirOffset;       // +0x10
    u32 mPointNum;        // +0x14 point lights
    u32 mPointOffset;     // +0x18
    u32 mSpotNum;         // +0x1C spot lights
    u32 mSpotOffset;      // +0x20
    u8 pad_24[0x04];      // +0x24
    u32 mKeyOffset;       // +0x28 light keys
    u8 pad_2C[0x10];      // +0x2C
    u32 mSphereNum;       // +0x3C sphere count (0: no sphere tree)
    u32 mSphereOffset;    // +0x40 spheres
    u8 pad_44[0x04];      // +0x44
    u32 mSphereIdOffset;  // +0x48 light and child numbers
    u32 mStateNum;        // +0x4C current states
    u32 mPrevStateNum;    // +0x50 saved states
    u32 mAnimLightNum;    // +0x54 animated lights
};

// Key of a light's colour track (0x20 bytes); times are in minutes.
struct CScnEnvLgtLightKey {
    enum Flag { FLAG_OFF = 0x1 };

    CScnEnvLgtCol mColor;  // +0x00
    f32 mIntensity;        // +0x0C
    u16 mTime;             // +0x10
    u16 mFade;             // +0x12 fade-in time
    u16 mFlags;            // +0x14
    u8 pad_16[0x0A];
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
    enum Flag {
        FLAG_FOGS = 0x1,        // there is a fog indoors and one outdoors
        FLAG_PREV_STATES = 0x2
    };

    u16 mFlags;         // +0x00
    u16 mFogId;         // +0x02 scene fog that is used indoors; outdoors it is 0
    u32 mFogNum;        // +0x04 fog entries
    u32 mFogOffset;     // +0x08
    u8 pad_0C[0x04];    // +0x0C
    u32 mKeyOffset;     // +0x10 fog keys
    u32 mStateNum;      // +0x14 current states
    u32 mPrevStateNum;  // +0x18 saved states
};

// Fog entry (0x3C bytes).
struct CScnEnvLgtFog {
    enum Flag { FLAG_WEATHER = 0x1E };  // has values for weather areas 0-3 (2 << area)

    u32 pad_00;
    u32 mFlags;            // +0x04
    u16 mKeyStart;         // +0x08 first key
    u16 mKeyNum;           // +0x0A
    u8 pad_0C[0x04];
    u16 mStateIndex;       // +0x10 current state
    u16 mPrevStateIndex;   // +0x12 state saved for a change of the weather
    u32 mWeatherRow;       // +0x14 first value in the weather rows
    u16 pad_18;            // +0x18
    u16 pad_1A;
    u8 pad_1C[0x08];
    CScnEnvLgtCol mColor;  // +0x24 default colour
    f32 mStart;            // +0x30 default start
    f32 mEnd;              // +0x34 default end
    u16 mFogId;            // +0x38 scene fog id
    u16 pad_3A;
};

// Fog key (0x24 bytes).
struct CScnEnvLgtFogKey {
    CScnEnvLgtCol mColor;  // +0x00
    f32 mStart;            // +0x0C
    f32 mEnd;              // +0x10
    u16 mTime;             // +0x14
    u16 mFade;             // +0x16 fade-in time
    u8 pad_18[0x0C];
};

// Tracks of one light or filter.
struct CScnEnvLgtTrackList {
    u16 mTrackNum;     // +0x00
    u16 pad_02;        // +0x02
    u32 mTrackOffset;  // +0x04 CScnEnvLgtTrack records
    u32 pad_08;        // +0x08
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
    // name-guess; BLEND_INVERT gives the opposite of the picture
    enum BlendMode { BLEND_NORMAL, BLEND_ADD, BLEND_SUBTRACT, BLEND_INVERT };

    // name-guess
    enum Flag {
        FLAG_CURVES_1 = 0x1,        // has a curve for outdoors
        FLAG_CURVES_2 = 0x2,        // has a curve for indoors
        FLAG_ANIMATED = 0x4,        // has mTrackList
        FLAG_WEATHER_ROWS_1 = 0x8,  // has rows for the two weather areas
        FLAG_WEATHER_ROWS_2 = 0x10
    };

    u32 mFlags;           // +0x00
    u32 mKeyNum[2];       // +0x04
    u32 mCurveOffset[2];  // +0x0C
    u16 mType;            // +0x14
    u16 mBlendMode;       // +0x16 BlendMode
    u16 mBlendFormat;     // +0x18
    u16 mHalfSize;        // +0x1A
    u16 mBloomFormat;     // +0x1C
    u16 mBlurFormat;      // +0x1E
    u16 mFourTap;         // +0x20
    u16 mTileDivisor;     // +0x22
    u16 mValueNum;        // +0x24
    u16 mTrackList;       // +0x26
    f32 mValues[8];       // +0x28
    u8 pad_48[0x10];      // +0x48
    u32 mWeatherRowOffset;  // +0x58
};

// Filter control block (element type 5).
struct CScnEnvLgtFilterCtl {
    // name-guess
    enum Flag {
        FLAG_BLEND = 0x1,        // kinds of filters that there are
        FLAG_SCENE_BLOOM = 0x2,
        FLAG_BLOOM = 0x4,
        FLAG_ANIMATED = 0x10
    };

    u32 mFlags;                        // +0x00
    u32 mFilterNum;                    // +0x04
    u8 pad_08[0x08];                   // +0x08
    CScnEnvLgtFilterDesc mFilters[1];  // +0x10
};

// Runtime data

// Light set from outside (CScnEnvLgtCtrlResList).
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
        FLAG_SUN = 0x2,         // name-guess: the first directional light that changes with the time
        FLAG_MODEL_COLOR = 0x4  // models outdoors take mModelSunColor instead of the colour
    };

    f32 getF() const { return mIntensity; }

    ml::CCol3 mColor;  // +0x00
    f32 mIntensity;    // +0x0C
    CFlag32 mFlags;    // +0x10
};

// Current state of a fog (0x1C bytes).
struct CScnEnvLgtFogState {
    enum Flag { FLAG_TYPE_SAVED = 0x1 };

    ml::CCol3 mColor;    // +0x00
    f32 mStart;          // +0x0C
    f32 mEnd;            // +0x10
    GXFogType mFogType;  // +0x14 fog type of the scene, once saved
    u16 mFlags;          // +0x18
};

// Animated light (0x40 bytes), rebuilt every frame by animateLights.
struct CScnEnvLgtAnimLight {
    enum Flag { FLAG_OFF = 0x1 };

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
    u32 mFlags;            // +0x3C
};

// The fogs indoors and outdoors.
struct CScnEnvLgtFogs {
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

    virtual void advance(float step);
    virtual void updateSlots(const ml::CVec3* src);
    virtual void setAnimSpeed(float val);
    virtual float getAnimSpeed();
    virtual float getAnimTime();
    virtual void setAnimTime(float val);
    virtual float getAnimLength();
    virtual void setTime(u32 val);
    virtual void exportAmbient(CLightEnv* env);
    virtual void exportLights(CLightEnv* env, const ml::CVec3* pos);
    virtual void importFogs(nw4r::g3d::ScnRoot* root, u32 monochrome);
    virtual bool getMapAmbient(ml::CCol4* out) const;
    virtual bool getIndoorAmbient(ml::CCol4* out) const;
    virtual void exportModelAmbient(CScnEnvLgtData* data);
    virtual u32 exportModelLights(CScnEnvLgtData* data, const ml::CVec3* pos, u32 index, float radius);
    virtual void loadIndoorFog(nw4r::g3d::ScnRoot* root);
    virtual void loadOutdoorFog(nw4r::g3d::ScnRoot* root);
    virtual void loadBlendedFog(nw4r::g3d::ScnRoot* root, float indoorRate);
    virtual int applyBlend(CScnBlend* blend, int indoor);
    virtual int applySceneBloom(CScnBloomView* view, int indoor);
    virtual int applyBloom(CScnBloom* bloom, int indoor);
    virtual void setWeather(int enable, int area, float frames);
    virtual bool isRunning();
    virtual void setActive(int active);
    virtual void setSuspended(int suspended);
    virtual void enableLight(int id, int enable);
    virtual void fadeLight(int id, int fadeIn, float frames);
    virtual void getActiveFog(u32* out);
    virtual bool isKept();
    virtual bool isExclusive();
    virtual void enableSlots(int enable, int indoor);
    virtual void setDirectionalSlot(int indoor, int index, const ml::CVec3* dir, const ml::CCol3* color);
    virtual void setPointSlot(int indoor, int index, const ml::CCol3* color, float radius);
    virtual void clearSlot(int indoor, int index);
    virtual void setSlotWindow(int indoor, int index, int startHour, int startMinute, int endHour,
                               int endMinute, int fadeMinutes);
    virtual void clearSlotWindow(int indoor, int index);
    virtual void pickSunLight(int enable);

    enum Flag {
        FLAG_BLEND = 0x1,              // has a blend filter
        FLAG_SCENE_BLOOM = 0x2,        // has a scene bloom filter
        FLAG_BLOOM = 0x4,              // has a bloom filter
        FLAG_WEATHER = 0x8,            // the weather of an area is selected
        FLAG_WEATHER_LIGHT = 0x10,     // the lights show it
        FLAG_WEATHER_FOG = 0x20,       // the fogs show it
        FLAG_UPDATED = 0x40,           // the states are valid
        FLAG_ANIM = 0x80,              // has an animation
        FLAG_ANIM_HOLD = 0x100,        // the animation stops at its end
        FLAG_MAP_AMBIENT = 0x200,      // mMapAmbient is valid
        FLAG_INDOOR_AMBIENT = 0x400,   // mIndoorAmbient is valid
        FLAG_OUTDOOR_SLOTS = 0x800,    // models outdoors get light slots 0 and 1
        FLAG_INDOOR_SLOTS = 0x1000,    // models indoors get light slots 2 and 3
        FLAG_FADE_IN = 0x2000,         // a light fades in
        FLAG_FADE_OUT = 0x4000,        // a light fades out
        FLAG_MODEL_COLOR = 0x8000,     // the lights are for a model outdoors: use mModelSunColor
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

    enum { LIGHT_ID_NUM = 0x140 };
    enum { FOG_INDOOR, FOG_OUTDOOR, FOG_NUM };  // mFogs

    u32 mFlags;                              // +0x04
    u8* mBuffer;                             // +0x08 owned buffer holding every array below that is not in the resource
    CScnEnvLgtLightState* mLightStates;      // +0x0C current light colours
    CScnEnvLgtFogState* mFogStates;          // +0x10 current fogs
    CScnEnvLgtFilter* mFilters;              // +0x14 blend / bloom filter entries
    CScnEnvLgtLightState* mPrevLightStates;  // +0x18 light colours before the weather changed
    CScnEnvLgtFogState* mPrevFogStates;      // +0x1C fogs before the weather changed
    CScnEnvLgtAnimLight* mAnimLights;        // +0x20 animated lights
    CScnEnvLgtSlot* mSlots;                  // +0x24 two pairs of light slots
    u32* mOffBits;                           // +0x28 LIGHT_ID_NUM bits: lights that are switched off
    const u8* mResource;                     // +0x2C
    const CScnEnvLgtLightCtl* mLightCtl;     // +0x30
    const CScnEnvLgtLightKey* mLightKeys;    // +0x34
    const CScnEnvLgtSphere* mSpheres;        // +0x38
    const u16* mSphereIds;                   // +0x3C
    const CScnEnvLgtFogCtl* mFogCtl;         // +0x40
    const CScnEnvLgtFogKey* mFogKeys;        // +0x44
    const CScnEnvLgtFilterCtl* mFilterCtl;   // +0x48
    const CScnEnvLgtAnimCtl* mAnimCtl;       // +0x4C
    const f32* mWeatherRows;                 // +0x50 colours of the weather areas
    ml::CCol4 mMapAmbient;                   // +0x54 ambient light of CLightEnv::SLOT_MAP_AMBIENT
    ml::CCol4 mIndoorAmbient;                // +0x64 ambient light of CLightEnv::SLOT_INDOOR
    f32 mWeights[7];                           // +0x74 always 1, never read (name-guess)
    ml::CCol3 mModelSunColor;                // +0x90 colour of the sun on models outdoors: grey at its first key
    ml::CCol3 mPrevModelSunColor;            // +0x9C the same before the weather changed
    s32 mTime;                               // +0xA8 time of day, in seconds
    s32 mLightCap;                           // +0xAC highest number of lights
    f32 mFadeTime;                           // +0xB0 light fade: elapsed
    f32 mFadeLength;                         // +0xB4 light fade: length
    f32 mFadeWeight;                         // +0xB8 light fade: weight
    s16 mFadeLightId;                        // +0xBC light fade: light id, -1 when idle
    s16 mWeatherArea;                        // +0xBE 0: WEATHER_AREA_A, 1: WEATHER_AREA_B
    f32 mWeatherWeight;                      // +0xC0 share of the new weather, rises to 1
    f32 mWeatherStep;                        // +0xC4 per frame
    f32 mAnimTime;                           // +0xC8 animation time
    f32 mSpeed;                              // +0xCC animation speed
    ml::CVec3 mPos;                          // +0xD0 lit position
    u32 mLayerBit;                           // +0xDC layer bit of the lights being gathered
    u32 mOtherLayers;                        // +0xE0 point and spot lights with exactly these layers are gathered too
    s32 mLightNum;                           // +0xE4 gathered lights
    s32 mFirstSphereLight;                   // +0xE8 gathered lights before the sphere tree
    f32 mRadius;                             // +0xEC radius around mPos
    CScnEnvLgtFogs mFogs;                    // +0xF0
    f32 mLightDistSq[8];                     // +0x110 gathered lights: squared distance to mPos
    f32 mLightPriority[8];                   // +0x130 gathered lights: priority
    u16 mLightRow[8];                        // +0x150 gathered lights: row index
    u8 mLightIsSpot[8];                      // +0x160 gathered lights: 0 point light, else spot light
    bool isLightOff(int id) const { return (mOffBits[id >> 5] & (1 << (id & 31))) != 0; }
    void setLightOff(int id) { mOffBits[id >> 5] |= 1 << (id & 31); }
    void updateAnim(float f);
    void updateAmbient(CLightEnv* env);
    int setupDirLight(CLight* light, const CScnEnvLgtDirLight* row);
    int setupPointLight(CLight* light, const CScnEnvLgtPointLight* row, float intensity);
    int setupSpotLight(CLight* light, const CScnEnvLgtSpotLight* row, float intensity);
    void gatherSlotLights(CLight* lights, int indoor);
    int getLightColor(ml::CCol4* out, const CScnEnvLgtLight* light, float intensity);
    void updateStates(float step);
    void updateFilters();
    void updateLightState(const CScnEnvLgtLight* light);
    void updateFogState(const CScnEnvLgtFog* fog);
    void blendWeatherFog(f32* color, f32* start, f32* end, f32 prevWeight, f32 weight, u32 firstRow, u32 rowIdx);
    void saveStates();
    u32 gatherLights(CLight* light, u32 layer, u32 otherLayers);
    void gatherSphereLights(const CScnEnvLgtSphere* sphere);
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

    void init(const u8* resource, const CScnEnvLgtAnimCtl* animCtl, f32 time, const CScnEnvLgtLightState* lightStates);
    void animateLights(const CScnEnvLgtLightCtl* data, CScnEnvLgtAnimLight* dst);
    void animateLight(CScnEnvLgtAnimLight* dst, const CScnEnvLgtLight* item, f32 f);
    void animateFilter(CScnEnvLgtFilter* filter);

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


// Values of a filter from one time of day on; times are in minutes.
struct CScnEnvLgtFilterKey {
    u16 mTime;        // +0x00
    u16 mFade;        // +0x02
    u8 pad_04[4];
    f32 mValues[10];  // +0x08
};

struct CScnEnvLgtFilterCurve {
    u8 pad_00[0x08];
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
        FLAG_CURVE_0 = 0x2,
        FLAG_CURVES = 0x6,        // has curve 0 or 1 (FLAG_CURVE_0 << curve)
        FLAG_ANIMATED = 0x8,
        FLAG_WEATHER_ROWS = 0x10, // has rows for weather area 0 or 1 (0x10 << area)
        FLAG_WEATHER = 0x8000     // the weather of an area is in the values
    };
    // Rows of mValues: the values of the two curves (outdoors and indoors), their copies from before the
    // weather changed, and the output.
    enum Row { ROW_CURVE = 0, ROW_SAVED = 2, ROW_OUT = 4, ROW_NUM = 5 };

    void init(const CScnEnvLgtFilterDesc* src, const u8* resource);
    int applyBlend(CScnBlend* blend, int indoor);
    int applyBloom(CScnBloomBase* bloom, int indoor);
    void updateValues(u32 time, int weather, float weight);
    void saveValues();
    bool checkFlag(u32 mask) const { return (mFlags & mask) != 0; }

    u16 mSrcFlags;                            // +0x00 flags of the description
    u16 mType;                                // +0x02
    u16 mBlendMode;                           // +0x04 CScnEnvLgtFilterDesc::BlendMode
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
    const f32* mWeatherRows[2][2];            // +0x28 rows of each curve for the two weather areas
    f32 mValues[ROW_NUM][8];                  // +0x38 colour, then the tint or the bloom parameters
};

// Keys of one animated value.
struct CScnEnvLgtTrack {
    f32 mStartTime;  // +0x00
    f32 mEndTime;    // +0x04
    u16 mSetter;     // +0x08 index into sLgtLightSetters or sLgtFilterSetters
    u16 mKeyNum;     // +0x0A
    u16 mSampler;    // +0x0C index into sLgtTrackSamplers
    u16 pad_0E;      // +0x0E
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
CScnEnvLgtCtrl* createEnvLgtCtrl(u32 handle, CScnEnvLgtCtrlHeader* data, s32 lightCap);


// Texture formats and tile divisors of the filters.
extern const u32 sLgtFilterFormats[4];
extern const u32 sLgtFilterTileDivisors[4];
