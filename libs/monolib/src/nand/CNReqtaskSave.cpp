#include "monolib/nand/CNReqtaskSave.hpp"

#include <string.h>

#include "monolib/util/FixStr.hpp"

static CNReqtaskSave sTask;
static const char* sTempDir = "/tmp/";

CNReqtask* CNReqtaskSave::setup(void* block, const char* name, const void* buf, u32 size, u8 perm,
                                bool share) {
    Param* param = static_cast<Param*>(block);

    strcpy(param->name, name);
    param->buf = buf;
    param->size = size;
    param->perm = perm;
    param->share = share;
    param->state = STATE_OPEN;
    return &sTask;
}

int CNReqtaskSave::update(void* block) {
    Param* param = static_cast<Param*>(block);

    if (sBusy) {
        return RESULT_RUNNING;
    }
    if (param->state >= STATE_CLOSE && sResult < 0) {
        return RESULT_FAILED;
    }

    switch (param->state) {
    case STATE_OPEN:
        if (open(getTempPath(param), NAND_ACCESS_WRITE) != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_WRITE;
        break;
    case STATE_WRITE:
        if (sResult != 0) {
            if (sResult == NAND_RESULT_NOEXISTS) {
                if (create(getTempPath(param), param->perm, 0) != 0) {
                    return RESULT_FAILED;
                }
                param->state = STATE_CREATED;
            } else {
                return RESULT_FAILED;
            }
        } else {
            if (write(param->buf, param->size) != 0) {
                return RESULT_FAILED;
            }
            param->state = STATE_CLOSE;
        }
        break;
    case STATE_CLOSE:
        if (closeFile() != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_MOVE;
        break;
    case STATE_MOVE:
        if (move(getTempPath(param), getHomeDir(param->share)) != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_MOVED;
        break;
    case STATE_MOVED:
        param->state = STATE_DONE;
        break;
    case STATE_DONE:
        return RESULT_DONE;
    case STATE_CREATED:
        param->state = STATE_OPEN;
        break;
    }
    return RESULT_RUNNING;
}

const char* CNReqtaskSave::getTempPath(Param* param) {
    static ml::FixStr<32> sPath;

    sPath.format("%s%s", sTempDir, param->name);
    return sPath.c_str();
}
