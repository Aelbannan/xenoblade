#ifndef NW4R_UT_PACKED_FONT_H
#define NW4R_UT_PACKED_FONT_H
#include <nw4r/types_nw4r.h>

#include <nw4r/ut/ut_ArchiveFontBase.hpp>

namespace nw4r {
namespace ut {

// Archive font whose sheets stay compressed; the sheets in use are expanded
// into a small number of slots, the least recently used one first.
class PackedFont : public detail::ArchiveFontBase {
public:
    PackedFont();
    virtual ~PackedFont(); // at 0x8

    static u32 GetRequireBufferSize(const void* pResource, const char* pName,
                                    f32 cacheRate);

    bool Construct(void* pBuffer, u32 bufferSize, const void* pArchive,
                   const char* pName);
    int StreamingConstruct(ConstructContext* pCtx, const void* pStream,
                           u32 size);
    void* Destroy(); // returns the resource buffer for the caller to free

    virtual void GetGlyph(Glyph* pGlyph, u16 ch) const; // at 0x50

private:
    static const u16 SHEET_NOT_LOADED = 0xFFFF;

    struct SheetLink {
        u16 next; // at 0x0
        u16 prev; // at 0x2

        bool IsLinked() const {
            return next != 0xFFFF;
        }
    };

    // Slots in the order of their last use. The entry behind the last slot is
    // the list head.
    struct SheetList {
        SheetLink* pLinks; // at 0x0
        u16 head;          // at 0x4
        u16 field_0x6;     // at 0x6

        SheetLink* GetHead() const {
            return &pLinks[head];
        }

        void Init(void* pBuffer, int num) {
            field_0x6 = 0;
            pLinks = static_cast<SheetLink*>(pBuffer);
            head = num;
            for (int i = 0; i < num; i++) {
                SheetLink& rLink = pLinks[i];
                rLink.next = i + 1;
                rLink.prev = i <= 0 ? num : i - 1;
            }
            SheetLink* pHead = GetHead();
            pHead->next = 0;
            pHead->prev = num - 1;
        }

        u16 GetFront() const {
            return pLinks[head].next;
        }

        void Erase(SheetLink* pLink) {
            SheetLink* pBase = pLinks;
            u16 prev = pLink->prev;
            pBase[pLink->next].prev = prev;
            pBase[prev].next = pLink->next;
        }

        void PushBack(SheetLink* pLink, int slot) {
            SheetLink* pBase = pLinks;
            SheetLink* pHead = &pBase[head];
            u16 tail = pHead->prev;
            pLink->prev = tail;
            pLink->next = pBase[tail].next;
            pHead->prev = slot;
            pBase[tail].next = slot;
        }

        void MoveToBack(int slot) {
            SheetLink* pLink = &pLinks[slot];
            if (pLink->IsLinked()) {
                Erase(pLink);
                PushBack(pLink, slot);
            }
        }
    };

private:
    static u32 CalcCopySize(const FontGlyphGroupsAcs& rGroups,
                            const char* pName, int* pNumSheet);

    u8* AssignMemory(u8* pBuffer, u32 bufferSize, u32 numSheet, u32 numLoaded,
                     u32 sheetSize);

    int LoadSheet(int sheet) const;
    void GetSheetSlot(int* pSlot, int sheet) const;
    void MakeGlyph(Glyph* pGlyph, u16 index, int slot) const;

    int ConstructOpAnalyzeGLGRPacked(ConstructContext* pCtx,
                                     CachedStreamReader* pReader);
    static int ConstructOpPrepairCopyPackedSheet(ConstructContext* pCtx,
                                                 CachedStreamReader* pReader);

private:
    mutable SheetList mSheetList; // at 0x20
    u16 mNumLoaded;               // at 0x28
    u16 mNumSlot;                 // at 0x2A
    u16* mSheetToSlot;            // at 0x2C
    u16* mSlotToSheet;            // at 0x30
    u8** mPackedSheets;           // at 0x34
    u8* mSlotImages;              // at 0x38
};

} // namespace ut
} // namespace nw4r

#endif
