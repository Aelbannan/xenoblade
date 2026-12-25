#pragma once

// States of the two target cursors, CPcSelectCursor and CPcSelectCursor01 (name-guess).
enum PcCursorState {
    PC_CURSOR_CLOSED = 0,
    PC_CURSOR_OPENING = 1,
    PC_CURSOR_OPEN = 2,
    PC_CURSOR_CLOSING = 3,
    PC_CURSOR_DECIDED = 4
};
