#include <string.h>
#include <stdlib.h>
#include "PowerPC_EABI_Support/MSL_C/MSL_Common/extras.h"

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CmTextProc.hpp"

void defaultTextCallback(void);

// Decodes the character at `str`: type 1 for one byte, 2 for a two-byte Shift-JIS character, 3 for the end of the line
// or of the text, and its length in bytes. Returns the character.
// Lead bytes are 0x81-0x9f and 0xe0-0xef, trail bytes 0x40-0x7e and 0x80-0xfc. The test of the second range is returned
// as a value: an if changes the code.
static bool isLeadByte(unsigned char c) {
    bool r;
    if ((unsigned char)(c + 0x7f) <= 0x1e) {
        r = true;
    } else {
        r = (unsigned char)(c + 0x20) <= 0x0f;
    }
    return r;
}
static bool isTrailByte(unsigned char c) {
    bool r;
    if ((unsigned char)(c + 0xc0) <= 0x3e) {
        r = true;
    } else {
        r = (unsigned char)(c + 0x80) <= 0x7c;
    }
    return r;
}

int decodeSjisChar(const char* str, int* type, int* len) {
    unsigned char c = (unsigned char)str[0];
    if (isLeadByte(c)) {
        if (isTrailByte((unsigned char)str[1])) {
            *len = 2;
            *type = 2;
            return ((unsigned char)str[0] << 8) | (unsigned char)str[1];
        }
    }
    if (c == (unsigned char)'\n') {
        *len = 1;
        *type = 3;
        return '\n';
    }
    if (c == (unsigned char)'\r' && (unsigned char)str[1] == (unsigned char)'\n') {
        *len = 2;
        *type = 3;
        return '\n';
    }
    if (c == 0) {
        *len = 1;
        *type = 3;
        return 0;
    }
    *len = 1;
    *type = 1;
    return (unsigned char)str[0];
}

// Splits a line of the script into words and stores a pointer to each in `out`. Words begin at a letter or a two-byte
// character and end at a space or tab; `#` and `//` start a comment. The buffer is changed: the separators become 0.
// Returns the number of words, maxLen is not used. name-guess
int splitLineIntoWords(char* str, char** out, int maxLen) {
    int count = 0;
    char* s = str;
    int inWord = 0;
    while ((u8)s[0] != 0) {
        int type, lenz;
        int ch = decodeSjisChar(s, &type, &lenz);
        if (type == 1) {
            if ((u16)ch == '#') break;
            if ((u16)ch == '/' && (u8)s[1] == '/') break;
            u16 c = (u16)ch;
            if (c == ' ' || c == '\t') {
                if (inWord) s[0] = 0;
                inWord = 0;
            } else if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
                if (!inWord) {
                    out[count] = s;
                    inWord = 1;
                    count++;
                }
            }
        } else if (type == 2) {
            if (!inWord) {
                out[count] = s;
                inWord = 1;
                count++;
            }
        } else {
            break;
        }
        s += lenz;
    }
    s[0] = 0;
    return count;
}


/// Read the next whitespace-delimited word out of the cursor at `this->cursor`
/// into `out`, stopping at a newline or when `maxLen` characters have been
/// consumed.  Returns 1 if something was consumed, 0 if the cursor is empty.
int CmTextProc::ReadWord(char* out, int maxLen) {
    char* o = out;
    if ((u8)this->cursor[0] == 0) {
        out[0] = 0;
        return 0;
    }
    int pos = 0;
    int result = 1;
    while ((u8)this->cursor[0] != 0) {
        int type, lenz;
        u32 ch = decodeSjisChar(this->cursor, &type, &lenz);
        pos += lenz;
        if (pos >= maxLen) {
            result = 0;
            break;
        }
        if (type == 1) {
            *o++ = *this->cursor++;
        } else if (type == 2) {
            *o++ = *this->cursor++;
            *o++ = *this->cursor++;
        } else if (type == 3) {
            if ((u16)ch == 0) break;
            this->cursor += lenz;
            break;
        }
    }
    o[0] = 0;
    return result;
}


