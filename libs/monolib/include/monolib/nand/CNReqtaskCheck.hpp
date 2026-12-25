#pragma once

#include "monolib/nand/CNReqtask.hpp"

// Asks the NAND whether the given number of blocks and files can be created.
class CNReqtaskCheck : public CNReqtask {
public:
    // name-guess: Param::state, what the next step does
    enum State {
        STATE_CHECK,
        STATE_CHECKED,
        STATE_DONE
    };

    struct Param {
        u32 neededBlocks;
        u32 neededFiles;
        u32* answer;
        s8 state;
    };

    virtual int update(void* block);

    static CNReqtask* setup(void* block, u32 neededBlocks, u32 neededFiles, u32* answer);
};
