#pragma once

#include <types.h>
#include "monolib/work/CProcess.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "monolib/work/IWorkEvent.hpp"

/*
  Collision-6 check-bat process. Singleton managed by CCol6System.
  Inherits CProcess for work-thread lifecycle (Init/Term/Move/Draw).
  Size 0x74 bytes.
*/
class CCol6CheckBat : public IUIWindow, public IWorkEvent {
public:
    static CCol6CheckBat* sInstance;

    CCol6CheckBat();

    static CCol6CheckBat* Create(CProcess* parent);
    // CProcess overrides
    void Init();
    void Term();
    void Move();
    void Draw();
    virtual ~CCol6CheckBat();

    /* 0x70 */ u8 mFlag70;        // byte flag, init 0
};
