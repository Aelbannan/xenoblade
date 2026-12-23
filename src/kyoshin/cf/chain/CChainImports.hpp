#pragma once

// TU-private imports for the kyoshin/cf/chain TUs (moved out of the public
// CChain.hpp, which keeps the chain classes held by value in CBattleManager).

#include "kyoshin/cf/chain/CChain.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/chain/CChainActorListImports.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/chain/CChainCombo.hpp"

// Forward decls for the CChain tail overlays (full defs live in
// CMenuBattleChain.hpp / CUIErrMesWin.hpp; CChain_ResetChainState only passes their
// addresses through to the reset helpers).
struct CBattleChainMenuState;
struct CErrMesEntry;
namespace cf { class CfObjectMove; }

extern u8 visionSharedStateFlags;
// Battle-manager mode-flag word (.sbss) probed by CChain::TickChain's chain-start
// gate (bit 22). Same declaration as CBattleManager.hpp's extern "C" row.

// C-linkage callees (retail symbols are unmangled globals - C linkage keeps
// the call relocs verbatim). Voice-manager helpers are defined in
// kyoshin/cf/voice/CCharVoiceMan.cpp; the chain-actor-list helpers in
// CChainActorList.cpp; the chain-menu / err-mes helpers in
// CMenuBattleChain.cpp / CUIErrMesWin.cpp.

// CfGameManager mode-flag word (.sbss; sda21 access).
#include "kyoshin/cf/CfGameManagerData.hpp"

namespace cf { class CfObjectActor; }
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
extern "C" {

    int CChain_PickVoiceId(int mode, cf::CfObjectActor* p1, cf::CfObjectActor* p2);
    // Voice helper (CChainVoice.cpp); C linkage keeps
    // the call reloc from CChain_UpdatePerFrame verbatim.
    void CChain_RetireVoiceId();
    // Presentation/event flag-bit probe (code_800F42AC.cpp; retail symbol
    // carries the Fi suffix) and battle-manager sub-check (CBattleManager).
    bool func_8006EF04__Fi(int mask);
    // Chain-voice reset (CChainVoice.cpp).
    void CChain_ResetVoiceMgr();

}
void Chain_EmitThresholdEvents(cf::CfObjectActor* actor);
void Chain_EmitCountEvents(cf::CfObjectActor* actor);
void CCharVoiceMan_FlushAll();
void CCharVoiceMan_PlayNodeById(u32 arg);
int CCharVoiceMan_IsNodeActive(u32 arg);
int CCharVoiceMan_AllocChainVoiceId();
void fillChainStock();
void CChain_DiscardVoiceId();
