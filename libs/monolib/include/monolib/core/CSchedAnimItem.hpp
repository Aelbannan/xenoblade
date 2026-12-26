#pragma once

#include <types.h>
#include <revolution/gx/GXTypes.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"

#include "monolib/math/CCol4.hpp"

// Hue, saturation and value of a colour. (name-guess)
struct HsvColor {
    f32 mHue;        // 0x00: 0 to 1
    f32 mSaturation; // 0x04
    f32 mValue;      // 0x08
};

// Which parts of a followed matrix are taken over every frame.
enum {
    SCHED_REFRESH_TRANS = 1,
    SCHED_REFRESH_MATRIX = 2,
    SCHED_REFRESH_ALL = SCHED_REFRESH_TRANS | SCHED_REFRESH_MATRIX
};

// Parameter block stored immediately before an entry blob. Each kind has its own
// block layout (below). The blob pointer the anim items take has the type of the
// block and points just past it, at the first entry element: [-1] is the block.
// The getters accept a missing block, which reads as "no deviation"; a range of
// -1 marks a channel that follows the first one.

// CSchedAnimSource, CSchedAnimTarget: what the emitter hangs on and how it scatters the nodes.
struct CSchedEmitterParams {
    // name-guess: how the emit point is drawn (CEffectObj::pickEmitVec)
    enum Shape {
        SHAPE_SPHERE = 0,
        SHAPE_POINT = 1,
        SHAPE_BOX = 2,
        SHAPE_CYLINDER = 3,
        SHAPE_ARC = 4,
        SHAPE_PAIR = 7, // a point, with two nodes for each
        SHAPE_UNSCALED = 11 // its nodes do not get the scale of the schedule
    };

    u8 mBindType;   // blob - 0x10: what CLytBind follows; 0x10 to 0x14 are the screen-space types
    u8 pad_01;      // blob - 0x0F
    u8 mShape;      // blob - 0x0E: Shape
    u8 mRefresh;    // blob - 0x0D: SCHED_REFRESH_ flags
    u16 mFill;      // blob - 0x0C: percent of the extent that is filled, from the outside
    union {
        u16 mExtOffset; // blob - 0x0A: source: offset of the extension block in the file, or 0
        u8 mEndNode;    // blob - 0x0A: target: nonzero ends a node that reaches the target
    };
    char mName[8];  // blob - 0x08: name of the bone to follow

    static int getBindType(const CSchedEmitterParams* blob) {
        return blob != nullptr ? blob[-1].mBindType : 0;
    }
    static int getShape(const CSchedEmitterParams* blob) {
        return blob != nullptr ? blob[-1].mShape : 0;
    }
    static int getRefresh(const CSchedEmitterParams* blob) {
        return blob != nullptr ? blob[-1].mRefresh : 0;
    }
    static int getFill(const CSchedEmitterParams* blob) {
        return blob != nullptr ? blob[-1].mFill : 100;
    }
    static int getEndNode(const CSchedEmitterParams* blob) {
        return blob != nullptr ? blob[-1].mEndNode : 0;
    }
    static const char* getName(const CSchedEmitterParams* blob) {
        return blob != nullptr ? blob[-1].mName : nullptr;
    }
};

// CSchedAnimSpawn: random ranges of the count and the interval.
struct CSchedSpawnParams {
    f32 mCountRange;    // blob - 0x08
    f32 mIntervalRange; // blob - 0x04

    static f32 getCountRange(const CSchedSpawnParams* blob) {
        return blob != nullptr ? blob[-1].mCountRange : 0.0f;
    }
    static f32 getIntervalRange(const CSchedSpawnParams* blob) {
        return blob != nullptr ? blob[-1].mIntervalRange : 0.0f;
    }
};

