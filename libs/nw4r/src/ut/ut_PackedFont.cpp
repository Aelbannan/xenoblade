// nw4r::ut::PackedFont - archive font with compressed sheets.

#include <harness_catalog.h>
#include <string.h>

#include <nw4r/ut/ut_PackedFont.h>
#include <nw4r/ut/ut_algorithm.h>
#include <nw4r/ut/ut_binaryFileFormat.h>

#include <revolution/CX.h>
#include <revolution/GX.h>
#include <revolution/OS.h>

namespace nw4r {
namespace ut {

/******************************************************************************
 *
 * Constructor / destructor
 *
 ******************************************************************************/

PackedFont::PackedFont() {
    mNumLoaded = 0;
    mNumSlot = 0;
    mSheetToSlot = NULL;
    mSlotToSheet = NULL;
    mPackedSheets = NULL;
    mSlotImages = NULL;
}

PackedFont::~PackedFont() {}

/******************************************************************************
 *
 * Construction
 *
 ******************************************************************************/

// Buffer size for the parts of the font named in `pName`; `cacheRate` is the
// share of the sheets that can be expanded at the same time.
u32 PackedFont::GetRequireBufferSize(const void* pResource, const char* pName,
                                     f32 cacheRate) {
    if (!IsValidResource(pResource, 0x4000)) {
        return 0;
    }

    FontGlyphGroupsAcs groups(static_cast<const u8*>(pResource));
    int numUsed;
    u32 copySize = CalcCopySize(groups, pName, &numUsed);

    int numSheet = groups.pGroups->numSheet;
    u32 sheetSize = groups.pGroups->sheetSize;
    u32 numSlot =
        ut::Clamp<int>(static_cast<int>(numUsed * cacheRate), 1, numSheet);

    u32 offset = ut::RoundUp<u32>((numSlot + 1) * sizeof(SheetLink), 4);
    offset = ut::RoundUp<u32>(offset + numSheet * 4, 2);
    offset = ut::RoundUp<u32>(offset + numSheet * 4, 2);
    offset = ut::RoundUp<u32>(offset + numSlot * sizeof(u16), 32);
    return copySize + ut::RoundUp<u32>(offset + sheetSize * numSlot, 4);
}

int PackedFont::StreamingConstruct(ConstructContext* pCtx, const void* pStream,
                                   u32 size) {
    if (GetFontInfo() != NULL) {
        return pCtx->blockIndex < pCtx->numBlock ? CONSTRUCT_ERROR
                                                 : CONSTRUCT_FINISH;
    }

    CachedStreamReader& rReader = pCtx->reader;
    CachedStreamReader* pReader = &rReader;
    int result = CONSTRUCT_CONTINUE;

    rReader.Attach(pStream, size);
    while (result == CONSTRUCT_CONTINUE) {
        switch (pCtx->op) {
        case CONSTRUCT_OP_DISPATCH:
            result = ConstructOpDispatch(pCtx, pReader);
            break;
        case CONSTRUCT_OP_ANALYZE_FILE_HEADER:
            result = ConstructOpAnalyzeFileHeader(pCtx, pReader);
            break;
        case CONSTRUCT_OP_ANALYZE_GLGR:
            result = ConstructOpAnalyzeGLGRPacked(pCtx, pReader);
            break;
        case CONSTRUCT_OP_ANALYZE_FINF:
            result = ConstructOpAnalyzeFINF(pCtx, pReader);
            break;
        case CONSTRUCT_OP_ANALYZE_CMAP:
            result = ConstructOpAnalyzeCMAP(pCtx, pReader);
            break;
        case CONSTRUCT_OP_ANALYZE_CWDH:
            result = ConstructOpAnalyzeCWDH(pCtx, pReader);
            break;
        case CONSTRUCT_OP_COPY:
            result = ConstructOpCopy(pCtx, pReader);
            break;
        case CONSTRUCT_OP_SKIP:
            result = ConstructOpSkip(pCtx, pReader);
            break;
        case CONSTRUCT_OP_FATAL_ERROR:
            result = ConstructOpFatalError(pCtx, pReader);
            break;
        case CONSTRUCT_OP_ANALYZE_TGLP:
            result = ConstructOpAnalyzeTGLP(pCtx, pReader);
            break;
        case CONSTRUCT_OP_PREPAIR_COPY_PACKED_SHEET:
            result = ConstructOpPrepairCopyPackedSheet(pCtx, pReader);
            if (pCtx->op == CONSTRUCT_OP_COPY) {
                mPackedSheets[mNumLoaded] = pCtx->pBufferPos;
                mNumLoaded++;
            }
            break;
        case CONSTRUCT_OP_PREPAIR_COPY_SHEET:
            pCtx->op = CONSTRUCT_OP_FATAL_ERROR;
            return CONSTRUCT_ERROR;
        default:
            pCtx->op = CONSTRUCT_OP_FATAL_ERROR;
            return CONSTRUCT_ERROR;
        }
    }

    if (result == CONSTRUCT_FINISH && GetFontInfo() == NULL) {
        DCFlushRange(pCtx->pBufferBegin, pCtx->pBufferEnd - pCtx->pBufferBegin);
        SetResourceBuffer(pCtx->pBufferBegin, pCtx->pFontInfo,
                          pCtx->pAdjustTable);

        if (AdjustIndex(GetFontInfo()->alterCharIndex) == GLYPH_INDEX_NOT_FOUND) {
            GetFontInfo()->alterCharIndex = 0;
        }

        for (int i = 0; i < mNumLoaded; i++) {
            mSheetToSlot[i] = SHEET_NOT_LOADED;
        }
        for (int i = 0; i < mNumSlot; i++) {
            mSlotToSheet[i] = SHEET_NOT_LOADED;
        }

        InitReaderFunc(GetEncoding());
    }
    return result;
}

bool PackedFont::Construct(void* pBuffer, u32 bufferSize, const void* pArchive,
                           const char* pName) {
    u32 fileSize = static_cast<const BinaryFileHeader*>(pArchive)->fileSize;

    ConstructContext ctx;
    ctx.Init(pBuffer, bufferSize, pName);

    return StreamingConstruct(&ctx, pArchive, fileSize) == CONSTRUCT_FINISH;
}

void* PackedFont::Destroy() {
    mNumSlot = 0;
    mSheetToSlot = NULL;
    mSlotToSheet = NULL;
    mPackedSheets = NULL;
    mSlotImages = NULL;
    return RemoveResourceBuffer();
}

/******************************************************************************
 *
 * Glyphs
 *
 ******************************************************************************/

inline int PackedFont::LoadSheet(int sheet) const {
    int slot = mSheetList.GetFront();
    int oldSheet = mSlotToSheet[slot];
    u8* pImage = mSlotImages + slot * GetFontInfo()->pGlyph->sheetSize;
    const u8* pPacked = mPackedSheets[sheet];

    if (oldSheet != SHEET_NOT_LOADED) {
        GXDrawDone();
        u16 oldSlot = mSheetToSlot[oldSheet];
        mSheetToSlot[oldSheet] = SHEET_NOT_LOADED;
        mSlotToSheet[oldSlot] = SHEET_NOT_LOADED;
    }

    CXUncompressHuffman(pPacked, pImage);
    mSheetToSlot[sheet] = slot;
    mSlotToSheet[slot] = sheet;
    GXInvalidateTexAll();
    DCFlushRange(pImage, CXGetUncompressedSize(pPacked));
    return slot;
}

// Slot with the expanded sheet; it becomes the last one to be replaced.
inline void PackedFont::GetSheetSlot(int* pSlot, int sheet) const {
    *pSlot = mSheetToSlot[sheet];
    if (*pSlot == SHEET_NOT_LOADED) {
        *pSlot = LoadSheet(sheet);
    }
    mSheetList.MoveToBack(*pSlot);
}

void PackedFont::GetGlyph(Glyph* pGlyph, u16 ch) const {
    u16 index = GetGlyphIndex(ch);
    u16 adjusted = AdjustIndex(index);
    if (adjusted == GLYPH_INDEX_NOT_FOUND) {
        index = GetFontInfo()->alterCharIndex;
        adjusted = AdjustIndex(index);
    }

    const FontTextureGlyph* pTexGlyph = GetFontInfo()->pGlyph;
    int slot;
    GetSheetSlot(&slot, adjusted / (pTexGlyph->sheetRow *
                                    pTexGlyph->sheetLine));
    MakeGlyph(pGlyph, index, slot);
}

/******************************************************************************
 *
 * Buffer layout
 *
 ******************************************************************************/

// Size of the parts that stay in the buffer: compressed sheets, CWDH and CMAP
// blocks used by any of the sets in `pName`
u32 PackedFont::CalcCopySize(const FontGlyphGroupsAcs& rGroups,
                             const char* pName, int* pNumSheet) {
    u32 sizeSheets = 0;
    u32 sizeCWDH = 0;
    u32 sizeCMAP = 0;
    u32 numSheet = 0;

    for (int i = 0; i * 32 < rGroups.pGroups->numSheet; i++) {
        u32 use = 0;
        for (int set = 0; set < rGroups.pGroups->numSet; set++) {
            const char* pSetName = rGroups.GetSetName(set);
            if (*pName == '\0' || IncludeName(pName, pSetName)) {
                use |= rGroups.pUseSheets[(set * rGroups.useSheetsStride >> 2) + i];
            }
        }
        for (int bit = 0; bit < 32; bit++) {
            if ((use << bit) & 0x80000000) {
                numSheet++;
                sizeSheets += rGroups.pSizeSheets[i * 32 + bit];
            }
        }
    }

    for (int i = 0; i * 32 < rGroups.pGroups->numCWDH; i++) {
        u32 use = 0;
        for (int set = 0; set < rGroups.pGroups->numSet; set++) {
            const char* pSetName = rGroups.GetSetName(set);
            if (*pName == '\0' || IncludeName(pName, pSetName)) {
                use |= rGroups.pUseCWDH[(set * rGroups.useCWDHStride >> 2) + i];
            }
        }
        for (int bit = 0; bit < 32; bit++) {
            if ((use << bit) & 0x80000000) {
                sizeCWDH += rGroups.pSizeCWDH[i * 32 + bit] - sizeof(BinaryBlockHeader);
            }
        }
    }

    for (int i = 0; i * 32 < rGroups.pGroups->numCMAP; i++) {
        u32 use = 0;
        for (int set = 0; set < rGroups.pGroups->numSet; set++) {
            const char* pSetName = rGroups.GetSetName(set);
            if (*pName == '\0' || IncludeName(pName, pSetName)) {
                use |= rGroups.pUseCMAP[(set * rGroups.useCMAPStride >> 2) + i];
            }
        }
        for (int bit = 0; bit < 32; bit++) {
            if ((use << bit) & 0x80000000) {
                sizeCMAP += rGroups.pSizeCMAP[i * 32 + bit] - sizeof(BinaryBlockHeader);
            }
        }
    }

    if (pNumSheet != NULL) {
        *pNumSheet = numSheet;
    }

    u32 size = sizeCMAP + (sizeCWDH + sizeSheets + 0x40);
    // The file header and the 'GLGR' block are read into the same buffer.
    u32 minSize =
        (rGroups.pGroups->header.size + sizeof(BinaryFileHeader)) * 2;
    return size < minSize ? minSize : size;
}

// Splits the end of the buffer into the slot tables, the adjust table and the
// slot images. Returns the adjust table, NULL if the buffer is too small.
u8* PackedFont::AssignMemory(u8* pBuffer, u32 bufferSize, u32 numSheet,
                             u32 numLoaded, u32 sheetSize) {
    u32 sizeAdjust = ut::RoundUp<u32>(numSheet * sizeof(u16), 2);
    u32 sizeSheetToSlot = ut::RoundUp<u32>(numLoaded * sizeof(u16), 2);
    u32 sizePacked = ut::RoundUp<u32>(numLoaded * sizeof(u8*), 4);

    u32 remain = bufferSize - sizeAdjust - sizeSheetToSlot - sizePacked;
    remain -= sizeof(SheetLink);
    if (remain > bufferSize) {
        return NULL;
    }

    remain /= sheetSize + sizeof(SheetLink) + sizeof(u16);
    int numSlot = remain;

    u32 sizeSlotToSheet = numSlot * sizeof(u16);
    u32 offAdjust = ut::RoundUp<u32>((numSlot + 1) * sizeof(SheetLink), 2);
    u32 offSheetToSlot = ut::RoundUp<u32>(offAdjust + sizeAdjust, 2);
    u32 offSlotToSheet = ut::RoundUp<u32>(offSheetToSlot + sizeSheetToSlot, 2);
    u32 offPacked = ut::RoundUp<u32>(offSlotToSheet + sizeSlotToSheet, 4);
    u32 offImage = ut::RoundUp<u32>(offPacked + sizePacked, 32);

    mSheetList.Init(pBuffer, numSlot);

    mNumLoaded = 0;
    mNumSlot = numSlot;
    mSheetToSlot = reinterpret_cast<u16*>(pBuffer + offSheetToSlot);
    mSlotToSheet = reinterpret_cast<u16*>(pBuffer + offSlotToSheet);
    mPackedSheets = reinterpret_cast<u8**>(pBuffer + offPacked);
    mSlotImages = pBuffer + offImage;

    return pBuffer + offAdjust;
}

void PackedFont::MakeGlyph(Glyph* pGlyph, u16 index, int slot) const {
    const FontTextureGlyph* pTexGlyph = GetFontInfo()->pGlyph;

    u32 cellsInASheet = pTexGlyph->sheetRow * pTexGlyph->sheetLine;
    u32 cell = index % cellsInASheet;
    u32 col = cell % pTexGlyph->sheetRow;
    u32 row = cell / pTexGlyph->sheetRow;
    u32 x = col * (pTexGlyph->cellWidth + 1);
    u32 y = row * (pTexGlyph->cellHeight + 1);

    pGlyph->pTexture = mSlotImages + slot * pTexGlyph->sheetSize;
    pGlyph->widths = GetCharWidthsFromIndex(index);
    pGlyph->height = pTexGlyph->cellHeight;
    pGlyph->texFormat = static_cast<GXTexFmt>(pTexGlyph->sheetFormat);
    pGlyph->texWidth = pTexGlyph->sheetWidth;
    pGlyph->texHeight = pTexGlyph->sheetHeight;
    pGlyph->cellX = x + 1;
    pGlyph->cellY = y + 1;
}

/******************************************************************************
 *
 * Construct operations
 *
 ******************************************************************************/

int PackedFont::ConstructOpAnalyzeGLGRPacked(ConstructContext* pCtx,
                                             CachedStreamReader* pReader) {
    u8* pBlockEnd;

    u32 blockSize = pCtx->blockHeader.size;
    u32 bodySize = blockSize - sizeof(BinaryBlockHeader);
    u32 totalSize = blockSize + sizeof(BinaryFileHeader);

    if (reinterpret_cast<BinaryFileHeader*>(pCtx->pBufferPos)->signature !=
        'RFNA') {
        return CONSTRUCT_ERROR;
    }

    if (pReader->GetRemain() < bodySize) {
        return RequestData(pCtx, pReader, bodySize);
    }

    if (pCtx->GetRemainBufferSize() < totalSize) {
        return CONSTRUCT_ERROR;
    }

    u8* pArchive = pCtx->GetBufferPos();
    u8* pBlock = pArchive + sizeof(BinaryFileHeader);
    pBlockEnd = pBlock + pCtx->blockHeader.size;

    memcpy(pBlock, &pCtx->blockHeader, sizeof(BinaryBlockHeader));
    pReader->CopyTo(pBlock + sizeof(BinaryBlockHeader), bodySize);
    if (!IsValidResource(pArchive, totalSize)) {
        return CONSTRUCT_ERROR;
    }

    u32 bufferSize = pCtx->GetRemainBufferSize();
    u8* pBufferEnd = pArchive + bufferSize;
    u32 numLoaded = 0;

    FontGlyphGroupsAcs groups(pArchive);
    u16 numSheet = groups.pGroups->numSheet;
    u16 glyphsPerSheet = groups.pGroups->glyphsPerSheet;
    u32 numBlock = reinterpret_cast<BinaryFileHeader*>(pArchive)->dataBlocks;
    u32 sheetSize = groups.GetSheetSize();

    // The table is built at the end of the buffer and moved to its place when
    // the size of the rest is known.
    u32 tableSize = ut::RoundUp<u32>(numSheet * sizeof(u16), 4);
    u16* pAdjustTable = reinterpret_cast<u16*>(
        ut::RoundDown<u32>(reinterpret_cast<u32>(pBufferEnd - tableSize), 2));
    if (bufferSize < tableSize + (pBlockEnd - pArchive)) {
        return CONSTRUCT_ERROR;
    }

    for (int i = 0; i < numSheet; i++) {
        pAdjustTable[i] = 0;
    }

    for (int set = 0; set < groups.pGroups->numSet; set++) {
        const char* pSetName = groups.GetSetName(set);
        if (*pCtx->pName == '\0' || IncludeName(pCtx->pName, pSetName)) {
            for (int i = 0; i < numSheet; i++) {
                if (groups.IsUseSheet(set, i)) {
                    pAdjustTable[i] = 1;
                }
            }
        }
    }

    u32 numSkip = 0;
    for (int i = 0; i < numSheet; i++) {
        if (pAdjustTable[i] == 1) {
            pAdjustTable[i] = numSkip;
            numLoaded++;
        } else {
            pAdjustTable[i] = SHEET_NOT_LOADED;
            numSkip += groups.pGroups->glyphsPerSheet;
        }
    }

    u32 copySize = CalcCopySize(groups, pCtx->pName, NULL);
    u32 cacheSize = ut::RoundDown<u32>(bufferSize - copySize, 4);
    if (copySize >= bufferSize) {
        return CONSTRUCT_ERROR;
    }

    u8* pTable =
        AssignMemory(pArchive, cacheSize, numSheet, numLoaded, sheetSize);
    if (pTable == NULL) {
        return CONSTRUCT_ERROR;
    }
    u16* pAdjustEnd = pAdjustTable + numSheet;
    memmove(pTable, pAdjustTable, (pAdjustEnd - pAdjustTable) * sizeof(u16));

    pCtx->pAdjustTable = reinterpret_cast<u16*>(pTable);
    pCtx->numSheet = numSheet;
    pCtx->glyphsPerSheet = glyphsPerSheet;
    pCtx->numBlock = numBlock;
    pCtx->pBufferPos += cacheSize;
    pCtx->op = CONSTRUCT_OP_DISPATCH;
    return CONSTRUCT_CONTINUE;
}

int PackedFont::ConstructOpPrepairCopyPackedSheet(ConstructContext* pCtx,
                                                  CachedStreamReader* pReader) {
    if (pCtx->sheetIndex >= pCtx->numSheet) {
        pCtx->op = CONSTRUCT_OP_DISPATCH;
        return CONSTRUCT_CONTINUE;
    }

    if (pReader->GetRemain() < sizeof(u32)) {
        return RequestData(pCtx, pReader, sizeof(u32));
    }

    // Each compressed sheet follows its size.
    u32 word;
    pReader->CopyTo(&word, sizeof(u32));
    u32 size = word;

    if (pCtx->pAdjustTable[pCtx->sheetIndex] != SHEET_NOT_LOADED) {
        if (pCtx->GetRemainBufferSize() < size) {
            return CONSTRUCT_ERROR;
        }
        pCtx->opSize = size;
        pCtx->op = CONSTRUCT_OP_COPY;
        pCtx->nextOp = CONSTRUCT_OP_PREPAIR_COPY_PACKED_SHEET;
    } else {
        pCtx->opSize = size;
        pCtx->op = CONSTRUCT_OP_SKIP;
        pCtx->nextOp = CONSTRUCT_OP_PREPAIR_COPY_PACKED_SHEET;
    }

    pCtx->sheetIndex++;
    return CONSTRUCT_CONTINUE;
}

} // namespace ut
} // namespace nw4r
