#include "monolib/device.hpp"
#include "monolib/lib.hpp"
#include "monolib/work.hpp"
#include "monolib/util.hpp"
#include "monolib/math.hpp"
#include <revolution/VI.h>
#include <revolution/GX.h>
#include <decomp.h>

using namespace ml;




// data (retail .data 0x8056BDF8 0x170) - retail order
// renderModes at 0x0 (0x40)
GXRenderModeObj* CDeviceVI::renderModes[] = {
    &GXNtsc240Ds,
    &GXNtsc480Int,
    &GXNtsc480Prog,
    &GXNtsc480ProgSoft,
    &GXPal264Ds,
    &GXPal528Int,
    nullptr, //GXPal528Prog
    nullptr, //GXPal528ProgSoft
    &GXEurgb60Hz240Ds,
    &GXEurgb60Hz480Int,
    &GXEurgb60Hz480Prog,
    &GXEurgb60Hz480ProgSoft,
    &GXMpal240Ds,
    &GXMpal480Int,
    &GXMpal480Prog,
    &GXMpal480ProgSoft
};
//Used instead of the overscan adjusted mode for non progressive output on PAL
GXRenderModeObj sRenderModePalTable = {
    VI_TVMODE_PAL_INT,
    640, 456, 542,
    19, 16,
    682, 542,
    VI_XFBMODE_DF,
    GX_FALSE,
    GX_FALSE,
    {
        6, 6, 6, 6, 6, 6,
        6, 6, 6, 6, 6, 6,
        6, 6, 6, 6, 6, 6,
        6, 6, 6, 6, 6, 6
    },
    { 8, 8, 10, 12, 10, 8, 8 }
};
const VIGamma CDeviceVI::gammaLevels[] = {
    VI_GM_0_1,VI_GM_0_2,VI_GM_0_3,VI_GM_0_4,VI_GM_0_5,VI_GM_0_6,VI_GM_0_7,VI_GM_0_8,VI_GM_0_9,VI_GM_1_0,VI_GM_1_1,VI_GM_1_2,VI_GM_1_3,VI_GM_1_4,VI_GM_1_5,VI_GM_1_6,VI_GM_1_7,VI_GM_1_8,VI_GM_1_9,VI_GM_2_0,VI_GM_2_1,VI_GM_2_2,VI_GM_2_3,VI_GM_2_4,VI_GM_2_5,VI_GM_2_6,VI_GM_2_7,VI_GM_2_8,VI_GM_2_9,VI_GM_3_0
};


//Overscan of each of the above render modes
CPnt16 CDeviceVI::overscans[] = {
    CPnt16(0,8),
    CPnt16(0,0),
    CPnt16(0,0),
    CPnt16(0,16),
    CPnt16(0,8),
    CPnt16(0,16),
    CPnt16(0,0),
    CPnt16(0,0),
    CPnt16(0,8),
    CPnt16(0,0),
    CPnt16(0,0),
    CPnt16(0,16),
    CPnt16(0,8),
    CPnt16(0,16),
    CPnt16(0,16),
    CPnt16(0,16)
};

CDeviceVI* CDeviceVI::spInstance;
bool CDeviceVI::sUseStaticHandle;

CDeviceVI::CDeviceVI(const char* pName, CWorkThread* pParent) : CDeviceBase(pName, pParent, MAX_CHILD),
IErrorWii(),
mViFlags(0),
mTvFormat(VI_TVFORMAT_NTSC),
mGammaLevel(VI_GM_0_9),
mScanMode(VI_SCANMODE_INT),
mDimmingCount(0),
mViXOrigin(0),
mViYOrigin(0),
mViWidth(0),
mViHeight(0),
mXfbBuffersPtr(nullptr),
mXfbCount(2),
mCurXfb(0),
mPrevXfb(0),
mXfbSize(0),
mLastRetraceCount(0),
mVisPerFrame(VI_PER_FRAME),
mFrameRetraces(0),
mNewVisPerFrame(0),
unk2B5(1),
mTargetFramerate(TARGET_FRAMERATE),
mSecPerFrame(MS_PER_FRAME),
mRenderModeId(0) {
    spInstance = this;
    mOverscan.set(0,0);
    mtl::ALLOC_HANDLE handle = sUseStaticHandle ? mtl::MemManager::getHandleStatic() : CDevice::getDevSys1Handle();
    mXfbBuffersPtr = new (handle, 32) u8[getXfbBuffersSize()];

    std::memcpy(&mMainRenderMode, &GXNtsc480Int, sizeof(GXRenderModeObj));
    setBlack(true);
    setNoRetraceWait(true);
    mCallbackList.reserve(mAllocHandle, 16);

    CErrorWii::addCallback(this);
}

