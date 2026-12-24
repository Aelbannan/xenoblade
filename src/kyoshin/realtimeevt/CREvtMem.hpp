#pragma once

#include <types.h>

namespace cf {

// Memory of the realtime events (size 0x2C, member of cf::CTaskREvent). The arena is the preload
// buffer that cf::CInfoCf reports. Two equal chunks for the streamed sequence data come first; the
// sequence file and the event objects are carved off behind them. What does not fit goes to MEM2
// (chunks) or MEM1 (objects).
class CREvtMem {
public:
    CREvtMem();
    virtual ~CREvtMem();

    // The functions work on the one instance (name-guess, like the function names).

    // Sets up the arena and allocates both chunks. chunkSize 0 means 1 MB; the chunks leave
    // `reserve` bytes of the arena free. Returns the chunk size.
    static u32 initArena(u32 chunkSize, u32 reserve);
    // Gives back the chunks that came from MEM2.
    static void freeChunks();
    // Carves an aligned block off the arena. When it is full, falls back to MEM1 if asked to.
    static void* alloc(u32 size, u32 alignment, int useMEM1);
    // Frees a block that came from the heap; blocks inside the arena are left alone.
    static void free(void* ptr);
    static u8* getChunk(u32 index);

    static CREvtMem* sInstance;

private:
    enum {
        FLAG_CHUNK0_MEM2 = 0x2,
        FLAG_CHUNK1_MEM2 = 0x4
    };

    // Carves a 256-byte aligned block off the arena.
    u8* carveChunk(u32 size) {
        u8* pos = mArenaPos;
        if (pos + size > mArenaEnd) {
            return nullptr;
        }
        u32 rem = reinterpret_cast<u32>(pos) & 0xFF;
        u32 pad = 0;
        if (rem != 0) pad = 0x100 - rem;
        mArenaPos += size + pad;
        return pos + pad;
    }

    u32 mFlags;        // 0x04
    u8* mRegionStart;  // 0x08
    u32 mRegionSize;   // 0x0C
    u8* mChunks[2];    // 0x10
    u8* mArenaStart;   // 0x18
    u8* mArenaEnd;     // 0x1C
    u32 mArenaSize;    // 0x20
    u8* mArenaPos;     // 0x24
    f32 field_0x28;    // 0x28 - only cleared
};

} // namespace cf
