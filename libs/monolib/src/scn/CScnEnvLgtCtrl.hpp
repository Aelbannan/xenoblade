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
#include "libs/monolib/src/scn/CScnLightMan.hpp"  // CScnLightMan (scnLgtRefreshLightMan light-manager slot)
#include "libs/monolib/src/scn/CScnBlend.hpp"  // real CScnBlend ctor
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"  // env-controller list owner (CScn::mLgtCtrl)
#include "libs/monolib/src/scn/IScnEnvCtl.hpp"  // light-ring item interface

class CScnBloomBase;
class CScnVirtualLight;      // CScnVirtualLight.hpp
class CScnCameraMan;         // CScnCameraMan.hpp (+0x68 camera work / findItem)
class CLightEnv;             // CLightEnv.hpp
class CScnEnvLgtData;        // code_804BF59C.hpp
namespace nw4r { namespace g3d { class ScnRoot; } }

// ---------------------------------------------------------------------------
// Resource blob ('STGL'). Offsets inside the blob count from its first byte.
// ---------------------------------------------------------------------------

// The records of the blob are plain structs, without base classes or members that have a constructor:
// only then does the compiler treat a `const` pointer parameter's target as read-only, as retail does.

// Three floats of a record, a position or a direction. (name-guess)
struct CScnEnvLgtCtrlVec {
    f32 x, y, z;
    operator const ml::CVec3&() const { return reinterpret_cast<const ml::CVec3&>(*this); }
};

// Three floats of a record, a colour. (name-guess)
struct CScnEnvLgtCtrlCol {
    f32 r, g, b;
    operator const ml::CCol3&() const { return reinterpret_cast<const ml::CCol3&>(*this); }
};

// One element of the blob: a type word and the offset of its control block.
struct CScnEnvLgtCtrlCtorElem {
    u32 mType;    // +0x00 (1 lights, 2 fog, 3 timeline, 5 filters, 6 blend rows)
    u32 mOffset;  // +0x04
};

struct CScnEnvLgtCtrlHeader {
    u32 mMagic;                       // +0x00 'STGL'
    u32 _04;                          // +0x04
    u32 mElemCount;                   // +0x08
    u32 mFlags;                       // +0x0C (bit 0: no light slots, bit 1 -> controller flag 0x20000000)
    u32 _10[3];                       // +0x10
    CScnEnvLgtCtrlCtorElem mElems[1]; // +0x1C
};

// Common front of the light rows (ambient / directional / point / spot).
struct CScnEnvLgtCtrlLgtEntry {
    u16 id;            // +0x00 bit index into the controller's off-bits
    u16 _02;
    u32 flags;         // +0x04
    CScnEnvLgtCtrlCol mColor;  // +0x08 default colour
    f32 weight;        // +0x14 default intensity
    u16 start;         // +0x18 first key (mLgtKeys)
    u16 count;         // +0x1A key count
    u16 handler;       // +0x1C work-handler table index
    u16 entry40;       // +0x1E animated row (mRows)
    u16 sel20;         // +0x20 current item (mItems)
    u16 sel22;         // +0x22 saved item (mPrevItems)
    u32 rowBase;       // +0x24 first word in mBlendRows
};

// Ambient light (0x30 bytes).
struct CScnEnvLgtCtrlLgtEntry30 {
    CScnEnvLgtCtrlLgtEntry mLight; // +0x00
    u8 _28[0x08];
};

// Directional light (0x3C bytes).
struct CScnEnvLgtCtrlLgtEntry3C {
    CScnEnvLgtCtrlLgtEntry mLight; // +0x00
    u8 _28[0x08];
    CScnEnvLgtCtrlVec mDir;    // +0x30
};

// Common front of the point and spot lights.
struct CScnEnvLgtCtrlLgtPosEntry {
    CScnEnvLgtCtrlLgtEntry mLight; // +0x00
    u8 _28[0x08];
    CScnEnvLgtCtrlVec mPos;    // +0x30
    f32 outer;         // +0x3C outer radius
    f32 inner;         // +0x40 inner radius
};

// Point light (0x50 bytes).
struct CScnEnvLgtCtrlLgtEntry50 {
    CScnEnvLgtCtrlLgtPosEntry mPoint; // +0x00
    GXDistAttnFn attnFn; // +0x44
    f32 attnRef;         // +0x48 ref distance
    f32 attnRefBright;   // +0x4C ref brightness
};

