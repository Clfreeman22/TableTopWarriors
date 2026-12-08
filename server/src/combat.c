

#include "combat.h"

#include <stddef.h>
#include <stdlib.h>

// Check whether a tile contains a living character,
// excluding the attacker and target.
static bool character_blocks_tile(const GameState *game,
                                  int x,
                                  int y,
                                  const Character *attacker,
                                  const Character *target)
{
    for (int player = 0; player < MAX_PLAYERS; player++)
    {
        for (int slot = 0; slot < TEAM_SIZE; slot++)
        {
            const Character *character =
                &game->players[player].characters[slot];

            if (character == attacker || character == target)
                continue;

            if (character->selected && character->alive &&
                character->position.x == x &&
                character->position.y == y)
            {
                return true;
            }
        }
    }

    return false;
}

// Check line of sight along a straight row or column.
// Both walls and living characters block attacks.
static bool has_line_of_sight(const GameState *game,
                              const Character *attacker,
                              const Character *target)
{
    Position start = attacker->position;
    Position end = target->position;

    if (!board_in_bounds(start.x, start.y) ||
        !board_in_bounds(end.x, end.y))
        return false;

    // Attacks must be horizontal or vertical.
    if (start.x != end.x && start.y != end.y)
        return false;

    int step_x = (end.x > start.x) - (end.x < start.x);
    int step_y = (end.y > start.y) - (end.y < start.y);

    int x = start.x + step_x;
    int y = start.y + step_y;

    // Check intermediate tiles, excluding the target.
    while (x != end.x || y != end.y)
    {
        if (game->board[y][x] == TILE_WALL)
            return false;

        if (character_blocks_tile(game, x, y, attacker, target))
            return false;

        x += step_x;
        y += step_y;
    }

    return true;
}

// Return true when the opposing player has no living characters.
static bool opposing_team_defeated(const GameState *game,
                                   int opponent)
{
    for (int slot = 0; slot < TEAM_SIZE; slot++)
    {
        const Character *character =
            &game->players[opponent].characters[slot];

        if (character->selected && character->alive)
            return false;
    }

    return true;
}

bool game_basic_attack(GameState *game,
                       int attacker_player,
                       int attacker_slot,
                       int target_player,
                       int target_slot)
{
    // Validate the game.
    if (game == NULL || game->status != GAME_ACTIVE)
        return false;

    // Validate player indices.
    if (attacker_player < 0 || attacker_player >= MAX_PLAYERS ||
        target_player < 0 || target_player >= MAX_PLAYERS)
        return false;

    // Validate character slots.
    if (attacker_slot < 0 || attacker_slot >= TEAM_SIZE ||
        target_slot < 0 || target_slot >= TEAM_SIZE)
        return false;

    // Only the current player can attack.
    if (attacker_player != game->current_player)
        return false;

    // Players cannot attack their own team.
    if (attacker_player == target_player)
        return false;

    Character *attacker =
        &game->players[attacker_player].characters[attacker_slot];

    Character *target =
        &game->players[target_player].characters[target_slot];

    // Both characters must be selected and alive.
    if (!attacker->selected || !attacker->alive ||
        !target->selected || !target->alive)
        return false;

    // A character can attack only once per turn.
    if (attacker->has_attacked)
        return false;

    // Attacking costs 2 AP.
    if (game->action_points < BASIC_ATTACK_AP_COST)
        return false;

    // Validate character positions.
    if (!board_in_bounds(attacker->position.x,
                        attacker->position.y) ||
        !board_in_bounds(target->position.x,
                        target->position.y))
    {
        return false;
    }
    
    // Check Manhattan distance.
    int dx = abs(attacker->position.x - target->position.x);
    int dy = abs(attacker->position.y - target->position.y);
    int distance = dx + dy;

    if (distance == 0 || distance > attacker->attack_range)
        return false;

    // Check whether the attack is blocked.
    if (!has_line_of_sight(game, attacker, target))
        return false;

    // Calculate damage after armor reduction.
    int damage = attacker->attack_damage - target->armor;

    if (damage < 1)
        damage = 1;

    // Apply damage without allowing health below zero.
    if (damage >= target->health)
    {
        target->health = 0;
        target->alive = false;
    }
    else
    {
        target->health -= damage;
        if (target->armor > 0)
        {
            target->armor -= 1;
        }
    }

    // Record the attack and deduct AP.
    attacker->has_attacked = true;
    game->action_points -= BASIC_ATTACK_AP_COST;

    // Check whether the attack ended the match.
    if (opposing_team_defeated(game, target_player))
    {
        game->status = GAME_FINISHED;
        game->winner = attacker_player;
    }

    return true;
}
