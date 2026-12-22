// kyoshin/plugin/ocBdat: bdat table registry, column queries and the "bdat"
// script object.

#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/code_801862C0.hpp"
#include "monolib/vm/yvm2.h"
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

// Defining TU; canonical declaration lives in plugin/ocBdat.hpp
// (retail signature u32 (void*, const char*, s32)).
u32 getBdatStringColumnValue(void* bdat, const char* col, s32 index) {
    BdatHeader* hdr = static_cast<BdatHeader*>(bdat);
    char* base = static_cast<char*>(bdat);
    BdatColEntry* colEntry = CBdat::findColumnEntry(hdr, col);
    if (colEntry == 0) {
        return 0;
    }
    if (bdat == 0) {
        return 0;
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
        return 0;
    }
    u16 colRel = colEntry->colHdrRel;
    BdatColHdrValue* colHdr = reinterpret_cast<BdatColHdrValue*>(base + colRel);
    if (colHdr->type != 1) {
        return 0;
    }
    u16 stride = hdr->stride;
    u16 dataOff = hdr->dataOff;
    s32 rowBytes = index * stride;
    u16 colDataOff = colHdr->dataOff;
    u8 elemType = colHdr->elemType;
    char* dataPtr = base + dataOff;
    dataPtr += rowBytes;
    dataPtr += colDataOff;
    return CBdat::decodeValue(hdr, dataPtr, elemType);
}

// decodeEntries: unscramble every table of a loaded bdat file that still has
// the scrambled flag. Each byte pair is XORed with two running key bytes
// seeded from the complemented scramble key; each key byte then advances by
// the scrambled byte it just consumed. The string block is unscrambled first,
// then the name/hash block, each starting from the seed again.
void CBdat::decodeEntries(void* tblVoid) {
    BdatNameIndexHdr* file = static_cast<BdatNameIndexHdr*>(tblVoid);
    u8* base = static_cast<u8*>(tblVoid);
    u32 count = file->count;
    u32* offsets = file->offsets;
    for (u32 i = 0; i < count; i++) {
        u8* data = base + offsets[i];
        BdatHeader* table = reinterpret_cast<BdatHeader*>(data);
        if ((table->flags & 2) == 0) {
            continue;
        }
        int pos;
        u16 key = table->scrambleKey;
        u8 seedHi = (key >> 8) & 0xFF;
        u8 seedLo = key & 0xFF;

        int start = table->strOff;
        int size = table->strLen;
        u8 keyHi = ~seedHi;
        u8 keyLo = ~seedLo;
        for (pos = start; pos < start + size; pos += 2) {
            u8 b0 = data[pos];
            data[pos] = b0 ^ keyHi;
            keyHi += b0;
            u8 b1 = data[pos + 1];
            data[pos + 1] = b1 ^ keyLo;
            keyLo += b1;
        }

        start = table->nameOff;
        int end = table->hashBaseOff;
        keyHi = ~seedHi;
        keyLo = ~seedLo;
        for (pos = start; pos < end; pos += 2) {
            u8 b0 = data[pos];
            data[pos] = b0 ^ keyHi;
            keyHi += b0;
            u8 b1 = data[pos + 1];
            data[pos + 1] = b1 ^ keyLo;
            keyLo += b1;
        }

        table->flags &= ~2;
    }
}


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

