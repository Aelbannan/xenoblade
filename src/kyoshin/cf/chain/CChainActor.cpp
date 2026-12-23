#include "kyoshin/action/CActParamAnim.hpp"
#include <types.h>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/chain/CChainImports.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"

// Binds the actor to battle object @p obj and clears its mode flags.
void cf::CChainActor::attach(cf::CfObjectActor* obj) {
    unk0 = obj;
    unk6C = 0;
}

// Chain-end voice cleanup: when the chain-cancel voice path is enabled
// (unk6C bit 0) silence every registered arts voice id on the battle
// object's embedded sub-object and clear the +0x3E98 word; when the move
// flag path is enabled (unk6C bit 1) set the +0x3388 bit-1 flag, drop the
// 0x4000 move flag (actor-id check), re-arm the voice-act marker, and clear
// the flag again at the end.
void cf::CChainActor::update() {
    if (unk6C & 1) {
        if (unk0->CBattleState_isStatusActive(0x6) != 0)
            unk0->CBattleState_clearStatusId(0x6);
        if (unk0->CBattleState_isStatusActive(0x9) != 0)
            unk0->CBattleState_clearStatusId(0x9);
        if (unk0->CBattleState_isStatusActive(0xa) != 0)
            unk0->CBattleState_clearStatusId(0xa);
        if (unk0->CBattleState_isStatusActive(0xb) != 0)
            unk0->CBattleState_clearStatusId(0xb);
        if (unk0->CBattleState_isStatusActive(0xc) != 0)
            unk0->CBattleState_clearStatusId(0xc);
        if (unk0->CBattleState_isStatusActive(0xf) != 0)
            unk0->CBattleState_clearStatusId(0xf);
        if (unk0->CBattleState_isStatusActive(0x10) != 0)
            unk0->CBattleState_clearStatusId(0x10);
        if (unk0->CBattleState_isStatusActive(0xcb) != 0)
            unk0->CBattleState_clearStatusId(0xcb);
        if (unk0->unkB18 != 0)
            unk0->unkB18 = 0;
    }
    if (unk6C & 2) {
        if (!unk0->ring.testFlag(2)) {
            unk0->ring.unk4 |= 2;
        }
        cf::CfObjectActor* battleObj = unk0;
        u32 local = *(int*)static_cast<cf::CObjectState*>(battleObj->cf::CActorState::unk4)->getStateData();
        if (testActorStatus(battleObj, &local, 0x4000) == 0) {
            unk0->dispatchItemLoad(0x4000);
        }
    }
    if (unk6C & 1) {
        cf::CAIAction& ai = *unk0;
        if (!ai.ring.testFlag(4)) {
            ai.rebootAction();
        }
    }
    if (unk6C & 2) {
        if (!unk0->ring.testFlag(2))
            unk0->ring.unk4 |= 2;
    }
}
// Chain-end cleanup: run the actor's begin/end hooks (vtable slots 6/7) on
// the target's embedded sub-object when a target is set, then clear the
// target pointer and its flag word.
void cf::CChainActor::detach() {
    CfObjectActor* p = unk0;
    if (p != NULL) {
        // The static_cast de-bias (+0x3E9C) re-tests p, giving retail's
        // duplicated null branch.
        if (lookupWorkAtAddr(static_cast<CfObjectMove*>(p)) != 0) {
            setChainMode(0);
            setMoveLock(0);
        }
    }
    unk0 = 0;
    unk6C = 0;
}
// Toggles the chain-cancel/voice enable flag on the chain actor: the enabled
// side re-registers the music table and voice-act sub-object and starts the
// voice (vtable slots 0x14/0x20 on the +0x8 sub-object); the disabled side
// clears the voice-act sub-object. Skips when the requested state already
// matches unk6C bit 1.
void cf::CChainActor::setChainMode(u32 param) {
    if (param != (unk6C & 1)) {
        if (param != 0) {
            mChainTemp.saveSlots(unk0);
            unk0->CBattleState_setBattleParam(0x2e);
            if (unk0->CBattleState_isStatusActive(0x11) != 0) {
                unk0->CBattleState_clearStatusId(0x11);
            }
            unk0->rebootAction();
            unk0->CActorParam_setupActorState();
        } else {
            mChainTemp.restoreSlots(unk0);
            unk0->ringCompact();
            unk0->clearRingBits0006();
            unk0->CBattleState_clearStatusId(0x2e);
        }
        if (param != 0) {
            unk6C |= 1;
        } else {
            unk6C &= ~1;
        }
    }
}
// Toggles the chain-cancel/voice flag on the actor's battle object: the
// enabled side ORs bit 2 into the +0x3388 flag word and disables the voice
// manager; the disabled side resets the voice-act sub-object and its move
// flag. Skips when the requested state already matches unk6C bit 1.
void cf::CChainActor::setMoveLock(u32 param) {
    if (param != ((unk6C >> 1) & 1)) {
        if (param != 0) {
            unk0->ring.unk4 |= 2;
            unk0->dispatchItemLoad(0x4000);
        } else {
            unk0->clearRingBits0006();
            static_cast<cf::CObjectState*>(unk0->cf::CActorState::unk4)->clearStateFlags8(0x4000);
        }
        if (param != 0) {
            unk6C |= 2;
        } else {
            unk6C &= ~2;
        }
    }
}

