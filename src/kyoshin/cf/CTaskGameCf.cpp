#include "kyoshin/cf/CTaskGameCf.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/cf/CTaskEnvironment.hpp"
#include "kyoshin/cf/CTaskREvent.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/CTaskCulling.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfNandManager.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/CGameOption.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/MenuUtil.hpp"



// local const form conflicts (10563)

cf::CTaskGameCf::CTaskGameCf(CProcess* taskGame, BOOL pauseMode)
    : mFlags(0),
      pTaskGame(static_cast<CTaskGame*>(taskGame)),
      mMapId(1),
      mMapSub(1),
      mClockHour(16),
      mClockMinute(0) {
    mScriptName.mString[0] = 0;
    mScriptName.mLength = 0;
    if (pauseMode != 0) {
        mFlags |= FLAG_PAUSE_MODE;
    } else {
        mFlags = 0;
    }
}

namespace cf{
    CTaskGameCf* CTaskGameCf::spInstance;


    CTaskGameCf::~CTaskGameCf(){}

CTaskGameCf* CTaskGameCf::getInstance() {
    return spInstance;
}

    void CTaskGameCf::reqExit(){
        mFlags |= FLAG_EXIT;
        if(cf::CfGameManager::isManagerInitialized()){
            gmPauseFlags |= PAUSE_FLAG_EXITING;
        }
    }

void CTaskGameCf::beginNewGame() {
    mMoveFunc = &CTaskGameCf::startNewGame;
}

void CTaskGameCf::beginContinue() {
    mMoveFunc = &CTaskGameCf::startContinue;
}

    void CTaskGameCf::startMission(u16 mapId, u16 mapSub, const char* scriptName, s16 scriptNameIndex){
        mMapId = mapId;
        mMapSub = mapSub;
        mClockHour = 12;
        mClockMinute = 0;
        mScriptName = scriptName;
        mScriptNameIndex = scriptNameIndex;
        mMoveFunc = &CTaskGameCf::beginMission;
    }

void CTaskGameCf::Init() {
    spInstance = this;
}

    void CTaskGameCf::Term(){
        if(cf::CTaskCulling::getInstance()){
            cf::CTaskCulling::getInstance()->SetRemove();
        }
        spInstance = nullptr;
    }

void CTaskGameCf::Draw() {}

    void CTaskGameCf::startNewGame(){
        mMoveFunc = &CTaskGameCf::initNewGame;
    }

    void CTaskGameCf::initNewGame(){
        mMapId = 1;
        mMapSub = 1;
        mClockHour = 12;
        mClockMinute = 0;
        mMoveFunc = &CTaskGameCf::bootGameWorld;
    }

    void CTaskGameCf::startContinue(){
        mMoveFunc = &CTaskGameCf::initContinue;
    }

    void CTaskGameCf::initContinue(){
        mMapId = 1;
        mMapSub = 1;
        mClockHour = 12;
        mClockMinute = 0;
        mMoveFunc = &CTaskGameCf::bootGameWorld;
    }

void cf::CTaskGameCf::beginMission(){
    mMoveFunc = &CTaskGameCf::initMission;
}

void CTaskGameCf::initMission(){
    mMoveFunc = &CTaskGameCf::bootGameWorld;
}

