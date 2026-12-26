#include <types.h>
#include "monolib/coli/CTaskColiManager.hpp"
#include "monolib/coli/CColiNode.hpp"
#include <monolib/coli/CColiObject.hpp>
#include <monolib/coli/CColiProc.hpp>
#include "monolib/coli/ColiShape.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <revolution/MTX.h>

// Keeps the contact nearest to the start of a query.
class CColiManCall : public CColiProc {
public:
    virtual void Update(u32) {
        nw4r::math::VEC3 delta = *(const nw4r::math::VEC3*)mStart - *(const nw4r::math::VEC3*)pos;
        f32 distSq = ((const ml::CVec3*)&delta)->lenSq();
        if (mHit != 0) {
            if (distSq >= mDistSq) {
                return;
            }
        } else {
            mHit = 1;
        }
        mDistSq = distSq;
        mPos = pos;
        mNormal = normal;
    }

    // name-guess: forget the recorded contact and measure from `start`.
    void Start(const ml::CVec3& start) {
        mHit = 0;
        mStart = start;
        mPos.set(0.0f, 0.0f, 0.0f);
        mNormal.set(0.0f, 0.0f, 1.0f);
        mDistSq = 1000000.0f;
    }

    ml::CVec3 mPos;                // +0x38
    ml::CVec3 mNormal;             // +0x44
    ml::CVec3 mStart;              // +0x50 of the query
    f32 mDistSq;                   // +0x5C
    u8 mHit;                       // +0x60 set once a contact is recorded
};

CColiManCall sColiNearestHit; // name-guess

CTaskColiManager::CTaskColiManager(CScn* scene, CView* view)
    : mpScene(scene), mpView(view), mHead(nullptr), mFlags(0), mHeap(mtl::MemManager::getHandleMEM1()) {
    mHitPos.set(0.0f, 0.0f, 0.0f);
    mHitNormal.set(0.0f, 0.0f, 0.0f);
    sColiManager = this;
}

CTaskColiManager::~CTaskColiManager() {
    sColiManager = nullptr;
}

void CTaskColiManager::addNode(CColiNode* node) {
    node->setEnabled(1);
    CColiNode* cur = mHead;
    if (cur != nullptr) {
        CColiNode* tail = cur;
        while (cur != nullptr) {
            if (node == cur) return; // already linked
            tail = cur;
            cur = cur->mpNext;
        }
        tail->mpNext = node;
        node->mpPrev = tail;
        node->mpNext = nullptr;
        node->mSweepMax = 0.0f;
    } else {
        mHead = node;
        node->mpNext = nullptr;
        node->mpPrev = nullptr;
        node->mSweepMax = 0.0f;
    }
}

void CTaskColiManager::removeNode(CColiNode* findNode) {
    findNode->setEnabled(0);
    CColiNode* prev;
    CColiNode* next;
    CColiNode* cur;
    CColiNode* head = mHead;
    if (head == nullptr) return;
    cur = head;
    while (cur != nullptr) {
        if (findNode == cur) {
            prev = cur->mpPrev;
            next = cur->mpNext;
            if (prev != nullptr) {
                prev->mpNext = next;
                if (next != nullptr) next->mpPrev = prev;
                if (mHead == findNode) mHead = prev;
                return;
            }
            if (next != nullptr) {
                next->mpPrev = nullptr;
                if (mHead == findNode) mHead = next;
                return;
            }
            if (head == findNode) mHead = nullptr;
            return;
        }
        cur = cur->mpNext;
    }
}

void CTaskColiManager::Init() {
}

void CTaskColiManager::Term() {
}

void CTaskColiManager::Move() {
    CColiNode* node = mHead;
    mFlags &= ~FLAG_SHADOW_NODES;
    if (node != nullptr) {
        while (node != nullptr) {
            node->update();
            if (node->mFlags & COLI_NODE_SHADOW) {
                mFlags |= FLAG_SHADOW_NODES;
            }
            node = node->mpNext;
        }
        node = mHead;
        while (node != nullptr) {
            node->sort();
            node = node->mpNext;
        }
        CColiNode* front = mHead;
        CColiNode* p = mHead->mpPrev;
        while (p != nullptr) {
            front = p;
            p = p->mpPrev;
        }
        mHead = front;
    }
}