// Spot light (0x64 bytes).
struct CScnEnvLgtCtrlLgtEntry64 {
    CScnEnvLgtCtrlLgtPosEntry mPoint; // +0x00
    CScnEnvLgtCtrlVec mDir;      // +0x44
    GXDistAttnFn attnFn; // +0x50
    f32 attnRef;         // +0x54
    f32 attnRefBright;   // +0x58
    GXSpotFn spotFn;     // +0x5C
    f32 cutoff;          // +0x60
};

// Light control block (element type 1).
struct CScnEnvLgtCtrlCtorCtl {
    u32 mFlags;     // +0x00 (bit 0: mCount18 is valid, bit 1: mCount20 is valid)
    u32 mCountA;    // +0x04 ambient lights
    u32 mBaseA;     // +0x08
    u32 mCountB;    // +0x0C directional lights
    u32 mBaseB;     // +0x10
    u32 mCountC;    // +0x14 point lights
    u32 mBaseC;     // +0x18
    u32 mCountD;    // +0x1C spot lights
    u32 mBaseD;     // +0x20
    u8 _24[0x04];   // +0x24
    u32 mOff34;     // +0x28 light keys
    u8 _2C[0x10];   // +0x2C
    u32 mFlag38;    // +0x3C sphere count (0: no sphere tree)
    u32 mOff38;     // +0x40 spheres
    u8 _44[0x04];   // +0x44
    u32 mOff3C;     // +0x48 sphere index table
    u32 mCount0C;   // +0x4C current items
    u32 mCount18;   // +0x50 saved items
    u32 mCount20;   // +0x54 animated rows
};

// Key of a light's colour track (0x20 bytes); times are in seconds (* 60 frames).
struct CScnEnvLgtCtrlScanRow {
    CScnEnvLgtCtrlCol mColor;  // +0x00
    f32 f;             // +0x0C intensity
    u16 mTime;         // +0x10
    u16 mFade;         // +0x12 fade-in time
    u16 mFlags;        // +0x14 (bit 0: light off)
    u8 _16[0x0A];
};

// Bounding sphere over point / spot lights and child spheres (0x20 bytes).
struct CScnEnvLgtCtrlLgtGate {
    CScnEnvLgtCtrlVec mCenter;  // +0x00
    f32 mRadius;        // +0x0C
    u32 mChildStart;    // +0x10 first child sphere id (u16 index into the id table)
    s32 mChildCount;    // +0x14
    u32 mLightStart;    // +0x18 first light id pair (u16 index into the id table)
    s32 mLightCount;    // +0x1C
};

// Light reference of a sphere: the light type and its row.
struct CScnEnvLgtCtrlLgtIdPair {
    u16 sel;   // +0x00 (0 point light, else spot light)
    u16 idx;   // +0x02
};

// Fog control block (element type 2).
struct CScnEnvLgtCtrlFogGate {
    u16 mFlags;    // +0x00 (bit 0: the two view fogs are in use, bit 1: saved rows)
    u16 mFogCount; // +0x02 fog id of view 0 (scnLgtGetFogCount, scnLgtRefreshFogList)
    u32 mCount;    // +0x04 fog entries
    u32 mOffset;   // +0x08
    u8 _0C[0x04];  // +0x0C
    u32 mOff44;    // +0x10 fog keys
    u32 mCount10;  // +0x14 current rows
    u32 mCount1C;  // +0x18 saved rows
};

// Fog entry (0x3C bytes).
struct CScnEnvLgtCtrlFogEnt {
    u32 _00;
    u32 flags;      // +0x04 (2 << slot: the slot has rows in mBlendRows)
    u16 keyStart;   // +0x08 first key (mFogKeys)
    u16 keyCount;   // +0x0A
    u8 _0C[0x04];
    u16 idxSrc;     // +0x10 current row (mFogRows)
    u16 idxDst;     // +0x12 saved row (mPrevFogRows)
    u32 colBase;    // +0x14 first word in mBlendRows
    u16 field_0x18; // +0x18
    u16 _1A;
    u8 _1C[0x08];
    CScnEnvLgtCtrlCol color;  // +0x24 default colour
    f32 start;      // +0x30 default start
    f32 end;        // +0x34 default end
    u16 fogIdx;     // +0x38 scene fog id
    u16 _3A;
};

