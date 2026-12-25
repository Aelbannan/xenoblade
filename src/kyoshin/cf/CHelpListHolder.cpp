// The list of help texts. A file of its own: these functions stand behind the static initializer of CHelpManager.cpp,
// which is always the last function of a file.
#include <types.h>
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/help/CHelp.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"

cf::CHelpListHolder::CHelpListHolder() {
    mHelps = NULL;
    mPollAll = 0;
}

void cf::CHelpListHolder::bindHelps(CHelp** helps, u8 pollAll) {
    mHelps = helps;
    mPollAll = pollAll;
    if (helps != NULL) {
        // Run each registered object's vtable slot 0x08 (reset).
        for (int i = 0; mHelps[i] != NULL; i++) {
            cf::CHelp* item = mHelps[i];
            item->reset();
        }
    }
}

void cf::CHelpListHolder::update() {
    if (mHelps == NULL) return;
    if (cf::CHelp::isTutorialOpen() != 0) return;
    int keep = 1;
    for (int i = 0; mHelps[i] != NULL; i++) {
        // mHelps[i] is read again at every use, a local changes the code, and so does a test without the bool.
        bool isActive = getGameFlag(mHelps[i]->mSeenFlag) != 0;
        if (!isActive) {
            if (mHelps[i]->isTriggered() != 0) {
                mHelps[i]->dispatchHelp();
            }
            if (mPollAll == 0) {
                return;
            }
            keep = 0;
        }
    }
    if (keep != 0) {
        mHelps = NULL;
    }
}
