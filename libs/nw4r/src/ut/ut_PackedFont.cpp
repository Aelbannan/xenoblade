// nw4r::ut::PackedFont - packed archive font (streaming construction)
//
// The construct machinery builds the font object in place: while the archive
// is being streamed, the ConstructContext aliases the font object's memory
// (see ut_ArchiveFontBase.cpp). Class layout mirrors retail: Font base
// (vtable + CharStrmReader func), ResFontBase resource state, ArchiveFontBase
// width pointer, then the PackedFont buffer/link fields.

#include <harness_catalog.h>
#include <string.h>

#include <nw4r/ut/ut_PackedFont.h>
#include <nw4r/ut/ut_binaryFileFormat.h>
#include <nw4r/ut/ut_algorithm.h>

#include <revolution/GX.h>
#include <revolution/OS.h>
// CX stream decompression. revolution/CX.h pulls in CXUncompression.h, whose
// public header is missing its own API declarations in this tree (and is
// outside this session's writable scope), so declare them with C linkage
// here - they are genuine C-ABI SDK functions.
extern "C" {
u32 CXGetUncompressedSize(const u8* src);
void CXUncompressHuffman(const u8* src, u8* dst);
}


namespace nw4r {
namespace ut {

/******************************************************************************
 *
 * Constructor
 *
 ******************************************************************************/

// Retail ctor: base ArchiveFontBase ctor runs first (its own vptr store),
// then the first member zero lands BEFORE this class's vptr overwrite
// (lbl_eu_8056B084), then the remaining fields zero.
PackedFont::PackedFont() {
    field_0x28 = 0;
    field_0x2A = 0;
    field_0x2C = 0;
    field_0x30 = 0;
    field_0x34 = 0;
    field_0x38 = 0;
}

/******************************************************************************
 *
 * Construct
 *
 ******************************************************************************/

bool PackedFont::Construct(void* pBuffer, u32 bufferSize, const void* pArchive,
                           const char* pName) {
    // Total archive byte count to stream (BinaryFileHeader::fileSize). Read
    // first so it lands in a saved register like retail.
    u32 fileSize =
        static_cast<const BinaryFileHeader*>(pArchive)->fileSize;

    // Assignment order mirrors the retail store schedule; it also pins
    // MWCC's temp register allocation.
    ConstructContext ctx;
    ctx.mReader.Init();

    ctx.mGlyphGroups = pName;
    ctx.mGlyphMap = 0;
    ctx.mBufferStart = static_cast<u8*>(pBuffer);
    ctx.mBufferEnd = static_cast<u8*>(pBuffer) + bufferSize;
    ctx.mBufferPos = static_cast<u8*>(pBuffer);
    ctx.field_0x38 = ut::RoundDown<u32>(reinterpret_cast<u32>(ctx.mBufferEnd) - 0x220, 4);
    ctx.mNextOp = 0xE;
    ctx.mOpSize = 0;
    ctx.mBlockCount = 1;
    ctx.mBlockIndex = 0;
    ctx.mSheetIndex = 0;
    ctx.mSheetCount = 0;
    ctx.field_0x64 = 0;
    ctx.mStreamOffset = 0;
    ctx.mFontInfo = 0;
    ctx.mLastWidth = 0;
    ctx.mLastMap = 0;
    ctx.mOp = CONSTRUCT_OP_ANALYZE_FILE_HEADER;

    // StreamingConstruct returns an op status code; success is exactly 1.
    return StreamingConstruct(&ctx, pArchive, fileSize) == 1;
}

/******************************************************************************
 *
 * Destructor
 *
 ******************************************************************************/

// The compiler expands this into retail's shape: guard `this`, run the base
// class destructor, and free the storage when the deleting form asks for it.
PackedFont::~PackedFont() {}

/******************************************************************************
 *
 * Destroy
 *
 ******************************************************************************/

void* PackedFont::Destroy() {
    field_0x2A = 0;
    field_0x2C = 0;
    field_0x30 = 0;
    field_0x34 = 0;
    field_0x38 = 0;
    return RemoveResourceBuffer();
}

/******************************************************************************
 *
 * GetRequireBufferSize
 *
 ******************************************************************************/

u32 PackedFont::GetRequireBufferSize(const void* pResource, const char* pName,
                                     float scale) {
    if (!IsValidResource(pResource, 0x4000)) {
        return 0;
    }

    FontGlyphGroupsAcs groups(static_cast<const u8*>(pResource));
    int count;
    u32 base = CalcCopySize(groups, pName, &count);

    // Reserve space for `scale`-scaled glyph count (clamped to [1, B]) plus
    // the per-glyph tables. B and the sheet image size are re-read through
    // the groups struct (retail keeps only pName/groups live across call).
    const GlyphGroupsBlock* pBlock =
        groups.GetBlock();
    int glyphTotal = pBlock->groupBCount;
    u32 imageSize = pBlock->imageSize;
    int n = ut::Clamp<int>(static_cast<int>((f32)count * scale), 1, glyphTotal);

    u32 w = (u32)n;
    u32 offA = ((w + 1) * 4 + 3) & ~3;
    u32 offB = (glyphTotal * 4 + offA + 1) & ~1;
    u32 offC = (glyphTotal * 4 + offB + 1) & ~1;
    u32 offD = (w * 2 + offC + 31) & ~31;
    return base + ((imageSize * w + offD + 3) & ~3);
}

/******************************************************************************
 *
 * StreamingConstruct
 *
 ******************************************************************************/

// The streaming construct machine: the context holds the stream reader and the
// next op code; each ConstructOp* step either returns a status (1 = done,
// 2 = error, 3 = continue) or requests more data.
int PackedFont::StreamingConstruct(ConstructContext* pCtx, const void* pArchive,
                                   u32 size) {
    if (GetFontInfo() != 0) {
        // Already constructed: succeed if the stream was fully consumed.
        int result = 1;
        if (pCtx->mBlockIndex < pCtx->mBlockCount) {
            result = 2;
        }
        return result;
    }

    CachedStreamReader& reader = pCtx->mReader;
    CachedStreamReader* pReader = &reader;
    int status = 3;
    reader.Attach(pArchive, size);
    while (status == 3) {
        switch (pCtx->mOp) {
        case CONSTRUCT_OP_DISPATCH:
            status = ConstructOpDispatch(pCtx, pReader);
            break;
        case CONSTRUCT_OP_ANALYZE_FILE_HEADER:
            status = ConstructOpAnalyzeFileHeader(pCtx, pReader);
            break;
        case CONSTRUCT_OP_ANALYZE_GLGR:
            status = ConstructOpAnalyzeGLGRPacked(pCtx, pReader);
            break;
        case CONSTRUCT_OP_ANALYZE_FINF:
            status = ConstructOpAnalyzeFINF(pCtx, pReader);
            break;
        case CONSTRUCT_OP_ANALYZE_CMAP:
            status = ConstructOpAnalyzeCMAP(pCtx, pReader);
            break;
        case CONSTRUCT_OP_ANALYZE_CWDH:
            status = ConstructOpAnalyzeCWDH(pCtx, pReader);
            break;
        case CONSTRUCT_OP_COPY:
            status = ConstructOpCopy(pCtx, pReader);
            break;
        case CONSTRUCT_OP_SKIP:
            status = ConstructOpSkip(pCtx, pReader);
            break;
        case CONSTRUCT_OP_FATAL_ERROR:
            status = ConstructOpFatalError(pCtx, pReader);
            break;
        case CONSTRUCT_OP_ANALYZE_TGLP:
            status = ConstructOpAnalyzeTGLP(pCtx, pReader);
            break;
        case CONSTRUCT_OP_PREPARE_COPY_PACKED_SHEET:
            status = ConstructOpPrepairCopyPackedSheet(pCtx, pReader);
            // Signed compare: retail emits cmpwi here (int-typed check).
            if ((int)pCtx->mOp == CONSTRUCT_OP_COPY) {
                field_0x34[field_0x28] = pCtx->mBufferPos;
                field_0x28++;
            }
            break;
        case CONSTRUCT_OP_PREPARE_COPY_SHEET:
            pCtx->mOp = CONSTRUCT_OP_FATAL_ERROR;
            return 2;
        default:
            pCtx->mOp = CONSTRUCT_OP_FATAL_ERROR;
            return 2;
        }
    }

    // Construction finished: flush the built font image, install the resource
    // buffer and reset the per-glyph index tables.
    if (status == 1 && GetFontInfo() == 0) {
        DCFlushRange(pCtx->mBufferStart,
                     pCtx->mBufferEnd - pCtx->mBufferStart);
        SetResourceBuffer(pCtx->mBufferStart,
                          pCtx->mFontInfo,
                          pCtx->mGlyphMap);

        if (AdjustIndex(GetFontInfo()->alterCharIndex) == 0xFFFF) {
            GetFontInfo()->alterCharIndex = 0;
        }

        // Base pointers are NOT cached: retail reloads field_0x2C/0x30 every
        // iteration (sthx against a fresh lwz), so index the members directly.
        for (int i = 0; i < field_0x28; i++) {
            field_0x2C[i] = 0xFFFF;
        }
        for (int i = 0; i < field_0x2A; i++) {
            field_0x30[i] = 0xFFFF;
        }

        InitReaderFunc(GetEncoding());
    }
    return status;
}

inline int PackedFont::LoadSheet(int sheet) const {
    int slot = mSheetList.GetFront();
    int oldSheet = field_0x30[slot];
    u8* pImage = field_0x38 + slot * GetFontInfo()->pGlyph->sheetSize;
    const u8* pCompressed = field_0x34[sheet];

    if (oldSheet != 0xFFFF) {
        GXDrawDone();
        u16 oldSlot = field_0x2C[oldSheet];
        field_0x2C[oldSheet] = 0xFFFF;
        field_0x30[oldSlot] = 0xFFFF;
    }

    CXUncompressHuffman(pCompressed, pImage);
    field_0x2C[sheet] = slot;
    field_0x30[slot] = (u16)sheet;
    GXInvalidateTexAll();
    DCFlushRange(pImage, CXGetUncompressedSize(pCompressed));
    return slot;
}

/******************************************************************************
 *
 * GetGlyph
 *
 ******************************************************************************/

void PackedFont::GetGlyph(Glyph* pGlyph, u16 charCode) const {
    // Resolve the char code to a packed glyph index; if the sheet it maps to
    // is not resident yet, fall back to the alternate char's index.
    u16 index = GetGlyphIndex(charCode);
    u16 adjusted = AdjustIndex(index);
    if (adjusted == 0xFFFF) {
        index = GetFontInfo()->alterCharIndex;
        adjusted = AdjustIndex(index);
    }

    int slot = field_0x2C[adjusted /
        (GetFontInfo()->pGlyph->sheetRow * GetFontInfo()->pGlyph->sheetLine)];
    if (slot == 0xFFFF) {
        slot = LoadSheet(adjusted /
            (GetFontInfo()->pGlyph->sheetRow * GetFontInfo()->pGlyph->sheetLine));
    }

    // Rotate the consumed slot to the tail of the sheet list (round-robin).
    mSheetList.MoveToTail(slot);

    MakeGlyph(pGlyph, index, slot);
}

/******************************************************************************
 *
 * CalcCopySize
 *
 ******************************************************************************/

u32 PackedFont::CalcCopySize(const FontGlyphGroupsAcs& rGroups,
                             const char* pName, int* pResult) {
    u32 size1 = 0;
    u32 size2 = 0;
    u32 size3 = 0;
    u32 count = 0;
    for (int word = 0; word * 32 < rGroups.GetBlock()->groupBCount; word++) {
        int g = word * 32;
        u32 mask = 0;
        for (int i = 0; i < rGroups.GetBlock()->glyphsPerGroup; i++) {
            const char* pSheet = rGroups.GetGroupName(i);
            if (*pName == 0 || IncludeName(pName, pSheet)) {
                mask |= reinterpret_cast<const u32*>(rGroups.field_0x18)[(i * rGroups.field_0x24 >> 2) + word];
            }
        }
        for (int b = 0; b < 32; b++) {
            if ((mask << b) & 0x80000000u) {
                count++;
                size1 += rGroups.field_0xC[g + b];
            }
        }
    }

    for (int word = 0; word * 32 < rGroups.GetBlock()->groupCCount; word++) {
        int g = word * 32;
        u32 mask = 0;
        for (int i = 0; i < rGroups.GetBlock()->glyphsPerGroup; i++) {
            const char* pSheet = rGroups.GetGroupName(i);
            if (*pName == 0 || IncludeName(pName, pSheet)) {
                mask |= reinterpret_cast<const u32*>(rGroups.field_0x1C)[(i * rGroups.field_0x28 >> 2) + word];
            }
        }
        for (int b = 0; b < 32; b++) {
            if ((mask << b) & 0x80000000u) {
                size2 += rGroups.field_0x10[g + b] - 8;
            }
        }
    }

    for (int word = 0; word * 32 < rGroups.GetBlock()->groupDCount; word++) {
        int g = word * 32;
        u32 mask = 0;
        for (int i = 0; i < rGroups.GetBlock()->glyphsPerGroup; i++) {
            const char* pSheet = rGroups.GetGroupName(i);
            if (*pName == 0 || IncludeName(pName, pSheet)) {
                mask |= reinterpret_cast<const u32*>(rGroups.field_0x20)[(i * rGroups.field_0x2C >> 2) + word];
            }
        }
        for (int b = 0; b < 32; b++) {
            if ((mask << b) & 0x80000000u) {
                size3 += rGroups.field_0x14[g + b] - 8;
            }
        }
    }

    if (pResult != 0) {
        *pResult = (int)count;
    }

    u32 total = (size2 + size1);
    total = size3 + total + 0x40;
    u32 min = (rGroups.GetBlock()->size + 0x10) * 2;
    return total < min ? min : total;
}

/******************************************************************************
 *
 * AssignMemory
 *
 ******************************************************************************/

u8* PackedFont::AssignMemory(u8* pBuffer, u32 bufferSize, u32 sheetNum,
                             u32 glyphNum, u32 imageSize) {
    // Layout of the assigned buffer (all offsets rounded up to 2/4/32):
    //   [0]        linked list of sheets (4 bytes each, u16 next + u16 prev)
    //   offA       sheet map (2 bytes per sheetNum entry)
    //   offB       glyph table
    //   offC       per-glyph 4-byte entries
    //   offImage   sheet image data
    u32 offA = (sheetNum * 2 + 1) & ~1u;
    u32 offB = (glyphNum * 2 + 1) & ~1u;
    u32 offC = (glyphNum * 4 + 3) & ~3u;

    // Unsigned wrap check: underflow means the buffer cannot even hold the
    // fixed tables.
    u32 remaining = bufferSize - offA - offB - offC;
    remaining -= 4;
    if (remaining > bufferSize) {
        return NULL;
    }

    // In-place divide keeps the quotient in the dividend's register.
    remaining /= imageSize + 6;
    int count = remaining;
    mSheetList.field_0x6 = 0;
    mSheetList.mBuffer = reinterpret_cast<SheetLink*>(pBuffer);
    mSheetList.mSheetCount = (u16)count;

    u32 count2 = count * 2;
    u32 offList = ((count + 1) * 4 + 1) & ~1u;
    u32 offMap = (offList + offA + 1) & ~1u;
    u32 offGlyphTable = (offMap + offB + 1) & ~1u;
    u32 offGlyph = (offGlyphTable + count2 + 3) & ~3u;
    // Reuses the rounded offC, not raw glyphNum*4 (matches retail reg reuse).
    u32 offImage = (offGlyph + offC + 31) & ~31u;

    // Doubly-linked sheet chain: entry i points to i+1 (last entry terminates
    // with 0) and back to i-1 (first entry wraps to `count`).
    for (int i = 0; i < count; i++) {
        SheetLink& node = mSheetList.mBuffer[i];
        node.next = (u16)(i + 1);
        node.prev = (u16)(i <= 0 ? count : i - 1);
    }

    // Terminate the chain head/tail and install the layout pointers.
    SheetLink* pEntry = &mSheetList.mBuffer[mSheetList.mSheetCount];
    pEntry->next = 0;
    pEntry->prev = (u16)(count - 1);
    field_0x28 = 0;
    field_0x2A = (u16)count;
    field_0x2C = reinterpret_cast<u16*>(pBuffer + offMap);
    field_0x30 = reinterpret_cast<u16*>(pBuffer + offGlyphTable);
    field_0x34 = reinterpret_cast<u8**>(pBuffer + offGlyph);
    field_0x38 = pBuffer + offImage;

    return pBuffer + offList;
}

/******************************************************************************
 *
 * MakeGlyph
 *
 ******************************************************************************/

void PackedFont::MakeGlyph(Glyph* pGlyph, u16 charCode, int charIndex) const {
    const FontTextureGlyph* pSheet = GetFontInfo()->pGlyph;

    u32 cellsInSheet = pSheet->sheetRow * pSheet->sheetLine;
    u32 cell = charCode % cellsInSheet;

    u32 col = cell % pSheet->sheetRow;
    u32 row = cell / pSheet->sheetRow;

    u32 cellX = col * (pSheet->cellWidth + 1);
    u32 cellY = row * (pSheet->cellHeight + 1);

    pGlyph->pTexture = field_0x38 + charIndex * pSheet->sheetSize;

    pGlyph->widths = GetCharWidthsFromIndex(charCode);
    pGlyph->height = pSheet->cellHeight;
    pGlyph->texFormat = static_cast<GXTexFmt>(pSheet->sheetFormat);
    pGlyph->texWidth = pSheet->sheetWidth;
    pGlyph->texHeight = pSheet->sheetHeight;
    pGlyph->cellX = cellX + 1;
    pGlyph->cellY = cellY + 1;
}

/******************************************************************************
 *
 * ConstructOpAnalyzeGLGRPacked
 *
 ******************************************************************************/

// GLGR block analysis for packed fonts: validates the block, builds the
// glyph-group summary, marks the glyphs belonging to included sheets, then
// AssignMemory lays out the resident glyph map and sheet images.
int PackedFont::ConstructOpAnalyzeGLGRPacked(ConstructContext* pCtx,
                                             CachedStreamReader* pReader) {
    u32 blockEnd;
    u32 blockSize = pCtx->mBlock.size;
    u32 need = blockSize - 8;
    u32 totalSize = blockSize + 0x10;

    if (*reinterpret_cast<const u32*>(pCtx->mBufferPos) !=
        0x52464E41 /* 'RFNA' */) {
        return 2;
    }

    if (pReader->GetRemain() < need) {
        return RequestData(pCtx, pReader, need);
    }

    if (pCtx->GetRemainBufferSize() < totalSize) {
        return 2;
    }

    const u8* pCursor = pCtx->mBufferPos;
    u8* pBlockRaw = const_cast<u8*>(pCursor + 0x10);
    blockEnd = reinterpret_cast<u32>(pBlockRaw) + pCtx->mBlock.size;

    memcpy(pBlockRaw, &pCtx->mBlock.kind, 8);
    pReader->CopyTo(pBlockRaw + 8, need);
    if (!IsValidResource(pCursor, totalSize)) {
        return 2;
    }

    u32 avail = pCtx->GetRemainBufferSize();
    u32 bufferEnd = (u32)pCursor + avail;
    u32 imageSize;
    u32 count = 0;

    FontGlyphGroupsAcs groups(pCursor);
    const GlyphGroupsBlock* pBlock =
        groups.GetBlock();

    // Room for the block plus the resident glyph map?
    u16 mapCount = pBlock->groupBCount;
    u16 extra = pBlock->field_0xC;
    u32 mapSkip = *reinterpret_cast<const u16*>(pCursor + 0xE);
    imageSize =
        groups.GetBlock()->imageSize;
    u32 mapBytes = (mapCount * 2 + 3) & ~3u;
    u16* pGlyphMap = reinterpret_cast<u16*>((bufferEnd - mapBytes) & ~1u);
    if (avail < mapBytes + (blockEnd - reinterpret_cast<u32>(pCursor))) {
        return 2;
    }
    for (int i = 0; i < mapCount; i++) {
        pGlyphMap[i] = 0;
    }

    // Mark every glyph whose sheet is included by name.
    for (int g = 0;
         g < groups.GetBlock()->glyphsPerGroup;
         g++) {
        const char* pSheet = groups.GetGroupName(g);
        if (*pCtx->mGlyphGroups != 0 &&
            !IncludeName(pCtx->mGlyphGroups,
                         pSheet)) {
            continue;
        }
        for (int b = 0; b < mapCount; b++) {
            if (groups.IsGlyphIncluded(g, b)) {
                pGlyphMap[b] = 1;
            }
        }
    }

    // Assign sequential indices to the used glyphs; unused runs are skipped
    // by the extra count stored in the resource.
    u32 nextIndex = 0;
    for (int i = 0; i < mapCount; i++) {
        if (pGlyphMap[i] == 1) {
            pGlyphMap[i] = nextIndex;
            count++;
        } else {
            pGlyphMap[i] = 0xFFFF;
            nextIndex += groups.GetBlock()->field_0xC;
        }
    }

    u32 copySize = CalcCopySize(
        groups, pCtx->mGlyphGroups, NULL);
    u32 remain = (avail - copySize) & ~3u;
    if (copySize >= avail) {
        return 2;
    }

    u8* pAssigned =
        AssignMemory(const_cast<u8*>(pCursor), remain, mapCount, count,
                     imageSize);
    if (pAssigned == 0) {
        return 2;
    }

    memmove(pAssigned, pGlyphMap, (((s32)((u32)mapCount * 2)) / 2) * 2);

    pCtx->mGlyphMap = reinterpret_cast<u16*>(pAssigned);
    pCtx->mSheetCount = mapCount;
    pCtx->field_0x64 = extra;
    pCtx->mBlockCount = mapSkip;
    pCtx->mBufferPos += remain;
    pCtx->mOp = CONSTRUCT_OP_DISPATCH;
    return 3;
}

/******************************************************************************
 *
 * ConstructOpPrepairCopyPackedSheet
 *
 ******************************************************************************/

int PackedFont::ConstructOpPrepairCopyPackedSheet(
    ConstructContext* pCtx, CachedStreamReader* pReader) {
    if (pCtx->mSheetIndex >= pCtx->mSheetCount) {
        pCtx->mOp = CONSTRUCT_OP_DISPATCH;
        return 3;
    }

    if (pReader->GetRemain() < 4) {
        return RequestData(pCtx, pReader, 4);
    }

    u32 data;
    pReader->CopyTo(&data, 4);

    // Materialize a register copy: 'data' is stack-resident because its
    // address escapes to CopyTo, so every direct use would reload from
    // memory after the ctx stores below.
    u32 needed = data;

    // The next sheet's code-map entry decides how its image data is stored:
    // 0xFFFF means "not copied" (the sheet data stays in the archive).
    if (pCtx->mGlyphMap[pCtx->mSheetIndex] != 0xFFFF) {
        if (pCtx->GetRemainBufferSize() < needed) {
            return 2;
        }
        pCtx->mOpSize = needed;
        pCtx->mOp = CONSTRUCT_OP_COPY;
        pCtx->mNextOp = CONSTRUCT_OP_PREPARE_COPY_PACKED_SHEET;
    } else {
        pCtx->mOpSize = needed;
        pCtx->mOp = CONSTRUCT_OP_SKIP;
        pCtx->mNextOp = CONSTRUCT_OP_PREPARE_COPY_PACKED_SHEET;
    }

    pCtx->mSheetIndex++;
    return 3;
}

} // namespace ut
} // namespace nw4r
