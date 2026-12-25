
#include <harness_catalog.h>
#include "monolib/core/ScheduleList.hpp"
#include "monolib/core/CSchedule.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/util/reslist.hpp"
#include "monolib/effect/EffectRoot.hpp"


// The class names come from the RTTI strings, the member names are guesses. (name-guess)
struct __declspec(novtable) IScheduleContainer {
    virtual ~IScheduleContainer() = 0;
};
inline IScheduleContainer::~IScheduleContainer() {}

static mtl::ALLOC_HANDLE slAllocHandle() {
    return gEffectSystem.allocHandle;
}

struct ScheduleList : IScheduleContainer {
    ScheduleList();
    virtual ~ScheduleList();
    virtual void step(f32 dt);
    virtual void sweepAll();
    virtual void sweepMatched(CScn* scene);
    virtual CSchedule* add(ScheduleEntry* entries, u8* p8, CResEntry* pc, u32 fa, u32 fb, CScn* scene);
    virtual void drop(CSchedule* item);
    virtual void dropByAct(IEffectAct* act);
    virtual void forgetAct(IEffectAct* act);
    virtual u32 tally();
    virtual void* ringHead();

    reslist<CSchedule*> mRes;
};

typedef _reslist_node<CSchedule*> SLNode;

typedef ScheduleList SLList;

SLList* sMainScheduleList = 0;
SLList* sAlternateScheduleList = 0;

ScheduleList::ScheduleList() {
    mRes.reserve(slAllocHandle(), 0x200);
    mRes.clear();
}

ScheduleList::~ScheduleList() {
    SLNode* iNode;
    CSchedule* item;

    iNode = mRes.mStartNodePtr->mNext;
    while (iNode != mRes.mStartNodePtr) {
        item = iNode->mItem;
        if (item != 0) {
            delete item;
            iNode->mItem = 0;
        }
        iNode = iNode->mNext;
    }
    mRes.clear();
}

// Updates the schedules, then deletes those that have ended and want it.
void ScheduleList::step(f32 dt) {
    SLNode* node;
    u32 count = 0;
    CSchedule* item;
    SLNode* sentinel;
    u16 flags;
    SLNode* rnode;
    int removed;

    sentinel = mRes.mStartNodePtr;
    node = sentinel->mNext;
    while (node != sentinel) {
        node = node->mNext;
        count++;
    }
    if (count != 0) {
        node = (*(SLNode**)&mRes.mStartNodePtr)->mNext;
        while (node != mRes.mStartNodePtr && node != 0) {
            (node->mItem)->Update(dt);
            node = node->mNext;
        }
        do {
            removed = 0;
            sentinel = mRes.mStartNodePtr;
            rnode = sentinel->mNext;
            while (rnode != sentinel && rnode != 0) {
                item = rnode->mItem;
                if (item->mFlags.mAutoDelete && !item->mFlags.mRunning) {
                    if (item != 0) {
                        delete item;
                        rnode->mItem = 0;
                    }
                    {
                        SLNode* prev = rnode->mPrev;
                        SLNode* next = rnode->mNext;
                        prev->mNext = next;
                        next->mPrev = prev;
                        rnode->mNext = 0;
                    }
                    removed = 1;
                    break;
                }
                rnode = rnode->mNext;
            }
        } while (removed != 0);
    }
}

void ScheduleList::sweepAll() {
    SLNode* node;
    u32 count = 0;
    SLNode* sentinel;
    sentinel = mRes.mStartNodePtr;
    node = sentinel->mNext;
    while (node != sentinel) {
        node = node->mNext;
        count++;
    }
    if (count != 0) {
        node = (*(SLNode**)&mRes.mStartNodePtr)->mNext;
        while (node != mRes.mStartNodePtr && node != 0) {
            node->mItem->ReleaseAllItems();
            node = node->mNext;
        }
    }
}

// Adds the schedules of `scene` to the draw list.
void ScheduleList::sweepMatched(CScn* scene) {
    SLNode* node;
    u32 count = 0;
    SLNode* sentinel;
    sentinel = mRes.mStartNodePtr;
    node = sentinel->mNext;
    while (node != sentinel) {
        node = node->mNext;
        count++;
    }
    if (count != 0) {
        node = (*(SLNode**)&mRes.mStartNodePtr)->mNext;
        while (node != mRes.mStartNodePtr) {
            CSchedule* item = node->mItem;
            if (scene == item->mScene) {
                item->FeedTargetDist();
            }
            node = node->mNext;
        }
    }
}

// Makes a schedule and adds it to the list.
CSchedule* ScheduleList::add(ScheduleEntry* entries, u8* p8, CResEntry* pc,
                             u32 fa, u32 fb, CScn* scene) {
    CSchedule* p;

    if (mtl::MemManager::getMaxAllocSize(slAllocHandle()) >= 0xf0) {
        p = new (slAllocHandle()) CSchedule;
    } else {
        p = 0;
    }
    if (p == 0) {
        return 0;
    }
    if (p->Init(entries, p8, pc, fa, fb, scene) == 0) {
        if (p != 0) {
            delete p;
        }
        return 0;
    }

    mRes.push_back(p);
    return p;
}

// Deletes the schedule if it is in the list.
void ScheduleList::drop(CSchedule* x) {
    SLNode* node;
    SLNode* sentinel;
    if (x == 0) return;
    sentinel = mRes.mStartNodePtr;
    node = sentinel->mNext;
    while (node != sentinel && node->mItem != x) {
        node = node->mNext;
    }
    if (node == sentinel) return;
    if (x != 0) {
        delete x;
    }
    {
        SLNode* prev = node->mPrev;
        SLNode* next = node->mNext;
        prev->mNext = next;
        next->mPrev = prev;
        node->mNext = 0;
    }
}

