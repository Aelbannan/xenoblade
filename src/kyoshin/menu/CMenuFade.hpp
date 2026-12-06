#pragma once

#include "kyoshin/IUICf.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>

#include "monolib/scn/IScnRender.hpp"

// The retail vtable/RTTI show the real three bases: IUICf at 0x00,
// IWorkEvent at 0x58 and IScnRender at 0x5c. All three are public
// (retail's hierarchy lists them with their non-zero offsets), so MWCC
// emits __vt__9CMenuFade and the CMenuFade hierarchy itself.
class CMenuFade : public IUICf, public IWorkEvent, public IScnRender {
public:
    CMenuFade(CScn* scn, s32 state, s32 dir, f32 fadeIn, f32 wait, f32 fadeOut);
    virtual ~CMenuFade();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void Draw();
    virtual void cbRenderBefore(CScn* scene);

    CScn* mScn;                                 // 0x60
    UnkClass_8045F564 mLayoutMem;               // 0x64
    nw4r::lyt::Layout* mLayout;
    nw4r::lyt::AnimTransform* mAnimDefault;     // 0x78
    float field_0x7c;                           // 0x7c - current animation frame (initial position set by state)
    float field_0x80;                           // 0x80 - fade-in duration (frame_size / field_0x80 if >= 0, else 1.0)
    float field_0x84;                           // 0x84 - fade-out duration (clamped to 30.0 if negative)
    float field_0x88;                           // 0x88 - third speed param (frame_size / field_0x88 if >= 0, else 1.0)
    s32 mMoveState;                             // 0x8c - Move phase: 0 fade in, 1 hold, 2 fade out
    s32 field_0x90;                             // 0x90 - initial frame state (0/1 = start at frame 0; 2 = start at frame_size-1)
    u8 field_0x94;                              // 0x94 - fade flag (read by isFadeActive)
    u8 pad95[3];                                // 0x95-0x97
    s32 field_0x98;                             // 0x98 - fade direction (0 = one-shot 0xff, 1 = -1)
};

extern u32 gmPauseFlags; // .sbss pause bitfield (bit 21 holds menus)

