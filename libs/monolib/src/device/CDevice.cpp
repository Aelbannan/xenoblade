#include "monolib/device.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/util.hpp"

bool func_eu_8044A600();  // SCGetLanguage() == 0 (JP console); declared in the src-side CDeviceFont.hpp which conflicts with the include-dir headers here
#include "monolib/lib.hpp"
#include "monolib/work.hpp"

using namespace ml;


// The name buffers are retail-owned globals (JP symbols.txt names them
// spNotRunningDeviceName / spColdStartNotRunningDeviceName); everything else
// in this TU (vtables, RTTI records, base lists and type-name strings) is
// emitted by MWCC from the real CDevice / CDeviceException hierarchy.

// Retail inlines CMsgParam<8>::find (and through it CWorkThread::isException /
// isRunning) into this TU, while CWorkRoot.cpp keeps the strong out-of-line
// find (same TU-local inline specialization as CLibHbm.cpp).
template <>
inline int CMsgParam<8>::find(u32 msg) const {
    for (int i = 0; i < mRing.mSize; i++) {
        if (mRing.mArrayPtr[(mRing.mFront + i) % mRing.mCapacity].command == msg) {
            return i;
        }
    }
    return -1;
}

inline bool CWorkThread::isRunning() const {
    return !isException() && (mState == THREAD_STATE_LOGIN || mState == THREAD_STATE_RUN);
}


// Retail keeps this class TU-local (anonymous namespace).
namespace {
    class CDeviceException;
}
// File-scope C-linkage declaration: an anon-namespace declaration of this name
// makes MWCC emit/reference the @unnamed-mangled symbol instead of the retail
// spCDeviceExceptionInstance (reloc-name drift).
extern CDeviceException* spCDeviceExceptionInstance;
namespace {
    class CDeviceException;
    //size: 0x1c8
    class CDeviceException : public CWorkThread {
    public:
        CDeviceException(const char* pName, CWorkThread* pParent) : CWorkThread(pName, pParent, MAX_CHILD) {
            spCDeviceExceptionInstance = this;
        }
        ~CDeviceException(){ spCDeviceExceptionInstance = nullptr; }
        virtual bool wkStandbyLogout() {
            if (mChildren.empty() == false) return false;
            return CWorkThread::wkStandbyLogout();
        }
        static CDeviceException* getInstance(){ return spCDeviceExceptionInstance; }

        DECL_WORKTHREAD_CREATE(CDeviceException);

        //0x0: vtable
        //0x0-1c4: CWorkThread
        u32 unk1C4;

    private:
        static const int MAX_CHILD = 64;
        // static CDeviceException* spInstance; -> extern "C" spCDeviceExceptionInstance below
    };
}
// Retail .sbss run, in address order: CDevice::spInstance and
// the exception singleton (CDeviceClock::spInstance lives in CDeviceClock.cpp).
CDevice* CDevice::spInstance;
// Defined at file scope with C linkage (was anon-namespace -> MWCC mangled the
// symbol as lbl_eu_80665654__21@unnamed@CDevice_cpp@, drifting the reloc name).
CDeviceException* spCDeviceExceptionInstance = nullptr;

// Names of the two device heap regions (MEM1 / MEM2). The strings are
// explicit arrays (retail keeps them out of the string pool, 8-aligned at the
// head of .rodata); the name pointers and the region handles open .sdata.
const char sDeviceSystem1Str[] = "DeviceSystem1";
const char sDeviceSystem2Str[] = "DeviceSystem2";
const char* sDeviceRegion1Name = sDeviceSystem1Str;
const char* sDeviceRegion2Name = sDeviceSystem2Str;
//Handles for the DeviceSystem1/DeviceSystem2 regions, which live in MEM1/MEM2 respectively.
mtl::ALLOC_HANDLE sDeviceRegion1Handle = mtl::INVALID_HANDLE;
mtl::ALLOC_HANDLE sDeviceRegion2Handle = mtl::INVALID_HANDLE;

FixStr<64> spNotRunningDeviceName;
FixStr<64> spColdStartNotRunningDeviceName;

CDevice::~CDevice(){
    spInstance = nullptr;
}

CDevice* CDevice::getInstance(){
    return spInstance;
}

int CDevice::getDevSys1Handle(){
    return sDeviceRegion1Handle;
}

int CDevice::getDevSys2Handle(){
    return sDeviceRegion2Handle;
}

bool CDevice::isAllReady(){
    if(!spInstance->isRunning()) return false;

    bool result = true;
    for(reslist<CWorkThread*>::iterator it = spInstance->mChildren.begin(); it != spInstance->mChildren.end(); it++){
        CWorkThread* thread = *it;
        bool running = thread->isRunning();
        //If a device that isn't running is found, save its name
        if(!running){
            spNotRunningDeviceName = thread->mName.c_str();
        }
        result = result & running;
    }

    return result;
}

