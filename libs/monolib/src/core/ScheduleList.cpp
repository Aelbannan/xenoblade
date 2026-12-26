
#include <types.h>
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
    virtual void updateNodes();
    virtual void addToDrawList(CScn* scene);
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

SLList* sMainScheduleList = nullptr;
SLList* sAlternateScheduleList = nullptr;

ScheduleList::ScheduleList() {
    mRes.reserve(slAllocHandle(), 0x200);
    mRes.clear();
}

ScheduleList::~ScheduleList() {
    for (reslist<CSchedule*>::iterator it = mRes.begin(); it != mRes.end(); ++it) {
        if (*it != nullptr) {
            delete *it;
            *it = nullptr;
        }
    }
    mRes.clear();
}

// Updates the schedules, then deletes those that have ended and want it.
void ScheduleList::step(f32 dt) {
    if (mRes.size() != 0) {
        for (reslist<CSchedule*>::iterator it = mRes.begin(); it != mRes.end() && it != reslist<CSchedule*>::iterator(nullptr); ++it) {
            (*it)->Update(dt);
        }
        bool removed;
        do {
            removed = false;
            for (reslist<CSchedule*>::iterator it = mRes.begin(); it != mRes.end() && it != reslist<CSchedule*>::iterator(nullptr); ++it) {
                CSchedule* item = *it;
                if (item->mFlags.mAutoDelete && !item->mFlags.mRunning) {
                    if (item != nullptr) {
                        delete item;
                        *it = nullptr;
                    }
                    mRes.erase(it);
                    removed = true;
                    break;
                }
            }
        } while (removed);
    }
}

void ScheduleList::updateNodes() {
    if (mRes.size() != 0) {
        for (reslist<CSchedule*>::iterator it = mRes.begin(); it != mRes.end() && it != reslist<CSchedule*>::iterator(nullptr); ++it) {
            (*it)->UpdateNodes();
        }
    }
}

// Adds the schedules of `scene` to the draw list.
void ScheduleList::addToDrawList(CScn* scene) {
    if (mRes.size() != 0) {
        for (reslist<CSchedule*>::iterator it = mRes.begin(); it != mRes.end(); ++it) {
            if (scene == (*it)->mScene) {
                (*it)->AddToDrawList();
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
        p = nullptr;
    }
    if (p == nullptr) {
        return nullptr;
    }
    if (p->Init(entries, data, resource, autoDelete, flag, scene) == 0) {
        if (p != nullptr) {
            delete p;
        }
        return nullptr;
    }

    mRes.push_back(p);
    return p;
}

// Deletes the schedule if it is in the list.
void ScheduleList::drop(CSchedule* x) {
    if (x == nullptr) return;
    reslist<CSchedule*>::iterator it = mRes.find(x);
    if (it == mRes.end()) return;
    if (x != nullptr) {
        delete x;
    }
    mRes.erase(it);
}

// Deletes the schedules attached to `act`; those that only aim at it forget it.
void ScheduleList::dropByAct(IEffectAct* act) {
    if (act == nullptr) return;
    reslist<CSchedule*>::iterator it = mRes.begin();
    while (it != mRes.end()) {
        reslist<CSchedule*>::iterator cur = it++;
        CSchedule* item = *cur;
        if (item->mAct == act) {
            if (item != nullptr) {
                delete item;
                *cur = nullptr;
            }
            mRes.erase(cur);
        } else if (item->mTargetAct == act) {
            item->mTargetAct = nullptr;
        }
    }
}

// The schedules forget `act`.
void ScheduleList::forgetAct(IEffectAct* act) {
    reslist<CSchedule*>::iterator it = mRes.begin();
    while (it != mRes.end()) {
        reslist<CSchedule*>::iterator cur = it++;
        if ((*cur)->mAct == act) {
            (*cur)->mAct = nullptr;
        } else if ((*cur)->mTargetAct == act) {
            (*cur)->mTargetAct = nullptr;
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
    SLList* list = mtl::MemManager::getMaxAllocSize(slAllocHandle()) >= sizeof(ScheduleList) ? new (slAllocHandle()) ScheduleList() : nullptr;
    if (alternate == 0) {
        sMainScheduleList = list;
    }
    if (alternate != 0) {
        sAlternateScheduleList = list;
    }
}

void SchedList_TeardownAll(u32 both) {
    if (both != 0) {
        if (sAlternateScheduleList != nullptr) {
            delete sAlternateScheduleList;
            sAlternateScheduleList = nullptr;
        }
    }
    if (sMainScheduleList != nullptr) {
        delete sMainScheduleList;
        sMainScheduleList = nullptr;
    }
}

void SchedList_StepBoth(f32 x) {
    SLList* a = sMainScheduleList;
    if (a != nullptr) {
        a->step(x);
    }
    SLList* b = sAlternateScheduleList;
    if (b != nullptr) {
        b->step(x);
    }
}

void SchedList_UpdateNodesBoth() {
    SLList* a = sMainScheduleList;
    if (a != nullptr) {
        a->updateNodes();
    }
    SLList* b = sAlternateScheduleList;
    if (b != nullptr) {
        b->updateNodes();
    }
}

void SchedList_AddToDrawListBoth(CScn* scene) {
    SLList* a = sMainScheduleList;
    if (a != nullptr) {
        a->addToDrawList(scene);
    }
    SLList* b = sAlternateScheduleList;
    if (b != nullptr) {
        b->addToDrawList(scene);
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
    if (sMainScheduleList != nullptr) {
        delete sMainScheduleList;
        sMainScheduleList = nullptr;
    }
    list = mtl::MemManager::getMaxAllocSize(slAllocHandle()) >= sizeof(ScheduleList) ? new (slAllocHandle()) ScheduleList() : nullptr;
    sMainScheduleList = list;

    if (sAlternateScheduleList != nullptr) {
        if (sAlternateScheduleList != nullptr) {
            delete sAlternateScheduleList;
            sAlternateScheduleList = nullptr;
        }
        list = mtl::MemManager::getMaxAllocSize(slAllocHandle()) >= sizeof(ScheduleList) ? new (slAllocHandle()) ScheduleList() : nullptr;
        sAlternateScheduleList = list;
    }
}

void SchedList_DropBoth(CSchedule* sched) {
    SLList* a = sMainScheduleList;
    if (a != nullptr) {
        a->drop(sched);
    }
    SLList* b = sAlternateScheduleList;
    if (b != nullptr) {
        b->drop(sched);
    }
}

u32 SchedList_TallyBoth() {
    u32 total = 0;
    SLList* a = sMainScheduleList;
    if (a != nullptr) {
        total = a->tally();
    }
    SLList* b = sAlternateScheduleList;
    if (b != nullptr) {
        total += b->tally();
    }
    return total;
}
