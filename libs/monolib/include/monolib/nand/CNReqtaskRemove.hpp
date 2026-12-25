#pragma once

#include "monolib/nand/CNReqtask.hpp"

// Deletes a file.
class CNReqtaskRemove : public CNReqtask {
public:
    // name-guess: Param::state, what the next step does
    enum State {
        STATE_REMOVE,
        STATE_REMOVED,
        STATE_DONE
    };

    struct Param {
        char name[13];
        s8 state;
        bool share;
    };

    virtual int update(void* block);

    static CNReqtask* setup(void* block, const char* name, bool share);
};
