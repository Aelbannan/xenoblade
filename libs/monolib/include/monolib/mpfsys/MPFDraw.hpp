#pragma once

namespace mpfsys {

// Base of the classes that draw one kind of map element. `data` says what an element looks like. `list` starts with
// the index of its first free word (MpfLayerDrawer::getMarkList).
class MPFDraw {
public:
    // The list holds element numbers.
    virtual void draw(void* data, void* list) = 0;
    // The list holds pairs of an element number and the alpha to draw it with.
    virtual void drawPaired(void* data, void* list) = 0;
};

} // namespace mpfsys
