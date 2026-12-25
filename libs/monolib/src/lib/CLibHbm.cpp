#include "monolib/lib/CLibHbm.hpp"
#include "monolib/lib/CLibHbmControl.hpp"
#include "monolib/core.hpp"
#include "monolib/device.hpp"
#include "monolib/scn.hpp"
#include <revolution/ARC.h>
#include <cstring>

//I don't wanna type these several times
#define HOME_BUTTON_PRESSED(channel) (CDeviceRemotePad::getPressedButtonFlags(channel) & PAD_INPUT_FLAG_HOME)
#define HOME_BUTTON_HELD(channel) (CDeviceRemotePad::getHeldButtonFlags(channel) & PAD_INPUT_FLAG_HOME)

// HOME Menu archive paths (.sdata pointers; the default and the alternate
// picked by console language in loadHbmArcFile).
const char* sHbmArcPathJp = "hbm/jp/hbm.arc";
const char* sHbmArcPathNd = "hbm/nd/hbm.arc";
int CLibHbm::sCurWpadChannel = -1;
#define sTplTexObj sTplTexObjBuf
extern GXTexObj sTplTexObjBuf; // storage defined in CException.cpp's .bss slice

// [.sbss] 0x806656F8-0x80665708, declaration order = retail order.
CLibHbm* CLibHbm::spInstance;
bool CLibHbm::sIsHomeIgnored;
TPLPalette* CLibHbm::spHbmstopTplData;
// name-guess: isHbmStopPending() reads this word; set by the HBM stop release path
bool sHbmStopPending;
// name-guess: setHbmStopFlag() writes this word; wkUpdate tests it before starting HBM control
bool sHbmStopFlag;

CLibHbm::CLibHbm(const char* pName, CWorkThread* pParent)
    : CWorkThread(pName, pParent, MAX_CHILD),
      mHandle(mtl::INVALID_HANDLE), mLoginWait(0),
      mpLayoutBuf(nullptr), mpSpkSeBuf(nullptr), mpHbmSeBuf(nullptr),
      mpMsgBuf(nullptr), mpConfigBuf(nullptr), mpHbmMem(nullptr),
      mpHbmSndMem(nullptr), mpArcBuf(nullptr), mFlags(0),
      mpHbmArcFileHandle(nullptr), mConfigBufSize(0), mIconTimer(0.0f),
      mState(STATE_NONE), mHadDiscError(0), mIsHomeHeld(0) {
    spInstance = this;
    mType = THREAD_CLIBHBM;
}

CLibHbm::~CLibHbm(){
    spInstance = nullptr;
}

CLibHbm* CLibHbm::getInstance(){
    return spInstance;
}

void CLibHbm::setCurrentWpadChannel(int channel){
    if(channel >= WPAD_CHAN_INVALID && channel < WPAD_MAX_CONTROLLERS) sCurWpadChannel = channel;
}

void CLibHbm::setHbmStopFlag(bool flag){
    sHbmStopFlag = flag;
}

bool CLibHbm::isHbmStopPending(){
    return sHbmStopPending;
}

void CLibHbm::loadTplImage(void* pTplData){
    if(spHbmstopTplData == nullptr){
        TPLPalette* tpl = (TPLPalette*)pTplData;
        spHbmstopTplData = tpl;

        if(tpl != nullptr){
            TPLBind(tpl);
            TPLGetGXTexObjFromPalette(spHbmstopTplData, &sTplTexObj, 0);
            GXInitTexObjLOD(&sTplTexObj, GX_LINEAR, GX_LINEAR, 0, 0, 0,
            GX_FALSE, GX_FALSE, GX_ANISO_1);
        }
    }
}

void CLibHbm::removeTplImage(){
    CDeviceVI::waitForDrawDone();
    spHbmstopTplData = nullptr;
}

void CLibHbm::addCallback(IHBMCallback* callback){
    CLibHbm* instance = spInstance;
    if(instance == nullptr) return;

    if(instance->mCallbacks.mCount < 8){
        instance->mCallbacks.push_back(callback);
    }
}

//TODO: same as the erase function in CErrorWii
void CLibHbm::removeCallback(IHBMCallback* callback){
    if(spInstance == nullptr) return;

    for(int i = 0; i < spInstance->mCallbacks.size(); i++){
        if(spInstance->mCallbacks.mArray[i] == callback){
            while(i < spInstance->mCallbacks.mCount - 1){
                spInstance->mCallbacks.mArray[i] = spInstance->mCallbacks.mArray[i + 1];
                i++;
            }

            spInstance->mCallbacks.mCount--;
            return;
        }
    }

}

