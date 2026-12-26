#pragma once

#include <types.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/util/CFlag.hpp"

class CScnItemModelNw4r;

// Shadow of a scene model.
class __declspec(novtable) IScnPolyShadow {
public:
    virtual void setFadeIn(int enable) = 0;        // 0x08
    virtual bool isEnabled() = 0;                     // 0x0C
    virtual void draw(CScnItemModelNw4r* model) = 0; // 0x10
    virtual void setGroundPos(const ml::CVec3* pos) = 0; // 0x14
    virtual void setLevelGround(u32 enable) = 0;          // 0x18
    virtual void setSlopeLimit(u32 enable, float v) = 0;  // 0x1C
};

// Shadow under one node.
struct CScnMaruShadowEntry {
    u16 mPercent; // of the shadow radius
    u16 mMtxId; // world matrix of the node
};

// Round ("maru") shadow.
class CScnMaruShadowNw4r : public IScnPolyShadow {
public:
    CScnMaruShadowNw4r();
    ~CScnMaruShadowNw4r();

    virtual void setFadeIn(int enable);
    virtual bool isEnabled() { return true; }
    virtual void draw(CScnItemModelNw4r* model);
    virtual void setGroundPos(const ml::CVec3* pos);
    virtual void setLevelGround(u32 enable);
    virtual void setSlopeLimit(u32 enable, float v);

    // mFlags bits (names are guesses).
    enum {
        FLAG_ENABLE = 0x1,
        FLAG_DIST_FADE = 0x2,     // fade between mFadeStart and mFadeEnd
        FLAG_FIXED_PLANE = 0x4,   // one quad on mPlanePos/mPlaneNormal
        FLAG_SCALE_TABLE = 0x8,   // mEntries is filled
        FLAG_PROJECT = 0x10,      // projected onto the ground polygons
        FLAG_NO_DRAW = 0x20,
        FLAG_GROUND_SET = 0x40,   // mGroundY is set, for one update
        FLAG_SLOPE_LIMIT = 0x80,  // nothing on ground steeper than mMinNormalY
        FLAG_GROUND_FIXED = 0x100 // level ground at mGroundY, for one update
    };

    bool setupColor(CScnItemModelNw4r* model);
    void drawJoint(CScnItemModelNw4r* model, const char* name, f32 radius, f32 depth);
    void drawQuad(CScnItemModelNw4r* model, u32 mtxId, f32 radius, f32 depth);
    void drawFixedQuad(CScnItemModelNw4r* model, f32 radius);
    // Reads the shadow sizes of the nodes from the user data of the model. `type` gets the other SCN_NODE_ bits.
    void buildScaleTable(u32* type, CScnItemModelNw4r* model);

    void setColor(const ml::CCol4& rgba) {
        GXColor color = rgba;
        mColorR = color.r;
        mColorG = color.g;
        mColorB = color.b;
        mColorA = color.a;
    }

    /* 0x04 */ u8 mColorR;
    /* 0x05 */ u8 mColorG;
    /* 0x06 */ u8 mColorB;
    /* 0x07 */ u8 mColorA;
    /* 0x08 */ f32 mRadiusScale;
    /* 0x0C */ f32 mFadeStart;   // camera distance
    /* 0x10 */ f32 mFadeEnd;
    /* 0x14 */ f32 mGroundY;
    /* 0x18 */ f32 mFade;
    /* 0x1C */ f32 mFadeStep;
    /* 0x20 */ f32 mHeightFade;
    /* 0x24 */ f32 mMinNormalY;
    /* 0x28 */ CFlag16 mFlags;   // FLAG_ bits
    /* 0x2A */ u8 mJointMode;  // 0 = one shadow for each joint, 1 = one in all, 2 = the feet
    /* 0x2B */ u8 mEntryCount;
    /* 0x2C */ CScnMaruShadowEntry mEntries[8];
    /* 0x4C */ const ml::CVec3* mPlanePos;    // ground plane for FLAG_FIXED_PLANE
    /* 0x50 */ const ml::CVec3* mPlaneNormal;
};

// Bits of the user data "SHTY" of a node. Only the first is about the shadow. (name-guess)
enum ScnNodeType {
    SCN_NODE_NO_SHADOW = 0x1,
    SCN_NODE_FORCE_OUTDOOR = 0x4,
    SCN_NODE_FORCE_INDOOR = 0x8,
    SCN_NODE_LIGHT_MODE_0 = 0x10,
    SCN_NODE_LIGHT_MODE_1 = 0x20,
    SCN_NODE_LIGHT_MODE_2 = 0x40
};

// How high the shadows float over the ground.
f32 getMaruShadowLift();
void setMaruShadowLift(f32 lift);
