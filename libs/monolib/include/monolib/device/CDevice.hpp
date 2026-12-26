#pragma once

#include <types.h>
#include "monolib/device/CDeviceBase.hpp"
#include "monolib/work/CWorkThread.hpp"

//size: 0x1c8
class CDevice : public CWorkThread {
public:
    CDevice(const char* pName, CWorkThread* pParent) : CWorkThread(pName, pParent, MAX_CHILD) {
        spInstance = this;
        mType = THREAD_CDEVICE;
    }

    virtual ~CDevice();
    static CDevice* getInstance();

    DECL_WORKTHREAD_CREATE(CDevice);

    static mtl::ALLOC_HANDLE getDevSys1Handle();
    static mtl::ALLOC_HANDLE getDevSys2Handle();
    static bool isAllReady();
    static bool isColdStartReady();
    static bool areAllCreated(); // name-guess
    static void initDevices();
    static CWorkThread* getException();
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();
    static CDevice* create();
    static void createRegions();
    static void deleteRegions();

    //0x0: vtable
    //0x0-1c4: CWorkThread
    u32 pad_1C4;

private:
    static const int MAX_CHILD = 32;

    static CDevice* spInstance;
};
