#include "monolib/lib/CLibHbmControl.hpp"
#include "monolib/lib/CLibHbm.hpp"
#include "monolib/device.hpp"
#include "monolib/core.hpp"
#include "monolib/work.hpp"
#include <revolution/os/OSFastCast.h>

CLibHbmControl* CLibHbmControl::spInstance;

CLibHbmControl::CLibHbmControl(const char* pName, CWorkThread* pParent) : CProc(pName, pParent, MAX_CHILD),
mHbmPhase(PHASE_LOAD),
mWaitTimer(0) {
    spInstance = this;
    mType = THREAD_CLIBHBMCONTROL;
    std::memset(&mHBMControllerData, 0, sizeof(HBMControllerData));
}

CLibHbmControl::~CLibHbmControl() {
    spInstance = nullptr;
}

CLibHbmControl* CLibHbmControl::getInstance(){
    return spInstance;
}

bool CLibHbmControl::isActive(){
    CLibHbmControl* hbmControl = spInstance;

    if(hbmControl == nullptr) return false;
    return hbmControl->mHbmPhase == PHASE_ACTIVE;
}

// Keeps a cursor coordinate on the screen.
static inline f32 clampToScreen(f32 pos){
    if(pos > 1.0f) pos = 1.0f;
    else if(pos < -1.0f) pos = -1.0f;
    return pos;
}

// Moves a cursor along one axis.
static inline void moveAxis(f32& pos, f32 distance){
    pos = clampToScreen(distance + pos);
}

// Gives the menu the state of one remote. The D-pad and the left stick of a classic
// controller move its cursor; otherwise the remote points at the screen.
inline void CLibHbmControl::updateController(int index){
    bool moved;
    u8 devType = CDeviceRemotePad::getWpadStatus(index)->dev_type;
    mHBMControllerData.wiiCon[index].kpad = nullptr;
    mHBMControllerData.wiiCon[index].use_devtype = devType;

    if(!CDeviceRemotePad::isConnected(index)) return;
    if(devType > WPAD_DEV_CLASSIC && devType != WPAD_DEV_FUTURE) return;

    getKpad(index) = CDeviceRemotePad::getWpadStatus(index);
    moved = false;
    CPad* pad = CPadManager::getPad(index);

    if(devType == WPAD_DEV_CLASSIC){
        u32 direction = pad->mHeldButtonFlags & PAD_INPUT_FLAG_DPAD;
        if(direction != 0){
            f32 speed = 0.03515625f;
            f32 diagonal = 0.7071f * speed;
            f32 y, x;
            y = x = 0.0f;
            switch(direction){
                case PAD_INPUT_FLAG_LEFT:
                    x = -speed;
                    break;
                case PAD_INPUT_FLAG_RIGHT:
                    x = speed;
                    break;
                case PAD_INPUT_FLAG_UP:
                    y = -speed;
                    break;
                case PAD_INPUT_FLAG_DOWN:
                    y = speed;
                    break;
                case PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_UP:
                    x = -diagonal;
                    y = -diagonal;
                    break;
                case PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_UP:
                    x = diagonal;
                    y = -diagonal;
                    break;
                case PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_DOWN:
                    x = -diagonal;
                    y = diagonal;
                    break;
                case PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_DOWN:
                    x = diagonal;
                    y = diagonal;
                    break;
            }
            moveAxis(getCursorX(index), x);
            moveAxis(getCursorY(index), y);
            moved = true;
        }

        if(pad->mLStickXRaw != 0.0f || pad->mLStickYRaw != 0.0f){
            f32 x = pad->mLStickXRaw / 16.0f;
            f32 y = pad->mLStickYRaw / 16.0f;
            moveAxis(getCursorX(index), x);
            f32& pos = getCursorY(index);
            pos = clampToScreen(pos - y);
            moved = true;
        }
    }

    if(!moved && pad->mWpadData.mDpdValidFg > 0){
        getCursorX(index) = getKpad(index)->pos.x;
        getCursorY(index) = getKpad(index)->pos.y;
    }
}

