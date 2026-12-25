// Translation unit: monolib/src/coli/CColiProc
// Contains CColiProc constructor and field-management helpers.

#include <types.h>
#include <nw4r/math/math_types.h>
#include <revolution/mtx.h>
#include <revolution/mtx/mtxvec.h>
#include <cstring>
#include "monolib/coli/CColiProc.hpp"
#include "monolib/coli/code_804B2FF0.hpp"
#include "monolib/coli/code_804A6C60.hpp"
#include "monolib/util/MemManager.hpp"

// Moves the query object out of the shapes: adds up the pushes and takes the object
// along, so that the next shape is tested from the new position.
class CColiResCall : public CColiProc {
public:
    virtual void Update(u32) {
        // On a moving shape: the way the contact point has gone with its bone.
        if (src != NULL) {
            if (off.y > 0.0f) {
                nw4r::math::VEC3 tmp;
                nw4r::math::VEC3TransformCoord(&tmp, &src->old.m1, pos);
                nw4r::math::VEC3TransformCoord(&tmp, &src->cur.m0, &tmp);
                tmp -= *static_cast<const nw4r::math::VEC3*>(pos);
                nw4r::math::VEC3Add(&acc, &acc, &tmp);
                target->translate(&tmp);
            }
        }

        nw4r::math::VEC3Add(&acc, &acc, off);
        target->translate(off);
    }

    nw4r::math::VEC3 acc;          // +0x38 the way so far
    CColiMtxOut* src;              // +0x44 bone of the shape being tested, if it moves
    ml::coli::CColiObject* target; // +0x48
    u32 field_0x4c;
};

CColiResCall g_coliResCall;

// The node the handlers of code_804B2FF0 work on.
const char* g_coliSpecTable;
CColiBounds* g_coliBounds;
ml::CVec3* g_coliBodyPos;
ml::CVec3* g_coliBodySize;
s16 g_coliBodyNode;

void CColiWork::setup(CColiProcTarget* spec, CScnItemModelNw4r* model) {
    mSpec = spec;
    mModel = model;
    mFlags = 0;
}

void CColiWork::setup(CColiProcTarget* spec, CScnItemModelNw4r* model, u8* records) {
    mSpec = spec;
    mModel = model;
    mRecords = records;
    mFlags = 0;
}

enum { COLI_MTX_SIZE = sizeof(CColiMtxOut) };

static inline s32 recordSize(u32 type) { return ColiSpecRecordSize[type]; }
static inline s32 shapeColumn(u32 type) { return ColiSpecShapeColumn[type]; }

static inline CColiEntry* nextEntry(CColiEntry* e) {
    return (CColiEntry*)(16 + ColiSpecPayloadSize[e->type] + (u32)e);
}

int CColiWork::createShapes(u16* outBodyNode, u8** outRecords, ml::CVec3* bodySize) {
    CColiProcTarget* table = mSpec;
    g_coliSpecTable = (const char*)table;
    g_coliBodySize = bodySize;

    s32 total = 0;
    CColiEntry* e = (CColiEntry*)((u8*)table + table->entriesOff);
    u32 entryCount = table->entryCount;
    for (u32 i = 0; i < entryCount; i++) {
        u16 type = e->type;
        u16 flags = e->flags;
        e = nextEntry(e);
        if ((flags & COLI_ENTRY_MOVING) && type != COLI_ENTRY_TYPE_BODY) {
            total += 2 * ColiSpecRecordSize[type] + COLI_MTX_SIZE;
        } else {
            total += ColiSpecRecordSize[type];
        }
    }

    CColiHead* dst;
    CColiEntry* q;
    u32 offset;
    u8* buf = nullptr;
    if (total != 0) {
        buf = (u8*)mtl::MemManager::allocate_head(sColiManager->mHeap, (u32)total, 0x20);
    }

    q = (CColiEntry*)((u8*)mSpec + table->entriesOff);
    offset = 0;
    u32 solidCount = 0;
    g_coliBodyNode = -1;
    for (u32 i = 0; i < table->entryCount; i++) {
        if (q->flags & COLI_ENTRY_SOLID) {
            solidCount++;
        }
        if (q->flags & COLI_ENTRY_AREA) {
            mFlags |= COLI_WORK_HAS_AREAS;
        }
        if ((q->flags & COLI_ENTRY_MOVING) && q->type != COLI_ENTRY_TYPE_BODY) {
            dst = (CColiHead*)(buf + offset);
            ColiSpecBindHandlers[q->type](dst, (const char*)mSpec + q->dataOff, mModel, q->payload);
            memcpy(buf + (ColiSpecRecordSize[q->type] + offset), dst, ColiSpecRecordSize[q->type]);
            offset += 2 * ColiSpecRecordSize[q->type] + COLI_MTX_SIZE;
        } else {
            u8* dst = buf + offset;
            ColiSpecBindHandlers[q->type]((CColiHead*)dst, (const char*)mSpec + q->dataOff, mModel, q->payload);
            offset += ColiSpecRecordSize[q->type];
        }
        q = nextEntry(q);
    }

    *outRecords = buf;
    if (g_coliBodyNode != -1) {
        *outBodyNode = g_coliBodyNode;
        return solidCount != 0 ? 1 : 2;
    }
    return 0;
}

