
#include "protocol.h"
#include <string.h>
#include <stddef.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>

bool protocol_validate(const Command *command);
bool protocol_parse(const char *message, Command *command);
static bool protocol_read_token(const char **cursor, char *destination, size_t capacity);
static CommandType protocol_get_command_type(const char *name);
static bool protocol_append(char *buffer, size_t capacity, size_t *offset, const char *format, ...);
bool protocol_serialize_state(const Room *room, uint64_t session_id, char *buffer, size_t capacity);

static CommandType protocol_get_command_type(const char *name)
{
    if (strcmp(name, "CREATE_ROOM") == 0)
        return CMD_CREATE_ROOM;

    if (strcmp(name, "JOIN_ROOM") == 0)
        return CMD_JOIN_ROOM;

    if (strcmp(name, "LEAVE_ROOM") == 0)
        return CMD_LEAVE_ROOM;

    if (strcmp(name, "SELECT_TEAM") == 0)
        return CMD_SELECT_TEAM;

    if (strcmp(name, "MOVE") == 0)
        return CMD_MOVE;

    if (strcmp(name, "ATTACK") == 0)
        return CMD_ATTACK;

    if (strcmp(name, "END_TURN") == 0)
        return CMD_END_TURN;

    if (strcmp(name, "GET_STATE") == 0)
        return CMD_GET_STATE;

    if (strcmp(name, "PING") == 0)
        return CMD_PING;

    if (strcmp(name, "QUIT") == 0)
        return CMD_QUIT;

    return CMD_UNKNOWN;
}

static bool protocol_read_token(const char **cursor, char *destination, size_t capacity)
{
    const char *p = *cursor;
    size_t length = 0;

    // Skip leading whitespace.
    while (isspace((unsigned char)*p))
        p++;

    // Read the next token. 
    while (*p != '\0' && !isspace((unsigned char)*p))
    {
        if (length >= capacity - 1)
            return false;

        destination[length++] = *p;
        p++;
    }

    destination[length] = '\0';
    *cursor = p;

    return length > 0;
}

bool protocol_parse(const char *message, Command *command)
{
    if (message == NULL || command == NULL)
        return false;

    memset(command, 0, sizeof(Command));

    char command_name[MAX_COMMAND_LENGTH];
    const char *cursor = message;

    // Read the command name.
    if (!protocol_read_token(&cursor,
                             command_name,
                             sizeof(command_name)))
    {
        return false;
    }

    // Convert the command name into an enum.
    command->type = protocol_get_command_type(command_name);

    if (command->type == CMD_UNKNOWN)
        return false;

    // Read the command arguments.
    while (*cursor != '\0')
    {
        // Skip whitespace between arguments.
        while (isspace((unsigned char)*cursor))
            cursor++;

        if (*cursor == '\0')
            break;

        // Reject too many arguments.
        if (command->argument_count >= MAX_ARGUMENTS)
            return false;

        if (!protocol_read_token(
                &cursor,
                command->arguments[command->argument_count],
                MAX_ARGUMENT_LENGTH))
        {
            return false;
        }

        command->argument_count++;
    }

    return true;
}

