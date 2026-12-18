#pragma once

namespace mpfsys {

// Abstract base of the mpfsys draw dispatchers (2 pure virtual dispatch slots).
class MPFDraw {
public:
    virtual void draw(void* data, void* list) = 0;
    virtual void drawPaired(void* data, void* list) = 0;
};

} // namespace mpfsys
