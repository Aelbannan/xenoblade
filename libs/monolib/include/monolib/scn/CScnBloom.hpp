#pragma once

#include "monolib/scn/CScnBloomBase.hpp"
#include "monolib/scn/CScnFilter.hpp"

// Bloom scene filter (0x84 bytes), created by the environment-light control.
class CScnBloom : public CScnBloomBase, public CScnFilter {
public:
    GXTexObj mTexObj;       // 0x60 - second bloom source (TEXMAP1 when mFlags & 4)

    CScnBloom();
    virtual ~CScnBloom();
    virtual void drawFilter(CScn* scene);
}; // size = 0x84
