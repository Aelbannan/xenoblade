#pragma once

class CScn;

// Render callback registered with CScn::addRenderCB. Both virtuals are inline in retail: every
// TU that builds the base emits weak copies and mwld keeps CTaskGame.cpp's, the first one (its
// destructor sits among the other weak interface destructors, __vt__10IScnRender next to
// __vt__10IWorkEvent). CTaskREvent.cpp still has the 0x10 gap of its dropped vtable copy.
class IScnRender {
public:
    virtual ~IScnRender() {}
    virtual void cbRenderBefore(CScn* scene) {}
};

// Frame-pair render callback (name-guess). CScn::addRenderPair registers it
// with a frame id; CScnRootNw4r's CALC_WORLD callback calls cbRenderPair(scn, frame)
// for every pair whose id matches the current frame. Same slot shape as
// IScnRender but a distinct class: retail CTaskGameEff's dtor extab destroys
// its +0x54 base with this class's dtor (0x80045150) and its +0x58 base with
// __dt__10IScnRenderFv (0x80040898).
class IScnRenderPair {
public:
    virtual ~IScnRenderPair() {}
    virtual void cbRenderPair(CScn* scene, u32 frame) = 0;
};
