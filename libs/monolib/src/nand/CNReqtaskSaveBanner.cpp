#include "monolib/nand/CNReqtaskSaveBanner.hpp"

#include "monolib/nand/CNBanner.hpp"
#include "monolib/util/FixStr.hpp"

static CNReqtaskSaveBanner sTask;
static const char* sTempDir = "/tmp/";
static const char* sBannerName = "banner.bin";

CNReqtask* CNReqtaskSaveBanner::setup(void* block, CNBanner* banner, bool share) {
    Param* param = static_cast<Param*>(block);

    param->banner = banner;
    param->share = share;
    param->state = STATE_CHANGE_DIR;
    return &sTask;
}

int CNReqtaskSaveBanner::update(void* block) {
    Param* param = static_cast<Param*>(block);
    CNBanner* banner = param->banner;

    if (banner->mBusy) {
        return RESULT_RUNNING;
    }
    if (sBusy) {
        return RESULT_RUNNING;
    }

    if (param->state > STATE_CHANGE_DIR) {
        if (param->state == STATE_READ_LENGTH) {
            if (sResult == NAND_RESULT_NOEXISTS) {
                param->state = STATE_CREATE;
            } else if (sResult == NAND_RESULT_AUTHENTICATION || sResult == NAND_RESULT_ECC_CRIT) {
                param->state = STATE_CREATE;
            } else if (sResult < 0) {
                return RESULT_FAILED;
            }
        } else if (param->state == STATE_OPEN_TEMP) {
            if (banner->mReadFailed) {
                return RESULT_FAILED;
            }
        } else if (sResult < 0) {
            return RESULT_FAILED;
        }
    }

    switch (param->state) {
    case STATE_CHANGE_DIR: {
        const char* dir = getHomeDir(param->share);
        if (dir == nullptr) {
            return RESULT_FAILED;
        }
        if (changeDir(dir) != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_OPEN;
        break;
    }
    case STATE_OPEN:
        if (open(sBannerName, NAND_ACCESS_READ) != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_READ_LENGTH;
        break;
    case STATE_READ_LENGTH:
        if (tell(&param->length) != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_CLOSE;
        break;
    case STATE_CLOSE:
        if (closeFile() != 0) {
            return RESULT_FAILED;
        }
        if (param->length == 0) {
            param->state = STATE_CREATE;
        } else {
            param->state = STATE_DONE;
        }
        break;
    case STATE_DONE:
        return RESULT_DONE;
    case STATE_CREATE: {
        s32 result = create(getTempPath(param), NAND_PERM_RUSR | NAND_PERM_WUSR | NAND_PERM_RGRP, 0);
        if (result != NAND_RESULT_OK && result != NAND_RESULT_EXISTS) {
            return RESULT_FAILED;
        }
        param->state = STATE_LOAD_BANNER;
        break;
    }
    case STATE_LOAD_BANNER:
        if (!param->banner->load()) {
            return RESULT_FAILED;
        }
        param->state = STATE_OPEN_TEMP;
        break;
    case STATE_OPEN_TEMP:
        if (open(getTempPath(param), NAND_ACCESS_WRITE) != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_WRITE;
        break;
    case STATE_WRITE:
        if (write(param->banner->mBanner, param->banner->mSize) != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_CLOSE_TEMP;
        break;
    case STATE_CLOSE_TEMP:
        if (closeFile() != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_MOVE;
        break;
    case STATE_MOVE:
        param->banner->unload();
        if (move(getTempPath(param), getHomeDir(param->share)) != 0) {
            return RESULT_FAILED;
        }
        param->state = STATE_MOVED;
        break;
    case STATE_MOVED:
        param->state = STATE_DONE;
        break;
    }
    return RESULT_RUNNING;
}

void CNReqtaskSaveBanner::close(void* block) {
    Param* param = static_cast<Param*>(block);

    if (param != nullptr && param->banner != nullptr) {
        param->banner->unload();
    }
    CNReqtask::close(block);
}

const char* CNReqtaskSaveBanner::getTempPath(Param* param) {
    static ml::FixStr<32> sPath;

    sPath.format("%s%s", sTempDir, sBannerName);
    return sPath.c_str();
}
