#include "kyoshin/cf/CInfoCf.hpp"

#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include <types.h>
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/cf/CfRes.hpp"

namespace cf {

CInfoCf* CInfoCf::sInstance;

CInfoCf::CInfoCf() : mFlags(0), mGameFlags(0) {
    sInstance = this;
}

CInfoCf::~CInfoCf() {
    sInstance = nullptr;
}

void* CInfoCf::getPreloadBuffer() { return sInstance->mPreloadBuffer; }

u32 CInfoCf::getPreloadSize() { return sInstance->mPreloadSize; }

void CInfoCf::InfoCfNoopVirt() {}

void CInfoCf::setStarted() {
    sInstance->mFlags |= FLAG_STARTED;
    sInstance->mFlags &= ~FLAG_CAN_START;
}

void CInfoCf::refreshSettings() {
    CfGameManager::getInstance();
    mGameFlags = getGameFlags();
    CfRes::tryGetPreloadMapEntry();
    mPreloadBuffer = KyoshinHeap::getPreloadBuffer();
    u32 size = KyoshinHeap::getPreloadSharedSize();
    u32 flags = mFlags & ~FLAG_CAN_START;
    u32 gameFlags = mGameFlags;
    mPreloadSize = size;
    mFlags = flags;
    if ((gameFlags & (GAME_FLAG_MAP_SET_UP | GAME_FLAG_INITIALIZED | GAME_FLAG_MAP_ENTERED)) ==
            (GAME_FLAG_MAP_SET_UP | GAME_FLAG_INITIALIZED | GAME_FLAG_MAP_ENTERED) &&
        (gameFlags & (GAME_FLAG_MAP_JUMP | GAME_FLAG_TALK_EVENT | GAME_FLAG_VISION_EVENT | GAME_FLAG_BIT_29 |
                      GAME_FLAG_TIME_STOP)) == 0) {
        mFlags = flags | FLAG_CAN_START;
    }
}

// Called, not inlined, by refreshSettings.
u32 CInfoCf::getGameFlags() { return gmGameFlags; }

} // namespace cf