// Fog key (0x24 bytes).
struct CScnEnvLgtCtrlFogKey {
    CScnEnvLgtCtrlCol color;  // +0x00
    f32 start;        // +0x0C
    f32 end;          // +0x10
    u16 time;         // +0x14
    u16 fade;         // +0x16 fade-in time
    u8 _18[0x0C];
};

// Handler list selected by a row's handler index (0xC bytes).
struct CScnEnvLgtCtrlWorkTable {
    u16 count;   // +0x00
    u16 _02;     // +0x02
    u32 offset;  // +0x04 CScnEnvLgtCtrlGrad rows
    u32 _08;     // +0x08
};

// Animation control block (element type 3).
struct CScnEnvLgtCtrlLgtLimit {
    u8 _00[0x08];                       // +0x00
    f32 mLength;                        // +0x08 end of the animation
    u8 _0C[0x0C];                       // +0x0C
    CScnEnvLgtCtrlWorkTable mTables[1]; // +0x18
};

// Source blob consumed by scnLgtBuildHeader: flags word at +0x00 (bits 0..4),
// u32 pairs at +0x04/+0x0C, u16 words at +0x14..+0x26, an 8-float row at
// +0x28 and a +0x58 base offset added to the caller's base pointer.
struct CScnEnvLgtCtrlLgtSrc {
    u32 field_0x00;    // +0x00
    u32 field_0x04[2]; // +0x04
    u32 field_0x0C[2]; // +0x0C
    u16 field_0x14;    // +0x14
    u16 field_0x16;    // +0x16
    u16 field_0x18;    // +0x18
    u16 field_0x1A;    // +0x1A
    u16 field_0x1C;    // +0x1C
    u16 field_0x1E;    // +0x1E
    u16 field_0x20;    // +0x20
    u16 field_0x22;    // +0x22
    u16 field_0x24;    // +0x24
    u16 field_0x26;    // +0x26
    f32 field_0x28[8]; // +0x28
    u8 _48[0x10];      // +0x48 gap before the +0x58 word
    u32 field_0x58;    // +0x58
};

// Filter control block (element type 5).
struct CScnEnvLgtCtrlLgtCtl {
    u32 field_0x00;   // +0x00 flags (bits 0/1/2 -> controller flags 1/2/4, bit 4: animated)
    u32 mCount;       // +0x04
    u8 _08[0x08];     // +0x08
    CScnEnvLgtCtrlLgtSrc mSrc[1];  // +0x10
};

// ---------------------------------------------------------------------------
// Runtime rows
// ---------------------------------------------------------------------------

// Light slot set from outside through the scnLgt*Slot* members (0x30 bytes).
struct CScnEnvLgtCtrlLgtSlot {
    ml::CCol3 mColor;                   // +0x00 current (curve-blended) colour
    ml::CCol3 mBaseColor;               // +0x0C base colour (scnLgtWriteSlotScale)
    ml::CVec3 field_0x18;               // +0x18 position / direction
    f32 field_0x24;                     // +0x24 radius (scnLgtWriteSlotScale)
    u16 field_0x28;                     // +0x28 control flags
    u16 field_0x2A;                     // +0x2A curve start
    u16 field_0x2C;                     // +0x2C curve end
    u16 field_0x2E;                     // +0x2E curve fade
};

// Current colour of a light (0x14 bytes).
struct CScnEnvLgtCtrlLgtItem20 {
    f32 getF() const { return f; }

    ml::CCol3 mColor; // +0x00
    f32 f;            // +0x0C intensity
    CFlag32 mFlags;   // +0x10 bit 0: off, bit 1: held by a flash, bit 2: flash colour valid
};

// Current state of a fog (0x1C bytes).
struct CScnEnvLgtCtrlRow1C {
    ml::CCol3 mColor;     // +0x00
    f32 field_0x0C;       // +0x0C start
    f32 field_0x10;       // +0x10 end
    GXFogType mFogType;   // +0x14 fog type of the scene, once saved
    u16 field_0x18;       // +0x18 flags (bit 0: fog type saved)
};

// Animated light (0x40 bytes), rebuilt every frame by scnLgtPushControlRows.
struct CScnEnvLgtCtrlWorkDst40 {
    f32 getAttnRef() const { return mAttnRef; }
    f32 getAttnRefBright() const { return mAttnRefBright; }
    f32 getWeight() const { return mWeight; }