static bool protocol_validate_room_code(const char *code)
{
    if (code == NULL || strlen(code) != ROOM_CODE_LENGTH)
        return false;

    for (size_t i = 0; i < ROOM_CODE_LENGTH; i++)
    {
        char c = code[i];

        if (!((c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9')))
        {
            return false;
        }
    }

    return true;
}

// Validates the number of arguments for each command type.
// Returns true if the command is valid, false otherwise.
bool protocol_validate(const Command *command)
{
    if (command == NULL)
        return false;


    switch (command->type)
    {
        case CMD_CREATE_ROOM:
        case CMD_LEAVE_ROOM:
        case CMD_END_TURN:
        case CMD_GET_STATE:
        case CMD_PING:
        case CMD_QUIT:
            return command->argument_count == 0;

        case CMD_JOIN_ROOM:
            return command->argument_count == 1 && protocol_validate_room_code(command->arguments[0]);

        case CMD_ATTACK:
            return command->argument_count == 2;

        case CMD_SELECT_TEAM:
        case CMD_MOVE:
            return command->argument_count == 3;

        case CMD_UNKNOWN:
        default:
            return false;
    }
}

// "..." will allow additional arguments to be passed into protocol_append.
static bool protocol_append(char *buffer, size_t capacity, size_t *offset, const char *format, ...)
{
    if (buffer == NULL || offset == NULL ||
        format == NULL || *offset >= capacity)
    {
        return false;
    }

    va_list args;

    va_start(args, format);

    int written = vsnprintf(
        buffer + *offset,
        capacity - *offset,
        format,
        args
    );

    va_end(args);

    if (written < 0 ||
        (size_t)written >= capacity - *offset)
    {
        return false;
    }

    *offset += (size_t)written;

    return true;
}


bool protocol_serialize_state(const Room *room, uint64_t session_id, char *buffer, size_t capacity)
{
    if (room == NULL || session_id == 0 ||
        buffer == NULL || capacity == 0)
    {
        return false;
    }

    buffer[0] = '\0';

    // Identify the requesting player.
    int player_index = room_get_player_index(room, session_id);

    if (player_index < 0 || player_index >= MAX_PLAYERS)
    {
        return false;
    }

    const GameState *game = &room->game;
    size_t offset = 0;

    // Serialize room and match information.
    if (!protocol_append(
            buffer, capacity, &offset,
            "STATE_BEGIN\n"
            "ROOM %s\n"
            "ROOM_STATUS %d\n"
            "GAME_STATUS %d\n"
            "YOUR_PLAYER %d\n"
            "CURRENT_PLAYER %d\n"
            "ACTION_POINTS %d\n"
            "WINNER %d\n",
            room->code,
            room->status,
            game->status,
            player_index,
            game->current_player,
            game->action_points,
            game->winner))
    {
        return false;
    }

    // Serialize team readiness.
    for (int player = 0; player < MAX_PLAYERS; player++)
    {
        bool ready = true;

        for (int slot = 0; slot < TEAM_SIZE; slot++)
        {
            if (!game->players[player].characters[slot].selected)
            {
                ready = false;
                break;
            }
        }

        if (!protocol_append(
                buffer, capacity, &offset,
                "TEAM_READY %d %d\n",
                player, ready))
        {
            return false;
        }
    }

    // Serialize board dimensions.
    if (!protocol_append(
            buffer, capacity, &offset,
            "BOARD %d %d\n",
            BOARD_WIDTH, BOARD_HEIGHT))
    {
        return false;
    }

    // Serialize board tiles.
    for (int y = 0; y < BOARD_HEIGHT; y++)
    {
        for (int x = 0; x < BOARD_WIDTH; x++)
        {
            if (!protocol_append(
                    buffer, capacity, &offset,
                    "%d", game->board[y][x]))
            {
                return false;
            }
        }

        if (!protocol_append(
                buffer, capacity, &offset, "\n"))
        {
            return false;
        }
    }

    // Serialize selected characters.
    for (int player = 0; player < MAX_PLAYERS; player++)
    {
        for (int slot = 0; slot < TEAM_SIZE; slot++)
        {
            const Character *character =
                &game->players[player].characters[slot];

            if (!character->selected)
            {
                continue;
            }

            if (!protocol_append(
                    buffer, capacity, &offset,
                    "CHARACTER %d %d %d %d %d "
                    "%d %d %d %d %d %d %d %d %d %d\n",
                    player,
                    slot,
                    character->type,
                    character->position.x,
                    character->position.y,
                    character->health,
                    character->max_health,
                    character->armor,
                    character->movement_range,
                    character->attack_range,
                    character->attack_damage,
                    character->selected,
                    character->alive,
                    character->has_moved,
                    character->has_attacked))
            {
                return false;
            }
        }
    }

    // Mark the end of the response.
    return protocol_append(
        buffer, capacity, &offset, "STATE_END\n");
}
