#include "kyoshin/ResToken.hpp"

#include <cstring>
#include <cstdio>

#include "monolib/util/CPathUtil.hpp"

// The numbers in a file name: how many digits each has. name-guess
enum TokenDigits {
    DIGITS_3 = 0,
    DIGITS_3_3 = 1,
    DIGITS_2_2_2 = 2,
    DIGITS_2_3 = 3,
    DIGITS_2_2 = 4,
    DIGITS_LAST_3_3 = 5, // the second and the third number
    DIGITS_2_3_3 = 6,
    DIGITS_2_2_OR_2_2_2 = 7, // the third number only when it is not 0
    DIGITS_2 = 8
};

// One resource name format: two-letter prefix, directory, extension and how the
// packed parameters are printed (the cases of appendTokenText).
struct FormatEntry {
    u16 id;
    u8 formatType; // TokenDigits
    u8 kind;    // never read here; 1 = models, maps and sounds, 2 = effects, 4 = music
    const char* name;
    const char* directory;
    const char* suffix;
};

// Indexed by the top five bits of a packed token.
FormatEntry sTokFormatTable[0x1F] = {
    {0x00, DIGITS_3, 0, "", "", ""},
    {0x01, DIGITS_2_2, 1, "ma", "map/", ".dap"},
    {0x02, DIGITS_2_2_2, 1, "pc", "chr/jp/pc/", ".chr"},
    {0x03, DIGITS_2_2_2, 1, "np", "chr/jp/np/", ".kp"},
    {0x04, DIGITS_2_2_2, 1, "en", "chr/jp/en/", ".kp"},
    {0x05, DIGITS_2_2, 1, "wp", "chr/jp/wp/", ".chr"},
    {0x06, DIGITS_2_2_2, 1, "oj", "chr/jp/oj/", ".kp"},
    {0x07, DIGITS_2_2_2, 1, "mp", "chr/jp/pc/", ".mca"},
    {0x08, DIGITS_2_2_2, 1, "mn", "chr/jp/pc/", ".mca"},
    {0x09, DIGITS_2_2_2, 1, "me", "chr/jp/en/", ".mca"},
    {0x0A, DIGITS_2_2_2, 1, "mo", "chr/jp/mo/", ".mca"},
    {0x0B, DIGITS_2_2, 1, "mw", "chr/jp/wp/", ".mca"},
    {0x0C, DIGITS_2_2_OR_2_2_2, 1, "em", "eff/em/", ".rec"},
    {0x0D, DIGITS_3_3, 2, "eg", "eff/eg/", ".rec"},
    {0x0E, DIGITS_2, 2, "er", "eff/rec/er/", ".rec"},
    {0x0F, DIGITS_2_2, 2, "ep", "eff/rec/ep/", ".rec"},
    {0x10, DIGITS_2_2_2, 2, "ee", "eff/rec/en/", ".rec"},
    {0x11, DIGITS_2_2_2, 2, "el", "eff/rec/el/", ".rec"},
    {0x12, DIGITS_2, 1, "ss", "snd/se/", ".se"},
    {0x13, DIGITS_2_2, 1, "sm", "snd/se/", ".se"},
    {0x14, DIGITS_2_2, 1, "sp", "snd/se/pc/", ".se"},
    {0x15, DIGITS_2_2_2, 1, "se", "snd/se/", ".kp"},
    {0x16, DIGITS_2_2_2, 1, "sn", "snd/se/", ".kp"},
    {0x17, DIGITS_3, 4, "fl", "snd/bgm/fl/", ".bgm"},
    {0x18, DIGITS_3, 4, "ve", "snd/bgm/ve/", ".bgm"},
    {0x19, DIGITS_3, 4, "bt", "snd/bgm/bt/", ".bgm"},
    {0x1A, DIGITS_3, 4, "dn", "snd/bgm/dn/", ".bgm"},
    {0x1B, DIGITS_3, 4, "tw", "snd/bgm/tw/", ".bgm"},
    {0x1C, DIGITS_2_3_3, 1, "vs", "script/vs/", ".t"},
    {0x1D, DIGITS_2_2, 1, "md", "map/md/", ".kp"},
    {0x1E, DIGITS_2_2_2, 1, "cc", "", ".kp"},
};

ml::FixStr<64> sTokFormatResBuf;


