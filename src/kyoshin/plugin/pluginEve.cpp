#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/math/CCol4.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"

#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/cf/CfAward.hpp"
#include "kyoshin/cf/CfResBuffer.hpp"
#include "kyoshin/CFlagBuffer.hpp"




int getFlag(VMThread* pThread) {
    // flags packs a base offset (high 16 bits) and a length (low 16 bits).
    // Push the flag value at base+idx, or throw a plugin exception if idx is
    // outside the packed range.
    u32 flags = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int idx = vmArgIntGet(3, vmArgPtrGet(pThread, 2));

    u32 low = flags & 0xffff;
    u32 high = flags >> 16;

    VMArg ret;
    if (idx < (int)low) {
        ret.type = VM_TYPE_INT;
        ret.value.uintVal = getGameFlag(high + (u32)idx);
    } else {
        ret.type = VM_TYPE_INT;
        ret.value.uintVal = 0;
        vmPluginExceptionThrow(pThread);
        return 0;
    }
    vmRetValSet(pThread, &ret);
    return 1;
}

int setFlag(VMThread* pThread) {
    // flags packs a base address (high 16 bits) and a valid range (low 16
    // bits). If idx is in range and the value fits the size of the
    // flags at that address, the flag gets the value.
    u32 flags = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int idx = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int value = vmArgIntGet(4, vmArgPtrGet(pThread, 3));

    u32 low = flags & 0xffff;
    int addr;
    int valid = 1;
    u32 high = flags >> 16;
    if (idx < (int)low) {
        // Larger flag-bank addresses only permit a limited value magnitude.
        addr = high + idx;
        if (addr >= 0x20) {
            if (addr < 0x220) {
                if (value > 0xffff) valid = 0;
            } else if (addr < 0xa20) {
                if (value > 0xff) valid = 0;
            } else if (addr < 0x36d0) {
                if (value > 0x1) valid = 0;
            }
        }
        if (valid != 0) {
            setGameFlag(addr, value);
            // A quest reports its own change, and a person met counts for the awards.
            if (flags == FLAG_RANGE_QUEST) {
                if ((u32)(value - 0xfe) <= 1) {
                    CQuestData::reportToQuests(QUEST_GOAL_QUEST, idx, 0);
                }
            }
            if (flags == FLAG_RANGE_NPC_MEET) {
                awardNpcsMet();
            }
        } else {
            vmPluginExceptionThrow(pThread);
            return 0;
        }
    } else {
        vmPluginExceptionThrow(pThread);
        return 0;
    }
    return 0;
}

// The number an award has counted up to, see setAwardCount.
int getAwardFlagF16(VMThread* pThread) {
    VMArg arg;
    arg.value.uintVal =
        cf::CfGameManager::getAwardCount(vmArgIntGet(2, vmArgPtrGet(pThread, 1)));
    arg.type = VM_TYPE_INT;
    vmRetValSet(pThread, &arg);
    return 1;
}

int addAwardFlagF16(VMThread* pThread) {
    // Adds argument 2 (1 when it is omitted) to the number that the award of argument 1 counts, up to 0xFFFF.
    u32 id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    u32 add;
    if (vmArgOmitChk(pThread, 2) != 0) {
        add = 1;
    } else {
        add = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    }
    u32 sum = add + cf::CfGameManager::getAwardCount(id);
    if (sum > 0xffff)
        sum = 0xffff;
    cf::CfGameManager::setAwardCount(id, sum);
    return 0;
}


int setAwardFlagF1(VMThread* pThread) {
    // Gives the player the award of argument 1.
    cf::CfGameManager::queueAward(vmArgIntGet(2, vmArgPtrGet(pThread, 1)));
    return 0;
}

// Begins a realtime event and removes the enemies from the battle. The optional argument, yes by default, says whether
// the script waits as long as the game is busy (GAME_MASK_BUSY).
int realtimeEventStart(VMThread* pThread) {
    int waitIfBusy;
    if (vmArgOmitChk(pThread, 1) != 0) {
        waitIfBusy = 1;
    } else {
        waitIfBusy = vmArgBoolGet(2, vmArgPtrGet(pThread, 1));
    }
    int proceeding = 1;
    if (waitIfBusy != 0 && (gmGameFlags & GAME_MASK_BUSY) != 0) {
        vmWaitModeSet(pThread);
        proceeding = 0;
    }
    if (proceeding != 0) {
        cf::CfGameManager::startRealtimeEvent();
        cf::CBattleManager::getInstance()->removeEnemies();
    }
    return 0;
}

// Plays the realtime event named in argument 1. The script waits while another one is starting.
int realtimeEventPlay(VMThread* pThread) {
    const char* name = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    if (gmPauseFlags & PAUSE_FLAG_EVENT_STARTING) {
        vmWaitModeSet(pThread);
    } else {
        cf::CfGameManager::playRealtimeEvent(name);
    }
    return 0;
}

int realtimeEventEnd(VMThread* pThread) {
    cf::CfGameManager::endRealtimeEvent();
    return 0;
}

int waitRealtimeEvent(VMThread* pThread) {
    // Suspend the script while realtime event playback is active.
    if (cf::CfGameManager::isRealtimeEventActive()) {
        vmWaitModeSet(pThread);
    }
    return 0;
}

int onTalk(VMThread* pThread) {
    // Whether the leader has begun to talk in this frame.
    cf::CfObjectActor* actor = dynamic_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    VMArg ret;
    if (actor->isObjStateChanged(cf::ACTOR_STATE_TALK, 1) ||
        actor->isObjStateChanged(2, 1)) {
        ret.type = VM_TYPE_TRUE;
    } else {
        ret.type = VM_TYPE_FALSE;
    }
    vmRetValSet(pThread, &ret);
    return 1;
}

