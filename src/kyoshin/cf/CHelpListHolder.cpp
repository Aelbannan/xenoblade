// CHelpListHolder helpers. Retail places these three non-weak functions after
// CHelpManager.o's __sinit (and the weak CHelp_ToAttack::reset it pulls in);
// MWCC always emits __sinit last among a TU's non-weak functions, so they are
// their own TU (own extab/extabindex run 0x80019CA0/0x8003211C).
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

// Retail calls this through real `bl`s from CHelpManager::update / the sinit.
void cf::CHelpListHolder::update() {
    if (mHelps == NULL) return;
    if (cf::CHelp::isTutorialOpen() != 0) return;
    int keep = 1;
    for (int i = 0; mHelps[i] != NULL; i++) {
        // No item local: retail reloads mHelps[i] at every use (the
        // virtual calls block CSE), so each access re-indexes (r29/r30/r31
        // coloring with no extra saved reg).
        // bool local: MWCC's -O4,p idiom for the != 0 check (neg/or/srwi).
        bool isActive = CtrlRemote_TouchBitByArg(mHelps[i]->mSeenFlag) != 0;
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