void CLibHbm::setHomeIgnored(bool flag){
    sIsHomeIgnored = flag;
}

void CLibHbm::destroy(){
    CDeviceVI::waitForDrawDone();

    //TODO: custom delete operator?
    if(mpHbmArcFileHandle != nullptr){
        CDeviceFile::cancel(mpHbmArcFileHandle);
        mpHbmArcFileHandle = nullptr;
    }

    DELETE_OBJ(mpHbmSndMem);
    DELETE_OBJ(mpArcBuf);
    mpSpkSeBuf = 0;
    mpMsgBuf = 0;
    mpConfigBuf = 0;
    mpLayoutBuf = 0;
    mpHbmSeBuf = 0;
    DELETE_OBJ(mpHbmMem);

    mHandle = mtl::INVALID_HANDLE;

    if(mFlags & FLAG_SCN_COUNTER){
        updateScnCounter(0);
        mFlags &= ~FLAG_SCN_COUNTER;
    }

    mFlags &= ~(FLAG_LOAD_FAILED | FLAG_CREATED);
}

bool CLibHbm::isHbmMemPointerValid(){
    return spInstance->mpHbmMem != nullptr;
}

bool CLibHbm::isLoadFailed(){
    return (spInstance->mFlags >> 6) & 1;
}

void CLibHbm::loadHbmArcFile(){
    spInstance->mFlags &= ~FLAG_LOAD_FAILED;

    CDeviceVI::waitForDrawDone();
    updateScnCounter(1);
    spInstance->mFlags |= FLAG_SCN_COUNTER;
    spInstance->mHandle = getScnCounter();

    if(spInstance->mHandle == mtl::INVALID_HANDLE){
        spInstance->mHandle = mtl::MemManager::getHandleMEM2();
    }

    // Pick the archive path by console language (6 = Japanese).
    const char* pArcFile = sHbmArcPathJp;
    if(CDeviceSC::getLanguage() == 6){
        pArcFile = sHbmArcPathNd;
    }

    if(CDeviceFile::getFileSize(pArcFile, 1) > 0){
        CFileHandle* handle = CDeviceFile::readFile(spInstance->mHandle, pArcFile,
        spInstance, 0, 0);
        spInstance->mpHbmArcFileHandle = handle;
        CDeviceFile::tryUpdateJobPriority(spInstance->mpHbmArcFileHandle, 0);
    }
}

bool CLibHbm::isInitialized(){
    return spInstance->isRunning();
}

void CLibHbm::wkUpdate(){
    if(CDesktop::getInstance() != nullptr){
        int channel = sCurWpadChannel >= 0 ? sCurWpadChannel : CDeviceRemotePad::getFirstConnectedWpadPort();

        if(CLibHbmControl::getInstance() != nullptr){
            if(CLibHbmControl::isActive()) return;

            CDeviceFileCri* fileCri = CDeviceFileCri::getInstance();
            bool criException = fileCri->isException();

            if(criException){
                if(!CLibHbmControl::getInstance()->isNoEvent() && mState < STATE_START && !mHadDiscError){
                    if(mState == STATE_NONE){
                        setState(STATE_START);
                    }
                    mHadDiscError = true;
                }

                if(channel >= 0 && !sIsHomeIgnored && HOME_BUTTON_PRESSED(channel) && !CDeviceVI::isBlack()
                && mState == STATE_NONE){
                    mState = STATE_START;

                    if(spHbmstopTplData == nullptr){
                        mState = STATE_NONE;
                    }
                }
            }else{
                if(mHadDiscError){
                    CLibHbmControl::getInstance()->wkSetEvent(EVT_NONE);
                }

                mHadDiscError = false;

                if(!sHbmStopFlag){
                    mState = STATE_FADE_OUT;
                    if(spHbmstopTplData == nullptr){
                        mState = STATE_NONE;
                    }
                }
            }
        }else{
            if(mIsHomeHeld && channel >= 0 && !HOME_BUTTON_HELD(channel)){
                mIsHomeHeld = false;
            }

            if(!mIsHomeHeld && channel >= 0 && !sIsHomeIgnored){
                if((HOME_BUTTON_PRESSED(channel) || HOME_BUTTON_HELD(channel)) && !CDeviceVI::isBlack()){
                    if(HOME_BUTTON_HELD(channel)){
                        mIsHomeHeld = true;
                    }

                    CDeviceFileCri* fileCri2 = CDeviceFileCri::getInstance();
                    bool criException2 = fileCri2->isException();

                    if(criException2 || sHbmStopFlag){
                        if(mState == STATE_NONE){
                            setState(STATE_START);
                        }
                    }else{
                        CLibHbmControl::create();
                    }
                }
            }
        }
    }
}


