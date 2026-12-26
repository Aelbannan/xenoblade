#ifndef NW4R_UT_ARCHIVE_FONT_BASE_H
#define NW4R_UT_ARCHIVE_FONT_BASE_H
#include <nw4r/types_nw4r.h>
#include <string.h>

#include <nw4r/ut/ut_ResFontBase.h>
#include <nw4r/ut/ut_algorithm.h>
#include <nw4r/ut/ut_binaryFileFormat.h>

namespace nw4r {
namespace ut {

// Body of the 'GLGR' block of an archive font. The name offsets are followed
// by three size tables (sheets, CWDH blocks, CMAP blocks) and three flag
// tables with one bit per item and group; FontGlyphGroupsAcs finds them.
struct FontGlyphGroups {
    BinaryBlockHeader header; // at 0x0
    u32 sheetSize;            // at 0x8
    u16 glyphsPerSheet;       // at 0xC
    u16 numSet;               // at 0xE
    u16 numSheet;             // at 0x10
    u16 numCWDH;              // at 0x12
    u16 numCMAP;              // at 0x14
    u16 nameOffsets[];        // at 0x16
};

namespace detail {

/******************************************************************************
 *
 * ArchiveFontBase
 *
 ******************************************************************************/
class ArchiveFontBase : public ResFontBase {
public:
    class CachedStreamReader;
    struct ConstructContext;
    struct FontGlyphGroupsAcs;

public:
    ArchiveFontBase();
    virtual ~ArchiveFontBase(); // at 0x8

    virtual CharWidths GetCharWidths(u16 ch) const; // at 0x4C
    virtual bool HasGlyph(u16 ch) const;            // at 0x54

protected:
    // Result of one construct operation
    enum ConstructResult {
        CONSTRUCT_MORE_DATA,
        CONSTRUCT_FINISH,
        CONSTRUCT_ERROR,
        CONSTRUCT_CONTINUE
    };

    // Next operation of the streaming construction
    enum ConstructOp {
        CONSTRUCT_OP_DISPATCH,
        CONSTRUCT_OP_ANALYZE_FILE_HEADER,
        CONSTRUCT_OP_ANALYZE_GLGR,
        CONSTRUCT_OP_ANALYZE_FINF,
        CONSTRUCT_OP_ANALYZE_CMAP,
        CONSTRUCT_OP_ANALYZE_CWDH,
        CONSTRUCT_OP_ANALYZE_TGLP,
        CONSTRUCT_OP_PREPAIR_COPY_SHEET,
        CONSTRUCT_OP_PREPAIR_COPY_PACKED_SHEET,
        CONSTRUCT_OP_COPY,
        CONSTRUCT_OP_SKIP,
        CONSTRUCT_OP_11,
        CONSTRUCT_OP_FATAL_ERROR,
        CONSTRUCT_OP_13,
        CONSTRUCT_OP_NONE
    };

protected:
    static const u16 SHEET_NOT_LOADED = 0xFFFF;

    static bool IncludeName(const char* pList, const char* pName);
    static bool IsValidResource(const void* pResource, u32 size);

    static int RequestData(ConstructContext* pCtx, CachedStreamReader* pReader,
                           u32 size);

    static int ConstructOpDispatch(ConstructContext* pCtx,
                                   CachedStreamReader* pReader);
    static int ConstructOpAnalyzeFileHeader(ConstructContext* pCtx,
                                            CachedStreamReader* pReader);
    static int ConstructOpAnalyzeFINF(ConstructContext* pCtx,
                                      CachedStreamReader* pReader);
    static int ConstructOpAnalyzeCMAP(ConstructContext* pCtx,
                                      CachedStreamReader* pReader);
    static int ConstructOpAnalyzeCWDH(ConstructContext* pCtx,
                                      CachedStreamReader* pReader);
    static int ConstructOpAnalyzeTGLP(ConstructContext* pCtx,
                                      CachedStreamReader* pReader);
    static int ConstructOpCopy(ConstructContext* pCtx,
                               CachedStreamReader* pReader);
    static int ConstructOpSkip(ConstructContext* pCtx,
                               CachedStreamReader* pReader);
    static int ConstructOpFatalError(ConstructContext* pCtx,
                                     CachedStreamReader* pReader);

