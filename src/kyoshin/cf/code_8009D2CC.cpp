// Control data (name-guess): the save's value table, its packing codecs (zlib
// among them) and the callbacks told about each write. A source file of its
// own: in .data its mask tables come after CtrlRemote's vtable.
#include <types.h>
#include <string.h>
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/lib/UnkClass_80460C34.hpp" // zlib

// Serialized control-data buffer parsed by CtrlRemote_DispatchBufOp:
// [0x00 u32 kind][0x04 u32 payload size][0x08 payload bytes].
struct CtrlRemoteBuf {
    u32 field_00;   // 0x00
    u32 mSize;      // 0x04
    u8 mData[4];    // 0x08 (payload follows the 8-byte header)
};

// Typed-parse helpers dispatched by CtrlRemote_DispatchBufOp (defined
// below). C linkage keeps the retail unmangled reloc names.
extern "C" u32 CtrlRemote_DecodeLZSS(void* dest, CtrlRemoteBuf* buf, u32 arg);
extern "C" u32 CtrlRemote_RunWithHeapCtx(void* dest, CtrlRemoteBuf* buf, u32 arg);
extern "C" u32 CtrlRemote_DecodeDict(void* dest, CtrlRemoteBuf* buf, u32 arg);

// zlib heap alloc/free callbacks installed into the inflate z_stream (zalloc/
// zfree); defined in this TU (C linkage so the address-of relocs match retail).
extern "C" void* CtrlRemote_AllocZeroed(void* opaque, unsigned int items, unsigned int size);
extern "C" void CtrlRemote_FreeBuffer(void* opaque, void* ptr);

// Object stored in the shared control-data slots (buf + 0x1234 + 4*i);
// vtable slot 3 (offset 0x0C) receives (index, clamped value, extracted bits)
// when CtrlRemote_WriteBufBits writes a control-data field.
class CtrlDataSlotObj {
public:
    virtual void vf00();
    virtual void vf03(u32 index, u32 value, u32 bits);
};

// Retail bit-setter over the control-data buffer; defined in this TU.
extern "C" void CtrlRemote_WriteBufBits(u32* buffer, u32 index, u32 value);

u32 CtrlRemote_TestSharedBit(u32* buffer, s32 index);

// Control-index -> (word pointer, type, sub-index) mapper; defined in this TU.
extern "C" u32* CtrlRemote_MapDataIndex(u32* buffer, s32 index, s32* typeOut, s32* idxOut);

// Control data: 0x1214 bytes of values, then eight words and the eight
// registered slot objects. Zeroed on first use.
u8 sCtrlRemoteBufInitialized;
u32 sCtrlRemoteSharedBuf[0x1254 / 4];

// Bits of a control-data value inside its word, by value size.
u32 sCtrlRemoteHalfMasks[2] = { 0x0000FFFF, 0xFFFF0000 };
u32 sCtrlRemoteByteMasks[4] = { 0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000 };
u32 sCtrlRemoteBitMasks[32] = {
    0x00000001, 0x00000002, 0x00000004, 0x00000008,
    0x00000010, 0x00000020, 0x00000040, 0x00000080,
    0x00000100, 0x00000200, 0x00000400, 0x00000800,
    0x00001000, 0x00002000, 0x00004000, 0x00008000,
    0x00010000, 0x00020000, 0x00040000, 0x00080000,
    0x00100000, 0x00200000, 0x00400000, 0x00800000,
    0x01000000, 0x02000000, 0x04000000, 0x08000000,
    0x10000000, 0x20000000, 0x40000000, 0x80000000,
};

// Allocate a*b bytes (4-aligned) from the default heap, zero the first b
// bytes, and fall back to the MEM2 heap if the first allocation fails.
// zlib zalloc callback: `opaque` is unused.
void* CtrlRemote_AllocZeroed(void* opaque, unsigned int a, unsigned int b)
{
    u32 total = a * b;
    u8* p = static_cast<u8*>(mtl::MemManager::allocate_head(CfRes_getHeapHandle(), total, 4));
    if (p != NULL && b != 0) {
        memset(p, 0, b);
    }
    if (p == NULL) {
        p = static_cast<u8*>(mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM2(), total, 4));
    }
    return p;
}

