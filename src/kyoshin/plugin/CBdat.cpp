// kyoshin/plugin/CBdat: bdat table registry and column queries.
// (File name is ours: no retail evidence for it.)

#include "kyoshin/plugin/ocBdat.hpp"
#include <string.h>

// name-guess: .sbss byte at 0x80663D10, the one-shot init flag tested and set
// by Bdat_GetTable_AA34.
s8 sBdatTableInit;
// name-guess: .sbss pointer at 0x80663D14, whose address is returned by
// Bdat_GetTable_AA34.
BdatHeader* sBdatReturnTable;

// name-guess: .bss table at 0x805705D0 holding the seven registered BDAT
// name-index tables; the retail object has eight 4-byte slots.
BdatNameIndexHdr* sBdatTables[8];

void* Bdat_GetTable_AA34() {
    if (!sBdatTableInit) {
        sBdatTableInit = 1;
    }
    return &sBdatReturnTable;
}

void* CBdat::clearEntries() {
    BdatNameIndexHdr** table = sBdatTables;
    table[0] = 0;
    table[1] = 0;
    table[2] = 0;
    table[3] = 0;
    table[4] = 0;
    table[5] = 0;
    table[6] = 0;
    return table;
}

void CBdat::setBdatEntry(u32 idx, void* p) {
    sBdatTables[idx] = static_cast<BdatNameIndexHdr*>(p);
    CBdat::decodeEntries(p);
}

// Forget a loaded table file.
void CBdat::clearEntry(u32 idx) {
    sBdatTables[idx] = 0;
}

BdatHeader* getFP(const char* pName) {
    BdatNameIndexHdr** tableSlot;
    BdatNameIndexHdr* hdr;
    s32 tableIdx;
    char* entry;
    BdatHeader* table;
    s32 lo;
    s32 hi;
    s32 mid;
    s32 cmp;

    tableSlot = sBdatTables;
    tableIdx = 0;
    while (tableIdx < 7) {
        hdr = *tableSlot;
        if (hdr != 0) {
            char* base = reinterpret_cast<char*>(hdr);
            lo = 0;
            hi = hdr->count;
            while (lo < hi) {
                mid = (lo + hi) / 2;
                // Parenthesised (mid*4 + 8) makes MWCC form the address as
                // add rD, scaled, base (retail operand order); hdr->offsets[mid]
                // would emit add rD, base, scaled (one-byte diff).
                entry = base + *(u32*)(base + (mid * 4 + 8));
                table = reinterpret_cast<BdatHeader*>(entry);
                cmp = strcmp(entry + table->nameOff, pName);
                if (cmp < 0) {
                    lo = static_cast<s32>(mid + 1);
                } else if (cmp > 0) {
                    hi = static_cast<s32>(mid);
                } else {
                    return table;
                }
            }
        }
        tableIdx++;
        tableSlot++;
    }
    return 0;
}

BdatColEntry* CBdat::findColumnEntry(void* bdat, const char* col){
    const char* colArg;
    u16 bucketCount;
    u16* buckets;
    s32 hashLen;
    s32 pos;
    s32 hash;
    u32 rem;
    u16 bucketOff;
    BdatColEntry* entry;
    u16 nextOff;

    if (bdat == 0) {
        return 0;
    }
    BdatHeader* hdr = static_cast<BdatHeader*>(bdat);
    char* base = static_cast<char*>(bdat);
    colArg = col;
    bucketCount = hdr->bucketCount;
    buckets = reinterpret_cast<u16*>(base + hdr->hashBaseOff);
    hashLen = static_cast<s32>(strlen(colArg));
    if (hashLen > 8) {
        hashLen = 8;
    }
    hash = 0;
    pos = 0;
    while (pos < hashLen) {
        hash = hash * 7 + static_cast<s8>(colArg[pos]);
        pos++;
    }
    rem = static_cast<u32>(hash);
    rem %= bucketCount;
    bucketOff = buckets[rem];
    if (bucketOff == 0) {
        return 0;
    }
    entry = reinterpret_cast<BdatColEntry*>(base + bucketOff);
    while (1) {
        if (strcmp(colArg, entry->name) == 0) {
            return entry;
        }
        nextOff = entry->nextOff;
        if (nextOff == 0) {
            break;
        }
        entry = reinterpret_cast<BdatColEntry*>(base + nextOff);
    }
    return 0;
}

