#pragma once

#include <types.h>

class CScn;

// Render callback registered with CScn::addRenderCB. Both virtuals are inline in retail.
class IScnRender {
public:
    virtual ~IScnRender() {}
    virtual void cbRenderBefore(CScn* scene) {}
};

// Callback with a draw group (name-guess). CScn::addRenderPair registers it with the number of a
// group; CScnRootNw4r calls it when the world matrices of that group are calculated. Same slot shape as
// IScnRender but a distinct class: CTaskGameEff has a base of each.
class IScnRenderPair {
public:
    virtual ~IScnRenderPair() {}
    virtual void cbRenderPair(CScn* scene, u32 group) = 0;
};
