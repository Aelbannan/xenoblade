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

// CColiProcTarget/CColiProc definitions live in CColiProc.hpp (single source).

// Contact proc of the entry walkers: accumulates the displacement and moves the
// target object's points along. Update is defined in the class body: retail
// emits it after this unit's static initialiser, where MWCC puts inline
// virtuals, and not among the unit's ordinary functions.
class CColiResCall : public CColiProc {
public:
    // Carry the contact position through the tracked bone's motion (previous
    // inverse, then current world matrix), add the delta and then the offset.
    virtual void Update(u32) {
        // Null-check the matrix source first; the vertical-offset gate only
        // evaluates when a source exists (short-circuit, matching retail's
        // early beq to the shared tail).
        if (this->src != NULL) {
            if (this->off.y > 0.0f) {
                nw4r::math::VEC3 tmp;
                nw4r::math::VEC3TransformCoord(&tmp, &this->src->old.m1, this->pos);
                nw4r::math::VEC3TransformCoord(&tmp, &this->src->cur.m0, &tmp);
                tmp -= *static_cast<const nw4r::math::VEC3*>(this->pos);
                nw4r::math::VEC3Add(&this->acc, &this->acc, &tmp);
                this->target->TranslatePoints(&tmp);
            }
        }

        // Tail: acc += off, then notify the target object.
        nw4r::math::VEC3Add(&this->acc, &this->acc, this->off);
        this->target->TranslatePoints(this->off);
    }

    nw4r::math::VEC3 acc;          // +0x38 accumulated displacement
    CColiMtxOut* src;              // +0x44 matrix source (cleared by the walkers)
    ml::coli::CColiObject* target; // +0x48 object the points are resolved against
    u32 field_0x4c;                // +0x4C
};

// The single instance (retail .bss 0x8065D0E8, size 0x50); the static
// initialiser runs the CColiProc base ctor, then installs the vtable.
CColiResCall g_coliResCall;

// The walk the shape handlers of code_804B2FF0 work on, set by the entry walkers below.
const char* g_coliSpecTable;
CColiBounds* g_coliBounds;
ml::CVec3* g_coliXformPos;
ml::CVec3* g_coliHalfExtent;
s16 g_coliNodeIndex;

// Object-view types the shared bounds/transform globals point at; defined with
// their real layouts in the code_804B2FF0 unit (see
// monolib/coli/code_804B2FF0.hpp), used here only as opaque pointers.

void CColiWork::InitTriple(CColiProcTarget* target, CScnItemModelNw4r* model) {
    this->field_0x0 = target;
    this->field_0x4 = model;
    this->field_0xC = 0;
}

void CColiWork::InitQuad(CColiProcTarget* target, CScnItemModelNw4r* model, u8* records) {
    this->field_0x0 = target;
    this->field_0x4 = model;
    this->field_0x8 = records;
    this->field_0xC = 0;
}

// Returns true if field_0x0 is non-null and bit 0 of its u16 at offset 6 is set.
// Both failure paths share a single return-0 tail to match retail branch layout.
bool CColiWork::IsTargetFlagged() {
    if (this->field_0x0 != nullptr && (this->field_0x0->flags & 1)) {
        return true;
    }
    return false;
}

// Returns bit 18 of field_0xC (extrwi extraction).
bool CColiWork::TestBit18State() {
    return ((this->field_0xC >> 18) & 1) != 0;
}

// --- ColiProc_ClassifyEntries dependencies ---

// Per-type metadata and handler vectors (retail .data tables).
// ColiSpecEntryStep      : s16 per-entry step size (+16 byte header), index by type
// ColiSpecEntrySize      : s16 per-entry data size, index by type
// ColiSpecDataHandlers      : handler function-pointer vector, index by type

// Payload size and dispatch class per type.
static inline s32 colisize(u32 type) { return ColiSpecEntrySize[type]; }
static inline s32 coliclass(u32 type) { return ColiSpecDispatchClass[type]; }

// Copy the record at `rec` into the second slot of its dual-buffer entry.
static inline void DupRecord(CColiHead* rec, u32 type) {
    s32 size = ColiSpecEntrySize[type];
    memcpy((u8*)(size + (u32)rec), rec, size);
}

