#pragma once
#ifndef MONOLIB_CLIBHBM_HPP
#define MONOLIB_CLIBHBM_HPP

#include <types.h>
#include "monolib/monolib_types.hpp"
#include "monolib/work/CWorkThread.hpp"
#include "monolib/util.hpp"
#include <revolution/GX.h>
#include <revolution/TPL.h>
#include <revolution/HBM.h>

class IHBMCallback {
public:
    virtual ~IHBMCallback(){}
    virtual void onInitHbm() = 0;
    virtual void onDeleteHbm() = 0;
};

//size: 0x268
class CLibHbm : public CWorkThread {
public:
    CLibHbm(const char* pName, CWorkThread* pParent);
    virtual ~CLibHbm();

    DECL_WORKTHREAD_CREATE(CLibHbm);

    static bool isInitialized();
    static CLibHbm* getInstance();

    virtual void wkUpdate();
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();
    virtual bool OnFileEvent(CEventFile* pFile);

    static void setCurrentWpadChannel(int channel);
    static void setHbmStopFlag(bool flag);
    static bool isHbmStopPending();
    static void loadTplImage(void* pTplData);
    static void removeTplImage();
    static void addCallback(IHBMCallback* callback);
    static void removeCallback(IHBMCallback* callback);
    static void setHomeIgnored(bool flag);
    void destroy();
    static bool isHbmMemPointerValid();
    static bool isLoadFailed();
    static void loadHbmArcFile();
    static void initHbm();
    static void deleteHbm();
    static bool isHbmControlInitialized();
    static bool isHbmActive();
    static void renderHbmstopIcon();
    static inline void initHbmInfoStruct();

    void setState(int state){
        mState = state;
        if(spHbmstopTplData == nullptr){
            mState = STATE_NONE;
        }
    }

    //0x0: vtable
    //0x0-1c4: CWorkThread
    mtl::ALLOC_HANDLE mHandle; //0x1C4
    int mLoginWait; //0x1C8 login attempts so far
    void* mpLayoutBuf; //0x1CC (written from ARCGetStartAddrInMem void*)
    void* mpSpkSeBuf; //0x1D0
    void* mpHbmSeBuf; //0x1D4
    void* mpMsgBuf; //0x1D8
    void* mpConfigBuf; //0x1DC
    UNKTYPE* mpHbmMem; //0x1E0
    UNKTYPE* mpHbmSndMem; //0x1E4
    UNKTYPE* mpArcBuf; //0x1E8 contents of hbm.arc
    HBMDataInfo mHbmInfo; //0x1EC
    u16 mFlags; //0x22C
    CFileHandle* mpHbmArcFileHandle; //0x230
    u32 mConfigBufSize; //0x234
    mtl::fixed_vector<IHBMCallback*, 8> mCallbacks; //0x238
    float mIconTimer; //0x25C seconds, drives the opacity of the icon
    int mState; //0x260 State of the "HOME Menu not available" icon
    bool mHadDiscError; //0x264 name-guess: the menu is closed when the error is gone
    bool mIsHomeHeld; //0x265 the press was handled, wait for the release

private:
    // mFlags
    enum Flags{
        FLAG_SCN_COUNTER = 0x20,  // updateScnCounter(1) was called
        FLAG_LOAD_FAILED = 0x40,
        FLAG_CREATED = 0x80
    };

    enum State{
        STATE_NONE = -1,
        STATE_START,
        STATE_FADE_IN,
        STATE_SHOW,
        STATE_FADE_OUT
    };

    static const int MAX_CHILD = 1;
    static const int HBM_MEM_SIZE = 0x80000;
    static const int HBM_SND_MEM_SIZE = 100096;

    static CLibHbm* spInstance;

    static bool sIsHomeIgnored; // the HOME button does nothing, not even show the icon
    static TPLPalette* spHbmstopTplData;
    static int sCurWpadChannel;
    static GXTexObj sTplTexObj;
};
#endif  // MONOLIB_CLIBHBM_HPP
