// Heap block list: a chain of 0x20-byte headers (0x1111 free, 0xAAAA used) over
// one buffer, first-fit from either end, with neighbour merging on free.

#include "kyoshin/code_800A34C8.hpp"
#include "kyoshin/code_800AA008.hpp"  // Tok_FormatStr
#include "monolib/util/FixStr.hpp"

#include <stdio.h>
#include <string.h>

cf::CtrlObjectParamArtsList::CtrlObjectParamArtsList() {
    head = 0;
    rowCount = 0;
    id = 0;
    size = 0;
}

cf::CtrlObjectParamArtsList::~CtrlObjectParamArtsList() {}

void cf::CtrlObjectParamArtsList::init(void* buf, u32 size, u32 id) {
    // Point the list at buf as one free row: zero the first 0x20-byte row,
    // then stamp the 0x1111 tag and its (rowCount-1) free-row count.
    if (buf != 0) {
        head = static_cast<cf::CtrlObjectParamArtsListEntry*>(buf);
        this->size = size;
        rowCount = size >> 5;
        this->id = id;
        memset(buf, 0, 0x20);
        head->field_00 = cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_FREE;
        head->field_04 = rowCount - 1;
    }
}

void* cf::CtrlObjectParamArtsList::alloc(u32 value, u32 flags) {
    // Find the 0x1111 row whose count is the smallest fit for the (value+31)/32
    // slot need; an exact match stops the walk early. On success, re-tag the
    // row as 0xAAAA and split the surplus slots off as a new 0x1111 node.
    // best declared first: retail colors it r31 (register-mapping contract).
    cf::CtrlObjectParamArtsListEntry* best = 0;
    u32 need = (value + 31) >> 5;
    cf::CtrlObjectParamArtsListEntry* e = head;
    u32 bestCount = rowCount;
    while (e != 0) {
        u16 type = e->field_00;
        if (type == cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_FREE) {
            u32 count = e->field_04;
            if (count >= need && count < bestCount) {
                best = e;
                bestCount = count;
                if (count == need) break;
            }
        } else if (type == cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_USED) {
            // pass-through row: skip
        } else {
            scanRows();
            break;
        }
        e = e->next;
    }
    if (best == 0) return 0;
    best->field_00 = cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_USED;
    memset(best->data, 0, 0xC);
    if (best->field_04 != need) {
        // The surplus starts right after best's header and its `need` slots.
        cf::CtrlObjectParamArtsListEntry* node = best + need + 1;
        node->field_00 = cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_FREE;
        node->field_04 = best->field_04 - need - 1;
        node->prev = best;
        cf::CtrlObjectParamArtsListEntry* oldNext = best->next;
        node->next = oldNext;
        if (oldNext != 0) {
            oldNext->prev = node;
        }
        best->field_04 = need;
        best->next = node;
    }
    return best + 1;
}

void* cf::CtrlObjectParamArtsList::allocTail(u32 value, u32 flags) {
    // Like alloc, but takes the last free row that fits: an exact fit is used
    // whole, a larger one has its tail split off as the new block.
    cf::CtrlObjectParamArtsListEntry* best = 0;
    cf::CtrlObjectParamArtsListEntry* old;
    u32 need = (value + 31) >> 5;
    cf::CtrlObjectParamArtsListEntry* e = head;
    while (e->next != 0) e = e->next;
    while (true) {
        if (e == 0) break;
        if (e->field_00 == cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_FREE && e->field_04 >= need) {
            best = e;
            break;
        }
        e = e->prev;
    }
    if (best == 0) return 0;
    if (best->field_04 == need) {
        best->field_00 = cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_USED;
        memset(best->data, 0, 0xC);
    } else {
        old = best;
        best += old->field_04 - need;
        best->field_00 = cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_USED;
        memset(best->data, 0, 0xC);
        best->field_04 = need;
        best->prev = old;
        if ((best->next = old->next) != 0) {
            best->next->prev = best;
        }
        old->field_04 -= need + 1;
        old->next = best;
    }
    return best + 1;
}


