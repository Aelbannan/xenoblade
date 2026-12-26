#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"

namespace cf {

// Voice thread for the lines when the player gives the party an order, and the answers.
class CVS_THREAD_ORDER : public CVS_THREAD {
public:
    // name-guess
    enum Order {
        ORDER_ATTACK,
        ORDER_CANCEL,
        ORDER_RETURN
    };

    CVS_THREAD_ORDER(int order) : mOrder(order) {}

    static CVS_THREAD_ORDER* create(int order);

    virtual int GetPriority();

    // The steps, values of mState. name-guess
    void speak();
    void answer();
    void waitEnd();

    int mOrder;  // 0x20 an Order
};

} // namespace cf
