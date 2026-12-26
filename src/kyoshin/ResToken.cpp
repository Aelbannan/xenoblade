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
    const char* prefix;
    const char* directory;
    const char* extension;
};

// Indexed by the top five bits of a packed token.
FormatEntry sTokFormatTable[RES_KIND_COUNT] = {
    {0, DIGITS_3, 0, "", "", ""},
    {RES_KIND_MAP, DIGITS_2_2, 1, "ma", "map/", ".dap"},
    {RES_KIND_MODEL_PC, DIGITS_2_2_2, 1, "pc", "chr/jp/pc/", ".chr"},
    {RES_KIND_MODEL_NPC, DIGITS_2_2_2, 1, "np", "chr/jp/np/", ".kp"},
    {RES_KIND_MODEL_ENE, DIGITS_2_2_2, 1, "en", "chr/jp/en/", ".kp"},
    {RES_KIND_MODEL_WEAPON, DIGITS_2_2, 1, "wp", "chr/jp/wp/", ".chr"},
    {RES_KIND_MODEL_OBJ, DIGITS_2_2_2, 1, "oj", "chr/jp/oj/", ".kp"},
    {RES_KIND_MOTION_PC, DIGITS_2_2_2, 1, "mp", "chr/jp/pc/", ".mca"},
    {RES_KIND_MOTION_NPC, DIGITS_2_2_2, 1, "mn", "chr/jp/pc/", ".mca"},
    {RES_KIND_MOTION_ENE, DIGITS_2_2_2, 1, "me", "chr/jp/en/", ".mca"},
    {RES_KIND_MOTION_OBJ, DIGITS_2_2_2, 1, "mo", "chr/jp/mo/", ".mca"},
    {RES_KIND_MOTION_WEAPON, DIGITS_2_2, 1, "mw", "chr/jp/wp/", ".mca"},
    {RES_KIND_EFFECT_MAP, DIGITS_2_2_OR_2_2_2, 1, "em", "eff/em/", ".rec"},
    {RES_KIND_EFFECT_EG, DIGITS_3_3, 2, "eg", "eff/eg/", ".rec"},
    {RES_KIND_EFFECT_COMMON, DIGITS_2, 2, "er", "eff/rec/er/", ".rec"},
    {RES_KIND_EFFECT_PC, DIGITS_2_2, 2, "ep", "eff/rec/ep/", ".rec"},
    {RES_KIND_EFFECT_ENE, DIGITS_2_2_2, 2, "ee", "eff/rec/en/", ".rec"},
    {RES_KIND_EFFECT_NPC, DIGITS_2_2_2, 2, "el", "eff/rec/el/", ".rec"},
    {RES_KIND_SE_COMMON, DIGITS_2, 1, "ss", "snd/se/", ".se"},
    {RES_KIND_SE_MAP, DIGITS_2_2, 1, "sm", "snd/se/", ".se"},
    {RES_KIND_SOUND_PC, DIGITS_2_2, 1, "sp", "snd/se/pc/", ".se"},
    {RES_KIND_SOUND_ENE, DIGITS_2_2_2, 1, "se", "snd/se/", ".kp"},
    {RES_KIND_SOUND_NPC, DIGITS_2_2_2, 1, "sn", "snd/se/", ".kp"},
    {RES_KIND_BGM_FIELD, DIGITS_3, 4, "fl", "snd/bgm/fl/", ".bgm"},
    {RES_KIND_BGM_EVENT, DIGITS_3, 4, "ve", "snd/bgm/ve/", ".bgm"},
    {RES_KIND_BGM_BATTLE, DIGITS_3, 4, "bt", "snd/bgm/bt/", ".bgm"},
    {RES_KIND_BGM_DUNGEON, DIGITS_3, 4, "dn", "snd/bgm/dn/", ".bgm"},
    {RES_KIND_BGM_TOWN, DIGITS_3, 4, "tw", "snd/bgm/tw/", ".bgm"},
    {RES_KIND_EVENT_SCRIPT, DIGITS_2_3_3, 1, "vs", "script/vs/", ".t"},
    {RES_KIND_MAP_OBJECTS, DIGITS_2_2, 1, "md", "map/md/", ".kp"},
    {RES_KIND_COLLISION, DIGITS_2_2_2, 1, "cc", "", ".kp"},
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

u32 packMapToken(u32 mapId, u32 areaId) {
    return (areaId << 10) | ((mapId << 20) | ((u32)RES_KIND_MAP << 27));
}

u32 packEventToken(u32 mapId, u32 areaId, u32 eventId) {
    u32 high = ((mapId & 0xFFF) << 20) | ((u32)RES_KIND_EVENT_SCRIPT << 27);
    u32 low = eventId | (areaId << 10);
    return low | high;
}

u32 packPcToken(u32 charaId, u32 variant, u32 part) {
    u32 high = ((charaId & 0xFFF) << 20) | ((u32)RES_KIND_MODEL_PC << 27);
    u32 low = part | (variant << 10);
    return low | high;
}

u32 packEneToken(u32 number1, u32 number2, u32 number3) {
    u32 high = ((number1 & 0xFFF) << 20) | ((u32)RES_KIND_MODEL_ENE << 27);
    u32 low = number3 | (number2 << 10);
    return low | high;
}

// Takes a token apart: the kind in the top 5 bits, then three numbers of 7, 10 and 10 bits.
void unpackToken(u32 packedToken, u32* kind, u32* number1, u32* number2, u32* number3) {
    *kind = packedToken >> 27;
    *number1 = Tok_GetParam1(packedToken);
    *number2 = Tok_GetParam2(packedToken);
    *number3 = Tok_GetParam3(packedToken);
}

int formatToken(ml::FixStr<64>& buf, u32 packed, int withDirectory, int withExtension) {
    int result = 0;
    buf.clear();

    if (packed == 0) return 0;

    u32 kind = packed >> 27;
    u32 number1 = Tok_GetParam1(packed);
    u32 number2 = Tok_GetParam2(packed);
    u32 number3 = Tok_GetParam3(packed);

    const FormatEntry* entry = &sTokFormatTable[kind];
    u32 i = kind;

    while (i < RES_KIND_COUNT) {
        if (kind == entry->id) {
            if (withDirectory != 0) {
                buf = entry->directory;
            }

            buf += entry->prefix;

            appendTokenText(buf, entry->formatType, number1, number2, number3);

            if (withExtension != 0) {
                if (kind == RES_KIND_MAP || kind == RES_KIND_MAP_OBJECTS) {
                    buf += entry->extension;
                } else if (kind - RES_KIND_MODEL_PC <= RES_KIND_MODEL_OBJ - RES_KIND_MODEL_PC) {
                    buf += entry->extension;
                } else if (kind - RES_KIND_MOTION_PC <= RES_KIND_MOTION_WEAPON - RES_KIND_MOTION_PC) {
                    buf += entry->extension;
                } else if (kind == RES_KIND_EVENT_SCRIPT) {
                    buf += entry->extension;
                } else if (kind - RES_KIND_EFFECT_MAP <= RES_KIND_EFFECT_NPC - RES_KIND_EFFECT_MAP) {
                    buf += entry->extension;
                } else if (kind == RES_KIND_COLLISION) {
                    buf += entry->extension;
                } else if (kind - RES_KIND_SE_COMMON <= RES_KIND_SOUND_NPC - RES_KIND_SE_COMMON) {
                    buf += entry->extension;
                }
            }

            result = 1;
        }
        entry++;
        i++;
    }

    return result;
}

ml::FixStr<64>* formatResToken(u32 packed) {
    formatToken(sTokFormatResBuf, packed, 0, 1);
    return &sTokFormatResBuf;
}

u32 getTokenKind(const char* str) {
    if (str != nullptr) {
        for (u32 i = 1; i < RES_KIND_COUNT; i++) {
            if (str[0] == sTokFormatTable[i].prefix[0] && str[1] == sTokFormatTable[i].prefix[1]) {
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

    for (u32 i = 1; i < RES_KIND_COUNT; i++) {
        if (sTokFormatTable[i].prefix[0] == name[0] && sTokFormatTable[i].prefix[1] == name[1]) {
            u32 kind = sTokFormatTable[i].id;
            int remaining = name.size() - 2;
            const char* digits = &name.c_str()[2];
            switch (sTokFormatTable[i].formatType) {
            case DIGITS_3:
                if (remaining >= 3) {
                    int number;
                    ParseDigitStr(digits, 3, &number);
                    result = (kind << 27) | (number << 20);
                }
                break;
            case DIGITS_2:
                if (remaining >= 2) {
                    int number;
                    ParseDigitStr(digits, 2, &number);
                    result = (kind << 27) | (number << 20);
                }
                break;
            case DIGITS_3_3:
                if (remaining >= 6) {
                    int number1;
                    ParseDigitStr(digits, 3, &number1);
                    int number2;
                    ParseDigitStr(digits + 3, 3, &number2);
                    result = (kind << 27) | (number1 << 20) | (number2 << 10);
                }
                break;
            case DIGITS_LAST_3_3:
                if (remaining >= 6) {
                    int number1;
                    ParseDigitStr(digits, 3, &number1);
                    int number2;
                    ParseDigitStr(digits + 3, 3, &number2);
                    result = (kind << 27) | (number1 << 10) | number2;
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
                    result = (kind << 27) | (number1 << 20) | (number2 << 10) | number3;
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
                    result = (kind << 27) | (number1 << 20) | (number2 << 10) | number3;
                }
                break;
            case DIGITS_2_3:
                if (remaining >= 5) {
                    int number1;
                    ParseDigitStr(digits, 2, &number1);
                    int number2;
                    ParseDigitStr(digits + 2, 3, &number2);
                    result = (kind << 27) | (number1 << 20) | (number2 << 10);
                }
                break;
            case DIGITS_2_2:
                if (remaining >= 4) {
                    int number1;
                    ParseDigitStr(digits, 2, &number1);
                    int number2;
                    ParseDigitStr(digits + 2, 2, &number2);
                    result = (kind << 27) | (number1 << 20) | (number2 << 10);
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
                    result = (kind << 27) | (number1 << 20) | (number2 << 10) | number3;
                } else if (remaining >= 4) {
                    int number1;
                    ParseDigitStr(digits, 2, &number1);
                    int number2;
                    ParseDigitStr(digits + 2, 2, &number2);
                    result = (kind << 27) | (number1 << 20) | (number2 << 10);
                }
                break;
            }
            break;
        }
    }

    return result;
}
