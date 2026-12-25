#pragma once

#include <types.h>

const char* getIrisMatName(); // CMdlAnmUV.cpp

class CScnItemModelNw4r;

// Blinks: moves the textures of the eye and iris materials to one of three pictures.
class CMdlAnmEye {
public:
    // name-guess
    enum EyeState {
        EYE_BLINK = 0, // closes now and then
        EYE_OPEN = 1,
        EYE_CLOSED = 2,
        EYE_HALF_CLOSED = 3,
        EYE_OFF = 4 // the textures are left alone
    };

    // name-guess: the picture shown
    enum BlinkStep { BLINK_STEP_OPEN, BLINK_STEP_HALF_CLOSED, BLINK_STEP_CLOSED };

    CMdlAnmEye();
    virtual ~CMdlAnmEye();

    void bindModel(CScnItemModelNw4r* model);
    void setState(u32 state);
    void update();

    /* 0x04 */ CScnItemModelNw4r* mModel;
    /* 0x08 */ u32 mMatIds[4];
    /* 0x18 */ u8 mMatIsIris[4]; // 0 = eye, 1 = iris
    /* 0x1C */ s32 mMatCount;
    /* 0x20 */ s32 mBlinkStep;     // BlinkStep
    /* 0x24 */ s32 mBlinkWait;     // blinks held back so far
    /* 0x28 */ f32 mTime;          // since the last step
    /* 0x2C */ s32 mState;         // EyeState
};
