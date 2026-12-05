
#include "protocol.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_simple_commands(void)
{
    Command command;

    assert(protocol_parse("PING\n", &command));
    assert(command.type == CMD_PING);
    assert(command.argument_count == 0);
    assert(protocol_validate(&command));

    assert(protocol_parse("QUIT\n", &command));
    assert(command.type == CMD_QUIT);
    assert(protocol_validate(&command));

    assert(protocol_parse("CREATE_ROOM\n", &command));
    assert(command.type == CMD_CREATE_ROOM);
    assert(protocol_validate(&command));

    printf("test_simple_commands passed\n");
}

static void test_join_room(void)
{
    Command command;

    assert(protocol_parse("JOIN_ROOM ABC123\n", &command));

    assert(command.type == CMD_JOIN_ROOM);
    assert(command.argument_count == 1);
    assert(strcmp(command.arguments[0], "ABC123") == 0);
    assert(protocol_validate(&command));

    printf("test_join_room passed\n");
}

static void test_move_command(void)
{
    Command command;

    assert(protocol_parse("MOVE 0 5 7\n", &command));

    assert(command.type == CMD_MOVE);
    assert(command.argument_count == 3);

    assert(strcmp(command.arguments[0], "0") == 0);
    assert(strcmp(command.arguments[1], "5") == 0);
    assert(strcmp(command.arguments[2], "7") == 0);

    assert(protocol_validate(&command));

    printf("test_move_command passed\n");
}

static void test_attack_command(void)
{
    Command command;

    assert(protocol_parse("ATTACK 0 2\n", &command));

    assert(command.type == CMD_ATTACK);
    assert(command.argument_count == 2);
    assert(protocol_validate(&command));

    printf("test_attack_command passed\n");
}

static void test_select_team(void)
{
    Command command;

    assert(protocol_parse("SELECT_TEAM 0 2 4\n", &command));

    assert(command.type == CMD_SELECT_TEAM);
    assert(command.argument_count == 3);
    assert(protocol_validate(&command));

    printf("test_select_team passed\n");
}

static void test_whitespace(void)
{
    Command command;

    assert(protocol_parse("  MOVE   0  5  7\r\n", &command));

    assert(command.type == CMD_MOVE);
    assert(command.argument_count == 3);
    assert(strcmp(command.arguments[2], "7") == 0);
    assert(protocol_validate(&command));

    printf("test_whitespace passed\n");
}

static void test_invalid_commands(void)
{
    Command command;

    assert(!protocol_parse("HELLO\n", &command));
    assert(!protocol_parse("", &command));
    assert(!protocol_parse("   \n", &command));
    assert(!protocol_parse(NULL, &command));
    assert(!protocol_parse("PING", NULL));
    assert(!protocol_parse("ping", &command));

    printf("test_invalid_commands passed\n");
}

static void test_invalid_argument_counts(void)
{
    Command command;

    // Missing arguments.
    assert(protocol_parse("MOVE 0 5\n", &command));
    assert(!protocol_validate(&command));

    assert(protocol_parse("JOIN_ROOM\n", &command));
    assert(!protocol_validate(&command));

    // Unexpected arguments.
    assert(protocol_parse("PING 123\n", &command));
    assert(!protocol_validate(&command));

    // Exceeds parser capacity.
    assert(!protocol_parse("MOVE 0 1 2 3 4\n", &command));

    assert(!protocol_validate(NULL));

    printf("test_invalid_argument_counts passed\n");
}

static void test_oversized_tokens(void)
{
    Command command;

    char long_command[MAX_COMMAND_LENGTH + 1];

    memset(long_command, 'A', MAX_COMMAND_LENGTH);
    long_command[MAX_COMMAND_LENGTH] = '\0';

    assert(!protocol_parse(long_command, &command));

    char long_argument[MAX_ARGUMENT_LENGTH + 1];

    memset(long_argument, 'A', MAX_ARGUMENT_LENGTH);
    long_argument[MAX_ARGUMENT_LENGTH] = '\0';

    char message[MAX_ARGUMENT_LENGTH + 32];

    snprintf(message, sizeof(message),
             "JOIN_ROOM %s", long_argument);

    assert(!protocol_parse(message, &command));

    printf("test_oversized_tokens passed\n");
}

