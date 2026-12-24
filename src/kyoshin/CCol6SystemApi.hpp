#pragma once

// Battles for Colony 6, see CCol6System.cpp. All three names are name-guess.
void Col6_ClearInstances();
int Col6_IsBattleDue();   // the development points reach the next battle
void Col6_ReserveBattle(); // marks the battle as fought, CCol6CheckBat announces it
