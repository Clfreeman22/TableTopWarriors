
#include "combat.h"
#include "game_state.h"

#include <assert.h>
#include <stdio.h>

static void setup_combat_match(GameState *game)
{
    game_state_init(game);
    board_generate_map(game);

    assert(game_place_character(game, 0, 0, CHARACTER_ROCK));
    assert(game_place_character(game, 0, 1, CHARACTER_CLOUD));
    assert(game_place_character(game, 0, 2, CHARACTER_DODGEBALL));

    assert(game_place_character(game, 1, 0, CHARACTER_WYTHEGUY));
    assert(game_place_character(game, 1, 1, CHARACTER_ZOMBIE));
    assert(game_place_character(game, 1, 2, CHARACTER_ROCK));

    assert(game_start_match(game, 0));
}

static void test_basic_attack(void)
{
    GameState game;
    setup_combat_match(&game);

    Character *attacker = &game.players[0].characters[0];
    Character *target = &game.players[1].characters[0];

    attacker->position = (Position){5, 2};
    target->position = (Position){6, 2};

    int initial_health = target->health;
    int initial_armor = target->armor;
    int initial_ap = game.action_points;

    // Calculate expected damage BEFORE the attack.
    int expected_damage = attacker->attack_damage - initial_armor;

    if (expected_damage < 1)
        expected_damage = 1;

    assert(game_basic_attack(&game, 0, 0, 1, 0));

    assert(target->health == initial_health - expected_damage);
    assert(target->armor == (initial_armor > 0 ? initial_armor - 1 : 0));

    assert(game.action_points == initial_ap - BASIC_ATTACK_AP_COST);
    assert(attacker->has_attacked);

    // Cannot attack twice in the same turn.
    assert(!game_basic_attack(&game, 0, 0, 1, 0));

    printf("test_basic_attack passed\n");
}


static void test_invalid_attacks(void)
{
    GameState game;
    setup_combat_match(&game);

    Character *attacker = &game.players[0].characters[0];
    Character *target = &game.players[1].characters[0];

    attacker->position = (Position){5, 2};
    target->position = (Position){6, 2};

    int initial_health = target->health;
    int initial_armor = target->armor;
    int initial_ap = game.action_points;

    // Invalid player or character indices.
    assert(!game_basic_attack(&game, -1, 0, 1, 0));
    assert(!game_basic_attack(&game, 0, -1, 1, 0));
    assert(!game_basic_attack(&game, 0, 0, 2, 0));
    assert(!game_basic_attack(&game, 0, 0, 1, TEAM_SIZE));

    // Cannot attack during the opponent's turn.
    assert(!game_basic_attack(&game, 1, 0, 0, 0));

    // Cannot attack a teammate.
    assert(!game_basic_attack(&game, 0, 0, 0, 1));

    // Insufficient AP.
    game.action_points = 1;
    assert(!game_basic_attack(&game, 0, 0, 1, 0));
    game.action_points = initial_ap;

    // Target outside attack range.
    target->position = (Position){10, 2};
    assert(!game_basic_attack(&game, 0, 0, 1, 0));

    // Diagonal attacks are not allowed.
    target->position = (Position){6, 3};
    assert(!game_basic_attack(&game, 0, 0, 1, 0));

    // Walls block attacks.
    target->position = (Position){7, 2};
    game.board[2][6] = TILE_WALL;
    assert(!game_basic_attack(&game, 0, 0, 1, 0));
    game.board[2][6] = TILE_EMPTY;

    // Living characters block attacks.
    Character *blocker = &game.players[0].characters[1];
    blocker->position = (Position){6, 2};
    assert(!game_basic_attack(&game, 0, 0, 1, 0));

    // Failed attacks must not change the game state.
    assert(target->health == initial_health);
    assert(target->armor == initial_armor);
    assert(game.action_points == initial_ap);
    assert(!attacker->has_attacked);

    printf("test_invalid_attacks passed\n");
}


static void test_combat_victory(void)
{
    GameState game;
    setup_combat_match(&game);

    Character *attacker = &game.players[0].characters[0];
    Character *target = &game.players[1].characters[0];

    attacker->position = (Position){5, 2};
    target->position = (Position){6, 2};

    // Simulate two already defeated opponents.
    game.players[1].characters[1].health = 0;
    game.players[1].characters[1].alive = false;

    game.players[1].characters[2].health = 0;
    game.players[1].characters[2].alive = false;

    // The final opponent is one hit from defeat.
    target->health = 1;

    assert(game_basic_attack(&game, 0, 0, 1, 0));

    assert(target->health == 0);
    assert(!target->alive);

    assert(game.status == GAME_FINISHED);
    assert(game.winner == 0);

    // No more attacks after the match ends.
    assert(!game_basic_attack(&game, 0, 1, 1, 0));

    printf("test_combat_victory passed\n");
}

static void test_attack_reset(void)
{
    GameState game;
    setup_combat_match(&game);

    Character *attacker = &game.players[0].characters[0];
    Character *target = &game.players[1].characters[0];

    attacker->position = (Position){5, 2};
    target->position = (Position){6, 2};

    // Player 0 attacks.
    assert(game_basic_attack(&game, 0, 0, 1, 0));
    assert(attacker->has_attacked);
    assert(game.action_points == 4);

    // Cannot attack again during the same turn.
    assert(!game_basic_attack(&game, 0, 0, 1, 0));

    // Player 0 ends their turn.
    assert(game_end_turn(&game));
    assert(game.current_player == 1);

    // Player 1 ends their turn.
    assert(game_end_turn(&game));
    assert(game.current_player == 0);

    // Player 0 can attack again.
    assert(!attacker->has_attacked);
    assert(game.action_points == ACTION_POINTS_PER_TURN);

    assert(game_basic_attack(&game, 0, 0, 1, 0));
    assert(attacker->has_attacked);

    printf("test_attack_reset passed\n");
}

int main(void)
{
    test_basic_attack();
    test_invalid_attacks();
    test_combat_victory();
    test_attack_reset();

    printf("All combat tests passed!\n");
    return 0;
}
