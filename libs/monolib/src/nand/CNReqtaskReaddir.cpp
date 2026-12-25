#include "monolib/nand/CNReqtaskReaddir.hpp"

static CNReqtaskReaddir sTask;

CNReqtask* CNReqtaskReaddir::setup(void* block, char* nameList, u32 size, u32* num, bool share) {
    Param* param = static_cast<Param*>(block);

    param->nameList = nameList;
    param->size = size;
    param->num = num;
    param->share = share;
    param->state = STATE_READ_NUM;
    *nameList = '\0';
    *num = 0;
    return &sTask;
}

int CNReqtaskReaddir::update(void* block) {
    Param* param = static_cast<Param*>(block);

    if (sBusy) {
        return RESULT_RUNNING;
    }

    int state = param->state;
    if (state > STATE_READ_NUM) {
        if (state != STATE_READ) {
            if (sResult < 0) {
                return RESULT_FAILED;
            }
        } else {
            s32 result = sResult;
            if (result == NAND_RESULT_NOEXISTS) {
                param->state = STATE_DONE;
            } else if (result < 0) {
                return RESULT_FAILED;
            } else if (param->size < *param->num * 13) {
                return RESULT_FAILED;
            }
        }
    }

    switch (param->state) {
    case STATE_READ_NUM:
        if (readDir(nullptr, param->num, getHomeDir(param->share)) != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_READ;
        break;
    case STATE_READ:
        if (readDir(param->nameList, param->num, getHomeDir(param->share)) != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_READ_END;
        break;
    case STATE_READ_END:
        param->state = STATE_DONE;
        break;
    case STATE_DONE:
        return RESULT_DONE;
    }
    return RESULT_RUNNING;
}
