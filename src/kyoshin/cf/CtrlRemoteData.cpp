// Control data (name-guess): the save's value table, its packing codecs (zlib among them) and the callbacks told about
// each write. A file of its own: its tables stand behind the vtable of CtrlRemote.
#include <types.h>
#include <string.h>
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/IFlagEvent.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/lib/zlib.hpp" // zlib

// The control data (class and member names are guesses). Indices address values
// of four sizes: 32 words, 512 halfwords, 2048 bytes and 11440 bits.
class CtrlRemoteData {
public:
    CtrlRemoteData() {
        memset(mValues, 0, sizeof(mValues));
        memset(mEvents, 0, sizeof(mEvents));
        memset(field_1214, 0, sizeof(field_1214));
    }

    static CtrlRemoteData* getInstance() {
        static CtrlRemoteData instance;
        return &instance;
    }

    void clear() { memset(mValues, 0, sizeof(mValues)); }

    u32* mapIndex(s32 index, s32* typeOut, s32* idxOut);
    u32 getValue(s32 index);
    void setValue(u32 index, u32 value);

    u32 mValues[0x1214 / 4];       // 0x0000
    u32 field_1214[8];             // 0x1214
    cf::IFlagEvent* mEvents[8];    // 0x1234 told about every write
};

// How the values of an index range are packed.
enum CtrlRemoteValueType {
    CTRL_VALUE_BIT = 1,
    CTRL_VALUE_BYTE = 2,
    CTRL_VALUE_HALF = 3,
    CTRL_VALUE_WORD = 4
};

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

// zlib allocation callback.
void* allocZeroed(void* opaque, unsigned int count, unsigned int size)
{
    u32 total = count * size;
    u8* p = static_cast<u8*>(mtl::MemManager::allocate_head(cf::CfRes::getHeapHandle(), total, 4));
    if (p != nullptr && size != 0) {
        memset(p, 0, size);
    }
    if (p == nullptr) {
        p = static_cast<u8*>(mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM2(), total, 4));
    }
    return p;
}

// zlib release callback.
void freeInflateBuffer(void* opaque, void* ptr)
{
    if (ptr != nullptr) {
        mtl::MemManager::deallocate(ptr);
    }
    if (opaque != nullptr) {
        return;
    }
}

