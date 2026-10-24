
#ifndef PATHFINDING_H
#define PATHFINDING_H

#include "game_state.h"

#define MAX_PATH_LENGTH (BOARD_WIDTH * BOARD_HEIGHT)

typedef struct
{
    Position positions[MAX_PATH_LENGTH];
    int length;
} BoardPath;

bool board_find_path(const GameState *game, Position start, Position destination, int max_distance);

void board_get_reachable_tiles( const GameState *game, Position start, int max_distance, bool reachable[BOARD_HEIGHT][BOARD_WIDTH]);

bool board_get_shortest_path(const GameState *game, Position start, Position destination, int max_distance, BoardPath *out_path);

#endif
