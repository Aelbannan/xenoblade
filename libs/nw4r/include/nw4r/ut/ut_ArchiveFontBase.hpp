#ifndef NW4R_UT_ARCHIVE_FONT_BASE_H
#define NW4R_UT_ARCHIVE_FONT_BASE_H

#include <nw4r/types_nw4r.h>
#include <nw4r/ut/ut_ResFontBase.h>
#include <nw4r/ut/ut_algorithm.h>
#include <nw4r/ut/ut_binaryFileFormat.h>

#include <string.h>

namespace nw4r {
namespace ut {

// The GLGR block itself (sits at resource + 0x10, i.e. FontGlyphGroupsAcs
// field_0x4): header followed by per-glyph sheet-name indices.
struct GlyphGroupsBlock {
    u32 kind;           // at 0x00 ('GLGR')
    u32 size;           // at 0x04
    u32 imageSize;      // at 0x08
    u16 field_0xC;      // at 0x0C: extra count (glyph-map skip step)
    u16 glyphsPerGroup; // at 0x0E: glyphs per group (A)
    u16 groupBCount;    // at 0x10: total glyphs (B)
    u16 groupCCount;    // at 0x12: C-group count
    u16 groupDCount;    // at 0x14: D-group count
    u16 nameIndices[];  // at 0x16: per-glyph sheet-name indices
};

namespace detail {

class ArchiveFontBase : public ResFontBase {
public:
    class CachedStreamReader;
    struct ConstructContext;

public:
    ArchiveFontBase();
    virtual ~ArchiveFontBase(); // at 0x8

    void SetResourceBuffer(void* pBuffer, FontInformation* pInfo, u16* pWidth);
    void* RemoveResourceBuffer();

    static bool IsValidResource(const void* pResource, u32 size);

    // ------------------------------------------------------------------
    // Streaming construct machinery
    // ------------------------------------------------------------------
    class CachedStreamReader {
    public:
        void Init();
        void Attach(const void* pStream, u32 size);
        u32 GetRemain() const;
        u32 Skip(u32 size) {
            size = ut::Min(size, GetRemain());
            u32 buffered = mBufferEnd - mBufferPos;
            if (buffered > size) {
                mBufferPos += size;
            } else {
                mBufferPos = mBufferEnd;
                mStreamPos += size - buffered;
            }
            return size;
        }
        void CopyTo(void* pDst, u32 size);
        void CopyToMove(u8* pDst, u32 size) {
            u32 buffered = mBufferEnd - mBufferPos;
            if (buffered >= size) {
                memmove(pDst, mBufferPos, size);
                mBufferPos += size;
            } else {
                u32 rest = size - buffered;
                memmove(pDst, mBufferPos, buffered);
                memmove(pDst + buffered, mStreamPos, rest);
                mBufferPos = mBufferEnd;
                mStreamPos += rest;
            }
        }
        int RequestData(ConstructContext* pCtx, u32 size);

        u8* mStreamStart;  // at 0x00
        u8* mStreamPos;    // at 0x04
        u8* mStreamEnd;    // at 0x08
        u8* mBufferStart;  // at 0x0C
        u8* mBufferPos;    // at 0x10
        u8* mBufferEnd;    // at 0x14
        u32 mLastSize;     // at 0x18
    };

    // Steps of the streaming construct machine.
    enum ConstructOp {
        CONSTRUCT_OP_DISPATCH = 0,
        CONSTRUCT_OP_ANALYZE_FILE_HEADER = 1,
        CONSTRUCT_OP_ANALYZE_GLGR = 2,
        CONSTRUCT_OP_ANALYZE_FINF = 3,
        CONSTRUCT_OP_ANALYZE_CMAP = 4,
        CONSTRUCT_OP_ANALYZE_CWDH = 5,
        CONSTRUCT_OP_ANALYZE_TGLP = 6,
        CONSTRUCT_OP_PREPARE_COPY_SHEET = 7,
        CONSTRUCT_OP_PREPARE_COPY_PACKED_SHEET = 8,
        CONSTRUCT_OP_COPY = 9,
        CONSTRUCT_OP_SKIP = 10,
        CONSTRUCT_OP_FATAL_ERROR = 12
    };

    struct ConstructContext {
        FontInformation* mFontInfo;   // at 0x00: FINF data of the built font
        FontWidth* mLastWidth;        // at 0x04: tail of the CWDH chain
        FontCodeMap* mLastMap;        // at 0x08: tail of the CMAP chain
        u32 mOp;                      // at 0x0C: current ConstructOp
        BinaryBlockHeader mBlock;     // at 0x10: header of the current block
        u32 mStreamOffset;            // at 0x18: archive bytes consumed so far
        CachedStreamReader mReader;   // at 0x1C
        u32 field_0x38;               // at 0x38
        const char* mGlyphGroups;     // at 0x3C: names of the groups to load
        u16* mGlyphMap;               // at 0x40: 0xFFFF = sheet not loaded
        u8* mBufferStart;             // at 0x44
        u8* mBufferEnd;               // at 0x48
        u8* mBufferPos;               // at 0x4C
        u32 mNextOp;                  // at 0x50: op that follows copy/skip
        u32 mOpSize;                  // at 0x54: bytes left to copy/skip
        u32 mBlockCount;              // at 0x58
        u32 mBlockIndex;              // at 0x5C
        u16 mSheetIndex;              // at 0x60
        u16 mSheetCount;              // at 0x62
        u16 field_0x64;               // at 0x64