// CSchedAnimPath: what the path or the point hangs on, and how far off it a node may be.
struct CSchedPathParams {
    u8 mBindType;  // blob - 0x10: what CLytBind follows
    u8 mRefresh;   // blob - 0x0F: SCHED_REFRESH_ flags
    u8 mConstant;  // blob - 0x0E: 0 = the value adds up over time, so that the pull grows
    u8 mEndNode;   // blob - 0x0D: nonzero ends a node that reaches the path point
    f32 mDevScale; // blob - 0x0C: random deviation length
    char mName[8]; // blob - 0x08: name of the bone to follow

    static int getBindType(const CSchedPathParams* blob) {
        return blob != nullptr ? blob[-1].mBindType : 0;
    }
    static int getEndNode(const CSchedPathParams* blob) {
        return blob != nullptr ? blob[-1].mEndNode : 0;
    }
    static const char* getName(const CSchedPathParams* blob) {
        return blob != nullptr ? blob[-1].mName : nullptr;
    }
    static u8 isConstant(const CSchedPathParams* blob) {
        return blob != nullptr ? blob[-1].mConstant : 1;
    }
    static f32 getDevScale(const CSchedPathParams* blob) {
        return blob != nullptr ? blob[-1].mDevScale : 0.0f;
    }
};

// CSchedAnimSpeed: random range of the speed.
struct CSchedSpeedParams {
    f32 mRange; // blob - 0x04

    static f32 getRange(const CSchedSpeedParams* blob) {
        return blob != nullptr ? blob[-1].mRange : 0.0f;
    }
};

// CSchedAnimSize: scales and random ranges of the size.
struct CSchedSizeParams {
    bool mShared;  // blob - 0x1C: the nodes copy the anim of the effect object
    u8 pad_01[3];  // blob - 0x1B
    f32 mScale[3]; // blob - 0x18: channel scales; x is also the reach of the ray to the ground
    f32 mRange[3]; // blob - 0x0C: random ranges

    static bool isShared(const CSchedSizeParams* blob) {
        return blob != nullptr ? blob[-1].mShared : false;
    }
    static f32 getScaleX(const CSchedSizeParams* blob) {
        return blob != nullptr ? blob[-1].mScale[0] : 1.0f;
    }
    static f32 getScaleY(const CSchedSizeParams* blob) {
        return blob != nullptr ? blob[-1].mScale[1] : 1.0f;
    }
    static f32 getScaleZ(const CSchedSizeParams* blob) {
        return blob != nullptr ? blob[-1].mScale[2] : 1.0f;
    }
    static f32 getRangeX(const CSchedSizeParams* blob) {
        return blob != nullptr ? blob[-1].mRange[0] : 0.0f;
    }
    static f32 getRangeY(const CSchedSizeParams* blob) {
        return blob != nullptr ? blob[-1].mRange[1] : -1.0f;
    }
    static f32 getRangeZ(const CSchedSizeParams* blob) {
        return blob != nullptr ? blob[-1].mRange[2] : -1.0f;
    }
};

// CSchedAnimRotation: how the rotation is made, and an angle added to it with its random ranges.
struct CSchedRotationParams {
    // name-guess: blend the entries, the same with random signs, add them up
    enum Mode { MODE_LERP, MODE_LERP_SIGNED, MODE_ADD };

    u8 mRotOrder;  // blob - 0x1C: see CERot_RemapIndex
    u8 mMode;      // blob - 0x1B: Mode
    bool mOnGround;  // blob - 0x1A: tilt the node to the ground under it
    bool mShared;  // blob - 0x19: the nodes copy the anim of the effect object
    f32 mOffset[3]; // blob - 0x18: added to the angles
    f32 mRange[3]; // blob - 0x0C: random ranges

