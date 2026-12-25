#pragma once

#include "monolib/vm/yvm_types.h"

//Utility functions/macros

//Q20.12 fixed point macros (20 integer bits, 12 fraction bits)
#define FIXED_TO_INT(x) ((x) >> 12)
#define INT_TO_FIXED(x) ((x) << 12)

//Utility pointer functions

static inline void* getSectionEntriesPtr(SBSectionHeader* header){
    return (void*)((char*)header + header->entriesOffset);
}

static inline void* getRelativePtr(void* header){
    return (void*)((char*)header + *(u32*)header);
}

static inline void adjustSectionPtr(void* pBase, void* pPtr){
    *(u8**)pPtr += (u32)pBase;
}

/* Retail copies a byte, a byte, a word and a halfword, in this order; a plain struct
assignment gives two words. The source argument is const: retail reads its type again
after the caller has tested it, and the compiler does not merge a const with a
non-const load. */
static inline void copyArg(VMArg* lhs, const VMArg* rhs){
    lhs->type = rhs->type;
    *((u8*)lhs + 1) = *((const u8*)rhs + 1);
    *(u32*)&lhs->aux = *(const u32*)&rhs->aux;
    *(u16*)((u8*)lhs + 6) = *(const u16*)((const u8*)rhs + 6);
}

static inline void saveArg(VMThread* pThread, VMArg* pArg, int index){
    copyArg(&pThread->exceptionArgs[index], pArg);
}

static inline void setThreadSleepFlag(VMThread* pThread, BOOL state){
    if(state == TRUE) pThread->flags |= 0x80000000;
    else pThread->flags &= ~0x80000000;
}
