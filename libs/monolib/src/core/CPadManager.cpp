#include "monolib/core/CPadManager.hpp"
#include <cstring>

inline float u8ToF32(u8 v) {
    return (float)(u32)v;
}

//Total number of buttons for different control styles
const int NUM_BUTTONS_WIIMOTE_NUNCHUCK = 14;
const int NUM_BUTTONS_CLASSIC = 16;

// Only the first one is used.
CPadData* CPadManager::spPadData;

//The newest sample of a Wii controller
KPADStatus* CPadManager::getWpadStatus(int index){
    return spPadData->mWpadStatuses[index];
}

void* CPadManager::wpadAllocFunc(u32 size){
    //If CPadManager's handle isn't null, use it for allocations. Otherwise, just use the MEM2 handle.
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    if(spPadData != nullptr) handle = spPadData->mAllocHandle;
    return mtl::MemManager::allocate_head(handle, size, 4);
}

int CPadManager::wpadDeallocFunc(void* pData){
    if(pData != nullptr){
        mtl::MemManager::deallocate(pData);
    }
    return 1;
}

PadUpdateFunc CPadManager::initialize(mtl::ALLOC_HANDLE handle){
    CPadData* padData = static_cast<CPadData*>(mtl::MemManager::allocate_head(handle, sizeof(CPadData), 32));
    spPadData = padData;

    spPadData->unk5118 = 0;
    spPadData->mAllocHandle = handle;

    WPADRegisterAllocator(wpadAllocFunc, wpadDeallocFunc);
    KPADInitEx(&spPadData->mWpadStatus, 128);
    
    std::memset(&spPadData->mPads, 0, sizeof(spPadData->mPads));
    std::memset(&spPadData->mDummyPad, 0, sizeof(CPad));
    
    spPadData->mMainPad = &spPadData->mDummyPad;
    spPadData->mMainGCPad = &spPadData->mDummyPad;

    spPadData->mConfig.turboHoldTimerThreshold = TURBO_HOLD_TIMER_THRESHOLD;
    spPadData->mConfig.turboInputFrames = TURBO_INPUT_FRAMES;
    spPadData->mConfig.longHoldTimerThreshold = LONG_HOLD_TIMER_THRESHOLD;
    spPadData->mConfig.shortPressMaxFrames = SHORT_PRESS_MAX_FRAMES;
    spPadData->mConfig.mLStickDeadzone = 0.15f;
    spPadData->mConfig.mRStickDeadzone = 0.15f;
    spPadData->mConfig.mListeners = nullptr;

    spPadData->mConnectCallback = nullptr;

    //Reset the connected flag for all controllers
    for(int i = 0; i < TOTAL_CONTROLLERS; i++){
        spPadData->mPads[i].mConnected = false;
    }


    spPadData->mConfig.mFlags = 0b11;

    //Wait until the library is set up
    while(WPADGetStatus() != WPAD_LIB_STATUS_3){}

    //Setup controller ports

    //Wii controllers
    for(int i = 0; i < WPAD_MAX_CONTROLLERS; i++){
        KPADChannel channel = (KPADChannel)i; //Required for matching
        KPADEnableAimingMode(channel);
        KPADSetConnectCallback(channel, kpadConnectCallback);
        spPadData->mPads[channel].mChannel = channel;
    }

    //GC controllers
    for(int i = 0; i < PAD_CHANMAX; i++){
        spPadData->mPads[WPAD_MAX_CONTROLLERS + i].mChannel = i;
    }

    KPADReset();

    //Why can't this just be called normally??
    return update;
}

void CPadManager::destroy(){
    DELETE_OBJ(spPadData);
    
    //Reset the callbacks for each Wii controller port
    for(int i = 0; i < WPAD_MAX_CONTROLLERS; i++){
        KPADSetConnectCallback(i, nullptr);
        WPADSetExtensionCallback(i, nullptr);
    }
}

void CPadManager::updateLongHoldTimerThreshold(u32 threshold){
    spPadData->mConfig.longHoldTimerThreshold = threshold;
}

