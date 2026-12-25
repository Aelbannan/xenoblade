// The coefficients of a block after the first and the end of the block, for the three block decoders of
// mpvabdec.c: they include this file as their last statements. MPVABDEC_FACTOR(LEVEL) is twice the level, plus one
// where the block is not intra.
// One text fits retail's three functions exactly, and it was no inline function: that costs one register more, and
// the text shares the variable `code` with the function around it. Whether it was an included file or a macro
// cannot be seen in the image; the file and its name are a guess.

for (;;) {
    u32 bits = hi;
    if (bc != 0) bits |= lo >> (32 - bc);
    u32 idx = bits >> 24;
    switch (idx) {
    default:
        break;
    case 252: case 253: case 255: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, -);
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(6);
        continue;
    }
    case 248: case 249: case 251: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, -);
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(6);
        continue;
    }
    case 238: case 239: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, -);
        p += 3;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(7);
        continue;
    }
    case 236: case 237: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, -);
        p += 3;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(7);
        continue;
    }
    case 235: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, -);
        p += 4;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 234: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, -);
        p += 4;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 233: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, -);
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 232: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, -);
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 224: case 225: case 226: case 227: case 228: case 229: case 230: case 231: {
        p += 1;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(3);
        continue;
    }
    case 220: case 221: case 223: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, );
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(6);
        continue;
    }
    case 216: case 217: case 219: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, );
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(6);
        continue;
    }
    case 206: case 207: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, );
        p += 3;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(7);
        continue;
    }
    case 204: case 205: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, );
        p += 3;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(7);
        continue;
    }
    case 203: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, );
        p += 4;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 202: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, );
        p += 4;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 201: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, );
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 200: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, );
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 192: case 193: case 194: case 195: case 196: case 197: case 198: case 199: {
        p += 1;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(3);
        continue;
    }
    case 126: case 127: {
        MPVABDEC_PUT_SHORT_CODE(p[2], 1, -);
        p += 3;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(7);
        continue;
    }
    case 124: case 125: {
        MPVABDEC_PUT_SHORT_CODE(p[2], 1, -);
        p += 3;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(7);
        continue;
    }
    case 119: {
        MPVABDEC_PUT_SHORT_CODE(p[2], 1, -);
        p += 4;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 118: {
        MPVABDEC_PUT_SHORT_CODE(p[2], 1, -);
        p += 4;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 112: case 113: case 114: case 115: case 116: case 117: {
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(4);
        continue;
    }
    case 110: case 111: {
        MPVABDEC_PUT_SHORT_CODE(p[2], 1, );
        p += 3;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(7);
        continue;
    }
    case 108: case 109: {
        MPVABDEC_PUT_SHORT_CODE(p[2], 1, );
        p += 3;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(7);
        continue;
    }
    case 103: {
        MPVABDEC_PUT_SHORT_CODE(p[2], 1, );
        p += 4;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 102: {
        MPVABDEC_PUT_SHORT_CODE(p[2], 1, );
        p += 4;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 96: case 97: case 98: case 99: case 100: case 101: {
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(4);
        continue;
    }
    case 95: {
        MPVABDEC_PUT_SHORT_CODE(p[3], 1, -);
        p += 4;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 94: {
        MPVABDEC_PUT_SHORT_CODE(p[3], 1, -);
        p += 4;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 88: case 89: case 90: case 91: {
        p += 3;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(5);
        continue;
    }
    case 87: {
        MPVABDEC_PUT_SHORT_CODE(p[3], 1, );
        p += 4;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 86: {
        MPVABDEC_PUT_SHORT_CODE(p[3], 1, );
        p += 4;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 80: case 81: case 82: case 83: {
        p += 3;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(5);
        continue;
    }
    case 79: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 78: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 72: case 73: case 74: case 75: {
        p += 1;
        MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
        MPVABDEC_SKIP_BITS(5);
        continue;
    }
    case 71: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 70: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 64: case 65: case 66: case 67: {
        p += 1;
        MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
        MPVABDEC_SKIP_BITS(5);
        continue;
    }
    case 60: case 61: case 63: {
        p += 4;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(6);
        continue;
    }
    case 56: case 57: case 59: {
        p += 4;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(6);
        continue;
    }
    case 52: case 53: case 55: {
        p += 5;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(6);
        continue;
    }
    case 48: case 49: case 51: {
        p += 5;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(6);
        continue;
    }
    case 44: case 45: case 47: {
        p += 1;
        MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
        MPVABDEC_SKIP_BITS(6);
        continue;
    }
    case 40: case 41: case 43: {
        p += 1;
        MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
        MPVABDEC_SKIP_BITS(6);
        continue;
    }
    case 32: case 33: case 34: case 35: case 36: case 37: case 38: case 39: {
        bits <<= 1;
        code = hn->runLevel8[(bits >> 25) & 0x7F];
        blk->run = code & 0xFF;
        if (blk->run != 0x40) {
            blk->codeLen = code >> 16;
            blk->level = (s8)(code >> 8);
            bits >>= 0x21 - (s32)blk->codeLen;
            blk->sign = bits & 1;
        } else {
            blk->codeLen = 0x14;
            code = (s32)((bits >> 11) & 0xFFFF) >> 2;
            blk->run = (s8)(((s32)code >> 8) & 0xFFFFFF);
            code = (s8)((bits >> 13) & 0xFF);
            if ((code & 0x7F) == 0) {
                blk->codeLen = 0x1C;
                code = (code << 1) | ((bits >> 5) & 0xFF);
            }
            if ((s32)code < 0) {
                blk->sign = 1;
                code = -code;
            } else {
                blk->sign = 0;
            }
            blk->level = code;
        }
        MPVABDEC_SKIP_BITS(blk->codeLen);
        MPVABDEC_PUT_COEF();
        continue;
    }
    case 30: case 31: {
        p += 6;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(7);
        continue;
    }
    case 28: case 29: {
        p += 6;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(7);
        continue;
    }
    case 26: case 27: {
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
        MPVABDEC_SKIP_BITS(7);
        continue;
    }
    case 24: case 25: {
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
        MPVABDEC_SKIP_BITS(7);
        continue;
    }
    case 22: case 23: {
        p += 7;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(7);
        continue;
    }
    case 20: case 21: {
        p += 7;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(7);
        continue;
    }
    case 18: case 19: {
        p += 8;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(7);
        continue;
    }
    case 16: case 17: {
        p += 8;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(7);
        continue;
    }
    case 15: {
        p += 9;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 14: {
        p += 9;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 13: {
        p += 1;
        MPVABDEC_PUT_SHORT_CODE(p[0], 4, -);
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 12: {
        p += 1;
        MPVABDEC_PUT_SHORT_CODE(p[0], 4, );
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 11: {
        p += 10;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 10: {
        p += 10;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 9: {
        p += 3;
        MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 8: {
        p += 3;
        MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
        MPVABDEC_SKIP_BITS(8);
        continue;
    }
    case 4: case 5: case 6: case 7: {
        // 6-bit run and 8-bit level; a level byte of 0x00/0x80 extends to 16 bits, growing the code to 28 bits
        // (escape code, ISO 11172-2)
        bits <<= 1;
        blk->codeLen = 0x14;
        s32 v = (s32)((bits >> 11) & 0xFFFF) >> 2;
        blk->run = (s8)((v >> 8) & 0xFFFFFF);
        v = (s8)((bits >> 13) & 0xFF);
        if ((v & 0x7F) == 0) {
            blk->codeLen = 0x1C;
            v = (v << 1) | (s32)((bits >> 5) & 0xFF);
        }
        if (v < 0) {
            blk->sign = 1;
            v = -v;
        } else {
            blk->sign = 0;
        }
        blk->level = v;
        MPVABDEC_PUT_COEF();
        MPVABDEC_SKIP_BITS(blk->codeLen);
        continue;
    }
    case 2: case 3: {
        blk->codeLen = 0x0B;
        bits <<= 1;
        bits >>= 22;
        u32 t = hn->runLevel4[bits >> 1];
        MPVABDEC_SET_RUN_LEVEL(t);
        MPVABDEC_SKIP_BITS(blk->codeLen);
        MPVABDEC_PUT_COEF();
        continue;
    }
    case 1: {
        blk->codeLen = 0x0D;
        bits <<= 1;
        bits >>= 20;
        u32 t = hn->runLevel2[bits >> 1];
        MPVABDEC_SET_RUN_LEVEL(t);
        MPVABDEC_SKIP_BITS(blk->codeLen);
        MPVABDEC_PUT_COEF();
        continue;
    }
    case 0: {
        bits <<= 1;
        u32 t;
        if ((bits >> 24) != 0) {
            blk->codeLen = 0x0E;
            bits >>= 19;
            t = hn->runLevel1[bits >> 1];
        } else {
            bits <<= 8;
            if ((s32)bits < 0) {
                blk->codeLen = 0x0F;
                bits = (bits >> 26) & 0x1F;
                t = hn->runLevel0a[bits >> 1];
            } else {
                bits <<= 1;
                if ((s32)bits < 0) {
                    blk->codeLen = 0x10;
                    bits = (bits >> 26) & 0x1F;
                    t = hn->runLevel0b[bits >> 1];
                } else {
                    blk->codeLen = 0x11;
                    bits = (bits >> 25) & 0x1F;
                    t = hn->runLevel0c[bits >> 1];
                }
            }
        }
        MPVABDEC_SET_RUN_LEVEL(t);
        MPVABDEC_SKIP_BITS(blk->codeLen);
        MPVABDEC_PUT_COEF();
        continue;
    }
    case 254: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, -);
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(8);
        break;
    }
    case 250: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, -);
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(8);
        break;
    }
    case 240: case 241: case 242: case 243: case 244: case 245: case 246: case 247: {
        p += 1;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(5);
        break;
    }
    case 222: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, );
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(8);
        break;
    }
    case 218: {
        MPVABDEC_PUT_SHORT_CODE(p[1], 1, );
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(8);
        break;
    }
    case 208: case 209: case 210: case 211: case 212: case 213: case 214: case 215: {
        p += 1;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(5);
        break;
    }
    case 128: case 129: case 130: case 131: case 132: case 133: case 134: case 135: case 136: case 137: case 138: case 139: case 140: case 141: case 142: case 143: case 144: case 145: case 146: case 147: case 148: case 149: case 150: case 151: case 152: case 153: case 154: case 155: case 156: case 157: case 158: case 159: case 160: case 161: case 162: case 163: case 164: case 165: case 166: case 167: case 168: case 169: case 170: case 171: case 172: case 173: case 174: case 175: case 176: case 177: case 178: case 179: case 180: case 181: case 182: case 183: case 184: case 185: case 186: case 187: case 188: case 189: case 190: case 191: {
        MPVABDEC_SKIP_BITS(2);
        break;
    }
    case 120: case 121: case 122: case 123: {
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(6);
        break;
    }
    case 104: case 105: case 106: case 107: {
        p += 2;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(6);
        break;
    }
    case 92: case 93: {
        p += 3;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(7);
        break;
    }
    case 84: case 85: {
        p += 3;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(7);
        break;
    }
    case 76: case 77: {
        p += 1;
        MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
        MPVABDEC_SKIP_BITS(7);
        break;
    }
    case 68: case 69: {
        p += 1;
        MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
        MPVABDEC_SKIP_BITS(7);
        break;
    }
    case 62: {
        p += 4;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(8);
        break;
    }
    case 58: {
        p += 4;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(8);
        break;
    }
    case 54: {
        p += 5;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, -);
        MPVABDEC_SKIP_BITS(8);
        break;
    }
    case 50: {
        p += 5;
        MPVABDEC_PUT_SHORT_CODE(p[0], 1, );
        MPVABDEC_SKIP_BITS(8);
        break;
    }
    case 46: {
        p += 1;
        MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
        MPVABDEC_SKIP_BITS(8);
        break;
    }
    case 42: {
        p += 1;
        MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
        MPVABDEC_SKIP_BITS(8);
        break;
    }
    }
    break;
}

s32 last = blk->last;
if (last != blk->first) last = -last;
blk->last = last;
hn->bitsHi = hi;
hn->bitsLo = lo;
hn->bitCnt = bc;
hn->bitPtr = ptr;
return blk->last;
