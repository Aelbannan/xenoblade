#include "monolib/device.hpp"
#include <revolution/SC.h>

CDeviceSC* CDeviceSC::spInstance;


// novtable: member init-list stores are scheduled BEFORE any body statement,
// so a manual vptr store written as the first body statement would be sunk
// below all of them; retail keeps the vptr install right after the base-ctor
// call. Assign the members in the body after the vptr store instead
// (MWCC_PATTERNS "novtable ctor vptr store").
CDeviceSC::CDeviceSC(const char* pName, CWorkThread* pParent) :
CDeviceBase(pName, pParent, MAX_CHILD){
    mAspectRatio = SC_ASPECT_STD;
    mEuRgb60Mode = SC_EURGB_50_HZ;
    mLanguage = SC_LANG_JP;
    mProgMode = SC_INTERLACED;
    mSoundMode = SC_SND_STEREO;
    // Zero the 0x1CD tail byte (reserved field; its name lives in the shared
    // CDeviceSC.hpp header).
    (&mSoundMode)[1] = 0;
    spInstance = this;
    SCInit();
}



CDeviceSC::~CDeviceSC(){
    spInstance = nullptr;
}



CDeviceSC* CDeviceSC::getInstance(){
    return spInstance;
}



bool CDeviceSC::isWideAspectRatio(){
    return spInstance->mAspectRatio == SC_ASPECT_WIDE;
}



bool CDeviceSC::isSoundModeMono(){
    return spInstance->mSoundMode == SC_SND_MONO;
}



bool isLanguageJapanese(){
    return SCGetLanguage() == 0;
}


u8 CDeviceSC::getLanguage(){
    if(spInstance == nullptr){
        return SCGetLanguage();
    }
    return spInstance->mLanguage;
}



bool CDeviceSC::isInitialized(){
    return spInstance->isRunning();
}



bool CDeviceSC::wkStandbyLogin(){
    if(SCCheckStatus() == SC_STATUS_OK){
        if(CDeviceClock::isInitialized()){
            //Update SC values
            mAspectRatio = SCGetAspectRatio();
            mEuRgb60Mode = SCGetEuRgb60Mode();
            mLanguage = SCGetLanguage();
            mProgMode = SCGetProgressiveMode();
            mSoundMode = SCGetSoundMode();
            return CWorkThread::wkStandbyLogin(); //Call the base method
        }
    }

    return false;
}



bool CDeviceSC::wkStandbyLogout(){
    if(mChildren.empty()){
        if(CDeviceVI::getInstance() == nullptr){
            return CWorkThread::wkStandbyLogout();
        }
    }

    return false;
}