// -- CtrlObjectParam_MergeArtsListNode (us-800a4094) -------------------------------------------
// Arts-list merge: locate the 0xAAAA node whose data area (+0x20) is the
// caller's target pointer, validate the list through a second walk (unknown
// tags trigger the CtrlObjectParam_ScanArtsListRows row-scan abort), then re-tag the node
// 0x1111 and fold its adjacent 0x1111 neighbours' counts into it.
void cf::CtrlObjectParamArtsList::free(void* target) {
    if (target == 0) return;
    if (!findNode(target)) return;
    // Validation walk: advance through good rows; a bad tag after any good
    // row runs the arts-list abort handler, then stop.
    cf::CtrlObjectParamArtsListEntry* prev = 0;
    cf::CtrlObjectParamArtsListEntry* row = head;
    while (row != 0) {
        int type = row->field_00;
        if (type != cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_FREE &&
            type != cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_USED) {
            // Bad tag after any good row: run the arts-list abort handler.
            if (prev != 0) scanRows();
            break;
        }
        prev = row;
        row = row->next;
    }
    // The found node is the row whose data area is the target pointer.
    cf::CtrlObjectParamArtsListEntry* node = static_cast<cf::CtrlObjectParamArtsListEntry*>(target) - 1;
    u32 tag = node->field_00;
    if (tag == cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_FREE) return;
    if (tag != cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_USED) return;
    node->field_00 = cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_FREE;
    memset(node->data, 0, 0xC);
    // Fold the following 0x1111 row into this node.
    cf::CtrlObjectParamArtsListEntry* nxt = node->next;
    if (nxt != 0 && (u32)nxt->field_00 == cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_FREE) {
        u32 other = nxt->field_04;
        node->field_04 += other + 1;
        cf::CtrlObjectParamArtsListEntry* nn = nxt->next;
        node->next = nn;
        if (nn != 0) {
            nn->prev = node;
        }
    }
    // Fold this node into the preceding 0x1111 row.
    cf::CtrlObjectParamArtsListEntry* prv = node->prev;
    if (prv != 0 && (u32)prv->field_00 == cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_FREE) {
        u32 pother = node->field_04;
        prv->field_04 += pother + 1;
        cf::CtrlObjectParamArtsListEntry* pn = node->next;
        prv->next = pn;
        if (pn != 0) {
            pn->prev = prv;
        }
    }
}

u32 cf::CtrlObjectParamArtsList::getMaxFreeSize() {
    // Walk the arts list keeping the maximum (count << 5) across 0x1111 rows;
    // 0xAAAA rows are skipped, anything else aborts with 0.
    u32 max = 0;
    cf::CtrlObjectParamArtsListEntry* e = head;
    while (e != 0) {
        int type = e->field_00;
        switch (type) {
        case cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_FREE: {
            u32 count = e->field_04 << 5;
            if (count > max) max = count;
            break;
        }
        case cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_USED:
            break;
        default:
            return 0;
        }
        e = e->next;
    }
    return max;
}

u32 cf::CtrlObjectParamArtsList::getTotalFreeSize() {
    // Walk the arts list; 0x1111 rows contribute (count << 5), 0xAAAA rows
    // are skipped, anything else aborts with 0.
    int total = 0;
    cf::CtrlObjectParamArtsListEntry* e = head;
    while (e != 0) {
        switch (e->field_00) {
        case cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_FREE:
            total += (int)(e->field_04 << 5);
            break;
        case cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_USED:
            break;
        default:
            return 0;
        }
        e = e->next;
    }
    return total;
}

int cf::CtrlObjectParamArtsList::writeEntry(void* target, u32 index, u32 value) {
    // Find the 0xAAAA row whose data area (+0x20) is the target, write
    // value into row->data[index] and re-verify the row tag.
    if (!findNode(target)) return 0;
    cf::CtrlObjectParamArtsListEntry* entry =
        static_cast<cf::CtrlObjectParamArtsListEntry*>(target) - 1;
    if (entry->field_00 == cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_USED) {
        entry->data[index] = value;
        return 1;
    }
    return 0;
}

// Walk the arts list: 0x1111 rows get their data[0] slot cleared, 0xAAAA rows
// sprintf their data[1] name into a local buffer; any other tag aborts the
// walk. Rows with a non-zero data[0] after handling get it formatted via
// Tok_FormatStr.
void cf::CtrlObjectParamArtsList::scanRows() {
    cf::CtrlObjectParamArtsListEntry* e = head;
    while (e != 0) {
        switch (e->field_00) {
        case cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_FREE:
            e->data[0] = 0;
            break;
        case cf::CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_USED: {
            char sbuf[0x80];
            sprintf(sbuf, "KEY:%d", e->data[1]);
            (void)0; // stripped debug print: nothing reads sbuf
            break;
        }
        default:
            return;
        }
        if (e->data[0] != 0) {
            ml::FixStr<64> str(true);
            Tok_FormatStr(str, e->data[0], 0, 0);
            (void)0; // stripped debug print: nothing reads str
        }
        e = e->next;
    }
}

