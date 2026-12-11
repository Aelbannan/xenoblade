#include "kyoshin/code_800AA008.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"

#include <cstring>
#include <cstdio>

#include "monolib/util/CPathUtil.hpp"

struct FormatEntry {
    u16 id;
    u8 formatType;
    u8 _pad;
    const char* name;
    const char* template_;
    const char* suffix;
};

extern "C" {
extern FormatEntry sTokFormatTable[0x1F]; // token format table (.data)
extern char lbl_eu_80572C80[0x44];
extern char lbl_eu_80661A40;
}

static inline char* fixstr_buf(ml::FixStr<64>& buf) {
    return const_cast<char*>(buf.c_str());
}

void Tok_AppendTxt(ml::FixStr<64>& buf, int type, u32 arg1, u32 arg2, u32 arg3) {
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

u32 Tok_Pack08(u32 a, u32 b) {
    return (b << 10) | ((a << 20) | 0x08000000);
}

u32 Tok_PackE0(u32 a, u32 b, u32 c) {
    u32 t = ((a & 0xFFF) << 20) | 0xE0000000;
    u32 u = c | (b << 10);
    return u | t;
}

u32 Tok_Pack10(u32 a, u32 b, u32 c) {
    u32 t = ((a & 0xFFF) << 20) | 0x10000000;
    u32 u = c | (b << 10);
    return u | t;
}

u32 Tok_Pack20(u32 a, u32 b, u32 c) {
    u32 t = ((a & 0xFFF) << 20) | 0x20000000;
    u32 u = c | (b << 10);
    return u | t;
}

// Unpack a packed token into entry ID and up to three parameters.
// Bits: [31:27]=entryId, [26:20]=param1(7bit), [19:10]=param2(10bit), [9:0]=param3(10bit)
void Tok_Unpack(u32 packedToken, u32* outEntryId, u32* outParam1, u32* outParam2, u32* outParam3) {
    *outEntryId = packedToken >> 27;
    *outParam1 = (packedToken >> 20) & 0x7F;
    *outParam2 = (packedToken >> 10) & 0x3FF;
    *outParam3 = packedToken & 0x3FF;
}

int Tok_FormatStr(ml::FixStr<64>& buf, u32 packed, int prefixFlag, int suffixFlag) {
    int result = 0;
    buf.clear();

    if (packed == 0) return 0;

    u32 id = packed >> 27;
    u32 field1 = (packed >> 20) & 0x7F;
    u32 field2 = (packed >> 10) & 0x3FF;
    u32 field3 = packed & 0x3FF;

    const FormatEntry* entry = &sTokFormatTable[id];
    u32 idx = id;

    while (idx < 0x1F) {
        if (id == entry->id) {
            if (prefixFlag != 0) {
                buf = entry->template_;
            }

            buf += entry->name;

            Tok_AppendTxt(buf, entry->formatType, field1, field2, field3);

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

// Forward the arg into the FixStr formatter, then return the buffer address
// (retail re-materializes r3 = &lbl_eu_80572C80 after the call; dispatch-table
// slot, so the result is consumed by a caller).
extern "C" ml::FixStr<64>* Tok_FormatRes(void* arg) {
    Tok_FormatStr(*(ml::FixStr<64>*)lbl_eu_80572C80, (u32)arg, 0, 1);
    return (ml::FixStr<64>*)lbl_eu_80572C80;
}

u32 Tok_GetPrefix(const char* str) {
    if (str != nullptr) {
        for (u32 i = 1; i < 0x1F; i++) {
            if (str[0] == sTokFormatTable[i].name[0] && str[1] == sTokFormatTable[i].name[1]) {
                return sTokFormatTable[i].id;
            }
        }
    }
    return 0;
}

u32 Tok_ParseFile(const char* path) {
    u32 result = 0;
    if (path == nullptr) {
        return 0;
    }

    const char* file = ml::CPathUtil::getFilePtrFromPath(path);
    ml::FixStr<64> name;
    name = file;
    int dot = name.rfind(&lbl_eu_80661A40, -1);
    if (dot + 1 > 1u) {
        name = ml::FixStr<64>(name, 0, dot);
    }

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
                    int v1, v2;
                    ParseDigitStr(digits, 3, &v1);
                    ParseDigitStr(digits + 3, 3, &v2);
                    result = (id << 27) | (v1 << 20) | (v2 << 10);
                }
                break;
            case 5:
                if (remaining >= 6) {
                    int v1, v2;
                    ParseDigitStr(digits, 3, &v1);
                    ParseDigitStr(digits + 3, 3, &v2);
                    result = (id << 27) | (v1 << 10) | v2;
                }
                break;
            case 6:
                if (remaining >= 8) {
                    int v1, v2, v3;
                    ParseDigitStr(digits, 2, &v1);
                    ParseDigitStr(digits + 2, 3, &v2);
                    ParseDigitStr(digits + 5, 3, &v3);
                    result = (id << 27) | (v1 << 20) | (v2 << 10) | v3;
                }
                break;
            case 2:
                if (remaining >= 6) {
                    int v1, v2, v3;
                    ParseDigitStr(digits, 2, &v1);
                    ParseDigitStr(digits + 2, 2, &v2);
                    ParseDigitStr(digits + 4, 2, &v3);
                    result = (id << 27) | (v1 << 20) | (v2 << 10) | v3;
                }
                break;
            case 3:
                if (remaining >= 5) {
                    int v1, v2;
                    ParseDigitStr(digits, 2, &v1);
                    ParseDigitStr(digits + 2, 3, &v2);
                    result = (id << 27) | (v1 << 20) | (v2 << 10);
                }
                break;
            case 4:
                if (remaining >= 4) {
                    int v1, v2;
                    ParseDigitStr(digits, 2, &v1);
                    ParseDigitStr(digits + 2, 2, &v2);
                    result = (id << 27) | (v1 << 20) | (v2 << 10);
                }
                break;
            case 7:
                if (remaining >= 6) {
                    int v1, v2, v3;
                    ParseDigitStr(digits, 2, &v1);
                    ParseDigitStr(digits + 2, 2, &v2);
                    ParseDigitStr(digits + 4, 2, &v3);
                    result = (id << 27) | (v1 << 20) | (v2 << 10) | v3;
                } else if (remaining >= 4) {
                    int v1, v2;
                    ParseDigitStr(digits, 2, &v1);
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
void sinit_800AABBC() {
    reinterpret_cast<ml::FixStr<64>*>(lbl_eu_80572C80)->clear();
}
