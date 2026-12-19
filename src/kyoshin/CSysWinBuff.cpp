// kyoshin/CSysWinBuff - system window "buff" process (singleton).

#define IWORK_EVENT_INLINE_DTOR
#define CTTASK_INLINE_DTOR
#define IUIWINDOW_INLINE_DTOR
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CSysWinBuff.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // canonical setPresentationFlag decl
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
// Forward decls for retail data labels (defs at file end). Char blobs carry
// immediates; D28/DB0/E0/E8 are pointer tables anchored by clean refs (see below).
// The RTTI typestr at 0x8050E980 has no live reference in this TU; the symbol
// is named CKizunaTalkList_typestr in the map after the planned rename.
// (decl was via CTaskGame.hpp; kept local after IWorkEvent decouple.)
extern u32 gmPauseFlags;
// Singleton/word single defs (pre-code so no forwards are needed).
CSysWinBuff* spCSysWinBuffInstance = 0;
// name-guess: getFP("MNU_buff") result, used by Move for the two BDAT lookups
u32 sBuffMenuBdat = 0;
// CBdat / CfGameManager callees: mangled names as extern "C" (declared in
// CSysWinBuff.hpp). MWCC-1.1 rejects true member-call spelling (10322).
#include "monolib/scn/CScn.hpp"
class CEventFile;
#include "kyoshin/CTaskGame.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <new>
#include <revolution/gx/GXPixel.h>

// ---------------------------------------------------------------------------
// CSysWinBuff::~CSysWinBuff (us-80276958)
// Complete-object destructor. The embedded CSysWin is destroyed (flags -1),
// then the CProcess base guarded by the nested double null-check (an MWCC
// D2-inlined-into-D1 artifact), then conditional operator delete when the
// deleting flag is set. Same shape as CSysWinSave's dtor.
// ---------------------------------------------------------------------------
CSysWinBuff::~CSysWinBuff() {}

// ---------------------------------------------------------------------------
// CSysWinBuff::Init (us-802769cc)
// Register the IScnRender sub-object with the scene, request the shared BDAT
// archive against the IWorkEvent sub-object, rebuild the embedded CSysWin,
// and kick its layout load. The CSysWin assignment constructs a temporary,
// copies its non-vtable members, and destroys it - exactly retail's shape.
// ---------------------------------------------------------------------------
void CSysWinBuff::Init() {
    IScnRender* render = this;
    mScene->addRenderCB(render, 0xd, 0);

    IWorkEvent* workEvent = this;
    mFileHandle = (CFileHandle*)CDeviceFile::readCommonArchiveFile(
        KyoshinHeap_GetField44(), "/common/jp/bdat_menu_mes.bin", workEvent, 0, 0);

    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_PANE_2C_SINGLE);
    mSysWin.loadSystemArc();
}

// ---------------------------------------------------------------------------
// CSysWinBuff::Term (us-80276b08)
// Wait for the VI, release the arc file handle and tear down the embedded
// CSysWin, release the BDAT archive, clear the two globals, deregister the
// render callback (this-adjusting IScnRender view at +0x70), then re-enable
// the cf load once if the boot-time byte flag is still clear.
// ---------------------------------------------------------------------------
void CSysWinBuff::Term() {
    CDeviceVI::waitForDrawDone();
    closeFileHandle(&mFileHandle);
    mSysWin.termLayout();
    CBdat::getEntry(2);
    sBuffMenuBdat = 0;
    spCSysWinBuffInstance = 0;
    IScnRender* render = this;
    mScene->removeRenderCB(render);
    DecMenuCounter64080();
    if (code80135FDC_getByte_64080() == 0)
        cf::CfGameManager::setPresentationFlag(false);
}