void CPadManager::setRightStickDeadzoneDefault(){
    spPadData->mConfig.mRStickDeadzone = 0.15f;
}

void CPadManager::setRightStickDeadzone(float value){
    spPadData->mConfig.mRStickDeadzone = value;
}


// Called when a remote connects (KPAD_ERR_OK) or disconnects (-1).
void CPad::onConnect(s32 chan, s32 result){
    if(result != KPAD_ERR_OK){
        if(result != -1) return;
    }else{
        WPADSetExtensionCallback(chan, CPadManager::wpadExtensionCallback);
        mConnected = true;
        mPadType = PAD_TYPE_NONE;
        return;
    }

    mConnected = false;
    mPadType = PAD_TYPE_NONE;
}

//Not the same as convertWiiDevType
void CPad::setWiiPadType(s32 dev){
    switch(dev){
        case WPAD_DEV_CORE:
        mPadType = PAD_TYPE_CORE;
        break;
        case WPAD_DEV_FREESTYLE:
        mPadType = PAD_TYPE_FS;
        break;
        case WPAD_DEV_CLASSIC:
        mPadType = PAD_TYPE_CLASSIC;
        break;
        case WPAD_DEV_FUTURE:
        //Unknown device, default to Wiimote
        mPadType = PAD_TYPE_CORE;
        break;
    }
}

void CPad::checkExtension(s32 chan){
    s32 devType;

    if(mConnected && mPadType == PAD_TYPE_NONE){
        if(WPADProbe(chan, &devType) == 0){
            mPadType = CPadManager::convertWiiDevType(devType);
        }
    }
}

void CPadManager::kpadConnectCallback(s32 chan, s32 result){
    if(spPadData == nullptr) return;

    if(spPadData->mConfig.mFlags & 1){
        CPad* pad = getPadData(PAD_SYSTEM_WII, chan);
        pad->onConnect(chan, result);

        PadConnectFunc func = spPadData->mConnectCallback;
        if(func != nullptr){
            func(chan, result);
        }
    }
}

void CPadManager::wpadExtensionCallback(s32 chan, s32 dev){
    if(spPadData == nullptr) return;

    if(spPadData->mConfig.mFlags & 1){
        CPad* pad = getPadData(PAD_SYSTEM_WII, chan);
        pad->setWiiPadType(dev);
    }
}

void CPadManager::updatePadExtensions(){
    if(spPadData->mConfig.mFlags & 1){
        for(int i = 0; i < WPAD_MAX_CONTROLLERS; i++){
            KPADChannel channel = (KPADChannel)i; //Required for matching
            WPADSetExtensionCallback(channel, wpadExtensionCallback);
            CPad* pad = getPadData(PAD_SYSTEM_WII, channel);
            pad->checkExtension(channel);
        }
    }
}


void CPad::setJoystickValues(KPADStatus* pPadStatus){
    //Update joystick/trigger values
    switch(mPadType){
        case PAD_TYPE_FS:
        case PAD_TYPE_6:
            //Nunchuck
            mLStickXRaw = pPadStatus->ex_status.fs.stick.x;
            mLStickYRaw = pPadStatus->ex_status.fs.stick.y;
            mLStickX = 56.0f * mLStickXRaw;
            mLStickY = 56.0f * mLStickYRaw;
            break;
        case PAD_TYPE_CLASSIC:
        case PAD_TYPE_7:
            //Classic controller
            mLStickXRaw = pPadStatus->ex_status.cl.lstick.x;
            mLStickYRaw = pPadStatus->ex_status.cl.lstick.y;
            mRStickXRaw = pPadStatus->ex_status.cl.rstick.x;
            mRStickYRaw = pPadStatus->ex_status.cl.rstick.y;

            mLeftTriggerByte = pPadStatus->ex_status.cl.ltrigger;
            mRightTriggerByte = pPadStatus->ex_status.cl.rtrigger;

            mLStickX = 56.0f * mLStickXRaw;
            mLStickY = 56.0f * mLStickYRaw;
            mRStickX = 56.0f * mRStickXRaw;
            mRStickY = 56.0f * mRStickYRaw;

            mLeftTriggerFloat = u8ToF32(mLeftTriggerByte)/150.0f;
            mRightTriggerFloat = u8ToF32(mRightTriggerByte)/150.0f;
            break;
        default:
            break;
    }
}

