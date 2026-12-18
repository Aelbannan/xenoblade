#pragma once

#include <types.h>
#include "kyoshin/IUIWindow.hpp"
#include "monolib/work/IWorkEvent.hpp"

/*
  Collision-6 invite process. Singleton managed by CCol6System.
  Real MI shape: IUIWindow at +0x00 (IWorkEvent at +0x6C).
  Size 0x78 bytes.
*/
class CCol6Invite : public IUIWindow, public IWorkEvent {
public:
    static CCol6Invite* sInstance;

    CCol6Invite(u16 arg2, u8 arg3, u8 arg4)
        : mArg2(arg2), mArg3(arg3), mArg4(arg4), mField74(0) {}

    static CCol6Invite* Create(CProcess* parent, u16 arg2, u8 arg3, u8 arg4);

    // CProcess overrides
    void Init() override;
    void Term() override;
    void Move() override;

    virtual ~CCol6Invite();

    /* 0x70 */ u16 mArg2;         // from r4
    /* 0x72 */ u8 mArg3;          // from r5
    /* 0x73 */ u8 mArg4;          // from r6
    /* 0x74 */ u8 mField74;       // init 0
};


// The null pointer-to-member-function constant is three words wide; its
// canonical declaration lives in CCol6System.hpp (u32[3]).
struct PtmfNullWords {
    u32 w0;
    u32 w1;
    u32 w2;
};

// Standalone string formatting helper (C++ linkage).
void Col6FormatBufferString(char* buffer, const char* format, ...);
