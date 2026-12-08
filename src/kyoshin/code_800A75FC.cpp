// KyoshinHeap: the game's heap regions (CF_MEM1 / CF_MEM2 / CF_BDAT) and the
// stage sub-lists carved out of them.

#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/code_800A75FC.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "monolib/util/MemManager.hpp"

// Arts-list helpers defined in cf/CtrlObjectParam.cpp. The TU's own header
// (include/kyoshin/code_800A75FC.hpp) already declares the rest of the family;
// these two are missing there. The allocator takes retail's third register
// (r5 = 0 at every retail call site, verified in kyoshin/code_800A75FC asm)
// which the callee never reads.
extern "C" void* CtrlObjectParam_AllocArtsListNode(void* list, u32 value, u32 flag);
// Word values (index/value) travel as void* at this TU's call sites, which is
// ABI-identical to the owner's u32 parameters (all four go in registers).
extern "C" int CtrlObjectParam_WriteArtsListEntry(void* list, void* target, void* index, void* value);

void* memset(void*, int, unsigned long);

// ---------------------------------------------------------------------------
// Heap-region list headers. Each static object gets its destructor
// registration emitted just before it; the singleton's registration and
// storage follow, so these are defined before KyoshinHeap.
static cf::CtrlObjectParamArtsSlot sHeapRegionMem1;
static cf::CtrlObjectParamArtsSlot sHeapRegionMem2;
static cf::CtrlObjectParamArtsSlot sHeapRegionBdat;
static cf::CtrlObjectParamArtsSlot sHeapList38;
static cf::CtrlObjectParamArtsSlot sHeapList58;
static cf::CtrlObjectParamArtsSlot sHeapList78;

// Heap-region singleton (0xB4 bytes). Every accessor in this TU reaches it
// through the inline getInstance(), whose function-local static carries the
// construct-on-first-use guard and the destructor registration.
class KyoshinHeap {
public:
    KyoshinHeap() {
        field_0x00 = -1;
        field_0x04 = -1;
        field_0x08 = -1;
        clear();
    }
    ~KyoshinHeap();

    static KyoshinHeap* getInstance() {
        static KyoshinHeap instance;
        return &instance;
    }

    void clear() {
        field_0x10 = 0;
        field_0x20 = 0;
        field_0x14 = 0;
        field_0x18 = 0;
        field_0x1C = 0;
        field_0x34 = 0;
        field_0xB0 = 0;
        field_0x38 = 0;
        field_0x3C = 0;
        field_0x50 = 0;
        memset(&field_0xA0, 0, 0xC);
        memset(field_0x5C, 0, 0x34);
    }

    // Releases the three region allocations, then resets the state.
    void release() {
        if ((u32)field_0x00 != 0xFFFFFFFF) {
            mtl::MemManager::erase((u32)field_0x00);
            field_0x00 = -1;
        }
        if ((u32)field_0x04 != 0xFFFFFFFF) {
            mtl::MemManager::erase((u32)field_0x04);
            field_0x04 = -1;
        }
        if ((u32)field_0x08 != 0xFFFFFFFF) {
            mtl::MemManager::erase((u32)field_0x08);
            field_0x08 = -1;
        }
        clear();
    }

    int field_0x00;   // -1
    int field_0x04;   // -1
    int field_0x08;   // -1
    u8 _0C[4];
    int field_0x10;   // 0
    int field_0x14;   // 0
    int field_0x18;   // 0
    int field_0x1C;   // 0
    int field_0x20;   // 0
    int field_0x24;
    int field_0x28;
    int field_0x2C;
    int field_0x30;
    int field_0x34;   // 0
    int field_0x38;   // 0
    int field_0x3C;   // 0
    int field_0x40;   // 0 (BSS)
    int field_0x44;   // 0 (BSS)
    u8 _48[0x4C - 0x48];
    int field_0x4C;
    int field_0x50;   // 0
    int field_0x54;   // 0x54
    int field_0x58;   // 0x58-0x5C
    u32 field_0x5C[0xD];      // 0x5C-0x90 base table (13 words)
    u32 field_0x90;   // 0x90
    int field_0x94;
    int field_0x98;
    int field_0x9C;
    int field_0xA0;    // 0xA0
    int field_0xA4;    // 0xA4
    int field_0xA8;    // 0xA8
    int field_0xAC;    // 0xAC
    int field_0xB0;   // 0
};