    void CTaskGameCf::bootGameWorld(){
        // Creates the managers and the tasks of the field, and enters the map. In the pause mode the scene is not made
        // black.
        if(!(mFlags & FLAG_PAUSE_MODE)){
            (pTaskGame->getScene())->startFade(0, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
        }

        initMenuState();
        cf::CfObjectSelectorObj::create();

        // Without a map there is no party yet.
        bool noMap = mMapId == 0 && mMapSub == 0;
        bool hasLeader = (mFlags & FLAG_PAUSE_MODE) == 0;
        if(noMap){
            hasLeader = false;
        }

        cf::CfGameManager::init(pTaskGame->getScene(), pTaskGame->mView, hasLeader);
        cf::CfGameManager::setPauseMode((mFlags & FLAG_PAUSE_MODE) != 0);

        if((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0){
            CScnNw4r* wmScene = pTaskGame->getScene();
            u32 memHandle = mtl::MemManager::getHandleMEM2();
            CUIWindowManager::create(this, wmScene, memHandle);
            CUIBattleManager::create(this, pTaskGame->getScene(), -1);
            gmPauseFlags |= PAUSE_FLAG_CHECK_EXTENSION;
        }

        if(CTaskGame::isSaveDisabled()){
            gmPauseFlags |= PAUSE_FLAG_SAVE_DISABLED;
        } else {
            gmPauseFlags &= ~PAUSE_FLAG_SAVE_DISABLED;
        }

        CUICfManager::create(CTaskManager::GetRootProcGame(), pTaskGame->getScene(), -1);
        cf::CTaskREvent::create(CTaskManager::GetRootProcRealTime(), pTaskGame->getScene(), pTaskGame->mView);

        if(noMap){
            CtrlObjectParamWork::getSlots();
            CtrlObjectParamWork::getSlots();
            resetClocks();
        } else {
            cf::CtrlObjectParamSlots* party = CtrlObjectParamWork::getSlots();
            CtrlObjectParamWork::getSlots();

            if((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0){
                party->insertMember(cf::CHARA_REYN, cf::CtrlObjectParamPartyIds::PARTY_BATTLE, 1);
                party->insertMember(cf::CHARA_DUNBAN, cf::CtrlObjectParamPartyIds::PARTY_BATTLE, 2);
                party->insertMember(cf::CHARA_FIORA, cf::CtrlObjectParamPartyIds::PARTY_RESERVE, 0);
                party->insertMember(cf::CHARA_SHARLA, cf::CtrlObjectParamPartyIds::PARTY_RESERVE, 1);
                party->insertMember(cf::CHARA_RIKI, cf::CtrlObjectParamPartyIds::PARTY_RESERVE, 2);
                party->insertMember(cf::CHARA_MELIA, cf::CtrlObjectParamPartyIds::PARTY_RESERVE, 3);
            }
        }

        cf::CfGameManager::setClock(mClockHour, mClockMinute, 0);
        cf::CfGameManager::enterMap(mMapId, mMapSub,
            mScriptName.mString[0] ? mScriptName.c_str() : nullptr, mScriptNameIndex, CfNandManager::hasImage());
        CTaskEnvironment::create(pTaskGame, pTaskGame->getScene());
        CTaskCulling::create(pTaskGame, pTaskGame->getScene());
        if(getGameFlag(FLAG_SCENARIO) == 0){
            setGameFlag(FLAG_SCENARIO, 1);
        }
        CTaskGame::setLoadScreen(1, 0);
        mMoveFunc = &CTaskGameCf::runMission;
    }

    // Every frame of the mission: sets the brightness, and after reqExit removes the tasks.
    void CTaskGameCf::runMission(){
        if(CGameOption::getInstance()->mBrightness == 0){
            u8 brightness = 10;
            CGameOption::getInstance()->mBrightness = brightness;
        }

        CDeviceVI::setGammaValue(CGameOption::getInstance()->mBrightness - 1);

        if(chkFlagBit(0)){
            setFlagBit(0, false);

            if(CTaskEnvironment::getInstance()){
                CTaskEnvironment::getInstance()->SetRemove();
            }

            if(CTaskCulling::getInstance()){
                CTaskCulling::getInstance()->SetRemove();
            }

            if(!(gmPauseFlags & PAUSE_FLAG_PAUSE_MODE)){
                (pTaskGame->getScene())->startFade(0, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
            }

            if(CUIWindowManager::getInstance()){
                CUIWindowManager::getInstance()->SetRemove();
            }

            CUIBattleManager::removeAll(0);

            CTaskREvent::getInstance()->SetRemove();

            mMoveFunc = &CTaskGameCf::beginExit;
        }
    }

void CTaskGameCf::beginExit() {
    if (CUICfManager::getInstance()) {
        CUICfManager::getInstance()->SetRemove();
    }

    setFlagBit(2, false);
    pTaskGame->getScene()->mStopped = 1;
    mExitWaitCount = 2;
    mMoveFunc = &CTaskGameCf::waitExit;
}

    void CTaskGameCf::waitExit(){
        mExitWaitCount--;
        if(mExitWaitCount <= 0){
            if(!chkFlagBit(2)){
                CfGameManager::teardown();
            }
            cf::CfObjectSelectorObj::destroy();
            mMoveFunc = &CTaskGameCf::finishExit;
        }
    }

void CTaskGameCf::finishExit() {
    CScnNw4r* sceneData = pTaskGame->getScene();
    sceneData->mStopped = 0;
    mFlags |= FLAG_FINISHED;
}

} //namespace cf

cf::CTaskGameCf* cf::CTaskGameCf::create(CProcess* pParent, int pauseMode) {
    u32 handle = CWorkThreadSystem::getWorkMem();
    cf::CTaskGameCf* task = new (handle) cf::CTaskGameCf(pParent, pauseMode);

    task->Regist(pParent, false);
    return task;
}
