#ifndef NW4R_G3D_RES_RES_FILE_AC_H
#define NW4R_G3D_RES_RES_FILE_AC_H
// ResFile accessors (debug "_ac" header). Included at the end of g3d_resfile.h. Game
// code builds without NDEBUG, so the checks are live there and report this
// file name and the line of the resource macro: retail 60 (0x3C).

namespace nw4r {
namespace g3d {

class ResFile : public ResCommon<ResFileData> {
public:
















































    NW4R_G3D_RESOURCE_FUNC_DEF_AC(ResFile, 0x1f); // lower case as in retail's message

    void Init();
    void Terminate();
    bool CheckRevision() const;
    void DCStore(bool sync);

    bool Bind(const ResFile file);
    void Release();

    bool Bind() {
        return Bind(*this);
    }

    ResMdl GetResMdl(const char* pName) const;
    ResMdl GetResMdl(const char* pName, u32 len) const;
    ResMdl GetResMdl(const ResName name) const;
    ResMdl GetResMdl(int idx) const;
    ResMdl GetResMdl(u32 idx) const;

    ResPltt GetResPltt(const char* pName) const;
    ResPltt GetResPltt(const char* pName, u32 len) const;
    ResPltt GetResPltt(const ResName name) const;
    ResPltt GetResPltt(int idx) const;
    ResPltt GetResPltt(u32 idx) const;

    ResTex GetResTex(const char* pName) const;
    ResTex GetResTex(const char* pName, u32 len) const;
    ResTex GetResTex(const ResName name) const;
    ResTex GetResTex(int idx) const;
    ResTex GetResTex(u32 idx) const;

    ResAnmChr GetResAnmChr(const char* pName) const;
    ResAnmChr GetResAnmChr(const char* pName, u32 len) const;
    ResAnmChr GetResAnmChr(const ResName name) const;
    ResAnmChr GetResAnmChr(int idx) const;
    ResAnmChr GetResAnmChr(u32 idx) const;

    ResAnmVis GetResAnmVis(const char* pName) const;
    ResAnmVis GetResAnmVis(const char* pName, u32 len) const;
    ResAnmVis GetResAnmVis(const ResName name) const;
    ResAnmVis GetResAnmVis(int idx) const;
    ResAnmVis GetResAnmVis(u32 idx) const;

    ResAnmClr GetResAnmClr(const char* pName) const;
    ResAnmClr GetResAnmClr(const char* pName, u32 len) const;
    ResAnmClr GetResAnmClr(const ResName name) const;
    ResAnmClr GetResAnmClr(int idx) const;
    ResAnmClr GetResAnmClr(u32 idx) const;

    ResAnmTexPat GetResAnmTexPat(const char* pName) const;
    ResAnmTexPat GetResAnmTexPat(const char* pName, u32 len) const;
    ResAnmTexPat GetResAnmTexPat(const ResName name) const;
    ResAnmTexPat GetResAnmTexPat(int idx) const;
    ResAnmTexPat GetResAnmTexPat(u32 idx) const;

    ResAnmTexSrt GetResAnmTexSrt(const char* pName) const;
    ResAnmTexSrt GetResAnmTexSrt(const char* pName, u32 len) const;
    ResAnmTexSrt GetResAnmTexSrt(const ResName name) const;
    ResAnmTexSrt GetResAnmTexSrt(int idx) const;
    ResAnmTexSrt GetResAnmTexSrt(u32 idx) const;

    ResAnmShp GetResAnmShp(const char* pName) const;
    ResAnmShp GetResAnmShp(const char* pName, u32 len) const;
    ResAnmShp GetResAnmShp(const ResName name) const;
    ResAnmShp GetResAnmShp(int idx) const;
    ResAnmShp GetResAnmShp(u32 idx) const;

    ResAnmScn GetResAnmScn(const char* pName) const;
    ResAnmScn GetResAnmScn(const char* pName, u32 len) const;
    ResAnmScn GetResAnmScn(const ResName name) const;
    ResAnmScn GetResAnmScn(int idx) const;
    ResAnmScn GetResAnmScn(u32 idx) const;

    void* GetExternalData(const char* pName) const;
    void* GetExternalData(const char* pName, u32 len) const;
    void* GetExternalData(const ResName name) const;
    void* GetExternalData(int idx) const;
    void* GetExternalData(u32 idx) const;

    u32 GetResMdlNumEntries() const;
    u32 GetResPlttNumEntries() const;
    u32 GetResTexNumEntries() const;
    u32 GetResAnmChrNumEntries() const;
    u32 GetResAnmVisNumEntries() const;
    u32 GetResAnmClrNumEntries() const;
    u32 GetResAnmTexPatNumEntries() const;
    u32 GetResAnmTexSrtNumEntries() const;
    u32 GetResAnmShpNumEntries() const;
    u32 GetResAnmScnNumEntries() const;
    u32 GetExternalDataNumEntries() const;

    bool HasResMdl() const;
    bool HasResPltt() const;
    bool HasResTex() const;
    bool HasResAnmChr() const;
    bool HasResAnmClr() const;
    bool HasResAnmTexPat() const;
    bool HasResAnmTexSrt() const;
    bool HasResAnmShp() const;
    bool HasResAnmScn() const;
    bool HasExternalData() const;
};

} // namespace g3d
} // namespace nw4r

#endif