    static int getRotOrder(const CSchedRotationParams* blob) {
        return blob != nullptr ? blob[-1].mRotOrder : 2;
    }
    static bool isOnGround(const CSchedRotationParams* blob) {
        return blob != nullptr ? blob[-1].mOnGround : false;
    }
    static bool isShared(const CSchedRotationParams* blob) {
        return blob != nullptr ? blob[-1].mShared : false;
    }
    static int getMode(const CSchedRotationParams* blob) {
        return blob != nullptr ? blob[-1].mMode : 0;
    }
    static f32 getOffsetX(const CSchedRotationParams* blob) {
        return blob != nullptr ? blob[-1].mOffset[0] : 0.0f;
    }
    static f32 getOffsetY(const CSchedRotationParams* blob) {
        return blob != nullptr ? blob[-1].mOffset[1] : 0.0f;
    }
    static f32 getOffsetZ(const CSchedRotationParams* blob) {
        return blob != nullptr ? blob[-1].mOffset[2] : 0.0f;
    }
    static f32 getRangeX(const CSchedRotationParams* blob) {
        return blob != nullptr ? blob[-1].mRange[0] : 0.0f;
    }
    static f32 getRangeY(const CSchedRotationParams* blob) {
        return blob != nullptr ? blob[-1].mRange[1] : 0.0f;
    }
    static f32 getRangeZ(const CSchedRotationParams* blob) {
        return blob != nullptr ? blob[-1].mRange[2] : 0.0f;
    }
};

// CSchedAnimColor: lighting, blending and per-channel (RGBA) random ranges.
struct CSchedColorParams {
    // name-guess
    enum BlendMode { BLEND_NORMAL, BLEND_ADD, BLEND_SUBTRACT, BLEND_MULTIPLY };

    bool mLit;          // blob - 0x1C: models are lit by the ambient light
    bool mGroundTint;   // blob - 0x1B: tint with the vertex colour of the ground
    u16 mBlendMode;     // blob - 0x1A: BlendMode
    bool mShared;       // blob - 0x18: the nodes copy the anim of the effect object
    u8 pad_05[3];       // blob - 0x17
    f32 mRange[4];      // blob - 0x14
    f32 mAmbientFactor; // blob - 0x04: strength of the ambient light or of the ground tint

    static bool isLit(const CSchedColorParams* blob) {
        return blob != nullptr ? blob[-1].mLit : false;
    }
    static bool isGroundTint(const CSchedColorParams* blob) {
        return blob != nullptr ? blob[-1].mGroundTint : false;
    }
    static bool isShared(const CSchedColorParams* blob) {
        return blob != nullptr ? blob[-1].mShared : false;
    }
    static f32 getAmbientFactor(const CSchedColorParams* blob) {
        return blob != nullptr ? blob[-1].mAmbientFactor : 0.9f;
    }
    static f32 getRangeR(const CSchedColorParams* blob) {
        return blob != nullptr ? blob[-1].mRange[0] : 0.0f;
    }
    static f32 getRangeG(const CSchedColorParams* blob) {
        return blob != nullptr ? blob[-1].mRange[1] : -1.0f;
    }
    static f32 getRangeB(const CSchedColorParams* blob) {
        return blob != nullptr ? blob[-1].mRange[2] : -1.0f;
    }
    static f32 getRangeA(const CSchedColorParams* blob) {
        return blob != nullptr ? blob[-1].mRange[3] : 0.0f;
    }
};

// CSchedAnimSlots: texture settings.
struct CSchedSlotsParams {
    u16 mQuadOffset; // blob - 0x04: offset of the texture scroll blob in the file, or 0
    u8 mHalfRes;     // blob - 0x02: nonzero = the screen effects copy the view at half size
    u8 mNodeStyle;   // blob - 0x01: CEffectObj::NodeStyle

    static bool isHalfRes(const CSchedSlotsParams* blob) {
        return blob != nullptr ? blob[-1].mHalfRes != 0 : false;
    }
    static int getNodeStyle(const CSchedSlotsParams* blob) {
        return blob != nullptr ? blob[-1].mNodeStyle : 0;
    }
};

// CSchedAnimTexScroll: wrap mode and repeat count of the two textures.
struct CSchedTexScrollParams {
    u8 mWrapA;    // blob - 0x08: GXTexWrapMode of the first texture
    u8 mWrapB;    // blob - 0x07
    u8 pad_02[2]; // blob - 0x06
    u8 mRepeatAX; // blob - 0x04
    u8 mRepeatAY; // blob - 0x03
    u8 mRepeatBX; // blob - 0x02
    u8 mRepeatBY; // blob - 0x01