// A moving shape has three parts: the record, the record of the step before (its
// bounds are included), and the bone's matrices.
void CColiWork::updateShapes(CColiAabb* bounds, ml::CVec3* bodyPos, ml::CVec3* bodySize, u16 bodyNode) {
    CColiProcTarget* table = mSpec;
    CColiEntry* e = (CColiEntry*)((u8*)table + table->entriesOff);
    g_coliBounds = (CColiBounds*)bounds;
    g_coliBodyPos = bodyPos;
    g_coliBodySize = bodySize;
    g_coliBodyNode = bodyNode;
    g_coliSpecTable = (const char*)table;
    u32 offset = 0;
    for (u32 i = 0; i < table->entryCount; i++) {
        if (e->type != COLI_ENTRY_TYPE_BODY && (e->flags & COLI_ENTRY_MOVING)) {
            CColiHead* p = (CColiHead*)(mRecords + offset);
            if (p->flags & COLI_HEAD_UPDATED) {
                memcpy((u8*)(ColiSpecRecordSize[e->type] +
                             (u32)(mRecords + offset)),
                       p, (size_t)ColiSpecRecordSize[e->type]);
                ColiSpecExpandHandlers[e->type]((CColiHead*)(mRecords + offset + ColiSpecRecordSize[e->type]));
                ColiSpecUpdateHandlers[e->type]((CColiHead*)(mRecords + offset), mModel, e->payload);
                p->stepBoneMtx((CColiMtxOut*)(mRecords + offset + 2 * ColiSpecRecordSize[e->type]), mModel);
            } else {
                ColiSpecUpdateHandlers[e->type]((CColiHead*)(mRecords + offset), mModel, e->payload);
                memcpy(mRecords + (ColiSpecRecordSize[e->type] + offset), mRecords + offset, ColiSpecRecordSize[e->type]);
                p->initBoneMtx((CColiMtxOut*)(mRecords + offset + 2 * ColiSpecRecordSize[e->type]), mModel);
            }
            offset += 2 * ColiSpecRecordSize[e->type] + COLI_MTX_SIZE;
            e = nextEntry(e);
        } else {
            ColiSpecUpdateHandlers[e->type]((CColiHead*)(mRecords + offset), mModel, e->payload);
            offset += ColiSpecRecordSize[e->type];
            e = nextEntry(e);
        }
    }
}

u32 CColiWork::pushOut(nw4r::math::VEC3* pos, CColiObject* obj, s32 skipNoMove) {
    CColiResCall* call = &g_coliResCall;
    f32 zero = 0.0f;

    call->src = 0;
    call->acc.x = zero;
    call->acc.y = zero;
    call->acc.z = zero;
    call->target = obj;

    obj->setProc(call);

    if (skipNoMove != 0) {
        mFlags |= COLI_WORK_SKIP_NO_MOVE;
    }

    if (hitShapes(obj) != 0) {
        nw4r::math::VEC3Add(pos, pos, &g_coliResCall.acc);
        return 1;
    }
    return 0;
}