    void SetResourceBuffer(void* pBuffer, FontInformation* pInfo,
                           u16* pAdjustTable);
    void* RemoveResourceBuffer();

    u16 AdjustIndex(u16 index) const;

private:
    // Per sheet: number to subtract from a glyph index to skip the sheets that
    // were not loaded, SHEET_NOT_LOADED if the sheet itself was not loaded
    u16* mAdjustTable; // at 0x1C
};

/******************************************************************************
 *
 * CachedStreamReader
 *
 ******************************************************************************/
// Reads the archive in pieces. Bytes left over from the previous piece are
// kept in the font buffer and are read before the current stream.
class ArchiveFontBase::CachedStreamReader {
public:
    void Init();
    void Attach(const void* pStream, u32 size);

    u32 GetRemain() const;
    // Number of bytes read since the last Attach
    u32 GetOffset() const {
        return (mStreamPos - mStreamBegin) + (mBufferPos - mBufferBegin);
    }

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

    // Reads one structure
    template <typename T> void Read(T* pDst) {
        CopyTo(pDst, sizeof(T));
    }

    int RequestData(ConstructContext* pCtx, u32 size);

private:
    friend class ArchiveFontBase;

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

    const u8* mStreamBegin; // at 0x0
    const u8* mStreamPos;   // at 0x4
    const u8* mStreamEnd;   // at 0x8
    u8* mBufferBegin;       // at 0xC
    u8* mBufferPos;         // at 0x10
    u8* mBufferEnd;         // at 0x14
    u32 mRequestSize;       // at 0x18
};

/******************************************************************************
 *
 * ConstructContext
 *
 ******************************************************************************/
struct ArchiveFontBase::ConstructContext {
    FontInformation* pFontInfo;    // at 0x0
    FontWidth* pPrevWidth;         // at 0x4
    FontCodeMap* pPrevMap;         // at 0x8
    ConstructOp op;                // at 0xC
    BinaryBlockHeader blockHeader; // at 0x10
    u32 streamOffset;              // at 0x18
    CachedStreamReader reader;     // at 0x1C
    u8* pStreamBuffer;             // at 0x38
    const char* pName;             // at 0x3C
    u16* pAdjustTable;             // at 0x40
    u8* pBufferBegin;              // at 0x44
    u8* pBufferEnd;                // at 0x48
    u8* pBufferPos;                // at 0x4C
    ConstructOp nextOp;            // at 0x50
    u32 opSize;                    // at 0x54
    u32 numBlock;                  // at 0x58
    u32 blockIndex;                // at 0x5C
    u16 sheetIndex;                // at 0x60
    u16 numSheet;                  // at 0x62
    u16 glyphsPerSheet;            // at 0x64

    void Init(void* pBuffer, u32 bufferSize, const char* pSetNames) {
        reader.Init();
        pName = pSetNames;
        pAdjustTable = NULL;
        pBufferBegin = static_cast<u8*>(pBuffer);
        pBufferEnd = static_cast<u8*>(pBuffer) + bufferSize;
        pBufferPos = static_cast<u8*>(pBuffer);
        pStreamBuffer = static_cast<u8*>(ut::RoundDown(pBufferEnd - 0x220, 4));
        nextOp = CONSTRUCT_OP_NONE;
        opSize = 0;
        numBlock = 1;
        blockIndex = 0;
        sheetIndex = 0;
        numSheet = 0;
        glyphsPerSheet = 0;
        streamOffset = 0;
        pFontInfo = NULL;
        pPrevWidth = NULL;
        pPrevMap = NULL;
        op = CONSTRUCT_OP_ANALYZE_FILE_HEADER;
    }

