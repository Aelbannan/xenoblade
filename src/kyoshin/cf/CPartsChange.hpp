#pragma once

#include <types.h>

class CScnItemModel;

namespace cf {

// Model with exchangeable parts: the node "_pppNN" is part NN, and as a rule one of them is shown.
class CPartsChange {
public:
    enum { PART_COUNT = 32 };

    CPartsChange();
    virtual ~CPartsChange();
    void setModel(u8 isMultiple, CScnItemModel* model);
    // Shows the first part when none is shown, otherwise hides all but the first shown one.
    void showDefaultPart();
    void hideParts(); // name-guess
    void setPartVisible(u32 part, int isVisible);

    /* 0x04 */ u8 mIsMultiple;  // any number of parts may be shown
    /* 0x08 */ CScnItemModel* mModel;
    /* 0x0C */ u8 mNodes[PART_COUNT]; // node of each part, 0xFF for none
    /* 0x2C */ u8 mHasParts;
};

} // namespace cf