KyoshinHeap::~KyoshinHeap() {
    release();
}

// Start of a heap's usable data: skip 0x100 bytes, then round up to 0x20.
static inline u32 alignHeapData(u32 data) {
    data += 0x100;
    if (data & 0x1F) {
        data = (data + 0x20) - (data & 0x1F);
    }
    return data;
}

void KyoshinHeap_CreateRegions(KyoshinHeap* g) {
    // NOTE: keep non-const: const materializes a dead WEAK @LOCAL@..@zero
    // word in .sdata2 (retail has none); all uses already fold to li.
    u32 zero = 0;

    // --- memory debug statistics (retail keeps these as unused locals) ---
    double memStat[2];
    ((u32*)memStat)[0] = 0x43300000;
    ((u32*)memStat)[2] = 0x43300000;
    mtl::MemManager::getPercentAlloc(mtl::MemManager::getHandleMEM1());
    ((u32*)memStat)[1] = mtl::MemManager::getBlockSize(mtl::MemManager::getHandleMEM1()) >> 20;
    u32 rsize1 = mtl::MemManager::getRegionSize(mtl::MemManager::getHandleMEM1());
    ((u32*)memStat)[3] = (rsize1 - mtl::MemManager::getBlockSize(mtl::MemManager::getHandleMEM1())) >> 20;
    mtl::MemManager::getPercentAlloc(mtl::MemManager::getHandleMEM2());
    ((u32*)memStat)[1] = mtl::MemManager::getBlockSize(mtl::MemManager::getHandleMEM2()) >> 20;
    u32 rsize2 = mtl::MemManager::getRegionSize(mtl::MemManager::getHandleMEM2());
    ((u32*)memStat)[3] = (rsize2 - mtl::MemManager::getBlockSize(mtl::MemManager::getHandleMEM2())) >> 20;

    // --- Create the three main handle allocations if not present ---
    if ((u32)g->field_0x00 == 0xFFFFFFFF) {
        u32 h = mtl::MemManager::create(
            mtl::MemManager::getHandleMEM1(), 0x003B1E00, "CF_MEM1");
        g->field_0x00 = (int)h;
        u32 data = (u32)mtl::MemManager::getMaxAllocData(h);
        cf::CtrlObjectParamArtsSlot* region = &sHeapRegionMem1;
        CtrlObjectParam_InitArtsListEntry(region, alignHeapData(data), 0x003B1C00, 0);
    }

    if ((u32)g->field_0x04 == 0xFFFFFFFF) {
        u32 h = mtl::MemManager::create(
            mtl::MemManager::getHandleMEM2(), 0x2872200, "CF_MEM2");
        g->field_0x04 = (int)h;
        u32 data = (u32)mtl::MemManager::getMaxAllocData(h);
        cf::CtrlObjectParamArtsSlot* region = &sHeapRegionMem2;
        CtrlObjectParam_InitArtsListEntry(region, alignHeapData(data), 0x2872000, 1);
    }

    if ((u32)g->field_0x08 == 0xFFFFFFFF) {
        u32 h = mtl::MemManager::create(
            mtl::MemManager::getHandleMEM2(), 0x48B00, "CF_BDAT");
        g->field_0x08 = (int)h;
        u32 data = (u32)mtl::MemManager::getMaxAllocData(h);
        cf::CtrlObjectParamArtsSlot* region = &sHeapRegionBdat;
        CtrlObjectParam_InitArtsListEntry(region, alignHeapData(data), 0x48900, 1);
    }

    // --- Sub-allocations from the three regions ---
    g->field_0x20 = (int)CtrlObjectParam_AllocArtsListNode(&sHeapRegionMem1, 0x300000, 0);
    g->field_0xA0 = (int)CtrlObjectParam_AllocArtsListNode(&sHeapRegionMem1, 0x00051000, 0);
    g->field_0xA4 = (int)CtrlObjectParam_AllocArtsListNode(&sHeapRegionMem1, 0x46800, 0);
    g->field_0xA8 = (int)CtrlObjectParam_AllocArtsListNode(&sHeapRegionMem1, 0x10000, 0);
    g->field_0x1C = (int)CtrlObjectParam_AllocArtsListNode(&sHeapRegionMem1, 0xA000, 0);

    g->field_0xAC = (int)CtrlObjectParam_AllocArtsListNode(&sHeapRegionMem2, 0xF4000, 0);
    g->field_0x2C = (int)CtrlObjectParam_AllocArtsListNode(&sHeapRegionMem2, 0xA90000, 0);
    g->field_0x24 = (int)CtrlObjectParam_AllocArtsListNode(&sHeapRegionMem2, 0xD00800, 0);
    g->field_0x38 = (int)CtrlObjectParam_AllocArtsListNode(&sHeapRegionMem2, 0x106000, 0);
    g->field_0x3C = (int)CtrlObjectParam_AllocArtsListNode(&sHeapRegionMem2, 0x1A0000, 0);
    g->field_0x50 = (int)CtrlObjectParam_AllocArtsListNode(&sHeapRegionMem2, 0xF800, 0);
    g->field_0x4C = (int)CtrlObjectParam_AllocArtsListNode(&sHeapRegionMem2, 0x40000, 0);
    g->field_0x9C = (int)CtrlObjectParam_AllocArtsListNode(&sHeapRegionMem2, 0x5E8800, 0);
    g->field_0x28 = (int)CtrlObjectParam_AllocArtsListNode(&sHeapRegionMem2, 0x70E800, 0);

    g->field_0x30 = zero;
    g->field_0x40 = (int)CtrlObjectParam_AllocArtsListNode(&sHeapRegionBdat, 0x20000, 0);
    g->field_0x44 = (int)CtrlObjectParam_AllocArtsListNode(&sHeapRegionBdat, 0x28000, 0);

    // base addresses derived from field_0x2C
    u32 base = g->field_0x2C;
    g->field_0x5C[0] = base;
    g->field_0x5C[1] = base + 0xA6000;
    g->field_0x5C[2] = base + 0x14C000;
    g->field_0x5C[3] = base + 0x1F2000;
    g->field_0x5C[4] = base + 0x298000;
    g->field_0x5C[5] = base + 0x33E000;
    g->field_0x5C[6] = base + 0x3E4000;
    g->field_0x90 = base + 0x48A000;
    g->field_0x94 = base + 0x79D800;
    g->field_0x98 = base + 0x8C5000;

    KyoshinHeap* heap = KyoshinHeap::getInstance();
    CtrlObjectParam_InitArtsListEntry(&sHeapList38, heap->field_0x9C, 0x5E8800, 3);

    heap = KyoshinHeap::getInstance();
    CtrlObjectParam_InitArtsListEntry(&sHeapList78, heap->field_0x28, 0x70E800, 4);
    heap->field_0x54 = 0;
    heap->field_0x58 = 0;

    heap = KyoshinHeap::getInstance();
    CtrlObjectParam_InitArtsListEntry(&sHeapList58, heap->field_0x24, 0xD00800, 5);
    heap->field_0x10 = zero;
    heap->field_0x14 = zero;
    heap->field_0x18 = zero;
    heap->field_0x34 = zero;
    heap->field_0xB0 = zero;

    u32 alloc = (int)CtrlObjectParam_AllocArtsListNode(&sHeapList78, 0x700000, 0);
    g->field_0x54 = alloc;
    CtrlObjectParam_WriteArtsListEntry(&sHeapList78, (void*)alloc, (void*)2, (void*)0x11111111);
    g->field_0x58 = zero;
}

