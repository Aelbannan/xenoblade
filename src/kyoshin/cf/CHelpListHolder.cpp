// CHelpListHolder helpers. Retail places these three non-weak functions after
// CHelpManager.o's __sinit (and the weak CHelp_ToAttack::reset it pulls in);
// MWCC always emits __sinit last among a TU's non-weak functions, so they are
// their own TU (own extab/extabindex run 0x80019CA0/0x8003211C).
#include <types.h>
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/help/CHelp.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"

cf::CHelpListHolder::CHelpListHolder() {
    mItems = NULL;
    mFlag = 0;
}

void cf::CHelpListHolder::bindItems(void** items, u8 flag) {
    mItems = items;
    mFlag = flag;
    if (items != NULL) {
        // Run each registered object's vtable slot 0x08 (reset).
        for (int i = 0; mItems[i] != NULL; i++) {
            cf::CHelp* item = (cf::CHelp*)mItems[i];
            item->reset();
        }
    }
}

// Retail calls this through real `bl`s from CHelpManager::update / the sinit.
void cf::CHelpListHolder::clear() {
    if (mItems == NULL) return;
    if (CHelp_ForwardPartyNotice() != 0) return;
    int keep = 1;
    for (int i = 0; mItems[i] != NULL; i++) {
        // No item local: retail reloads mItems[i] at every use (the
        // virtual calls block CSE), so each access re-indexes (r29/r30/r31
        // coloring with no extra saved reg).
        // bool local: MWCC's -O4,p idiom for the != 0 check (neg/or/srwi).
        bool isActive = CtrlRemote_TouchBitByArg(((cf::CHelp*)mItems[i])->mOwner) != 0;
        if (!isActive) {
            if (((cf::CHelp*)mItems[i])->isTriggered() != 0) {
                ((cf::CHelp*)mItems[i])->dispatchHelp();
            }
            if (mFlag == 0) {
                return;
            }
            keep = 0;
        }
    }
    if (keep != 0) {
        mItems = NULL;
    }
}