bool CDevice::isColdStartReady(){
    if(!spInstance->isRunning()) return false;

    bool result = true;
    for(reslist<CWorkThread*>::iterator it = spInstance->mChildren.begin(); it != spInstance->mChildren.end(); it++){
        //BUG: no check that cast is valid - skip devices that were never created.
        if(!static_cast<CDeviceBase*>(*it)->CDeviceBase_inline2()) continue;
        CWorkThread* thread = *it;
        if(!static_cast<CDeviceBase*>(thread)->CDeviceBase_inline2()) continue;
        bool running = thread->isRunning();
        //If a cold-start device isn't running yet, save its name.
        if(!running){
            spColdStartNotRunningDeviceName = thread->mName.c_str();
        }
        result = result & running;
    }

    return result;
}

bool CDevice::isInitialized(){
    if(!spInstance->isRunning()) return false;

    bool result = true;
    for(reslist<CWorkThread*>::const_iterator it = spInstance->mChildren.begin(); it != spInstance->mChildren.end(); it++){
        CDeviceBase* deviceBase = static_cast<CDeviceBase*>(*it);
        if(!(deviceBase->mFlags & CDeviceBase::FLAG_CREATED)) result = false;
    }

    return result;
}

void CDevice::initDevices(){
    // Device creation order fixes the TU literal-pool layout (retail
    // lbl_eu_80522AD0): VI, GX, Font, RemotePAD, Clock, SC, File, Cri.
    // VI/GX/Clock/SC use custom create() bodies that set FLAG_CREATED after
    // entryWork; Font/RemotePad/File/Cri use the plain WORKTHREAD macro.
    if(CDeviceVI::getInstance() == nullptr){
        CDeviceVI::create("CDeviceVI", spInstance);
    }
    if(CDeviceGX::getInstance() == nullptr){
        CDeviceGX::create("CDeviceGX", spInstance);
    }
    if(CDeviceFont::getInstance() == nullptr){
        CDeviceFont::create("CDeviceFont", spInstance);
    }
    if(CDeviceRemotePad::getInstance() == nullptr){
        CDeviceRemotePad::create("CDeviceRemotePAD", spInstance);
    }
    if(CDeviceClock::getInstance() == nullptr){
        CDeviceClock::create("CDeviceClock", spInstance);
    }
    if(CDeviceSC::getInstance() == nullptr){
        CDeviceSC::create("CDeviceSC", spInstance);
    }
    if(CDeviceFile::getInstance() == nullptr){
        CDeviceFile::create("CDeviceFile", spInstance);
    }
    if(CLibCri::getInstance() == nullptr){
        CLibCri::create("CLibCri", spInstance);
    }

    //Feels a bit strange to put this in CDeviceGX
    CDeviceGX::setDevicesInitializedFlag(true);
}

CWorkThread* CDevice::getException(){
    return CDeviceException::getInstance();
}

bool CDevice::wkStandbyLogin(){
    // "CDeviceException" is a pooled literal in retail; the shared pool base
    // (lbl_eu_80522AD0) places it at +0x5c after the initDevices strings.
    CDeviceException::create("CDeviceException", this);
    CDevice::initDevices();
    this->wkSetEvent(EVT_9);
    return CWorkThread::wkStandbyLogin();
}

bool CDevice::wkStandbyLogout(){
    if(mChildren.empty() && CWorkSystem::getInstance() == nullptr
    && CLib::getInstance() == nullptr){
        return CWorkThread::wkStandbyLogout();
    }

    return false;
}

CDevice* CDevice::create(){
    // "CDevice" joins the TU string pool (@stringBase0 -> retail
    // lbl_eu_80522AD0) at +0x6d.
    return CDevice::create("CDevice", CWorkControl::getInstance());
}

void CDevice::createRegions(){
    //TODO: what is the extra 0x80?
    int deviceRegion1Size = CDeviceGX::getHeapSize() + CDeviceFontLayer::getFontHeapSize() + 0x80;
    deviceRegion1Size += CDeviceVI::usingStaticHandle() ? 0 : CDeviceVI::getXfbBuffersSize();
    // Region2 is 0x40000, bumped to 0x110000 on a JP (language 0) console.
    int deviceRegion2Size = 0x40000;
    if (func_eu_8044A600()) {
        deviceRegion2Size = 0x110000;
    }
    int mem1 = mtl::MemManager::getHandleMEM1();
    sDeviceRegion1Handle = mtl::MemManager::create(mem1, deviceRegion1Size, sDeviceRegion1Name);
    sDeviceRegion2Handle = mtl::MemManager::create(mtl::MemManager::getHandleMEM2(), deviceRegion2Size, sDeviceRegion2Name);
}

void CDevice::deleteRegions(){
    mtl::MemManager::erase(sDeviceRegion1Handle);
    mtl::MemManager::erase(sDeviceRegion2Handle);
    sDeviceRegion1Handle = mtl::INVALID_HANDLE;
    sDeviceRegion2Handle = mtl::INVALID_HANDLE;
}
