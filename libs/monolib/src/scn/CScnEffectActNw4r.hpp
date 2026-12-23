#pragma once

#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "libs/monolib/src/scn/IEffectAct.hpp"

namespace nw4r {
namespace g3d {
struct ResMdlData;
} // namespace g3d
} // namespace nw4r

// Tag prefix the effect-act node names are matched against (pointer held in
// .sdata, retail linker name).
extern const char* sEffectActNodeTagPrefix;

class CScnItemModelNw4r;

// The owning model's effect-act table: node world matrices harvested from the
// model's "<tag>NNN" nodes, looked up by name, numeric id or index. Every
// other slot forwards to the owning CScnItemModelNw4r.
class CScnEffectActNw4r : public IEffectAct {
public:
    CScnEffectActNw4r();
    virtual ~CScnEffectActNw4r();

    // Retail vtable order (0x8056EAD8), one virtual per slot.
    virtual void EffectActNw4rProbeAnimActive();
    virtual const char* EffectActNw4rGetName();
    virtual void EffectActNw4rSetLeafDist(f32 dist);
    virtual void EffectActNw4rSetTreeFlag2(u32 enable);
    virtual void EffectActNw4rSetB4(u32 enable);
    virtual void EffectActNw4rSet48(f32 value);
    virtual ml::CAttrTransform* EffectActNw4rGetLeafActData();
    virtual void EffectActNw4rStoreMgrScale(const ml::CVec3* scale);
    virtual const ml::CMat34* EffectActNw4rGetLocalMat() const;
    virtual const ml::CMat34* EffectActNw4rGetLocalMatInv() const;
    virtual const ml::CVec3* EffectActNw4rGetPrevPos() const;
    virtual ml::CVec3* EffectActNw4rGetPrevRot() const;
    virtual nw4r::math::MTX34* EffectActNw4rFindActGated(const char* name) const;
    virtual ml::CVec3 EffectActNw4rGetActPos(const char* name) const;
    virtual ml::CMat34* EffectActNw4rFindActById(u32 id) const;
    virtual u32 EffectActNw4rGetActPosById(u32 id, ml::CVec3* out) const;
    virtual u32 EffectActNw4rGetActCount();
    virtual ml::CMat34* EffectActNw4rFindActIndexed(u32 idx) const;
    virtual void EffectActNw4rAddCallback(IScnItemModelCallback* callback);
    virtual void EffectActNw4rRemoveCallback(IScnItemModelCallback* callback);
    virtual void EffectActNw4rPushXform();
    virtual u32 EffectActNw4rCheckRange();
    virtual u32 EffectActNw4rHasDirectAct();

    // 0x00: vptr
    /* 0x04 */ CScnItemModelNw4r* mpMgr;
    /* 0x08 */ ml::CMat34* mActs[64];
    /* 0x108 */ u16 mIds[64];
    /* 0x188 */ u32 mCount;
};

// Scene-model init (plain C retail symbol): binds the owning model and
// harvests its effect-act nodes.
extern "C" void EffectActNw4rInitModel(CScnEffectActNw4r* actNw4r, CScnItemModelNw4r* model);