        u32 GetRemainBufferSize() const {
            return mBufferEnd - mBufferPos;
        }
    };

    struct FontGlyphGroupsAcs;

    static bool IncludeName(const char* pList, const char* pName);

    virtual bool HasGlyph(u16 ch) const; // at 0x54

    virtual CharWidths GetCharWidths(u16 ch) const; // at 0x4C

    u16 AdjustIndex(u16 index) const;

    static int RequestData(ConstructContext* pCtx, CachedStreamReader* pReader,
                           u32 size);

    static int ConstructOpCopy(ConstructContext* pCtx,
                               CachedStreamReader* pReader);

    static int ConstructOpSkip(ConstructContext* pCtx,
                               CachedStreamReader* pReader);

    static int ConstructOpAnalyzeFINF(ConstructContext* pCtx,
                                      CachedStreamReader* pReader);
    static int ConstructOpAnalyzeCMAP(ConstructContext* pCtx,
                                      CachedStreamReader* pReader);
    static int ConstructOpAnalyzeCWDH(ConstructContext* pCtx,
                                      CachedStreamReader* pReader);
    static int ConstructOpFatalError(ConstructContext* pCtx,
                                     CachedStreamReader* pReader);

    static int ConstructOpDispatch(ConstructContext* pCtx,
                                   CachedStreamReader* pReader);
    static int ConstructOpAnalyzeFileHeader(ConstructContext* pCtx,
                                            CachedStreamReader* pReader);
    static int ConstructOpAnalyzeTGLP(ConstructContext* pCtx,
                                      CachedStreamReader* pReader);

private:
    u16* mWidth; // at 0x1C
};

// Summary of the packed glyph-group tables laid out in the resource. The
// pointer fields are resource-relative addresses, the stride fields are the
// per-group sheet-mask strides in bytes (see GetRequireBufferSize).
struct ArchiveFontBase::FontGlyphGroupsAcs {
    const u8* field_0x0;   // at 0x00: resource base
    const u8* field_0x4;   // at 0x04: resource + 0x10 (info/block data)
    u32 field_0x8;         // at 0x08
    const u32* field_0xC;  // at 0x0C: B-group glyph size table
    const u32* field_0x10; // at 0x10: C-group glyph size table
    const u32* field_0x14; // at 0x14: D-group glyph size table
    const u8* field_0x18;  // at 0x18: B-group sheet mask table
    const u8* field_0x1C;  // at 0x1C: C-group sheet mask table
    const u8* field_0x20;  // at 0x20: D-group sheet mask table
    u32 field_0x24;        // at 0x24: B mask stride
    u32 field_0x28;        // at 0x28: C mask stride
    u32 field_0x2C;        // at 0x2C: D mask stride

    bool IsGlyphIncluded(int g, int b) const {
        u32 bitPos = b + g * field_0x24 * 8;
        u32 word = reinterpret_cast<const u32*>(field_0x18)[bitPos >> 5];
        return ((word << (bitPos & 31)) & 0x80000000u) != 0;
    }

    const GlyphGroupsBlock* GetBlock() const {
        return reinterpret_cast<const GlyphGroupsBlock*>(field_0x4);
    }

    const char* GetGroupName(int g) const {
        return static_cast<const char*>(ut::AddOffsetToPtr(
            field_0x0,
            reinterpret_cast<const GlyphGroupsBlock*>(field_0x4)
                ->nameIndices[g]));
    }

    FontGlyphGroupsAcs(const u8* p) {
        const GlyphGroupsBlock* pBlock =
            reinterpret_cast<const GlyphGroupsBlock*>(p + 0x10);
        field_0x0 = p;
        field_0x4 = p + 0x10;
        field_0x24 = ((pBlock->groupBCount + 31) / 32) * 4;
        field_0x28 = ((pBlock->groupCCount + 31) / 32) * 4;
        field_0x2C = ((pBlock->groupDCount + 31) / 32) * 4;

        u32 off1 = ut::RoundUp<u32>(0x10 + 0x16 + pBlock->glyphsPerGroup * 2, 4);
        u32 off2 = ut::RoundUp<u32>(off1 + pBlock->groupBCount * 4, 4);
        u32 off3 = ut::RoundUp<u32>(off2 + pBlock->groupCCount * 4, 4);
        u32 off4 = ut::RoundUp<u32>(off3 + pBlock->groupDCount * 4, 4);
        u32 off5 = ut::RoundUp<u32>(off4 + field_0x24 * pBlock->glyphsPerGroup, 4);
        u32 off6 = ut::RoundUp<u32>(off5 + field_0x28 * pBlock->glyphsPerGroup, 4);

        field_0xC = static_cast<const u32*>(ut::AddOffsetToPtr(p, off1));
        field_0x10 = static_cast<const u32*>(ut::AddOffsetToPtr(p, off2));
        field_0x14 = static_cast<const u32*>(ut::AddOffsetToPtr(p, off3));
        field_0x18 = static_cast<const u8*>(ut::AddOffsetToPtr(p, off4));
        field_0x1C = static_cast<const u8*>(ut::AddOffsetToPtr(p, off5));
        field_0x20 = static_cast<const u8*>(ut::AddOffsetToPtr(p, off6));
    }
};

} // namespace detail
} // namespace ut
} // namespace nw4r

#endif
