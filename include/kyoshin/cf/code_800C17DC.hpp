#pragma once

#include <types.h>
#include "kyoshin/code_800AA008.hpp"   // Tok_ParseFile: extern "C" there

// Callback table record (retail .bss 0x805739F8, size 0x28).
// Owns an array of callbacks invoked by CmText_DispatchCallbacks; activeIndex
// is the index of the "active" callback slot, continueFlag is the flag that a
// callback can set to keep the dispatch loop running.
// name-guess: activeIndex/continueFlag name the 0x20/0x24 words by their use
// as the fns[] index and the dispatch-loop repeat flag in this TU.
struct Unk805739F8 {
    Unk805739F8() : activeIndex(0), continueFlag(0) {}

    void (*fns[8])(void);   // 0x00 - 0x1F  callback pointers
    u32 activeIndex;        // 0x20  active slot index
    u8 continueFlag;        // 0x24  continue flag
};
// name-guess: no real retail name at 0x805739F8 (JP __vt__9CMdlMouth is a different
// 0x10-byte .data object); this 0x28-byte record owns the callback array and flags.
extern Unk805739F8 sCmTextCallbackTable;

// One parsed entry in the text/tips dispatch table: a filename hash plus an
// index/id word and a sequence number.  8 bytes, stored `stw pt, off; sth, off+4;
// sth, off+6`.
struct TextEntry {
    u32 hash;      // 0x00  Tok_ParseFile(path) result
    u16 id;        // 0x04  atoi(value) when provided (name-guess: RegisterEntry's id)
    u16 seq;       // 0x06  buf->cntAll at registration (name-guess: RegisterEntry's seq)
};

// The 0x628-byte parsed-scenario/table buffer owned by CmTextProc::buf.
// Six sets of TextEntry arrays sit at disjoint offsets; each set has an index
// counter in the 0x618-0x622 region and a shared total counter at 0x624.
struct CmTextTable {
    TextEntry set0[0x20];  // 0x000
    TextEntry set1[0x20];  // 0x100
    TextEntry set2[0x40];  // 0x200
    TextEntry set3[0x40];  // 0x400
    TextEntry set4[0x02];  // 0x600
    TextEntry set5[0x01];  // 0x610
    u16 cnt0;              // 0x618
    u16 cnt1;              // 0x61a
    u16 cnt2;              // 0x61c
    u16 cnt3;              // 0x61e
    u16 cnt4;              // 0x620
    u16 cnt5;              // 0x622
    u16 cntAll;            // 0x624
    u16 pad_626;           // 0x626
}; // size 0x628

// Parser state: the table being filled, the original line base, and the
// read cursor advanced by func_800C1A18 as lines/tokens are consumed.
struct CmTextProc {
    // name-guess: member names are the CmText_* behavioural names with the
    // CmText_ prefix dropped; retail symbols are flat placeholder names.
    int ReadWord(char* out, int maxLen);
    void RegisterEntry(int key, const char* name, const char* value);
    void ParseTextBuffer(const char* text, CmTextTable* buf);

    CmTextTable* buf;      // 0x00
    const char* base;      // 0x04
    const char* cursor;    // 0x08
    u32 mStatus;           // 0x0C name-guess: fourth word of the 0x10-byte retail record
};
// name-guess: no real retail name at 0x805739E8 (JP lbl_805739E8 is a string label);
// the static-proc parser state is this 0x10-byte CmTextProc record.
extern CmTextProc sCmTextParseState;

// Keyword dispatch table (retail .data 0x8052A528): maps a scenario keyword
// string to an id 0-5 selecting which TextEntry set to write into.
struct TextKeyword {
    const char* word;      // 0x00
    u32 id;                // 0x04
};
// name-guess: no real retail name at 0x8052A528 (JP has no object at this address);
// this six-entry table maps scenario keyword strings to CmTextTable set ids.
extern TextKeyword sCmTextKeywords[6];

// cf cue-script decoder routines (this TU).  Retail symbols are unmangled C
// names, so the declarations use C linkage and the definitions in the TU
// below are written without a redundant extern "C".
// name-guess: the CmText_* names are behavioural names for flat symbols in
// config/{us,eu,jp}/symbols.txt (0x800C2224/2460/2578/270C in US); no original
// source spelling or C++ mangling survives, so the roles come from their bodies.
extern "C" {
int CmText_DecodeSjisChar(const char* str, int* type, int* len);
int CmText_SplitLineIntoWords(char* str, char** out, int maxLen);  // name-guess: splits a cue-script line into word-start pointers (see TU)
void CmText_ParseWithStaticProc(const char* text, CmTextTable* buf);
void CmText_RegisterCallback(void (*callback)(void), u8 flag);
}
// Debug text print (x, y, format, ...), empty in retail.
void CmText_VariadicNoop(...);