void KyoshinHeap_Init() {
    KyoshinHeap_CreateRegions(KyoshinHeap::getInstance());
}

void KyoshinHeap_Shutdown() {
    KyoshinHeap::getInstance()->release();
}

int KyoshinHeap_GetField10() {
    return KyoshinHeap::getInstance()->field_0x10;
}

int KyoshinHeap_GetField18() {
    return KyoshinHeap::getInstance()->field_0x18;
}

int KyoshinHeap_GetField34() {
    return KyoshinHeap::getInstance()->field_0x34;
}

int KyoshinHeap_GetField20() {
    return KyoshinHeap::getInstance()->field_0x20;
}

int KyoshinHeap_GetField1C() {
    return KyoshinHeap::getInstance()->field_0x1C;
}

int KyoshinHeap_GetFieldA0() {
    return KyoshinHeap::getInstance()->field_0xA0;
}

int KyoshinHeap_GetFieldA4() {
    return KyoshinHeap::getInstance()->field_0xA4;
}

int KyoshinHeap_GetFieldA8() {
    return KyoshinHeap::getInstance()->field_0xA8;
}

extern "C" u32 KyoshinHeap_GetBaseTblPlus96k(int index) {
    return KyoshinHeap::getInstance()->field_0x5C[index] + 0x96000;
}

