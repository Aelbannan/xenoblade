#pragma once

#include "monolib/scn/CScnBloomBase.hpp"
#include "monolib/scn/CScnFilter.hpp"

// Bloom scene filter (0x84 bytes), created by the environment-light control.
class CScnBloom : public CScnBloomBase, public CScnFilter {
public:
    // Goes on after CScnFilter::Flag. (name-guess)
    enum { FLAG_SECOND_TEXTURE = 0x4 };

    GXTexObj mTexObj;       // 0x60 its alpha scales the bloom, with FLAG_SECOND_TEXTURE

    CScnBloom();
    virtual ~CScnBloom();
    virtual void drawFilter(CScn* scene);
}; // size = 0x84