// ---------------------------------------------------------------------------
// CSysWinBuff::Move (us-80276b88)
// Gate prefix (task busy / render pause / menu state / tutorial), then the
// four-state open/advance/close/input machine driving the embedded CSysWin.
// ---------------------------------------------------------------------------
void CSysWinBuff::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (IsMenuState621F0() == 0) return;
    if (MenuTutorialIsCreated() != 0) return;
    if ((gmGameFlags & 0x4000000) != 0) {
        mField64 = 1;
        return;
    }

    switch (mFlagB8) {
    case SYS_WIN_BUFF_STATE_WAIT_READY:
        if (mSysWin.isReady()) {
            if (sBuffMenuBdat == 0) break;
            mFlagB8 = SYS_WIN_BUFF_STATE_WAIT_ACTIVE;
            u16 index = BdatGetU16Direct((void*)::cf::CfBdat::spBtlBuffListFileData, "help", mArgBA);
            char* text = BdatGetPtrDirect((void*)sBuffMenuBdat, "help", index);
            mSysWin.setKindContent(text, 0);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
        }
        break;
    case SYS_WIN_BUFF_STATE_WAIT_ACTIVE:
        if (mSysWin.isActive()) {
            mFlagB8 = SYS_WIN_BUFF_STATE_WAIT_CONFIRM;
        }
        break;
    case SYS_WIN_BUFF_STATE_WAIT_CONFIRM: {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        bool pressed = cf::CfGameManager::isClassicController(-1)
            ? (pad->mPressedButtonFlags & 0x200000) != 0
            : (pad->mPressedButtonFlags & 0x10) != 0;
        if (pressed) {
            mFlagB8 = SYS_WIN_BUFF_STATE_CLOSING;
            mSysWin.advancePhase3();
        }
        break;
    }
    case SYS_WIN_BUFF_STATE_CLOSING:
        if (mSysWin.isActive()) {
            mField67 = 0;
            mField64 = 1;
        }
        break;
    }

    mSysWin.dispatchPhase();
}

// ---------------------------------------------------------------------------
// CSysWinBuff::cbRenderBefore (us-80276d34)
// Gate prefix (task busy / global render flag / scene active / cf busy) then
// draw the embedded CSysWin through a stack DrawInfo.
// ---------------------------------------------------------------------------
void CSysWinBuff::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (!IsMenuState621F0()) return;
    if (MenuTutorialIsCreated() != 0) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mSysWin.drawLayout(reinterpret_cast<nw4r::lyt::DrawInfo*>(&drawInfo));
    // Scope-exit dtor is auto-emitted as the retail direct
    // `bl __dt__Q34nw4r3lyt8DrawInfoFv(drawInfo, -1)`; an explicit
    // `drawInfo.~DrawInfo()` would ALSO emit a virtual-dispatched call.
}

// ---------------------------------------------------------------------------
// CSysWinBuff::create (us-80276dcc)
// Allocate the CSysWinBuff singleton (0xBC bytes) from work memory, run the
// (inlined) constructor and register as a CProcess child of `registerParent`.
// Returns 0 when the singleton already exists; Regist is called even when the
// allocation failed, matching retail.
// ---------------------------------------------------------------------------
CSysWinBuff* CSysWinBuff::create(CProcess* registerParent, CScn* scene, u16 arg) {
    if (spCSysWinBuffInstance != 0)
        return 0;
    CSysWinBuff* obj = new (CWorkThreadSystem::getWorkMem())
        CSysWinBuff(scene, arg);
    spCSysWinBuffInstance = obj;
    ((CProcess*)obj)->Regist(registerParent, false);
    return spCSysWinBuffInstance;
}

CSysWinBuff* CSysWinBuff::getInstance() { return spCSysWinBuffInstance; }

// ---------------------------------------------------------------------------
// CSysWinBuff::OnFileEvent
// When the loaded arc matches mFileHandle: hand its data buffer to CBdat
// (releases the archive), re-store the loaded file-pointer (getFP) in the
// global, clear the handle and return true; otherwise false. Only reachable
// through the IWorkEvent sub-vtable, whose slot holds the compiler-emitted
// +0x6C adjusting thunk that tail-jumps here (retail 0x80276F84).
// ---------------------------------------------------------------------------
bool CSysWinBuff::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        CBdat::setBdatEntry(2, mFileHandle->getData());
        Bdat_GetTable_AA34();
        sBuffMenuBdat = (u32)getFP("MNU_buff");
        mFileHandle = 0;
        return true;
    }
    return false;
}

// Two empty 4-byte text stubs at the tail of the retail .text slice
// (0x80276FA4/0x80276FA8) - not yet identified, kept as the retail symbols.
extern "C" void SysWinBuff_EmptyStubB20(u32* state) {}

extern "C" void SysWinBuff_EmptyStubB24(u32* state, cf::CfObjectActor* actor) {}
