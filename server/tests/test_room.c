#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "room.h"

void test_room_manager_init(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    assert(manager.room_count == 0);

    for (size_t i = 0; i < MAX_ROOMS; i++)
    {
        assert(manager.occupied[i] == false);
    }

    printf("PASS: room_manager_init\n");
}

void test_room_create(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 101);

    assert(room != NULL);
    assert(manager.room_count == 1);
    assert(room->status == ROOM_WAITING);
    assert(room->player_count == 1);
    assert(room->players[0].session_id == 101);
    assert(room->players[0].connected == true);
    assert(strlen(room->code) == ROOM_CODE_LENGTH);

    printf("PASS: room_create\n");
}

void test_room_find(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 101);
    assert(room != NULL);

    Room *found = room_find(&manager, room->code);

    assert(found == room);
    assert(room_find(&manager, "XXXXXX") == NULL);

    printf("PASS: room_find\n");
}

void test_room_join(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 101);
    assert(room != NULL);

    bool joined = room_join(&manager, room, 102);

    assert(joined == true);
    assert(room->player_count == 2);
    assert(room->players[1].session_id == 102);
    assert(room->players[1].connected == true);
    assert(room->status == ROOM_SELECTING);

    printf("PASS: room_join\n");
}

void test_room_full(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 101);
    assert(room != NULL);

    assert(room_join(&manager, room, 102) == true);

    // A third player should not be allowed.
    assert(room_join(&manager, room, 103) == false);
    assert(room->player_count == 2);

    printf("PASS: room_full\n");
}

void test_duplicate_player(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room1 = room_create(&manager, 101);
    Room *room2 = room_create(&manager, 102);

    assert(room1 != NULL);
    assert(room2 != NULL);

    // Player 101 already owns room1.
    assert(room_join(&manager, room2, 101) == false);

    // Player 101 cannot create a second room.
    assert(room_create(&manager, 101) == NULL);

    assert(manager.room_count == 2);

    printf("PASS: duplicate_player\n");
}

void test_room_destroy(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room1 = room_create(&manager, 101);
    Room *room2 = room_create(&manager, 102);

    assert(room1 != NULL);
    assert(room2 != NULL);

    char code[ROOM_CODE_LENGTH + 1];
    strcpy(code, room1->code);

    assert(room_destroy(&manager, code) == true);
    assert(manager.room_count == 1);
    assert(room_find(&manager, code) == NULL);

    // The other room must remain intact.
    assert(room_find(&manager, room2->code) == room2);

    // Destroying the same room again should fail.
    assert(room_destroy(&manager, code) == false);

    printf("PASS: room_destroy\n");
}

void test_room_reuse(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room1 = room_create(&manager, 101);
    assert(room1 != NULL);

    char old_code[ROOM_CODE_LENGTH + 1];
    strcpy(old_code, room1->code);

    assert(room_destroy(&manager, old_code) == true);

    // The destroyed room's slot should be reusable.
    Room *room2 = room_create(&manager, 102);

    assert(room2 != NULL);
    assert(room2 == room1);
    assert(manager.room_count == 1);
    assert(room2->players[0].session_id == 102);
    assert(room2->status == ROOM_WAITING);

    printf("PASS: room_reuse\n");
}

void test_max_rooms(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    for (size_t i = 0; i < MAX_ROOMS; i++)
    {
        Room *room = room_create(&manager, (uint64_t)(i + 1));
        assert(room != NULL);
    }

    assert(manager.room_count == MAX_ROOMS);

    // The manager should reject room 51.
    assert(room_create(&manager, 999) == NULL);
    assert(manager.room_count == MAX_ROOMS);

    printf("PASS: max_rooms\n");
}

