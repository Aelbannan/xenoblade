#pragma once

#include <types.h>

// KyoshinHeap: the game's heap regions (CF_MEM1 / CF_MEM2 / CF_BDAT) and the
// stage block lists carved out of them. Defined in kyoshin/code_800A75FC.cpp.

void KyoshinHeap_Init();
void KyoshinHeap_Shutdown();

// Fixed allocations made by KyoshinHeap_CreateRegions (singleton state words).
void* KyoshinHeap_GetField10();
void* KyoshinHeap_GetField18();
void* KyoshinHeap_GetField34();
void* KyoshinHeap_GetField20();
void* KyoshinHeap_GetField1C();
void* KyoshinHeap_GetFieldA0();
void* KyoshinHeap_GetFieldA4();
void* KyoshinHeap_GetFieldA8();
void* KyoshinHeap_GetFieldAC();
void* KyoshinHeap_GetField50();
void* KyoshinHeap_GetField38();
void* KyoshinHeap_GetField3C();
void* KyoshinHeap_GetField40();
// Allocation of the common-archive heap region (state field +0x44);
// callers pass it straight to CDeviceFile::readCommonArchiveFile as the
// allocation handle (mtl::ALLOC_HANDLE, a u32).
u32 KyoshinHeap_GetField44();
void* KyoshinHeap_GetField4C(int index);

// Per-stage block addresses inside the +0x2C allocation.
extern "C" u32 KyoshinHeap_GetBaseTblPlus96k(int index);
extern "C" u32 KyoshinHeap_GetBaseTblRaw(int index);
extern "C" u32 KyoshinHeap_GetPtrTblA(unsigned int slot, unsigned int stage);
extern "C" u32 KyoshinHeap_GetPtrTblB(unsigned int slot, unsigned int stage);
u32 KyoshinHeap_GetBlk90Raw(int index);
u32 KyoshinHeap_GetBlk90Plus32k(int index);
u32 KyoshinHeap_GetBlk90PlusFA(int index);
u32 KyoshinHeap_GetBlk94(int index);
u32 KyoshinHeap_GetBlk98(int index);

// Stage list 0x38. A negative size allocates from the tail.
extern "C" void* KyoshinHeap_Alloc38(int size);
extern "C" int KyoshinHeap_Contains38(void* p);
extern "C" int KyoshinHeap_Register38(void* data, int index, u32 value);
void KyoshinHeap_Free38(void* p);
u32 KyoshinHeap_GetMaxSize38();
u32 KyoshinHeap_GetCount38();

// Stage list 0x78 and its 0x500000/0x700000 work buffers (+0x58 / +0x54).
void* KyoshinHeap_GetActive54();
u32 KyoshinHeap_GetSize500000();
void* KyoshinHeap_GetField58();
extern "C" void* KyoshinHeap_AllocNode(int size, int checkOnly);
extern "C" int KyoshinHeap_Contains78(void* p);
extern "C" int KyoshinHeap_HasActive54();
void* KyoshinHeap_GetField54();
extern "C" int KyoshinHeap_Register78(void* data, int index, u32 value);
extern "C" void KyoshinHeap_Free78(void* p, int flag);
void KyoshinHeap_Reset78Stage();

// Stage list 0x58: reallocates one of the +0x10/+0x14/+0x18/+0x34 buffers.
void KyoshinHeap_Reset58Stage();
extern "C" void* KyoshinHeap_AllocFld10(int size);
extern "C" void* KyoshinHeap_AllocFld14(int size);
extern "C" void* KyoshinHeap_AllocFld18(int size);
extern "C" void* KyoshinHeap_AllocFld34(int size);
