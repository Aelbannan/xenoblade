#pragma once

#include "monolib/nand/CNReqtask.hpp"

class CNBanner;

// Writes banner.bin, unless the home directory already has one.
class CNReqtaskSaveBanner : public CNReqtask {
public:
    // name-guess: Param::state, what the next step does
    enum State {
        STATE_CHANGE_DIR,
        STATE_OPEN,
        STATE_READ_LENGTH,
        STATE_CLOSE,
        STATE_DONE,
        STATE_CREATE,
        STATE_LOAD_BANNER,
        STATE_OPEN_TEMP,
        STATE_WRITE,
        STATE_CLOSE_TEMP,
        STATE_MOVE,
        STATE_MOVED
    };

    struct Param {
        CNBanner* banner;
        s8 state;
        u32 length;
        bool share;
    };

    virtual int update(void* block);
    virtual void close(void* block);

    static CNReqtask* setup(void* block, CNBanner* banner, bool share);

private:
    static const char* getTempPath(Param* param);
};