// Deletes the schedules attached to `act`; those that only aim at it forget it.
void ScheduleList::dropByAct(IEffectAct* act) {
    SLNode* node;
    SLNode* cur;
    CSchedule* item;
    if (act == NULL) return;
    node = (*(SLNode**)&mRes.mStartNodePtr)->mNext;
    while (node != mRes.mStartNodePtr) {
        cur = node;
        node = node->mNext;
        item = cur->mItem;
        if (item->mAct == act) {
            if (item != 0) {
                delete item;
                cur->mItem = 0;
            }
            {
                SLNode* prev = cur->mPrev;
                SLNode* next = cur->mNext;
                prev->mNext = next;
                next->mPrev = prev;
                cur->mNext = 0;
            }
        } else if (item->mTargetAct == act) {
            item->mTargetAct = NULL;
        }
    }
}

// The schedules forget `act`.
void ScheduleList::forgetAct(IEffectAct* act) {
    SLNode* cur;
    SLNode* node;
    SLNode* sentinel;
    CSchedule* item;
    sentinel = mRes.mStartNodePtr;
    node = sentinel->mNext;
    while (node != mRes.mStartNodePtr) {
        cur = node;
        node = node->mNext;
        item = cur->mItem;
        if (item->mAct == act) {
            item->mAct = NULL;
        } else if (item->mTargetAct == act) {
            item->mTargetAct = NULL;
        }
    }
}

u32 ScheduleList::tally() {
    SLNode* node;
    SLNode* sentinel;
    u32 count = 0;
    sentinel = mRes.mStartNodePtr;
    node = sentinel->mNext;
    while (node != sentinel) {
        node = node->mNext;
        count++;
    }
    return count;
}

// Walks the whole ring, although the result is its start.
void* ScheduleList::ringHead() {
    SLNode* head = mRes.mStartNodePtr;
    SLNode* cur = head->mNext;
    while (cur != head) {
        cur = cur->mNext;
    }
    return head;
}

// Creates the main list (0) or the alternate one.
void SchedList_CreateList(int arg) {
    SLList* list = mtl::MemManager::getMaxAllocSize(slAllocHandle()) >= sizeof(ScheduleList) ? new (slAllocHandle()) ScheduleList() : 0;
    if (arg == 0) {
        sMainScheduleList = list;
    }
    if (arg != 0) {
        sAlternateScheduleList = list;
    }
}

void SchedList_TeardownAll(u32 both) {
    if (both != 0) {
        if (sAlternateScheduleList != 0) {
            delete sAlternateScheduleList;
            sAlternateScheduleList = 0;
        }
    }
    if (sMainScheduleList != 0) {
        delete sMainScheduleList;
        sMainScheduleList = 0;
    }
}

void SchedList_StepBoth(f32 x) {
    SLList* a = sMainScheduleList;
    if (a != 0) {
        a->step(x);
    }
    SLList* b = sAlternateScheduleList;
    if (b != 0) {
        b->step(x);
    }
}

void SchedList_AdvanceBoth() {
    SLList* a = sMainScheduleList;
    if (a != 0) {
        a->sweepAll();
    }
    SLList* b = sAlternateScheduleList;
    if (b != 0) {
        b->sweepAll();
    }
}

void SchedList_FindBoth(CScn* scene) {
    SLList* a = sMainScheduleList;
    if (a != 0) {
        a->sweepMatched(scene);
    }
    SLList* b = sAlternateScheduleList;
    if (b != 0) {
        b->sweepMatched(scene);
    }
}

// The alternate list takes what starts while a resource bank is bound.
CSchedule* SchedList_RouteAddReq(ScheduleEntry* entries, u8* p1, CResEntry* p2, u32 p3, u32 p4, CScn* scene) {
    SLList* list;
    u32 use54 = 0;
    if (gEffectSystem.mFlags.mResBank && p4 == 0) {
        use54 = 1;
    }
    list = use54 ? sAlternateScheduleList : sMainScheduleList;
    return list->add(entries, p1, p2, p3, p4, scene);
}

// Creates the lists again; the alternate one only if there was one.
void SchedList_ResetBoth() {
    SLList* list;
    if (sMainScheduleList != 0) {
        delete sMainScheduleList;
        sMainScheduleList = 0;
    }
    list = mtl::MemManager::getMaxAllocSize(slAllocHandle()) >= sizeof(ScheduleList) ? new (slAllocHandle()) ScheduleList() : 0;
    sMainScheduleList = list;

    if (sAlternateScheduleList != 0) {
        if (sAlternateScheduleList != 0) {
            delete sAlternateScheduleList;
            sAlternateScheduleList = 0;
        }
        list = mtl::MemManager::getMaxAllocSize(slAllocHandle()) >= sizeof(ScheduleList) ? new (slAllocHandle()) ScheduleList() : 0;
        sAlternateScheduleList = list;
    }
}

void SchedList_DropBoth(CSchedule* sched) {
    SLList* a = sMainScheduleList;
    if (a != 0) {
        a->drop(sched);
    }
    SLList* b = sAlternateScheduleList;
    if (b != 0) {
        b->drop(sched);
    }
}

u32 SchedList_TallyBoth() {
    u32 total = 0;
    SLList* a = sMainScheduleList;
    if (a != 0) {
        total = a->tally();
    }
    SLList* b = sAlternateScheduleList;
    if (b != 0) {
        total += b->tally();
    }
    return total;
}
