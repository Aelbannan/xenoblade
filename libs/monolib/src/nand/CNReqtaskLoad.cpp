#include "monolib/nand/CNReqtaskLoad.hpp"

#include <string.h>

#include <revolution/OS.h>

static CNReqtaskLoad sTask;

CNReqtask* CNReqtaskLoad::setup(void* block, const char* name, void* buf, u32 size, bool share) {
    Param* param = static_cast<Param*>(block);

    strcpy(param->name, name);
    param->buf = buf;
    param->size = size;
    param->share = share;
    param->state = STATE_OPEN;
    return &sTask;
}

int CNReqtaskLoad::update(void* block) {
    Param* param = static_cast<Param*>(block);

    if (sBusy) {
        return RESULT_RUNNING;
    }
    if (param->state > STATE_OPEN && sResult < 0) {
        return RESULT_FAILED;
    }

    switch (param->state) {
    case STATE_OPEN:
        if (open(getPath(param->name, param->share), NAND_ACCESS_READ) != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_READ;
        break;
    case STATE_READ:
        if (read(param->buf, param->size) != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_CLOSE;
        break;
    case STATE_CLOSE:
        if (closeFile() != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_FLUSH;
        break;
    case STATE_FLUSH:
        DCFlushRange(param->buf, param->size);
        param->state = STATE_DONE;
        break;
    case STATE_DONE:
        return RESULT_DONE;
    }
    return RESULT_RUNNING;
}