// A moving shape is tested at its previous state first, so that whoever stands on it
// is carried; then at its present one.
int CColiWork::hitShapes(CColiObject* obj) {
    CColiProcTarget* table;
    u32 result = 0;
    u32 offset;
    u32 i;
    CColiEntry* e;
    obj->mFaceHitCount = 0;
    obj->mEdgeHitCount = 0;
    table = mSpec;
    e = (CColiEntry*)((u8*)table + table->entriesOff);
    obj->setMeshTables(table);
    offset = 0;
    for (i = 0; i < table->entryCount; i++) {
        u32 extra = 0;
        if (e->type != COLI_ENTRY_TYPE_BODY) {
            if (e->flags & (COLI_ENTRY_NO_MOVE | COLI_ENTRY_NO_QUERY | COLI_ENTRY_AREA)) {
                bool sel = false;
                if (e->flags & COLI_ENTRY_AREA) {
                    sel = true;
                } else if ((mFlags & COLI_WORK_SKIP_NO_MOVE) && (e->flags & COLI_ENTRY_NO_MOVE)) {
                    sel = true;
                } else if ((mFlags & COLI_WORK_SKIP_NO_QUERY) && (e->flags & COLI_ENTRY_NO_QUERY)) {
                    sel = true;
                }
                if (sel) {
                    if (e->flags & COLI_ENTRY_MOVING) {
                        extra = (u32)recordSize(e->type) + COLI_MTX_SIZE;
                    }
                    offset += (u32)recordSize(e->type) + extra;
                    e = nextEntry(e);
                    continue;
                }
            }
            obj->beginShape((u32)shapeColumn(e->type), e);
            if (e->flags & COLI_ENTRY_MOVING) {
                if (mFlags & COLI_WORK_CARRY) {
                    g_coliResCall.src = (CColiMtxOut*)(mRecords + offset + 2 * (u32)recordSize(e->type));
                    if (obj->testShape(mRecords + offset + (u32)recordSize(e->type)) != 0) {
                        result |= 1;
                        offset += 2 * ColiSpecRecordSize[e->type] + COLI_MTX_SIZE;
                        e = nextEntry(e);
                        continue;
                    }
                }
                extra = (u32)recordSize(e->type) + COLI_MTX_SIZE;
            }
            g_coliResCall.src = NULL;
            result |= (u32)obj->testShape(mRecords + offset);
        }
        offset += (u32)recordSize(e->type) + extra;
        e = nextEntry(e);
    }
    return result != 0;
}

int CColiWork::testShapes(CColiObject* obj) {
    obj->mFaceHitCount = 0;
    obj->mEdgeHitCount = 0;
    CColiProcTarget* table = mSpec;
    CColiEntry* e = (CColiEntry*)((u8*)table + table->entriesOff);
    obj->setMeshTables(table);
    u32 offset = 0;
    for (u32 i = 0; i < table->entryCount; i++) {
        u32 extra = 0;
        if (e->type != COLI_ENTRY_TYPE_BODY) {
            if (e->flags & (COLI_ENTRY_NO_MOVE | COLI_ENTRY_NO_QUERY)) {
                bool sel = false;
                if ((mFlags & COLI_WORK_SKIP_NO_MOVE) && (e->flags & COLI_ENTRY_NO_MOVE)) {
                    sel = true;
                } else if ((mFlags & COLI_WORK_SKIP_NO_QUERY) && (e->flags & COLI_ENTRY_NO_QUERY)) {
                    sel = true;
                }
                if (sel) {
                    if (e->flags & COLI_ENTRY_MOVING) {
                        extra = (u32)recordSize(e->type) + COLI_MTX_SIZE;
                    }
                    offset += (u32)recordSize(e->type) + extra;
                    e = nextEntry(e);
                    continue;
                }
            }
            obj->setShapeColumn((u32)shapeColumn(e->type));
            if (e->flags & COLI_ENTRY_MOVING) {
                extra = (u32)recordSize(e->type) + COLI_MTX_SIZE;
            }
            if (obj->testShape(mRecords + offset) != 0) {
                return 1;
            }
        }
        offset += (u32)recordSize(e->type) + extra;
        e = nextEntry(e);
    }
    return 0;
}

int CColiWork::testAreas(CColiObject* obj) {
    obj->mFaceHitCount = 0;
    obj->mEdgeHitCount = 0;
    CColiProcTarget* table = mSpec;
    CColiEntry* e = (CColiEntry*)((u8*)table + table->entriesOff);
    obj->setMeshTables(table);
    u32 offset = 0;
    for (u32 i = 0; i < table->entryCount; i++) {
        u32 extra = 0;
        if (e->type != COLI_ENTRY_TYPE_BODY) {
            if (!(e->flags & COLI_ENTRY_AREA)) {
                if (e->flags & COLI_ENTRY_MOVING) {
                    extra = (u32)recordSize(e->type) + COLI_MTX_SIZE;
                }
                offset += (u32)recordSize(e->type) + extra;
                e = nextEntry(e);
                continue;
            }
            obj->setShapeColumn((u32)shapeColumn(e->type));
            if (e->flags & COLI_ENTRY_MOVING) {
                extra = (u32)recordSize(e->type) + COLI_MTX_SIZE;
            }
            if (obj->testShape(mRecords + offset) != 0) {
                return 1;
            }
        }
        offset += (u32)recordSize(e->type) + extra;
        e = nextEntry(e);
    }
    return 0;
}

bool CColiWork::receivesShadow() {
    if (mSpec != nullptr && (mSpec->flags & 1)) {
        return true;
    }
    return false;
}

bool CColiWork::hasAreas() {
    return ((mFlags >> 18) & 1) != 0;
}
