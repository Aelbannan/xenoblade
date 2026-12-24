#pragma once

#include <types.h>
#include "kyoshin/IUIWindow.hpp"
#include "monolib/work/IWorkEvent.hpp"

// Announces a person of FLD_npclist who moves to Colony 6. Size 0x78.
class CCol6Invite : public IUIWindow, public IWorkEvent {
public:
    static CCol6Invite* sInstance;

    CCol6Invite(u16 npcId, u8 points, u8 people)
        : mNpcId(npcId), mPoints(points), mPeople(people), mField74(0) {}

    static CCol6Invite* Create(CProcess* parent, u16 npcId, u8 points, u8 people);

    // CProcess overrides
    void Init() override;
    void Term() override;
    void Move() override;

    virtual ~CCol6Invite();

    /* 0x70 */ u16 mNpcId;
    /* 0x72 */ u8 mPoints;
    /* 0x73 */ u8 mPeople;
    /* 0x74 */ u8 mField74;       // init 0
};
