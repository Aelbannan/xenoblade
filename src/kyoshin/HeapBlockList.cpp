// Heap block list: a chain of 0x20-byte headers (0x1111 free, 0xAAAA used) over
// one buffer: best fit from the front, last fit from the back, neighbour merging on free.

#include "kyoshin/HeapBlockList.hpp"
#include "kyoshin/ResToken.hpp"
#include "monolib/util/FixStr.hpp"

#include <stdio.h>
#include <string.h>

namespace cf {
HeapBlockList::HeapBlockList() {
    head = nullptr;
    rowCount = 0;
    id = 0;
    size = 0;
}

HeapBlockList::~HeapBlockList() {}

void HeapBlockList::init(void* buf, u32 size, u32 id) {
    if (buf != nullptr) {
        head = static_cast<HeapBlock*>(buf);
        this->size = size;
        rowCount = size >> 5;
        this->id = id;
        memset(buf, 0, 0x20);
        head->tag = HeapBlock::BLOCK_FREE;
        head->rowCount = rowCount - 1;
    }
}

void* HeapBlockList::alloc(u32 value, u32 flags) {
    // Best fit; the surplus becomes a new free block.
    HeapBlock* best = nullptr;
    u32 need = (value + 31) >> 5;
    HeapBlock* e = head;
    u32 bestCount = rowCount;
    while (e != nullptr) {
        u16 type = e->tag;
        if (type == HeapBlock::BLOCK_FREE) {
            u32 count = e->rowCount;
            if (count >= need && count < bestCount) {
                best = e;
                bestCount = count;
                if (count == need) break;
            }
        } else if (type == HeapBlock::BLOCK_USED) {
        } else {
            printInfo();
            break;
        }
        e = e->next;
    }
    if (best == nullptr) return nullptr;
    best->tag = HeapBlock::BLOCK_USED;
    memset(best->info, 0, 0xC);
    if (best->rowCount != need) {
        // The surplus starts right after best's header and its `need` rows.
        HeapBlock* node = best + need + 1;
        node->tag = HeapBlock::BLOCK_FREE;
        node->rowCount = best->rowCount - need - 1;
        node->prev = best;
        HeapBlock* oldNext = best->next;
        node->next = oldNext;
        if (oldNext != nullptr) {
            oldNext->prev = node;
        }
        best->rowCount = need;
        best->next = node;
    }
    return best + 1;
}

void* HeapBlockList::allocTail(u32 value, u32 flags) {
    // Like alloc, but takes the last free row that fits: an exact fit is used
    // whole, a larger one has its tail split off as the new block.
    HeapBlock* best = nullptr;
    HeapBlock* old;
    u32 need = (value + 31) >> 5;
    HeapBlock* e = head;
    while (e->next != nullptr) e = e->next;
    while (true) {
        if (e == nullptr) break;
        if (e->tag == HeapBlock::BLOCK_FREE && e->rowCount >= need) {
            best = e;
            break;
        }
        e = e->prev;
    }
    if (best == nullptr) return nullptr;
    if (best->rowCount == need) {
        best->tag = HeapBlock::BLOCK_USED;
        memset(best->info, 0, 0xC);
    } else {
        old = best;
        best += old->rowCount - need;
        best->tag = HeapBlock::BLOCK_USED;
        memset(best->info, 0, 0xC);
        best->rowCount = need;
        best->prev = old;
        if ((best->next = old->next) != nullptr) {
            best->next->prev = best;
        }
        old->rowCount -= need + 1;
        old->next = best;
    }
    return best + 1;
}

// Frees the block whose data starts at target and merges it with free neighbours. The list is
// checked first; a header with an unknown tag prints the list.
void HeapBlockList::free(void* target) {
    if (target == nullptr) return;
    if (!findNode(target)) return;
    HeapBlock* prev = nullptr;
    HeapBlock* row = head;
    while (row != nullptr) {
        int type = row->tag;
        if (type != HeapBlock::BLOCK_FREE &&
            type != HeapBlock::BLOCK_USED) {
            if (prev != nullptr) printInfo();
            break;
        }
        prev = row;
        row = row->next;
    }
    HeapBlock* node = static_cast<HeapBlock*>(target) - 1;
    u32 tag = node->tag;
    if (tag == HeapBlock::BLOCK_FREE) return;
    if (tag != HeapBlock::BLOCK_USED) return;
    node->tag = HeapBlock::BLOCK_FREE;
    memset(node->info, 0, 0xC);
    // Merge the following free block into this one.
    HeapBlock* nxt = node->next;
    if (nxt != nullptr && (u32)nxt->tag == HeapBlock::BLOCK_FREE) {
        node->rowCount += nxt->rowCount + 1;
        HeapBlock* nn = nxt->next;
        node->next = nn;
        if (nn != nullptr) {
            nn->prev = node;
        }
    }
    // Merge this block into the preceding free one.
    HeapBlock* prv = node->prev;
    if (prv != nullptr && (u32)prv->tag == HeapBlock::BLOCK_FREE) {
        prv->rowCount += node->rowCount + 1;
        HeapBlock* pn = node->next;
        prv->next = pn;
        if (pn != nullptr) {
            pn->prev = prv;
        }
    }
}

u32 HeapBlockList::getMaxFreeSize() {
    u32 max = 0;
    HeapBlock* e = head;
    while (e != nullptr) {
        switch (e->tag) {
        case HeapBlock::BLOCK_FREE: {
            u32 count = e->rowCount << 5;
            if (count > max) max = count;
            break;
        }
        case HeapBlock::BLOCK_USED:
            break;
        default:
            return 0;
        }
        e = e->next;
    }
    return max;
}

u32 HeapBlockList::getTotalFreeSize() {
    int total = 0;
    HeapBlock* e = head;
    while (e != nullptr) {
        switch (e->tag) {
        case HeapBlock::BLOCK_FREE:
            total += (int)(e->rowCount << 5);
            break;
        case HeapBlock::BLOCK_USED:
            break;
        default:
            return 0;
        }
        e = e->next;
    }
    return total;
}

int HeapBlockList::setInfo(void* target, u32 index, u32 value) {
    if (!findNode(target)) return 0;
    HeapBlock* entry = static_cast<HeapBlock*>(target) - 1;
    if (entry->tag == HeapBlock::BLOCK_USED) {
        entry->info[index] = value;
        return 1;
    }
    return 0;
}

// Prints the blocks. The print calls are gone, the formatting is left.
void HeapBlockList::printInfo() {
    HeapBlock* e = head;
    while (e != nullptr) {
        switch (e->tag) {
        case HeapBlock::BLOCK_FREE:
            e->info[0] = 0;
            break;
        case HeapBlock::BLOCK_USED: {
            char sbuf[0x80];
            sprintf(sbuf, "KEY:%d", e->info[1]);
            (void)0; // stripped debug print: nothing reads sbuf
            break;
        }
        default:
            return;
        }
        if (e->info[0] != 0) {
            ml::FixStr<64> str(true);
            formatToken(str, e->info[0], 0, 0);
            (void)0; // stripped debug print: nothing reads str
        }
        e = e->next;
    }
}

} // namespace cf
