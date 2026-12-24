#pragma once

// Battles for Colony 6, see CCol6System.cpp. All three names are name-guess.
void Col6_ClearInstances();
int Col6_IsBattleDue();   // the development points reach the next battle
void Col6_ReserveBattle(); // marks the battle as fought, CCol6CheckBat announces it

// The state of the colony in the shared values of CtrlRemote (name-guess).
enum Col6SharedValue {
    COL6_POINTS = 0x7FC,      // development points
    COL6_PEOPLE = 0x7FD,      // room for people
    COL6_LEVEL = 0x7FE,       // levels of the four categories
    COL6_TOTAL_LEVEL = 0x802, // level that every category has reached
    COL6_BATTLE = 0x804       // state of the five battles: 0 not yet, 1 due, 2 won
};
