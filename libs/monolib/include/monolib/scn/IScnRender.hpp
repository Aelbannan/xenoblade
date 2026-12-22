#pragma once

class CScn;

// Retail IScnRender vtable (__vt__10IScnRender, 0x10 bytes, owned by
// kyoshin/CTaskGame.cpp): [RTTI, 0, ~IScnRender, cbRenderBefore]. Its only
// virtuals are the destructor and cbRenderBefore(CScn*) - CScn::Draw passes its
// own `this` in r4 (mr r4,r29 before the slot-1 bctrl); slot 1's out-of-line empty
// body is the retail 4-byte `blr` at 0x800444C0.
//
// The destructor has two spellings, all used by real retail TUs:
//   default                inline-empty, so a derived destructor elides the
//                          empty base-dtor call (retail shape everywhere);
//                          MWCC also emits the usual link-deduped weak copy.
//   ISCN_RENDER_OUT_OF_LINE_DTOR
//                          declaration only: the derived destructor calls
//                          __dt__10IScnRenderFv out of line, which is what
//                          retail's CMenuUpdate destructor does.
class IScnRender {
public:
#if defined(ISCN_RENDER_OUT_OF_LINE_DTOR)
    virtual ~IScnRender();
#else
    virtual ~IScnRender() {}
#endif
    virtual void cbRenderBefore(CScn* scene);
};

// Frame-pair render callback (name-guess). CScn::addRenderPair registers it
// with a frame id; CScnRootNw4r's CALC_WORLD callback calls cbRenderPair(scn)
// for every pair whose id matches the current frame. Same slot shape as
// IScnRender but a distinct class: retail CTaskGameEff's dtor extab destroys
// its +0x54 base with this class's dtor (0x80045150) and its +0x58 base with
// __dt__10IScnRenderFv (0x80040898).
class IScnRenderPair {
public:
    virtual ~IScnRenderPair() {}
    virtual void cbRenderPair(CScn* scene) = 0;
};
