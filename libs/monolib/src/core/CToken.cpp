#include "monolib/core/CToken.hpp"
#include <cstring>
#include <stdlib.h>

// Format identifiers understood by findTokenName and matchKeyWords. The index
// in this table is the token type.
static const char* sTokenFormatStrings[12] = {
    "????", "%f", "%d", "%x", "%v3", "%va",
    "%v4", "%i3", "%i4", "%rect", "%s", 0,
};

// .rodata 0x80522558: token-size table for findTokenName's lookup.
// name-guess: length of each format identifier above; 0 terminates the walk.
static const u32 sTokenNameLengths[12] = {
    4, 2, 2, 2, 3, 3, 3, 3, 3, 5, 2, 0,
};

// NOTE: retail findTokenName reads the CToken format-string table (.data)
// with the size table sTokenNameLengths (.rodata, 12th entry 0 = terminator)
// -- there is no TU-local Vtx* attribute-name table (the old kAttributeNames
// array was decomp-invented and polluted .rodata; removed so CToken.o matches
// its retail .rodata 0x30 range).

u32 CToken::parseHexToken(const char* cursor) {
    // Parses a hex string (with "0x" prefix) into a u32.
    u32 value = 0;
    int digits = 2;
    u32 place = 1;
    int hexLen;

    if (cursor[0] != '0') goto end;
    if (cursor[1] != 'x') goto end;

    while (static_cast<u8>(cursor[digits] - '0') <= 9 ||
           static_cast<u8>(cursor[digits] - 'a') <= 5) {
        digits++;
    }

    {
        hexLen = digits - 1;
        for (int i = hexLen; i >= 2; i--) {
            u8 hexDigit = cursor[i];
            u32 digit;
            if (static_cast<u8>(hexDigit - '0') <= 9) {
                digit = static_cast<s8>(hexDigit) - '0';
            } else {
                digit = static_cast<s8>(hexDigit) - 0x57;
            }
            value += digit * place;
            place *= 16;
        }
    }

end:
    return value;
}

CToken::CToken() {
    m_count = 0;
    for (int i = 0; i < 16; i++) {
        m_data[i] = 0;
    }
}

CToken::~CToken() {
}

void CToken::clear() {
    // Resets the token data (same as constructor initialization)
    m_count = 0;
    for (int i = 0; i < 16; i++) {
        m_data[i] = 0;
    }
}

void CToken::findTokenName(char* pOutBuffer, int bufferLen, const char* pName) {
    // Looks up a name in the format-string table (retail layout: pointer
    // table sTokenFormatStrings + size table sTokenNameLengths, whose 12th
    // entry (0) terminates the walk). If found, writes the matching index byte to
    // pOutBuffer. If not found, copies the original name and null-terminates
    // at the name's length.
    const char** format = sTokenFormatStrings;
    const u32* length = sTokenNameLengths;
    int i = 0;
    u32 nameLen = strlen(pName);

    for (; *format != 0; format++, length++, i++) {
        if (*length == nameLen &&
            strncmp(*format, pName, nameLen) == 0) {
            pOutBuffer[0] = static_cast<char>(i);
            return;
        }
    }

    // No match found - copy original name into output buffer
    strncpy(pOutBuffer, pName, bufferLen);
    pOutBuffer[nameLen] = '\0';
}

char* CToken::extractWordAt(const char* pInput, int tokenIndex) {
    // Copies the tokenIndex-th whitespace-separated word of pInput into the
    // 0x100-byte buffer at +0x4 and returns it (empty when out of range).
    int len = 0;
    m_word[0] = '\0';
    for (; tokenIndex >= 0; tokenIndex--) {
        while (*pInput != '\0') {
            if (*(u8*)pInput > 0x20) {
                break;
            }
            pInput++;
        }
        if (*pInput == '\0') {
            return m_word;
        }
        while (static_cast<u8>(*pInput) > 0x20U) {
            if (tokenIndex <= 0) {
                m_word[len++] = *pInput++;
            } else {
                pInput++;
            }
            if (len >= 0x100) {
                m_word[0xFF] = '\0';
                return m_word;
            }
        }
        if (tokenIndex <= 0) {
            m_word[len] = '\0';
            return m_word;
        }
    }
    return m_word;
}