void CLibHbm::initHbmInfoStruct(){
    std::memset(&spInstance->mHbmInfo, 0, sizeof(HBMDataInfo));
    spInstance->mHbmInfo.region = CDeviceSC::getLanguage();
    spInstance->mHbmInfo.layoutBuf = spInstance->mpLayoutBuf;
    spInstance->mHbmInfo.spkSeBuf = spInstance->mpSpkSeBuf;
    spInstance->mHbmInfo.msgBuf = spInstance->mpMsgBuf;
    spInstance->mHbmInfo.configBuf = spInstance->mpConfigBuf;
    spInstance->mHbmInfo.configBufSize = spInstance->mConfigBufSize;

    spInstance->mHbmInfo.sound_callback = nullptr;
    spInstance->mHbmInfo.backFlag = false;
    spInstance->mHbmInfo.cursor = false;

    spInstance->mHbmInfo.adjust.x = CDeviceVI::isWideAspectRatio() ? 1.3684211f : 1;
    spInstance->mHbmInfo.adjust.y = 1;
    spInstance->mHbmInfo.frameDelta = CDeviceVI::getVisPerFrame() * (CDeviceVI::isTvFormatPal() ? 60.0f/50.0f : 1);

    spInstance->mHbmInfo.mem = spInstance->mpHbmMem;
    spInstance->mHbmInfo.memSize = HBM_MEM_SIZE;
    spInstance->mHbmInfo.pAllocator = nullptr;
    spInstance->mHbmInfo.messageFlag = false;
}

void CLibHbm::initHbm(){
    //Initialize the HBM info struct
    initHbmInfoStruct();

    HBMCreate(&spInstance->mHbmInfo);
    HBMCreateSound(spInstance->mpHbmSeBuf, spInstance->mpHbmSndMem, HBM_SND_MEM_SIZE);
    HBMInit();
    HBMSetAdjustFlag(true);

    spInstance->mFlags |= FLAG_CREATED;

    //TODO: probably fakematch
    for(u32 i = 0; (int)i < spInstance->mCallbacks.size(); i++){
        spInstance->mCallbacks[i]->onInitHbm();
    }
}

void CLibHbm::deleteHbm(){
    if(spInstance->mFlags & FLAG_CREATED){
        HBMDeleteSound();
        HBMDelete();
    }

    spInstance->destroy();

    //TODO: probably fakematch
    for(u32 i = 0; (int)i < spInstance->mCallbacks.size(); i++){
        spInstance->mCallbacks[i]->onDeleteHbm();
    }
}

bool CLibHbm::isHbmControlInitialized(){
    return CLibHbmControl::getInstance() != nullptr;
}

bool CLibHbm::isHbmActive(){
    return CLibHbmControl::isActive();
}

bool CLibHbm::wkStandbyLogin(){
    if(CDeviceGX::isInitialized()){
        mLoginWait++;
        if(mLoginWait <= 1) return false;
        return CWorkThread::wkStandbyLogin();
    }

    return false;
}

bool CLibHbm::wkStandbyLogout(){
    if(mChildren.empty() && CProcRoot::getInstance() == nullptr){
        CLibHbm::destroy();
        return CWorkThread::wkStandbyLogout();
    }

    return false;
}

bool CLibHbm::OnFileEvent(CEventFile* pFile){

    if(mpHbmArcFileHandle == pFile->mFileHandle){
        if(pFile->mResult == CBM_DONE){
            mpArcBuf = static_cast<UNKTYPE*>(pFile->getFileDataPtr());
            ARCHandle arcHandle;
            ARCFileInfo fileInfo;

            if(ARCInitHandle(mpArcBuf, &arcHandle)){
                if(ARCOpen(&arcHandle, "hbm/homeBtn.arc", &fileInfo)){
                    mpLayoutBuf = ARCGetStartAddrInMem(&fileInfo);
                }

                if(ARCOpen(&arcHandle, "hbm/SpeakerSe.arc", &fileInfo)){
                    mpSpkSeBuf = ARCGetStartAddrInMem(&fileInfo);
                }

                if(ARCOpen(&arcHandle, "hbm/HomeButtonSe.arc", &fileInfo)){
                    mpHbmSeBuf = ARCGetStartAddrInMem(&fileInfo);
                }

                if(ARCOpen(&arcHandle, "hbm/home.csv", &fileInfo)){
                    mpMsgBuf = ARCGetStartAddrInMem(&fileInfo);
                }

                if(ARCOpen(&arcHandle, "hbm/config.txt", &fileInfo)){
                    mpConfigBuf = ARCGetStartAddrInMem(&fileInfo);
                    mConfigBufSize = ARCGetLength(&fileInfo);
                }
            }
        }else{
            mFlags |= FLAG_LOAD_FAILED;

            if(CLibHbmControl::getInstance() != nullptr){
                if(!CLibHbmControl::getInstance()->isNoEvent()){
                    CLibHbmControl::getInstance()->wkSetEvent(EVT_NONE);
                }
            }
        }

        mpHbmArcFileHandle = nullptr;
    } else return false;

    if(mpHbmMem == nullptr && mpLayoutBuf != nullptr && mpSpkSeBuf != nullptr && mpHbmSeBuf != nullptr && mpMsgBuf != nullptr
    && mpConfigBuf != nullptr){
        mpHbmMem = mtl::MemManager::allocate_head(mHandle, HBM_MEM_SIZE, 32);
        mpHbmSndMem = mtl::MemManager::allocate_head(mHandle, HBM_SND_MEM_SIZE, 32);
    }

    return true;
}

