// zlib 1.2.3 inflate.c
#include "monolib/lib/zlib.hpp"

int inflateReset(z_stream* strm) {
    inflate_state* state;

    if (strm == nullptr || strm->state == nullptr) return Z_STREAM_ERROR;
    state = strm->state;
    strm->total_in = strm->total_out = state->total = 0;
    strm->msg = nullptr;
    strm->adler = 1;
    state->mode = HEAD;
    state->last = 0;
    state->havedict = 0;
    state->dmax = 32768U;
    state->head = nullptr;
    state->wsize = 0;
    state->whave = 0;
    state->write = 0;
    state->hold = 0;
    state->bits = 0;
    state->lencode = state->distcode = state->next = state->codes;
    return Z_OK;
}

int inflateInit2_(
        z_stream* strm, int windowBits, const char* version, int stream_size) {
    inflate_state* state;

    if (version == nullptr || version[0] != ZLIB_VERSION[0] ||
        stream_size != (int)sizeof(z_stream))
        return Z_VERSION_ERROR;
    if (strm == nullptr) return Z_STREAM_ERROR;
    strm->msg = nullptr;
    state = (inflate_state*)(strm->zalloc)(
        strm->opaque, 1, sizeof(inflate_state));
    if (state == nullptr) return Z_MEM_ERROR;
    strm->state = state;
    if (windowBits < 0) {
        state->wrap = 0;
        windowBits = -windowBits;
    }
    else {
        state->wrap = (windowBits >> 4) + 1;
    }
    if (windowBits < 8 || windowBits > 15) {
        (strm->zfree)(strm->opaque, state);
        strm->state = nullptr;
        return Z_STREAM_ERROR;
    }
    state->wbits = (uInt)windowBits;
    state->window = nullptr;
    return inflateReset(strm);
}

int inflateInit_(
        z_stream* strm, const char* version, int stream_size) {
    return inflateInit2_(strm, 15, version, stream_size);
}

