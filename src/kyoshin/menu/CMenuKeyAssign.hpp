#pragma once

#include <types.h>

#include "kyoshin/IUICf.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/lib/CLayoutRegion.hpp"

namespace nw4r { namespace lyt { class Layout; } }
namespace cf { class CfObjectMove; }
class CScn;

// The menu for the button layout.
class CMenuKeyAssign : public IUICf, public IWorkEvent, public IScnRender {
public:
    CMenuKeyAssign(CScn* scene);
    virtual ~CMenuKeyAssign();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    void Draw();

    static CMenuKeyAssign* create(CProcess* parent, CScn* scene);

    static CMenuKeyAssign* sInstance;

    /* 0x60 */ CScn* mScn;                 // owning scene (render-callback target)
    /* 0x64 */ CLayoutRegion mMemRegion; // scratch region
    /* 0x74 */ nw4r::lyt::Layout* mLayout; // layout drawn in cbRenderBefore
    /* 0x78 */ s32 mShown;              // open state (openKeyAssignPlayer: 3 = already open) (name-guess)

    void hideKeyAssignPanes();
    void setKeyAssignLabels(char* str, int idx);
    void openKeyAssignPlayer();
    void openKeyAssignColumns(int state, int count, int mode);
    void showRowPicture(const char* column, int row, int place);
    void showRowText(int row, int place);
    void openKeyAssignPick(cf::CfObjectMove* player, int& handled);
    void openKeyAssignButtons(int a, int b, int c, int d, int e, int mode);
};