extern "C" u32 KyoshinHeap_GetBaseTblRaw(int index) {
    return KyoshinHeap::getInstance()->field_0x5C[index];
}

extern "C" u32 KyoshinHeap_GetPtrTblA(unsigned int param1, unsigned int param2) {
    static LblPtrTable sOffsets0 = {{ 0x96000, 0x20800, 0x2F800, 0x32000, 0x2F800, 0x2A800, 0x39800, 0x32000, 0x2F800, 0x94000, 0x94000, 0x94000, 0x2F800, 0x2F800 }};
    static LblPtrTable sOffsets1 = {{ 0x0, 0x28000, 0x1E000, 0x2D000, 0x23000, 0x2A800, 0x32000, 0x2A800, 0x1E000, 0x800, 0x800, 0x800, 0x23000, 0x23000 }};
    static LblPtrTable sOffsets2 = {{ 0x0, 0x1B800, 0x16800, 0xF000, 0x16800, 0x14000, 0x11800, 0x11800, 0x19000, 0x800, 0x800, 0x800, 0x16800, 0x16800 }};
    static LblPtrTable sOffsets3 = {{ 0x0, 0x19000, 0x1E000, 0x16800, 0x19000, 0x19000, 0x14000, 0x16800, 0x1E000, 0x800, 0x800, 0x800, 0x19000, 0x19000 }};
    static LblPtrTable sOffsets4 = {{ 0x0, 0x19000, 0x14000, 0x11800, 0x14000, 0x14000, 0x5000, 0x11800, 0x11800, 0x800, 0x800, 0x800, 0x14000, 0x14000 }};
    static LblPtrTable* sTables[6] = {
        &sOffsets0, &sOffsets1, &sOffsets2, &sOffsets3, &sOffsets4, 0,
    };
    LblPtrTable* table = sTables[param2];
    if (param1 >= 0xe) {
        return table->slots[0];
    }
    return table->slots[param1];
}

