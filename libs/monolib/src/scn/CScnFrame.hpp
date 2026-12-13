#pragma once

#include <types.h>

struct CScnFrame {
    CScnFrame(u32 param);
    virtual ~CScnFrame();
    // Retail vtable word 3 (+0x0C) is null: a pure virtual that nothing calls
    // (CScn::Term deletes through the dtor slot). Name and signature are guesses.
    virtual void release(int flag) = 0;
    void update();

    u32 mParam;
    f32 mElapsed;
    f32 mStep;
    u8 mFlag;
};
