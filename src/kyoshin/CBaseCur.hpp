#pragma once

// A cursor of the menus: a small layout with an animation that loops and one that plays when it is confirmed. Every
// class of it loads another layout.

#include <types.h>
#include <nw4r/lyt.h>
#include <nw4r/math/math_types.h>

class CBaseCur {
public:
    CBaseCur(nw4r::lyt::ArcResourceAccessor*);
    ~CBaseCur();

    virtual void initLayout() = 0;                                  // +0x08
    virtual void cleanup();                                         // +0x0C
    virtual void setRootPaneTranslate(const nw4r::math::VEC3* pos); // +0x10
    virtual void checkDeactivate();                                 // +0x14

    void Update();
    void DrawLayout(nw4r::lyt::DrawInfo* drawInfo);
    void SetVisible(u8 visible);
    void SetActive();
    void DeactivateTail();
    void ActivateTail();

    nw4r::lyt::ArcResourceAccessor* mArcResAcc;  // +0x04
    nw4r::lyt::Layout* mpLayout;                  // +0x08
    nw4r::lyt::AnimTransform* mpAnimLoop;       // +0x0C
    nw4r::lyt::AnimTransform* mpAnimOn;       // +0x10
    u8 mActive;                                   // +0x14
    u8 mVisible;                                  // +0x15
};

class CCur07 : public CBaseCur {
public:
    CCur07(nw4r::lyt::ArcResourceAccessor* = nullptr);
    ~CCur07();
    virtual void initLayout();
};

// Not in the retail image (see CCur.cpp).
class CCur08 : public CBaseCur {
public:
    CCur08(nw4r::lyt::ArcResourceAccessor* = nullptr);
    ~CCur08();
    virtual void initLayout();
};

class CCur09 : public CBaseCur {
public:
    CCur09(nw4r::lyt::ArcResourceAccessor* = nullptr);
    ~CCur09();
    virtual void initLayout();
    void SetTwoPanes(nw4r::math::VEC3 rightPos, nw4r::math::VEC3 leftPos);
};

class CCur11 : public CBaseCur {
public:
    CCur11(nw4r::lyt::ArcResourceAccessor* = nullptr);
    ~CCur11();
    virtual void initLayout();
    void ShowTwoPanes(bool visible);
};

class CCur14 : public CBaseCur {
public:
    CCur14(nw4r::lyt::ArcResourceAccessor* = nullptr);
    ~CCur14();
    virtual void initLayout();
};

class CCur15 : public CBaseCur {
public:
    CCur15(nw4r::lyt::ArcResourceAccessor* = nullptr);
    ~CCur15();
    virtual void initLayout();
};

class CCur16 : public CBaseCur {
public:
    CCur16(nw4r::lyt::ArcResourceAccessor* = nullptr);
    ~CCur16();
    virtual void initLayout();
};

// Not in the retail image (see CCur.cpp).
class CCur17 : public CBaseCur {
public:
    CCur17(nw4r::lyt::ArcResourceAccessor* = nullptr);
    ~CCur17();
    virtual void initLayout();
};

class CCur18 : public CBaseCur {
public:
    CCur18(nw4r::lyt::ArcResourceAccessor* = nullptr);
    virtual void initLayout();
    virtual ~CCur18();
};

// Not in the retail image (see CCur.cpp).
class CCur21 : public CBaseCur {
public:
    CCur21(nw4r::lyt::ArcResourceAccessor* = nullptr);
    ~CCur21();
    virtual void initLayout();
};

class CCur22 : public CBaseCur {
public:
    virtual ~CCur22();
    CCur22(nw4r::lyt::ArcResourceAccessor* = nullptr);
    virtual void initLayout();
    void HighlightPane(u8 index);
    void PlacePaneByIndex(const nw4r::math::VEC3* trans, u8 index);
    // The second argument is not used: the pane is always shown.
    void ShowPane(u8 index, u8 visible);
};

class CSubCur : public CBaseCur {
public:
    CSubCur(nw4r::lyt::ArcResourceAccessor* = nullptr);
    ~CSubCur();
    virtual void initLayout();
    void ShowTwoSubPanes(bool visible);
    bool BothSubPanesOn();
};
