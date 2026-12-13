// (CfObjectMove_setAnimModeArgs / testActorStatus now have single unified owner-header
// decls; no pre-include renames needed here.)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#undef testActorStatus
#include "kyoshin/plugin/pluginVoice.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "monolib/util.hpp"

int voice_play(VMThread* pThread) {
    int voiceId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int vol = vmArgIntGet(3, vmArgPtrGet(pThread, 2));

    reslist<cf::CfObject*>* list = getListB28();

    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectPc* pc = static_cast<cf::CfObjectPc*>(*it);
        if (pc->CActorParam_isBattleLocked() == 0) {
            if (voiceId == pc->unk8C_3) {
                pc->requestVoice(vol, 0x14, 1.0f, 30.0f);
                break;
            }
        }
    }

    return 0;
}

// name-guess: method/function pairs passed to vmPluginRegist (retail .data
// object at 0x8053B880).
static PluginFuncData sVoiceFuncData[2] = {
    { "play", voice_play },
    { 0, 0 },
};

/// Registers the "voice" plugin with the YGG VM, linking script function names
/// ("play") to C handler implementations.
void pluginVoiceRegist(){
    vmPluginRegist("voice", sVoiceFuncData);
}
