#pragma once

#include "monolib/nand/CNReqtask.hpp"

// Creates a directory; an already existing one is not an error.
class CNReqtaskCreatedir : public CNReqtask {
public:
    // name-guess: Param::state, what the next step does
    enum State {
        STATE_CREATE,
        STATE_CREATED,
        STATE_DONE
    };

    struct Param {
        char name[13];
        u8 perm;
        bool share;
        s8 state;
    };

    virtual int update(void* block);

    static CNReqtask* setup(void* block, const char* name, u8 perm, bool share);
};