// Type 1, LZSS: a flag byte for eight steps, lowest bit first. 1 is a literal byte; 0 is two bytes with the distance
// (12 bits, 0 ends the data) and the length minus 3. Returns the size of the data.
u32 decodeLZSS(void* dest, CtrlRemoteBuf* buf, u32 packedSize)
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
u32 decodeWithHeap(void* dest, CtrlRemoteBuf* buf, u32 packedSize)
{
    z_stream strm;
    u32 size = buf->mSize;
    strm.avail_out = size;
    strm.avail_in = packedSize;
    strm.next_out = static_cast<Byte*>(dest);
    strm.zalloc = allocZeroed;
    strm.zfree = freeInflateBuffer;
    strm.opaque = nullptr;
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

// Type 3, byte pairs: each block starts with a table that gives two bytes for each code, followed by the number of
// codes (16 bits) and the codes. A code that stands for itself is a literal; the others are taken apart until only
// literals are left. Returns the size of the data.
u32 decodeDict(void* dest, CtrlRemoteBuf* buf, u32 packedSize)
{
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
u32 decodeBuffer(void* dest, CtrlRemoteBuf* src, s32 type, u32 packedSize)
{
    if (type == 1) {
        return decodeLZSS(dest, src, packedSize);
    }
    if (type == 2) {
        return decodeWithHeap(dest, src, packedSize);
    }
    if (type == 3) {
        return decodeDict(dest, src, packedSize);
    }
    memcpy(dest, src->mData, src->mSize);
    return src->mSize;
}

// Zero all values.
void clearGameFlagData()
{
    CtrlRemoteData::getInstance()->clear();
}

u32* getGameFlagData()
{
    return CtrlRemoteData::getInstance()->mValues;
}

int getGameFlagDataSize() { return 4628; }

u32 getGameFlag(int id)
{
    return CtrlRemoteData::getInstance()->getValue(id);
}

void setGameFlag(u32 id, u32 value)
{
    CtrlRemoteData::getInstance()->setValue(id, value);
}

u32* fetchGameFlagData()
{
    return CtrlRemoteData::getInstance()->mValues;
}

// Word that holds value `index`, its type and its position within the type's
// range. Null when the index is out of range.
u32* CtrlRemoteData::mapIndex(s32 index, s32* typeOut, s32* idxOut)
{
    u32* word = mValues;

    if ((u32)index <= 0x1F) {
        *idxOut = 0;
        word = &word[index];
        *typeOut = CTRL_VALUE_WORD;
        return word;
    }

    s32 v = index - 0x20;
    if ((u32)v <= 0x1FF) {
        *idxOut = v;
        word = &word[v / 2 + 0x20];
        *typeOut = CTRL_VALUE_HALF;
        return word;
    }

    v = index - 0x220;
    if ((u32)v <= 0x7FF) {
        *idxOut = v;
        word = &word[v / 4 + 0x120];
        *typeOut = CTRL_VALUE_BYTE;
        return word;
    }

    v = index - 0xA20;
    if ((u32)v <= 0x2CAF) {
        *idxOut = v;
        word = &word[v / 32 + 0x320];
        *typeOut = CTRL_VALUE_BIT;
        return word;
    }

    *idxOut = 0;
    *typeOut = 0;
    return nullptr;
}

u32 CtrlRemoteData::getValue(s32 index)
{
    s32 type;
    s32 idx;
    u32 mask;

    s32 shift = 0;
    u32* ptr = mapIndex(index, &type, &idx);
    if (ptr == nullptr) {
        return 0;
    }

    switch (type) {
    case CTRL_VALUE_WORD:
        mask = 0xFFFFFFFF;
        shift = 0;
        break;
    case CTRL_VALUE_HALF:
        mask = sCtrlRemoteHalfMasks[idx & 1];
        shift = (idx & 1) << 4;
        break;
    case CTRL_VALUE_BYTE:
        mask = sCtrlRemoteByteMasks[idx & 3];
        shift = (idx & 3) << 3;
        break;
    case CTRL_VALUE_BIT:
        mask = sCtrlRemoteBitMasks[idx & 0x1F];
        shift = idx & 0x1F;
        break;
    }

    return (*ptr & mask) >> shift;
}

// Store a value, limited to the range of its type, and tell the events.
void CtrlRemoteData::setValue(u32 index, u32 value)
{
    s32 type;
    s32 idx;
    s32 shift = 0;
    u32 word;
    u32 mask;

    u32* ptr = mapIndex(index, &type, &idx);
    if (ptr != nullptr) {
        switch (type) {
        case CTRL_VALUE_WORD:
            mask = 0xFFFFFFFF;
            shift = 0;
            break;
        case CTRL_VALUE_HALF:
            if (value > 0xFFFF) {
                value = 0xFFFF;
            }
            mask = sCtrlRemoteHalfMasks[idx & 1];
            shift = (idx & 1) << 4;
            break;
        case CTRL_VALUE_BYTE:
            if (value > 0xFF) {
                value = 0xFF;
            }
            mask = sCtrlRemoteByteMasks[idx & 3];
            shift = (idx & 3) << 3;
            break;
        case CTRL_VALUE_BIT:
            if (value > 1) {
                value = 1;
            }
            mask = sCtrlRemoteBitMasks[idx & 0x1F];
            shift = idx & 0x1F;
            break;
        }

        word = *ptr;
        u32 cleared = word & ~mask;
        u32 newBits = (value << shift) & mask;
        u32 oldValue = (word & mask) >> shift;
        *ptr = cleared | newBits;

        for (s32 i = 0; i < 8; i++) {
            if (mEvents[i] != nullptr) {
                mEvents[i]->FlagEvent1(index, value, oldValue);
            }
        }
    }
}

// Register an event in the first free slot.
void addFlagEvent(cf::IFlagEvent* event)
{
    for (s32 i = 0; i < 8; i++) {
        if (CtrlRemoteData::getInstance()->mEvents[i] == nullptr) {
            CtrlRemoteData::getInstance()->mEvents[i] = event;
            break;
        }
    }
}

// Remove an event.
void removeFlagEvent(cf::IFlagEvent* event)
{
    for (s32 i = 0; i < 8; i++) {
        if (CtrlRemoteData::getInstance()->mEvents[i] == event) {
            CtrlRemoteData::getInstance()->mEvents[i] = nullptr;
        }
    }
}
