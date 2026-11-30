#include "monolib/util/reslist.hpp"
#include "monolib/core/CViewRoot.hpp"
#include "monolib/core/CException.hpp"
#include "monolib/work.hpp"
#include "monolib/math.hpp"
#include "monolib/util.hpp"
#include "monolib/lib.hpp"
#include <revolution/OS.h>
#include <revolution/VI.h>

// Out-of-line CMsgParam<8>::find -- retail keeps a standalone find body that
// callers bl to; the header body would inline it under -ipa.
template <int N>
int CMsgParam<N>::find(u32 msg) const {
    for (int i = 0; i < mRing.mSize; i++) {
        if (mRing.mArrayPtr[(mRing.mFront + i) % mRing.mCapacity].command == msg) {
            return i;
        }
    }
    return -1;
}
template int CMsgParam<8>::find(u32) const;

// Out-of-line isEvent3: retail calls mMsgQueue.find rather than inlining it;
// the header body would fold the find loop into callers.
bool CWorkThread::isEvent3() const {
    if (mFlags & THREAD_FLAG_EVT3)
        return true;
    return mMsgQueue.find(EVT_3) >= 0;
}

#include "monolib/device/CDevice.hpp"
#include "monolib/device/CDeviceClock.hpp"
#include "monolib/device/CDeviceFontLayer.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CDeviceVI.hpp"

// Emit the standalone reslist<CWorkThread*> constructor for the retail symbol
// __ct__23reslist<P11CWorkThread>Fv. MWCC else folds the template default-ctor
// into every call site and never emits a global body; instantiate BEFORE any
// use so the out-of-line copy is authoritative.
template reslist<CWorkThread*>::reslist();
namespace {
    class CWorkRootThread : public CWorkThread {
    public:
        friend class CWorkRoot;

        CWorkRootThread(const char* pName, CWorkThread* pThread)
            : CWorkThread(pName, pThread, 32) {
            mThreadList1.reserve(mAllocHandle, 16);
            mThreadList2.reserve(mAllocHandle, 16);
        }

        static void create(const char* pName, CWorkThread* pThread){
            CWorkRootThread* thread = new (CWorkThreadSystem::getWorkMem()) CWorkRootThread(pName, pThread);
            CWorkUtil::entryWork(thread, nullptr, false);
            spInstance = thread;
        }

        static CWorkRootThread* getInstance(){
            return spInstance;
        }

        ~CWorkRootThread(){}

        virtual bool wkStandbyLogout(){
            if(hasChild(this)) return false;
            return CWorkThread::wkStandbyLogout(); //Call base
        }

        //0x0: vtable
        //0x0-1C4: CWorkThread
        reslist<CWorkThread*> mThreadList1; //0x1C4
        reslist<CWorkThread*> mThreadList2; //0x1E4
        u32 unk204;

    private:
        static CWorkRootThread* spInstance;
    };

    CWorkRootThread* CWorkRootThread::spInstance;
}  // namespace

// CWorkRoot's exception storage; sExitMode below is the real private static
// declared in CWorkRoot.hpp.
CWorkRoot::ExitMode CWorkRoot::sExitMode;
CException* lbl_eu_80665610[2];

//Exit mode value that determines what to do when exit is called
//Unused in release
CErrorWii CWorkRoot::sErrorWii;

// -O4,s: gives initialize the retail stmw/lmw r30 save/restore
// prologue-epilogue style. Calling CWorkRootThread::create with the literal
// (rather than materialising a named pName in initialize) is the retail
// source shape: -ipa folds the name argument through the inline and births
// the string web after the new-expression temporary, which gives r31 to the
// name and r30 to the object. Keeping the open-coded new with a named pName
// reversed those two callee-saved colors (13 pure reg swaps, 98.48%).
// Evidence: docs/evidence/decomp/attempts.jsonl (us-804464a0) records this
// spelling as hexdiff byte/reloc-exact; other shapes tried were declaration
// order, const pointer, inline-literal-without-create, and explicit
// MemManager::allocate plus placement-new.
void CWorkRoot::initialize(){
    sExitMode = EXIT_PROG_END;
    //Initialize the math library
    ml::math::initialize();
    //Initialize VI
    VIInit();

    // Call the static create helper over the literal directly: -ipa folds
    // the name argument through the inline and reproduces retail's
    // scheduling and register colors (a named pName local does not).
    CWorkRootThread::create("CWorkRoot", nullptr);
}

