#pragma once

#include "monolib/device/CDeviceVICb.hpp"
#include "monolib/work/CWorkUtil.hpp"
#include "monolib/work/CWorkThread.hpp"
#include "monolib/util/CErrorWii.hpp"

namespace ml {
struct CVec3;
struct CRect16;
}
class CScnItemCamera;

//size: 0x1d0
// IErrorWii is an interface base, inherited privately: MWCC lists only public
// bases in the class's RTTI base list, and retail's list has no IErrorWii entry.
class CLibCri : public CWorkThread, public CDeviceVICb, IErrorWii {
public:
    CLibCri(const char* pName, CWorkThread* pParent);
    virtual ~CLibCri();

    // CWorkThread virtual overrides
    virtual void wkUpdate();
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();

    // CDeviceVICb virtual override
    virtual void viBeforeDrawDone();

    // IErrorWii virtual override
    virtual void errorWiiCB();

    static CLibCri* spInstance;
    static CLibCri* getInstance();

    static void handleAxCallback();
    static int dispatchFilePlayback(const char* filename, u32 allocHandle, int fileHandle);
    // Stream API: static forwarders to CLibCriStreamingPlay taking the stream
    // handle in r3 (callers spell them CLibCri::getInstance()->f(handle)).
    static bool isStreamActive(int id);
    static void stopStream(int id);
    static void stopAllStreams();
    static void setStreamPause(int id, int pause);
    static void fadeStreamVolume(int id, float volume, float fadeTime, int action);
    static float getStreamVolume(int id);
    static void setStreamVolume(int id, float volume);
    static void setStreamVolumeScale(int id, float scale);
    static int getStreamPosition(int id);
    static void setStreamPanVolume(int id, const ml::CVec3* pos, const CScnItemCamera* camera,
                                   float minDist, float maxDist, float minVolume);
    static int calcStreamBufferSize(int ch);
    static bool isStreamPaused(u32 id);
    static int startMovie(const char* filename, u32 allocHandle, u32 allocHandle2,
                          bool globalPause, bool waitFinish);
    static void stopMovie(int id);
    static void setMoviePause(u32 id, bool pause);
    static void clearMoviePause(int id);
    static bool isMovieGlobalPaused(int id);
    static bool isMoviePlaying(u32 id);
    static bool renderMovie(int id, const ml::CRect16& rect);
    static int getMovieWorkSize();

    static inline CLibCri* create(const char* pName, CWorkThread* pParent){
        CLibCri* lib = new (CWorkThreadSystem::getWorkMem()) CLibCri(pName, pParent);
        CWorkUtil::entryWork(lib, pParent, false);
        return lib;
    }

    //0x0: vtable
    //0x0-1c4: CWorkThread
    //0x1c4-1c8: CDeviceVICb
    //0x1c8-1cc: IErrorWii
    u32 unk1CC; //0x1cc
};
