#pragma once

#include <types.h>

namespace cf {

    // Heap block list: the allocator behind the heap regions in
    // kyoshin/code_800A75FC.cpp (CF_MEM1 / CF_MEM2 / CF_BDAT and their
    // sub-lists). The CtrlObjectParam prefix is historical.
    //
    // Linked list of rows; the type tag at +0x00 selects the handling:
    // 0x1111 = free, 0xAAAA = used, anything else is corruption.
    struct CtrlObjectParamArtsListEntry {
        u16 field_00;    // +0x00: type tag
        u8  pad_02[2];
        u32 field_04;    // +0x04: rows of 0x20 bytes following this header
        CtrlObjectParamArtsListEntry* prev;  // +0x08: previous row
        CtrlObjectParamArtsListEntry* next;  // +0x0C
        u32 data[4];     // +0x10..0x1F (row words; the caller's block starts at the next row)

        enum EntryType {
            ARTS_LIST_ENTRY_FREE = 0x1111,
            ARTS_LIST_ENTRY_USED = 0xAAAA
        };
    };

    // Block-list header (0x10) over a buffer of 0x20-byte rows.
    // init points it at a buffer; the heap regions
    // in kyoshin/code_800A75FC are static instances.
    struct CtrlObjectParamArtsList {
        CtrlObjectParamArtsList();
        ~CtrlObjectParamArtsList();

        // Blocks are handed out and taken back as data pointers (row + 0x20).
        // The allocators' flags argument is passed by every caller but never read.
        void init(void* buf, u32 size, u32 id);
        void* alloc(u32 size, u32 flags);
        void* allocTail(u32 size, u32 flags);
        void free(void* block);
        u32 getMaxFreeSize();
        u32 getTotalFreeSize();
        int writeEntry(void* block, u32 index, u32 value);
        void scanRows();

        CtrlObjectParamArtsListEntry* head;  // +0x00: first row (buffer start)
        u32 rowCount;                        // +0x04: buffer size / 0x20
        u32 id;                              // +0x08
        u32 size;                            // +0x0C: buffer size in bytes

    private:
        // Is block the data area of a used row? (inlined into free/writeEntry)
        bool findNode(void* block) {
            CtrlObjectParamArtsListEntry* e = head;
            while (e != 0) {
                u16 type = e->field_00;
                CtrlObjectParamArtsListEntry* dataArea = e + 1;
                switch (type) {
                case CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_FREE:
                    break;
                case CtrlObjectParamArtsListEntry::ARTS_LIST_ENTRY_USED:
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