void CWorkRoot::destroy(){
    VISetPreRetraceCallback(nullptr);
    if(CWorkRootThread::spInstance != nullptr){
        delete CWorkRootThread::spInstance;
        CWorkRootThread::spInstance = nullptr;
    }
}

/* Adds a thread as a child to another thread. If the parent thread is null, it is instead added
as a child to the root thread as long as it isn't null. */
void CWorkRoot::entryWork(CWorkThread* pChild, CWorkThread* pParent, bool prepend){
    if(pParent != nullptr){
        pParent->wkEntryChild(pChild, prepend);
    }else if(CWorkRootThread::spInstance != nullptr){
        CWorkRootThread::spInstance->wkEntryChild(pChild, prepend);
    }
}

//Forces isRunning inline to emit here
bool CWorkRoot::dummy1(CWorkThread* pThread){
    return pThread->isRunning();
}

void CWorkRoot::standbyWork(CWorkThread* pThread, bool arg1){
    reslist<CWorkThread*>* children = &pThread->mChildren;
    
    //Something is sus here
    // Empty-then layout: makes MWCC emit "bne past the standby block" like
    // retail instead of beq-into-it.
    if(!(arg1 ^ pThread->isEvent3())){
        pThread->wkStandby();

        //Recursively call standbyWork on this thread's children
        for(reslist<CWorkThread*>::iterator it = children->begin(); it != children->end(); it++){
            CWorkThread* childThread = *it;
            standbyWork(childThread, arg1);
        }
    }

    // Remove all child threads that are in the shutdown state;
    // restart the scan from the beginning after each removal.
    // Declaration order controls register allocation:
    // sentinel(r3), node(r4), foundShutdownThread(r5).
    _reslist_node<CWorkThread*>* sentinel;
    _reslist_node<CWorkThread*>* node;
    bool foundShutdownThread;
    do {
        sentinel = pThread->mChildren.mStartNodePtr;
        node = sentinel->mNext;
        foundShutdownThread = false;
        
        while (node != sentinel) {
            CWorkThread* childThread = node->mItem;
            if (childThread->mState == CWorkThread::THREAD_STATE_SHUTDOWN) {
                pThread->wkRemoveChild(childThread);
                if (childThread != nullptr) {
                    delete childThread;
                }
                foundShutdownThread = true;
                break;
            }
            node = node->mNext;
        }
    } while (foundShutdownThread);
}

// Uses the out-of-line extern forms of isEvent3/isRunning (like standbyWork):
// the header/TU bodies would fold under -ipa instead of emitting retail's bl.
// -O4,s: reproduces the retail stmw/lmw r29 save/restore style.
void CWorkRoot::updateWork(CWorkThread* pThread, bool arg1){
    // Early-return form: makes MWCC emit retail's xor./bne exit test.
    if(arg1 ^ pThread->isEvent3()){
        return;
    }
    if(pThread->isRunning()){
            // Idle threads and no-event-flagged threads tick themselves.
            bool busy = pThread->isPaused() || pThread->isEvent7() || pThread->isAppException();

            if(!busy || pThread->checkFlag(CWorkThread::THREAD_FLAG_NO_EVENT)){
                pThread->wkUpdate();
            }
    }

    //Recursively call updateWork on this thread's children
    for(reslist<CWorkThread*>::iterator it = pThread->mChildren.begin(); it != pThread->mChildren.end(); it++){
        CWorkThread* childThread = *it;
        updateWork(childThread, arg1);
    }
}

void CWorkRoot::standbyWork(){
    CWorkRootThread* thread = CWorkRootThread::getInstance();
    _reslist_node<CWorkThread*>* iter;
    int count;
    _reslist_node<CWorkThread*>* sentinel;
    _reslist_node<CWorkThread*>* firstNode;

    // Multi-exit loop laid out like retail: entry jumps to the emptiness
    // probe below the handoff body; the probe counts list1's nodes by
    // walking a copy of the first-node pointer to the sentinel.
    goto check;

body:
    {
        CWorkThread* list2Front = thread->mThreadList2.mStartNodePtr->mNext->mItem;
        CWorkThread* list1Front = firstNode->mItem;

        thread->mThreadList1.pop_front();
        thread->mThreadList2.pop_front();

        if (list1Front->isRunning()) {
            if (list2Front->isRunning()) {
                list1Front->mParent->wkRemoveChild(list1Front);
                list2Front->mParent = list1Front;
            }
        }
    }

check:
    sentinel = thread->mThreadList1.mStartNodePtr;
    count = 0;
    firstNode = sentinel->mNext;
    iter = firstNode;
    while (iter != sentinel) {
        iter = iter->mNext;
        count++;
    }
    if (count != 0) goto body;

    thread->mThreadList1.clearList();
    thread->mThreadList2.clearList();
    standbyWork(CWorkRootThread::getInstance(), false);
}