// The entry after `e`: entries are a 0x10-byte header plus a payload of
// ColiSpecEntryStep[type] bytes.
static inline CColiEntry* NextEntry(CColiEntry* e) {
    return (CColiEntry*)(16 + ColiSpecEntryStep[e->type] + (u32)e);
}

// Compute the packed buffer size for every entry, allocate it, then fill it
// by dispatching each entry's data through ColiSpecDataHandlers[type]. Returns an
// index/count code: 0 when no selection was made yet, else 2 (0 selected) or 1.
int CColiWork::ClassifyEntries(u16* outIndex, u8** outBuf, ml::CVec3* halfExtent) {
    CColiProcTarget* table = this->field_0x0;
    g_coliSpecTable = (const char*)table;
    g_coliHalfExtent = halfExtent;

    // Pass 1: accumulate the total byte size of all entries.
    s32 total = 0;
    CColiEntry* e = (CColiEntry*)((u8*)table + table->entriesOff);
    u32 entryCount = table->entryCount;
    for (u32 i = 0; i < entryCount; i++) {
        u16 type = e->type;
        u16 flags = e->flags;
        // Advance to the next entry first (chained by C0[type]+16).
        e = NextEntry(e);
        if ((flags & 2) && type != 8) {
            total += 2 * ColiSpecEntrySize[type] + 0xc0;
        } else {
            total += ColiSpecEntrySize[type];
        }
    }

    CColiHead* dst;
    CColiEntry* q;
    u32 offset;
    u8* buf = nullptr;
    if (total != 0) {
        buf = (u8*)mtl::MemManager::allocate_head(
            sEneColiProbe->mHeap, (u32)total, 0x20);
    }

    // Pass 2: dispatch each entry's handler and pack its data into buf.
    q = (CColiEntry*)((u8*)this->field_0x0 + table->entriesOff);
    offset = 0;
    u32 cntBit0 = 0;
    g_coliNodeIndex = -1;
    for (u32 i = 0; i < table->entryCount; i++) {
        if (q->flags & 1) {
            cntBit0++;
        }
        if (q->flags & 0x10) {
            this->field_0xC |= 0x40000;
        }
        if ((q->flags & 2) && q->type != 8) {
            dst = (CColiHead*)(buf + offset);
            ColiSpecDataHandlers[q->type](
                dst, (const char*)this->field_0x0 + q->dataOff,
                this->field_0x4, q->payload);
            DupRecord(dst, q->type);
            offset += 2 * ColiSpecEntrySize[q->type] + 0xc0;
        } else {
            u8* dst = buf + offset;
            ColiSpecDataHandlers[q->type](
                (CColiHead*)dst, (const char*)this->field_0x0 + q->dataOff,
                this->field_0x4, q->payload);
            offset += ColiSpecEntrySize[q->type];
        }
        q = NextEntry(q);
    }

    *outBuf = buf;
    if (g_coliNodeIndex != -1) {
        *outIndex = g_coliNodeIndex;
        return cntBit0 != 0 ? 1 : 2;
    }
    return 0;
}

// ---------------------------------------------------------------------------

// --- ColiProc_DispatchSpec dependencies ---



// Per-type matrix handlers (retail .data ColiSpecMtxHandlers): fill one
// instance record (CColiHead + payload) from the node's bone/root matrix. The
// expander family (ColiSpecExpandHandlers) grows a duplicated payload in place.

