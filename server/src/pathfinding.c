#include "pathfinding.h"

#include <stddef.h>

static bool board_is_occupied(const GameState *game, int x, int y)
{
    for (int player = 0; player < MAX_PLAYERS; player++)
    {
        for (int slot = 0; slot < TEAM_SIZE; slot++)
        {
            const Character *character =
                &game->players[player].characters[slot];

            if (character->selected &&
                character->alive &&
                character->position.x == x &&
                character->position.y == y)
            {
                return true;
            }
        }
    }

    return false;
}

static void board_bfs(const GameState *game, Position start, int max_distance, int distance[BOARD_HEIGHT][BOARD_WIDTH])
{
    // Initialize all distances to -1 (unreachable).
    for (int y = 0; y < BOARD_HEIGHT; y++)
    {
        for (int x = 0; x < BOARD_WIDTH; x++)
        {
            distance[y][x] = -1;
        }
    }

    // Validate the inputs.
    if (game == NULL ||
        max_distance < 0 ||
        !board_in_bounds(start.x, start.y))
    {
        return;
    }

    if (game->board[start.y][start.x] == TILE_WALL)
    {
        return;
    }

    Position queue[BOARD_WIDTH * BOARD_HEIGHT];

    int front = 0;
    int back = 0;

    distance[start.y][start.x] = 0;
    queue[back++] = start;

    const int dx[4] = {0, 1, 0, -1};
    const int dy[4] = {-1, 0, 1, 0};

    while (front < back)
    {
        Position current = queue[front++];

        int current_distance = distance[current.y][current.x];

        if (current_distance >= max_distance)
        {
            continue;
        }

        for (int direction = 0; direction < 4; direction++)
        {
            int next_x = current.x + dx[direction];
            int next_y = current.y + dy[direction];

            if (!board_in_bounds(next_x, next_y))
            {
                continue;
            }

            if (distance[next_y][next_x] != -1)
            {
                continue;
            }

            if (game->board[next_y][next_x] == TILE_WALL ||
                board_is_occupied(game, next_x, next_y))
            {
                continue;
            }

            distance[next_y][next_x] = current_distance + 1;

            queue[back++] = (Position){next_x, next_y};
        }
    }
}

bool board_get_shortest_path(const GameState *game, Position start, Position destination, int max_distance, BoardPath *out_path)
{
    if (out_path == NULL)
    {
        return false;
    }

    out_path->length = 0;

    if (!board_in_bounds(destination.x, destination.y))
    {
        return false;
    }

    int distance[BOARD_HEIGHT][BOARD_WIDTH];

    board_bfs(game, start, max_distance, distance);

    // Destination cannot be reached.
    if (distance[destination.y][destination.x] == -1)
    {
        return false;
    }

    // Work backward from destination to start.
    Position current = destination;

    const int dx[4] = {0, 1, 0, -1};
    const int dy[4] = {-1, 0, 1, 0};

    while (true)
    {
        out_path->positions[out_path->length++] = current;

        if (current.x == start.x && current.y == start.y)
        {
            break;
        }

        int current_distance = distance[current.y][current.x];
        bool found_previous = false;

        for (int direction = 0; direction < 4; direction++)
        {
            int previous_x = current.x + dx[direction];
            int previous_y = current.y + dy[direction];

            if (!board_in_bounds(previous_x, previous_y))
            {
                continue;
            }

            if (distance[previous_y][previous_x] == current_distance - 1)
            {
                current = (Position){previous_x, previous_y};
                found_previous = true;
                break;
            }
        }

        if (!found_previous)
        {
            out_path->length = 0;
            return false;
        }
    }

    // Reverse the path so it runs from start to destination.
    for (int i = 0; i < out_path->length / 2; i++)
    {
        int opposite = out_path->length - 1 - i;

        Position temp = out_path->positions[i];
        out_path->positions[i] = out_path->positions[opposite];
        out_path->positions[opposite] = temp;
    }

    return true;
}

bool board_find_path(const GameState *game, Position start, Position destination, int max_distance)
{
    if (!board_in_bounds(destination.x, destination.y))
    {
        return false;
    }

    int distance[BOARD_HEIGHT][BOARD_WIDTH];

    board_bfs(game, start, max_distance, distance);

    return distance[destination.y][destination.x] != -1;
}

void board_get_reachable_tiles(const GameState *game, Position start, int max_distance, bool reachable[BOARD_HEIGHT][BOARD_WIDTH])
{
    if (reachable == NULL)
    {
        return;
    }

    int distance[BOARD_HEIGHT][BOARD_WIDTH];

    board_bfs(game, start, max_distance, distance);

    for (int y = 0; y < BOARD_HEIGHT; y++)
    {
        for (int x = 0; x < BOARD_WIDTH; x++)
        {
            reachable[y][x] = (distance[y][x] != -1);
        }
    }
}