void appendTokenText(ml::FixStr<64>& buf, int type, u32 number1, u32 number2, u32 number3) {
    char digits[0x100] = "";

    switch (type) {
    case DIGITS_2_2_2:
        sprintf(digits, "%02d%02d%02d", number1, number2, number3);
        break;
    case DIGITS_3:
        sprintf(digits, "%03d", number1);
        break;
    case DIGITS_2:
        sprintf(digits, "%02d", number1);
        break;
    case DIGITS_3_3:
        sprintf(digits, "%03d%03d", number1, number2);
        break;
    case DIGITS_LAST_3_3:
        sprintf(digits, "%03d%03d", number2, number3);
        break;
    case DIGITS_2_3_3:
        sprintf(digits, "%02d%03d%03d", number1, number2, number3);
        break;
    case DIGITS_2_3:
        sprintf(digits, "%02d%03d", number1, number2);
        break;
    case DIGITS_2_2:
        sprintf(digits, "%02d%02d", number1, number2);
        break;
    case DIGITS_2_2_OR_2_2_2:
        if (number3 == 0) {
            sprintf(digits, "%02d%02d", number1, number2);
        } else {
            sprintf(digits, "%02d%02d%02d", number1, number2, number3);
        }
        break;
    }

    buf += digits;
}
int ParseDigitStr(const char* str, int digitCount, int* out) {
    int result = 0;
    *out = 0;
    if (str != nullptr) {
        result = 1;
        if (digitCount == 1) {
            *out = str[0] - '0';
        } else if (digitCount == 2) {
            *out = (str[0] - '0') * 10 + (str[1] - '0');
        } else if (digitCount == 3) {
            *out = (str[0] - '0') * 100 + (str[1] - '0') * 10 + (str[2] - '0');
        } else if (digitCount == 4) {
            *out = (str[0] - '0') * 1000 + (str[1] - '0') * 100 + (str[2] - '0') * 10 + (str[3] - '0');
        } else {
            result = 0;
        }
    }
    return result;
}

u32 packToken08(u32 mapId, u32 areaId) {
    return (areaId << 10) | ((mapId << 20) | 0x08000000);
}

u32 packTokenE0(u32 a, u32 b, u32 c) {
    u32 t = ((a & 0xFFF) << 20) | 0xE0000000;
    u32 u = c | (b << 10);
    return u | t;
}

u32 packToken10(u32 a, u32 b, u32 c) {
    u32 t = ((a & 0xFFF) << 20) | 0x10000000;
    u32 u = c | (b << 10);
    return u | t;
}

u32 packToken20(u32 a, u32 b, u32 c) {
    u32 t = ((a & 0xFFF) << 20) | 0x20000000;
    u32 u = c | (b << 10);
    return u | t;
}

// Unpack a packed token into entry ID and up to three parameters.
// Bits: [31:27]=entryId, [26:20]=param1(7bit), [19:10]=param2(10bit), [9:0]=param3(10bit)
void unpackToken(u32 packedToken, u32* outEntryId, u32* outParam1, u32* outParam2, u32* outParam3) {
    *outEntryId = packedToken >> 27;
    *outParam1 = Tok_GetParam1(packedToken);
    *outParam2 = Tok_GetParam2(packedToken);
    *outParam3 = Tok_GetParam3(packedToken);
}

int formatToken(ml::FixStr<64>& buf, u32 packed, int prefixFlag, int suffixFlag) {
    int result = 0;
    buf.clear();

    if (packed == 0) return 0;

    u32 id = packed >> 27;
    u32 number1 = Tok_GetParam1(packed);
    u32 number2 = Tok_GetParam2(packed);
    u32 number3 = Tok_GetParam3(packed);

    const FormatEntry* entry = &sTokFormatTable[id];
    u32 idx = id;

    while (idx < 0x1F) {
        if (id == entry->id) {
            if (prefixFlag != 0) {
                buf = entry->directory;
            }

            buf += entry->name;

            appendTokenText(buf, entry->formatType, number1, number2, number3);

            if (suffixFlag != 0) {
                if (id == 1 || id == 0x1D) {
                    buf += entry->suffix;
                } else if (id - 2 <= 4) {
                    buf += entry->suffix;
                } else if (id - 7 <= 4) {
                    buf += entry->suffix;
                } else if (id == 0x1C) {
                    buf += entry->suffix;
                } else if (id - 0xC <= 5) {
                    buf += entry->suffix;
                } else if (id == 0x1E) {
                    buf += entry->suffix;
                } else if (id - 0x12 <= 4) {
                    buf += entry->suffix;
                }
            }

            result = 1;
        }
        entry++;
        idx++;
    }

    return result;
}

