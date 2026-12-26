#pragma once

#include <types.h>

#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"

class CEventFile;
class CScn;

// Plays the cutscenes behind the title screen, one after the other, while FLAG_ENABLED is set.
class CTaskGameEvt : public CTTask<CTaskGameEvt>, IWorkEvent, IScnRender {
public:
    enum {
        FLAG_RUNNING = 1 << 0,
        FLAG_ENABLED = 1 << 1,
    };

    CTaskGameEvt(CScn* scene);
    virtual ~CTaskGameEvt();

    void releaseSeqStart(); // lets a sequence begin that waits for the title screen
    void endSeq();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void Draw();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* event);

    static CTaskGameEvt* create(CProcess* parent, CScn* scene);

    /* 0x5C */ CScn* mScene;
    /* 0x60 */ u32 mFlags;
}; // size: 0x64
