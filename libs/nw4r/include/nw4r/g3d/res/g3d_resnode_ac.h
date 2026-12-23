#ifndef NW4R_G3D_RES_RES_NODE_AC_H
#define NW4R_G3D_RES_RES_NODE_AC_H
// ResNode accessors (debug "_ac" header). Included at the end of
// g3d_resnode.h. Game code builds without NDEBUG, so the assertions below are
// live there and report this file name and their line; retail places the
// resource macro on line 44, GetID's check on line 56 and GetMtxID's check
// on line 83, so the line layout below is kept to those numbers.

namespace nw4r {
namespace g3d {

class ResNode : public ResCommon<ResNodeData>, public ResNodeDataTypedef {
public:






























    NW4R_G3D_RESOURCE_FUNC_DEF_AC(ResNode, 0x3);

    void PatchChrAnmResult(ChrAnmResult* pResult) const;
    void CalcChrAnmResult(ChrAnmResult* pResult) const;

    u32 GetID() const {






        NW4R_ASSERT(IsValid());
        if (IsValid()) {
            return ptr()->id;
        }

        return 0;
    }

    ResName GetResName() const {
        const ResNodeData& r = ref();

        if (r.name != 0) {
            return NW4R_G3D_OFS_TO_RESNAME(&r, r.name);
        }

        return ResName(NULL);
    }

    u32 GetMtxID() const {








        NW4R_ASSERT(IsValid());
        if (IsValid()) {
            return ptr()->mtxID;
        }

        return 0;
    }

    const char* GetName() const {
        return ofs_to_ptr<char>(ref().name);
    }

    bool IsVisible() const {
        if (IsValid()) {
            return ptr()->flags & ResNodeData::FLAG_VISIBLE;
        }

        return false;
    }

    void SetVisibility(bool visible) {
        if (!IsValid()) {
            return;
        }

        if (visible) {
            ptr()->flags |= ResNodeData::FLAG_VISIBLE;
        } else {
            ptr()->flags &= ~ResNodeData::FLAG_VISIBLE;
        }
    }

    Billboard GetBillboardMode() const {
        if (IsValid()) {
            return ptr()->bbmode;
        }

        return BILLBOARD_OFF;
    }

    const math::_VEC3& GetTranslate() const {
        return ref().translate;
    }

    const math::_VEC3& GetScale() const {
        return ref().scale;
    }

    const math::_VEC3& GetRotate() const {
        return ref().rot;
    }

    ResNode GetParentNode() {
        return ofs_to_obj<ResNode>(ref().toParentNode);
    }
    ResNode GetParentNode() const {
        return ofs_to_obj<ResNode>(ref().toParentNode);
    }

    ResNode GetChildNode() {
        return ofs_to_obj<ResNode>(ref().toChildNode);
    }
    ResNode GetChildNode() const {
        return ofs_to_obj<ResNode>(ref().toChildNode);
    }

    ResNode GetNextSibling() {
        return ofs_to_obj<ResNode>(ref().toNextSibling);
    }
    ResNode GetNextSibling() const {
        return ofs_to_obj<ResNode>(ref().toNextSibling);
    }

    ResNode GetPrevSibling() {
        return ofs_to_obj<ResNode>(ref().toPrevSibling);
    }
    ResNode GetPrevSibling() const {
        return ofs_to_obj<ResNode>(ref().toPrevSibling);
    }

    ResUserData GetResUserData();

    void EndEdit() {}
};

} // namespace g3d
} // namespace nw4r

#endif