// zlib zfree callback: free a heap buffer when non-null. The trailing
// `opaque` guard is a no-op (the function returns anyway) but keeps it live
// across the deallocate call, reproducing retail's r31 frame.
void CtrlRemote_FreeBuffer(void* opaque, void* ptr)
{
    if (ptr != NULL) {
        mtl::MemManager::deallocate(ptr);
    }
    if (opaque != NULL) {
        return;
    }
}

// Type-1 control-data parser: LZ-style decoder over the payload bytes.
// Flag bits are consumed LSB-first, one byte at a time (refilled every 8
// iterations): bit=1 copies one literal byte, bit=0 reads a two-byte LZSS
// token - 12-bit back-distance ((b1 & 0xF0) << 8 | b0), 0 terminates the
// stream - and a run length of (b1 & 0xF) + 3 bytes copied from out-dist.
// Returns the total number of bytes written.
u32 CtrlRemote_DecodeLZSS(void* dest, CtrlRemoteBuf* buf, u32 arg)
{
    u16 flags = 0;
    u8* out = static_cast<u8*>(dest);
    u8* in = buf->mData;
    u32 total = 0;
    s32 bits = 1;
    while (true) {
        bits--;
        flags >>= 1;
        if (bits <= 0) {
            flags = *in++;
            bits = 8;
        }
        if ((flags & 1) != 0) {
            *out++ = *in++;
            total++;
        } else {
            u8 lo = in[0];
            u8 hi = in[1];
            in += 2;
            u32 n = lo | ((hi & 0xF0) << 4);
            if (n == 0) {
                break;
            }
            u8* src = out - n;
            n = (hi & 0xF) + 3;
            total += n;
            for (; n != 0; n--) {
                *out++ = *src++;
            }
        }
    }
    return total;
}

// Type-2 control-data parser: zlib-inflate the payload into `dest` in one
// Z_FINISH pass (Z_OK/Z_STREAM_END accepted) and return the output size.
u32 CtrlRemote_RunWithHeapCtx(void* dest, CtrlRemoteBuf* buf, u32 arg)
{
    z_stream strm;
    u32 size = buf->mSize;
    strm.avail_out = size;
    strm.avail_in = arg;
    strm.next_out = static_cast<z_uchar*>(dest);
    strm.zalloc = CtrlRemote_AllocZeroed;
    strm.zfree = CtrlRemote_FreeBuffer;
    strm.opaque = 0;
    strm.next_in = buf->mData;
    if (inflateInit_(&strm, "1.2.3", sizeof(z_stream)) != Z_OK) {
        return 0;
    }
    s32 v = inflate(&strm, Z_FINISH);
    if (v != Z_STREAM_END) {
        inflateEnd(&strm);
        if (v != Z_OK) {
            return 0;
        }
    }
    if (inflateEnd(&strm) != Z_OK) {
        return 0;
    }
    return size;
}

// Type-3 control-data parser: dictionary decoder over the payload.
//
// The payload is a sequence of blocks. Each block starts with a table-
// description section: bytes >0x7f accumulate extra index (idx += b - 0x7f),
// then (b + 1) pairs of bytes fill tblMain/tblSub side by side starting at
// idx (even-position bytes go to tblMain, odd-position bytes to tblSub);
// filling stops early for a position when its tblMain byte equals the
// position itself, or when idx reaches 0x100. The rest of the block is a
// 16-bit big-endian count of codes; each code byte is either a literal
// (byte == tblMain[byte]) written to the output, or expanded by pushing
// tblSub[byte] and tblMain[byte] onto a small LIFO queue that is drained
// before further input is consumed.
// Returns the number of output bytes produced.
u32 CtrlRemote_DecodeDict(void* dest, CtrlRemoteBuf* buf, u32 arg)
{
    // Declared so MWCC's stack layout matches retail:
    // initTbl@0x228, tblMain@0x128, tblSub@0x28, queue@0x08.
    u8 initTbl[0x100]; // scratch identity table, copied over tblMain per block
    u8 tblMain[0x100]; // primary dictionary (literal/replacement map)
    u8 tblSub[0x100];  // secondary dictionary (expansion prefixes)
    u8 queue[0x20];    // pending expansion output (LIFO)
    u8* out = static_cast<u8*>(dest);
    u8* in = buf->mData;
    u32 size = buf->mSize;
    u32 pos = 0;
    u32 total = 0;
    s32 i;
    for (i = 0; i < 0x100; i++) {
        initTbl[i] = i;
    }
    while (pos < size) {
        s32 b = in[pos++];
        memcpy(tblMain, initTbl, 0x100);
        s32 idx = 0;
        while (true) {
            if (b > 0x7f) {
                idx += b - 0x7f;
                b = 0;
            }
            if (idx == 0x100) {
                break;
            }
            for (i = 0; i <= b; i++) {
                s32 c = in[pos++];
                tblMain[idx] = c;
                if (idx != c) {
                    tblSub[idx] = in[pos++];
                }
                idx++;
            }
            if (idx == 0x100) {
                break;
            }
            b = in[pos++];
        }
        s32 rep;
        s32 sp = 0;
        s32 code = in[pos++] << 8;
        code += in[pos++];
        while (true) {
            s32 c;
            if (sp != 0) {
                c = queue[--sp];
            } else {
                if (code-- == 0) {
                    break;
                }
                c = in[pos++];
            }
            rep = tblMain[c];
            if (c == rep) {
                *out++ = c;
                total++;
            } else {
                queue[sp++] = tblSub[c];
                queue[sp++] = rep;
            }
        }
    }
    return total;
}