    static int getWrapA(const CSchedTexScrollParams* blob) {
        return blob != nullptr ? blob[-1].mWrapA : 0;
    }
    static int getWrapB(const CSchedTexScrollParams* blob) {
        return blob != nullptr ? blob[-1].mWrapB : 0;
    }
    static int getRepeatAX(const CSchedTexScrollParams* blob) {
        return blob != nullptr ? blob[-1].mRepeatAX : 1;
    }
    static int getRepeatAY(const CSchedTexScrollParams* blob) {
        return blob != nullptr ? blob[-1].mRepeatAY : 1;
    }
    static int getRepeatBX(const CSchedTexScrollParams* blob) {
        return blob != nullptr ? blob[-1].mRepeatBX : 1;
    }
    static int getRepeatBY(const CSchedTexScrollParams* blob) {
        return blob != nullptr ? blob[-1].mRepeatBY : 1;
    }
};

// CSchedAnimOffset: space of the offset.
struct CSchedOffsetParams {
    bool mNodeScale; // blob - 0x04: the offset is scaled like the node, else like the scene
    u8 pad_01[3];  // blob - 0x03

    static bool isNodeScale(const CSchedOffsetParams* blob) {
        return blob != nullptr ? blob[-1].mNodeScale : false;
    }
};

// Header shared by every entry-blob element: the run's frame limit, a branch
// target and the channel byte. The kind payload follows at +0x04 and the
// element stride is the kind's element size.
enum { SCHED_ENTRY_END = 0x4000 }; // frame limit of a blob's terminator

struct CSchedEntry {
    u16 mFrame;   // 0x00: frame limit, or SCHED_ENTRY_END
    u8 mJump;     // 0x02: branch target element (bit 7 set = none)
    u8 mChannel;  // 0x03: channel mask (jump) / channel select (advance)
};

// Element `i` of a blob whose elements are `stride` bytes apart.
inline CSchedEntry* SchedEntryAt(void* blob, u32 stride, s32 i) {
    return (CSchedEntry*)((u8*)blob + stride * i);
}

// Emitter element (CSchedAnimSource, CSchedAnimTarget).
struct CSchedEntryEmitter : CSchedEntry {
    ml::CVec3 mPos;    // 0x04
    ml::CVec3 mExtent; // 0x10
    ml::CVec3 mRot;    // 0x1C
};

// Spawn element (CSchedAnimSpawn).
struct CSchedEntrySpawn : CSchedEntry {
    u16 mCount;    // 0x04
    u16 mInterval; // 0x06
};

// Control point of a path: position and scalar (CSchedAnimPath).
struct CSchedEntryPath : CSchedEntry {
    ml::CVec3 mPos; // 0x04
    f32 mValue;     // 0x10
};

// One float (CSchedAnimSpeed).
struct CSchedEntryScalar : CSchedEntry {
    f32 mValue; // 0x04
};

// Two texture or model indices (CSchedAnimSlots).
struct CSchedEntrySlots : CSchedEntry {
    s16 mSlotA; // 0x04
    s16 mSlotB; // 0x06
};

// Four floats (CSchedAnimTexScroll).
struct CSchedEntryVec4 : CSchedEntry {
    ml::CVec4 mVec; // 0x04
};

// One vector (CSchedAnimSize, CSchedAnimRotation,
// CSchedAnimOffset).
struct CSchedEntryVec3 : CSchedEntry {
    ml::CVec3 mVec; // 0x04
};

// Colour: four u16 channels and the value gain (CSchedAnimColor).
struct CSchedEntryColor : CSchedEntry {
    u16 mColor[4];   // 0x04..0x0B: RGBA
    f32 mAlpha;      // 0x0C
};