// Copies the next word of the format string into pOut and moves pFormat past
// it. Returns false at the end of the string.
static inline bool getFormatWord(char*& pFormat, char* pOut) {
    s16 length = 0;
    for (;;) {
        if (*pFormat == '\0') {
            return false;
        }
        if (*(const u8*)pFormat > 0x20) {
            break;
        }
        pFormat++;
    }
    do {
        *pOut = *pFormat;
        pOut++;
        pFormat++;
        if (*(const u8*)pFormat <= 0x20) {
            break;
        }
        length++;
    } while (length < 0x100);
    *pOut = '\0';
    return true;
}

// Matches the words of pText against the words of pFormat. A format identifier
// parses one or more words into the value table; any other word must be equal.
bool CToken::matchKeyWords(char* pFormat, const char* pText) {
    char formats[16][0x100];
    s16 n = 0;
    s16 i;
    s16 word = 0;

    m_count = 0;
    for (int j = 0; j < 16; j++) {
        formats[j][0] = '\0';
    }

    do {
        char name[0x100];
        if (!getFormatWord(pFormat, name)) {
            break;
        }
        findTokenName(formats[n], 0x100, name);
        n++;
    } while (n < 16);

    for (i = 0; i < 16; i++) {
        if (formats[i][0] == '\0') {
            break;
        }
        if (static_cast<u8>(formats[i][0]) < 0x20) {
            switch (formats[i][0]) {
                case TOKEN_FLOAT:
                    if (static_cast<u8>(*extractWordAt(pText, word)) > 0x20) {
                        *reinterpret_cast<f32*>(m_values[i]) = atof(extractWordAt(pText, word));
                        word++;
                        m_data[m_count] = m_values[i];
                        m_types[m_count] = formats[i][0];
                        m_count++;
                    } else {
                        return false;
                    }
                    break;
                case TOKEN_INT:
                    if (static_cast<u8>(*extractWordAt(pText, word)) > 0x20) {
                        *reinterpret_cast<int*>(m_values[i]) = atoi(extractWordAt(pText, word));
                        word++;
                        m_data[m_count] = m_values[i];
                        m_types[m_count] = formats[i][0];
                        m_count++;
                    } else {
                        return false;
                    }
                    break;
                case TOKEN_HEX:
                    if (static_cast<u8>(*extractWordAt(pText, word)) > 0x20) {
                        *reinterpret_cast<u32*>(m_values[i]) = parseHexToken(extractWordAt(pText, word));
                        word++;
                        m_data[m_count] = m_values[i];
                        m_types[m_count] = formats[i][0];
                        m_count++;
                    } else {
                        return false;
                    }
                    break;
                case TOKEN_VEC3:
                    if (static_cast<u8>(*extractWordAt(pText, word)) > 0x20 &&
                        static_cast<u8>(*extractWordAt(pText, word + 1)) > 0x20 &&
                        static_cast<u8>(*extractWordAt(pText, word + 2)) > 0x20) {
                        reinterpret_cast<f32*>(m_values[i])[0] = atof(extractWordAt(pText, word));
                        reinterpret_cast<f32*>(m_values[i])[1] = atof(extractWordAt(pText, word + 1));
                        reinterpret_cast<f32*>(m_values[i])[2] = atof(extractWordAt(pText, word + 2));
                        word += 3;
                        m_data[m_count] = m_values[i];
                        m_types[m_count] = formats[i][0];
                        m_count++;
                    } else {
                        return false;
                    }
                    break;
                case TOKEN_VEC4:
                    if (static_cast<u8>(*extractWordAt(pText, word)) > 0x20 &&
                        static_cast<u8>(*extractWordAt(pText, word + 1)) > 0x20 &&
                        static_cast<u8>(*extractWordAt(pText, word + 2)) > 0x20 &&
                        static_cast<u8>(*extractWordAt(pText, word + 3)) > 0x20) {
                        reinterpret_cast<f32*>(m_values[i])[0] = atof(extractWordAt(pText, word));
                        reinterpret_cast<f32*>(m_values[i])[1] = atof(extractWordAt(pText, word + 1));
                        reinterpret_cast<f32*>(m_values[i])[2] = atof(extractWordAt(pText, word + 2));
                        reinterpret_cast<f32*>(m_values[i])[3] = atof(extractWordAt(pText, word + 3));
                        word += 4;
                        m_data[m_count] = m_values[i];
                        m_types[m_count] = formats[i][0];
                        m_count++;
                    } else {
                        return false;
                    }
                    break;
                case TOKEN_INT3:
                    if (static_cast<u8>(*extractWordAt(pText, word)) > 0x20 &&
                        static_cast<u8>(*extractWordAt(pText, word + 1)) > 0x20 &&
                        static_cast<u8>(*extractWordAt(pText, word + 2)) > 0x20) {
                        reinterpret_cast<f32*>(m_values[i])[0] = atoi(extractWordAt(pText, word));
                        reinterpret_cast<f32*>(m_values[i])[1] = atoi(extractWordAt(pText, word + 1));
                        reinterpret_cast<f32*>(m_values[i])[2] = atoi(extractWordAt(pText, word + 2));
                        word += 3;
                        m_data[m_count] = m_values[i];
                        m_types[m_count] = formats[i][0];
                        m_count++;
                    } else {
                        return false;
                    }
                    break;
                case TOKEN_INT4:
                    if (static_cast<u8>(*extractWordAt(pText, word)) > 0x20 &&
                        static_cast<u8>(*extractWordAt(pText, word + 1)) > 0x20 &&
                        static_cast<u8>(*extractWordAt(pText, word + 2)) > 0x20 &&
                        static_cast<u8>(*extractWordAt(pText, word + 3)) > 0x20) {
                        reinterpret_cast<f32*>(m_values[i])[0] = atoi(extractWordAt(pText, word));
                        reinterpret_cast<f32*>(m_values[i])[1] = atoi(extractWordAt(pText, word + 1));
                        reinterpret_cast<f32*>(m_values[i])[2] = atoi(extractWordAt(pText, word + 2));
                        reinterpret_cast<f32*>(m_values[i])[3] = atoi(extractWordAt(pText, word + 3));
                        word += 4;
                        m_data[m_count] = m_values[i];
                        m_types[m_count] = formats[i][0];
                        m_count++;
                    } else {
                        return false;
                    }
                    break;
                case TOKEN_RECT:
                    if (static_cast<u8>(*extractWordAt(pText, word)) > 0x20 &&
                        static_cast<u8>(*extractWordAt(pText, word + 1)) > 0x20 &&
                        static_cast<u8>(*extractWordAt(pText, word + 2)) > 0x20 &&
                        static_cast<u8>(*extractWordAt(pText, word + 3)) > 0x20) {
                        reinterpret_cast<s16*>(m_values[i])[0] = atoi(extractWordAt(pText, word));
                        reinterpret_cast<s16*>(m_values[i])[1] = atoi(extractWordAt(pText, word + 1));
                        reinterpret_cast<s16*>(m_values[i])[2] = atoi(extractWordAt(pText, word + 2));
                        reinterpret_cast<s16*>(m_values[i])[3] = atoi(extractWordAt(pText, word + 3));
                        word += 4;
                        m_data[m_count] = m_values[i];
                        m_types[m_count] = formats[i][0];
                        m_count++;
                    } else {
                        return false;
                    }
                    break;
                case TOKEN_STRING: {
                    const char* str = extractWordAt(pText, word);
                    if (static_cast<u8>(*str) > 0x20) {
                        strncpy(reinterpret_cast<char*>(m_values[i]), str, 0x100);
                        word++;
                        m_data[m_count] = m_values[i];
                        m_types[m_count] = formats[i][0];
                        m_count++;
                    } else {
                        return false;
                    }
                    break;
                }
            }
        } else if (strcmp(extractWordAt(pText, word), formats[i]) == 0) {
            word++;
        } else {
            return false;
        }
    }
    return true;
}
