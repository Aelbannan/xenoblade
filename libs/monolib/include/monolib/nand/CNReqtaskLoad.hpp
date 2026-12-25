#pragma once

#include "monolib/nand/CNReqtask.hpp"

// Reads a whole file into a buffer.
class CNReqtaskLoad : public CNReqtask {
public:
    // name-guess: Param::state, what the next step does
    enum State {
        STATE_OPEN,
        STATE_READ,
        STATE_CLOSE,
        STATE_FLUSH,
        STATE_DONE
    };

    struct Param {
        char name[16];
        void* buf;
        u32 size;
        bool share;
        s8 state;
    };

    virtual int update(void* block);

    static CNReqtask* setup(void* block, const char* name, void* buf, u32 size, bool share);
};