CDeviceVI::~CDeviceVI(){
    CErrorWii::removeCallback(this);

    DELETE_ARRAY(mXfbBuffersPtr);

    spInstance = nullptr;
}

CDeviceVI* CDeviceVI::getInstance(){
    return spInstance;
}

void CDeviceVI::setNoRetraceWait(bool state){
    spInstance->setFlag(VI_FLAG_NO_RETRACE_WAIT, state);
}

bool CDeviceVI::isNoRetraceWait(){
    return spInstance->checkFlag(VI_FLAG_NO_RETRACE_WAIT);
}

bool CDeviceVI::checkFlag2(){
    return spInstance->checkFlag(VI_FLAG_2);
}

bool CDeviceVI::isRunningNoFlag2(){
    return spInstance->isRunning() && !checkFlag2();
}

void CDeviceVI::setBlack(bool state){
    spInstance->setFlag(VI_FLAG_BLACK, state);
}

bool CDeviceVI::isBlack(){
    return spInstance->checkFlag(VI_FLAG_BLACK);
}

void CDeviceVI::setGammaValue(u32 gamma){
    if(spInstance != nullptr){
        u32 val = gamma;
        if(val >= VI_GM_3_0) val = VI_GM_2_9;
        spInstance->mGammaLevel = val;
    }
}

GXRenderModeObj* CDeviceVI::getRenderModeObj(){
    return &spInstance->mMainRenderMode;
}

u32 CDeviceVI::getTargetFramerate(){
    return spInstance->mTargetFramerate;
}

float CDeviceVI::getSecPerFrame(){
    return spInstance->mSecPerFrame;
}

u32 CDeviceVI::getRetraceCount(){
    return spInstance->mFrameRetraces;
}

u32 CDeviceVI::getVisPerFrame(){
    return spInstance->mVisPerFrame;
}

bool CDeviceVI::entryCb(CDeviceVICb* entry){
    spInstance->mCallbackList.push_back(entry);
    return true;
}

bool CDeviceVI::removeCb(CDeviceVICb* entry){
    spInstance->mCallbackList.remove(entry);
    return true;
}

bool CDeviceVI::isWideAspectRatio(){
    return CDeviceSC::isWideAspectRatio();
}

bool CDeviceVI::isTvFormatPal(){
    return VIGetTvFormat() == VI_TVFORMAT_PAL;
}

u32 CDeviceVI::getXfbBuffersSize(){
    //2 bytes per pixel
    return XFB_WIDTH * XFB_HEIGHT * NUM_XFB_BUFFERS * 2;
}

bool CDeviceVI::hasError(){
    if(spInstance == nullptr) return false;
    return (spInstance->mViFlags >> VI_FLAG_ERROR) & 1;
}

void CDeviceVI::copyEfb(u32 index){
    CDeviceGX::copyEfb(spInstance->mFrameBufferPtrArray[index]);
}

void CDeviceVI::setNextFrameBuffer(){
    VISetNextFrameBuffer(mFrameBufferPtrArray[mCurXfb]);
}

/* Returns the scale factor for the screen width based on the current aspect ratio mode.
This is used to handle squishing everything horizontally to fit into 4:3 so that it looks
correct when stretched back to anamorphic 16:9. */
float CDeviceVI::getWidthScale(){
    float scale;

    if(isWideAspectRatio()){
        scale = 4.0f/3.0f; //If in 16:9 mode, width gets scaled by 4/3 ((4/3)^2 * height = 16/9 * height)
    }else{
        scale = 1.0f; //Otherwise, no scaling
    }

    return scale;
}