void CWorkRoot::renderWork(){
    if(CDeviceGX::getInstance() != nullptr){
        CDeviceGX::onRenderWork();
    }

    if(!CWorkSystem::isOff()){
        if(CViewRoot::getInstance() != nullptr){
            CViewRoot::renderView();
        }

        if(lbl_eu_80665610[0] != nullptr){
            lbl_eu_80665610[0]->wkRender();
        }
    }

    CDeviceFontLayer::resetFontCursor();
}

bool CWorkRoot::isShutdownAll(){
    return hasChild(CWorkRootThread::spInstance) ? false : true;
}

bool CWorkRoot::runSingle(){
    //Trigger the start frame event in CDeviceClock
    if(CDeviceClock::getInstance() != nullptr){
        CDeviceClock::onStartFrame();
    }

    if(CDeviceVI::getInstance() != nullptr){
        CDeviceVI::beginFrame();
    }

    standbyWork();
    //Update all threads, starting from the root thread
    updateWork(CWorkRootThread::spInstance, false);
    renderWork();

    if(CDeviceVI::getInstance() != nullptr){
        CDeviceVI::endFrame();
    }

    return isShutdownAll() ? false : true;
}

void CWorkRoot::exit(){
    //Check the current exit mode to determine how to handle the program stopping
    if(sExitMode == EXIT_WII_MENU){
        //Exit to Wii menu
        OSReport("exit wii menu\n");
        OSReturnToMenu();
    }else if(sExitMode == EXIT_RESTART){
        //Restart the game
        OSReport("exit wii reset\n");
        OSRestart(0);
    }else if(sExitMode == EXIT_SHUTDOWN){
        //Shutdown the console
        OSReport("exit wii power off\n");
        OSShutdownSystem();
    }else{
        /* If still set to the default mode, just exit without doing anything.
        This probably was what was used during debugging. */
        OSReport("exit prog end\n");
    }
}

inline void CWorkRoot::initializeComponents(){
    mtl::MemManager::initialize();
    CErrorWii::initialize();
    CDevice::createRegions();
    CWorkThreadSystem::initialize();
    CWorkRoot::initialize();
    CWorkControl::create(CWorkRootThread::spInstance);
    CDevice::create();
    CLib::create();
    CWorkSystem::create();
}

inline void CWorkRoot::destroyComponents(){
    CWorkRoot::destroy();
    CWorkThreadSystem::destroy();
    CDevice::deleteRegions();
    CErrorWii::destroy();
    mtl::MemManager::finalize();
}

//Main function
void CWorkRoot::run(){
    //Initialize components
    initializeComponents();
    
    //Wait for all devices to be initialized?
    do {
        standbyWork();
    } while(CDevice::getInstance() == nullptr || CDevice::isColdStartReady());

    //Set pre retrace callback
    VISetPreRetraceCallback(preRetraceCallback);

    //Run the main update function
    while(runSingle() != false){
    }

    //Cleanup components
    destroyComponents();

    //Stop the program
    exit();
}

void CWorkRoot::preRetraceCallback(u32 retraceCount){
    /* This function is stubbed, so there's no way of knowing if the parameter got passed in
    or not */
    CDeviceVI::onPreRetrace();
}

void CWorkRoot::setException(CException* pException){
    //Why not just = pException??
    lbl_eu_80665610[0] = pException != nullptr ? pException : nullptr;
}

CException* CWorkRoot::getException(){
    return lbl_eu_80665610[0];
}

// Out-of-line definition to match retail bytecode.
// Calls the standalone CMsgParam<8>::find symbol (like isEvent3) instead of
// letting -ipa fold the find loop into this body.
bool CWorkThread::isRunning() const {
    bool exception;
    if (mFlags & THREAD_FLAG_EXCEPTION) {
        exception = true;
    } else {
        exception = (mMsgQueue.find(EVT_EXCEPTION) >= 0);
    }

    bool result = false;
    if (!exception) {
        bool stateOK = (mState == THREAD_STATE_LOGIN || mState == THREAD_STATE_RUN);
        if (stateOK) {
            result = true;
        }
    }
    return result;
}
