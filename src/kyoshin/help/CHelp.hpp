#pragma once

#include <types.h>

namespace cf {

// Base of every tutorial-help trigger (size 0xC, vptr at +0x8).
// CHelpManager polls isTriggered() on each registered help and, when it
// fires, calls dispatchHelp() to queue the tutorial popup.
// dispatchHelp is the key function: CHelp.o emits __vt__Q22cf5CHelp. The
// small inline virtuals are emitted (weak) by CHelpManager.o, the first TU
// whose vtables need them.
class CHelp {
public:
    CHelp(u32 owner, u32 param);

    u32 mOwner; // 0x0 opaque owner handle (passed as u32)
    u32 mParam; // 0x4 tutorial menu id
    // 0x8: vtable

    virtual void reset() {}                          // +0x08
    virtual void dispatchHelp();                     // +0x0C
    virtual UNKWORD isTriggered() = 0;               // +0x10
    virtual UNKWORD getMenuArg() { return 0; }       // +0x14 tutorial menu argument
    virtual UNKWORD getMenuFlag() { return 0; }      // +0x18 tutorial menu flag

    void refreshPartyMenu();
};

// A help with an on/off switch byte; setSwitch / changeSwitch report the
// switch's edges to the leaf triggers.
class CHelpSwitch : public CHelp {
public:
    CHelpSwitch(u32 owner, u32 param) : CHelp(owner, param) {}

    virtual void reset();                            // +0x08
    virtual u32 setSwitch(u32 flag);                 // +0x1C 1 on an off->on edge
    virtual u32 changeSwitch(u8 flag);               // +0x20 1 when the switch changed

    u8 mFlag; // 0xC
};

} // namespace cf

// C-linkage imports - retail symbols are unmangled (free functions), so no
// C++ mangled declaration exists; C linkage is the repo-wide pattern for
// these (see include/functions.hpp, CHelp_ArtsSet.hpp). Signatures match
// the retail call sites verbatim.
extern "C" void CUICfManager_queueTutorialMenu(u32 param0, UNKWORD param1, UNKWORD param2);
extern "C" void CtrlRemote_SetSharedBit(u32, u32);
u32 MenuTutorialIsCreated();
u32 CHelp_ForwardPartyNotice(); // CHelp.cpp: forwards to MenuTutorialIsCreated
