#pragma once

#include <types.h>
#include <monolib/scn/CScnFilter.hpp>
#include <monolib/scn/IScnRender.hpp>
#include <monolib/util/reslist.hpp>

class CScn;

// Scene filter manager: the filters registered with a scene, run each frame
// (update) and before rendering (cbRenderBefore). A filter removed while the
// update walk is running is queued on mRemoveList and erased afterwards.
// IScnRender is a private base: retail __RTTI__13CScnFilterMan has no base
// list, as for CScnFadeMan.
class CScnFilterMan : private IScnRender {
public:
    CScnFilterMan(CScn* scene);
    virtual ~CScnFilterMan();
    virtual void cbRenderBefore(CScn* scene);

    void appendFilter(CScnFilter* filter);
    void toggleFilter(CScnFilter* filter);
    void update();
    void sortByState();
    void preRender();

    CScn* mScene;                                       // 0x04
    reslist<CScnFilter*> mFilterList;                   // 0x08
    reslist<reslist<CScnFilter*>::iterator> mRemoveList; // 0x28
    u32 mFlags;                                         // 0x48 bit 0: update running
};
