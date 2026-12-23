#pragma once

#include <types.h>
#include "monolib/work.hpp"
#include "monolib/math.hpp"
#include "monolib/scn.hpp"
#include "monolib/util.hpp"
#include "kyoshin/COccCulling.hpp"

namespace cf{

    //size: 0x124. The interfaces are private bases: retail's RTTI base list has only the CTTask chain.
    class CTaskCulling : public CTTask<CTaskCulling>, IWorkEvent, IScnRender, ICulling {
    public:
        CTaskCulling(CScn* pScene);
        virtual ~CTaskCulling();

        static CTaskCulling* create(CProcess* pParent, CScn* pScene);
        static CTaskCulling* getInstance();

        virtual void Init();
        virtual void Term();
        virtual void Move();
        virtual void Draw();

        virtual bool update(CScnItemCamera* camera);
        virtual bool isOccluded(const ml::CVec3& intersectPoint, float distance);
        virtual bool isRayOccluded(const ml::CVec3& rayStartPos, const ml::CVec3& rayEndPos, int flags);
        virtual void cbRenderBefore(CScn* scene);

        static void setOccDisabled(u32 disable);
        static UNKTYPE* getOccBuffer();
        static void clearOccFrustums();
        static void reloadOccFrustums();


        //0x0: vtable (CTTask)
        //0x4-3C: CProcess
        //0x3C-54: CTTask
        //0x54: vtable 2 (IWorkEvent)
        //0x58: vtable 3 (IScnRender)
        //0x5C: vtable 4 (ICulling)
        COccCulling mOccCulling; //0x60
        CScn* mpScene; //0x90
        UNKTYPE* unk94;
        ml::FixStr<64> unk98;
        ml::FixStr<64> unkDC;
        u32 unk120;

    private:
        static ml::CVec3 lbl_80579018_0;
        static ml::CVec3 lbl_80579018_C;
        static ml::CVec3 lbl_80579018_18;
        static ml::CVec4 lbl_80579018_28;

        static CTaskCulling* spInstance;
    };

    // Thunk symbols present in object (@88@cbRenderBefore, @92@update/isOccluded/isRayOccluded);
    // Declared manually - MWCC does not accept @ in identifiers.
} //namespace  cf