// Enters a file name with an id into the table that the key (0-5) selects; key 0 has a single entry. `value` is an
// optional number.
void CmTextProc::RegisterEntry(int key, const char* name, const char* value) {
    u32 hash = parseTokenFile(name);
    if (hash == 0) return;
    u16 seq = this->buf->cntAll;
    u16 id = 0;
    if (value != nullptr) {
        id = atoi(value);
    }
    if (key == 0) {
        TextEntry* e = &this->buf->set0[this->buf->cnt0++];
        e->hash = hash;
        e->id = id;
        e->seq = seq;
    } else if (key == 1) {
        TextEntry* e = &this->buf->set1[this->buf->cnt1++];
        e->hash = hash;
        e->id = id;
        e->seq = seq;
    } else if (key == 2) {
        TextEntry* e = &this->buf->set2[this->buf->cnt2++];
        e->hash = hash;
        e->id = id;
        e->seq = seq;
    } else if (key == 3) {
        TextEntry* e = &this->buf->set3[this->buf->cnt3++];
        e->hash = hash;
        e->id = id;
        e->seq = seq;
    } else if (key == 4) {
        TextEntry* e = &this->buf->set4[this->buf->cnt4++];
        e->hash = hash;
        e->id = id;
        e->seq = seq;
    } else if (key == 5) {
        TextEntry* e = &this->buf->set5[this->buf->cnt5++];
        e->hash = hash;
        e->id = id;
        e->seq = seq;
    }
}

// Routes to CmTextProc::ParseTextBuffer on the global flag record, passing
// its two arguments through unchanged.
void parseTextTable(const char* text, CmTextTable* buf) {
    sCmTextParseState.ParseTextBuffer(text, buf);
}


/// Parse a cue-script text buffer into the table owned by `this`.  Each line is
/// a keyword token followed by up to two parameters (`KEYWORD name value`); the
/// keyword must appear in the sCmTextKeywords dispatch table.  `buf` receives
/// the 0x628-byte table that gets filled.
void CmTextProc::ParseTextBuffer(const char* text, CmTextTable* buf) {
    if (buf == nullptr) return;
    this->buf = buf;
    memset(buf, 0, 0x628);
    this->base = text;
    this->cursor = text;
    char* names[0x10];
    for (;;) {
        char token[0x100];
        if (!ReadWord(token, 0xff)) return;
        // Comment markers: '#' starts a comment, as does '//'.
        if ((int)(u8)token[0] == 0x23) continue;
        if ((int)(u8)token[0] == 0x2f && (int)(u8)token[1] == 0x2f) continue;
        names[2] = nullptr;
        names[1] = nullptr;
        if (!splitLineIntoWords(token, names, 0x10)) continue;
        // Look the keyword up in the dispatch table; unknown keywords are skipped.
        int id = -1;
        for (u32 i = 0; i < 6; i++) {
            if (stricmp(names[0], sCmTextKeywords[i].word) == 0) {
                id = (int)sCmTextKeywords[i].id;
                break;
            }
        }
        if (id == -1) continue;
        if (id != 5) this->buf->cntAll++;
        RegisterEntry(id, names[1], names[2]);
    }
}


// Prints nothing.
void textDebugPrint(...) {}



// (Re)initialise the callback table: clear every slot, reset the active index
// and flag, then install the default no-op callback in slot 0.
void initTextCallbacks() {
    sCmTextCallbackTable.activeIndex = 0;
    sCmTextCallbackTable.continueFlag = 0;
    memset(&sCmTextCallbackTable, 0, sizeof(sCmTextCallbackTable.fns));
    sCmTextCallbackTable.fns[sCmTextCallbackTable.activeIndex] = defaultTextCallback;
}


// Register a callback into the table slot selected by activeIndex and set the
// continue flag that the dispatch loop dispatchTextCallbacks checks.
void registerTextCallback(void (*callback)(void), u8 flag) {
    sCmTextCallbackTable.fns[sCmTextCallbackTable.activeIndex] = callback;
    sCmTextCallbackTable.continueFlag = flag;
}



// Dispatch loop: while the active callback slot is populated, clear the
// continue flag, invoke the callback, and keep iterating if the callback
// re-set the flag.
void dispatchTextCallbacks() {
    if (sCmTextCallbackTable.fns[sCmTextCallbackTable.activeIndex] != nullptr) {
        do {
            sCmTextCallbackTable.continueFlag = 0;
            sCmTextCallbackTable.fns[sCmTextCallbackTable.activeIndex]();
        } while (sCmTextCallbackTable.continueFlag != 0);
    }
}



// Entry of sCmTextCallbackTable for slots without a function.
void defaultTextCallback(void) {}


// ---------------------------------------------------------------------------

// name-guess: the parser of parseTextTable.
CmTextProc sCmTextParseState;
// name-guess
CmTextCallbackTable sCmTextCallbackTable;

// name-guess: keywords of the script and their functions (ParseTextBuffer).
TextKeyword sCmTextKeywords[6] = {
    { "chr", 0x0 },
    { "anm", 0x1 },
    { "obj", 0x2 },
    { "effect", 0x3 },
    { "mapse", 0x4 },
    { "pack", 0x5 },
};
