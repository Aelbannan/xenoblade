#pragma once

//List of forward declarations for commonly used classes.

//Core
class CView;
class CException;

//Device
class CFileHandle;

// File call mode passed to CFileHandle::call and CEventFile.
// Result of a file job, see CFileHandle::call. (The names of the members are guesses.)
enum CBM {
    CBM_0,
    CBM_DONE,
    CBM_2,
    CBM_FAILED,
    CBM_4,
    CBM_5
};
class CDeviceFileJob;

//Math
namespace ml {
    struct CPnt16;
    struct CRect16;
    struct CVec3;
    struct CVec4;
    struct CCol3;
    struct CCol4;
    struct CMat34;
} //namespace ml

//Scene
class CScn;
class CScnItemCamera;
class CScnNw4r;
class IScnRender;
class ICulling;

//Util
class CChildListNode;

//Work
class CEventFile;
class CProcess;
class CProc;
class CWorkThread;
