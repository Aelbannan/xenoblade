#include "monolib/device/CGXCache.hpp"

// Passes a queued command and its payload to the owner.
void CStateCacheMsg::dispatchCmdGX(u32 cmd) {
    mOwner->execGXCmd(cmd, mMsg.mRing[findCmd(cmd)].data.bytes);
}

u32* CStateCacheMsg::getCmdPayload(u32 cmd) {
    return &mMsg.mRing[findCmd(cmd)].get<u32>();
}

u32* CStateCacheMsg::findRingEntry(u32 cmd) {
    return &mMsg.mRing[findCmd(cmd)].get<u32>();
}