    ml::CVec3 mPos;        // +0x00
    ml::CVec3 mDir;        // +0x0C
    ml::CCol3 mColor;      // +0x18
    f32 mWeight;           // +0x24
    f32 mAttnRef;          // +0x28
    f32 mAttnRefBright;    // +0x2C
    f32 mCutoff;           // +0x30
    GXDistAttnFn mAttnFn;  // +0x34
    GXSpotFn mSpotFn;      // +0x38
    u32 mFlags;            // +0x3C (bit 0: off)
};

// Fog of the two views (scnLgtPushFogView0 / scnLgtPushFogView1).
struct CScnEnvLgtCtrlFogData {
    GXColor mColor[2];   // +0x00
    GXFogType mType[2];  // +0x08
    f32 mStart[2];       // +0x10
    f32 mEnd[2];         // +0x18
};

struct CScnEnvLgtCtrlLgtTypeEntry;
struct CScnEnvLgtCtrlGrad;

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

    u32 field_0x04;                          // +0x04 control flags
    void* mBuffer;                           // +0x08 owned buffer holding every array below that is not in the resource
    CScnEnvLgtCtrlLgtItem20* mItems;         // +0x0C current light colours
    CScnEnvLgtCtrlRow1C* mFogRows;           // +0x10 current fogs
    CScnEnvLgtCtrlLgtTypeEntry* mTypeEntries;  // +0x14 blend / bloom filter entries
    CScnEnvLgtCtrlLgtItem20* mPrevItems;     // +0x18 light colours saved when a flash starts
    CScnEnvLgtCtrlRow1C* mPrevFogRows;       // +0x1C fogs saved when a flash starts
    CScnEnvLgtCtrlWorkDst40* mRows;          // +0x20 animated lights
    CScnEnvLgtCtrlLgtSlot* mSlots;           // +0x24 two pairs of light slots
    u32* mOffBits;                           // +0x28 0x140 bits: lights that are switched off
    const u8* mResource;                     // +0x2C
    const CScnEnvLgtCtrlCtorCtl* mLgtCtl;    // +0x30
    const CScnEnvLgtCtrlScanRow* mLgtKeys;   // +0x34
    const CScnEnvLgtCtrlLgtGate* mSpheres;   // +0x38
    const u16* mSphereIds;                   // +0x3C
    const CScnEnvLgtCtrlFogGate* mFogCtl;    // +0x40
    const CScnEnvLgtCtrlFogKey* mFogKeys;    // +0x44
    const CScnEnvLgtCtrlLgtCtl* mTypeCtl;    // +0x48
    const CScnEnvLgtCtrlLgtLimit* mAnimCtl;  // +0x4C
    const f32* mBlendRows;                   // +0x50 colours of the flash slots
    ml::CCol4 mAmb54;                        // +0x54 ambient colour of env slot 1
    ml::CCol4 mAmb64;                        // +0x64 ambient colour of env slot 3
    f32 mFlashWeights[7];                    // +0x74 initialized to 1.0f by the ctor
    ml::CCol3 mColor90;                      // +0x90 flash-center colour
    ml::CCol3 mColor9C;                      // +0x9C flash-center colour saved when a flash starts
    s32 field_0xA8;                          // +0xA8 current frame of the day (scnLgtSetBound)
    s32 field_0xAC;                          // +0xAC light-count cap
    f32 field_0xB0;                          // +0xB0 light fade: elapsed
    f32 field_0xB4;                          // +0xB4 light fade: length
    f32 field_0xB8;                          // +0xB8 light fade: weight
    s16 field_0xBC;                          // +0xBC light fade: light id, -1 when idle
    s16 field_0xBE;                          // +0xBE flash slot
    f32 field_0xC0;                          // +0xC0 flash weight
    f32 field_0xC4;                          // +0xC4 flash weight step
    f32 field_0xC8;                          // +0xC8 animation time
    f32 field_0xCC;                          // +0xCC animation speed
    ml::CVec3 mPos;                          // +0xD0 lit position
    u32 field_0xDC;                          // +0xDC layer bit of the lights being gathered
    u32 field_0xE0;                          // +0xE0 light group being gathered
    s32 field_0xE4;                          // +0xE4 gathered lights
    s32 field_0xE8;                          // +0xE8 gathered lights before the sphere tree
    f32 field_0xEC;                          // +0xEC radius around mPos
    CScnEnvLgtCtrlFogData mFog;              // +0xF0
    f32 field_0x110[8];                      // +0x110 gathered lights: squared distance
    f32 field_0x130[8];                      // +0x130 gathered lights: priority
    u16 field_0x150[8];                      // +0x150 gathered lights: row index
    u8 field_0x160[8];                       // +0x160 gathered lights: 0 point light, else spot light
    bool isLightOff(int id) const { return (mOffBits[id >> 5] & (1 << (id & 31))) != 0; }
    void setLightOff(int id) { mOffBits[id >> 5] |= 1 << (id & 31); }
    void StepWorkBlob(float f);
    void scnLgtRebuildSlotColors(CLightEnv* env);
    int scnLgtApplyLightCmd(CLight* view, const CScnEnvLgtCtrlLgtEntry3C* ctl);
    int scnLgtApplyLightCmdScaled(CLight* view, const CScnEnvLgtCtrlLgtEntry50* ctl, float intensity);
    int scnLgtApplyLightCmdEx(CLight* view, const CScnEnvLgtCtrlLgtEntry64* ctl, float intensity);
    void scnLgtPushSlotLights(CLight* lights, int flag);
    int scnLgtFillLightVec4(ml::CCol4* out, const CScnEnvLgtCtrlLgtEntry* ctl, float intensity);
    void scnLgtDispatchFadeEntries(float f);
    void scnLgtEvalTypeFades(); // name-guess: inline, the last loop of scnLgtDispatchFadeEntries
    void scnLgtRefreshEntryFade(const CScnEnvLgtCtrlLgtEntry* item);
    void scnLgtWalkFogGateEntry(const CScnEnvLgtCtrlFogEnt* ent);
    void scnLgtBlendRow5(f32* out4, f32* out5, f32* out6, f32 prevWeight, f32 scale, u32 col, u32 rowIdx);
    void scnLgtRefreshLightRows();
    u32 scnLgtRecomputeSlotField(CLight* light, u32 slot, u32 reset);
    void scnLgtRankGateLights(const CScnEnvLgtCtrlLgtGate* gate);
};  // sizeof 0x168