// Parse a serialized control buffer into `dest`: type 1/2/3 dispatch to the
// typed parsers, otherwise the payload is memcpy'd and its size returned.
u32 CtrlRemote_DispatchBufOp(void* dest, CtrlRemoteBuf* src, s32 type, u32 arg)
{
    if (type == 1) {
        return CtrlRemote_DecodeLZSS(dest, src, arg);
    }
    if (type == 2) {
        return CtrlRemote_RunWithHeapCtx(dest, src, arg);
    }
    if (type == 3) {
        return CtrlRemote_DecodeDict(dest, src, arg);
    }
    memcpy(dest, src->mData, src->mSize);
    return src->mSize;
}

// Clear the shared control-data buffer (initializing it first if needed).
void CtrlRemote_InitSharedBufVoid()
{
    s32 flag = (s8)sCtrlRemoteBufInitialized;
    if (flag == 0) {
        memset(sCtrlRemoteSharedBuf, 0, 0x1214);
        memset(&sCtrlRemoteSharedBuf[0x1234 / 4], 0, 0x20);
        memset(&sCtrlRemoteSharedBuf[0x1214 / 4], 0, 0x20);
        sCtrlRemoteBufInitialized = 1;
    }
    memset(sCtrlRemoteSharedBuf, 0, 0x1214);
}

// Return a pointer to the shared control-data buffer, initializing it once.
u32* CtrlRemote_GetSharedBufPtr()
{
    s32 flag = (s8)sCtrlRemoteBufInitialized;
    if (flag == 0) {
        memset(sCtrlRemoteSharedBuf, 0, 0x1214);
        memset(&sCtrlRemoteSharedBuf[0x1234 / 4], 0, 0x20);
        memset(&sCtrlRemoteSharedBuf[0x1214 / 4], 0, 0x20);
        sCtrlRemoteBufInitialized = 1;
    }
    return sCtrlRemoteSharedBuf;
}

int CtrlRemote_GetFixedSize1214() { return 4628; }

u32* CtrlRemote_MapDataIndex(u32* buffer, s32 index, s32* typeOut, s32* idxOut);

extern "C" u32 CtrlRemote_TouchBitByArg(int arg)
{
	s32 flag = (s8)sCtrlRemoteBufInitialized;
	if (flag == 0) {
		memset(sCtrlRemoteSharedBuf, 0, 0x1214);
		memset(&sCtrlRemoteSharedBuf[0x1234 / 4], 0, 0x20);
		memset(&sCtrlRemoteSharedBuf[0x1214 / 4], 0, 0x20);
		sCtrlRemoteBufInitialized = 1;
	}
	return CtrlRemote_TestSharedBit(sCtrlRemoteSharedBuf, arg);
}