ml::FixStr<64>* formatResToken(u32 packed) {
    formatToken(sTokFormatResBuf, packed, 0, 1);
    return &sTokFormatResBuf;
}

u32 getTokenPrefix(const char* str) {
    if (str != nullptr) {
        for (u32 i = 1; i < 0x1F; i++) {
            if (str[0] == sTokFormatTable[i].name[0] && str[1] == sTokFormatTable[i].name[1]) {
                return sTokFormatTable[i].id;
            }
        }
    }
    return 0;
}

u32 parseTokenFile(const char* path) {
    u32 result = 0;
    if (path == nullptr) {
        return 0;
    }

    const char* file = ml::CPathUtil::getFilePtrFromPath(path);
    ml::FixStr<64> name;
    name = file;
    ml::CPathUtil::removeExt(name);

    for (u32 i = 1; i < 0x1F; i++) {
        if (sTokFormatTable[i].name[0] == name[0] && sTokFormatTable[i].name[1] == name[1]) {
            u32 id = sTokFormatTable[i].id;
            int remaining = name.size() - 2;
            const char* digits = &name.c_str()[2];
            switch (sTokFormatTable[i].formatType) {
            case DIGITS_3:
                if (remaining >= 3) {
                    int v;
                    ParseDigitStr(digits, 3, &v);
                    result = (id << 27) | (v << 20);
                }
                break;
            case DIGITS_2:
                if (remaining >= 2) {
                    int v;
                    ParseDigitStr(digits, 2, &v);
                    result = (id << 27) | (v << 20);
                }
                break;
            case DIGITS_3_3:
                if (remaining >= 6) {
                    int number1;
                    ParseDigitStr(digits, 3, &number1);
                    int number2;
                    ParseDigitStr(digits + 3, 3, &number2);
                    result = (id << 27) | (number1 << 20) | (number2 << 10);
                }
                break;
            case DIGITS_LAST_3_3:
                if (remaining >= 6) {
                    int number1;
                    ParseDigitStr(digits, 3, &number1);
                    int number2;
                    ParseDigitStr(digits + 3, 3, &number2);
                    result = (id << 27) | (number1 << 10) | number2;
                }
                break;
            case DIGITS_2_3_3:
                if (remaining >= 8) {
                    int number1;
                    ParseDigitStr(digits, 2, &number1);
                    int number2;
                    ParseDigitStr(digits + 2, 3, &number2);
                    int number3;
                    ParseDigitStr(digits + 5, 3, &number3);
                    result = (id << 27) | (number1 << 20) | (number2 << 10) | number3;
                }
                break;
            case DIGITS_2_2_2:
                if (remaining >= 6) {
                    int number1;
                    ParseDigitStr(digits, 2, &number1);
                    int number2;
                    ParseDigitStr(digits + 2, 2, &number2);
                    int number3;
                    ParseDigitStr(digits + 4, 2, &number3);
                    result = (id << 27) | (number1 << 20) | (number2 << 10) | number3;
                }
                break;
            case DIGITS_2_3:
                if (remaining >= 5) {
                    int number1;
                    ParseDigitStr(digits, 2, &number1);
                    int number2;
                    ParseDigitStr(digits + 2, 3, &number2);
                    result = (id << 27) | (number1 << 20) | (number2 << 10);
                }
                break;
            case DIGITS_2_2:
                if (remaining >= 4) {
                    int number1;
                    ParseDigitStr(digits, 2, &number1);
                    int number2;
                    ParseDigitStr(digits + 2, 2, &number2);
                    result = (id << 27) | (number1 << 20) | (number2 << 10);
                }
                break;
            case DIGITS_2_2_OR_2_2_2:
                if (remaining >= 6) {
                    int number1;
                    ParseDigitStr(digits, 2, &number1);
                    int number2;
                    ParseDigitStr(digits + 2, 2, &number2);
                    int number3;
                    ParseDigitStr(digits + 4, 2, &number3);
                    result = (id << 27) | (number1 << 20) | (number2 << 10) | number3;
                } else if (remaining >= 4) {
                    int number1;
                    ParseDigitStr(digits, 2, &number1);
                    int number2;
                    ParseDigitStr(digits + 2, 2, &number2);
                    result = (id << 27) | (number1 << 20) | (number2 << 10);
                }
                break;
            }
            break;
        }
    }

    return result;
}