// Anim-item records embedded in the effect object (CEffectObj, 0x11c..0x22c)
// and in the effect node (EffectNode, 0x20c..0x328). Every kind starts with
// the shared 0x0C-byte frame header below (frame counter, flag byte and the
// entry-run window bytes); the kind-specific state follows at +0x0C. The
// record sizes are the gaps between consecutive records in both embedders.
struct CSchedule;

// Flag byte of an anim record.
union CSchedAnimFlags {
    u8 raw;
    struct {
        u8 mActive : 1;   // 0x80: run in progress
        u8 mMode : 2;     // 0x60: by the kind: which textures scroll, whether there is an offset, whether the pull adds up
        u8 mRandom : 1;   // 0x10: the random factors are not neutral
        u8 mFinished : 1; // 0x08: run reached its end
        u8 mLow : 3;      // 0x07
    };
    bool isActive() const { return mActive; }
    bool isFinished() const { return mFinished; }
};

// The names of the kinds below are guesses from what they set in the node.
struct CSchedAnimItem {
    f32 mFrame;             // 0x00
    CSchedAnimFlags mFlags; // 0x04
    u8 mElem;               // 0x05: current element
    u8 mNextElem;           // 0x06: element the current one blends into
    u8 mElemCount;          // 0x07: elements from mElem to the next frame limit
    u8 pad_08[4];           // 0x08

    // Back to the first frame of a one-element run.
    void reset() {
        mFrame = 0.0f;
        mFlags.raw = 0;
        mElem = 0;
        mElemCount = 1;
        mNextElem = 1;
    }

    // Marks the anim active when a frame limit follows the current element, else finished.
    void start(void* entries, u32 stride) {
        u8 idx = mElem + mElemCount;
        if (SchedEntryAt(entries, stride, idx)->mFrame != SCHED_ENTRY_END) {
            mFlags.mActive = 1;
        } else {
            mFlags.mFinished = 1;
            mFlags.mActive = 0;
        }
    }

    // Picks one of the elements that share the frame limit of element `start`. name-guess
    static CSchedEntry* PickRandom(void* base, u32 stride, s32 start, u8* outIndex, u8* outCount);
    // Advances the frame by `step` and returns the current element (NULL while
    // inactive or finished).
    CSchedEntry* ResolveElem(void* entries, s32 stride, CSchedule* sched, f32 step);
    // How far the current frame is from the current element to the next (0 to 1).
    f32 BlendRatio(void* entries, s32 stride);
};

// Every kind below adds init(), which rolls the first element of its blob, and
// advance(), which steps the anim by `step` frames.

// Emitter: where nodes appear, how far around that point, and its rotation.
// name-guess: the two kinds have the same code but separate copies of it.
struct CSchedAnimEmitter : CSchedAnimItem {
    ml::CVec3 mPos;    // 0x0C
    ml::CVec3 mExtent; // 0x18
    ml::CVec3 mRot;    // 0x24
};

// The emitter itself.
struct CSchedAnimSource : CSchedAnimEmitter {
    void init(CSchedEmitterParams* base);
    void advance(CSchedEmitterParams* entries, f32 step, CSchedule* sched);
};

// The point the emitted nodes head for.
struct CSchedAnimTarget : CSchedAnimEmitter {
    void init(CSchedEmitterParams* base);
    void advance(CSchedEmitterParams* entries, f32 step, CSchedule* sched);
};

// Node count per spawn and frames between two spawns.
struct CSchedAnimSpawn : CSchedAnimItem {
    u16 mInterval;     // 0x0C
    u16 mCount;        // 0x0E
    f32 mIntervalRate; // 0x10: random factor
    f32 mCountRate;    // 0x14: random factor

    void init(CSchedSpawnParams* base);
    // Draws new random factors for the next spawn.
    void reroll(CSchedSpawnParams* base);
    void advance(CSchedSpawnParams* entries, f32 step, CSchedule* sched);
};