// Set a control-data bit: initialize the shared buffer if needed, then write
// `value` at index `destination` via the retail bit-setter.
void CtrlRemote_SetSharedBit(u32 destination, u32 value)
{
    s32 flag = (s8)sCtrlRemoteBufInitialized;
    if (flag == 0) {
        memset(sCtrlRemoteSharedBuf, 0, 0x1214);
        memset(&sCtrlRemoteSharedBuf[0x1234 / 4], 0, 0x20);
        memset(&sCtrlRemoteSharedBuf[0x1214 / 4], 0, 0x20);
        sCtrlRemoteBufInitialized = 1;
    }
    CtrlRemote_WriteBufBits(sCtrlRemoteSharedBuf, destination, value);
}

// Return a pointer to the shared control-data buffer, initializing it once.
u32* CtrlRemote_FetchSharedBufPtr()
{
    s32 flag = (s8)sCtrlRemoteBufInitialized;
    if (flag == 0) {
        memset(sCtrlRemoteSharedBuf, 0, 0x1214);
        memset(&sCtrlRemoteSharedBuf[0x1234 / 4], 0, 0x20);
        memset(&sCtrlRemoteSharedBuf[0x1214 / 4], 0, 0x20);
        sCtrlRemoteBufInitialized = 1;
    }
    return sCtrlRemoteSharedBuf;
}

// Control-index -> (word pointer, type, sub-index) mapper. The four ranges
// (bits, nibbles, bytes, bit-planes) live in successive regions of the shared
// buffer; each entry's sub-index and element size select the word and mask.
// Each arm forms the word pointer before storing the type (retail colours the
// address ahead of the type constant).
u32* CtrlRemote_MapDataIndex(u32* buffer, s32 index, s32* typeOut, s32* idxOut)
{
	s32 v;

	if ((u32)index <= 0x1F) {
		*idxOut = 0;
		buffer = &buffer[index];
		*typeOut = 4;
		return buffer;
	}

	v = index - 0x20;
	if ((u32)v <= 0x1FF) {
		*idxOut = v;
		buffer = &buffer[v / 2 + 0x20];
		*typeOut = 3;
		return buffer;
	}

	v = index - 0x220;
	if ((u32)v <= 0x7FF) {
		*idxOut = v;
		buffer = &buffer[v / 4 + 0x120];
		*typeOut = 2;
		return buffer;
	}

	v = index - 0xA20;
	if ((u32)v <= 0x2CAF) {
		*idxOut = v;
		buffer = &buffer[v / 32 + 0x320];
		*typeOut = 1;
		return buffer;
	}

	*idxOut = 0;
	*typeOut = 0;
	return NULL;
}

u32 CtrlRemote_TestSharedBit(u32* buffer, s32 index)
{
	s32 shift;
	s32 type;
	s32 idx;
	u32 mask;
	u32* ptr;

	shift = 0;
	ptr = CtrlRemote_MapDataIndex(buffer, index, &type, &idx);
	if (ptr == NULL) {
		return 0;
	}

	switch (type) {
	case 4:
		mask = 0xFFFFFFFF;
		shift = 0;
		break;
	case 3:
		mask = sCtrlRemoteHalfMasks[idx & 1];
		shift = (idx & 1) << 4;
		break;
	case 2:
		mask = sCtrlRemoteByteMasks[idx & 3];
		shift = (idx & 3) << 3;
		break;
	case 1:
		mask = sCtrlRemoteBitMasks[idx & 0x1F];
		shift = idx & 0x1F;
		break;
	}

	return (*ptr & mask) >> shift;
}

