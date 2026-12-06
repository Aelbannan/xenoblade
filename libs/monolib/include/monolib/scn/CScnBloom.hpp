#pragma once

#include "monolib/scn/CScnBloomBase.hpp"
#include "monolib/scn/CScnFilter.hpp"

// Bloom scene filter (0x84 bytes), created by the environment-light control.
// The first base is not polymorphic, so MWCC gives the class its own vptr at
// its first virtual declaration (+0x80, after mTexObj) next to the CScnFilter
// sub-object's vptr at +0x48; the CScnFilter overrides reach it through
// @72@ thunks.
class CScnBloom : public CScnBloomBase, public CScnFilter {
public:
    GXTexObj mTexObj;       // 0x60 - second bloom source (TEXMAP1 when mFlags & 4)

    CScnBloom();
    virtual ~CScnBloom();
    virtual void drawFilter(CScnFilterHost* host);
}; // size = 0x84