void CPad::setAcceleration(KPADStatus* pPadStatus){
    //Update acceleration values
    switch(mPadType){
        case PAD_TYPE_CORE ... PAD_TYPE_7:
            //Wii controllers
            mWiimoteAccelData.mAcc.x = pPadStatus->acc.x;
            mWiimoteAccelData.mAcc.y = pPadStatus->acc.y;
            mWiimoteAccelData.mAcc.z = pPadStatus->acc.z;
            mWiimoteAccelData.mAccValue = pPadStatus->acc_value;
            mWiimoteAccelData.mAccSpeed = pPadStatus->acc_speed;
            break;
        default:
            break;
    }

    //Update nunchuck acceleration values
    switch(mPadType){
        case PAD_TYPE_FS:
        case PAD_TYPE_6:
            mNunchuckAccelData.mAcc.x = pPadStatus->ex_status.fs.acc.x;
            mNunchuckAccelData.mAcc.y = pPadStatus->ex_status.fs.acc.y;
            mNunchuckAccelData.mAcc.z = pPadStatus->ex_status.fs.acc.z;
            mNunchuckAccelData.mAccValue = pPadStatus->ex_status.fs.acc_value;
            mNunchuckAccelData.mAccSpeed = pPadStatus->ex_status.fs.acc_speed;
            break;
        default:
            break;
    }
}

void CPad::setMiscValues(KPADStatus* pPadStatus){
    switch(mPadType){
        case PAD_TYPE_CORE ... PAD_TYPE_7:
            //Wii controllers
            mWpadData.mDpdValidFg = pPadStatus->dpd_valid_fg;
            if(mWpadData.mDpdValidFg > 0){
                mWpadData.mPos.x = pPadStatus->pos.x * 320.0f;
                mWpadData.mPos.y = pPadStatus->pos.y * 210.0f;
                mWpadData.mPos.z = 0.0f;

                mWpadData.mVec.x = pPadStatus->vec.x;
                mWpadData.mVec.y = pPadStatus->vec.y;
                mWpadData.mVec.z = 0.0f;

                mWpadData.mSpeed = pPadStatus->speed;

                mWpadData.mHorizon.x = pPadStatus->horizon.x;
                mWpadData.mHorizon.y = pPadStatus->horizon.y;
                mWpadData.mHorizon.z = 0.0f;

                mWpadData.mHoriVec.x = pPadStatus->hori_vec.x;
                mWpadData.mHoriVec.y = pPadStatus->hori_vec.y;
                mWpadData.mHoriVec.z = 0.0f;

                mWpadData.mHoriSpeed = pPadStatus->hori_speed;
                mWpadData.mDist = pPadStatus->dist;
                mWpadData.mDistVec = pPadStatus->dist_vec;
                mWpadData.mDistSpeed = pPadStatus->dist_speed;
            }
            break;
        default:
            break;
    }
}

u32 CPad::calculateFlagValue(KPADStatus* pPadStatus, const PadButtonMapping* pClassicMap, const PadButtonMapping* pWiimoteMap){
    u32 flagValue = 0;

    switch(mPadType){
        case PAD_TYPE_CLASSIC:
        case PAD_TYPE_7:{
            for(int i = 0; pClassicMap[i].wpadValue != 0; i++){
                if(pPadStatus->ex_status.cl.hold & pClassicMap[i].wpadValue){
                    flagValue |= pClassicMap[i].customValue;
                }
            }

            if(pPadStatus->hold & WPAD_BUTTON_HOME) flagValue |= PAD_INPUT_FLAG_HOME;
            break;
        }
        case PAD_TYPE_CORE:
        case PAD_TYPE_FS:
        case PAD_TYPE_5:
        case PAD_TYPE_6:{
            for(int i = 0; pWiimoteMap[i].wpadValue != 0; i++){
                if(pPadStatus->hold & pWiimoteMap[i].wpadValue){
                    flagValue |= pWiimoteMap[i].customValue;
                }
            }
            break;
        }
        default:
            break;
    }

    return flagValue;
}

