#include "monolib/nand/CNRequest.hpp"

#include <string.h>

#include "monolib/nand/CNReqtaskCheck.hpp"
#include "monolib/nand/CNReqtaskCreatedir.hpp"
#include "monolib/nand/CNReqtaskLoad.hpp"
#include "monolib/nand/CNReqtaskReaddir.hpp"
#include "monolib/nand/CNReqtaskRemove.hpp"
#include "monolib/nand/CNReqtaskSave.hpp"
#include "monolib/nand/CNReqtaskSaveBanner.hpp"

CNRequest::CNRequest() {
    mTask = nullptr;
    memset(mParam, 0, sizeof(mParam));
}

bool CNRequest::update(bool* success) {
    int result = mTask->update(mParam);
    if (result != CNReqtask::RESULT_RUNNING) {
        *success = result == CNReqtask::RESULT_DONE;
        mTask->close(mParam);
        mTask = nullptr;
        return true;
    }
    return false;
}

bool CNRequest::check(u32 neededBlocks, u32 neededFiles, u32* answer) {
    mTask = CNReqtaskCheck::setup(mParam, neededBlocks, neededFiles, answer);
    return mTask != nullptr;
}

bool CNRequest::save(const char* name, const void* buf, u32 size, u8 perm, bool share) {
    mTask = CNReqtaskSave::setup(mParam, name, buf, size, perm, share);
    return mTask != nullptr;
}

bool CNRequest::load(const char* name, void* buf, u32 size, bool share) {
    mTask = CNReqtaskLoad::setup(mParam, name, buf, size, share);
    return mTask != nullptr;
}

bool CNRequest::remove(const char* name, bool share) {
    mTask = CNReqtaskRemove::setup(mParam, name, share);
    return mTask != nullptr;
}

bool CNRequest::readdir(char* nameList, u32 size, u32* num, bool share) {
    mTask = CNReqtaskReaddir::setup(mParam, nameList, size, num, share);
    return mTask != nullptr;
}

bool CNRequest::mkdir(const char* name, u8 perm, bool share) {
    mTask = CNReqtaskCreatedir::setup(mParam, name, perm, share);
    return mTask != nullptr;
}

bool CNRequest::saveBanner(CNBanner* banner, bool share) {
    mTask = CNReqtaskSaveBanner::setup(mParam, banner, share);
    return mTask != nullptr;
}
