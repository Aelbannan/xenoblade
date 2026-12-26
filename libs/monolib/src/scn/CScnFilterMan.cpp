// CScnFilterMan: the scene's filter list.

#include "libs/monolib/src/scn/CScnFilterMan.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CGXCache.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/core/CViewRoot.hpp"

CScnFilterMan::CScnFilterMan(CScn* scene) : mScene(scene) {
    mFlags.clear();
    mFilterList.reserve(scene->getGroupHandle(), 4);
    mRemoveList.reserve(scene->getGroupHandle(), 4);
    scene->addRenderCB(this, 3, 0);
}

CScnFilterMan::~CScnFilterMan() {
    mScene->removeRenderCB(this);
    mFilterList.destroy();
    mRemoveList.destroy();
}

void CScnFilterMan::appendFilter(CScnFilter* filter) {
    mFilterList.push_back(filter);
}

// Remove `filter`. While update() walks the list (FLAG_WALKING) the removal
// is queued on mRemoveList instead.
void CScnFilterMan::removeFilter(CScnFilter* filter) {
    reslist<CScnFilter*>::iterator it = std::find(mFilterList.begin(), mFilterList.end(), filter);
    if (it != mFilterList.end()) {
        if (!mFlags.test(FLAG_WALKING)) {
            mFilterList.erase(it);
        } else {
            mRemoveList.push_back(it);
        }
    }
}

void CScnFilterMan::update() {
    mFlags.set(FLAG_WALKING);
    for (reslist<CScnFilter*>::iterator it = mFilterList.begin(); it != mFilterList.end(); it++) {
        if (!(*it)->isUpdateDisabled()) {
            (*it)->updateTime(mScene);
        }
    }
    mFlags.reset(FLAG_WALKING);

    for (reslist<reslist<CScnFilter*>::iterator>::iterator it = mRemoveList.begin(); it != mRemoveList.end(); it++) {
        mFilterList.erase(*it);
    }
    mRemoveList.clear();
}

// Bubble sort by priority, lowest first.
void CScnFilterMan::sortByPriority() {
    bool swapped;
    do {
        swapped = false;
        for (reslist<CScnFilter*>::iterator it = mFilterList.begin(); it != mFilterList.end(); it++) {
            reslist<CScnFilter*>::iterator next = it;
            next++;
            if (next == mFilterList.end()) {
                break;
            }
            if ((*it)->getPriority() > (*next)->getPriority()) {
                CScnFilter* later = *next;
                *next = *it;
                *it = later;
                swapped = true;
            }
        }
    } while (swapped);
}

void CScnFilterMan::preRender() {
    if (mFilterList.size() == 0) {
        return;
    }
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CDeviceGX::getCacheInstance()->setBlend(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR, 1);
    sortByPriority();

    for (reslist<CScnFilter*>::iterator it = mFilterList.begin(); it != mFilterList.end(); it++) {
        if ((*it)->isDrawEnabled()) {
            (*it)->drawFilter(mScene);
        }
    }
}

void CScnFilterMan::cbRenderBefore(CScn*) {
    preRender();
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
}
