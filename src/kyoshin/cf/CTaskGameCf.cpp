#pragma once

#include "kyoshin/cf/CTaskGameCf.hpp"
#include "functions.hpp"
#include "kyoshin/cf/CTaskEnvironment.hpp"
#include "kyoshin/cf/CTaskREvent.hpp"
#include "kyoshin/CTaskGameImports.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/CTaskCulling.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfNandManager.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/code_80296898.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"  // canonical mtl::MemManager::allocate
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/code_80135FDC_State.hpp"



// local const form conflicts (10563)
extern u32 __ptmf_null[3];

// Retail's ctor is a real cf::CTaskGameCf constructor: MWCC emits the base
// CTTask ctor (vtable + null PTMFs) and the derived vtable/member stores;
// create() allocates it with the region operator new and calls it out of line.
cf::CTaskGameCf::CTaskGameCf(CProcess* taskGame, BOOL arg2)
    : mFlags(0),
      pTaskGame(static_cast<CTaskGame*>(taskGame)),
      mMapId(1),
      mMapSub(1),
      mClockHour(16),
      mClockMinute(0) {
    mScriptName.mString[0] = 0;
    mScriptName.mLength = 0;
    if (arg2 != 0) {
        mFlags |= 8;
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
        mFlags |= 1;
        if(cf::CfGameManager::isManagerInitialized()){
            gmPauseFlags |= 0x200000;
        }
    }

void CTaskGameCf::startMode1New() {
    mMoveFunc = &CTaskGameCf::startNewGame;
}

void CTaskGameCf::startMode2Con() {
    mMoveFunc = &CTaskGameCf::startContinue;
}

    void CTaskGameCf::startMission(u16 mapId, u16 mapSub, const char* scriptName, s16 scriptNameIndex){
        mMapId = mapId;
        mMapSub = mapSub;
        mClockHour = 12;
        mClockMinute = 0;
        mScriptName = scriptName;
        mScriptNameIndex = scriptNameIndex;
        mMoveFunc = &CTaskGameCf::chainNextMove;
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

void cf::CTaskGameCf::chainNextMove(){
    mMoveFunc = &CTaskGameCf::setPooledMove;
}

void CTaskGameCf::setPooledMove(){
    mMoveFunc = &CTaskGameCf::bootGameWorld;
}

    void CTaskGameCf::bootGameWorld(){
        // New-game/continue boot path: build the battle scene, managers and UI
        // tasks. Bit 3 of mFlags marks a restart (skip the scene-color reset).
        if(!(mFlags & 8)){
            (pTaskGame->getScene())->startFade(0, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
        }

        initMenuState();
        cf::CfObjectSelectorObj::create();

        // No mission ids queued: fresh campaign (extra controller setup path).
        bool newCampaign = mMapId == 0 && mMapSub == 0;
        bool hasLeader = (mFlags & 8) == 0;
        if(newCampaign){
            hasLeader = false;
        }

        cf::CfGameManager::init(pTaskGame->getScene(), pTaskGame->mView, hasLeader);
        cf::CfGameManager::setPauseMode((mFlags >> 3) & 1);

        if((gmPauseFlags & 0x01000000) == 0){
            // Scene argument is evaluated before the MEM2 handle query.
            CScnNw4r* wmScene = pTaskGame->getScene();
            u32 memHandle = mtl::MemManager::getHandleMEM2();
            CUIWindowManager::create(this, wmScene, memHandle);
            CUIBattleManager::create(this, pTaskGame->getScene(), -1);
            gmPauseFlags |= 0x10000000;
        }

        if(CTaskGame::isFlag2000Set()){
            gmPauseFlags |= 0x40000000;
        } else {
            gmPauseFlags &= ~0x40000000u;
        }

        CUICfManager::create(CTaskManager::GetRootProcGame(), pTaskGame->getScene(), -1);
        cf::CTaskREvent::create(CTaskManager::GetRootProcRealTime(), pTaskGame->getScene(), pTaskGame->mView);

        if(newCampaign){
            CtrlObjectParamWork::getSlots();
            CtrlObjectParamWork::getSlots();
            resetEventClock();
        } else {
            cf::CtrlObjectParamSlots* party = CtrlObjectParamWork::getSlots();
            CtrlObjectParamWork::getSlots();

            if((gmPauseFlags & 0x01000000) == 0){
                party->insertEntry(2, 1, 1);
                party->insertEntry(4, 1, 2);
                party->insertEntry(3, 2, 0);
                party->insertEntry(5, 2, 1);
                party->insertEntry(6, 2, 2);
                party->insertEntry(7, 2, 3);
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
        mMoveFunc = &CTaskGameCf::tickExitCheck;
    }

    void CTaskGameCf::tickExitCheck(){
        if(CGameOption::getInstance()->mBrightness == 0){
            u8 frame = 10;
            CGameOption::getInstance()->mBrightness = frame;
        }

        CDeviceVI::setGammaValue(CGameOption::getInstance()->mBrightness - 1);

        if(chkFlagBit(0)){
            setFlagBit(0, false);

            // Tear down the environment/culling/UI tasks (SetRemove = flag byte 0x39).
            if(CTaskEnvironment::getInstance()){
                CTaskEnvironment::getInstance()->SetRemove();
            }

            if(CTaskCulling::getInstance()){
                CTaskCulling::getInstance()->SetRemove();
            }

            // Reset scene color while the message system is unloaded (bit 24 of gmPauseFlags).
            if(!(gmPauseFlags & 0x01000000)){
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
                CfGameManager::teardownGameManager();
            }
            cf::CfObjectSelectorObj::destroy();
            mMoveFunc = &CTaskGameCf::finishExit;
        }
    }

void CTaskGameCf::finishExit() {
    CScnNw4r* sceneData = pTaskGame->getScene();
    sceneData->mStopped = 0;
    mFlags |= 2;
}

} //namespace cf

cf::CTaskGameCf* cf::CTaskGameCf::create(CProcess* pParent, int arg2) {
    u32 handle = CWorkThreadSystem::getWorkMem();
    cf::CTaskGameCf* task = new (handle) cf::CTaskGameCf(pParent, arg2);

    task->Regist(pParent, false);
    return task;
}
