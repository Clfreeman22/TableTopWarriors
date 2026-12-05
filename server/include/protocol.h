
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "room.h"

#define MAX_COMMAND_LENGTH 32
#define MAX_ARGUMENT_LENGTH 64
#define MAX_ARGUMENTS 4


// Available commands sent from the client to the server.
typedef enum
{
    CMD_UNKNOWN,
    CMD_CREATE_ROOM,
    CMD_JOIN_ROOM,
    CMD_LEAVE_ROOM,
    CMD_SELECT_TEAM,
    CMD_MOVE,
    CMD_ATTACK,
    CMD_END_TURN,
    CMD_GET_STATE,
    CMD_PING,
    CMD_QUIT
} CommandType;

typedef struct
{
    CommandType type;
    char arguments[MAX_ARGUMENTS][MAX_ARGUMENT_LENGTH];
    int argument_count;
} Command;

bool protocol_parse(const char *message, Command *command);
bool protocol_validate(const Command *command);
bool protocol_serialize_state(const Room *room, uint64_t session_id, char *buffer, size_t capacity);

#endif
