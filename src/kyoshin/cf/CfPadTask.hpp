#pragma once

#include <types.h>
#include "kyoshin/cf/CfPadData.hpp"
#include "monolib/work.hpp"
#include "monolib/core.hpp"
#include "monolib/lib.hpp"
#include <revolution/WPAD.h>

class CScn;

namespace cf {

    class CfPadTask : public CTTask<CfPadTask>, private IGameException, private IHBMCallback {
    public:
        CfPadTask();
        virtual ~CfPadTask();

        virtual void Init();
        virtual void Move();
        virtual void Term();
        
        virtual bool gameExceptionCB(u32 unusedArg);
        virtual void onInitHbm();
        virtual void onDeleteHbm();

        static CfPadTask* create(CProcess* pParent, CScn* pScene);

        bool update();
        int checkForControllerError(bool noError);

        void copyInputFlag(CPad* pPad, u32 srcFlag, u32 dstFlag);
        static void setInputDisableTime(float time);
        static bool isInputDisabled();
        static void setButtonDisableTime(float time);
        void updateCfPadData(CfPadData* padData, const CPad* pad);
        static u32 getWiimoteBattery();
        static u32 getDetectedPadType() { return sDetectedPadType; }
        static void wpadGetInfoCallback(s32 chan, s32 result);

        bool isWpadChannel(u32 channel) const {
            return channel <= WPAD_MAX_CONTROLLERS - 1;
        }

        int mErrorFrameCount; //0x5C
        int mNoErrorFrameCount; //0x60
        int mFrameCounter; //0x64

    private:
        enum ControllerError{
            ERROR_NONE,
            ERROR_WIIMOTE_DISCONNECTED,
            ERROR_NUNCHUCK_DISCONNECTED,
            ERROR_CLASSIC_CONTROLLER_DISCONNECTED,
            ERROR_NO_EXTENSION
        };

        enum PadExtension{
            PAD_EXT_INVALID,
            PAD_EXT_NUNCHUCK,
            PAD_EXT_CLASSIC_CONTROLLER,
            PAD_EXT_NONE
        };

        static const int MAX_ERROR_FRAMES = 9;

        static u8 sMainPadExtension;
        static u8 sPointerDisableTimer; // name-guess: frames since a remote is connected, up to one second
        static bool sIsRemoteMissing; // name-guess: a GC pad is the main pad, or the remote was lost
        static u8 sWpadDisconnectTimer;

        static u32 sWiimoteBattery;
        static u32 sDetectedPadType;
        static u32 sMainPadType;
        static float sInputDisableTimer;
        static float sButtonDisableTimer;

        static u32 sMainPadChannel;

        static WPADInfo sWpadInfo;

        static CfPadTask* spInstance;
    };

}