// State shared by the animation handlers while one frame is applied.
struct CScnEnvLgtCtrlWorkBlob {
    const u8* mResource;                        // +0x00
    const CScnEnvLgtCtrlLgtLimit* mAnimCtl;     // +0x04
    const CScnEnvLgtCtrlWorkTable* mTables;     // +0x08
    ml::CVec3 mRot;                             // +0x0C rotation of the row being built, in degrees
    const CScnEnvLgtCtrlLgtItem20* mItems;      // +0x18
    f32 mTime;                                  // +0x1C
    u32 field_0x20;                             // +0x20 handler status (bits 0-2: mRot was set, bit 3: colour was set)

    // Table at a byte offset of the resource.
    template <typename T>
    const T* getData(u32 offset) const { return reinterpret_cast<const T*>(mResource + offset); }
    void setRot(const ml::CVec3& rot) { mRot.set(rot.x, rot.y, rot.z); }

    // Handlers of the three tables below.
    void scnLgtPtmfSetF18(CScnEnvLgtCtrlWorkDst40* dst, float v);
    void scnLgtPtmfSetF1C(CScnEnvLgtCtrlWorkDst40* dst, float v);
    void scnLgtPtmfSetF20(CScnEnvLgtCtrlWorkDst40* dst, float v);
    void scnLgtPtmfSetF24(CScnEnvLgtCtrlWorkDst40* dst, float v);
    void scnLgtPtmfStoreF0(CScnEnvLgtCtrlWorkDst40* dst, float v);
    void scnLgtPtmfStoreF4(CScnEnvLgtCtrlWorkDst40* dst, float v);
    void scnLgtPtmfStoreF8(CScnEnvLgtCtrlWorkDst40* dst, float v);
    void scnLgtPtmfSetSelf0C(CScnEnvLgtCtrlWorkDst40* dst, float v);
    void scnLgtPtmfSetSelf10(CScnEnvLgtCtrlWorkDst40* dst, float v);
    void scnLgtPtmfSetSelf14(CScnEnvLgtCtrlWorkDst40* dst, float v);
    void scnLgtPtmfStoreF28(CScnEnvLgtCtrlWorkDst40* dst, float v);
    void scnLgtPtmfStoreF2C(CScnEnvLgtCtrlWorkDst40* dst, float v);
    void scnLgtPtmfStoreF30(CScnEnvLgtCtrlWorkDst40* dst, float v);
    void scnLgtPtmfStoreI34(CScnEnvLgtCtrlWorkDst40* dst, float v);
    void scnLgtPtmfStoreI38(CScnEnvLgtCtrlWorkDst40* dst, float v);
    void scnLgtPtmfStoreS04(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmfStoreFB8(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmfStoreFBC(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmfStoreFC0(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmfStoreFC4(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmfStoreFC8(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmfStoreFCC(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmfStoreFD0(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmfStoreS06(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmfStoreS08(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmfStoreS0A(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmfStoreS0C(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmfStoreS0E(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmfStoreS10(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmf2StoreC8(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmf2StoreCC(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmf2StoreD0(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    void scnLgtPtmf2StoreD4(CScnEnvLgtCtrlLgtTypeEntry* entry, float v);
    float scnLgtSampleGradHermite(const CScnEnvLgtCtrlGrad* grad);
    float scnLgtSampleGradColor(const CScnEnvLgtCtrlGrad* grad);
};

void scnLgtPushControlRows(CScnEnvLgtCtrlWorkBlob* blob, const CScnEnvLgtCtrlCtorCtl* data,
                           CScnEnvLgtCtrlWorkDst40* dst);
void scnLgtSolveRowDirection(CScnEnvLgtCtrlWorkBlob* blob, CScnEnvLgtCtrlWorkDst40* dst,
                             const CScnEnvLgtCtrlLgtEntry* item, float f);
void scnLgtInitWorkBlob(CScnEnvLgtCtrlWorkBlob* blob, const u8* resource, const CScnEnvLgtCtrlLgtLimit* animCtl,
                        float time, const CScnEnvLgtCtrlLgtItem20* items);
void scnLgtDispatchEntryEvents(CScnEnvLgtCtrlWorkBlob* blob, CScnEnvLgtCtrlLgtTypeEntry* entry);

// 0x30-byte fade-curve entry scanned by scnLgtEvalSlotFade: start/end frame
// times (u16, scaled by 60) followed by the float row blended out of it.
struct CScnEnvLgtCtrlFadeCurve {
    u16 mStart;     // +0x00
    u16 mEnd;       // +0x02
    u8 _04[4];
    f32 mVals[10];  // +0x08 (first mCount floats used)
};

// Curve-list object referenced from the fade entry's +0x20/+0x24 slots:
// default float row at +0x08 and the 0x30-stride curve array at +0x30.
struct CScnEnvLgtCtrlFadeList {
    u8 _00[0x08];
    f32 mDefaults[10];                     // +0x08 (first mCount floats used)
    CScnEnvLgtCtrlFadeCurve mEntries[1];   // +0x30
};

// Animation handlers: a sampler reads the key track, a setter stores the value
// in the row or filter entry. Retail fills the tables from the static
// initializer, so their entries were converted from the handlers' own types.
typedef void (CScnEnvLgtCtrlWorkBlob::*CScnEnvLgtCtrlSetter)(void*, float);
typedef float (CScnEnvLgtCtrlWorkBlob::*CScnEnvLgtCtrlSampler)(const void*);
extern CScnEnvLgtCtrlSetter sLgtWorkBlobSetters[15];
extern CScnEnvLgtCtrlSetter sLgtWorkBlobStores[18];
extern CScnEnvLgtCtrlSampler sLgtWorkBlobGradFuncs[2];

// 0xd8-byte entry of the array at CScnEnvLgtCtrl+0x14: the u16 type word at
// +0x02 selects the dispatch path (1 = scnLgtFillTargetBack, 2 = scnLgtFillTargetFront).
// Five 0x20-byte float rows live at +0x38; the last row (+0xB8, the
// interpolation target/dst row) doubles as the scnLgtDispatchEntryEvents sentinel fields.
struct CScnEnvLgtCtrlLgtTypeEntry {
    // Tests the control flags at +0x14.
    bool checkFlag(u32 mask) const { return (field_0x14 & mask) != 0; }
    u16 field_0x00;      // +0x00
    u16 field_0x02;      // +0x02 type id
    union {
        u8 field_0x04[0x10];  // +0x04 .. +0x14
        struct {
            u16 field_0x04w;  // +0x04 (switch key, scnLgtFillTargetBack/6F78)
            u16 field_0x06w;  // +0x06 (table index, scnLgtFillTargetBack)
            u16 field_0x08w;  // +0x08 (enable flag, scnLgtFillTargetBack)
            u16 field_0x0Aw;  // +0x0A (table index, scnLgtFillTargetFront)
            u16 field_0x0Cw;  // +0x0C (table index, scnLgtFillTargetFront)
            u16 field_0x0Ew;  // +0x0E (byte copy, scnLgtFillTargetFront)
            u16 field_0x10w;  // +0x10 (table index, scnLgtFillTargetFront)
            u16 field_0x12w;  // +0x12 (row-copy length)
        };
    };
    u16 field_0x14;      // +0x14 control flags (bit 0x8 gates scnLgtDispatchEntryEvents, bit 0 set by it; bit 0/0x6 gate the row interpolators)
    u16 field_0x16;      // +0x16 ptmf-table index (scnLgtDispatchEntryEvents)
    int field_0x18[2];   // +0x18 per-layer curve counts (scnLgtBuildHeader)
    CScnEnvLgtCtrlFadeList* field_0x20[2];   // +0x20 per-layer curve lists
    f32* field_0x28[2][2];   // +0x28 per layer: the rows used when fade slot 1 or 2 starts
    union {
        f32 field_0x38[5][8];  // +0x38 .. +0xD8 five 0x20-byte rows
        struct {
            f32 field_0x38r[4][8];  // +0x38 .. +0xB8 rows 0-3 (source rows)
            union {
                f32 field_0xB8_row[8];  // +0xB8 .. +0xD8 dst row (interpolation target)
                struct {
                    f32 field_0xB8;   // +0xB8 (scnLgtDispatchEntryEvents sentinel tests)
                    f32 field_0xBC;   // +0xBC
                    f32 field_0xC0;   // +0xC0
                    f32 field_0xC4;   // +0xC4
                    f32 field_0xC8;   // +0xC8 (scnLgtPtmf2StoreC8)
                    f32 field_0xCC;   // +0xCC (scnLgtPtmf2StoreCC)
                    f32 field_0xD0;   // +0xD0 (scnLgtPtmf2StoreD0)
                    f32 field_0xD4;   // +0xD4 (scnLgtPtmf2StoreD4)
                };
            };
        };
    };
    // Entry-array helpers (CScnEnvLgtWork.cpp). FillTarget* `row` selects the
    // source row (0x20-stride from +0x38); the type-scan callers do not pass a
    // fresh value (retail emits a 2-arg call, leaving r5 as is), so there is
    // deliberately no default argument.
    void scnLgtBuildHeader(const CScnEnvLgtCtrlLgtSrc* src, u32 base);
    int scnLgtFillTargetBack(CScnBlend* blend, int row);
    int scnLgtFillTargetFront(CScnBloomBase* bloom, int row);
    void scnLgtEvalSlotFade(u32 time, int idx, float val);
    void scnLgtCopyPrevRows();
};

// Key track of an animated value (0x14 bytes).
struct CScnEnvLgtCtrlGrad {
    f32 field_0x00;    // +0x00 min bound
    f32 field_0x04;    // +0x04 max bound
    u16 field_0x08;    // +0x08 setter (sLgtWorkBlobSetters / sLgtWorkBlobStores)
    u16 field_0x0A;    // +0x0A entry count
    u16 field_0x0C;    // +0x0C sampler (sLgtWorkBlobGradFuncs)
    u16 _0E;           // +0x0E
    u32 field_0x10;    // +0x10 keys
};

// Stepped key (scnLgtSampleGradColor).
struct CScnEnvLgtCtrlGradEntry {
    f32 time;   // +0x00
    f32 color;  // +0x04
};

// 16-byte keyframe entry walked by scnLgtSampleGradHermite: time plus three sampled
// values; the interpolator blends prev.a/prev.b (offsets 4/8) with
// cur.a/cur.c (offsets 4/12) using the Hermite basis.
struct CScnEnvLgtCtrlGrad16Entry {
    f32 time;   // +0x00
    f32 a;      // +0x04
    f32 b;      // +0x08
    f32 c;      // +0x0C
};

// 'STGL' env-light factory.
CScnEnvLgtCtrl* scnLgtFactoryCreate(u32 handle, CScnEnvLgtCtrlHeader* data, s32 lightCap);


// .rodata u32 tables indexed by the entry walkers' u16 words
// (scnLgtFillTargetBack field_0x06; scnLgtFillTargetFront field_0x0A/0x0C via C0 and
// field_0x10 via D0).
extern const u32 sLgtTargetModeTable[4];
extern const u32 sLgtTargetMaskTable[4];
