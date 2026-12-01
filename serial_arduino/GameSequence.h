#ifndef GAMESEQUENCE_H
#define GAMESEQUENCE_H

#include <Arduino.h>
#include "InputController.h"


void black2_title_sequence();
void black2_encounter_sequence();
void platinum_title_sequence();
void platinumStarterSequence();
void frlg_title_sequence();
void frlgStarterSequence();
void encounter_giratina();
void diamond_title_sequence();
void enter_cavern();

void hgss_title_sequence();
extern bool isOnBike;
void toggle_bike(unsigned int duration = 200);
void confirm_and_fix_bike_state();
void roamer_cutscene();
void use_escape_rope();
void bike_to_route();
void use_repel_hgss();
void roamer_setup_sequence();
void route_reset_walk();
void knock_out_raikou();
void knock_out_entei();
void return_from_lost();

#endif