void test_invalid_inputs(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    assert(room_create(NULL, 101) == NULL);
    assert(room_create(&manager, 0) == NULL);

    assert(room_find(NULL, "000000") == NULL);
    assert(room_find(&manager, NULL) == NULL);

    assert(room_join(NULL, NULL, 101) == false);
    assert(room_join(&manager, NULL, 101) == false);

    assert(room_destroy(NULL, "000000") == false);
    assert(room_destroy(&manager, NULL) == false);

    printf("PASS: invalid_inputs\n");
}

void test_host_leave(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 101);
    assert(room != NULL);

    char code[ROOM_CODE_LENGTH + 1];
    strcpy(code, room->code);

    assert(room_leave(&manager, room, 101) == true);
    assert(manager.room_count == 0);
    assert(room_find(&manager, code) == NULL);

    printf("PASS: host_leave\n");
}

void test_guest_leave(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 101);
    assert(room != NULL);

    assert(room_join(&manager, room, 102) == true);

    assert(room_leave(&manager, room, 102) == true);

    assert(manager.room_count == 1);
    assert(room->player_count == 1);
    assert(room->status == ROOM_WAITING);
    assert(room->players[1].session_id == 0);
    assert(room->players[1].connected == false);

    printf("PASS: guest_leave\n");
}

void test_guest_leave_during_match(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 101);
    assert(room != NULL);

    assert(room_join(&manager, room, 102) == true);

    // Simulate an active match.
    room->status = ROOM_PLAYING;

    assert(room_leave(&manager, room, 102) == true);
    assert(room->status == ROOM_FINISHED);
    assert(room->players[1].connected == false);

    printf("PASS: guest_leave_during_match\n");
}

void test_room_disconnect(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 101);
    assert(room != NULL);

    assert(room_join(&manager, room, 102) == true);

    // Disconnect the guest.
    assert(room_disconnect(&manager, room, 102) == true);

    assert(room->players[1].connected == false);
    assert(room->players[1].session_id == 102);
    assert(room->player_count == 2);
    assert(room->status == ROOM_SELECTING);

    // Disconnecting the same player twice should fail.
    assert(room_disconnect(&manager, room, 102) == false);

    // A new guest cannot take the disconnected player's slot.
    assert(room_join(&manager, room, 103) == false);

    printf("PASS: room_disconnect\n");
}

void test_room_reconnect(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 101);
    assert(room != NULL);

    assert(room_join(&manager, room, 102) == true);

    // A connected player cannot reconnect.
    assert(room_reconnect(&manager, room, 102) == false);

    // Disconnect and reconnect the guest.
    assert(room_disconnect(&manager, room, 102) == true);
    assert(room_reconnect(&manager, room, 102) == true);

    assert(room->players[1].connected == true);
    assert(room->players[1].session_id == 102);
    assert(room->player_count == 2);
    assert(room->status == ROOM_SELECTING);

    // Reconnecting twice should fail.
    assert(room_reconnect(&manager, room, 102) == false);

    printf("PASS: room_reconnect\n");
}

void test_room_disconnect_invalid_player(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 101);
    assert(room != NULL);

    // Player 999 does not belong to this room.
    assert(room_disconnect(&manager, room, 999) == false);
    assert(room_reconnect(&manager, room, 999) == false);

    // Invalid session IDs.
    assert(room_disconnect(&manager, room, 0) == false);
    assert(room_reconnect(&manager, room, 0) == false);

    // Invalid room pointers.
    assert(room_disconnect(&manager, NULL, 101) == false);
    assert(room_reconnect(&manager, NULL, 101) == false);

    printf("PASS: room_disconnect_invalid_player\n");
}

static void test_room_game_init(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 100);

    assert(room != NULL);
    assert(room->game.status == GAME_WAITING);
    assert(room->game.players[0].session_id == 100);
    assert(room->game.players[1].session_id == 0);

    assert(room_join(&manager, room, 200));

    assert(room->game.players[1].session_id == 200);
    assert(room->status == ROOM_SELECTING);
}