// The path types have a position on the path (see EffFxMoveOnPath), the others a point that pulls the node, with a
// random deviation.
struct CSchedAnimPath : CSchedAnimItem {
    u32 mEffectType;  // 0x0C: CEffectObj::Type
    ml::CVec3 mPos;    // 0x10: current position
    ml::CVec3 mDev;    // 0x1C: random deviation added to the position
    f32 mValue;        // 0x28: how far off the straight line, or how strong the pull

    void init(CSchedPathParams* base, u32 mode);
    void advance(CSchedPathParams* entries, f32 step, CSchedule* sched);
    // Point of the path at `t` from the four elements around it.
    void evalPath(ml::CVec3* outPos, f32* outVal, s32 mode, CSchedEntryPath** pts, f32 t);
};

// Speed of a node.
struct CSchedAnimSpeed : CSchedAnimItem {
    f32 mScale;  // 0x0C: random scale factor
    f32 mValue;  // 0x10: scaled element value

    void init(CSchedSpeedParams* base);
    void advance(CSchedSpeedParams* entries, f32 step, CSchedule* sched);
};

// Model and texture indices.
struct CSchedAnimSlots : CSchedAnimItem {
    s16 mSlotA;  // 0x0C: model or first texture
    s16 mSlotB;  // 0x0E: second texture

    void init(CSchedSlotsParams* base);
    void advance(CSchedSlotsParams* entries, f32 step, CSchedule* sched);
};

// Texture scroll: xy for the first texture, zw for the second.
struct CSchedAnimTexScroll : CSchedAnimItem {
    ml::CVec4 mScroll;  // 0x0C

    void init(CSchedTexScrollParams* base);
    void advance(CSchedTexScrollParams* entries, f32 step, CSchedule* sched);
};

// Size of a node.
struct CSchedAnimSize : CSchedAnimItem {
    ml::CVec3 mScale; // 0x0C: channel pre-scales (from the blob header)
    ml::CVec3 mRate;  // 0x18: per-channel random rates
    ml::CVec3 mVec;   // 0x24: scaled element vector

    void init(CSchedSizeParams* base);
    void advance(CSchedSizeParams* entries, f32 step, CSchedule* sched);
};

// Rotation of a node.
struct CSchedAnimRotation : CSchedAnimItem {
    u8 mNegate;          // 0x0C: nonzero = turn the other way, for effects on the screen
    u8 pad_0D[3];        // 0x0D
    ml::CVec3 mOffset;   // 0x10: added to the angles, already times mRate
    ml::CVec3 mRate;     // 0x1C: random factors
    ml::CVec3 mRot;      // 0x28: the angles, in radians
    ml::CVec3 mSign;     // 0x34: 1 or -1, random with MODE_LERP_SIGNED

    void init(CSchedRotationParams* base, u8 negate);
    void advance(CSchedRotationParams* entries, f32 step, CSchedule* sched);
};

// Colour key of a colour anim: per-channel rates and the RGBA bytes.
struct CSchedColorKey {
    ml::CCol4 mRate; // 0x00: per-channel rates (RGBA)
    GXColor mRgba;   // 0x10: RGBA bytes
};

// Colour anim.
struct CSchedAnimColor : CSchedAnimItem {
    CSchedColorKey mKey; // 0x0C
    f32 mAlpha;    // 0x20: value gain of the current element
    f32 mGain;     // 0x24: random value gain

    void init(CSchedColorParams* base);
    void advance(CSchedColorParams* entries, f32 step, CSchedule* sched);
    // Tinted colour of this colour anim item, as bytes in a shared scratch.
    GXColor* getTintedColor(const ml::CCol4* tint);
    // `div`: what full colour is in `src`.
    void RgbToHsv(HsvColor* out, const ml::CVec3* src, f32 div);
    // `mul`: what full colour is in `out`.
    void HsvToRgb(ml::CVec3* out, const HsvColor* hsv, f32 mul);
};

// Offset of the node in its own space.
struct CSchedAnimOffset : CSchedAnimItem {
    ml::CVec3 mOffset; // 0x0C

    void init(CSchedOffsetParams* base);
    void advance(CSchedOffsetParams* entries, f32 step, CSchedule* sched);
};
