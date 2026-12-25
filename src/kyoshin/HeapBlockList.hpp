#pragma once

#include <types.h>

namespace cf {

    // Header in front of every block of a HeapBlockList. Any tag but the two below means the
    // memory was overwritten.
    struct HeapBlock {
        u16 tag;          // 0x00
        u8 pad_02[2];
        u32 rowCount;     // 0x04: rows of 0x20 bytes following this header
        HeapBlock* prev;  // 0x08
        HeapBlock* next;  // 0x0C
        u32 info[4];      // 0x10: set by the owner of the block; [0] is a packed file id, [1] a key

        enum EntryType {
            BLOCK_FREE = 0x1111,
            BLOCK_USED = 0xAAAA
        };
    };

    // Allocator over one buffer: a chain of blocks in rows of 0x20 bytes. KyoshinHeap keeps
    // one per memory region. alloc takes the best fit, allocTail the last free block that fits.
    // Blocks are passed as pointers to their data, right behind the header.
    struct HeapBlockList {
        HeapBlockList();
        ~HeapBlockList();

        // The allocators' flags argument is passed by every caller but never read.
        void init(void* buf, u32 size, u32 id);
        void* alloc(u32 size, u32 flags);
        void* allocTail(u32 size, u32 flags);
        void free(void* block);
        u32 getMaxFreeSize();
        u32 getTotalFreeSize();
        int setInfo(void* block, u32 index, u32 value);
        void printInfo();
        bool contains(const void* block) const {
            const u8* start = reinterpret_cast<const u8*>(head);
            const u8* end = start + size;
            return start <= block && block < end;
        }

        HeapBlock* head;  // 0x00: start of the buffer
        u32 rowCount;     // 0x04
        u32 id;           // 0x08
        u32 size;         // 0x0C: in bytes

    private:
        // Is block the data of a used block of this list?
        bool findNode(void* block) {
            HeapBlock* e = head;
            while (e != nullptr) {
                u16 type = e->tag;
                HeapBlock* dataArea = e + 1;
                switch (type) {
                case HeapBlock::BLOCK_FREE:
                    break;
                case HeapBlock::BLOCK_USED:
                    if (dataArea == block) return true;
                    break;
                default:
                    return false;
                }
                e = e->next;
            }
            return false;
        }
    };
}