static void test_host_migration(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 100);
    assert(room != NULL);

    char code[ROOM_CODE_LENGTH + 1];
    strcpy(code, room->code);

    assert(room_join(&manager, room, 200));
    assert(room_leave(&manager, room, 100));

    assert(manager.room_count == 1);
    assert(room->player_count == 1);
    assert(room->status == ROOM_WAITING);

    assert(room->players[0].session_id == 200);
    assert(room->players[0].connected);
    assert(room->players[1].session_id == 0);

    assert(room->game.players[0].session_id == 200);
    assert(room->game.players[1].session_id == 0);
    assert(room->game.status == GAME_WAITING);

    assert(strcmp(room->code, code) == 0);

    // A new guest joins the migrated host.
    assert(room_join(&manager, room, 300));
    assert(room->players[1].session_id == 300);
    assert(room->game.players[1].session_id == 300);
    assert(room->status == ROOM_SELECTING);
}

static void test_host_forfeit(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 100);
    assert(room != NULL);
    assert(room_join(&manager, room, 200));

    // Simulate an active match.
    room->status = ROOM_PLAYING;
    room->game.status = GAME_ACTIVE;

    assert(room_leave(&manager, room, 100));

    assert(room->status == ROOM_FINISHED);
    assert(room->game.status == GAME_FINISHED);
    assert(room->game.winner == 1);
    assert(room->game.action_points == 0);
    assert(room->game.current_player == -1);

    assert(room->player_count == 1);
    assert(room->players[0].session_id == 0);
    assert(room->players[1].session_id == 200);

    // Winner cannot join or create another room yet.
    assert(room_create(&manager, 200) == NULL);

    Room *other = room_create(&manager, 300);
    assert(other != NULL);
    assert(!room_join(&manager, other, 200));

    // Destroy the original room when the winner leaves.
    assert(room_leave(&manager, room, 200));
    assert(manager.room_count == 1);
}

static void test_guest_forfeit(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 100);
    assert(room != NULL);
    assert(room_join(&manager, room, 200));

    // Simulate an active match.
    room->status = ROOM_PLAYING;
    room->game.status = GAME_ACTIVE;

    assert(room_leave(&manager, room, 200));

    assert(room->status == ROOM_FINISHED);
    assert(room->game.status == GAME_FINISHED);
    assert(room->game.winner == 0);

    assert(room->player_count == 1);
    assert(room->players[0].session_id == 100);
    assert(room->players[1].session_id == 0);

    assert(room_leave(&manager, room, 100));
    assert(manager.room_count == 0);
}

static void test_room_select_team(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 100);
    assert(room != NULL);
    assert(room_join(&manager, room, 200));

    CharacterType host_team[TEAM_SIZE] = {
        CHARACTER_ROCK,
        CHARACTER_CLOUD,
        CHARACTER_ZOMBIE
    };

    CharacterType guest_team[TEAM_SIZE] = {
        CHARACTER_CLOUD,
        CHARACTER_DODGEBALL,
        CHARACTER_WYTHEGUY
    };

    // Guest selects first.
    assert(room_select_team(room, 200, guest_team));

    assert(room->status == ROOM_SELECTING);
    assert(room->game.status == GAME_WAITING);
    assert(room->game.current_player == -1);

    for (int i = 0; i < TEAM_SIZE; i++)
    {
        assert(room->game.players[1].characters[i].selected);
        assert(room->game.players[1].characters[i].type ==
               guest_team[i]);

        assert(!room->game.players[0].characters[i].selected);
    }

    // Host selects second.
    assert(room_select_team(room, 100, host_team));

    // Match should automatically start.
    assert(room->status == ROOM_PLAYING);
    assert(room->game.status == GAME_ACTIVE);

    assert(room->game.current_player == 0 ||
           room->game.current_player == 1);

    assert(room->game.action_points == ACTION_POINTS_PER_TURN);
    assert(room->game.winner == -1);

    // Verify both teams.
    for (int i = 0; i < TEAM_SIZE; i++)
    {
        assert(room->game.players[0].characters[i].type ==
               host_team[i]);

        assert(room->game.players[1].characters[i].type ==
               guest_team[i]);

        assert(room->game.players[0].characters[i].alive);
        assert(room->game.players[1].characters[i].alive);
    }

    // Prevent selection after the match starts.
    assert(!room_select_team(room, 100, host_team));
}