extern "C" u32 KyoshinHeap_GetPtrTblB(unsigned int param1, unsigned int param2) {
    static LblPtrTable sOffsetsZero;
    static LblPtrTable sOffsets5 = {{ 0x0, 0x20800, 0x2F800, 0x32000, 0x2F800, 0x2A800, 0x39800, 0x32000, 0x2F800, 0x94000, 0x94000, 0x94000, 0x2F800, 0x2F800 }};
    static LblPtrTable sOffsets6 = {{ 0x0, 0x48800, 0x4D800, 0x5F000, 0x52800, 0x55000, 0x6B800, 0x5C800, 0x4D800, 0x94800, 0x94800, 0x94800, 0x52800, 0x52800 }};
    static LblPtrTable sOffsets7 = {{ 0x0, 0x64000, 0x64000, 0x6E000, 0x69000, 0x69000, 0x7D000, 0x6E000, 0x66800, 0x95000, 0x95000, 0x95000, 0x69000, 0x69000 }};
    static LblPtrTable sOffsets8 = {{ 0x0, 0x7D000, 0x82000, 0x84800, 0x82000, 0x82000, 0x91000, 0x84800, 0x84800, 0x95800, 0x95800, 0x95800, 0x82000, 0x82000 }};
    static LblPtrTable* sTables[6] = {
        &sOffsetsZero, &sOffsets5, &sOffsets6, &sOffsets7, &sOffsets8, 0,
    };
    LblPtrTable* table = sTables[param2];
    if (param1 >= 0xe) {
        return table->slots[0];
    }
    return table->slots[param1];
}

u32 KyoshinHeap_GetBlk90Raw(int index) {
    KyoshinHeap* heap = KyoshinHeap::getInstance();
    return heap->field_0x90 + index * 0x106800;
}

u32 KyoshinHeap_GetBlk90Plus32k(int index) {
    KyoshinHeap* heap = KyoshinHeap::getInstance();
    u32 v = heap->field_0x90 + index * 0x106800;
    if (v != 0) {
        v += 0x32000;
    }
    return v;
}

u32 KyoshinHeap_GetBlk90PlusFA(int index) {
    KyoshinHeap* heap = KyoshinHeap::getInstance();
    u32 v = heap->field_0x90 + index * 0x106800;
    if (v != 0) {
        v += 0x32000;
    }
    if (v != 0) {
        v += 0xC8000;
    }
    return v;
}

u32 KyoshinHeap_GetBlk94(int index) {
    if (index >= 3) return 0;
    KyoshinHeap* heap = KyoshinHeap::getInstance();
    return heap->field_0x94 + index * 0x62800;
}

u32 KyoshinHeap_GetBlk98(int index) {
    if (index >= 3) return 0;
    KyoshinHeap* heap = KyoshinHeap::getInstance();
    return heap->field_0x98 + index * 0x99000;
}

extern "C" int KyoshinHeap_Alloc38(int param) {
    if (param == 0) return 0;
    if (param > 0) {
        return (int)CtrlObjectParam_AllocArtsListNode(&sHeapList38, param, 0);
    } else {
        return func_800A36A4(&sHeapList38, -param, 0);
    }
}

extern "C" int KyoshinHeap_Contains38(u32 param) {
    if (param == 0) return 0;
    u32 start = (u32)sHeapList38.buf;
    u32 size = sHeapList38.field_0C;
    u32 end = start + size;
    int result = 0;
    if (start <= param && param < end) {
        result = 1;
    }
    return result;
}

extern "C" int KyoshinHeap_Register38(void* p1, void* p2, void* p3) {
    int result = 0;
    if (p1 != 0) {
        CtrlObjectParam_WriteArtsListEntry(&sHeapList38, p1, p2, p3);
        result = 1;
    }
    return result;
}

void KyoshinHeap_Free38(void* p) {
    if (p == 0) return;
    CtrlObjectParam_MergeArtsListNode(&sHeapList38, p);
}

void KyoshinHeap_Reset38(void) {
    CtrlObjectParam_GetArtsListMaxSize(reinterpret_cast<cf::CtrlObjectParamArtsList*>(&sHeapList38));
}

u32 KyoshinHeap_GetCount38() {
    return CtrlObjectParam_GetArtsListTotalSize(&sHeapList38) / 774144;
}

int KyoshinHeap_GetActive54() {
    KyoshinHeap* heap = KyoshinHeap::getInstance();
    return heap->field_0x54 != 0 ? heap->field_0x54
                                           : heap->field_0x58;
}

u32 KyoshinHeap_GetSize500000(){ return 0x500000; }

