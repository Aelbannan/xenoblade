#pragma once

#include <types.h>

class CScn;

// Render callback registered with CScn::addRenderCB. Both virtuals are inline in retail.
class IScnRender {
public:
    virtual ~IScnRender() {}
    virtual void cbRenderBefore(CScn* scene) {}
};

// Frame-pair render callback (name-guess). CScn::addRenderPair registers it
// with a frame id; CScnRootNw4r's CALC_WORLD callback calls cbRenderPair(scn, frame)
// for every pair whose id matches the current frame. Same slot shape as
// IScnRender but a distinct class: CTaskGameEff has a base of each.
class IScnRenderPair {
public:
    virtual ~IScnRenderPair() {}
    virtual void cbRenderPair(CScn* scene, u32 frame) = 0;
};