// Defining TU; canonical declaration lives in plugin/ocBdat.hpp
// (returns the cell word as a BdatValue).
BdatValue getBdatStringColumnValue(void* bdat, const char* col, s32 index) {
    BdatValue value;
    value.w = 0;
    BdatHeader* hdr = static_cast<BdatHeader*>(bdat);
    char* base = static_cast<char*>(bdat);
    BdatColEntry* colEntry = CBdat::findColumnEntry(hdr, col);
    if (colEntry == 0) {
        return value;
    }
    if (bdat == 0) {
        return value;
    }
    s32 rowIdx = index - hdr->rowBase;
    s32 ok;
    if (hdr->maxRow < rowIdx || rowIdx < 0) {
        ok = 0;
    } else {
        index = rowIdx;
        ok = 1;
    }
    if (ok == 0) {
        return value;
    }
    u16 colRel = colEntry->colHdrRel;
    BdatColHdrValue* colHdr = reinterpret_cast<BdatColHdrValue*>(base + colRel);
    if (colHdr->type != 1) {
        return value;
    }
    u16 stride = hdr->stride;
    u16 dataOff = hdr->dataOff;
    s32 rowBytes = index * stride;
    u16 colDataOff = colHdr->dataOff;
    u8 elemType = colHdr->elemType;
    char* dataPtr = base + dataOff;
    dataPtr += rowBytes;
    dataPtr += colDataOff;
    value.w = CBdat::decodeValue(hdr, dataPtr, elemType);
    return value;
}

u32 CBdat::queryCell(void* bdat, const char* col, s32 row, s32 index){
    const char* colArg;
    s32 rowArg;
    s32 indexArg;
    BdatColEntry* colEntry;
    s32 rowBase;
    s32 maxRow;
    s32 rowIdx;
    s32 ok;

    if (bdat == 0) {
        return 0;
    }
    BdatHeader* hdr = static_cast<BdatHeader*>(bdat);
    colArg = col;
    rowArg = row;
    indexArg = index;
    colEntry = CBdat::findColumnEntry(hdr, colArg);
    if (colEntry == 0) {
        return 0;
    }
    if (bdat == 0) {
        return 0;
    }
    rowBase = hdr->rowBase;
    maxRow = hdr->maxRow;
    rowIdx = rowArg - rowBase;
    if (maxRow < rowIdx || rowIdx < 0) {
        ok = 0;
    } else {
        rowArg = rowIdx;
        ok = 1;
    }
    if (ok == 0) {
        return 0;
    }
    return readBdatArrayCell(hdr, colEntry, rowArg, indexArg);
}

u32 CBdat::getArrayCount(void* bdat, const char* col) {
    const char* colArg;
    BdatColEntry* colEntry;
    BdatColHdrArray* colHdr;

    if (bdat == 0) {
        return 0;
    }
    BdatHeader* hdr = static_cast<BdatHeader*>(bdat);
    char* base = static_cast<char*>(bdat);
    colArg = col;
    colEntry = CBdat::findColumnEntry(hdr, colArg);
    if (colEntry == 0) {
        return 0;
    }
    if (bdat == 0) {
        return 0;
    }
    u16 colRel = colEntry->colHdrRel;
    colHdr = reinterpret_cast<BdatColHdrArray*>(base + colRel);
    if (colHdr->type != 2) {
        return 0;
    }
    return colHdr->count;
}

u32 Bdat_GetMaxRow_B1EC(void* p) {
    if (p == 0) {
        return 0;
    }
    return static_cast<BdatHeader*>(p)->maxRow;
}