// Rebuild the axes/matrices of every entry in the work object's table: seed
// the shared bounds / xform-position / half-extent globals and the node index
// from the caller's object, then walk the entries. The
// dual-buffer entries (flag bit 1, i.e. the types that carry a second copy of
// their payload) duplicate the record, expand the copy and rebuild the matrix
// pair when the instance head asks for it (bit 0), and only copy the bone
// matrix otherwise.
void CColiWork::RefreshAxes(CColiAabb* bounds, ml::CVec3* q, ml::CVec3* h, u16 index) {
    CColiProcTarget* table = this->field_0x0;
    CColiEntry* e = (CColiEntry*)((u8*)table + table->entriesOff);
    // The expand handlers grow the box through the indexed max/min view.
    g_coliBounds = (CColiBounds*)bounds;
    g_coliXformPos = q;
    g_coliHalfExtent = h;
    g_coliNodeIndex = index;
    g_coliSpecTable = (const char*)table;
    u32 offset = 0;
    for (u32 i = 0; i < table->entryCount; i++) {
        if (e->type != 8 && (e->flags & 2)) {
            CColiHead* p = (CColiHead*)(this->field_0x8 + offset);
            if (p->flags & 1) {
                memcpy((u8*)(ColiSpecEntrySize[e->type] +
                             (u32)(this->field_0x8 + offset)),
                       p, (size_t)ColiSpecEntrySize[e->type]);
                ColiSpecExpandHandlers[e->type](
                    (CColiHead*)(this->field_0x8 + offset +
                                 ColiSpecEntrySize[e->type]));
                ColiSpecMtxHandlers[e->type](
                    (CColiHead*)(this->field_0x8 + offset), this->field_0x4,
                    e->payload);
                p->ShiftMtxHist(
                    (CColiMtxOut*)(this->field_0x8 + offset +
                        2 * ColiSpecEntrySize[e->type]),
                    this->field_0x4);
            } else {
                ColiSpecMtxHandlers[e->type](
                    (CColiHead*)(this->field_0x8 + offset), this->field_0x4,
                    e->payload);
                DupRecord((CColiHead*)(this->field_0x8 + offset), e->type);
                p->CopyBoneMtx(
                    (CColiMtxOut*)(this->field_0x8 + offset +
                        2 * ColiSpecEntrySize[e->type]),
                    this->field_0x4);
            }
            offset += 2 * ColiSpecEntrySize[e->type] + 0xc0;
            e = NextEntry(e);
        } else {
            ColiSpecMtxHandlers[e->type](
                (CColiHead*)(this->field_0x8 + offset), this->field_0x4,
                e->payload);
            offset += ColiSpecEntrySize[e->type];
            e = NextEntry(e);
        }
    }
}
// Prepare the shared CColiProc instance against a work object, pass it to the
// generic position update, then (on success) add the instance's offet vector.
u32 CColiWork::RunCollideScan(nw4r::math::VEC3* pVec, CColiObject* pLink, s32 flag) {
    CColiResCall* pColi = &g_coliResCall;
    f32 zero = 0.0f;

    pColi->src = 0;
    pColi->acc.x = zero;
    pColi->acc.y = zero;
    pColi->acc.z = zero;
    pColi->target = pLink;

    pLink->SetProc(pColi);

    if (flag != 0) {
        this->field_0xC |= 1;
    }

    if (ProcessSegments(pLink) != 0) {
        nw4r::math::VEC3* pG =
            &g_coliResCall.acc;
        nw4r::math::VEC3Add(pVec, pVec, pG);
        return 1;
    }
    return 0;
}
// Sweep every entry of the work object's table through the object's method
// table: an entry whose selection bits match the work object's state is
// skipped (its payload is only reserve space), every other one first links
// the sweep record for its dispatch class, then runs the object's dispatcher
// at the running data offset. The dual-buffer entries (flag bit 1) dispatch
// the duplicated copy first and only fall back to the primary record when
// that misses; the accumulator makes the walk exhaustive instead of
// first-hit.
int CColiWork::ProcessSegments(CColiObject* obj) {
    CColiProcTarget* table;
    u32 result = 0;
    u32 offset;
    u32 i;
    CColiEntry* e;
    obj->field_0x210 = 0;
    obj->field_0x2d4 = 0;
    table = this->field_0x0;
    e = (CColiEntry*)((u8*)table + table->entriesOff);
    obj->RegisterSubObjects(table);
    offset = 0;
    for (i = 0; i < table->entryCount; i++) {
        u32 extra = 0;
        if (e->type != 8) {
            if (e->flags & 0x1c) {
                bool sel = false;
                if (e->flags & 0x10) {
                    sel = true;
                } else if ((this->field_0xC & 1) && (e->flags & 4)) {
                    sel = true;
                } else if ((this->field_0xC & 4) && (e->flags & 8)) {
                    sel = true;
                }
                if (sel) {
                    if (e->flags & 2) {
                        extra = (u32)colisize(e->type) + 0xc0;
                    }
                    offset += (u32)colisize(e->type) + extra;
                    e = NextEntry(e);
                    continue;
                }
            }
            obj->LinkSweepRecord((u32)coliclass(e->type), e);
            if (e->flags & 2) {
                if (this->field_0xC & 2) {
                    g_coliResCall.src = (CColiMtxOut*)(
                        this->field_0x8 + offset +
                        2 * (u32)colisize(e->type));
                    if (obj->DispatchByIndex(this->field_0x8 + offset + (u32)colisize(e->type)) != 0) {
                        result |= 1;
                        offset += 2 * ColiSpecEntrySize[e->type] + 0xc0;
                        e = NextEntry(e);
                        continue;
                    }
                }
                extra = (u32)colisize(e->type) + 0xc0;
            }
            g_coliResCall.src = (CColiMtxOut*)0;
            result |= (u32)obj->DispatchByIndex(this->field_0x8 + offset);
        }
        offset += (u32)colisize(e->type) + extra;
        e = NextEntry(e);
    }
    return result != 0;
}
// Same spec walk as ColiProc_DispatchSpec, but the *matched* entries are the
// ones the walk passes over: an entry is skipped when its +0x2 bits 2-3
// intersect the work object's selection state (+0xC bit 0 against entry bit 2,
// state bit 2 against entry bit 3); every other entry goes to the method table.
int CColiWork::CheckEntries(CColiObject* obj) {
    obj->field_0x210 = 0;
    obj->field_0x2d4 = 0;
    CColiProcTarget* table = this->field_0x0;
    CColiEntry* e = (CColiEntry*)((u8*)table + table->entriesOff);
    obj->RegisterSubObjects(table);
    u32 offset = 0;
    for (u32 i = 0; i < table->entryCount; i++) {
        u32 extra = 0;
        if (e->type != 8) {
            if (e->flags & 0xC) {
                bool sel = false;
                if ((this->field_0xC & 1) && (e->flags & 4)) {
                    sel = true;
                } else if ((this->field_0xC & 4) && (e->flags & 8)) {
                    sel = true;
                }
                if (sel) {
                    if (e->flags & 2) {
                        extra = (u32)colisize(e->type) + 0xc0;
                    }
                    offset += (u32)colisize(e->type) + extra;
                    e = NextEntry(e);
                    continue;
                }
            }
            obj->SetDispatchIndex((u32)coliclass(e->type));
            if (e->flags & 2) {
                extra = (u32)colisize(e->type) + 0xc0;
            }
            if (obj->DispatchByIndex(this->field_0x8 + offset) != 0) {
                return 1;
            }
        }
        offset += (u32)colisize(e->type) + extra;
        e = NextEntry(e);
    }
    return 0;
}

