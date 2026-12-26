// The list of help texts. A file of its own: these functions stand behind the static initializer of CHelpManager.cpp,
// which is always the last function of a file.
#include <types.h>
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/help/CHelp.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"

cf::CHelpListHolder::CHelpListHolder() {
    mHelps = nullptr;
    mPollAll = 0;
}

void cf::CHelpListHolder::bindHelps(CHelp** helps, u8 pollAll) {
    mHelps = helps;
    mPollAll = pollAll;
    if (helps != nullptr) {
        for (int i = 0; mHelps[i] != nullptr; i++) {
            cf::CHelp* item = mHelps[i];
            item->reset();
        }
    }
}

void cf::CHelpListHolder::update() {
    if (mHelps == nullptr) return;
    if (cf::CHelp::isTutorialOpen()) return;
    int allSeen = 1;
    for (int i = 0; mHelps[i] != nullptr; i++) {
        // mHelps[i] is read again at every use, a local changes the code, and so does a test without the bool.
        bool isActive = getGameFlag(mHelps[i]->mSeenFlag) != 0;
        if (!isActive) {
            if (mHelps[i]->isTriggered()) {
                mHelps[i]->dispatchHelp();
            }
            if (mPollAll == 0) {
                return;
            }
            allSeen = 0;
        }
    }
    if (allSeen != 0) {
        mHelps = nullptr;
    }
}
