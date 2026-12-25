#pragma once

#include <types.h>
#include "monolib/monolib_types.hpp"
#include "monolib/core/CProc.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/work/CWorkUtil.hpp"
#include "monolib/math.hpp"

//Forward declarations
namespace {
    class CDesktopBackGround;
    class CDesktopException;
};

class CDesktop : public CProc {
public:
    // Struct for a "desktop icon", which defines a function to be run through CDesktop.
    struct DESKTOP_ICON_DEF {
        const char* mName;
        void (*startFunc)();
        u32 unk8;
        u32 unkC;
    };

    CDesktop(const char* pName, CWorkThread* pParent);
    virtual ~CDesktop();
    virtual void wkUpdate();
    virtual void wkRender();
    virtual void wkRenderAfter();
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();
    virtual bool OnFileEvent(CEventFile* pFile);
    virtual bool WorkEvent3(CEventScript* pEvent);

    DECL_WORKTHREAD_CREATE(CDesktop);

    static CDesktop* getInstance();
    static CView* getView();
    static CDesktopException* getException();
    static void entryTable(DESKTOP_ICON_DEF* pIcon, bool state);
    static void setAppException(int enable);
    // First attached view whose work thread is a CProc with a root (or null).
    static CProc* getCurrentProc();

    //0x0-1EC: CProc
    //0x0: vtable
    ml::CCol4 mFrameColor; //0x1EC default colour of view frames
    CView* mView; //0x1FC

private:
    static const int MAX_CHILD = 128;

    static const char* scViewName;
    static CDesktop* spInstance;
    static DESKTOP_ICON_DEF* spIcon;
    static bool sIconInitialized;
};

typedef CDesktop::DESKTOP_ICON_DEF DesktopIcon;

namespace {
    class CDesktopBackGround : public CProc {
    public:
        friend class ::CDesktop;

        CDesktopBackGround(const char* pName, CWorkThread* pParent) : CProc(pName, pParent, MAX_CHILD) {
            spInstance = this;
        }
        virtual ~CDesktopBackGround();

        DECL_WORKTHREAD_CREATE(CDesktopBackGround);

        virtual bool wkStandbyLogout(){
            return hasChild(this) ? false : CProc::wkStandbyLogout();
        }

    private:
        u32 unk1EC;

        static const int MAX_CHILD = 8;

        static CDesktopBackGround* spInstance;
    };

    class CDesktopException : public CProc {
    public:
        friend class ::CDesktop;

        CDesktopException(const char* pName, CWorkThread* pParent) : CProc(pName, pParent, MAX_CHILD) {
            spInstance = this;
        }
        virtual ~CDesktopException();

        DECL_WORKTHREAD_CREATE(CDesktopException);

        virtual bool wkStandbyLogout(){
            return hasChild(this) ? false : CProc::wkStandbyLogout();
        }

    private:
        u32 unk1EC;

        static const int MAX_CHILD = 64;

        static CDesktopException* spInstance;
    };
}; //namespace

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)

