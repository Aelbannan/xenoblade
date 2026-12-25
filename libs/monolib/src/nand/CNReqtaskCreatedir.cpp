#include "monolib/nand/CNReqtaskCreatedir.hpp"

#include <string.h>

static CNReqtaskCreatedir sTask;

CNReqtask* CNReqtaskCreatedir::setup(void* block, const char* name, u8 perm, bool share) {
    Param* param = static_cast<Param*>(block);

    strcpy(param->name, name);
    param->perm = perm;
    param->share = share;
    param->state = STATE_CREATE;
    return &sTask;
}

int CNReqtaskCreatedir::update(void* block) {
    Param* param = static_cast<Param*>(block);

    if (sBusy) {
        return RESULT_RUNNING;
    }

    switch (param->state) {
    case STATE_CREATE:
        if (createDir(getPath(param->name, param->share), param->perm, 0) != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_CREATED;
        break;
    case STATE_CREATED:
        if (sResult != 0 && sResult != NAND_RESULT_EXISTS) {
            return RESULT_FAILED;
        }
        param->state = STATE_DONE;
        break;
    case STATE_DONE:
        return RESULT_DONE;
    }
    return RESULT_RUNNING;
}