u32 CBdat::readCell(void* bdat, const char*, BdatColEntry* col, s32 row) {
    BdatColEntry* colArg;
    s32 rowArg;
    s32 rowIdx;
    s32 ok;
    u16 colRel;
    BdatColHdrValue* colHdr;
    u16 stride;
    u16 dataOff;
    s32 rowBytes;
    u16 colDataOff;
    char* dataBase;
    u8 elemType;
    char* dataPtr;

    if (bdat == 0) {
        return 0;
    }
    BdatHeader* hdr = static_cast<BdatHeader*>(bdat);
    char* base = static_cast<char*>(bdat);
    colArg = col;
    rowArg = row;
    rowIdx = rowArg - hdr->rowBase;
    if (hdr->maxRow < rowIdx || rowIdx < 0) {
        ok = 0;
    } else {
        rowArg = rowIdx;
        ok = 1;
    }
    if (ok == 0) {
        return 0;
    }
    colRel = colArg->colHdrRel;
    colHdr = reinterpret_cast<BdatColHdrValue*>(base + colRel);
    if (colHdr->type != 1) {
        return 0;
    }
    stride = hdr->stride;
    dataOff = hdr->dataOff;
    rowBytes = rowArg * stride;
    colDataOff = colHdr->dataOff;
    dataBase = base + dataOff;
    elemType = colHdr->elemType;
    dataBase += rowBytes;
    dataPtr = dataBase + colDataOff;
    return CBdat::decodeValue(hdr, dataPtr, elemType);
}

u32 CBdat::getElemType(void* bdat, const char* col) {
    const char* colArg;
    BdatColEntry* colEntry;
    BdatColHdrValue* colHdr;

    if (bdat == 0) {
        return 0;
    }
    BdatHeader* hdr = static_cast<BdatHeader*>(bdat);
    char* base = static_cast<char*>(bdat);
    colArg = col;
    colEntry = CBdat::findColumnEntry(hdr, colArg);
    if (colEntry == 0) {
        return 0;
    }
    if (bdat == 0) {
        return 0;
    }
    u16 colRel = colEntry->colHdrRel;
    colHdr = reinterpret_cast<BdatColHdrValue*>(base + colRel);
    return colHdr->elemType;
}

u32 Bdat_GetRowBase_B41C(void* p) {
    if (p == 0) {
        return 0;
    }
    return static_cast<BdatHeader*>(p)->rowBase;
}

u32 CBdat::getFlagValue(void* bdat, const char* col1, s32 row, const char* col2){
    if (bdat == 0) {
        return 0;
    }
    BdatHeader* hdr = static_cast<BdatHeader*>(bdat);
    char* base = static_cast<char*>(bdat);
    s32 rowBase = hdr->rowBase;
    s32 maxRow = hdr->maxRow;
    s32 rowIdx = row - rowBase;
    s32 ok;
    if (maxRow < rowIdx || rowIdx < 0) {
        ok = 0;
    } else {
        row = rowIdx;
        ok = 1;
    }
    if (ok == 0) {
        return 0;
    }
    BdatColEntry* col1Entry = CBdat::findColumnEntry(hdr, col1);
    if (col1Entry == 0) {
        return 0;
    }
    BdatColEntry* col2Entry = CBdat::findColumnEntry(hdr, col2);
    if (col2Entry == 0) {
        return 0;
    }
    u16 col2Rel = col2Entry->colHdrRel;
    BdatColHdrFlag* flagHdr = reinterpret_cast<BdatColHdrFlag*>(base + col2Rel);
    do {
        if (flagHdr->type == 3) {
            u16 off = reinterpret_cast<char*>(col1Entry) - base;
            if (off == flagHdr->colEntryRel) {
                break;
            }
        }
        return 0;
    } while (0);
    u32 val;
    char* dataBase;
    u16 col1Rel = col1Entry->colHdrRel;
    BdatColHdrValue* col1Hdr = reinterpret_cast<BdatColHdrValue*>(base + col1Rel);
    if (col1Hdr->type != 1) {
        val = 0;
    } else {
        u16 stride = hdr->stride;
        u16 dataOff = hdr->dataOff;
        s32 rowBytes = row * stride;
        u16 colDataOff = col1Hdr->dataOff;
        dataBase = base + dataOff;
        u8 elemType = col1Hdr->elemType;
        dataBase += rowBytes;
        char* dataPtr = dataBase + colDataOff;
        val = CBdat::decodeValue(hdr, dataPtr, elemType);
    }
    u32 mask = flagHdr->mask;
    u8 shift = flagHdr->shift;
    return (val & mask) >> shift;
}