// Set a control-data field: map `index` to a (word, mask, shift), splice
// `value` into that word's bit range, then notify every registered callback
// object with (index, clamped value, extracted old bits). The switch has no
// default: on an out-of-range type the mask/shift keep their entry values and
// the word write still happens (matching retail).
void CtrlRemote_WriteBufBits(u32* buffer, u32 index, u32 value)
{
    s32 type;
    s32 idx;
    s32 shift = 0;
    u32* ptr;
    u32 word;
    u32 cleared; // name-guess: old word with the target bit field cleared
    u32 newBits;
    u32 mask;
    u32 bits;
    s32 i;

    ptr = CtrlRemote_MapDataIndex(buffer, index, &type, &idx);
    if (ptr != NULL) {
        switch (type) {
        case 4:
            mask = 0xFFFFFFFF;
            shift = 0;
            break;
        case 3:
            if (value > 0xFFFF) {
                value = 0xFFFF;
            }
            mask = sCtrlRemoteHalfMasks[idx & 1];
            shift = (idx & 1) << 4;
            break;
        case 2:
            if (value > 0xFF) {
                value = 0xFF;
            }
            mask = sCtrlRemoteByteMasks[idx & 3];
            shift = (idx & 3) << 3;
            break;
        case 1:
            if (value > 1) {
                value = 1;
            }
            mask = sCtrlRemoteBitMasks[idx & 0x1F];
            shift = idx & 0x1F;
            break;
        }

        // Splice the (masked, shifted) value into the target word.
        word = *ptr;
        cleared = word & ~mask;
        newBits = (value << shift) & mask;
        bits = (word & mask) >> shift;
        *ptr = cleared | newBits;

        for (i = 0; i < 8; i++) {
            CtrlDataSlotObj* obj = (CtrlDataSlotObj*)buffer[0x1234 / 4 + i];
            if (obj != NULL) {
                obj->vf03(index, value, bits);
            }
        }
    }
}

// Register a control callback object into one of the 8 shared control-data
// slots (buf + 0x1234 + 4*i). The shared buffer is lazily zero-initialized
// once. NOTE: guard1 reads the global directly (not the local) - MWCC hoists
// that loop-invariant load into the preheader and coalesces it with the
// `flag` local, so the retail's pre-loop lbz + per-iteration extsb. + the
// `li r0,1` after the first init all come out naturally. Removing the local
// or reading it in the guard regresses the bytes.
void CtrlRemote_ResetSlotArrayObj(void* obj)
{
    s8 flag = sCtrlRemoteBufInitialized;
    for (s32 i = 0; i < 8; i++) {
        if ((s8)sCtrlRemoteBufInitialized == 0) {
            memset(sCtrlRemoteSharedBuf, 0, 0x1214);
            memset(&sCtrlRemoteSharedBuf[0x1234 / 4], 0, 0x20);
            memset(&sCtrlRemoteSharedBuf[0x1214 / 4], 0, 0x20);
            sCtrlRemoteBufInitialized = 1;
            flag = 1;
        }
        if (sCtrlRemoteSharedBuf[0x1234 / 4 + i] == 0) {
            if ((s8)sCtrlRemoteBufInitialized == 0) {
                memset(sCtrlRemoteSharedBuf, 0, 0x1214);
                memset(&sCtrlRemoteSharedBuf[0x1234 / 4], 0, 0x20);
                memset(&sCtrlRemoteSharedBuf[0x1214 / 4], 0, 0x20);
                sCtrlRemoteBufInitialized = 1;
                flag = 1;
            }
            sCtrlRemoteSharedBuf[0x1234 / 4 + i] = (u32)obj;
            break;
        }
    }
}

// Clear a control-data slot: ensure the shared buffer is initialized once
// (the retail keeps the flag in a local across the whole loop, so both init
// guards survive), then find the slot holding `index` and clear it.
// Each lazy-init block re-reads the buffer base into its own local so the
// allocator keeps one pointer copy per block, as in retail.
void CtrlRemote_ResetSlotArrayByIndex(u32 index)
{
    s32 flag = sCtrlRemoteBufInitialized;
    u32* slot = sCtrlRemoteSharedBuf;
    for (s32 i = 0; i < 8; i++) {
        if ((s8)sCtrlRemoteBufInitialized == 0) {
            u32* b = sCtrlRemoteSharedBuf;
            memset(b, 0, 0x1214);
            memset(&b[0x1234 / 4], 0, 0x20);
            memset(&b[0x1214 / 4], 0, 0x20);
            sCtrlRemoteBufInitialized = 1;
            flag = 1;
        }
        if (slot[0x1234 / 4] == index) {
            if ((s8)sCtrlRemoteBufInitialized == 0) {
                u32* b = sCtrlRemoteSharedBuf;
                memset(b, 0, 0x1214);
                memset(&b[0x1234 / 4], 0, 0x20);
                memset(&b[0x1214 / 4], 0, 0x20);
                sCtrlRemoteBufInitialized = 1;
                flag = 1;
            }
            slot[0x1234 / 4] = 0;
        }
        slot += 1;
    }
}
