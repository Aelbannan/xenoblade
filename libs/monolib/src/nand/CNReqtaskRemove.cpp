#include "monolib/nand/CNReqtaskRemove.hpp"

#include <string.h>

static CNReqtaskRemove sTask;

CNReqtask* CNReqtaskRemove::setup(void* block, const char* name, bool share) {
    Param* param = static_cast<Param*>(block);

    strcpy(param->name, name);
    param->share = share;
    param->state = STATE_REMOVE;
    return &sTask;
}

int CNReqtaskRemove::update(void* block) {
    Param* param = static_cast<Param*>(block);

    if (sBusy) {
        return RESULT_RUNNING;
    }
    if (param->state > STATE_REMOVE && sResult < 0) {
        return RESULT_FAILED;
    }

    switch (param->state) {
    case STATE_REMOVE:
        if (remove(getPath(param->name, param->share)) != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_REMOVED;
        break;
    case STATE_REMOVED:
        param->state = STATE_DONE;
        break;
    case STATE_DONE:
        return RESULT_DONE;
    }
    return RESULT_RUNNING;
}
