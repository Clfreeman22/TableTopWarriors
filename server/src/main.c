
#include "csapp.h"
#include "session.h"
#include "protocol.h"
#include "room.h"
#include "game_state.h"
#include "combat.h"
#include <inttypes.h>
#include <limits.h>
#include <errno.h>
#include <stdlib.h>

#define SERVER_PORT "5000"

static SessionManager session_manager;
static pthread_mutex_t session_mutex = PTHREAD_MUTEX_INITIALIZER;

static RoomManager room_manager;
static pthread_mutex_t room_mutex = PTHREAD_MUTEX_INITIALIZER;

static bool parse_int(const char *text, int *value);
static bool handle_command(int connfd, uint64_t session_id, const Command *command);
static Room *find_player_room(uint64_t session_id);
static void *handle_client(void *arg);

static Room *find_player_room(uint64_t session_id)
{
    for (int i = 0; i < MAX_ROOMS; i++)
    {
        if (!room_manager.occupied[i])
            continue;

        Room *room = &room_manager.rooms[i];

        for (int j = 0; j < PLAYERS_PER_ROOM; j++)
        {
            if (room->players[j].session_id == session_id)
                return room;
        }
    }

    return NULL;
}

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

static bool handle_command(int connfd, uint64_t session_id, const Command *command)
{
    const char *response;
    char response_buffer[MAXLINE];

    switch (command->type)
    {
        case CMD_CREATE_ROOM:
        {
            pthread_mutex_lock(&room_mutex);

            Room *room = room_create(&room_manager, session_id);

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

            pthread_mutex_unlock(&room_mutex);
            break;
        }

        case CMD_JOIN_ROOM:
        {
            pthread_mutex_lock(&room_mutex);

            Room *room = room_find(&room_manager, command->arguments[0]);

            if (room == NULL)
            {
                response = "ERROR ROOM_NOT_FOUND\n";
            }
            else if (!room_join(&room_manager, room, session_id))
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

            pthread_mutex_unlock(&room_mutex);
            break;
        }

        case CMD_LEAVE_ROOM:
        {
            pthread_mutex_lock(&room_mutex);

            Room *room = find_player_room(session_id);

            if (room == NULL)
            {
                response = "ERROR NOT_IN_ROOM\n";
            }
            else if (!room_leave(&room_manager, room, session_id))
            {
                response = "ERROR ROOM_LEAVE_FAILED\n";
            }
            else
            {
                response = "ROOM_LEFT\n";
            }

            pthread_mutex_unlock(&room_mutex);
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

            pthread_mutex_lock(&room_mutex);

            Room *room = find_player_room(session_id);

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

            pthread_mutex_unlock(&room_mutex);

            break;
        }

        case CMD_GET_STATE:
        {
            pthread_mutex_lock(&room_mutex);

            Room *room = find_player_room(session_id);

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

            pthread_mutex_unlock(&room_mutex);

            break;
        }
        
        case CMD_MOVE:
        {
            int character_index;
            Position destination;

            // Parse command arguments.
            if (!parse_int(command->arguments[0], &character_index) ||
                !parse_int(command->arguments[1], &destination.x) ||
                !parse_int(command->arguments[2], &destination.y))
            {
                response = "ERROR INVALID_ARGUMENTS\n";
                break;
            }

            pthread_mutex_lock(&room_mutex);

            Room *room = find_player_room(session_id);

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

                if (game_move_character(&room->game, player_index, character_index, destination))
                {
                    response = "MOVE_SUCCESS\n";
                }
                else
                {
                    response = "ERROR INVALID_MOVE\n";
                }
            }

            pthread_mutex_unlock(&room_mutex);

            break;
        }

        case CMD_ATTACK:
        {
            int attacker_index;
            int target_index;

            if (!parse_int(command->arguments[0], &attacker_index) ||
                !parse_int(command->arguments[1], &target_index))
            {
                response = "ERROR INVALID_ARGUMENTS\n";
                break;
            }

            pthread_mutex_lock(&room_mutex);

            Room *room = find_player_room(session_id);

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

                if (player_index == -1)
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

            pthread_mutex_unlock(&room_mutex);

            break;
        }

        case CMD_END_TURN:
        {
            pthread_mutex_lock(&room_mutex);

            Room *room = find_player_room(session_id);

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

            pthread_mutex_unlock(&room_mutex);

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

static void *handle_client(void *arg)
{
    int connfd = *(int *)arg;
    free(arg);

    Pthread_detach(pthread_self());

    rio_t rio;
    char buffer[MAXLINE];
    ssize_t n;
    uint64_t session_id;

    // Create a new player session.
    pthread_mutex_lock(&session_mutex);

    session_id = session_create(&session_manager, connfd);

    pthread_mutex_unlock(&session_mutex);

    // Reject the connection if session creation failed.
    if (session_id == 0)
    {
        char response[] = "ERROR SERVER_FULL\n";

        rio_writen(connfd, response, strlen(response));

        close(connfd);
        return NULL;
    }

    Rio_readinitb(&rio, connfd);

    printf("Client connected (fd=%d, session=%" PRIu64 ")\n", connfd, session_id);

    // Send the assigned session ID to the client.
    char welcome[MAXLINE];

    snprintf(welcome, sizeof(welcome), "SESSION %" PRIu64 "\n", session_id);

    if (rio_writen(connfd, welcome, strlen(welcome)) >= 0)
    {
        
        while ((n = rio_readlineb(&rio, buffer, MAXLINE)) > 0)
        {
            printf("Session %" PRIu64 ": %s", session_id, buffer);

            Command command;

            // Reject incomplete or oversized messages.
            if (buffer[n - 1] != '\n')
            {
                char response[] = "ERROR INVALID_MESSAGE\n";

                rio_writen(connfd, response, strlen(response));
                break;
            }

            // Reject embedded null characters.
            if (memchr(buffer, '\0', (size_t)n) != NULL)
            {
                char response[] = "ERROR INVALID_MESSAGE\n";

                if (rio_writen(connfd, response, strlen(response)) < 0)
                    break;

                continue;
            }

            // Parse the incoming command.
            if (!protocol_parse(buffer, &command))
            {
                char response[] = "ERROR INVALID_COMMAND\n";

                if (rio_writen(connfd, response, strlen(response)) < 0)
                    break;

                continue;
            }

            // Validate the number of arguments.
            if (!protocol_validate(&command))
            {
                char response[] = "ERROR INVALID_ARGUMENTS\n";

                if (rio_writen(connfd, response, strlen(response)) < 0)           
                    break;

                continue;
            }

            // Execute the command.
            if (!handle_command(connfd, session_id, &command))
                break;
        }

    }

    // Remove the session when the client disconnects.
    pthread_mutex_lock(&room_mutex);

    Room *room = find_player_room(session_id);

    if (room != NULL)
    {
        room_leave(&room_manager, room, session_id);
    }

    pthread_mutex_unlock(&room_mutex);

    pthread_mutex_lock(&session_mutex);

    session_destroy(&session_manager, session_id);

    pthread_mutex_unlock(&session_mutex);

    printf("Client disconnected (session=%" PRIu64 ")\n", session_id);

    close(connfd);

    return NULL;
}

int main(void)
{
    int listenfd;
    int *connfd;
    socklen_t clientlen;
    struct sockaddr_storage clientaddr;
    pthread_t tid;

    // Prevent a disconnected client from terminating the server.
    Signal(SIGPIPE, SIG_IGN);

    session_manager_init(&session_manager);
    room_manager_init(&room_manager);

    listenfd = Open_listenfd(SERVER_PORT);

    printf("TableTopWarriors server listening on port %s\n",
           SERVER_PORT);

    while (1)
    {
        clientlen = sizeof(clientaddr);

        connfd = malloc(sizeof(int));

        if (connfd == NULL)
        {
            perror("malloc");
            break;
        }

        *connfd = accept(listenfd, (struct sockaddr *)&clientaddr, &clientlen);

        if (*connfd < 0)
        {
            free(connfd);

            if (errno == EINTR)
                continue;

            perror("accept");
            break;
        }

        int rc = pthread_create(&tid, NULL, handle_client, connfd);

        if (rc != 0)
        {
            fprintf(stderr, "pthread_create: %s\n", strerror(rc));

            close(*connfd);
            free(connfd);
        }
    }

    close(listenfd);

    return EXIT_FAILURE;
}
