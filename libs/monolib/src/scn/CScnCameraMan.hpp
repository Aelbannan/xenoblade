#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/core/CViewRoot.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/work/CWorkThread.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/scn/CScnItemPool.hpp"


class CScn;

#include "monolib/work/CEvent1.hpp"

// Work event payload for WorkEvent3 (event id 0x15 = camera select).
struct CScnCameraEvent {
    s32 mId;        // +0x00
    void* pData;    // +0x04
    u32 dataSize;   // +0x08
};


// Scene camera manager: keeps a camera-id -> view-id table and resolves the
// current camera through the scene pool's camera item list.
class CScnCameraMan : public IWorkEvent {
public:
    CScnCameraMan(CScn* scene);
    virtual ~CScnCameraMan();
    virtual bool WorkEvent1(UNKTYPE* payload, const char* cmd);
    virtual bool WorkEvent3(UNKTYPE* event);

    // View registration / lookup helpers (out of line; retail keeps one copy
    // of each in this TU).
    void swapViewParam(CView* view, u32 idx);
    bool syncCameraToView();
    void refreshCurrentCamera();
    CWorkThread* getViewThread(s32 id);
    CScnItemCamera* findItem(s32 id);
    CScnItemCamera* findItem(s32 id) const;
    CScnItemCamera* findViewItem(CView* view);
    CScnItemCamera* findViewItem(CView* view) const;

    // +0x00: vtable (compiler-managed)
    CScn* mScene;              // +0x04 owning scene
    u32 mViews[10];            // +0x08 - camera id -> view id table
    u32 mCount;                // +0x30
    s32 mCamId;                // +0x34
};

// Camera-manager factory: creates camera `idx` in the pool (defined in
// CScnItemCamera.cpp).
CScnItemCamera* ScnCamFactory(CScn* scene, int idx);

// Registers / removes the camera command of the script interpreter.
void CamMan_EvalScript0_B3FC();
void CamMan_EvalScript_B408();
