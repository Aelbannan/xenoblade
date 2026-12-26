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
    /* 0x78 */ s32 mShown;              // first row shown, or 100 times the sum of the rows of showRowSet

    void hidePanes();
    void setText(char* text, int place);
    void showPartyHelp();
    void showRows(int row, int count, int wide);
    void showRowPicture(const char* column, int row, int place);
    void showRowText(int row, int place);
    void showCommandHelp(cf::CfObjectMove* player, int& handled);
    void showRowSet(int a, int b, int c, int d, int e, int wide);
};