/* Initializes the base render mode struct, which gets modified/copied every frame to the actually used
struct through GXAdjustForOverscan. */
bool CDeviceVI::initBaseRenderModeStruct(u32 renderModeIndex, u32 viWidth){
    if(renderModeIndex != 0){
        //See calculateRenderModeIndex
        u32 tvFormat = renderModeIndex & 0xF;
        u32 scanMode = renderModeIndex & 0xF0;
        spInstance->mRenderModeId = renderModeIndex;

        if(tvFormat > TV_FORMAT_MPAL){
            return false;
        }

        if(scanMode != SCAN_MODE_DS << 4 && scanMode != SCAN_MODE_PROG << 4 && scanMode != SCAN_MODE_INT << 4){
            return false;
        }

        u32 newIndex = (scanMode >> 4) + tvFormat * 4;

        if(renderModes[newIndex] == nullptr){
            return false;
        }

        std::memcpy(&spInstance->mBaseRenderMode, renderModes[newIndex], sizeof(GXRenderModeObj));

        spInstance->mBaseRenderMode.fbWidth = SCREEN_WIDTH;
        spInstance->mBaseRenderMode.efbHeight = SCREEN_HEIGHT;
        spInstance->mBaseRenderMode.xfbHeight = SCREEN_HEIGHT;
        spInstance->mBaseRenderMode.viHeight = SCREEN_HEIGHT;

        if(viWidth == 0){
            viWidth = isWideAspectRatio() ? VI_WIDTH_16_9 : VI_WIDTH_4_3;
        }else{
            spInstance->mBaseRenderMode.viWidth = viWidth;
        }

        spInstance->mBaseRenderMode.viWidth = viWidth;

        //Center the image
        spInstance->mBaseRenderMode.viXOrigin = (VI_MAX_WIDTH - spInstance->mBaseRenderMode.viWidth)/2;
        spInstance->mBaseRenderMode.viYOrigin = (VI_MAX_HEIGHT - spInstance->mBaseRenderMode.xfbHeight)/2;

        spInstance->mOverscan = overscans[newIndex];

        //The table has no modes of its own for 60Hz PAL
        if(tvFormat == TV_FORMAT_EURGB60){
            spInstance->mBaseRenderMode.viTVmode = scanMode == SCAN_MODE_PROG << 4 ? VI_TVMODE_EURGB60_PROG : VI_TVMODE_EURGB60_INT;
        }

        spInstance->setFlag(VI_FLAG_MODE_CHANGED, true);
    }

    return true;
}

//Rounds the address up to 32 bytes
inline void CDeviceVI::setFrameBuffer(u32 index, u32 address){
    if((address & 0x1F) != 0){
        address = address + 32 - (address & 0x1F);
    }

    mFrameBufferPtrArray[index] = (void*)address;
}

bool CDeviceVI::updateMainRenderModeStruct(){
    if(checkFlag(VI_FLAG_MODE_CHANGED)){
        u32 tvFormat = mRenderModeId & 0xF;

        bool isPal = VIGetTvFormat() == VI_TVFORMAT_PAL;
        if(isPal && tvFormat != TV_FORMAT_EURGB60){
            memcpy(&mMainRenderMode, &sRenderModePalTable, sizeof(GXRenderModeObj));
        }else{
            GXAdjustForOverscan(&mBaseRenderMode, &mMainRenderMode, mOverscan.x, mOverscan.y);
        }

        VIWaitForRetrace();
        VIConfigure(&mMainRenderMode);
        VIFlush();
        VIWaitForRetrace();
        VIWaitForRetrace();

        setFlag(VI_FLAG_MODE_CHANGED, false);
        mViXOrigin = mMainRenderMode.viXOrigin;
        mViYOrigin = mMainRenderMode.viYOrigin;
        mViWidth = mMainRenderMode.viWidth;
        mViHeight = mMainRenderMode.viHeight;
        mXfbSize = (((mMainRenderMode.fbWidth + 15) & 0xFFF0) * mMainRenderMode.xfbHeight) * 2;
        setFrameBuffer(0, (u32)mXfbBuffersPtr);

        for(u32 i = 1; i < mXfbCount; i++){
            u32 size = mXfbSize;
            u32 previous = (u32)mFrameBufferPtrArray[i - 1];
            setFrameBuffer(i, previous + size);
        }

        setNextFrameBuffer();
        setFlag(VI_FLAG_2, false);

        VIFlush();
        VIWaitForRetrace();
        VIWaitForRetrace();

        return true;
    }

    return false;
}