int onTalkEnd(VMThread* pThread) {
    // Whether the leader has stopped talking in this frame.
    cf::CfObjectActor* actor = dynamic_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    VMArg ret;
    if (actor->isObjStateChanged(cf::ACTOR_STATE_TALK, 0) ||
        actor->isObjStateChanged(2, 0)) {
        ret.type = VM_TYPE_TRUE;
    } else {
        ret.type = VM_TYPE_FALSE;
    }
    vmRetValSet(pThread, &ret);
    return 1;
}

int fadeIn(VMThread* pThread) {
    // Argument 1 is the length in frames, 2 the colour: 0 (the default) black, otherwise white. Covers the screen at
    // once and lets it appear. While the field is not ready, PAUSE_FLAG_KEEP_FADE keeps others from touching the fade.
    u32 frames = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    u32 c;
    if (vmArgOmitChk(pThread, 2)) {
        c = 0;
    } else {
        c = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    }
    cf::CfGameManager::cancelSceneCommand(SCENE_CMD_FADE);
    ml::CCol4 color;
    if (c == 0) {
        color.r = 0.0f;
        color.g = 0.0f;
        color.b = 0.0f;
        color.a = 1.0f;
    } else {
        color.r = 1.0f;
        color.g = 1.0f;
        color.b = 1.0f;
        color.a = 1.0f;
    }
    cf::CfGameManager::startFade(0, color, 1);
    color.a = 0.0f;
    cf::CfGameManager::startFade(frames & 0xffff, color, 1);
    if ((gmGameFlags & GAME_FLAG_FIELD_READY) == 0) {
        gmPauseFlags |= PAUSE_FLAG_KEEP_FADE;
    }
    return 0;
}

int fadeOut(VMThread* pThread) {
    // The arguments of fadeIn. PAUSE_FLAG_KEEP_FADE is also set when the map was about to fade in.
    u32 frames = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    u32 c;
    if (vmArgOmitChk(pThread, 2)) {
        c = 0;
    } else {
        c = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    }
    cf::CfGameManager::cancelSceneCommand(SCENE_CMD_FADE);
    bool mapFadesIn = cf::CfGameManager::hasSceneCommand(SCENE_CMD_FADE_IN_MAP);
    ml::CCol4 color;
    if (c == 0) {
        color.r = 0.0f;
        color.g = 0.0f;
        color.b = 0.0f;
        color.a = 1.0f;
    } else {
        color.r = 1.0f;
        color.g = 1.0f;
        color.b = 1.0f;
        color.a = 1.0f;
    }
    cf::CfGameManager::startFade(frames & 0xffff, color, 1);
    if ((gmGameFlags & GAME_FLAG_FIELD_READY) == 0 || mapFadesIn) {
        gmPauseFlags |= PAUSE_FLAG_KEEP_FADE;
    }
    return 0;
}

// The script waits until the fade is over.
int fadeWait(VMThread* pThread) {
    if (!cf::CfGameManager::isFadeIdle()) {
        vmWaitModeSet(pThread);
    }
    return 0;
}

// Despite its name it checks nothing: it says that an event begins (true) or is over.
int checkEvent(VMThread* pThread) {
    cf::CfGameManager::setEventRunning(
        vmArgBoolGet(2, vmArgPtrGet(pThread, 1)) != 0);
    return 0;
}

int clearEventSkip() {
    gmPauseFlags &= ~PAUSE_FLAG_EVENT_SKIP;
    return 0;
}

// Returns whether this bit of gmGameFlags is set.
static int eventFlagBool(VMThread* pThread, int shift) {
    VMArg ret;
    ret.type = (((gmGameFlags >> shift) & 1) ^ 1) + VM_TYPE_TRUE;
    vmRetValSet(pThread, &ret);
    return 1;
}

int isEvent(VMThread* pThread) {
    return eventFlagBool(pThread, 22); // GAME_FLAG_EVENT
}

int isTalkEvent(VMThread* pThread) {
    return eventFlagBool(pThread, 24); // GAME_FLAG_TALK_EVENT
}

int isVisionEvent(VMThread* pThread) {
    return eventFlagBool(pThread, 26); // GAME_FLAG_VISION_EVENT
}

// Command table for the "eve" plugin.
extern PluginFuncData sEveCommands[];

void pluginEveRegist() {
    vmPluginRegist("eve", sEveCommands);
}

// name-guess: the functions of the plugin. clearEventSkip takes no arguments, hence the cast.
PluginFuncData sEveCommands[20] = {
    { "getFlag", getFlag },
    { "setFlag", setFlag },
    { "getAwardFlagF16", getAwardFlagF16 },
    { "addAwardFlagF16", addAwardFlagF16 },
    { "setAwardFlagF1", setAwardFlagF1 },
    { "realtimeEventStart", realtimeEventStart },
    { "realtimeEventPlay", realtimeEventPlay },
    { "realtimeEventEnd", realtimeEventEnd },
    { "waitRealtimeEvent", waitRealtimeEvent },
    { "checkEvent", checkEvent },
    { "clearEventSkip", (PluginFunc)clearEventSkip },
    { "isEvent", isEvent },
    { "isTalkEvent", isTalkEvent },
    { "isVisionEvent", isVisionEvent },
    { "onTalk", onTalk },
    { "onTalkEnd", onTalkEnd },
    { "fadeIn", fadeIn },
    { "fadeOut", fadeOut },
    { "fadeWait", fadeWait },
    { nullptr, nullptr },
};
