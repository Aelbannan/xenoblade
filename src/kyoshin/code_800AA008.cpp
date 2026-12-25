#include "kyoshin/code_800AA008.hpp"

#include <cstring>
#include <cstdio>

#include "monolib/util/CPathUtil.hpp"

// One resource name format: two-letter prefix, directory, extension and how the
// packed parameters are printed (the cases of appendTokenText).
struct FormatEntry {
    u16 id;
    u8 formatType;
    u8 kind;    // never read here; 1 = models, maps and sounds, 2 = effects, 4 = music
    const char* name;
    const char* directory;
    const char* suffix;
};

// Indexed by the top five bits of a packed token.
FormatEntry sTokFormatTable[0x1F] = {
    {0x00, 0, 0, "", "", ""},
    {0x01, 4, 1, "ma", "map/", ".dap"},
    {0x02, 2, 1, "pc", "chr/jp/pc/", ".chr"},
    {0x03, 2, 1, "np", "chr/jp/np/", ".kp"},
    {0x04, 2, 1, "en", "chr/jp/en/", ".kp"},
    {0x05, 4, 1, "wp", "chr/jp/wp/", ".chr"},
    {0x06, 2, 1, "oj", "chr/jp/oj/", ".kp"},
    {0x07, 2, 1, "mp", "chr/jp/pc/", ".mca"},
    {0x08, 2, 1, "mn", "chr/jp/pc/", ".mca"},
    {0x09, 2, 1, "me", "chr/jp/en/", ".mca"},
    {0x0A, 2, 1, "mo", "chr/jp/mo/", ".mca"},
    {0x0B, 4, 1, "mw", "chr/jp/wp/", ".mca"},
    {0x0C, 7, 1, "em", "eff/em/", ".rec"},
    {0x0D, 1, 2, "eg", "eff/eg/", ".rec"},
    {0x0E, 8, 2, "er", "eff/rec/er/", ".rec"},
    {0x0F, 4, 2, "ep", "eff/rec/ep/", ".rec"},
    {0x10, 2, 2, "ee", "eff/rec/en/", ".rec"},
    {0x11, 2, 2, "el", "eff/rec/el/", ".rec"},
    {0x12, 8, 1, "ss", "snd/se/", ".se"},
    {0x13, 4, 1, "sm", "snd/se/", ".se"},
    {0x14, 4, 1, "sp", "snd/se/pc/", ".se"},
    {0x15, 2, 1, "se", "snd/se/", ".kp"},
    {0x16, 2, 1, "sn", "snd/se/", ".kp"},
    {0x17, 0, 4, "fl", "snd/bgm/fl/", ".bgm"},
    {0x18, 0, 4, "ve", "snd/bgm/ve/", ".bgm"},
    {0x19, 0, 4, "bt", "snd/bgm/bt/", ".bgm"},
    {0x1A, 0, 4, "dn", "snd/bgm/dn/", ".bgm"},
    {0x1B, 0, 4, "tw", "snd/bgm/tw/", ".bgm"},
    {0x1C, 6, 1, "vs", "script/vs/", ".t"},
    {0x1D, 4, 1, "md", "map/md/", ".kp"},
    {0x1E, 2, 1, "cc", "", ".kp"},
};

ml::FixStr<64> sTokFormatResBuf;

static inline char* fixstr_buf(ml::FixStr<64>& buf) {
    return const_cast<char*>(buf.c_str());
}