// Runs the Home Button Menu: loads its files, starts it, then feeds it the remotes and
// carries out the chosen button.
void CLibHbmControl::wkUpdate(){
    switch(mHbmPhase){
        case PHASE_LOAD:
            CLibHbm::loadHbmArcFile();
            mHbmPhase++;
            mWaitTimer = 210;
            break;
        case PHASE_WAIT_FILES:
            // Give up when the files do not arrive in time.
            if(!CDeviceFileCri::getInstance()->isException() && --mWaitTimer <= 0){
                wkSetEvent(CWorkThread::EVT_EXIT);
                break;
            }

            if(CLibHbm::isLoadFailed()){
                mHbmPhase = PHASE_LOAD;
            }else if(CLibHbm::isHbmMemPointerValid()){
                mHbmPhase++;
            }
            break;
        case PHASE_INIT:
            CLibHbm::initHbm();
            mHbmPhase++;
            break;
        case PHASE_ACTIVE:
            for(u32 i = 0; i < WPAD_MAX_CONTROLLERS; i++){
                updateController(i);
            }

            HBMUpdateSound();

            switch(HBMCalc(&mHBMControllerData)){
                case HBM_SELECT_HOMEBTN:
                    wkSetEvent(CWorkThread::EVT_EXIT);
                    break;
                case HBM_SELECT_BTN1:
                    CWorkSystem::callExitFunc();
                    VISetBlack(TRUE);
                    VIFlush();
                    VIWaitForRetrace();
                    VIWaitForRetrace();
                    OSReturnToMenu();
                    break;
                case HBM_SELECT_BTN2:
                    CWorkSystem::callExitFunc();
                    VISetBlack(TRUE);
                    VIFlush();
                    VIWaitForRetrace();
                    VIWaitForRetrace();
                    OSRestart(0);
                    break;
            }
            break;
    }
}

// Darkens the view and draws the menu over it.
void CLibHbmControl::wkRender(){
    CDeviceGX::getCacheInstance()->resetGXStateA();

    CDrawGX draw;
    draw.setZCompare(0);
    draw.setZWriteEnable(0);
    draw.setCol(ml::CCol4(0.0f, 0.0f, 0.0f, 0.6f));
    draw.begin(PRIM_QUADS, 1);
    draw.add(CView::getCurrentView()->getClientRect());
    draw.end();

    if(isActive()){
        GXClearVtxDesc();
        GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_POS, GX_POS_XY, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_CLR0, GX_CLR_RGB, GX_RGB8, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetNumChans(1);
        GXSetNumTexGens(0);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
        GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR);
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
        GXSetCurrentMtx(GX_PNMTX1);

        Mtx44 proj;
        if(!CDeviceVI::isWideAspectRatio()){
            f32 x = CDeviceVI::getRenderModeObj()->viWidth / 670.0f;
            f32 y = 1.0f;
            C_MTXOrtho(proj, 228.0f * y, 228.0f * -y, 304.0f * -x, 304.0f * x, 0.0f, 500.0f);
        }else{
            f32 x = CDeviceVI::getRenderModeObj()->viWidth / 686.0f;
            f32 y = 1.0f;
            C_MTXOrtho(proj, 228.0f * y, 228.0f * -y, 416.0f * -x, 416.0f * x, 0.0f, 500.0f);
        }
        GXSetProjection(proj, GX_ORTHOGRAPHIC);

        OSInitFastCast();
        HBMDraw();
    }

    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
}

CLibHbmControl* CLibHbmControl::create() {
    CLibHbmControl* control = CLibHbmControl::create("CLibHbmControl", CLibHbm::getInstance());
    control->mParentViewID = CDesktop::getView()->mWorkID;
    return control;
}

bool CLibHbmControl::wkStandbyLogin() {
    CView* view = pssCreateView(mName.c_str(), CDesktop::getView(), 0);
    view->mContextMsg.enqueue(CView::MSG_NO_COLOR_CLEAR);
    view->mStateFlags |= CView::STATE_NO_LOGIN_FOCUS;
    view->mPriority = CView::PRIORITY_OVERLAY;

    view->setName(mName.c_str());

    view->setRect(ml::CRect16(0, 0, CDeviceVI::getRenderModeObj()->fbWidth, CDeviceVI::getRenderModeObj()->efbHeight));
    view->mClearColor = ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f);

    CWorkControl::pause(true);
    return CProc::wkStandbyLogin();
}


bool CLibHbmControl::wkStandbyLogout() {
    if (mChildren.empty()) {
        CLibHbm::deleteHbm();
        CWorkControl::pause(false);
        return CProc::wkStandbyLogout();
    }
    return false;
}
