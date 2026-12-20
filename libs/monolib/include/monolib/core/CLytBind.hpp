#pragma once

#include <types.h>
#include "monolib/math/CMat34.hpp"

// Layout/anim bind object (0x48 bytes). Binds a transform source (a layout
// pane or an anim player) and caches the resolved matrix. Driven by the
// lytBind* helpers in core/code_804EE558.cpp (which still carries a private
// copy of this layout); embedded twice in every effect object
// (CEffectObj::mLink0 / mLink1).
struct CBindPane;
struct CAnim;        // anim resource (virtual interface, core/code_804F0258.cpp)
struct CAnimPlayer;  // resolved anim player (core/code_804F0258.cpp)

// Animation player reference embedded in the bind object (0x0C bytes); same
// layout as the one driven by DbgBindAnimPlayer/attachAnim (code_804F0258).
struct CAnimPlayerRef {
    CAnim* mAnim;         // 0x00
    u32 mId;              // 0x04
    CAnimPlayer* mPlayer; // 0x08
};

struct CLytBind {
    s32 mType;              // 0x00
    CBindPane* mPane;       // 0x04
    u8 mFlag;               // 0x08
    u8 mPad09[3];
    CAnimPlayerRef mPlayer; // 0x0C
    ml::CMat34 mMtx;        // 0x18: resolved bind matrix
};
