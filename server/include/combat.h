
#ifndef COMBAT_H
#define COMBAT_H

#include "game_state.h"

#define BASIC_ATTACK_AP_COST 2

bool game_basic_attack(GameState *game,
                       int attacker_player,
                       int attacker_slot,
                       int target_player,
                       int target_slot);

#endif
