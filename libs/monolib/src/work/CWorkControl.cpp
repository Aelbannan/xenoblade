#include "monolib/work.hpp"
#include "monolib/device/CDevice.hpp"

// Retail CWorkControl defined setFlowTvMode/ShutdownAll/WiiMenu/WiiReset/
// WiiPowerOff alongside setFlowSetup; mwldeppc dead-stripped those five
// methods but kept their string literals in this TU's @stringBase0 pool.
void CWorkControl_flowNames(const char** out) {
    out[0] = "CWorkFlowTvMode";
    out[1] = "CWorkFlowSetup";
    out[2] = "CWorkFlowShutdownAll";
    out[3] = "CWorkFlowWiiMenu";
    out[4] = "CWorkFlowWiiReset";
    out[5] = "CWorkFlowWiiPowerOff";
}

CWorkControl* CWorkControl::spInstance;
CWorkControl::CWorkControl(const char* pName, CWorkThread* pParent) : CWorkThread(pName, pParent, MAX_CHILD){
    spInstance = this;
    mType = THREAD_CWORKCONTROL;
}
CWorkControl::~CWorkControl(){
    spInstance = nullptr;
}

CWorkControl* CWorkControl::getInstance(){
    return spInstance;
}
bool CWorkControl::setFlowSetup(){
    const char* name;
    CWorkThread* pControl;

    if(CWorkFlowSetup::getInstance() != nullptr){
        return true;
    }

    name = "CWorkFlowSetup";
    pControl = CWorkControl::getInstance();
    CWorkFlowSetup::create(name, pControl);
    return true;
}

void CWorkControl::pause(bool paused){
    getInstance()->wkSetEventChild(paused ? EVT_PAUSE : EVT_UNPAUSE);
}
bool CWorkControl::hasFlow(){
    if(CWorkFlowWiiMenu::getInstance() != nullptr){
        return true;
    }

    if(CWorkFlowShutdownAll::getInstance() != nullptr){
        return true;
    }

    if(CWorkFlowWiiReset::getInstance() != nullptr){
        return true;
    }

    if(CWorkFlowWiiPowerOff::getInstance() != nullptr){
        return true;
    }

    // Last flow: single getInstance call whose nonzero result is the return
    // (retail emits the subic/subfe bool-idiom on this one call).
    return CWorkFlowSetup::getInstance() != nullptr;
}

bool CWorkControl::wkStandbyLogin(){
    setFlowSetup();
    return CWorkThread::wkStandbyLogin();
}

bool CWorkControl::wkStandbyLogout(){
    if(mChildren.empty() && CDevice::getInstance() == nullptr){
        return CWorkThread::wkStandbyLogout();
    }

    return false;
}

// Factory: allocate from the work heap, construct in place, register.
// OPEN ITEM: structural 0 / size exact / relocs clean; residual 6 pure
// reg-swaps - retail colors name=r31, result=r30, decomp is reversed.
// Ruled out: decl order (both ways), declare-then-assign, result typed as
// base CWorkThread*, explicit WORK_ID mem local declared first (regresses
// scheduling: name lis/addi sinks past bl allocate), lazy name assign inside
// ctor arg (inlines the ctor, 112B), inline-name arg in new-expression (same
// ctor-inline regression), inline helper returning the name (no change),
// null-init ptr decl (elided), explicit MemManager::allocate + pointer
// placement-new (124B, extra null-path store). KB (btm_inq/ocUnit): MWCC
// colors callee-saved locals by web-creation order, but the constant name web
// is rematerialized so its creation order cannot be forced from source.
// Placement-new result web claims r31 regardless (DECOMP_INLINE helper also
// no-op: it expands to plain inline).
// FLAG PROBES (2026-08-24, both negative, no source change): mw_version=
// GC/3.0a5.2 leaves create unchanged and blows the unit split by 88B;
// -O4,s is now the unit flag (replaces the old per-function size pragmas), create unchanged. Remaining idea:
// register-renaming witness certification (cycle) for EQUIVALENT_MATCH.
// RE-RUN (2026-10-18): mangling verified clean (retail C++-mangled); -ipa off
// probed - create unchanged, setFlowSetup regressed 20-structural + split FAIL,
// reverted; alias-temp (CWorkThread* copy) CSE-merged no-op; void* mem temp +
// standard placement-new regressed (reloc shift), reverted. Color wall stands.
// RE-PROBES (2026-10-18, all negative, reverted to two-local baseline):
// declare-then-assign (result decl first) no-op; &pool[0x6C] array-index form
// no-op; name inlined into ctor arg restructures (16B frame, 2 saved regs,
// name computed post-null-check, 22 structural) - confirms two-local shape;
// the size codegen (now the -O4,s unit flag) is required. cycle witness-gate: abi-boundary (rho r30->r31) -
// witness-CLOSED, only FULL_MATCH can accept.
CWorkControl* CWorkControl::create(CWorkThread* pParent){
    const char* name = "CWorkControl";
    CWorkControl* pWorkControl =
        new (CWorkThreadSystem::getWorkMem()) CWorkControl(name, pParent);
    CWorkUtil::entryWork(pWorkControl, pParent, false);
    return pWorkControl;
}