static void test_serialize_state(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 100);
    assert(room != NULL);
    assert(room_join(&manager, room, 200));

    char buffer[8192];

    assert(protocol_serialize_state(
        room, 100, buffer, sizeof(buffer)));

    assert(strstr(buffer, "STATE_BEGIN\n") != NULL);
    assert(strstr(buffer, "YOUR_PLAYER 0\n") != NULL);
    assert(strstr(buffer, "CURRENT_PLAYER -1\n") != NULL);
    assert(strstr(buffer, "ACTION_POINTS 0\n") != NULL);
    assert(strstr(buffer, "BOARD 16 16\n") != NULL);
    assert(strstr(buffer, "STATE_END\n") != NULL);

    // Serialize the same room for the guest.
    assert(protocol_serialize_state(
        room, 200, buffer, sizeof(buffer)));

    assert(strstr(buffer, "YOUR_PLAYER 1\n") != NULL);
}

static void test_serialize_active_match(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 100);
    assert(room != NULL);
    assert(room_join(&manager, room, 200));

    CharacterType team[TEAM_SIZE] = {
        CHARACTER_ROCK,
        CHARACTER_CLOUD,
        CHARACTER_ZOMBIE
    };

    assert(room_select_team(room, 100, team));
    assert(room_select_team(room, 200, team));

    char buffer[8192];

    assert(protocol_serialize_state(
        room, 100, buffer, sizeof(buffer)));

    assert(strstr(buffer, "ROOM_STATUS 2\n") != NULL);
    assert(strstr(buffer, "GAME_STATUS 1\n") != NULL);
    assert(strstr(buffer, "ACTION_POINTS 6\n") != NULL);
    assert(strstr(buffer, "TEAM_READY 0 1\n") != NULL);
    assert(strstr(buffer, "TEAM_READY 1 1\n") != NULL);

    // Verify the host's Rock character.
    assert(strstr(buffer,
        "CHARACTER 0 0 0 1 3 150 150 5 3 2 20 1 1 0 0\n")
        != NULL);

    // Verify the guest's Rock character.
    assert(strstr(buffer,
        "CHARACTER 1 0 0 14 12 150 150 5 3 2 20 1 1 0 0\n")
        != NULL);
}

static void test_serialize_active_match(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 100);
    assert(room != NULL);
    assert(room_join(&manager, room, 200));

    CharacterType team[TEAM_SIZE] = {
        CHARACTER_ROCK,
        CHARACTER_CLOUD,
        CHARACTER_ZOMBIE
    };

    assert(room_select_team(room, 100, team));
    assert(room_select_team(room, 200, team));

    char buffer[8192];

    assert(protocol_serialize_state(
        room, 100, buffer, sizeof(buffer)));

    assert(strstr(buffer, "ROOM_STATUS 2\n") != NULL);
    assert(strstr(buffer, "GAME_STATUS 1\n") != NULL);
    assert(strstr(buffer, "ACTION_POINTS 6\n") != NULL);
    assert(strstr(buffer, "TEAM_READY 0 1\n") != NULL);
    assert(strstr(buffer, "TEAM_READY 1 1\n") != NULL);

    // Verify the host's Rock character.
    assert(strstr(buffer,
        "CHARACTER 0 0 0 1 3 150 150 5 3 2 20 1 1 0 0\n")
        != NULL);

    // Verify the guest's Rock character.
    assert(strstr(buffer,
        "CHARACTER 1 0 0 14 12 150 150 5 3 2 20 1 1 0 0\n")
        != NULL);
}

static void test_serialize_invalid(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 100);
    assert(room != NULL);

    char buffer[8192];
    char small_buffer[10];

    // Invalid room.
    assert(!protocol_serialize_state(
        NULL, 100, buffer, sizeof(buffer)));

    // Invalid session.
    assert(!protocol_serialize_state(
        room, 999, buffer, sizeof(buffer)));

    // Invalid buffer.
    assert(!protocol_serialize_state(
        room, 100, NULL, sizeof(buffer)));

    // Zero capacity.
    assert(!protocol_serialize_state(
        room, 100, buffer, 0));

    // Insufficient buffer capacity.
    assert(!protocol_serialize_state(
        room, 100, small_buffer, sizeof(small_buffer)));
}

int main(void)
{
    test_simple_commands();
    test_join_room();
    test_move_command();
    test_attack_command();
    test_select_team();
    test_whitespace();
    test_invalid_commands();
    test_invalid_argument_counts();
    test_oversized_tokens();
    test_serialize_state();
    test_serialize_active_match();
    test_serialize_invalid();

    printf("All protocol tests passed!\n");

    return 0;
}
