#pragma once

#include <types.h>
#include "kyoshin/code_800AA008.hpp"

// name-guess: the functions that dispatchTextCallbacks calls. One of them can set continueFlag to be called again.
struct CmTextCallbackTable {
    CmTextCallbackTable() : activeIndex(0), continueFlag(0) {}

    void (*fns[8])(void);   // 0x00 - 0x1F  callback pointers
    u32 activeIndex;        // 0x20  active slot index
    u8 continueFlag;        // 0x24  continue flag
};
extern CmTextCallbackTable sCmTextCallbackTable;

// A file of the table: the hash of its path, the number given with it and its place in the order of reading.
struct TextEntry {
    u32 hash;      // 0x00  parseTokenFile(path) result
    u16 id;        // 0x04  atoi(value) when provided (name-guess: RegisterEntry's id)
    u16 seq;       // 0x06  buf->cntAll at registration (name-guess: RegisterEntry's seq)
};

// The files of a scenario script in six sets, one for each keyword, with the number of files in each. Size 0x628.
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

// Reads a scenario script: the table to fill, the text and the place in it. The names are guesses.
struct CmTextProc {
    int ReadWord(char* out, int maxLen);
    void RegisterEntry(int key, const char* name, const char* value);
    void ParseTextBuffer(const char* text, CmTextTable* buf);

    CmTextTable* buf;      // 0x00
    const char* base;      // 0x04
    const char* cursor;    // 0x08
    u32 mStatus;           // 0x0C name-guess: fourth word of the 0x10-byte retail record
};
extern CmTextProc sCmTextParseState;

// A keyword of the script and the set its files go to.
struct TextKeyword {
    const char* word;      // 0x00
    u32 id;                // 0x04
};
extern TextKeyword sCmTextKeywords[6];

// Cue-script parser (names are guesses).
int decodeSjisChar(const char* str, int* type, int* len);
int splitLineIntoWords(char* str, char** out, int maxLen); // out: start of each word
void parseTextTable(const char* text, CmTextTable* buf);
void initTextCallbacks();
void registerTextCallback(void (*callback)(), u8 flag);
void dispatchTextCallbacks();
// Debug text print (x, y, format, ...), empty in retail.
void textDebugPrint(...);