static void test_invalid_team_selection(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 100);
    assert(room != NULL);
    assert(room_join(&manager, room, 200));

    CharacterType duplicate_team[TEAM_SIZE] = {
        CHARACTER_ROCK,
        CHARACTER_CLOUD,
        CHARACTER_ROCK
    };

    CharacterType invalid_team[TEAM_SIZE] = {
        CHARACTER_ROCK,
        CHARACTER_CLOUD,
        CHARACTER_COUNT
    };

    CharacterType valid_team[TEAM_SIZE] = {
        CHARACTER_ROCK,
        CHARACTER_CLOUD,
        CHARACTER_ZOMBIE
    };

    assert(!room_select_team(room, 100, duplicate_team));
    assert(!room_select_team(room, 100, invalid_team));

    // Player does not belong to the room.
    assert(!room_select_team(room, 999, valid_team));

    // Invalid submissions should not select any characters.
    for (int i = 0; i < TEAM_SIZE; i++)
    {
        assert(!room->game.players[0].characters[i].selected);
        assert(!room->game.players[1].characters[i].selected);
    }

    assert(room->status == ROOM_SELECTING);
    assert(room->game.status == GAME_WAITING);
}

static void test_team_reselection(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 100);
    assert(room != NULL);
    assert(room_join(&manager, room, 200));

    CharacterType original_team[TEAM_SIZE] = {
        CHARACTER_ROCK,
        CHARACTER_CLOUD,
        CHARACTER_ZOMBIE
    };

    CharacterType new_team[TEAM_SIZE] = {
        CHARACTER_DODGEBALL,
        CHARACTER_WYTHEGUY,
        CHARACTER_ROCK
    };

    CharacterType invalid_team[TEAM_SIZE] = {
        CHARACTER_ZOMBIE,
        CHARACTER_CLOUD,
        CHARACTER_ZOMBIE
    };

    assert(room_select_team(room, 100, original_team));

    // Change the selected team.
    assert(room_select_team(room, 100, new_team));

    // Attempt an invalid change.
    assert(!room_select_team(room, 100, invalid_team));

    // The last valid team should remain unchanged.
    for (int i = 0; i < TEAM_SIZE; i++)
    {
        assert(room->game.players[0].characters[i].selected);

        assert(room->game.players[0].characters[i].type ==
               new_team[i]);
    }

    assert(room->status == ROOM_SELECTING);
    assert(room->game.status == GAME_WAITING);
}

static void test_team_selection_waiting_room(void)
{
    RoomManager manager;
    room_manager_init(&manager);

    Room *room = room_create(&manager, 100);
    assert(room != NULL);

    CharacterType team[TEAM_SIZE] = {
        CHARACTER_ROCK,
        CHARACTER_CLOUD,
        CHARACTER_ZOMBIE
    };

    assert(!room_select_team(room, 100, team));

    assert(room->status == ROOM_WAITING);
    assert(room->game.status == GAME_WAITING);
}

int main(void)
{
    test_room_manager_init();
    test_room_create();
    test_room_find();
    test_room_join();
    test_room_full();
    test_duplicate_player();
    test_room_destroy();
    test_room_reuse();
    test_max_rooms();
    test_invalid_inputs();
    test_host_leave();
    test_guest_leave();
    test_guest_leave_during_match();
    test_room_disconnect();
    test_room_reconnect();
    test_room_disconnect_invalid_player();
    test_room_game_init();
    test_host_migration();
    test_host_forfeit();
    test_guest_forfeit();
    test_room_select_team();
    test_invalid_team_selection();
    test_team_reselection();
    test_team_selection_waiting_room();
    printf("\nAll room manager tests passed!\n");

    return 0;
}