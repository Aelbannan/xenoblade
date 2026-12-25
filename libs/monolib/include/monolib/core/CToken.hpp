#pragma once

#include <types.h>

namespace ml {
struct CVec3;
}

// Token types; the order is that of the format identifiers in CToken.cpp.
enum ETokenType {
    TOKEN_FLOAT = 1,  // %f
    TOKEN_INT = 2,    // %d
    TOKEN_HEX = 3,    // %x
    TOKEN_VEC3 = 4,   // %v3
    TOKEN_VA = 5,     // %va
    TOKEN_VEC4 = 6,   // %v4
    TOKEN_INT3 = 7,   // %i3
    TOKEN_INT4 = 8,   // %i4
    TOKEN_RECT = 9,   // %rect
    TOKEN_STRING = 10 // %s
};

// Parsed value of one format field.
union CTokenValue {
    f32 f[4]; // TOKEN_FLOAT, TOKEN_VEC3, TOKEN_VEC4 and, converted, TOKEN_INT3 and TOKEN_INT4
    int i;    // TOKEN_INT
    u32 hex;  // TOKEN_HEX
    s16 rect[4];
    char str[0x100];
};

class CToken {
public:
    CToken();
    virtual ~CToken();

    static u32 parseHexToken(const char* pStr);
    void clear();
    void findTokenName(char* pOutBuffer, int bufferLen, const char* pName);
    char* extractWordAt(const char* pInput, int tokenIndex);
    // pFormat is not const: the code of retail reads every character again after the test, and with const it does not.
    // So the keys of the script commands are char*, too.
    bool matchKeyWords(char* pFormat, const char* pText);
    // Parsed value `index`, for a handler that knows the format of its command.
    f32 getFloatParam(int index);
    ml::CVec3* getVec3Param(int index); // name-guess: both callers read a vector

    //0x0: vtable
    char m_word[0x100];       //0x4: last word returned by extractWordAt
    CTokenValue m_values[16]; //0x104: parsed value of each format field
    CTokenValue* m_data[16];  //0x1104: pointers into m_values
    s16 m_types[16];          //0x1144: token type of each value (ETokenType)
    s16 m_count;              //0x1164: number of parsed values
};
