#pragma once

#include "monolib/nand/CNReqtask.hpp"

// Lists the entries of the home (or share) directory.
class CNReqtaskReaddir : public CNReqtask {
public:
    // name-guess: Param::state, what the next step does
    enum State {
        STATE_READ_NUM,
        STATE_READ,
        STATE_READ_END,
        STATE_DONE
    };

    struct Param {
        char* nameList;
        u32 size;
        u32* num;
        bool share;
        s8 state;
    };

    virtual int update(void* block);

    static CNReqtask* setup(void* block, char* nameList, u32 size, u32* num, bool share);
};