void CPad::updateFlagValues(u32 buttonFlags){
    //Set digital joystick direction inputs using the deadzone for each stick
    if(mLStickXRaw <= -CPadManager::spPadData->mConfig.mLStickDeadzone) buttonFlags |= PAD_INPUT_FLAG_LSTICK_LEFT;
    if(mLStickXRaw > CPadManager::spPadData->mConfig.mLStickDeadzone) buttonFlags |= PAD_INPUT_FLAG_LSTICK_RIGHT;
    if(mLStickYRaw <= -CPadManager::spPadData->mConfig.mLStickDeadzone) buttonFlags |= PAD_INPUT_FLAG_LSTICK_DOWN;
    if(mLStickYRaw > CPadManager::spPadData->mConfig.mLStickDeadzone) buttonFlags |= PAD_INPUT_FLAG_LSTICK_UP;
    if(mRStickXRaw <= -CPadManager::spPadData->mConfig.mRStickDeadzone) buttonFlags |= PAD_INPUT_FLAG_RSTICK_LEFT;
    if(mRStickXRaw > CPadManager::spPadData->mConfig.mRStickDeadzone) buttonFlags |= PAD_INPUT_FLAG_RSTICK_RIGHT;
    if(mRStickYRaw <= -CPadManager::spPadData->mConfig.mRStickDeadzone) buttonFlags |= PAD_INPUT_FLAG_RSTICK_DOWN;
    if(mRStickYRaw > CPadManager::spPadData->mConfig.mRStickDeadzone) buttonFlags |= PAD_INPUT_FLAG_RSTICK_UP;

    //Update the button flag values
    mLongHoldButtonFlags = 0;
    u32 changedButtonMask = mHeldButtonFlags ^ buttonFlags;
    u32 pressedButtons = buttonFlags & changedButtonMask;
    mPressedButtonFlags = pressedButtons;
    mReleasedButtonFlags = changedButtonMask & ~buttonFlags;
    mTurboPressButtonFlags = pressedButtons;
    mHeldButtonFlags = buttonFlags;
    mShortPressButtonFlags = 0;

    //Update the button hold timers, and all the additional button flag values
    u32 bit = PAD_INPUT_FLAG_LEFT;

    for(int i = 0; i < MAX_PAD_INPUT_FLAGS; i++){
        if(buttonFlags & bit){
            if(mPressedButtonFlags & bit){
                mButtonHoldTimersTurbo[i] = 0;
                mButtonHoldTimers[i] = 0;
            }

            mButtonHoldTimersTurbo[i]++;

            //BUG?: This should maybe be < instead? This makes the limit 1 more than the max
            if(mButtonHoldTimers[i] <= CPadManager::spPadData->mConfig.longHoldTimerThreshold){
                mButtonHoldTimers[i]++;
            }

            //Enable the bit in the turbo press flagset on every nth frame as long as the timer has passed the threshold
            if(mButtonHoldTimersTurbo[i] >= CPadManager::spPadData->mConfig.turboHoldTimerThreshold +
            CPadManager::spPadData->mConfig.turboInputFrames){
                mTurboPressButtonFlags |= bit;
                mButtonHoldTimersTurbo[i] -= CPadManager::spPadData->mConfig.turboInputFrames;
            }

            if(mButtonHoldTimers[i] >= CPadManager::spPadData->mConfig.longHoldTimerThreshold){
                mLongHoldButtonFlags |= bit;
            }
        }else if(mReleasedButtonFlags & bit){
            if(CPadManager::spPadData->mConfig.shortPressMaxFrames >= mButtonHoldTimers[i]){
                mShortPressButtonFlags |= bit;
            }
        }

        //Go to the next bit
        bit <<= 1;
    }

    CPadListener* node = CPadManager::spPadData->mConfig.mListeners;

    while(node != nullptr){
        node->onPadUpdate(this);
        node = node->mNext;
    }
}

