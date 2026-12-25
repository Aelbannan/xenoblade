#include <types.h>
#include "monolib/coli/CTaskColiManager.hpp"
#include "monolib/coli/CColiNode.hpp"
#include <monolib/coli/code_804A6C60.hpp>
#include <monolib/coli/CColiProc.hpp>
#include "monolib/coli/code_804B2FF0.hpp"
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

CColiManCall sColiWalkState;

CTaskColiManager::CTaskColiManager(CScn* scene, CView* view)
    : mpScene(scene), mpView(view), mHead(0), mFlags(0), mHeap(mtl::MemManager::getHandleMEM1()) {
    mHitPos.set(0.0f, 0.0f, 0.0f);
    mHitNormal.set(0.0f, 0.0f, 0.0f);
    sColiManager = this;
}

CTaskColiManager::~CTaskColiManager() {
    sColiManager = 0;
}

void CTaskColiManager::addNode(CColiNode* node) {
    node->setEnabled(1);
    CColiNode* cur = mHead;
    if (cur != 0) {
        CColiNode* tail = cur;
        while (cur != 0) {
            if (node == cur) return; // already linked
            tail = cur;
            cur = cur->mpNext;
        }
        tail->mpNext = node;
        node->mpPrev = tail;
        node->mpNext = 0;
        node->mSweepMax = 0.0f;
    } else {
        mHead = node;
        node->mpNext = 0;
        node->mpPrev = 0;
        node->mSweepMax = 0.0f;
    }
}

