#pragma once

#include <types.h>
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"

// Scene ID manager: registers itself as a render callback with its CScn.
// Retail RTTI (__RTTI__9CScnIdMan) has a null base list, i.e. the
// IScnRender base is not public.
class CScnIdMan : IScnRender {
public:
    CScnIdMan(CScn* pScn);
    virtual ~CScnIdMan();
    virtual void cbRenderBefore(CScn* scene);
    // The scene has no CScnItemId.
    bool isEmpty() const;

    // +0x00: vtable pointer (IScnRender)
    CScn* mScn;             // +0x04
    u8 mDrawColi;           // +0x08 name-guess: never set
};
