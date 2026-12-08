// Session_id will need to be changed to a generated session token 
// that can be authenticated before reconnection can happen 
// Will also need a session timeout in place that open rooms after 
// a certain amout of time has passed. 

#include "room.h"
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
    #include <windows.h>
    #include <bcrypt.h>
#else
    #include <errno.h>
    #include <sys/random.h>
#endif

static bool player_team_ready(const GamePlayer *player);
void room_manager_init(RoomManager *manager);
Room *room_find(RoomManager *manager, const char *code);
static bool generate_room_code(char code[ROOM_CODE_LENGTH + 1]);
int room_get_player_index(const Room *room, uint64_t session_id);
Room *room_create(RoomManager *manager, uint64_t host_session_id);
bool room_join(RoomManager *manager, Room *room, uint64_t guest_session_id);
bool room_select_team(Room *room, uint64_t session_id, const CharacterType team[TEAM_SIZE]);
static bool player_team_ready(const GamePlayer *player);
bool room_destroy(RoomManager *manager, const char *code);
bool room_leave(RoomManager *manager, Room *room, uint64_t session_id);
bool room_disconnect(RoomManager *manager, Room *room, uint64_t session_id);
bool room_reconnect(RoomManager *manager, Room *room, uint64_t session_id);
Room *room_find_by_player(RoomManager *manager, uint64_t session_id);
static bool room_is_active(const RoomManager *manager, const Room *room);


static bool secure_random_byte(unsigned char *byte)
{
    if (byte == NULL)
    {
        return false;
    }

    #ifdef _WIN32
        NTSTATUS status = BCryptGenRandom(
            NULL,
            byte,
            1,
            BCRYPT_USE_SYSTEM_PREFERRED_RNG
        );

        return BCRYPT_SUCCESS(status);
    #else
        ssize_t result;

        do
        {
            result = getrandom(byte, 1, 0);
        }
        while (result == -1 && errno == EINTR);

        return result == 1;
    #endif
}

void room_manager_init(RoomManager *manager)
{
    if (manager == NULL)
    {
        return;
    }

    manager->room_count = 0;
    for (size_t i = 0; i < MAX_ROOMS; i++)
    {
        manager->occupied[i] = false;
    }
}

Room *room_find(RoomManager *manager, const char *code)
{
    if (manager == NULL || code == NULL)
    {
        return NULL;
    }

    for (size_t i = 0; i < MAX_ROOMS; i++)
    {
        if (manager->occupied[i] == false)
        {
            continue;
        }

        if (strcmp(manager->rooms[i].code, code) == 0)
        {
            return &manager->rooms[i];
        }
    }

    return NULL;
}

static bool generate_room_code(char code[ROOM_CODE_LENGTH + 1])
{
    const char characters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    const unsigned int character_count = sizeof(characters) - 1;
    const unsigned int limit = 256u - (256u % character_count);

    for (size_t i = 0; i < ROOM_CODE_LENGTH;)
    {
        unsigned char random_byte;

        if (!secure_random_byte(&random_byte))
        {
            return false;
        }

        // Reject values that would introduce modulo bias.
        if (random_byte >= limit)
        {
            continue;
        }

        code[i] = characters[random_byte % character_count];
        i++;
    }

    code[ROOM_CODE_LENGTH] = '\0';

    return true;
}

int room_get_player_index(const Room *room, uint64_t session_id)
{
    if (room == NULL || session_id == 0)
    {
        return -1;
    }

    for (int i = 0; i < PLAYERS_PER_ROOM; i++)
    {
        if (room->players[i].session_id == session_id)
        {
            return i;
        }
    }

    return -1;
}

Room *room_find_by_player(RoomManager *manager, uint64_t session_id)
{
    if (manager == NULL || session_id == 0)
    {
        return NULL;
    }

    for (size_t i = 0; i < MAX_ROOMS; i++)
    {
        if (!manager->occupied[i])
        {
            continue;
        }

        Room *room = &manager->rooms[i];

        if (room_get_player_index(room, session_id) != -1)
        {
            return room;
        }
    }

    return NULL;
}