void CPadManager::updatePadInputs(){
    /*
    WPAD button values -> custom button values conversion tables for
    Wiimote + Nunchuck and Classic Controller.
    The entry with all zeroes acts as a terminator
    */
    const PadButtonMapping wiimoteButtonMappings[NUM_BUTTONS_WIIMOTE_NUNCHUCK] = {
        {WPAD_BUTTON_LEFT, PAD_INPUT_FLAG_LEFT},
        {WPAD_BUTTON_RIGHT, PAD_INPUT_FLAG_RIGHT},
        {WPAD_BUTTON_UP, PAD_INPUT_FLAG_UP},
        {WPAD_BUTTON_DOWN, PAD_INPUT_FLAG_DOWN},
        {WPAD_BUTTON_A, PAD_INPUT_FLAG_CORE_A},
        {WPAD_BUTTON_B, PAD_INPUT_FLAG_CORE_B},
        {WPAD_BUTTON_1, PAD_INPUT_FLAG_1},
        {WPAD_BUTTON_2, PAD_INPUT_FLAG_2},
        {WPAD_BUTTON_HOME, PAD_INPUT_FLAG_HOME},
        {WPAD_BUTTON_PLUS, PAD_INPUT_FLAG_PLUS},
        {WPAD_BUTTON_MINUS, PAD_INPUT_FLAG_MINUS},
        {WPAD_BUTTON_FS_Z, PAD_INPUT_FLAG_FS_Z},
        {WPAD_BUTTON_FS_C, PAD_INPUT_FLAG_FS_C},
        {0, 0}
    };

    const PadButtonMapping classicButtonMappings[NUM_BUTTONS_CLASSIC] = {
        {WPAD_BUTTON_CL_LEFT, PAD_INPUT_FLAG_LEFT},
        {WPAD_BUTTON_CL_RIGHT, PAD_INPUT_FLAG_RIGHT},
        {WPAD_BUTTON_CL_UP, PAD_INPUT_FLAG_UP},
        {WPAD_BUTTON_CL_DOWN, PAD_INPUT_FLAG_DOWN},
        {WPAD_BUTTON_CL_HOME, PAD_INPUT_FLAG_HOME},
        {WPAD_BUTTON_CL_PLUS, PAD_INPUT_FLAG_PLUS},
        {WPAD_BUTTON_CL_MINUS, PAD_INPUT_FLAG_MINUS},
        {WPAD_BUTTON_CL_A, PAD_INPUT_FLAG_CLASSIC_A},
        {WPAD_BUTTON_CL_B, PAD_INPUT_FLAG_CLASSIC_B},
        {WPAD_BUTTON_CL_X, PAD_INPUT_FLAG_CLASSIC_X},
        {WPAD_BUTTON_CL_Y, PAD_INPUT_FLAG_CLASSIC_Y},
        {WPAD_BUTTON_CL_L, PAD_INPUT_FLAG_CLASSIC_L},
        {WPAD_BUTTON_CL_R, PAD_INPUT_FLAG_CLASSIC_R},
        {WPAD_BUTTON_CL_ZL, PAD_INPUT_FLAG_CLASSIC_ZL},
        {WPAD_BUTTON_CL_ZR, PAD_INPUT_FLAG_CLASSIC_ZR},
        {0, 0}
    };

    KPADResult result;

    for(int i = 0; i < WPAD_MAX_CONTROLLERS; i++){
        KPADChannel channel = (KPADChannel)i;

        KPADReadEx(channel, spPadData->mWpadStatuses[i], KPAD_MAX_SAMPLES, &result);

        CPad* pad = getPadData(PAD_SYSTEM_WII, channel);

        if(pad->mConnected && result == KPAD_ERR_OK){
            KPADStatus* padStatus = getWpadStatus(i);

            pad->mWpadErr = padStatus->wpad_err;
            s8 error = padStatus->wpad_err;

            if(error == WPAD_ERR_CORRUPTED){
                pad->mPadType = PAD_TYPE_CORE;
                padStatus->hold &= ~(WPAD_BUTTON_FS_Z | WPAD_BUTTON_FS_C);
                pad->mLStickYRaw = 0.0f;
                pad->mLStickXRaw = 0.0f;
                pad->mLStickX = 0.0f;
            }else if(error != 0){
                pad->mHeldButtonFlags = 0;
                pad->mPressedButtonFlags = 0;
                pad->mReleasedButtonFlags = 0;
                continue;
            }

            u32 buttonFlags = pad->calculateFlagValue(padStatus, classicButtonMappings, wiimoteButtonMappings);
            pad->setJoystickValues(padStatus);
            pad->updateFlagValues(buttonFlags);
            pad->setAcceleration(padStatus);
            pad->setMiscValues(padStatus);
        }
    }

}

