#ifndef NW4R_G3D_RES_RES_TEX_AC_H
#define NW4R_G3D_RES_RES_TEX_AC_H
// ResTex accessors (debug "_ac" header). Included at the end of g3d_restex.h. Game
// code builds without NDEBUG, so the checks are live there and report this
// file name and the line of the resource macro: retail 38 (0x26).

namespace nw4r {
namespace g3d {

class ResTex : public ResCommon<ResTexData> {
public:
    static const u32 SIGNATURE = FOURCC('T', 'E', 'X', '0');
    static const int REVISION = 1;

public:






















    NW4R_G3D_RESOURCE_FUNC_DEF_AC(ResTex, 0x1f);

    void Init();

    u32 GetRevision() const {
        return ref().revision;
    }

    bool CheckRevision() const;

    ResFile GetParent();

    bool GetTexObjParam(void** ppTexData, u16* pWidth, u16* pHeight,
                        GXTexFmt* pFormat, f32* pMinLod, f32* pMaxLod,
                        GXBool* pMipMap) const;

    bool GetTexObjCIParam(void** ppTexData, u16* pWidth, u16* pHeight,
                          GXCITexFmt* pFormatCI, f32* pMinLod, f32* pMaxLod,
                          GXBool* pMipMap) const;

    bool IsCIFmt() const {
        return ref().flag & ResTexData::FLAG_CIFMT;
    }

    const char* GetName() const {
        return ofs_to_ptr<char>(ref().name);
    }

    u16 GetWidth() const {
        return ref().width;
    }
    u16 GetHeight() const {
        return ref().height;
    }

    const void* GetTexData() const {
        return ofs_to_ptr<void>(ref().toTexData);
    }
};

} // namespace g3d
} // namespace nw4r

#endif
