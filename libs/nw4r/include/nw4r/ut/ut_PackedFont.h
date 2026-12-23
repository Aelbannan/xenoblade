#ifndef NW4R_UT_PACKED_FONT_H
#define NW4R_UT_PACKED_FONT_H

#include <nw4r/types_nw4r.h>
#include <nw4r/ut/ut_ArchiveFontBase.hpp>

namespace nw4r {
namespace ut {

class PackedFont : public detail::ArchiveFontBase {
public:
    PackedFont();
    virtual ~PackedFont();

    bool Construct(void* pBuffer, u32 bufferSize, const void* pArchive,
                   const char* pName);
    void* Destroy();
    void MakeGlyph(Glyph* pGlyph, u16 charCode, int charIndex) const;
    u8* AssignMemory(u8* pBuffer, u32 bufferSize, u32 sheetNum, u32 glyphNum,
                     u32 imageSize);

    int StreamingConstruct(detail::ArchiveFontBase::ConstructContext* pCtx,
                           const void* pArchive, u32 size);
    int ConstructOpAnalyzeGLGRPacked(
        detail::ArchiveFontBase::ConstructContext* pCtx,
        detail::ArchiveFontBase::CachedStreamReader* pReader);

    static u32 GetRequireBufferSize(const void* pResource, const char* pName,
                                    float scale);
    static u32 CalcCopySize(
        const detail::ArchiveFontBase::FontGlyphGroupsAcs& rGroups,
        const char* pName, int* pResult);
    virtual void GetGlyph(Glyph* pGlyph, u16 charCode) const;

    static int ConstructOpPrepairCopyPackedSheet(
        detail::ArchiveFontBase::ConstructContext* pCtx,
        detail::ArchiveFontBase::CachedStreamReader* pReader);

private:
    struct SheetLink {
        u16 next;
        u16 prev;
    };
    struct SheetList {
        SheetLink* mBuffer; // at 0x00
        u16 mSheetCount;    // at 0x04
        u16 field_0x6;      // at 0x06

        u16 GetFront() const {
            return mBuffer[mSheetCount].next;
        }

        const SheetLink& GetLink(int slot) const {
            return mBuffer[slot];
        }

        bool IsLinked(int slot) const {
            return GetLink(slot).next != 0xFFFF;
        }

        void Erase(SheetLink* pSlot) {
            SheetLink* pBuf = mBuffer;
            u16 prev = pSlot->prev;
            pBuf[pSlot->next].prev = prev;
            pBuf[prev].next = pSlot->next;
        }

        void PushBack(SheetLink* pSlot, int slot) {
            SheetLink* pBuf = mBuffer;
            SheetLink* pHead = &pBuf[mSheetCount];
            u16 tail = pHead->prev;
            pSlot->prev = tail;
            pSlot->next = pBuf[tail].next;
            pHead->prev = (u16)slot;
            pBuf[tail].next = (u16)slot;
        }

        void MoveToTail(int slot) {
            SheetLink* pSlot = &mBuffer[slot];
            if (IsLinked(slot)) {
                Erase(pSlot);
                PushBack(pSlot, slot);
            }
        }
    };
    int LoadSheet(int sheet) const;

    mutable SheetList mSheetList; // at 0x20
    u16 field_0x28;     // at 0x28
    u16 field_0x2A;     // at 0x2A
    u16* field_0x2C;    // at 0x2C
    u16* field_0x30;    // at 0x30
    u8** field_0x34;    // at 0x34
    u8* field_0x38;     // at 0x38
};

} // namespace ut
} // namespace nw4r

#endif