void CDeviceVI::wkUpdate(){
    VISetGamma((VIGamma)gammaLevels[mGammaLevel]);

    if(checkFlag(VI_FLAG_MODE_CHANGED)){
        VISetBlack(VI_TRUE);
    }else{
        VISetBlack(checkFlag(VI_FLAG_BLACK));
    }

    VIFlush();
    updateMainRenderModeStruct();
}

//Calls the specified callback for all entries in the callback list.
void CDeviceVI::cb(CDeviceVICb::VICallback callback){
    if(!hasError()){
        for(reslist<CDeviceVICb*>::iterator it = spInstance->mCallbackList.begin(); it != spInstance->mCallbackList.end(); it++){
            CDeviceVICb* viCb = *it;
            switch(callback){
                case CDeviceVICb::VI_CALLBACK_BEFORE_DRAW_DONE:
                    viCb->viBeforeDrawDone();
                    break;
                case CDeviceVICb::VI_CALLBACK_AFTER_DRAW_DONE:
                    viCb->viAfterDrawDone();
                    break;
                case CDeviceVICb::VI_CALLBACK_BEGIN_FRAME:
                    viCb->viBeginFrame();
                    break;
            }
        }
    }
}

void CDeviceVI::beginFrame(){
    if(!spInstance->isRunning() || spInstance->isNoEvent() || CDeviceGX::getInstance() == nullptr){
        return;
    }

    //Call the frame begin callback
    cb(CDeviceVICb::VI_CALLBACK_BEGIN_FRAME);

    //Switch to a new VIs/frame value if one is set. This doesn't get used in release.
    if(spInstance->mNewVisPerFrame != 0){
        spInstance->mVisPerFrame = spInstance->mNewVisPerFrame;
        spInstance->mNewVisPerFrame = 0;
    }

    spInstance->mTargetFramerate = isTvFormatPal() ? 50/spInstance->mVisPerFrame : 60/spInstance->mVisPerFrame;
    spInstance->mSecPerFrame = 1.0f/spInstance->mTargetFramerate;

    //Draw the frame
    CDeviceGX::drawFrame();
}

void CDeviceVICb::viBeginFrame(){
}

//Waits for drawing for the current frame to be finished? (not entirely sure)
void CDeviceVI::waitForDrawDone(){
    /* If the GX device is fully initialized, wait until the set sync token for the EFB -> XFB copy
    is read back, which signals that the copy has finished/end of drawing. Otherwise, just wait for
    drawing to be done, just like in EFB copy function in CDeviceGX. */
    if(CDeviceGX::devicesInitialized() != false){
        while(GXReadDrawSync() != CDeviceGX::token2){
        }
    }else{
        GXDrawDone();
    }
}

void CDeviceVI::endFrame(){
    if(!spInstance->isRunning() || spInstance->isNoEvent() || CDeviceGX::getInstance() == nullptr){
        return;
    }

    //Call the pre-draw done callback
    //Nothing overrides this, so this does nothing
    cb(CDeviceVICb::VI_CALLBACK_BEFORE_DRAW_DONE);

    CDeviceClock::onEndFrame();

    //Copy the EFB to the current nonactive framebuffer, and wait until drawing is done
    if(CDeviceGX::devicesInitialized()){
        spInstance->copyEfb(spInstance->mPrevXfb);
    }else{
        spInstance->copyEfb(spInstance->mCurXfb);
    }

    //Call the post-draw done callback
    cb(CDeviceVICb::VI_CALLBACK_AFTER_DRAW_DONE);

    if(!isNoRetraceWait()){
        //Wait for remaining retraces
        while(VIGetRetraceCount() - spInstance->mLastRetraceCount < spInstance->mVisPerFrame - 1){
        }
    }

    spInstance->setNextFrameBuffer();

    //TODO: this feel like it should be an inline, but the instance accesses don't let it work :p
    spInstance->mPrevXfb = spInstance->mCurXfb;

    if(++spInstance->mCurXfb >= spInstance->mXfbCount){
        spInstance->mCurXfb = 0;
    }

    VIFlush();

    if(!isNoRetraceWait()){
        VIWaitForRetrace();
    }

    //Also feels like an inline
    spInstance->mFrameRetraces = VIGetRetraceCount() - spInstance->mLastRetraceCount;
    spInstance->mLastRetraceCount = VIGetRetraceCount();

}