Room *room_create(RoomManager *manager, uint64_t host_session_id)
{
    if(manager == NULL || host_session_id == 0)
    {
        return NULL;
    }

    if(manager->room_count >= MAX_ROOMS)
    {
        return NULL;
    }

    // Make sure user is not already in another room
    for (size_t i = 0; i<MAX_ROOMS; i++)
    {
        if (manager->occupied[i])
        {
            Room *existing = &manager->rooms[i];
            for (size_t j=0; j<PLAYERS_PER_ROOM; j++)
            {
                if(existing->players[j].session_id == host_session_id)
                {
                    return NULL;
                }
            }
        }
    }

    // Find and initilize an empty room
    for (size_t i=0; i<MAX_ROOMS; i++)
    {
        if (!manager->occupied[i])
        {
            Room *room = &manager->rooms[i];
            
            bool unique_code = false;

            for (int attempt = 0; attempt < 100; attempt++)
            {
                if (!generate_room_code(room->code))
                {
                    return NULL;
                }

                if (room_find(manager, room->code) == NULL)
                {
                    unique_code = true;
                    break;
                }
            }

            if (!unique_code)
            {
                return NULL;
            }

            room->status = ROOM_WAITING;
            room->player_count = 1;
            room->players[0].session_id = host_session_id;
            room->players[0].connected = true;

            room->players[1].session_id = 0;
            room->players[1].connected = false;

            manager->occupied[i] = true;
            manager->room_count++;
            
            game_state_init(&room->game);
            board_generate_map(&room->game);

            room->game.players[0].session_id = host_session_id;

            return room;
        }
    }

    return NULL;
} 

static bool room_is_active(const RoomManager *manager, const Room *room)
{
    if (manager == NULL || room == NULL)
    {
        return false;
    }

    for (size_t i = 0; i < MAX_ROOMS; i++)
    {
        if (manager->occupied[i] && room == &manager->rooms[i])
        {
            return true;
        }
    }

    return false;
}

bool room_join(RoomManager *manager, Room *room, uint64_t guest_session_id)
{   
    
    if (manager == NULL || room == NULL || guest_session_id == 0)
    {
        return false;
    }

    // Check if room exists and is occupied 
    if (!room_is_active(manager, room))
    {
        return false;
    }

    // Check if guest is already in another room
    for (size_t i = 0; i<MAX_ROOMS; i++)
    {
        if (manager->occupied[i])
        {
            Room *existing = &manager->rooms[i];
            for (size_t j=0; j<PLAYERS_PER_ROOM; j++)
            {
                if(existing->players[j].session_id == guest_session_id)
                {
                    return false;
                }
            }
        }
    }

    if (room->status != ROOM_WAITING)
    {
        return false;
    }

    if (room->player_count >= PLAYERS_PER_ROOM)
    {
        return false;
    }

    size_t slot = room->player_count;

    room->players[slot].session_id = guest_session_id;
    room->players[slot].connected = true;
    room->game.players[slot].session_id = guest_session_id;

    room->player_count++;

    // Both players are present; begin character selection.
    room->status = ROOM_SELECTING;

    return true;
}

bool room_select_team(Room *room, uint64_t session_id, const CharacterType team[TEAM_SIZE])
{
    if (room == NULL || session_id == 0 || team == NULL)
    {
        return false;
    }

    // Both players must be present and selecting characters.
    if (room->status != ROOM_SELECTING ||
        room->player_count != PLAYERS_PER_ROOM ||
        room->game.status != GAME_WAITING)
    {
        return false;
    }

    // Find the player submitting their team.
    int player_index = room_get_player_index(room, session_id);

    if (player_index == -1 || !room->players[player_index].connected)
    {
        return false;
    }

    // Create a temporary copy of the game state.
    GameState updated_game = room->game;

    // Clear the player's previous character selections.
    memset(updated_game.players[player_index].characters, 0, sizeof(updated_game.players[player_index].characters));

    // Place all three selected characters.
    for (int i = 0; i < TEAM_SIZE; i++)
    {
        if (!game_place_character(
                &updated_game,
                player_index,
                i,
                team[i]))
        {
            return false;
        }
    }

    // Check whether both players have selected their teams.
    if (player_team_ready(&updated_game.players[0]) &&
        player_team_ready(&updated_game.players[1]))
    {
        // Randomly determine the starting player.
        unsigned char random_byte;

        if (!secure_random_byte(&random_byte))
        {
            return false;
        }

        int starting_player = random_byte % MAX_PLAYERS;

        if (!game_start_match(&updated_game, starting_player))
        {
            return false;
        }

        room->status = ROOM_PLAYING;
    }

    room->game = updated_game;

    return true;
}

