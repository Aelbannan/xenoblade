#pragma once

#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/FloatUtils.hpp"
#include "libs/monolib/src/scn/IEffectAct.hpp"

class CScnItemModelNw4r;

// The model as the effects see it. The nodes named "ep" and three digits are the points where
// effects can be placed; everything else is passed on to the model.
class CScnEffectActNw4r : public IEffectAct {
public:
    CScnEffectActNw4r();
    virtual ~CScnEffectActNw4r();

    virtual void release();
    virtual const char* getName();
    virtual void setAnimSpeed(f32 speed);
    virtual void setVisible(u32 enable);
    virtual void setMonochrome(u32 enable);
    virtual void setTransparency(f32 value);
    virtual ml::CAttrTransform* getTransform();
    virtual void setScale(const ml::CVec3* scale);
    virtual const ml::CMat34* getMtx() const;
    virtual const ml::CMat34* getMtxInv() const;
    virtual const ml::CVec3* getPos() const;
    virtual ml::CVec3* getRot() const;
    virtual nw4r::math::MTX34* getNodeMtx(const char* name) const;
    virtual ml::CVec3 getNodePos(const char* name) const;
    virtual ml::CMat34* getEffectPointMtx(u32 id) const;
    virtual u32 getEffectPointPos(u32 id, ml::CVec3* out) const;
    virtual u32 getEffectPointCount();
    virtual ml::CMat34* getEffectPointMtxAt(u32 idx) const;
    virtual void addCallback(IScnItemModelCallback* callback);
    virtual void removeCallback(IScnItemModelCallback* callback);
    virtual void applyTransform();
    virtual bool isScaled();
    virtual bool isMtxReady();
    void init(CScnItemModelNw4r* model);
    void collectEffectPoints(nw4r::g3d::ResNode* node);

    /* 0x04 */ CScnItemModelNw4r* mModel;
    /* 0x08 */ ml::CMat34* mPointMtx[64];
    /* 0x108 */ u16 mPointIds[64];
    /* 0x188 */ u32 mPointCount;
};

// Sets the model and looks up its effect points.
