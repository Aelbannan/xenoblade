#pragma once

#include <types.h>

#include "kyoshin/IUICf.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CItemBoxGrid.hpp"

class CScn;

/*
 * Menu item-screen process (in-game item menu singleton).
 *
 *   0x00: CProcess head, 0x3C/0x48: CTTask Move/Draw pmf slots
 *   0x58: IScnRender subobject (secondary base)
 *   0x60: CBgTex, 0x80: CTitleAHelp, 0xB8: CItemBoxGrid
 *   0x4AC4: state, 0x4AC5: item category, 0x4AC6: grid bdat-load flag.
 */
class CMenuItem : public IUICf, public IScnRender {
public:
    enum State {
        MENU_ITEM_STATE_INIT = 0,
        MENU_ITEM_STATE_OPENING = 1,
        MENU_ITEM_STATE_INPUT = 2,
        MENU_ITEM_STATE_CLOSING = 3,
        MENU_ITEM_STATE_CLOSED = 4
    };

    CMenuItem(CScn* scene, u8 category, u32 loadBdatFiles)
        : mScene(scene), mBgTex(0), mTitleAHelp(0, 0), mItemBoxGrid(0, 0, 0, 1) {
        mState = MENU_ITEM_STATE_INIT;
        mItemCategory = category;
        mLoadBdatFiles = loadBdatFiles;
    }
    virtual ~CMenuItem();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    void cbRenderBefore(CScn* scene);

    static CMenuItem* create(CProcess* parent, CScn* scene, u8 category, u32 loadBdatFiles);

    static u32 isCreated();
    static CMenuItem* sInstance;

    void HandleInput();

    CScn* mScene;                  // 0x5C - owning scene
    CBgTex mBgTex;                 // 0x60 - background layout widget
    CTitleAHelp mTitleAHelp;       // 0x80 - title/help bar
    CItemBoxGrid mItemBoxGrid;     // 0xB8 - item grid
    u8 mState;                     // 0x4AC4
    u8 mItemCategory;                // 0x4AC5 name-guess: item category/type; 0 = full single-player list (grid mode 0, all categories pushed), nonzero = that category only (grid mode 3, PushToList(mItemCategory))
    u8 mLoadBdatFiles;               // 0x4AC6 name-guess: forwarded as CItemBoxGrid's 4th ctor arg (its field_543); when set the grid loads bdat_menu_item.bin/bdat_menu_mes.bin instead of the FP name tables
    u8 _pad4AC7[1];                // 0x4AC7
};
