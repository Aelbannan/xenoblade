#pragma once

#include <types.h>

namespace nw4r {
namespace lyt {
class ArcResourceAccessor;
} // namespace lyt
namespace ut {
class PackedFont;
} // namespace ut
} // namespace nw4r

// The layout archive and the three packed fonts of the CUICfManager, for the
// units that need nothing else from it. All return null while there is no
// manager. The fonts are battle_font01 to 03.brfna of the archive.
nw4r::ut::PackedFont* getBattleFont01();
nw4r::ut::PackedFont* getBattleFont02();
nw4r::ut::PackedFont* getBattleFont03();
nw4r::lyt::ArcResourceAccessor* CUICfManager_getArcResourceAccessor();
