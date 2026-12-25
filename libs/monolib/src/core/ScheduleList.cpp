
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
    virtual CSchedule* add(ScheduleEntry* entries, u8* data, CResEntry* resource, u32 autoDelete, u32 flag,
                           CScn* scene);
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
    for (reslist<CSchedule*>::iterator it = mRes.begin(); it != mRes.end(); ++it) {
        if (*it != 0) {
            delete *it;
            *it = 0;
        }
    }
    mRes.clear();
}

// Updates the schedules, then deletes those that have ended and want it.
void ScheduleList::step(f32 dt) {
    if (mRes.size() != 0) {
        for (reslist<CSchedule*>::iterator it = mRes.begin(); it != mRes.end() && it != reslist<CSchedule*>::iterator(NULL); ++it) {
            (*it)->Update(dt);
        }
        bool removed;
        do {
            removed = false;
            for (reslist<CSchedule*>::iterator it = mRes.begin(); it != mRes.end() && it != reslist<CSchedule*>::iterator(NULL); ++it) {
                CSchedule* item = *it;
                if (item->mFlags.mAutoDelete && !item->mFlags.mRunning) {
                    if (item != 0) {
                        delete item;
                        *it = 0;
                    }
                    mRes.erase(it);
                    removed = true;
                    break;
                }
            }
        } while (removed);
    }
}

void ScheduleList::sweepAll() {
    if (mRes.size() != 0) {
        for (reslist<CSchedule*>::iterator it = mRes.begin(); it != mRes.end() && it != reslist<CSchedule*>::iterator(NULL); ++it) {
            (*it)->ReleaseAllItems();
        }
    }
}

// Adds the schedules of `scene` to the draw list.
void ScheduleList::sweepMatched(CScn* scene) {
    if (mRes.size() != 0) {
        for (reslist<CSchedule*>::iterator it = mRes.begin(); it != mRes.end(); ++it) {
            if (scene == (*it)->mScene) {
                (*it)->FeedTargetDist();
            }
        }
    }
}

// Makes a schedule and adds it to the list.
CSchedule* ScheduleList::add(ScheduleEntry* entries, u8* data, CResEntry* resource,
                             u32 autoDelete, u32 flag, CScn* scene) {
    CSchedule* p;

    if (mtl::MemManager::getMaxAllocSize(slAllocHandle()) >= 0xf0) {
        p = new (slAllocHandle()) CSchedule;
    } else {
        p = 0;
    }
    if (p == 0) {
        return 0;
    }
    if (p->Init(entries, data, resource, autoDelete, flag, scene) == 0) {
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
    if (x == 0) return;
    reslist<CSchedule*>::iterator it = mRes.find(x);
    if (it == mRes.end()) return;
    if (x != 0) {
        delete x;
    }
    mRes.erase(it);
}

// Deletes the schedules attached to `act`; those that only aim at it forget it.
void ScheduleList::dropByAct(IEffectAct* act) {
    if (act == NULL) return;
    reslist<CSchedule*>::iterator it = mRes.begin();
    while (it != mRes.end()) {
        reslist<CSchedule*>::iterator cur = it++;
        CSchedule* item = *cur;
        if (item->mAct == act) {
            if (item != 0) {
                delete item;
                *cur = 0;
            }
            mRes.erase(cur);
        } else if (item->mTargetAct == act) {
            item->mTargetAct = NULL;
        }
    }
}

// The schedules forget `act`.
void ScheduleList::forgetAct(IEffectAct* act) {
    reslist<CSchedule*>::iterator it = mRes.begin();
    while (it != mRes.end()) {
        reslist<CSchedule*>::iterator cur = it++;
        if ((*cur)->mAct == act) {
            (*cur)->mAct = NULL;
        } else if ((*cur)->mTargetAct == act) {
            (*cur)->mTargetAct = NULL;
        }
    }
}

u32 ScheduleList::tally() {
    return mRes.size();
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
void SchedList_CreateList(int alternate) {
    SLList* list = mtl::MemManager::getMaxAllocSize(slAllocHandle()) >= sizeof(ScheduleList) ? new (slAllocHandle()) ScheduleList() : 0;
    if (alternate == 0) {
        sMainScheduleList = list;
    }
    if (alternate != 0) {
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
CSchedule* SchedList_RouteAddReq(ScheduleEntry* entries, u8* data, CResEntry* resource, u32 autoDelete, u32 flag, CScn* scene) {
    SLList* list;
    u32 useAlternate = 0;
    if (gEffectSystem.mFlags.mResBank && flag == 0) {
        useAlternate = 1;
    }
    list = useAlternate ? sAlternateScheduleList : sMainScheduleList;
    return list->add(entries, data, resource, autoDelete, flag, scene);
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
