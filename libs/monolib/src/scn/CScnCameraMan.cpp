// Camera manager of a scene: which view shows which camera, and the camera commands.

#include <types.h>
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "monolib/scn/CScn.hpp"
#include <revolution/MTX.h>
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/core/CScriptCode.hpp"
#include "monolib/work/CEventScript.hpp"
#include "monolib/scn/CScnItemPool.hpp"

// Key of the camera-select script command (name-guess).
char* sCamSetCmdKey = "camset %d %v3 %v3 %f %f %f %f";

// name-guess: retail .sdata 0x80663A0C holds the no-view sentinel.
u32 sNoViewId = 0xFFFFFFFF;

// Stores the owning scene, fills every view slot with the "no view"
// sentinel, then creates the ten default cameras (0..9) in the scene pool.
CScnCameraMan::CScnCameraMan(CScn* scene) {
    mScene = scene;
    mCount = 0;
    mCamId = 0;
    for (int i = 0; i < 10; i++) {
        mViews[mCount++] = sNoViewId;
    }
    for (int i = 0; i < 10; i++) {
        ScnCamFactory(mScene, i);
    }
}

CScnCameraMan::~CScnCameraMan() {
    // The views that were registered no longer pass their events to the scene.
    for (s16 i = 0; i < mCount; i++) {
        CView* view = CViewRoot::getView(mViews[i]);
        if (view != nullptr) {
            view->detachEvent(mScene);
        }
    }
}

// Registers `view` at mViews[idx]: first releases the previously registered
// view from the scene when it is still valid and
// differs from the new one, then hands the new view the scene event and stores its id.
void CScnCameraMan::swapViewParam(CView* view, u32 idx) {
    u32 vid = mViews[idx];
    if (vid != 0xFFFFFFFF && vid != view->mWorkID) {
        CView* v = CViewRoot::getView(vid);
        if (v != nullptr) {
            IWorkEvent* event = mScene;
            v->detachEvent(event);
        }
    }
    IWorkEvent* event = mScene;
    view->enqueueContextMsg((u32)event);
    mViews[idx] = view->mWorkID;
}

// Records the camera item matching the current view as the current camera.
bool CScnCameraMan::syncCameraToView() {
    CView* view = CView::getCurrentView();
    CScnItemCamera* item = findViewItem(view);
    if (item == nullptr) {
        return false;
    }
    mCamId = item->mIndex;
    return true;
}

// Looks up the camera item whose camera id equals the current camera id and
// refreshes it through its vtable+0x14 slot.
void CScnCameraMan::refreshCurrentCamera() {
    findItem(mCamId)->apply();
}

// Returns the CView work thread registered in mViews[id]. A negative id
// falls back to the current camera id (sign-extended from s16, matching
// retail's extsh). If the slot is unregistered (0xFFFFFFFF), walks the
// camera list until a registered view is found and resolves its work
// thread. The thread must be in the CView range; otherwise NULL.
CWorkThread* CScnCameraMan::getViewThread(s32 id) {
    if (id < 0) {
        id = (s16)mCamId;
    }

    CScnItemList* list = mScene->mItemPool->lookupSubPool(CScnItem::ITEM_CAMERA);
    for (CScnItemList::iterator it = list->begin(); it != list->end(); ++it) {
        if (mViews[id] != 0xFFFFFFFF) {
            return CView::convertToView(CWorkUtil::getWorkThread(mViews[id]));
        }
    }
    return nullptr;
}

// Searches the scene pool's camera list for the item whose camera id equals
// `id` (falling back to the current camera id when `id` is negative).
CScnItemCamera* CScnCameraMan::findItem(s32 id) {
    if (id < 0) {
        id = mCamId;
    }

    CScnItemList* list = mScene->mItemPool->lookupSubPool(CScnItem::ITEM_CAMERA);
    for (CScnItemList::iterator it = list->begin(); it != list->end(); ++it) {
        CScnItemCamera* item = (CScnItemCamera*)*it;
        if (id == item->mIndex) {
            return item;
        }
    }
    return nullptr;
}

CScnItemCamera* CScnCameraMan::findItem(s32 id) const {
    if (id < 0) {
        id = mCamId;
    }

    CScnItemList* list = mScene->mItemPool->lookupSubPool(CScnItem::ITEM_CAMERA);
    for (CScnItemList::const_iterator it = list->begin(); it != list->end(); ++it) {
        CScnItemCamera* item = (CScnItemCamera*)*it;
        if (id == item->mIndex) {
            return item;
        }
    }
    return nullptr;
}

// Finds the camera shown by `view`.
CScnItemCamera* CScnCameraMan::findViewItem(CView* view) {
    CScnItemList* list = mScene->mItemPool->lookupSubPool(CScnItem::ITEM_CAMERA);
    for (CScnItemList::iterator it = list->begin(); it != list->end(); ++it) {
        CScnItemCamera* item = (CScnItemCamera*)*it;
        u32 viewId = mViews[item->mIndex];
        if (viewId == view->mWorkID) {
            return item;
        }
    }
    return nullptr;
}

CScnItemCamera* CScnCameraMan::findViewItem(CView* view) const {
    CScnItemList* list = mScene->mItemPool->lookupSubPool(CScnItem::ITEM_CAMERA);
    for (CScnItemList::const_iterator it = list->begin(); it != list->end(); ++it) {
        CScnItemCamera* item = (CScnItemCamera*)*it;
        u32 viewId = mViews[item->mIndex];
        if (viewId == view->mWorkID) {
            return item;
        }
    }
    return nullptr;
}

// Runs the script of the event when there is a current camera.
bool CScnCameraMan::WorkEvent3(CEventScript* pEvent) {
    if (pEvent->mId == CEventScript::ID_CAMERA) {
        if (findItem(mCamId) != nullptr) {
            CScriptCode::parseLines(this, pEvent->mData, pEvent->mDataSize);
            return true;
        }
    }
    return false;
}

void CScnCameraMan::registerCommands() { CScriptCode::registerCmd(sCamSetCmdKey, nullptr); }

void CScnCameraMan::unregisterCommands() { CScriptCode::unregisterCmd(sCamSetCmdKey); }

// Handles the "camset" script command: rotation, field of view, near/far planes,
// position and distance for the current camera.
bool CScnCameraMan::WorkEvent1(CToken* token, const char* cmd) {
    if (cmd == sCamSetCmdKey) {
        CScnItemCamera* item = findItem(mCamId);
        if (item != nullptr) {
            // Slot 2: rotation in degrees.
            ml::CVec3 rot;
            ml::CVec3 dir = *token->getVec3Param(2) * 0.017453289f;
            ml::CCamUtil::getXYZ2ZXY(rot, dir);
            item->mTransform.setRot(rot);

            item->setFovY(token->getFloatParam(3));

            item->setNearFar(token->getFloatParam(4), token->getFloatParam(5));

            // Slot 1 holds the new position; slot 6 the camera distance.
            item->placeAt(token->getVec3Param(1));
            item->setDist(token->getFloatParam(6));
            return true;
        }
    }
    return false;
}