void CBdat::getEntry(u32 idx) {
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

// decodeValue: read one BDAT column element of the given type from data,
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
    return func_8003B748(hdr, colEntry, rowArg, indexArg);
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


u32 func_8003B748(void* table, void* col, s32 row, s32 index){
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


void Bdat_WriteVmArg_B800(VMArg* out, BdatValue* value, u32 type){
    VMArg* outArg;
    BdatValue* valueArg;
    s32 typeArg;
    u32 local;

    outArg = out;
    valueArg = value;
    typeArg = static_cast<s32>(type);
    local = 0;
    switch (typeArg) {
    case 0:
        break;
    case 1:
        local = valueArg->b;
        break;
    case 2:
        local = valueArg->h;
        break;
    case 3:
        local = valueArg->w;
        break;
    case 4:
        local = static_cast<u32>(valueArg->sb);
        break;
    case 5:
        local = static_cast<u32>(static_cast<s32>(valueArg->s));
        break;
    case 6:
        local = valueArg->w;
        break;
    case 7:
        outArg->type = VM_TYPE_STRING;
        outArg->unk2 = static_cast<u16>(strlen(valueArg->str));
        outArg->value.pointerVal = valueArg->str;
        break;
    case 8:
        outArg->type = VM_TYPE_FIXED;
        outArg->value.uintVal = valueArg->w;
        break;
    default:
        break;
    }
    if (typeArg != 7 && typeArg != 8) {
        outArg->type = VM_TYPE_INT;
        outArg->value.uintVal = local;
    }
}

int bdat(VMThread* t, void* /*unused*/, u16 unk) {
    VMThread* thread;
    u16 unkArg;
    const char* name;
    VMArg result;

    thread = t;
    unkArg = unk;
    name = vmArgStringGet(2, vmArgPtrGet(thread, 1));
    result.type = VM_TYPE_OC;
    result.unk2 = unkArg;
    result.value.pointerVal = getFP(name);
    vmRetValSet(thread, &result);
    return 1;
}

int getVal(VMThread* t, void* bdat){
    VMThread* thread;
    void* bdatTbl;
    const char* col;
    s32 idx;
    u32 dataSlot;
    u32 type;
    VMArg result;
    BdatValue value;

    thread = t;
    bdatTbl = bdat;
    col = vmArgStringGet(2, vmArgPtrGet(thread, 1));
    idx = vmArgIntGet(3, vmArgPtrGet(thread, 2));
    dataSlot = getBdatStringColumnValue(bdatTbl, col, idx);
    type = CBdat::getElemType(bdatTbl, col);
    value.w = dataSlot;
    Bdat_WriteVmArg_B800(&result, &value, type);
    vmRetValSet(thread, &result);
    return 1;
}

int getArrayVal(VMThread* t, void* bdat){
    VMThread* thread;
    void* bdatTbl;
    s32 row;
    const char* col;
    s32 index;
    u32 dataSlot;
    u32 type;
    VMArg result;
    BdatValue value;

    thread = t;
    bdatTbl = bdat;
    col = vmArgStringGet(2, vmArgPtrGet(thread, 1));
    row = vmArgIntGet(3, vmArgPtrGet(thread, 2));
    index = vmArgIntGet(4, vmArgPtrGet(thread, 3));
    dataSlot = CBdat::queryCell(bdatTbl, col, row, index);
    type = CBdat::getElemType(bdatTbl, col);
    value.w = dataSlot;
    Bdat_WriteVmArg_B800(&result, &value, type);
    vmRetValSet(thread, &result);
    return 1;
}

int getArrayCount(VMThread* t, void* bdat) {
    VMThread* thread;
    BdatHeader* bdatTbl;
    const char* col;
    VMArg result;

    thread = t;
    bdatTbl = static_cast<BdatHeader*>(bdat);
    col = vmArgStringGet(2, vmArgPtrGet(thread, 1));
    result.type = VM_TYPE_INT;
    result.value.uintVal = CBdat::getArrayCount(bdatTbl, col);
    vmRetValSet(thread, &result);
    return 1;
}

int getVarType(VMThread* t, void* bdat) {
    VMThread* thread;
    BdatHeader* bdatTbl;
    const char* col;
    VMArg result;

    thread = t;
    bdatTbl = static_cast<BdatHeader*>(bdat);
    col = vmArgStringGet(2, vmArgPtrGet(thread, 1));
    result.type = VM_TYPE_INT;
    result.value.uintVal = CBdat::getElemType(bdatTbl, col);
    vmRetValSet(thread, &result);
    return 1;
}

int getIdCount(VMThread* t, void* bdat) {
    VMArg result;

    result.type = VM_TYPE_INT;
    result.value.uintVal = Bdat_GetMaxRow_B1EC(bdat);
    vmRetValSet(t, &result);
    return 1;
}

int getIdTop(VMThread* t, void* bdat) {
    VMArg result;

    result.type = VM_TYPE_INT;
    result.value.uintVal = Bdat_GetRowBase_B41C(bdat);
    vmRetValSet(t, &result);
    return 1;
}

int getFlagVal(VMThread* t, void* bdat) {
    VMThread* thread;
    BdatHeader* bdatTbl;
    const char* col1;
    s32 row;
    const char* col2;
    VMArg result;

    thread = t;
    bdatTbl = static_cast<BdatHeader*>(bdat);
    col1 = vmArgStringGet(2, vmArgPtrGet(thread, 1));
    row = vmArgIntGet(3, vmArgPtrGet(thread, 2));
    col2 = vmArgStringGet(4, vmArgPtrGet(thread, 3));
    result.type = VM_TYPE_INT;
    result.value.uintVal = CBdat::getFlagValue(bdatTbl, col1, row, col2);
    vmRetValSet(thread, &result);
    return 1;
}

// name-guess: .data selector array at 0x80524DE0, seven script-visible
// selectors followed by the retail null terminator.
OCSelector sBdatSelectors[8] = {
    { "getVal", (OCSelectorFunc)getVal, 0 },
    { "getArrayVal", (OCSelectorFunc)getArrayVal, 0 },
    { "getArrayCount", (OCSelectorFunc)getArrayCount, 0 },
    { "getVarType", (OCSelectorFunc)getVarType, 0 },
    { "getIdCount", (OCSelectorFunc)getIdCount, 0 },
    { "getIdTop", (OCSelectorFunc)getIdTop, 0 },
    { "getFlagVal", (OCSelectorFunc)getFlagVal, 0 },
    { 0, 0, 0 },
};

// name-guess: .data root OCData at 0x80524E40 registered by ocBdatRegist.
OCData sBdatData[1] = {
    { "bdat", (OCCtorFunc)bdat, 0, sBdatSelectors },
};

void ocBdatRegist() {
    vmOCRegist(sBdatData);
}