int KyoshinHeap_GetField58() {
    return KyoshinHeap::getInstance()->field_0x58;
}

extern "C" int KyoshinHeap_AllocNode(int size, int arg2) {
    if (size == 0) return 0;
    KyoshinHeap* g = KyoshinHeap::getInstance();
    if (g->field_0x54 != 0) {
        KyoshinHeap_Free78((void*)g->field_0x54);
        g->field_0x54 = 0;
    }
    if (g->field_0x58 == 0) {
        int h = (int)CtrlObjectParam_AllocArtsListNode(&sHeapList78, 0x500000, 0);
        g->field_0x58 = h;
        if (h != 0) {
            CtrlObjectParam_WriteArtsListEntry(&sHeapList78, (void*)h, (void*)2, (void*)0x99999999);
        }
    }
    int r;
    if (size > 0) {
        r = (int)CtrlObjectParam_AllocArtsListNode(&sHeapList78, size, arg2);
    } else {
        r = func_800A36A4(&sHeapList78, -size, arg2);
    }
    if (arg2 != 0 && r != 0) {
        KyoshinHeap_Free78((void*)r);
    }
    return r;
}

extern "C" int KyoshinHeap_Contains78(u32 param) {
    if (param == 0) return 0;
    u32 start = (u32)sHeapList78.buf;
    u32 size = sHeapList78.field_0C;
    u32 end = start + size;
    int result = 0;
    if (start <= param && param < end) {
        result = 1;
    }
    return result;
}

extern "C" int KyoshinHeap_HasActive54() {
    KyoshinHeap* heap = KyoshinHeap::getInstance();
    return heap->field_0x54 != 0;
}

int KyoshinHeap_GetField54() {
    KyoshinHeap* g = KyoshinHeap::getInstance();
    if (g->field_0x54 != 0) {
        return g->field_0x54;
    }
    KyoshinHeap* heap = KyoshinHeap::getInstance();
    CtrlObjectParam_InitArtsListEntry(&sHeapList78, heap->field_0x28, 0x70E800, 4);
    heap->field_0x54 = 0;
    heap->field_0x58 = 0;
    int h = (int)CtrlObjectParam_AllocArtsListNode(&sHeapList78, 0x700000, 0);
    g->field_0x54 = h;
    CtrlObjectParam_WriteArtsListEntry(&sHeapList78, (void*)h, (void*)2, (void*)0x11111111);
    return g->field_0x54;
}

extern "C" int KyoshinHeap_Register78(void* p1, void* p2, void* p3) {
    int result = 0;
    if (p1 != 0) {
        CtrlObjectParam_WriteArtsListEntry(&sHeapList78, p1, p2, p3);
        result = 1;
    }
    return result;
}

extern "C" void KyoshinHeap_Free78(void* p)
{
    if (p != 0) {
        CtrlObjectParam_MergeArtsListNode(&sHeapList78, p);
    }
}

void KyoshinHeap_Reset78Stage() {
    KyoshinHeap* g = KyoshinHeap::getInstance();
    CtrlObjectParam_InitArtsListEntry(&sHeapList78, g->field_0x28, 0x70E800, 4);
    g->field_0x54 = 0;
    g->field_0x58 = 0;
}

static inline void KyoshinHeap_Free58(void* p) {
    if (p != 0) {
        CtrlObjectParam_MergeArtsListNode(&sHeapList58, p);
    }
}

void KyoshinHeap_Reset58Stage() {
    KyoshinHeap* g = KyoshinHeap::getInstance();
    CtrlObjectParam_InitArtsListEntry(&sHeapList58, g->field_0x24, 0xD00800, 5);
    g->field_0x10 = 0;
    g->field_0x14 = 0;
    g->field_0x18 = 0;
    g->field_0x34 = 0;
    g->field_0xB0 = 0;
}

