#pragma once

#include <types.h>
#include "monolib/util.hpp"
#include "monolib/device/CDeviceVICb.hpp"

class CScn;
struct ExtendedTexObj;

// Texture-work manager (CScn::mTexWorkMan, +0x6C): owns the shared
// texture-work memory pool and hands out ExtendedTexObj buffers from it. The
// pool state is static; the members only read it (this is unused).
class CScnTexWorkMan : public CDeviceVICb {
public:
    CScnTexWorkMan(CScn* scene, mtl::ALLOC_HANDLE parent, u32 size);
    virtual ~CScnTexWorkMan();
    virtual void viAfterDrawDone();

    ExtendedTexObj* allocBuffer(u16 w, u16 h, u32 fmt);
    void release(ExtendedTexObj* obj);
    void snapCursor();
    void restoreCursor();

    CScn* mScene; // 0x04
};

mtl::ALLOC_HANDLE getScnCounter();
void updateScnCounter(u32 busy);

class CDrawGX;
class CScn;
class CView;
// Loads the perspective of `view`'s camera into `gx` (NULL = current view).
extern "C" int TexMan_ApplyCamPersp_034C(CScn* scene, CDrawGX* gx, CView* view);