static bool player_team_ready(const GamePlayer *player)
{
    if (player == NULL)
    {
        return false;
    }

    for (int i = 0; i < TEAM_SIZE; i++)
    {
        if (!player->characters[i].selected)
        {
            return false;
        }
    }

    return true;
}

bool room_destroy(RoomManager *manager, const char *code)
{
    if (manager == NULL || code == NULL)
    {
        return false;
    }

    for (size_t i = 0; i < MAX_ROOMS; i++)
    {
        if (!manager->occupied[i])
        {
            continue;
        }

        // Check whether this is the room we're looking for.
        if (strcmp(manager->rooms[i].code, code) == 0)
        {
        
            manager->occupied[i] = false;

            // Clear all information stored in the room.
            memset(&manager->rooms[i], 0, sizeof(Room));

            manager->room_count--;

            return true;
        }
    }

    return false;
}

bool room_leave(RoomManager *manager, Room *room, uint64_t session_id)
{
    if (manager == NULL || room == NULL || session_id == 0)
    {
        return false;
    }

    // Verify the room is active.
    if (!room_is_active(manager, room))
    {
        return false;
    }

    // Find the departing player.
    int player_index = room_get_player_index(room, session_id);

    if (player_index == -1)
    {
        return false;
    }

    // Destroy the room if the last player leaves.
    if (room->player_count == 1)
    {
        char code[ROOM_CODE_LENGTH + 1];
        memcpy(code, room->code, sizeof(code));

        return room_destroy(manager, code);
    }

    int opponent_index = 1 - player_index;

    // If a match is active, the remaining player wins.
    if (room->status == ROOM_PLAYING)
    {
        room->status = ROOM_FINISHED;
        room->game.status = GAME_FINISHED;
        room->game.winner = opponent_index;
        room->game.current_player = -1;
        room->game.action_points = 0;

        room->players[player_index].session_id = 0;
        room->players[player_index].connected = false;
        room->game.players[player_index].session_id = 0;

        room->player_count = 1;

        return true;
    }

    // Preserve the match result when a player leaves
    // after the match has finished.
    if (room->status == ROOM_FINISHED)
    {
        room->players[player_index].session_id = 0;
        room->players[player_index].connected = false;
        room->game.players[player_index].session_id = 0;

        room->player_count = 1;

        return true;
    }

    // Move the remaining player into the host slot.
    room->players[0] = room->players[opponent_index];

    // Clear the guest slot.
    room->players[1].session_id = 0;
    room->players[1].connected = false;

    room->player_count = 1;
    room->status = ROOM_WAITING;

    // Reset the game for the next match.
    game_state_init(&room->game);
    board_generate_map(&room->game);

    room->game.players[0].session_id =
        room->players[0].session_id;

    return true;
}

bool room_disconnect(RoomManager *manager, Room *room, uint64_t session_id)
{
    if (manager == NULL || room == NULL || session_id == 0)
    {
        return false;
    }

    // Verify that the room belongs to this manager and is active.
    if (!room_is_active(manager, room))
    {
        return false;
    }

    // Find the player in this room.
    int player_index = room_get_player_index(room, session_id);

    // Reject missing or already disconnected players.
    if (player_index == -1 || !room->players[player_index].connected)
    {
        return false;
    }

    room->players[player_index].connected = false;

    return true;
}

bool room_reconnect(RoomManager *manager, Room *room, uint64_t session_id)
{
    if (manager == NULL || room == NULL || session_id == 0)
    {
        return false;
    }

    // Verify that the room belongs to this manager and is active.
    if (!room_is_active(manager, room))
    {
        return false;
    }

    // Find the player in this room.
    int player_index = room_get_player_index(room, session_id);

    // Reject missing or already connected players.
    if (player_index == -1 ||
        room->players[player_index].connected)
    {
        return false;
    }

    room->players[player_index].connected = true;

    return true;
}
