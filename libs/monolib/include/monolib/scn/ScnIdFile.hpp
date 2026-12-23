#pragma once

#include <types.h>

// Map id/collision data handed to CScnItemId (CScn::createItemId) and parsed
// by CScnColiHandle::parseChunks. The blob is either a bare "IDDE" chunk file or a
// "WPOI" file that wraps one: the WPOI header is followed by the walk-node
// config UnkClass_8047CD0C::initFromConfig reads, and names the offset of
// the inner IDDE file.

// "WPOI" wrapper header (0x0C bytes); the node config follows it.
struct ScnWpoiHeader {
    u32 magic;       // 0x00 'WPOI'
    u32 field_0x4;   // 0x04
    u32 idFileOffset; // 0x08 offset of the wrapped "IDDE" file
};

// One entry of the IDDE chunk directory (8 bytes).
struct ScnResEntry {
    u16 type;
    u16 count;  // number of records in the chunk
    u32 offset; // from the start of the IDDE file
};

// "IDDE" chunk file: header, then the chunk directory.
struct ScnIdFile {
    u32 magic;              // 0x00 'IDDE'
    u16 version;            // 0x04 0x3EA
    u16 numEntries;         // 0x06
    ScnResEntry entries[1]; // 0x08 numEntries entries

    // Table at an offset stored in the file. (name-guess)
    template <typename T>
    T* getData(u32 offset) {
        return (T*)((u8*)this + offset);
    }
};
