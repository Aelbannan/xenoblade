#include "monolib/nand/CNReqtaskCheck.hpp"

static CNReqtaskCheck sTask;

CNReqtask* CNReqtaskCheck::setup(void* block, u32 neededBlocks, u32 neededFiles, u32* answer) {
    Param* param = static_cast<Param*>(block);

    param->neededBlocks = neededBlocks;
    param->neededFiles = neededFiles;
    param->answer = answer;
    param->state = STATE_CHECK;
    return &sTask;
}

int CNReqtaskCheck::update(void* block) {
    Param* param = static_cast<Param*>(block);

    if (sBusy) {
        return RESULT_RUNNING;
    }
    if (param->state > STATE_CHECK && sResult < 0) {
        return RESULT_FAILED;
    }

    switch (param->state) {
    case STATE_CHECK:
        if (check(param->neededBlocks, param->neededFiles, param->answer) != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_CHECKED;
        break;
    case STATE_CHECKED:
        param->state = STATE_DONE;
        break;
    case STATE_DONE:
        return RESULT_DONE;
    }
    return RESULT_RUNNING;
}