// Read one BDAT column element of the given type from data,
// widening to u32. Types 1-3 are u8/u16/u32, 4-6 s8/s16/s32, 7 a string offset
// resolved against the BDAT base and 8 a raw word (VM_TYPE_FIXED in scripts).
u32 CBdat::decodeValue(void* bdat, void* data, u32 elemType) {
    const BdatValue* cell = static_cast<const BdatValue*>(data);
    BdatValue val;
    val.w = 0;
    switch (elemType) {
    case 1:
        val.b = cell->b;
        break;
    case 2:
        val.h = cell->h;
        break;
    case 3:
        val.w = cell->w;
        break;
    case 4:
        val.b = cell->b;
        break;
    case 5:
        val.s = cell->s;
        break;
    case 6:
        val.w = cell->w;
        break;
    case 7:
        val.w = reinterpret_cast<uintptr_t>(bdat) + cell->w;
        break;
    case 8:
        val.w = cell->w;
        break;
    }
    return val.w;
}

// Element `index` of an array column (column type 2) in the row; 0 outside the array.
u32 readBdatArrayCell(void* table, void* col, s32 row, s32 index){
    BdatHeader* hdr = static_cast<BdatHeader*>(table);
    char* base = static_cast<char*>(table);
    u16 colOff = static_cast<BdatColEntry*>(col)->colHdrRel;
    BdatColHdrArray* colHdr = reinterpret_cast<BdatColHdrArray*>(base + colOff);
    if (colHdr->type != 2) {
        return 0;
    }
    s32 count = colHdr->count;
    if (count <= index) {
        return 0;
    }
    u16 stride = hdr->stride;
    u16 dataOff = hdr->dataOff;
    s32 rowStride = row * stride;
    s32 elemType = colHdr->elemType;
    char* dataBase = base + dataOff;
    u16 colDataOff = colHdr->dataOff;
    dataBase += rowStride;
    dataBase += colDataOff;
    switch (elemType) {
    case 1:
    case 4:
        dataBase += index;
        break;
    case 2:
    case 5:
        dataBase += index * 2;
        break;
    case 3:
    case 6:
    case 7:
        dataBase += index * 4;
        break;
    default:
        break;
    }
    return CBdat::decodeValue(table, dataBase, elemType);
}

// name-guess: unscramble the bytes [start, end) of a bdat table. Each byte pair
// is XORed with two running key bytes; each key byte then advances by the
// scrambled byte it just consumed.
static inline void unscramble(u8* data, int start, int end, u8 keyLo, u8 keyHi) {
    for (int pos = start; pos < end; pos += 2) {
        u8 b = data[pos];
        data[pos] = b ^ keyHi;
        keyHi += b;
        b = data[pos + 1];
        data[pos + 1] = b ^ keyLo;
        keyLo += b;
    }
}

// Unscramble every table of a loaded bdat file that still has
// the scrambled flag. The string block is unscrambled first, then the name/hash
// block, each starting from the complemented scramble key.
void CBdat::decodeEntries(void* tblVoid) {
    BdatNameIndexHdr* file = static_cast<BdatNameIndexHdr*>(tblVoid);
    u8* base = static_cast<u8*>(tblVoid);
    u32 count = file->count;
    BdatHeader* table;
    u8* data;
    int start;
    int size;
    int end;
    u32 i;
    u32* offsets;
    for (i = 0, offsets = file->offsets; i < count; offsets++, i++) {
        data = base + *offsets;
        table = reinterpret_cast<BdatHeader*>(data);
        if ((table->flags & 2) == 0) {
            continue;
        }
        u16 key = table->scrambleKey;
        u8 seedHi = (key >> 8) & 0xFF;
        u8 seedLo = key & 0xFF;
        start = table->strOff;
        size = table->strLen;
        unscramble(data, start, start + size, ~seedLo, ~seedHi);
        start = table->nameOff;
        end = table->hashBaseOff;
        unscramble(data, start, end, ~seedLo, ~seedHi);
        table->flags &= ~2;
    }
}