// Walk the work object's spec table and hand every entry whose +0x2 flags
// carry bit 4 to the object's method table: the entry type selects the
// dispatch class (ColiSpecDispatchClass) and the running data offset is the
// dispatch key. Returns 1 as soon as a handler reports a hit.
int CColiWork::DispatchSpec(CColiObject* obj) {
    obj->field_0x210 = 0;
    obj->field_0x2d4 = 0;
    CColiProcTarget* table = this->field_0x0;
    CColiEntry* e = (CColiEntry*)((u8*)table + table->entriesOff);
    obj->RegisterSubObjects(table);
    u32 offset = 0;
    for (u32 i = 0; i < table->entryCount; i++) {
        u32 extra = 0;
        if (e->type != 8) {
            if (!(e->flags & 0x10)) {
                if (e->flags & 2) {
                    extra = (u32)colisize(e->type) + 0xc0;
                }
                offset += (u32)colisize(e->type) + extra;
                e = NextEntry(e);
                continue;
            }
            obj->SetDispatchIndex((u32)coliclass(e->type));
            if (e->flags & 2) {
                extra = (u32)colisize(e->type) + 0xc0;
            }
            if (obj->DispatchByIndex(this->field_0x8 + offset) != 0) {
                return 1;
            }
        }
        offset += (u32)colisize(e->type) + extra;
        e = NextEntry(e);
    }
    return 0;
}

// CColiProc's ctor lives in its own unit (libs/monolib/src/coli/CColiProcBase.cpp,
// retail .text 0x804B66D4-0x804B66EC) so this unit's generated static
// initializer keeps calling it out of line, as retail does.
