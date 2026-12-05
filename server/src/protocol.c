
#include "protocol.h"
#include <string.h>
#include <stddef.h>
#include <ctype.h>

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
            return command->argument_count == 1;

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
