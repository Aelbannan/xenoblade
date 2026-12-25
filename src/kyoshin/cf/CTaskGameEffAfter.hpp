#pragma once

#include <types.h>
#include "monolib/work/CTTask.hpp"

// Runtime imports still used by CTaskREvtSequence.cpp, which includes this
// header for them (that unit hand-builds its constructor).

class CTaskGameEffAfter : public CTTask<CTaskGameEffAfter> {
public:
    virtual ~CTaskGameEffAfter();

    static CTaskGameEffAfter* create(CProcess* parent);

    // Both are empty.
    virtual void Draw();
    virtual void Term();
    virtual void Init();
};