//Doesn't work as an inline :/
#define ADD_CENTERED_TEX(draw, x, y, width, height, texWidth, texHeight) \
draw.add((CDeviceVI::getRenderModeObj()->fbWidth - width + x*2)/2, (CDeviceVI::getRenderModeObj()->efbHeight - height + y*2)/2, 0, 0);                \
draw.add((CDeviceVI::getRenderModeObj()->fbWidth + width + x*2)/2, (CDeviceVI::getRenderModeObj()->efbHeight - height + y*2)/2, texWidth,0);          \
draw.add((CDeviceVI::getRenderModeObj()->fbWidth - width + x*2)/2, (CDeviceVI::getRenderModeObj()->efbHeight + height + y*2)/2, 0, texHeight);        \
draw.add((CDeviceVI::getRenderModeObj()->fbWidth + width + x*2)/2, (CDeviceVI::getRenderModeObj()->efbHeight + height + y*2)/2, texWidth, texHeight); \

void CLibHbm::renderHbmstopIcon(){
    if(spInstance == nullptr) return;

    if(spInstance->mState < STATE_START) return;

    switch(spInstance->mState){
        case STATE_START:
            spInstance->mIconTimer = 0;
            spInstance->mState++;
            //Fallthrough
        case STATE_FADE_IN:
            spInstance->mIconTimer += CDeviceVI::getSecPerFrame();
            if(spInstance->mIconTimer >= 0.25f){
                spInstance->mIconTimer = 0.25f;
                spInstance->mState++;
            }
            break;
        case STATE_SHOW:
            spInstance->mIconTimer += CDeviceVI::getSecPerFrame();
            if(spInstance->mIconTimer >= 1.25f){
                spInstance->mIconTimer = 0.25f;
                spInstance->setState(STATE_FADE_OUT);
            }
            break;
        case STATE_FADE_OUT:
            spInstance->mIconTimer -= CDeviceVI::getSecPerFrame();
            if(spInstance->mIconTimer <= 0){
                spInstance->mIconTimer = 0;
                spInstance->mState = STATE_NONE;
                return;
            }
            break;
        default:
            break;
    }

    CDeviceGX::getCacheInstance()->resetGXStateA();
    //Cast to a custom struct for easier use
    ml::CTPLData* tplData = reinterpret_cast<ml::CTPLData*>(spHbmstopTplData); //r31
    CDrawGX draw;
    draw.setZCompare(0);
    draw.setZWriteEnable(0);

    float smth = spInstance->mIconTimer * 4;

    if(smth > 1){
        smth = 1;
    }

    draw.setCol(ml::CCol4(1, 1, 1, smth));
    draw.setBlend(true);
    draw.setTex(&sTplTexObj, tplData->imageHeader.width, tplData->imageHeader.height);

    draw.begin(PRIM_TRIANGLESTRIP, 4);

    float scale;

    if (CDeviceVI::isWideAspectRatio()) {
        scale = (tplData->imageHeader.width/CDeviceVI::getWidthScale() * CDeviceVI::VI_WIDTH_16_9) / CDeviceVI::SCREEN_WIDTH;
    }else{
        scale = (tplData->imageHeader.width * CDeviceVI::VI_WIDTH_16_9) / CDeviceVI::SCREEN_WIDTH;
    }

    int width = scale;

    ADD_CENTERED_TEX(draw, 0, -110, width, tplData->imageHeader.height, tplData->imageHeader.width, tplData->imageHeader.height);

    draw.end();

    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
}
