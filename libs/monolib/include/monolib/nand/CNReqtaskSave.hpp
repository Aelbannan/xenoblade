#pragma once

#include "monolib/nand/CNReqtask.hpp"

// Writes a buffer to a temporary file and moves it over the real one.
class CNReqtaskSave : public CNReqtask {
public:
    // name-guess: Param::state, what the next step does
    enum State {
        STATE_OPEN,
        STATE_WRITE,
        STATE_CLOSE,
        STATE_MOVE,
        STATE_MOVED,
        STATE_DONE,
        STATE_CREATED
    };

    struct Param {
        char name[16];
        const void* buf;
        u32 size;
        u8 perm;
        bool share;
        s8 state;
    };

    virtual int update(void* block);

    static CNReqtask* setup(void* block, const char* name, const void* buf, u32 size, u8 perm,
                            bool share);

private:
    static const char* getTempPath(Param* param);
};