//This is meant to run code when preretrace happens, but it got stubbed for some reason.
bool CDeviceVI::onPreRetrace(){
    return true;
}

/* Utility functions to convert the tv format/scan mode to the right values for the render
    mode table index. */

u32 CDeviceVI::getTvFormatIndex() const {
    u32 format = mTvFormat;
    TVFormat result = TV_FORMAT_NTSC;
    if(format == VI_TVFORMAT_PAL) result = TV_FORMAT_PAL;
    else if(format == VI_TVFORMAT_MPAL) result = TV_FORMAT_MPAL;
    else if(format == VI_TVFORMAT_EURGB60) result = TV_FORMAT_EURGB60;
    return (u32)result;
}

u32 CDeviceVI::getScanModeIndex() const {
    /* NOTE: There isn't a check for progressive soft, so the index for interlaced will be returned in that case.
    Is this intentional? */
    u32 mode = mScanMode;
    u32 result = (u32)SCAN_MODE_INT << 4;
    if(mode == VI_SCANMODE_DS) result = (u32)SCAN_MODE_DS << 4;
    else if(mode == VI_SCANMODE_PROG) result = (u32)SCAN_MODE_PROG << 4;
    return result;
}

/* Calcuates the render mode table index from the tv format and scan mode values.
Bits 0-3: tv format, bits 4-7: scan mode */
u32 CDeviceVI::calculateRenderModeIndex() const {
    u32 tvFormatIndex = getTvFormatIndex();
    u32 scanModeIndex = getScanModeIndex();

    return tvFormatIndex | scanModeIndex;
}

bool CDeviceVI::wkStandbyLogin(){
    if(CDeviceSC::isInitialized()){
        //Initialize VI
        VIInit();

        u32 dtvStatus = VIGetDTVStatus(); //unused
        mDimmingCount = VIGetDimmingCount();
        mScanMode = VIGetScanMode();
        mTvFormat = VIGetTvFormat();

        initBaseRenderModeStruct(calculateRenderModeIndex(), 0);
        updateMainRenderModeStruct();

        VIEnableDimming(VI_ENABLE);
        VISetTrapFilter(VI_FALSE);

        return CWorkThread::wkStandbyLogin();
    }

    return false;
}

bool CDeviceVI::wkStandbyLogout(){
    VISetBlack(VI_TRUE);
    VIFlush();

    if(mChildren.empty()){
        if(CDeviceGX::getInstance() == nullptr && CDevice::isInitialized() &&
        CWorkSystem::getInstance() == nullptr && CLib::getInstance() == nullptr){
            return CWorkThread::wkStandbyLogout();
        }
    }

    return false;
}

void CDeviceVI::setUseStaticHandle(bool state){
    sUseStaticHandle = state;
}

bool CDeviceVI::usingStaticHandle(){
    return sUseStaticHandle;
}

//Unused in release
void CDeviceVI::errorWiiCB(){
    setFlag(VI_FLAG_ERROR, true);
}

extern "C" {
    extern GXRenderModeObj GXNtsc240Ds;
    extern GXRenderModeObj GXNtsc480Int;
    extern GXRenderModeObj GXNtsc480Prog;
    extern GXRenderModeObj GXNtsc480ProgSoft;
    extern GXRenderModeObj GXPal264Ds;
    extern GXRenderModeObj GXPal528Int;
    extern GXRenderModeObj GXEurgb60Hz240Ds;
    extern GXRenderModeObj GXEurgb60Hz480Int;
    extern GXRenderModeObj GXEurgb60Hz480Prog;
    extern GXRenderModeObj GXEurgb60Hz480ProgSoft;
    extern GXRenderModeObj GXMpal240Ds;
    extern GXRenderModeObj GXMpal480Int;
    extern GXRenderModeObj GXMpal480Prog;
    extern GXRenderModeObj GXMpal480ProgSoft;
}
