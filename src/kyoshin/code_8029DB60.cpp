// Built for speed, unlike CTutorial.cpp before it and CMenuOption.cpp after it, so it is a file of its own.

#include "kyoshin/CTutorial.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"

// Marks every tutorial as shown or not, and quest 80 as finished or not started.
void CTutorial::setAllShown(bool enable) {
    for (s16 i = FLAG_TUTORIAL + 1; i < FLAG_TUTORIAL_READ; i++) {
        setGameFlag(i, enable);
    }
    setGameFlag(FLAG_QUEST + 80, enable ? QUEST_STATE_FINISHED_A : 0);
}