extern "C" void KyoshinHeap_AllocFld10(int index) {
    KyoshinHeap* g = KyoshinHeap::getInstance();
    if (g->field_0x10 != 0) {
        KyoshinHeap_Free58((void*)g->field_0x10);
    }
    u32 r;
    if (index == 0) {
        r = 0;
    } else if (index > 0) {
        r = (int)CtrlObjectParam_AllocArtsListNode(&sHeapList58, index, 0);
    } else {
        r = func_800A36A4(&sHeapList58, -index, 0);
    }
    g->field_0x10 = r;
}

extern "C" void KyoshinHeap_AllocFld14(int index) {
    KyoshinHeap* g = KyoshinHeap::getInstance();
    if (g->field_0x14 != 0) {
        KyoshinHeap_Free58((void*)g->field_0x14);
    }
    u32 r;
    if (index == 0) {
        r = 0;
    } else if (index > 0) {
        r = (int)CtrlObjectParam_AllocArtsListNode(&sHeapList58, index, 0);
    } else {
        r = func_800A36A4(&sHeapList58, -index, 0);
    }
    g->field_0x14 = r;
}

extern "C" void KyoshinHeap_AllocFld18(int index) {
    KyoshinHeap* g = KyoshinHeap::getInstance();
    if (g->field_0x18 != 0) {
        KyoshinHeap_Free58((void*)g->field_0x18);
    }
    u32 r;
    int neg = -index;
    if (neg == 0) {
        r = 0;
    } else if (neg > 0) {
        r = (int)CtrlObjectParam_AllocArtsListNode(&sHeapList58, neg, 0);
    } else {
        r = func_800A36A4(&sHeapList58, index, 0);
    }
    g->field_0x18 = r;
}

extern "C" void KyoshinHeap_AllocFld34(int index) {
    KyoshinHeap* g = KyoshinHeap::getInstance();
    if (g->field_0x34 != 0) {
        KyoshinHeap_Free58((void*)g->field_0x34);
    }
    u32 r;
    int neg = -index;
    if (neg == 0) {
        r = 0;
    } else if (neg > 0) {
        r = (int)CtrlObjectParam_AllocArtsListNode(&sHeapList58, neg, 0);
    } else {
        r = func_800A36A4(&sHeapList58, index, 0);
    }
    g->field_0x34 = r;
    g->field_0xB0 = index;
}

int KyoshinHeap_GetFieldAC() {
    return KyoshinHeap::getInstance()->field_0xAC;
}


int KyoshinHeap_GetField50() {
    return KyoshinHeap::getInstance()->field_0x50;
}

int KyoshinHeap_GetField38() {
    return KyoshinHeap::getInstance()->field_0x38;
}

int KyoshinHeap_GetField3C() {
    return KyoshinHeap::getInstance()->field_0x3C;
}

int KyoshinHeap_GetField40() {
    return KyoshinHeap::getInstance()->field_0x40;
}

int KyoshinHeap_GetField44() {
    return KyoshinHeap::getInstance()->field_0x44;
}

int KyoshinHeap_GetField4C(int index) {
    KyoshinHeap* g = KyoshinHeap::getInstance();
    if (index == 0) {
        return g->field_0x4C;
    }
    if (index == 1) {
        return g->field_0x4C + 0x20000;
    }
    return 0;
}




// .sbss stage state (retail 0x80663E98..0x80663EC8).  sKyoshinHeapInitialized is the
// singleton-init byte flag defined above; the retail slot for it spans eight
// bytes (symbol size 8), so lbl_eu_80663EA0 is declared 8-aligned to keep the
// remaining retail symbols at their retail offsets.  All-zero storage; only
// the flag is referenced from this TU today.
__attribute__((aligned(8))) s8 lbl_eu_80663EA0;
u32 lbl_eu_80663EA4;
s8  lbl_eu_80663EA8;
u32 lbl_eu_80663EAC;
s8  lbl_eu_80663EB0;
u32 lbl_eu_80663EB4;
s8  lbl_eu_80663EB8;
u32 lbl_eu_80663EBC;
s8  lbl_eu_80663EC0;
u32 lbl_eu_80663EC4;
