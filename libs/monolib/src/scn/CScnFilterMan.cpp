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

// u32 flag-word helpers (testFlagMask/clearFlagMask are out of line in other
// units). The zeroing helpers are inline: the ctor's exception range starts
// after the first getGroupHandle call, so MWCC saw their bodies and knew they
// cannot throw. code_800B06A4.cpp still defines a plain global zeroFirstWord
// with the same body (called out of line there and from CMdlDynamics); the
// two copies should fold into one shared flag-word header.
extern "C" void clearFlagMask(u32* flags, u32 mask);

inline void ScnFilterZeroWord(void* word) { *(u32*)word = 0; }
inline void zeroFirstWord(void* word) { *(u32*)word = 0; }
inline void ScnFilterMan_setFlags(u32* word, u32 flags) { *word |= flags; }

CScnFilterMan::CScnFilterMan(CScn* scene) : mScene(scene) {
    ScnFilterZeroWord(&mFlags);
    zeroFirstWord(&mFlags);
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
        if (testFlagMask(&mFlags, 1) == 0) {
            mFilterList.erase(it);
        } else {
            mRemoveList.push_back(it);
        }
    }
}

void CScnFilterMan::update() {
    ScnFilterMan_setFlags(&mFlags, 1);
    for (reslist<CScnFilter*>::iterator it = mFilterList.begin(); it != mFilterList.end(); it++) {
        if ((*it)->isUpdateEnabled() == 0) {
            (*it)->updateIntensity((CScnFilterHost*)mScene);
        }
    }
    clearFlagMask(&mFlags, 1);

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
    CDeviceGX::getCacheInstance()->updateCmd1Words(1, 4, 5, 0, 1);
    sortByState();

    for (reslist<CScnFilter*>::iterator it = mFilterList.begin(); it != mFilterList.end(); it++) {
        if ((*it)->isRenderEnabled()) {
            (*it)->drawFilter((CScnFilterHost*)mScene);
        }
    }
}

void CScnFilterMan::cbRenderBefore(CScn*) {
    preRender();
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
}