static void fixedtables(inflate_state* state) {
    static const code lenfix[512] = {
        {96,7,0x0}, {0,8,0x50}, {0,8,0x10}, {20,8,0x73}, {18,7,0x1F}, {0,8,0x70}, {0,8,0x30}, {0,9,0xC0},
        {16,7,0xA}, {0,8,0x60}, {0,8,0x20}, {0,9,0xA0}, {0,8,0x0}, {0,8,0x80}, {0,8,0x40}, {0,9,0xE0},
        {16,7,0x6}, {0,8,0x58}, {0,8,0x18}, {0,9,0x90}, {19,7,0x3B}, {0,8,0x78}, {0,8,0x38}, {0,9,0xD0},
        {17,7,0x11}, {0,8,0x68}, {0,8,0x28}, {0,9,0xB0}, {0,8,0x8}, {0,8,0x88}, {0,8,0x48}, {0,9,0xF0},
        {16,7,0x4}, {0,8,0x54}, {0,8,0x14}, {21,8,0xE3}, {19,7,0x2B}, {0,8,0x74}, {0,8,0x34}, {0,9,0xC8},
        {17,7,0xD}, {0,8,0x64}, {0,8,0x24}, {0,9,0xA8}, {0,8,0x4}, {0,8,0x84}, {0,8,0x44}, {0,9,0xE8},
        {16,7,0x8}, {0,8,0x5C}, {0,8,0x1C}, {0,9,0x98}, {20,7,0x53}, {0,8,0x7C}, {0,8,0x3C}, {0,9,0xD8},
        {18,7,0x17}, {0,8,0x6C}, {0,8,0x2C}, {0,9,0xB8}, {0,8,0xC}, {0,8,0x8C}, {0,8,0x4C}, {0,9,0xF8},
        {16,7,0x3}, {0,8,0x52}, {0,8,0x12}, {21,8,0xA3}, {19,7,0x23}, {0,8,0x72}, {0,8,0x32}, {0,9,0xC4},
        {17,7,0xB}, {0,8,0x62}, {0,8,0x22}, {0,9,0xA4}, {0,8,0x2}, {0,8,0x82}, {0,8,0x42}, {0,9,0xE4},
        {16,7,0x7}, {0,8,0x5A}, {0,8,0x1A}, {0,9,0x94}, {20,7,0x43}, {0,8,0x7A}, {0,8,0x3A}, {0,9,0xD4},
        {18,7,0x13}, {0,8,0x6A}, {0,8,0x2A}, {0,9,0xB4}, {0,8,0xA}, {0,8,0x8A}, {0,8,0x4A}, {0,9,0xF4},
        {16,7,0x5}, {0,8,0x56}, {0,8,0x16}, {64,8,0x0}, {19,7,0x33}, {0,8,0x76}, {0,8,0x36}, {0,9,0xCC},
        {17,7,0xF}, {0,8,0x66}, {0,8,0x26}, {0,9,0xAC}, {0,8,0x6}, {0,8,0x86}, {0,8,0x46}, {0,9,0xEC},
        {16,7,0x9}, {0,8,0x5E}, {0,8,0x1E}, {0,9,0x9C}, {20,7,0x63}, {0,8,0x7E}, {0,8,0x3E}, {0,9,0xDC},
        {18,7,0x1B}, {0,8,0x6E}, {0,8,0x2E}, {0,9,0xBC}, {0,8,0xE}, {0,8,0x8E}, {0,8,0x4E}, {0,9,0xFC},
        {96,7,0x0}, {0,8,0x51}, {0,8,0x11}, {21,8,0x83}, {18,7,0x1F}, {0,8,0x71}, {0,8,0x31}, {0,9,0xC2},
        {16,7,0xA}, {0,8,0x61}, {0,8,0x21}, {0,9,0xA2}, {0,8,0x1}, {0,8,0x81}, {0,8,0x41}, {0,9,0xE2},
        {16,7,0x6}, {0,8,0x59}, {0,8,0x19}, {0,9,0x92}, {19,7,0x3B}, {0,8,0x79}, {0,8,0x39}, {0,9,0xD2},
        {17,7,0x11}, {0,8,0x69}, {0,8,0x29}, {0,9,0xB2}, {0,8,0x9}, {0,8,0x89}, {0,8,0x49}, {0,9,0xF2},
        {16,7,0x4}, {0,8,0x55}, {0,8,0x15}, {16,8,0x102}, {19,7,0x2B}, {0,8,0x75}, {0,8,0x35}, {0,9,0xCA},
        {17,7,0xD}, {0,8,0x65}, {0,8,0x25}, {0,9,0xAA}, {0,8,0x5}, {0,8,0x85}, {0,8,0x45}, {0,9,0xEA},
        {16,7,0x8}, {0,8,0x5D}, {0,8,0x1D}, {0,9,0x9A}, {20,7,0x53}, {0,8,0x7D}, {0,8,0x3D}, {0,9,0xDA},
        {18,7,0x17}, {0,8,0x6D}, {0,8,0x2D}, {0,9,0xBA}, {0,8,0xD}, {0,8,0x8D}, {0,8,0x4D}, {0,9,0xFA},
        {16,7,0x3}, {0,8,0x53}, {0,8,0x13}, {21,8,0xC3}, {19,7,0x23}, {0,8,0x73}, {0,8,0x33}, {0,9,0xC6},
        {17,7,0xB}, {0,8,0x63}, {0,8,0x23}, {0,9,0xA6}, {0,8,0x3}, {0,8,0x83}, {0,8,0x43}, {0,9,0xE6},
        {16,7,0x7}, {0,8,0x5B}, {0,8,0x1B}, {0,9,0x96}, {20,7,0x43}, {0,8,0x7B}, {0,8,0x3B}, {0,9,0xD6},
        {18,7,0x13}, {0,8,0x6B}, {0,8,0x2B}, {0,9,0xB6}, {0,8,0xB}, {0,8,0x8B}, {0,8,0x4B}, {0,9,0xF6},
        {16,7,0x5}, {0,8,0x57}, {0,8,0x17}, {64,8,0x0}, {19,7,0x33}, {0,8,0x77}, {0,8,0x37}, {0,9,0xCE},
        {17,7,0xF}, {0,8,0x67}, {0,8,0x27}, {0,9,0xAE}, {0,8,0x7}, {0,8,0x87}, {0,8,0x47}, {0,9,0xEE},
        {16,7,0x9}, {0,8,0x5F}, {0,8,0x1F}, {0,9,0x9E}, {20,7,0x63}, {0,8,0x7F}, {0,8,0x3F}, {0,9,0xDE},
        {18,7,0x1B}, {0,8,0x6F}, {0,8,0x2F}, {0,9,0xBE}, {0,8,0xF}, {0,8,0x8F}, {0,8,0x4F}, {0,9,0xFE},
        {96,7,0x0}, {0,8,0x50}, {0,8,0x10}, {20,8,0x73}, {18,7,0x1F}, {0,8,0x70}, {0,8,0x30}, {0,9,0xC1},
        {16,7,0xA}, {0,8,0x60}, {0,8,0x20}, {0,9,0xA1}, {0,8,0x0}, {0,8,0x80}, {0,8,0x40}, {0,9,0xE1},
        {16,7,0x6}, {0,8,0x58}, {0,8,0x18}, {0,9,0x91}, {19,7,0x3B}, {0,8,0x78}, {0,8,0x38}, {0,9,0xD1},
        {17,7,0x11}, {0,8,0x68}, {0,8,0x28}, {0,9,0xB1}, {0,8,0x8}, {0,8,0x88}, {0,8,0x48}, {0,9,0xF1},
        {16,7,0x4}, {0,8,0x54}, {0,8,0x14}, {21,8,0xE3}, {19,7,0x2B}, {0,8,0x74}, {0,8,0x34}, {0,9,0xC9},
        {17,7,0xD}, {0,8,0x64}, {0,8,0x24}, {0,9,0xA9}, {0,8,0x4}, {0,8,0x84}, {0,8,0x44}, {0,9,0xE9},
        {16,7,0x8}, {0,8,0x5C}, {0,8,0x1C}, {0,9,0x99}, {20,7,0x53}, {0,8,0x7C}, {0,8,0x3C}, {0,9,0xD9},
        {18,7,0x17}, {0,8,0x6C}, {0,8,0x2C}, {0,9,0xB9}, {0,8,0xC}, {0,8,0x8C}, {0,8,0x4C}, {0,9,0xF9},
        {16,7,0x3}, {0,8,0x52}, {0,8,0x12}, {21,8,0xA3}, {19,7,0x23}, {0,8,0x72}, {0,8,0x32}, {0,9,0xC5},
        {17,7,0xB}, {0,8,0x62}, {0,8,0x22}, {0,9,0xA5}, {0,8,0x2}, {0,8,0x82}, {0,8,0x42}, {0,9,0xE5},
        {16,7,0x7}, {0,8,0x5A}, {0,8,0x1A}, {0,9,0x95}, {20,7,0x43}, {0,8,0x7A}, {0,8,0x3A}, {0,9,0xD5},
        {18,7,0x13}, {0,8,0x6A}, {0,8,0x2A}, {0,9,0xB5}, {0,8,0xA}, {0,8,0x8A}, {0,8,0x4A}, {0,9,0xF5},
        {16,7,0x5}, {0,8,0x56}, {0,8,0x16}, {64,8,0x0}, {19,7,0x33}, {0,8,0x76}, {0,8,0x36}, {0,9,0xCD},
        {17,7,0xF}, {0,8,0x66}, {0,8,0x26}, {0,9,0xAD}, {0,8,0x6}, {0,8,0x86}, {0,8,0x46}, {0,9,0xED},
        {16,7,0x9}, {0,8,0x5E}, {0,8,0x1E}, {0,9,0x9D}, {20,7,0x63}, {0,8,0x7E}, {0,8,0x3E}, {0,9,0xDD},
        {18,7,0x1B}, {0,8,0x6E}, {0,8,0x2E}, {0,9,0xBD}, {0,8,0xE}, {0,8,0x8E}, {0,8,0x4E}, {0,9,0xFD},
        {96,7,0x0}, {0,8,0x51}, {0,8,0x11}, {21,8,0x83}, {18,7,0x1F}, {0,8,0x71}, {0,8,0x31}, {0,9,0xC3},
        {16,7,0xA}, {0,8,0x61}, {0,8,0x21}, {0,9,0xA3}, {0,8,0x1}, {0,8,0x81}, {0,8,0x41}, {0,9,0xE3},
        {16,7,0x6}, {0,8,0x59}, {0,8,0x19}, {0,9,0x93}, {19,7,0x3B}, {0,8,0x79}, {0,8,0x39}, {0,9,0xD3},
        {17,7,0x11}, {0,8,0x69}, {0,8,0x29}, {0,9,0xB3}, {0,8,0x9}, {0,8,0x89}, {0,8,0x49}, {0,9,0xF3},
        {16,7,0x4}, {0,8,0x55}, {0,8,0x15}, {16,8,0x102}, {19,7,0x2B}, {0,8,0x75}, {0,8,0x35}, {0,9,0xCB},
        {17,7,0xD}, {0,8,0x65}, {0,8,0x25}, {0,9,0xAB}, {0,8,0x5}, {0,8,0x85}, {0,8,0x45}, {0,9,0xEB},
        {16,7,0x8}, {0,8,0x5D}, {0,8,0x1D}, {0,9,0x9B}, {20,7,0x53}, {0,8,0x7D}, {0,8,0x3D}, {0,9,0xDB},
        {18,7,0x17}, {0,8,0x6D}, {0,8,0x2D}, {0,9,0xBB}, {0,8,0xD}, {0,8,0x8D}, {0,8,0x4D}, {0,9,0xFB},
        {16,7,0x3}, {0,8,0x53}, {0,8,0x13}, {21,8,0xC3}, {19,7,0x23}, {0,8,0x73}, {0,8,0x33}, {0,9,0xC7},
        {17,7,0xB}, {0,8,0x63}, {0,8,0x23}, {0,9,0xA7}, {0,8,0x3}, {0,8,0x83}, {0,8,0x43}, {0,9,0xE7},
        {16,7,0x7}, {0,8,0x5B}, {0,8,0x1B}, {0,9,0x97}, {20,7,0x43}, {0,8,0x7B}, {0,8,0x3B}, {0,9,0xD7},
        {18,7,0x13}, {0,8,0x6B}, {0,8,0x2B}, {0,9,0xB7}, {0,8,0xB}, {0,8,0x8B}, {0,8,0x4B}, {0,9,0xF7},
        {16,7,0x5}, {0,8,0x57}, {0,8,0x17}, {64,8,0x0}, {19,7,0x33}, {0,8,0x77}, {0,8,0x37}, {0,9,0xCF},
        {17,7,0xF}, {0,8,0x67}, {0,8,0x27}, {0,9,0xAF}, {0,8,0x7}, {0,8,0x87}, {0,8,0x47}, {0,9,0xEF},
        {16,7,0x9}, {0,8,0x5F}, {0,8,0x1F}, {0,9,0x9F}, {20,7,0x63}, {0,8,0x7F}, {0,8,0x3F}, {0,9,0xDF},
        {18,7,0x1B}, {0,8,0x6F}, {0,8,0x2F}, {0,9,0xBF}, {0,8,0xF}, {0,8,0x8F}, {0,8,0x4F}, {0,9,0xFF},
    };
    static const code distfix[32] = {
        {16,5,0x1}, {23,5,0x101}, {19,5,0x11}, {27,5,0x1001}, {17,5,0x5}, {25,5,0x401}, {21,5,0x41}, {29,5,0x4001},
        {16,5,0x3}, {24,5,0x201}, {20,5,0x21}, {28,5,0x2001}, {18,5,0x9}, {26,5,0x801}, {22,5,0x81}, {64,5,0x0},
        {16,5,0x2}, {23,5,0x181}, {19,5,0x19}, {27,5,0x1801}, {17,5,0x7}, {25,5,0x601}, {21,5,0x61}, {29,5,0x6001},
        {16,5,0x4}, {24,5,0x301}, {20,5,0x31}, {28,5,0x3001}, {18,5,0xD}, {26,5,0xC01}, {22,5,0xC1}, {64,5,0x0},
    };

    state->lencode = lenfix;
    state->lenbits = 9;
    state->distcode = distfix;
    state->distbits = 5;
}