void CTaskColiManager::Draw() {
}

// Keeps the hit nearest to the start of the query, for getHitPos and getHitNormal.
inline bool CTaskColiManager::takeNearestHit(bool found) { // name-guess
    if (!found) return false;
    if (sColiNearestHit.mHit != 0) {
        mHitPos = sColiNearestHit.mPos;
        mHitNormal = sColiNearestHit.mNormal;
        return true;
    }
    return false;
}

// Without a proc of the caller the query looks for the nearest hit.
inline CColiProc* CTaskColiManager::startNearestHit(const ml::CVec3& start) { // name-guess
    sColiNearestHit.Start(start);
    mHitPos.set(0.0f, 0.0f, 0.0f);
    mHitNormal.set(0.0f, 0.0f, 0.0f);
    return &sColiNearestHit;
}

bool CTaskColiManager::hitSphere(CColiNode* owner, const ml::CVec3* centre, u32 mask, int useBody, CColiProc* proc, f32 radius) {
    u32 oflags = owner->mFlags;
    if (!(oflags & COLI_NODE_PLACED) || !(oflags & COLI_NODE_ACTIVE)) return false;

    CColiProc* target = proc;
    bool useDefault = false;
    if (proc == nullptr) {
        target = startNearestHit(*centre);
        useDefault = true;
    }

    CColiObject sphere(*centre, radius, target);
    CColiAabb query;
    bool found = false;
    query.SetRadius(*centre, radius);

    // The nodes after the owner in the sorted list, with a higher low x; the box test sorts out the rest.
    CColiNode* n = owner->mpNext;
    while (n != nullptr) {
        if (!(mask & n->mFilter)) {
            if (query.mMax.x >= n->mBox.mMin.x) {
                if ((int)owner->mLevel <= (int)n->mLevel &&
                    query.Overlaps(n) &&
                    n->hitObject(&sphere, useBody)) {
                    found = true;
                }
            }
        }
        n = n->mpNext;
    }

    // The ones before it, until no box further on reaches this far.
    for (n = owner->mpPrev; n != nullptr; n = n->mpPrev) {
        if (!(mask & n->mFilter)) {
            if (query.mMin.x <= n->mBox.mMax.x) {
                if ((int)owner->mLevel <= (int)n->mLevel &&
                    query.Overlaps(n) &&
                    n->hitObject(&sphere, useBody)) {
                    found = true;
                }
            } else if (query.mMin.x > n->mSweepMax) {
                break;
            }
        }
    }

    if (useDefault) {
        return takeNearestHit(found);
    }
    return found;
}

bool CTaskColiManager::querySegment(const ml::CVec3* start, const ml::CVec3* end, u32 mask, CColiProc* proc) {
    int same = start->x == end->x && start->y == end->y && start->z == end->z;
    if (same) return false;

    CColiProc* target = proc;
    bool useDefault = false;
    if (proc == nullptr) {
        target = startNearestHit(*start);
        useDefault = true;
    }

    CColiObject segment(*start, *end, target);
    CColiAabb query;
    bool found = false;
    query.SetMinMax(*start, *end);

    CColiNode* n = mHead;
    while (n != nullptr) {
        if (!(mask & n->mFilter)) {
            if (query.Overlaps(n) && n->hitSegment(&segment, 1)) {
                found = true;
            }
        }
        n = n->mpNext;
    }

    if (useDefault) {
        return takeNearestHit(found);
    }
    return found;
}

