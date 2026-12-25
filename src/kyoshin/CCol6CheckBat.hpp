#pragma once

#include <types.h>
#include "monolib/work/CProcess.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "monolib/work/IWorkEvent.hpp"

// Waits for the battle that follows a level of Colony 6.
class CCol6CheckBat : public IUIWindow, public IWorkEvent {
public:
    static CCol6CheckBat* sInstance;

    CCol6CheckBat();

    static CCol6CheckBat* Create(CProcess* parent);
    // CProcess overrides
    void Init();
    void Term();
    void Move();
    virtual ~CCol6CheckBat();

    /* 0x70 */ u8 mFlag70;        // byte flag, init 0
};