int updatewindow(z_stream* strm, uInt out) {
    inflate_state* state;
    uInt copy, dist;

    state = strm->state;
    if (state->window == nullptr) {
        state->window = (Byte*)(strm->zalloc)(
            strm->opaque, 1U << state->wbits, sizeof(Byte));
        if (state->window == nullptr) return 1;
    }
    if (state->wsize == 0) {
        state->wsize = 1U << state->wbits;
        state->write = 0;
        state->whave = 0;
    }
    copy = out - strm->avail_out;
    if (copy >= state->wsize) {
        memcpy(state->window, strm->next_out - state->wsize, state->wsize);
        state->write = 0;
        state->whave = state->wsize;
    }
    else {
        dist = state->wsize - state->write;
        if (dist > copy) dist = copy;
        memcpy(state->window + state->write, strm->next_out - copy, dist);
        copy -= dist;
        if (copy) {
            memcpy(state->window, strm->next_out - copy, copy);
            state->write = copy;
            state->whave = state->wsize;
        }
        else {
            state->write += dist;
            if (state->write == state->wsize) state->write = 0;
            if (state->whave < state->wsize) state->whave += dist;
        }
    }
    return 0;
}

// The inflate loop keeps the stream and the bit buffer in locals.
#define LOAD() do { \
    put = strm->next_out; \
    left = strm->avail_out; \
    next = strm->next_in; \
    have = strm->avail_in; \
    hold = state->hold; \
    bits = state->bits; \
} while (0)
#define RESTORE() do { \
    strm->next_out = put; \
    strm->avail_out = left; \
    strm->next_in = next; \
    strm->avail_in = have; \
    state->hold = hold; \
    state->bits = bits; \
} while (0)
#define INITBITS() do { hold = 0; bits = 0; } while (0)
#define PULLBYTE() do { \
    if (have == 0) goto inf_leave; \
    have--; \
    hold += (uLong)(*next++) << bits; \
    bits += 8; \
} while (0)
#define NEEDBITS(n) do { \
    while (bits < (uInt)(n)) PULLBYTE(); \
} while (0)
#define BITS(n) ((uInt)hold & ((1U << (n)) - 1))
#define DROPBITS(n) do { \
    hold >>= (n); \
    bits -= (uInt)(n); \
} while (0)
#define BYTEBITS() do { \
    hold >>= bits & 7; \
    bits -= bits & 7; \
} while (0)
#define REVERSE(q) ((((q) >> 24) & 0xff) + (((q) >> 8) & 0xff00) + \
    (((q) & 0xff00) << 8) + (((q) & 0xff) << 24))