bool CTaskColiManager::hitSegment(CColiNode* owner, const ml::CVec3* start, const ml::CVec3* end, u32 mask, int useBody, CColiProc* proc) {
    u32 oflags = owner->mFlags;
    if (!(oflags & COLI_NODE_PLACED) || !(oflags & COLI_NODE_ACTIVE)) return false;

    CColiProc* target = proc;
    bool useDefault = false;
    if (proc == nullptr) {
        target = startNearestHit(*start);
        useDefault = true;
    }

    CColiObject segment(*start, *end, target);
    CColiAabb query;
    bool found = false;
    query.SetMinMax(*start, *end);

    // The nodes after the owner in the sorted list, with a higher low x; the box test sorts out the rest.
    CColiNode* n = owner->mpNext;
    while (n != nullptr) {
        if (!(mask & n->mFilter)) {
            if (query.mMax.x >= n->mBox.mMin.x) {
                if ((int)owner->mLevel <= (int)n->mLevel &&
                    query.Overlaps(n) &&
                    n->hitSegment(&segment, useBody)) {
                    found = true;
                }
            }
        }
        n = n->mpNext;
    }

    // The ones before it, until no box further on reaches this far.
    for (n = owner->mpPrev; n != nullptr; n = n->mpPrev) {
        if (!(mask & n->mFilter)) {
            if (query.mMin.x <= n->mBox.mMax.x) {
                if ((int)owner->mLevel <= (int)n->mLevel &&
                    query.Overlaps(n) &&
                    n->hitSegment(&segment, useBody)) {
                    found = true;
                }
            } else if (query.mMin.x > n->mSweepMax) {
                break;
            }
        }
    }

    if (useDefault) {
        return takeNearestHit(found);
    }
    return found;
}

bool CTaskColiManager::isPointInside(CColiNode* owner, const ml::CVec3* point, u32 mask, u32 useBody) {
    if (!(owner->mFlags & COLI_NODE_PLACED) || !(owner->mFlags & COLI_NODE_ACTIVE)) return false;

    CColiObject object(*point);
    CColiAabb query;

    query.SetPoint(*point);

    for (CColiNode* n = owner->mpNext; n != nullptr; n = n->mpNext) {
        if (mask & n->mFilter) continue;
        if (query.mMax.x >= n->mBox.mMin.x) {
            if ((int)owner->mLevel > (int)n->mLevel) continue;
            if (!query.Overlaps(n)) continue;
            if (!n->testPoint(&object, useBody)) continue;
            return true;
        }
    }

    for (CColiNode* n = owner->mpPrev; n != nullptr; n = n->mpPrev) {
        if (mask & n->mFilter) continue;
        if (query.mMin.x <= n->mBox.mMax.x) {
            if ((int)owner->mLevel > (int)n->mLevel) continue;
            if (!query.Overlaps(n)) continue;
            if (!n->testPoint(&object, useBody)) continue;
            return true;
        }
        if (query.mMin.x > n->mSweepMax) break;
    }
    return false;
}

bool CTaskColiManager::findShadowGround(ml::CVec3* pos, ml::CVec3* normal, const ml::CVec3* start, const ml::CVec3* end) {
    if (mFlags & FLAG_SHADOW_NODES) {
        bool same = *start == *end;
        if (same) return false;

        CColiAabb query;
        sColiNearestHit.Start(*start);
        CColiObject segment(*start, *end, &sColiNearestHit);
        query.SetMinMax(*start, *end);

        for (CColiNode* n = mHead; n != nullptr; n = n->mpNext) {
            if (n->mFlags & COLI_NODE_SHADOW) {
                if (query.Overlaps(n)) {
                    n->hitSegment(&segment, 1);
                }
            }
        }
        if (sColiNearestHit.mHit != 0) {
            *pos = sColiNearestHit.mPos;
            *normal = sColiNearestHit.mNormal;
            return true;
        }
    }
    return false;
}

CTaskColiManager* CTaskColiManager::create(CProcess* parent, CScn* scene, CView* view) {
    CTaskColiManager* obj = new (CWorkThreadSystem::getWorkMem()) CTaskColiManager(scene, view);
    obj->Regist(parent, false);
    return obj;
}

CTaskColiManager* sColiManager;