// Whether the target stands within the chain distance (longer in chain mode).
inline int cf::CChainActor::isInRange(int target) {
    if (target == 0) return 0;
    cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(target));
    if (obj == 0) return 0;
    ml::CVec3 diff = *unk0->CfObject_getPosVector() - *obj->CfObject_getPosVector();
    if ((unk6C & 1) == 0) {
        if (1225.0f <= nw4r::math::VEC3Dot(diff, diff)) return 0;
    } else {
        if (1600.0f <= nw4r::math::VEC3Dot(diff, diff)) return 0;
    }
    return 1;
}

// checkArtsFull on arts slot 0..7, or on the talent art for slot 8.
inline int cf::CChainActor::checkArts(int slot, int options) {
    if (slot < 8) {
        cf::CfObjectActor* obj = unk0;
        return checkArtsFull(getArtsParamAtCnt(obj->CActorParam_getArtsSet(), slot), obj, options);
    }
    if (slot == 8) {
        cf::CArtsParam* arts = unk0->CActorParam_getArtsSet()->getArtsParamRC(2, 0);
        return checkArtsFull(arts, unk0, options);
    }
    return 0;
}

// Usable art that has to be used from behind the target.
inline int cf::CChainActor::isReverseArts(int slot) {
    if (0 > slot || 8 <= slot) return 0;
    cf::CArtsParam* arts = getArtsParamAtCnt(unk0->CActorParam_getArtsSet(), slot);
    if (checkArtsFull(arts, unk0, ~1) != 0) return 0;
    return arts->unk5E == cf::CAttackParam::ARTS_RANGE_TYPE_CONE_REVERSE;
}

inline int cf::CChainActor::isTalentReady(int slot) {
    if (isEnabled() == 0) return 0;
    if (getCharaId() != 7) return 0;
    if (slot != 8) return 0;
    return hasAnyActiveSlot() == 0;
}

// Whether this actor can join a chain against the target.
int cf::CChainActor::checkReady(int target) {
    bool gated = !CtrlRemote_TouchBitByArg(0x3357);
    if (gated) return 0;
    if (isBusy() != 0) return 0;
    if (unk0->hasActorStatus(0x1A)) return 0;
    if (unk0->CBattleState_isStatusActive(0x9) != 0) return 0;
    if (unk0->CBattleState_isStatusActive(0xA) != 0) return 0;
    if (unk0->CBattleState_isStatusActive(0xB) != 0) return 0;
    if (unk0->CBattleState_isStatusActive(0xC) != 0) return 0;
    if (unk0->CBattleState_isStatusActive(0xF) != 0) return 0;
    if (unk0->CBattleState_isStatusActive(0x10) != 0) return 0;
    if (unk0->CBattleState_isStatusActive(0xCB) != 0) return 0;
    if (isInRange(target) == 0) return 0;

    if (unk0->isAnimFlag8000Clear() != 0) return 0;
    return unk0->checkStateFlags(0x200) == 0;
}

int cf::CChainActor::isBusy() {
    return unk0->CActorParam_isBattleLocked();
}

// Whether any art can be chosen: options 0 behind the arts menu, 0x20 without it,
// and all but 0x20 outside chain mode.
int cf::CChainActor::checkArtsUsable(int menuGated) {
    if ((unk6C & 1) != 0) {
        if (menuGated != 0) {
            CMenuArtsSelect* menu = CMenuArtsSelect_getInstance();
            if (menu == 0) return 1;
            for (int i = 0; i <= 8; i++) {
                if ((isEnabled() == 0 || menu->checkSlotUsable(i) == 0) && checkArts(i, 0) == 0) return 1;
            }
        } else {
            for (int i = 0; i < 9; i++) {
                if (checkArts(i, 0x20) == 0) return 1;
            }
        }
    } else {
        for (int i = 0; i < 9; i++) {
            if (checkArts(i, ~0x20) == 0) return 1;
        }
    }
    return 0;
}

// Whether the actor faces its target and no art is blocked by its own state alone.
int cf::CChainActor::checkFacing() {
    cf::CfObjectActor* target = MapFx_ResolveOwner(findObjectById(getRunKey()));
    if (target != 0) {
        f32 heading = unk0->CfObject_getMoveHeadAngle();
        ml::CVec3 diff = *target->CfObject_getPosVector() - *unk0->CfObject_getPosVector();
        f32 angle = nw4r::math::Atan2Rad(diff.x, diff.z);
        while (angle < heading - ml::pi) angle += ml::tau;
        while (heading + ml::pi < angle) angle -= ml::tau;
        if (35.0f * ml::deg2rad < ml::math::abs(heading - angle)) return 0;
    }
    for (int i = 0; i <= 8; i++) {
        if (isReverseArts(i) != 0) continue;
        if (isTalentReady(i) != 0) continue;
        if (checkArts(i, ~1) == 0 && checkArts(i, ~0x20) != 0) return 0;
    }
    return 1;
}

// Whether the actor stands still and is free to act.
int cf::CChainActor::checkVoice() const {
    if (0.0f < unk0->CfObject_getCurrentTarget()->mField14) return 0;
    if (unk0->hasActorStatus(0x1000)) return 0;
    CfObjectActor* actor = unk0;
    if (actor->mTarget[0] != 0 && actor->mTarget[0]->getAnimModelId() == 0x31) return 0;
    if (!unk0->hasActorStatus(6)) return 0;
    return 1;
}