int inflate(
        z_stream* strm, int flush) {
    inflate_state* state;
    Byte* next;
    Byte* put;
    uInt have, left;
    uLong hold;
    uInt bits;
    uInt in, out;
    uInt copy;
    Byte* from;
    code current;
    code last;
    uInt len;
    int ret;
    static const unsigned short order[19] = {
        0x10, 0x11, 0x12, 0x0, 0x8, 0x7, 0x9, 0x6, 0xA, 0x5,
        0xB, 0x4, 0xC, 0x3, 0xD, 0x2, 0xE, 0x1, 0xF,
    };

    if (strm == nullptr || strm->state == nullptr || strm->next_out == nullptr ||
        (strm->next_in == nullptr && strm->avail_in != 0))
        return Z_STREAM_ERROR;

    state = strm->state;
    if (state->mode == TYPE) state->mode = TYPEDO;
    LOAD();
    in = have;
    out = left;
    ret = Z_OK;

    for (;;) {
        switch (state->mode) {
        case HEAD:
            if (state->wrap == 0) {
                state->mode = TYPEDO;
                break;
            }
            NEEDBITS(16);
            if ((((BITS(8) << 8) + (hold >> 8)) % 31) != 0) {
                strm->msg = "incorrect header check";
                state->mode = BAD;
                break;
            }
            if (BITS(4) != Z_DEFLATED) {
                strm->msg = "unknown compression method";
                state->mode = BAD;
                break;
            }
            DROPBITS(4);
            len = BITS(4) + 8;
            if (len > state->wbits) {
                strm->msg = "invalid window size";
                state->mode = BAD;
                break;
            }
            state->dmax = 1U << len;
            strm->adler = state->check =
                adler32(0, nullptr, 0);
            state->mode = (hold & 0x200) ? DICTID : TYPE;
            INITBITS();
            break;

        case DICTID:
            NEEDBITS(32);
            strm->adler = state->check = REVERSE(hold);
            INITBITS();
            state->mode = DICT;
            /* fall through */
        case DICT:
            if (state->havedict == 0) {
                RESTORE();
                return Z_NEED_DICT;
            }
            strm->adler = state->check =
                adler32(0, nullptr, 0);
            state->mode = TYPE;
            /* fall through */
        case TYPE:
            if (flush == Z_BLOCK) goto inf_leave;
            /* fall through */
        case TYPEDO:
            if (state->last) {
                BYTEBITS();
                state->mode = CHECK;
                break;
            }
            NEEDBITS(3);
            state->last = BITS(1);
            DROPBITS(1);
            switch (BITS(2)) {
            case 0:
                state->mode = STORED;
                break;
            case 1:
                fixedtables(state);
                state->mode = LEN;
                break;
            case 2:
                state->mode = TABLE;
                break;
            case 3:
                strm->msg = "invalid block type";
                state->mode = BAD;
                break;
            }
            DROPBITS(2);
            break;

        case STORED:
            BYTEBITS();
            NEEDBITS(32);
            if ((hold & 0xffff) != ((hold >> 16) ^ 0xffff)) {
                strm->msg = "invalid stored block lengths";
                state->mode = BAD;
                break;
            }
            state->length = (uInt)hold & 0xffff;
            INITBITS();
            state->mode = COPY;
            /* fall through */
        case COPY:
            copy = state->length;
            if (copy) {
                if (copy > have) copy = have;
                if (copy > left) copy = left;
                if (copy == 0) goto inf_leave;
                memcpy(put, next, copy);
                have -= copy;
                next += copy;
                left -= copy;
                put += copy;
                state->length -= copy;
                break;
            }
            state->mode = TYPE;
            break;

        case TABLE:
            NEEDBITS(14);
            state->nlen = BITS(5) + 257;
            DROPBITS(5);
            state->ndist = BITS(5) + 1;
            DROPBITS(5);
            state->ncode = BITS(4) + 4;
            DROPBITS(4);
            if (state->nlen > 286 || state->ndist > 30) {
                strm->msg = "too many length or distance symbols";
                state->mode = BAD;
                break;
            }
            state->have = 0;
            state->mode = LENLENS;
            /* fall through */
        case LENLENS:
            while (state->have < state->ncode) {
                NEEDBITS(3);
                state->lens[order[state->have++]] = (unsigned short)BITS(3);
                DROPBITS(3);
            }
            while (state->have < 19)
                state->lens[order[state->have++]] = 0;
            state->next = state->codes;
            state->lencode = state->next;
            state->lenbits = 7;
            ret = inflate_table(
                CODES, state->lens, 19, &state->next,
                &state->lenbits, state->work);
            if (ret) {
                strm->msg = "invalid code lengths set";
                state->mode = BAD;
                break;
            }
            state->have = 0;
            state->mode = CODELENS;
            /* fall through */
        case CODELENS:
            while (state->have < state->nlen + state->ndist) {
                for (;;) {
                    current = state->lencode[BITS(state->lenbits)];
                    if ((uInt)current.bits <= bits) break;
                    PULLBYTE();
                }
                if (current.val < 16) {
                    NEEDBITS(current.bits);
                    DROPBITS(current.bits);
                    state->lens[state->have++] = current.val;
                }
                else {
                    if (current.val == 16) {
                        NEEDBITS(current.bits + 2);
                        DROPBITS(current.bits);
                        if (state->have == 0) {
                            strm->msg = "invalid bit length repeat";
                            state->mode = BAD;
                            break;
                        }
                        len = state->lens[state->have - 1];
                        copy = 3 + BITS(2);
                        DROPBITS(2);
                    }
                    else if (current.val == 17) {
                        NEEDBITS(current.bits + 3);
                        DROPBITS(current.bits);
                        len = 0;
                        copy = 3 + BITS(3);
                        DROPBITS(3);
                    }
                    else {
                        NEEDBITS(current.bits + 7);
                        DROPBITS(current.bits);
                        len = 0;
                        copy = 11 + BITS(7);
                        DROPBITS(7);
                    }
                    if (state->have + copy > state->nlen + state->ndist) {
                        strm->msg = "invalid bit length repeat";
                        state->mode = BAD;
                        break;
                    }
                    while (copy--)
                        state->lens[state->have++] = (unsigned short)len;
                }
            }
            if (state->mode == BAD) break;
            state->next = state->codes;
            state->lencode = state->next;
            state->lenbits = 9;
            ret = inflate_table(
                LENS, state->lens, state->nlen, &state->next,
                &state->lenbits, state->work);
            if (ret) {
                strm->msg = "invalid literal/lengths set";
                state->mode = BAD;
                break;
            }
            state->distcode = state->next;
            state->distbits = 6;
            ret = inflate_table(
                DISTS, state->lens + state->nlen, state->ndist,
                &state->next, &state->distbits, state->work);
            if (ret) {
                strm->msg = "invalid distances set";
                state->mode = BAD;
                break;
            }
            state->mode = LEN;
            /* fall through */
        case LEN:
            if (have >= 6 && left >= 258) {
                RESTORE();
                inflate_fast(strm, out);
                LOAD();
                break;
            }
            for (;;) {
                current = state->lencode[BITS(state->lenbits)];
                if ((uInt)current.bits <= bits) break;
                PULLBYTE();
            }
            if (current.op && (current.op & 0xf0) == 0) {
                last = current;
                for (;;) {
                    current = state->lencode[last.val +
                        (BITS(last.bits + last.op) >> last.bits)];
                    if ((uInt)(last.bits + current.bits) <= bits)
                        break;
                    PULLBYTE();
                }
                DROPBITS(last.bits);
            }
            DROPBITS(current.bits);
            state->length = current.val;
            if ((int)current.op == 0) {
                state->mode = LIT;
                break;
            }
            if (current.op & 32) {
                state->mode = TYPE;
                break;
            }
            if (current.op & 64) {
                strm->msg = "invalid literal/length code";
                state->mode = BAD;
                break;
            }
            state->extra = (uInt)current.op & 15;
            state->mode = LENEXT;
            /* fall through */
        case LENEXT:
            if (state->extra) {
                NEEDBITS(state->extra);
                state->length += BITS(state->extra);
                DROPBITS(state->extra);
            }
            state->mode = DIST;
            /* fall through */
        case DIST:
            for (;;) {
                current = state->distcode[BITS(state->distbits)];
                if ((uInt)current.bits <= bits) break;
                PULLBYTE();
            }
            if ((current.op & 0xf0) == 0) {
                last = current;
                for (;;) {
                    current = state->distcode[last.val +
                        (BITS(last.bits + last.op) >> last.bits)];
                    if ((uInt)(last.bits + current.bits) <= bits)
                        break;
                    PULLBYTE();
                }
                DROPBITS(last.bits);
            }
            DROPBITS(current.bits);
            if (current.op & 64) {
                strm->msg = "invalid distance code";
                state->mode = BAD;
                break;
            }
            state->offset = current.val;
            state->extra = (uInt)current.op & 15;
            state->mode = DISTEXT;
            /* fall through */
        case DISTEXT:
            if (state->extra) {
                NEEDBITS(state->extra);
                state->offset += BITS(state->extra);
                DROPBITS(state->extra);
            }
            if (state->offset > state->whave + out - left) {
                strm->msg = "invalid distance too far back";
                state->mode = BAD;
                break;
            }
            state->mode = MATCH;
            /* fall through */
        case MATCH:
            if (left == 0) goto inf_leave;
            copy = out - left;
            if (state->offset > copy) {
                copy = state->offset - copy;
                if (copy > state->write) {
                    copy -= state->write;
                    from = state->window + (state->wsize - copy);
                }
                else
                    from = state->window + (state->write - copy);
                if (copy > state->length) copy = state->length;
            }
            else {
                from = put - state->offset;
                copy = state->length;
            }
            if (copy > left) copy = left;
            left -= copy;
            state->length -= copy;
            do {
                *put++ = *from++;
            } while (--copy);
            if (state->length == 0) state->mode = LEN;
            break;

        case LIT:
            if (left == 0) goto inf_leave;
            *put++ = (Byte)state->length;
            left--;
            state->mode = LEN;
            break;

        case CHECK:
            if (state->wrap) {
                NEEDBITS(32);
                out -= left;
                strm->total_out += out;
                state->total += out;
                if (out)
                    strm->adler = state->check =
                        adler32(
                            state->check, put - out, out);
                out = left;
                if (REVERSE(hold) != state->check) {
                    strm->msg = "incorrect data check";
                    state->mode = BAD;
                    break;
                }
                INITBITS();
            }
            state->mode = DONE;
            /* fall through */
        case DONE:
            ret = Z_STREAM_END;
            goto inf_leave;
        case BAD:
            ret = Z_DATA_ERROR;
            goto inf_leave;
        case MEM:
            return Z_MEM_ERROR;
        default:
            return Z_STREAM_ERROR;
        }
    }

inf_leave:
    RESTORE();
    if (state->wsize || (state->mode < CHECK && out != strm->avail_out)) {
        if (updatewindow(strm, out)) {
            state->mode = MEM;
            return Z_MEM_ERROR;
        }
    }
    in -= strm->avail_in;
    out -= strm->avail_out;
    strm->total_in += in;
    strm->total_out += out;
    state->total += out;
    if (state->wrap && out)
        strm->adler = state->check =
            adler32(
                state->check, strm->next_out - out, out);
    strm->data_type = state->bits + (state->last ? 64 : 0) +
        (state->mode == TYPE ? 128 : 0);
    if (((in == 0 && out == 0) || flush == Z_FINISH) && ret == Z_OK)
        ret = Z_BUF_ERROR;
    return ret;
}

int inflateEnd(z_stream* strm) {
    if (strm == nullptr || strm->state == nullptr || strm->zfree == nullptr)
        return Z_STREAM_ERROR;
    if (strm->state->window != nullptr)
        (strm->zfree)(strm->opaque, strm->state->window);
    (strm->zfree)(strm->opaque, strm->state);
    strm->state = nullptr;
    return Z_OK;
}