void appendTokenText(ml::FixStr<64>& buf, int type, u32 arg1, u32 arg2, u32 arg3) {
    char tmp[0x100] = "";

    switch (type) {
    case 2:
        sprintf(tmp, "%02d%02d%02d", arg1, arg2, arg3);
        break;
    case 0:
        sprintf(tmp, "%03d", arg1);
        break;
    case 8:
        sprintf(tmp, "%02d", arg1);
        break;
    case 1:
        sprintf(tmp, "%03d%03d", arg1, arg2);
        break;
    case 5:
        sprintf(tmp, "%03d%03d", arg2, arg3);
        break;
    case 6:
        sprintf(tmp, "%02d%03d%03d", arg1, arg2, arg3);
        break;
    case 3:
        sprintf(tmp, "%02d%03d", arg1, arg2);
        break;
    case 4:
        sprintf(tmp, "%02d%02d", arg1, arg2);
        break;
    case 7:
        if (arg3 == 0) {
            sprintf(tmp, "%02d%02d", arg1, arg2);
        } else {
            sprintf(tmp, "%02d%02d%02d", arg1, arg2, arg3);
        }
        break;
    }

    buf += tmp;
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

u32 packToken08(u32 a, u32 b) {
    return (b << 10) | ((a << 20) | 0x08000000);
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
    u32 field1 = Tok_GetParam1(packed);
    u32 field2 = Tok_GetParam2(packed);
    u32 field3 = Tok_GetParam3(packed);

    const FormatEntry* entry = &sTokFormatTable[id];
    u32 idx = id;

    while (idx < 0x1F) {
        if (id == entry->id) {
            if (prefixFlag != 0) {
                buf = entry->directory;
            }

            buf += entry->name;

            appendTokenText(buf, entry->formatType, field1, field2, field3);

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
            case 0:
                if (remaining >= 3) {
                    int v;
                    ParseDigitStr(digits, 3, &v);
                    result = (id << 27) | (v << 20);
                }
                break;
            case 8:
                if (remaining >= 2) {
                    int v;
                    ParseDigitStr(digits, 2, &v);
                    result = (id << 27) | (v << 20);
                }
                break;
            case 1:
                if (remaining >= 6) {
                    int v1;
                    ParseDigitStr(digits, 3, &v1);
                    int v2;
                    ParseDigitStr(digits + 3, 3, &v2);
                    result = (id << 27) | (v1 << 20) | (v2 << 10);
                }
                break;
            case 5:
                if (remaining >= 6) {
                    int v1;
                    ParseDigitStr(digits, 3, &v1);
                    int v2;
                    ParseDigitStr(digits + 3, 3, &v2);
                    result = (id << 27) | (v1 << 10) | v2;
                }
                break;
            case 6:
                if (remaining >= 8) {
                    int v1;
                    ParseDigitStr(digits, 2, &v1);
                    int v2;
                    ParseDigitStr(digits + 2, 3, &v2);
                    int v3;
                    ParseDigitStr(digits + 5, 3, &v3);
                    result = (id << 27) | (v1 << 20) | (v2 << 10) | v3;
                }
                break;
            case 2:
                if (remaining >= 6) {
                    int v1;
                    ParseDigitStr(digits, 2, &v1);
                    int v2;
                    ParseDigitStr(digits + 2, 2, &v2);
                    int v3;
                    ParseDigitStr(digits + 4, 2, &v3);
                    result = (id << 27) | (v1 << 20) | (v2 << 10) | v3;
                }
                break;
            case 3:
                if (remaining >= 5) {
                    int v1;
                    ParseDigitStr(digits, 2, &v1);
                    int v2;
                    ParseDigitStr(digits + 2, 3, &v2);
                    result = (id << 27) | (v1 << 20) | (v2 << 10);
                }
                break;
            case 4:
                if (remaining >= 4) {
                    int v1;
                    ParseDigitStr(digits, 2, &v1);
                    int v2;
                    ParseDigitStr(digits + 2, 2, &v2);
                    result = (id << 27) | (v1 << 20) | (v2 << 10);
                }
                break;
            case 7:
                if (remaining >= 6) {
                    int v1;
                    ParseDigitStr(digits, 2, &v1);
                    int v2;
                    ParseDigitStr(digits + 2, 2, &v2);
                    int v3;
                    ParseDigitStr(digits + 4, 2, &v3);
                    result = (id << 27) | (v1 << 20) | (v2 << 10) | v3;
                } else if (remaining >= 4) {
                    int v1;
                    ParseDigitStr(digits, 2, &v1);
                    int v2;
                    ParseDigitStr(digits + 2, 2, &v2);
                    result = (id << 27) | (v1 << 20) | (v2 << 10);
                }
                break;
            }
            break;
        }
    }

    return result;
}
