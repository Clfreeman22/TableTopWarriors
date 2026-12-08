#include "command_handler.h"
#include "csapp.h"
#include "combat.h"

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static bool parse_int(const char *text, int *value);
bool handle_command(int connfd, uint64_t session_id, const Command *command, RoomManager *room_manager, pthread_mutex_t *room_mutex);

static bool parse_int(const char *text, int *value)
{
    if (text == NULL || value == NULL)
    {
        return false;
    }

    char *end;
    errno = 0;

    long result = strtol(text, &end, 10);

    if (errno != 0 ||
        end == text ||
        *end != '\0' ||
        result < INT_MIN ||
        result > INT_MAX)
    {
        return false;
    }

    *value = (int)result;

    return true;
}

bool handle_command(int connfd, uint64_t session_id, const Command *command, RoomManager *room_manager, pthread_mutex_t *room_mutex)
{
    const char *response;
    char response_buffer[MAXLINE];

    switch (command->type)
    {
        case CMD_CREATE_ROOM:
        {
            pthread_mutex_lock(room_mutex);

            Room *room = room_create(room_manager, session_id);

            if (room == NULL)
            {
                response = "ERROR ROOM_CREATION_FAILED\n";
            }
            else
            {
                snprintf(response_buffer,
                         sizeof(response_buffer),
                         "ROOM_CREATED %s\n",
                         room->code);

                response = response_buffer;
            }

            pthread_mutex_unlock(room_mutex);
            break;
        }

        case CMD_JOIN_ROOM:
        {
            pthread_mutex_lock(room_mutex);

            Room *room = room_find(room_manager, command->arguments[0]);

            if (room == NULL)
            {
                response = "ERROR ROOM_NOT_FOUND\n";
            }
            else if (!room_join(room_manager, room, session_id))
            {
                response = "ERROR ROOM_JOIN_FAILED\n";
            }
            else
            {
                snprintf(response_buffer,
                         sizeof(response_buffer),
                         "ROOM_JOINED %s\n",
                         room->code);

                response = response_buffer;
            }

            pthread_mutex_unlock(room_mutex);
            break;
        }

        case CMD_LEAVE_ROOM:
        {
            pthread_mutex_lock(room_mutex);

            Room *room = room_find_by_player(room_manager, session_id);

            if (room == NULL)
            {
                response = "ERROR NOT_IN_ROOM\n";
            }
            else if (!room_leave(room_manager, room, session_id))
            {
                response = "ERROR ROOM_LEAVE_FAILED\n";
            }
            else
            {
                response = "ROOM_LEFT\n";
            }

            pthread_mutex_unlock(room_mutex);
            break;
        }

        case CMD_SELECT_TEAM:
        {
            CharacterType team[TEAM_SIZE];
            bool valid_team = true;

            // Convert and validate character IDs.
            for (int i = 0; i < TEAM_SIZE; i++)
            {
                int character_id;

                if (!parse_int(command->arguments[i], &character_id) ||
                    character_id < 0 ||
                    character_id >= CHARACTER_COUNT)
                {
                    valid_team = false;
                    break;
                }

                team[i] = (CharacterType)character_id;
            }

            if (!valid_team)
            {
                response = "ERROR INVALID_TEAM\n";
                break;
            }

            pthread_mutex_lock(room_mutex);

            Room *room = room_find_by_player(room_manager, session_id);

            if (room == NULL)
            {
                response = "ERROR NOT_IN_ROOM\n";
            }
            else if (room->status != ROOM_SELECTING)
            {
                response = "ERROR INVALID_ROOM_STATUS\n";
            }
            else if (!room_select_team(room, session_id, team))
            {
                response = "ERROR TEAM_SELECTION_FAILED\n";
            }
            else if (room->status == ROOM_PLAYING)
            {
                snprintf(
                    response_buffer,
                    sizeof(response_buffer),
                    "MATCH_STARTED %d\n",
                    room->game.current_player
                );

                response = response_buffer;
            }
            else
            {
                response = "TEAM_SELECTED\n";
            }

            pthread_mutex_unlock(room_mutex);

            break;
        }

        case CMD_GET_STATE:
        {
            pthread_mutex_lock(room_mutex);

            Room *room = room_find_by_player(room_manager, session_id);

            if (room == NULL)
            {
                response = "ERROR NOT_IN_ROOM\n";
            }
            else if (!protocol_serialize_state(
                        room,
                        session_id,
                        response_buffer,
                        sizeof(response_buffer)))
            {
                response = "ERROR STATE_SERIALIZATION_FAILED\n";
            }
            else
            {
                response = response_buffer;
            }

            pthread_mutex_unlock(room_mutex);

            break;
        }
        
        case CMD_MOVE:
        {
            int character_index;
            Position destination;

            // Parse and validate command arguments.
        if (!parse_int(command->arguments[0], &character_index) ||
            !parse_int(command->arguments[1], &destination.x) ||
            !parse_int(command->arguments[2], &destination.y) ||
            character_index < 0 ||
            character_index >= TEAM_SIZE ||
            destination.x < 0 ||
            destination.x >= BOARD_WIDTH ||
            destination.y < 0 ||
            destination.y >= BOARD_HEIGHT)
            {
                response = "ERROR INVALID_ARGUMENTS\n";
                break;
            }

            pthread_mutex_lock(room_mutex);

            Room *room = room_find_by_player(room_manager, session_id);

            if (room == NULL)
            {
                response = "ERROR NOT_IN_ROOM\n";
            }
            else if (room->status != ROOM_PLAYING)
            {
                response = "ERROR MATCH_NOT_ACTIVE\n";
            }
            else
            {
                int player_index = room_get_player_index(room, session_id);

                if (player_index < 0 || player_index >= MAX_PLAYERS)
                    {
                        response = "ERROR NOT_IN_ROOM\n";
                    }
                else if (game_move_character(&room->game, player_index, character_index, destination))
                    {
                        response = "MOVE_SUCCESS\n";
                    }
                else
                    {
                        response = "ERROR INVALID_MOVE\n";
                    }
            }

            pthread_mutex_unlock(room_mutex);

            break;
        }

        case CMD_ATTACK:
        {
            int attacker_index;
            int target_index;

            if (!parse_int(command->arguments[0], &attacker_index) ||
                !parse_int(command->arguments[1], &target_index) ||
                attacker_index < 0 ||
                attacker_index >= TEAM_SIZE ||
                target_index < 0 ||
                target_index >= TEAM_SIZE)
            {
                response = "ERROR INVALID_ARGUMENTS\n";
                break;
            }

            pthread_mutex_lock(room_mutex);

            Room *room = room_find_by_player(room_manager, session_id);

            if (room == NULL)
            {
                response = "ERROR NOT_IN_ROOM\n";
            }
            else if (room->status != ROOM_PLAYING)
            {
                response = "ERROR MATCH_NOT_ACTIVE\n";
            }
            else
            {
                int player_index = room_get_player_index(room, session_id);

                if (player_index < 0 || player_index >= MAX_PLAYERS)
                {
                    response = "ERROR NOT_IN_ROOM\n";
                }
                else
                {
                    int opponent_index = 1 - player_index;

                    if (!game_basic_attack(&room->game,
                                        player_index,
                                        attacker_index,
                                        opponent_index,
                                        target_index))
                    {
                        response = "ERROR INVALID_ATTACK\n";
                    }
                    else if (room->game.status == GAME_FINISHED)
                    {
                        room->status = ROOM_FINISHED;

                        snprintf(response_buffer, sizeof(response_buffer), "MATCH_FINISHED %d\n", room->game.winner);

                        response = response_buffer;
                    }
                    else
                    {
                        response = "ATTACK_SUCCESS\n";
                    }
                }
            }

            pthread_mutex_unlock(room_mutex);

            break;
        }

        case CMD_END_TURN:
        {
            pthread_mutex_lock(room_mutex);

            Room *room = room_find_by_player(room_manager, session_id);

            if (room == NULL)
            {
                response = "ERROR NOT_IN_ROOM\n";
            }
            else if (room->status != ROOM_PLAYING)
            {
                response = "ERROR MATCH_NOT_ACTIVE\n";
            }
            else
            {
                int player_index = room_get_player_index(room, session_id);

                if (player_index != room->game.current_player)
                {
                    response = "ERROR NOT_YOUR_TURN\n";
                }
                else if (!game_end_turn(&room->game))
                {
                    response = "ERROR END_TURN_FAILED\n";
                }
                else
                {
                    snprintf(response_buffer, sizeof(response_buffer),
                            "TURN_ENDED %d\n", room->game.current_player);

                    response = response_buffer;
                }
            }

            pthread_mutex_unlock(room_mutex);

            break;
        }
        case CMD_PING:
            response = "PONG\n";
            break;

        case CMD_QUIT:
            response = "GOODBYE\n";

            rio_writen(connfd, (void *)response, strlen(response));

            return false;

        default:
            response = "ERROR NOT_IMPLEMENTED\n";
            break;
    }

            if (rio_writen(connfd, (void *)response, strlen(response)) < 0)
            {
                return false;
            }

            return true;
}