void CPad::updateMotor(){
    if(mMotorTimer > 0.0f){
        mMotorTimer -= 0.03333333333333333;

        //If the motor timer reached zero, turn off the motor
        if(mMotorTimer <= 0.0f){
            mMotorTimer = 0.0f;

            switch(mPadType){
                case PAD_TYPE_CORE ... PAD_TYPE_7:
                    WPADControlMotor(mChannel, WPAD_MOTOR_STOP);
                    break;
                case PAD_TYPE_GC:
                    //Unused in the release version, but this confirms it was supported :)
                    PADControlMotor(mChannel, PAD_MOTOR_STOP);
                    break;
                default:
                    break;
            }
        }
    }
}

/* Updates the pointers for the current main controllers. This typically will set each
to the entry corresponding to the controllers in the earliest ports, but will instead be
set to the dummy entry if no controller is connected. */
void CPadManager::updateMainControllers(){
    spPadData->mMainPad = &spPadData->mDummyPad;
    
    //Find the first connected controller, starting with Wii controller ports first
    for(int i = 0; i < TOTAL_CONTROLLERS; i++){
        //A connected controller was found, update the pointer
        if(spPadData->mPads[i].mConnected){
            spPadData->mMainPad = &spPadData->mPads[i];
            break;
        }
    }
    
    spPadData->mMainGCPad = &spPadData->mDummyPad;

    //Find the first connected GC controller
    for(int i = 4; i < TOTAL_CONTROLLERS; i++){
        //A connected controller was found, update the pointer
        if(spPadData->mPads[i].mConnected){
            spPadData->mMainGCPad = &spPadData->mPads[i];
            break;
        }
    }
}

void CPadManager::update(){
    updatePadExtensions();
    updatePadInputs();

    spPadData->mMainPad->updateMotor();

    //Update the first controller pointers
    updateMainControllers();
}

CPad* CPadManager::getPadData(s32 type, s32 channel){
    switch(type){
        case PAD_SYSTEM_GC:
        //Gamecube controllers
        if(channel < PAD_CHANMAX) return &spPadData->mPads[WPAD_MAX_CONTROLLERS + channel];
        break;
        case PAD_SYSTEM_WII:
        //Wii controllers
        if(channel < WPAD_MAX_CONTROLLERS) return &spPadData->mPads[channel];
        break;
    }

    return &spPadData->mDummyPad;
}

CPad* CPadManager::getDummyPad(){
    return &spPadData->mDummyPad;
}

//Returns the controller data for the current main controller (controller in earliest port, Wii ports have priority).
CPad* CPadManager::getMainPad(){
    return spPadData->mMainPad;
}

//Returns the controller data for the current main GC controller (controller in earliest port).
CPad* CPadManager::getMainGCPad(){
    return spPadData->mMainGCPad;
}

CPad* CPadManager::getPad(int index){
    return &spPadData->mPads[index];
}