    u8* GetBufferPos() {
        return pBufferPos;
    }

    u32 GetRemainBufferSize() const {
        return pBufferEnd - pBufferPos;
    }
};

/******************************************************************************
 *
 * FontGlyphGroupsAcs
 *
 ******************************************************************************/
// Finds the tables of a 'GLGR' block; `p` is the start of the archive.
struct ArchiveFontBase::FontGlyphGroupsAcs {
    const u8* pArchive;             // at 0x0
    const FontGlyphGroups* pGroups; // at 0x4
    u32 field_0x8;                  // at 0x8
    const u32* pSizeSheets;         // at 0xC
    const u32* pSizeCWDH;           // at 0x10
    const u32* pSizeCMAP;           // at 0x14
    const u32* pUseSheets;          // at 0x18
    const u32* pUseCWDH;            // at 0x1C
    const u32* pUseCMAP;            // at 0x20
    u32 useSheetsStride;            // at 0x24
    u32 useCWDHStride;              // at 0x28
    u32 useCMAPStride;              // at 0x2C

    explicit FontGlyphGroupsAcs(const u8* p) {
        const FontGlyphGroups* pBlock = reinterpret_cast<const FontGlyphGroups*>(
            p + sizeof(BinaryFileHeader));

        pArchive = p;
        pGroups = pBlock;
        useSheetsStride = ((pBlock->numSheet + 31) / 32) * sizeof(u32);
        useCWDHStride = ((pBlock->numCWDH + 31) / 32) * sizeof(u32);
        useCMAPStride = ((pBlock->numCMAP + 31) / 32) * sizeof(u32);

        u32 offSizeSheets = ut::RoundUp<u32>(
            sizeof(BinaryFileHeader) + 0x16 + pBlock->numSet * sizeof(u16), 4);
        u32 offSizeCWDH =
            ut::RoundUp<u32>(offSizeSheets + pBlock->numSheet * sizeof(u32), 4);
        u32 offSizeCMAP =
            ut::RoundUp<u32>(offSizeCWDH + pBlock->numCWDH * sizeof(u32), 4);
        u32 offUseSheets =
            ut::RoundUp<u32>(offSizeCMAP + pBlock->numCMAP * sizeof(u32), 4);
        u32 offUseCWDH =
            ut::RoundUp<u32>(offUseSheets + useSheetsStride * pBlock->numSet, 4);
        u32 offUseCMAP =
            ut::RoundUp<u32>(offUseCWDH + useCWDHStride * pBlock->numSet, 4);

        pSizeSheets =
            static_cast<const u32*>(ut::AddOffsetToPtr(p, offSizeSheets));
        pSizeCWDH = static_cast<const u32*>(ut::AddOffsetToPtr(p, offSizeCWDH));
        pSizeCMAP = static_cast<const u32*>(ut::AddOffsetToPtr(p, offSizeCMAP));
        pUseSheets =
            static_cast<const u32*>(ut::AddOffsetToPtr(p, offUseSheets));
        pUseCWDH = static_cast<const u32*>(ut::AddOffsetToPtr(p, offUseCWDH));
        pUseCMAP = static_cast<const u32*>(ut::AddOffsetToPtr(p, offUseCMAP));
    }

    u32 GetSheetSize() const {
        return pGroups->sheetSize;
    }

    const char* GetSetName(int set) const {
        return static_cast<const char*>(
            ut::AddOffsetToPtr(pArchive, pGroups->nameOffsets[set]));
    }

    bool IsUseSheet(int set, int sheet) const {
        u32 bit = sheet + set * useSheetsStride * 8;
        return ((pUseSheets[bit >> 5] << (bit & 31)) & 0x80000000) != 0;
    }
};

} // namespace detail
} // namespace ut
} // namespace nw4r

#endif
