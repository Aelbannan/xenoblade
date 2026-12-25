// CScnFilterMan: the scene's filter list.
//
// Retail builds this TU with inlining off, so every reslist<CScnFilter*> and
// reslist<reslist<CScnFilter*>::iterator> member it uses is emitted out of
// line right after its first caller, with inline non-template helpers ahead
// of the template members.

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

// Remove `filter`. While update() walks the list (mFlags bit 0) the removal
// is queued on mRemoveList instead.
void CScnFilterMan::toggleFilter(CScnFilter* filter) {
    reslist<CScnFilter*>::iterator it = std::find(mFilterList.begin(), mFilterList.end(), filter);
    if (it != mFilterList.end()) {
        if (!mFlags.test(1)) {
            mFilterList.erase(it);
        } else {
            mRemoveList.push_back(it);
        }
    }
}

void CScnFilterMan::update() {
    mFlags.set(1);
    for (reslist<CScnFilter*>::iterator it = mFilterList.begin(); it != mFilterList.end(); it++) {
        if ((*it)->isUpdateEnabled() == 0) {
            (*it)->updateIntensity(mScene);
        }
    }
    mFlags.reset(1);

    for (reslist<reslist<CScnFilter*>::iterator>::iterator it = mRemoveList.begin(); it != mRemoveList.end(); it++) {
        mFilterList.erase(*it);
    }
    mRemoveList.clear();
}

// Bubble sort by state, lowest first.
void CScnFilterMan::sortByState() {
    bool swapped;
    do {
        swapped = false;
        for (reslist<CScnFilter*>::iterator it = mFilterList.begin(); it != mFilterList.end(); it++) {
            reslist<CScnFilter*>::iterator next = it;
            next++;
            if (next == mFilterList.end()) {
                break;
            }
            if ((*it)->getState() > (*next)->getState()) {
                CScnFilter* tmp = *next;
                *next = *it;
                *it = tmp;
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
    sortByState();

    for (reslist<CScnFilter*>::iterator it = mFilterList.begin(); it != mFilterList.end(); it++) {
        if ((*it)->isRenderEnabled()) {
            (*it)->drawFilter(mScene);
        }
    }
}

void CScnFilterMan::cbRenderBefore(CScn*) {
    preRender();
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
}