void CTaskColiManager::removeNode(CColiNode* findNode) {
    findNode->setEnabled(0);
    CColiNode* prev;
    CColiNode* next;
    CColiNode* cur;
    CColiNode* head = mHead;
    if (head == 0) return;
    cur = head;
    while (cur != 0) {
        if (findNode == cur) {
            prev = cur->mpPrev;
            next = cur->mpNext;
            if (prev != 0) {
                prev->mpNext = next;
                if (next != 0) next->mpPrev = prev;
                if (mHead == findNode) mHead = prev;
                return;
            }
            if (next != 0) {
                next->mpPrev = 0;
                if (mHead == findNode) mHead = next;
                return;
            }
            if (head == findNode) mHead = 0;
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
    mFlags &= ~2;
    if (node != 0) {
        while (node != 0) {
            node->update();
            if (node->mFlags & COLI_NODE_SHADOW) {
                mFlags |= 2;
            }
            node = node->mpNext;
        }
        node = mHead;
        while (node != 0) {
            node->sort();
            node = node->mpNext;
        }
        CColiNode* front = mHead;
        CColiNode* p = mHead->mpPrev;
        while (p != 0) {
            front = p;
            p = p->mpPrev;
        }
        mHead = front;
    }
}

void CTaskColiManager::Draw() {
}

int CTaskColiManager::hitSphere(CColiNode* owner, const ml::CVec3* centre, u32 mask, int useBody, CColiProc* proc, f32 radius) {
    u32 oflags = owner->mFlags;
    if (!(oflags & COLI_NODE_PLACED) || !(oflags & COLI_NODE_ACTIVE)) return 0;

    CColiProc* target = proc;
    int useDefault = 0;
    if (proc == 0) {
        sColiWalkState.Start(*centre);
        target = &sColiWalkState;
        useDefault = 1;
        mHitPos.set(0.0f, 0.0f, 0.0f);
        mHitNormal.set(0.0f, 0.0f, 0.0f);
    }

    CColiObject sphere(*centre, radius, target);
    CColiAabb query;
    int found = 0;
    query.SetRadius(*centre, radius);

    // The nodes with centre higher low x; the box test sorts out the rest.
    CColiNode* n = owner->mpNext;
    while (n != 0) {
        if (!(mask & n->mFilter)) {
            if (query.mMax.x >= n->mBox.mMin.x) {
                if ((int)owner->mLevel <= (int)n->mLevel &&
                    query.Overlaps(n) != 0 &&
                    n->hitObject(&sphere, useBody) != 0) {
                    found = 1;
                }
            }
        }
        n = n->mpNext;
    }

    // The ones before it, until no box further on reaches this far.
    for (n = owner->mpPrev; n != 0; n = n->mpPrev) {
        if (!(mask & n->mFilter)) {
            if (query.mMin.x <= n->mBox.mMax.x) {
                if ((int)owner->mLevel <= (int)n->mLevel &&
                    query.Overlaps(n) != 0 &&
                    n->hitObject(&sphere, useBody) != 0) {
                    found = 1;
                }
            } else if (query.mMin.x > n->mSweepMax) {
                break;
            }
        }
    }

    if (useDefault != 0) {
        if (found == 0) return 0;
        if (sColiWalkState.mHit != 0) {
            mHitPos = sColiWalkState.mPos;
            mHitNormal = sColiWalkState.mNormal;
            return 1;
        }
        return 0;
    }
    return found;
}

int CTaskColiManager::querySegment(const ml::CVec3* start, const ml::CVec3* end, u32 mask, CColiProc* proc) {
    int same = start->x == end->x && start->y == end->y && start->z == end->z;
    if (same) return 0;

    CColiProc* target = proc;
    int useDefault = 0;
    if (proc == 0) {
        sColiWalkState.Start(*start);
        target = &sColiWalkState;
        useDefault = 1;
        mHitPos.set(0.0f, 0.0f, 0.0f);
        mHitNormal.set(0.0f, 0.0f, 0.0f);
    }

    CColiObject segment(*start, *end, target);
    CColiAabb query;
    int found = 0;
    query.SetMinMax(*start, *end);

    CColiNode* n = mHead;
    while (n != 0) {
        if (!(mask & n->mFilter)) {
            if (query.Overlaps(n) != 0 && n->hitSegment(&segment, 1) != 0) {
                found = 1;
            }
        }
        n = n->mpNext;
    }

    if (useDefault != 0) {
        if (found == 0) return 0;
        if (sColiWalkState.mHit != 0) {
            mHitPos = sColiWalkState.mPos;
            mHitNormal = sColiWalkState.mNormal;
            return 1;
        }
        return 0;
    }
    return found;
}

int CTaskColiManager::hitSegment(CColiNode* owner, const ml::CVec3* start, const ml::CVec3* end, u32 mask, int useBody, CColiProc* proc) {
    u32 oflags = owner->mFlags;
    if (!(oflags & COLI_NODE_PLACED) || !(oflags & COLI_NODE_ACTIVE)) return 0;

    CColiProc* target = proc;
    int useDefault = 0;
    if (proc == 0) {
        sColiWalkState.Start(*start);
        target = &sColiWalkState;
        useDefault = 1;
        mHitPos.set(0.0f, 0.0f, 0.0f);
        mHitNormal.set(0.0f, 0.0f, 0.0f);
    }

    CColiObject segment(*start, *end, target);
    CColiAabb query;
    int found = 0;
    query.SetMinMax(*start, *end);

    // The nodes with start higher low x; the box test sorts out the rest.
    CColiNode* n = owner->mpNext;
    while (n != 0) {
        if (!(mask & n->mFilter)) {
            if (query.mMax.x >= n->mBox.mMin.x) {
                if ((int)owner->mLevel <= (int)n->mLevel &&
                    query.Overlaps(n) != 0 &&
                    n->hitSegment(&segment, useBody) != 0) {
                    found = 1;
                }
            }
        }
        n = n->mpNext;
    }

    // The ones before it, until no box further on reaches this far.
    for (n = owner->mpPrev; n != 0; n = n->mpPrev) {
        if (!(mask & n->mFilter)) {
            if (query.mMin.x <= n->mBox.mMax.x) {
                if ((int)owner->mLevel <= (int)n->mLevel &&
                    query.Overlaps(n) != 0 &&
                    n->hitSegment(&segment, useBody) != 0) {
                    found = 1;
                }
            } else if (query.mMin.x > n->mSweepMax) {
                break;
            }
        }
    }

    if (useDefault != 0) {
        if (found == 0) return 0;
        if (sColiWalkState.mHit != 0) {
            mHitPos = sColiWalkState.mPos;
            mHitNormal = sColiWalkState.mNormal;
            return 1;
        }
        return 0;
    }
    return found;
}

int CTaskColiManager::isPointInside(CColiNode* owner, const ml::CVec3* point, u32 mask, u32 useBody) {
    if (!(owner->mFlags & COLI_NODE_PLACED) || !(owner->mFlags & COLI_NODE_ACTIVE)) return 0;

    CColiObject object(*point);
    CColiAabb query;

    query.SetPoint(*point);

    for (CColiNode* n = owner->mpNext; n != 0; n = n->mpNext) {
        if (mask & n->mFilter) continue;
        if (query.mMax.x >= n->mBox.mMin.x) {
            if ((int)owner->mLevel > (int)n->mLevel) continue;
            if (query.Overlaps(n) == 0) continue;
            if (n->testPoint(&object, useBody) == 0) continue;
            return 1;
        }
    }

    for (CColiNode* n = owner->mpPrev; n != 0; n = n->mpPrev) {
        if (mask & n->mFilter) continue;
        if (query.mMin.x <= n->mBox.mMax.x) {
            if ((int)owner->mLevel > (int)n->mLevel) continue;
            if (query.Overlaps(n) == 0) continue;
            if (n->testPoint(&object, useBody) == 0) continue;
            return 1;
        }
        if (query.mMin.x > n->mSweepMax) break;
    }
    return 0;
}

int CTaskColiManager::findShadowGround(ml::CVec3* pos, ml::CVec3* normal, const ml::CVec3* start, const ml::CVec3* end) {
    if (mFlags & 2) {
        bool same = *start == *end;
        if (same) return 0;

        CColiAabb query;
        sColiWalkState.Start(*start);
        CColiObject segment(*start, *end, &sColiWalkState);
        query.SetMinMax(*start, *end);

        for (CColiNode* n = mHead; n != 0; n = n->mpNext) {
            if (n->mFlags & COLI_NODE_SHADOW) {
                if (query.Overlaps(n) != 0) {
                    n->hitSegment(&segment, 1);
                }
            }
        }
        if (sColiWalkState.mHit != 0) {
            *pos = sColiWalkState.mPos;
            *normal = sColiWalkState.mNormal;
            return 1;
        }
    }
    return 0;
}

CTaskColiManager* CTaskColiManager::create(CProcess* parent, CScn* scene, CView* view) {
    CTaskColiManager* obj = new (CWorkThreadSystem::getWorkMem()) CTaskColiManager(scene, view);
    obj->Regist(parent, false);
    return obj;
}

CTaskColiManager* sColiManager;
